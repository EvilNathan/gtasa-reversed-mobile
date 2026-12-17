// Tests for L26_mpg123 (source/library/mpg123/L26MpgMisc.cpp).
// Stub externals live here only: INT123_pnts storage and synth callbacks.
#include "../source/library/mpg123/L26MpgMisc.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>
#include <vector>

using l26mpg::FrameIndex;
using l26mpg::IcyMeta;
using l26mpg::Mpg123Handle;

// ---- stub external: INT123_pnts ----
static double pnts_storage[5][16];
double* INT123_pnts[5] = {pnts_storage[0], pnts_storage[1],
                                    pnts_storage[2], pnts_storage[3],
                                    pnts_storage[4]};

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 1e-9)

// ---- stub synths ----
static int synth_stereo_calls = 0;
static int synth_mono_calls = 0;
static double last_fraction0[32];
static int stub_synth_stereo(double* band0, double*, Mpg123Handle*) {
    synth_stereo_calls++;
    std::memcpy(last_fraction0, band0, sizeof(last_fraction0));
    return 1;
}
static int stub_synth_mono(double* band, Mpg123Handle*) {
    synth_mono_calls++;
    std::memcpy(last_fraction0, band, sizeof(last_fraction0));
    return 2;
}
static int stub_synth_1to1(double*, int, Mpg123Handle* fr, int) {
    // Fill the swapped-in int16 buffer with a ramp.
    int16_t* tmp = reinterpret_cast<int16_t*>(fr->buffer_data);
    for (int i = 0; i < 64; i++) tmp[i] = int16_t(i * 8);
    fr->buffer_fill = 128;
    return 0;
}

static Mpg123Handle* make_handle() {
    auto* fr = static_cast<Mpg123Handle*>(std::calloc(1, sizeof(Mpg123Handle)));
    fr->synth_stereo = stub_synth_stereo;
    fr->synth_mono = stub_synth_mono;
    fr->synth_1to1 = stub_synth_1to1;
    fr->layer1_fraction =
        static_cast<double(*)[32]>(std::calloc(2, sizeof(double[32])));
    fr->layer2_fraction =
        static_cast<double(*)[4][32]>(std::calloc(2, sizeof(double[4][32])));
    fr->down_sample_sblimit = 32;
    return fr;
}

// MSB-first bit writer for crafting layer1 streams.
struct BitWriter {
    std::vector<unsigned char> bytes = std::vector<unsigned char>(4096, 0);
    int pos = 0;
    void put(unsigned value, int n) {
        for (int i = n - 1; i >= 0; i--) {
            if ((value >> i) & 1u) {
                bytes[pos >> 3] |= static_cast<unsigned char>(0x80 >> (pos & 7));
            }
            pos++;
        }
    }
};

int main() {
    // compat
    void* p = INT123_safe_realloc(nullptr, 16);
    CHECK(p != nullptr);
    p = INT123_safe_realloc(p, 64);
    CHECK(p != nullptr);
    std::free(p);
    char* dup = strdup("hello");
    CHECK(dup != nullptr && std::strcmp(dup, "hello") == 0);
    std::free(dup);
    char tmpl[] = "/tmp/l26_compat_XXXXXX";
    int fd0 = mkstemp(tmpl);
    CHECK(fd0 >= 0);
    if (fd0 >= 0) ::close(fd0);
    int fd = INT123_compat_open(tmpl, O_RDWR);
    CHECK(fd >= 0);
    CHECK(INT123_compat_close(fd) == 0);
    unlink(tmpl);

    // equalizer + feature
    double band[32], eq[64];
    for (int i = 0; i < 32; i++) { band[i] = 2.0; eq[i] = 3.0; eq[32 + i] = 0.5; }
    INT123_do_equalizer(band, 1, eq);
    CHECK_NEAR(band[0], 1.0);
    CHECK_NEAR(band[31], 1.0);
    CHECK(mpg123_feature(0) == 0);
    CHECK(mpg123_feature(1) == 1);
    CHECK(mpg123_feature(4) == 0);
    CHECK(mpg123_feature(13) == 0);
    CHECK(mpg123_feature(14) == 0);
    CHECK(mpg123_feature(-1) == 0);

    // icy
    IcyMeta icy;
    icy.data = reinterpret_cast<char*>(0x1);
    INT123_init_icy(&icy);
    CHECK(icy.data == nullptr);
    icy.data = strdup("meta");
    INT123_clear_icy(&icy);
    CHECK(icy.data == nullptr);
    icy.data = strdup("meta2");
    INT123_reset_icy(&icy);
    CHECK(icy.data == nullptr);

    // icy2utf8: valid UTF-8 passes through, invalid converts CP1252.
    char* u = INT123_icy2utf8("caf\xc3\xa9", 0);
    CHECK(u != nullptr && std::strcmp(u, "caf\xc3\xa9") == 0);
    std::free(u);
    u = INT123_icy2utf8("caf\xe9", 0); // lone 0xe9 -> C3 A9
    CHECK(u != nullptr && std::strcmp(u, "caf\xc3\xa9") == 0);
    std::free(u);
    u = INT123_icy2utf8("\x80", 0); // euro sign
    CHECK(u != nullptr && std::strcmp(u, "\xe2\x82\xac") == 0);
    std::free(u);
    u = INT123_icy2utf8("caf\xc3\xa9", 1); // forced conversion
    CHECK(u != nullptr && std::strcmp(u, "caf\xc3\x83\xc2\xa9") == 0);
    std::free(u);
    u = INT123_icy2utf8("", 0);
    CHECK(u != nullptr && u[0] == 0);
    std::free(u);

    // frame index
    FrameIndex fi;
    INT123_fi_init(&fi);
    CHECK(fi.data == nullptr && fi.step == 1 && fi.next == 0 && fi.size == 0);
    fi.grow_size = 4;
    for (int i = 0; i < 10; i++) INT123_fi_add(&fi, i * 100);
    CHECK(fi.fill == 10);
    CHECK(fi.data[9] == 900);
    CHECK(fi.next == 10);
    CHECK(INT123_fi_resize(&fi, 4) == 0); // shrink density
    CHECK(fi.size == 4);
    CHECK(fi.fill <= 4);
    int64_t preset[3] = {10, 20, 30};
    CHECK(INT123_fi_set(&fi, preset, 5, 3) == 0);
    CHECK(fi.fill == 3 && fi.step == 5 && fi.next == 15 && fi.data[2] == 30);
    CHECK(INT123_fi_set(&fi, nullptr, 7, 2) == 0);
    CHECK(fi.fill == 0 && fi.next == 0 && fi.step == 7);
    INT123_fi_reset(&fi);
    CHECK(fi.step == 1 && fi.next == 0 && fi.fill == 0);
    INT123_fi_exit(&fi);
    CHECK(fi.data == nullptr && fi.size == 0 && fi.step == 1);

    // tabinit + dct64
    INT123_prepare_decode_tables();
    CHECK_NEAR(INT123_pnts[4][0], 0.7071067811865475);
    CHECK(INT123_pnts[0][15] > 10.0);
    double in[32] = {};
    static double out1[272], out2[272];
    INT123_dct64(out1, out2, in);
    for (int i = 0; i < 17; i++) {
        CHECK(out1[i * 16] == 0.0);
        CHECK(out2[i * 16] == 0.0);
    }
    in[0] = 1.0;
    INT123_dct64(out1, out2, in);
    CHECK(out1[0] == out2[0]);
    bool any_nonzero = false;
    for (int i = 0; i < 17; i++) {
        CHECK(std::isfinite(out1[i * 16]));
        if (out1[i * 16] != 0.0) any_nonzero = true;
    }
    CHECK(any_nonzero);

    // conv16to8 + decode tables + layer12 tables
    Mpg123Handle* fr = make_handle();
    fr->af_encoding = 1;
    CHECK(INT123_make_conv16to8_table(fr) == 0);
    CHECK(fr->conv16to8[0] == 0x80);
    CHECK(fr->conv16to8[4095] == 0xff);
    CHECK(fr->conv16to8[-4096] == 0x00);
    fr->af_encoding = 130;
    CHECK(INT123_make_conv16to8_table(fr) == 0);
    CHECK(fr->conv16to8[0] == 0x00);
    CHECK(fr->conv16to8[4095] == 0x7f);
    fr->af_encoding = 4;
    CHECK(INT123_make_conv16to8_table(fr) == 0);
    CHECK(fr->conv16to8[0] == 0xff);
    fr->af_encoding = 999;
    CHECK(INT123_make_conv16to8_table(fr) == 0);
    CHECK(fr->conv16to8[0] == 0 && fr->conv16to8[100] == 0);

    static double decwin[1024];
    fr->decwin = decwin;
    fr->maxoutburst = 2.0;
    INT123_make_decode_tables(fr);
    CHECK(decwin[0] == 0.0);
    CHECK_NEAR(decwin[32], 1.0);  // scale -1 * table[1] -1
    CHECK_NEAR(decwin[48], 1.0);

    INT123_init_layer12();
    INT123_init_layer12_stuff(fr, INT123_init_layer12_table);
    CHECK_NEAR(fr->muls[2][0], 4.0 / 3.0);
    CHECK(fr->muls[2][63] == 0.0);
    CHECK_NEAR(fr->muls[17][0], -1.6);
    double tbl[64];
    double* end = INT123_init_layer12_table(fr, tbl, 2);
    CHECK(end == tbl + 63);
    CHECK_NEAR(tbl[62], (2.0 / 3.0) * 1.201554345984337e-06);

    // synth 8bit wrappers (conv table currently zeroed; set identity-ish)
    for (int i = -4096; i < 4096; i++) fr->conv16to8[i] = static_cast<unsigned char>(i & 0xff);
    unsigned char buffer[512] = {};
    fr->buffer_data = buffer;
    fr->buffer_fill = 10;
    double band_in[32] = {};
    INT123_synth_1to1_8bit_wrap_mono(band_in, fr);
    CHECK(fr->buffer_fill == 42);
    CHECK(buffer[10] == 0);          // tmp[0]=0 -> conv[0]
    CHECK(buffer[11] == 2);          // tmp[2]=16 -> conv[2]
    fr->buffer_fill = 0;
    INT123_synth_1to1_8bit_wrap_m2s(band_in, fr);
    CHECK(fr->buffer_fill == 64);
    CHECK(buffer[0] == buffer[1]);
    fr->buffer_fill = 0;
    INT123_synth_1to1_8bit_wrap(band_in, 0, fr, 0);
    CHECK(fr->buffer_fill == 0);     // outmode 0 quirk
    INT123_synth_1to1_8bit_wrap(band_in, 1, fr, 1);
    CHECK(fr->buffer_fill == 64);

    // layer1 mono, silent stream
    {
        BitWriter bw;
        fr->stereo = 1;
        fr->single = 0;
        fr->mode = 3;
        fr->wordpointer = bw.bytes.data();
        fr->bitindex = 0;
        synth_mono_calls = 0;
        int total = INT123_do_layer1(fr);
        CHECK(synth_mono_calls == 12);
        CHECK(total == 24);
        CHECK(fr->jsbound == 32);
        CHECK(last_fraction0[0] == 0.0);
    }
    // layer1 mono, balloc[0]=1, scale=0, sample bits '10' each round:
    // value = (-2 + 2 + 1) * muls[1][0] = 1 * (-2/3 * 2) = -4/3.
    {
        BitWriter bw;
        bw.put(1, 4);
        for (int i = 1; i < 32; i++) bw.put(0, 4);
        bw.put(0, 6); // scale[0]
        for (int i = 0; i < 12; i++) bw.put(2, 2);
        fr->wordpointer = bw.bytes.data();
        fr->bitindex = 0;
        synth_mono_calls = 0;
        INT123_do_layer1(fr);
        CHECK(synth_mono_calls == 12);
        CHECK_NEAR(last_fraction0[0], -4.0 / 3.0);
        CHECK(last_fraction0[1] == 0.0);
    }
    // layer2 stereo, silent stream (table 1 via sf=0, bitrate 10)
    {
        std::vector<unsigned char> stream(8192, 0);
        fr->stereo = 2;
        fr->single = -1;
        fr->mode = 0;
        fr->sampling_frequency = 0;
        fr->bitrate_index = 10;
        fr->wordpointer = stream.data();
        fr->bitindex = 0;
        synth_stereo_calls = 0;
        int total = INT123_do_layer2(fr);
        CHECK(fr->II_sblimit == 30);
        CHECK(fr->jsbound == 30);
        CHECK(synth_stereo_calls == 36);
        CHECK(total == 36);
        CHECK(last_fraction0[0] == 0.0);
    }
    // layer2 mono, sf>=3 selects alloc_4
    {
        std::vector<unsigned char> stream(8192, 0);
        fr->stereo = 1;
        fr->single = 0;
        fr->mode = 3;
        fr->sampling_frequency = 3;
        fr->bitrate_index = 5;
        fr->wordpointer = stream.data();
        fr->bitindex = 0;
        synth_mono_calls = 0;
        INT123_do_layer2(fr);
        CHECK(fr->II_sblimit == 30);
        CHECK(synth_mono_calls == 36);
    }

    // layer2 stereo, grouped quantization on subband 0 channel 0:
    // balloc=1 (alloc entry bits=5, d=3), scfsi=2, scale=0, code=0
    // -> grp rows {1,1,1}, fraction = muls[1][0] = -4/3.
    {
        BitWriter bw;
        bw.put(1, 4); // sb0 ch0 balloc
        bw.put(0, 4); // sb0 ch1 balloc
        for (int i = 1; i < 30; i++) { bw.put(0, 4); bw.put(0, 4); }
        bw.put(2, 2); // scfsi
        bw.put(0, 6); // scale
        for (int i = 0; i < 12; i++) bw.put(0, 5); // grouped codes
        fr->stereo = 2;
        fr->single = -1;
        fr->mode = 0;
        fr->sampling_frequency = 0;
        fr->bitrate_index = 10;
        fr->wordpointer = bw.bytes.data();
        fr->bitindex = 0;
        synth_stereo_calls = 0;
        INT123_do_layer2(fr);
        CHECK(synth_stereo_calls == 36);
        CHECK_NEAR(last_fraction0[0], -4.0 / 3.0);
        CHECK(last_fraction0[1] == 0.0);
    }

    std::free(fr->conv16to8_buf);
    std::free(fr->layer1_fraction);
    std::free(fr->layer2_fraction);
    std::free(fr);

    if (failures == 0) std::printf("ALL TESTS PASSED\n");
    return failures == 0 ? 0 : 1;
}
