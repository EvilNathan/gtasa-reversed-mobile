// Host test for L25_mpg123 (46 functions). Externals owned by other
// chunks are stubbed here only.
#include "../source/library/mpg123/L25MpgParse.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

using namespace l25mpg;

static int failures = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            ++failures;                                                    \
        }                                                                  \
    } while (0)
#define CHECK_NEAR(a, b, eps) CHECK(std::fabs((a) - (b)) < (eps))

// ---- external stubs ----
static int g_synth_calls = 0, g_mono_calls = 0, g_m2s_calls = 0;
static int g_rva_calls = 0, g_toc_calls = 0, g_buffers_calls = 0;
static int g_conv_calls = 0, g_tables_calls = 0, g_layer12_calls = 0;
static int g_id3_calls = 0;
static double g_hybrid_in[2][SBLIMIT][SSLIMIT];
static double g_hybrid_out[2][SSLIMIT][SBLIMIT];

extern "C" {
int INT123_do_layer1(mpg123_handle*) { return 0; }
int INT123_do_layer2(mpg123_handle*) { return 0; }
int INT123_parse_new_id3(mpg123_handle*, unsigned long) {
    ++g_id3_calls;
    return 0;
}
void INT123_do_rva(mpg123_handle*) { ++g_rva_calls; }
int INT123_frame_fill_toc(mpg123_handle*, unsigned char*) {
    ++g_toc_calls;
    return 0;
}
int INT123_frame_buffers(mpg123_handle* fr) {
    ++g_buffers_calls;
    fr->layer3.hybrid_in = g_hybrid_in;
    fr->layer3.hybrid_out = g_hybrid_out;
    return 0;
}
int INT123_make_conv16to8_table(mpg123_handle*) { ++g_conv_calls; return 0; }
void INT123_make_decode_tables(mpg123_handle*) { ++g_tables_calls; }
void INT123_init_layer12_stuff(mpg123_handle*,
                               double* (*)(mpg123_handle*, double*, int)) {
    ++g_layer12_calls;
}
double* INT123_init_layer12_table(mpg123_handle*, double* t, int) { return t; }
#define SYNTH_STUB(name, counter)                                          \
    int INT123_##name(double*, int, mpg123_handle*, int) {                 \
        ++counter;                                                         \
        return 0;                                                          \
    }
#define MONO_STUB(name, counter)                                           \
    int INT123_##name(double*, mpg123_handle*) {                           \
        ++counter;                                                         \
        return 0;                                                          \
    }
SYNTH_STUB(synth_1to1, g_synth_calls) SYNTH_STUB(synth_1to1_8bit, g_synth_calls)
SYNTH_STUB(synth_1to1_real, g_synth_calls) SYNTH_STUB(synth_1to1_s32, g_synth_calls)
SYNTH_STUB(synth_2to1, g_synth_calls) SYNTH_STUB(synth_2to1_8bit, g_synth_calls)
SYNTH_STUB(synth_2to1_real, g_synth_calls) SYNTH_STUB(synth_2to1_s32, g_synth_calls)
SYNTH_STUB(synth_4to1, g_synth_calls) SYNTH_STUB(synth_4to1_8bit, g_synth_calls)
SYNTH_STUB(synth_4to1_real, g_synth_calls) SYNTH_STUB(synth_4to1_s32, g_synth_calls)
SYNTH_STUB(synth_ntom, g_synth_calls) SYNTH_STUB(synth_ntom_8bit, g_synth_calls)
SYNTH_STUB(synth_ntom_real, g_synth_calls) SYNTH_STUB(synth_ntom_s32, g_synth_calls)
SYNTH_STUB(synth_1to1_8bit_wrap, g_synth_calls)
MONO_STUB(synth_1to1_mono, g_mono_calls) MONO_STUB(synth_1to1_8bit_mono, g_mono_calls)
MONO_STUB(synth_1to1_real_mono, g_mono_calls) MONO_STUB(synth_1to1_s32_mono, g_mono_calls)
MONO_STUB(synth_2to1_mono, g_mono_calls) MONO_STUB(synth_2to1_8bit_mono, g_mono_calls)
MONO_STUB(synth_2to1_real_mono, g_mono_calls) MONO_STUB(synth_2to1_s32_mono, g_mono_calls)
MONO_STUB(synth_4to1_mono, g_mono_calls) MONO_STUB(synth_4to1_8bit_mono, g_mono_calls)
MONO_STUB(synth_4to1_real_mono, g_mono_calls) MONO_STUB(synth_4to1_s32_mono, g_mono_calls)
MONO_STUB(synth_ntom_mono, g_mono_calls) MONO_STUB(synth_ntom_8bit_mono, g_mono_calls)
MONO_STUB(synth_ntom_real_mono, g_mono_calls) MONO_STUB(synth_ntom_s32_mono, g_mono_calls)
MONO_STUB(synth_1to1_m2s, g_m2s_calls) MONO_STUB(synth_1to1_8bit_m2s, g_m2s_calls)
MONO_STUB(synth_1to1_real_m2s, g_m2s_calls) MONO_STUB(synth_1to1_s32_m2s, g_m2s_calls)
MONO_STUB(synth_2to1_m2s, g_m2s_calls) MONO_STUB(synth_2to1_8bit_m2s, g_m2s_calls)
MONO_STUB(synth_2to1_real_m2s, g_m2s_calls) MONO_STUB(synth_2to1_s32_m2s, g_m2s_calls)
MONO_STUB(synth_4to1_m2s, g_m2s_calls) MONO_STUB(synth_4to1_8bit_m2s, g_m2s_calls)
MONO_STUB(synth_4to1_real_m2s, g_m2s_calls) MONO_STUB(synth_4to1_s32_m2s, g_m2s_calls)
MONO_STUB(synth_ntom_m2s, g_m2s_calls) MONO_STUB(synth_ntom_8bit_m2s, g_m2s_calls)
MONO_STUB(synth_ntom_real_m2s, g_m2s_calls) MONO_STUB(synth_ntom_s32_m2s, g_m2s_calls)
MONO_STUB(synth_1to1_8bit_wrap_mono, g_mono_calls)
MONO_STUB(synth_1to1_8bit_wrap_m2s, g_m2s_calls)
#undef SYNTH_STUB
#undef MONO_STUB
} // extern "C"

// ---- fake in-memory reader ----
static std::vector<unsigned char> g_stream;
static std::size_t g_pos = 0;
static int rd_head_read(mpg123_handle*, unsigned long* head) {
    if (g_pos + 4 > g_stream.size()) return 0;
    *head = ((unsigned long)g_stream[g_pos] << 24) |
            ((unsigned long)g_stream[g_pos + 1] << 16) |
            ((unsigned long)g_stream[g_pos + 2] << 8) | g_stream[g_pos + 3];
    g_pos += 4;
    return 1;
}
static int rd_head_shift(mpg123_handle* fr, unsigned long* head) {
    // shift in one new byte: rewind 3 then read
    if (g_pos < 3) return 0;
    g_pos -= 3;
    return rd_head_read(fr, head);
}
static off_t rd_skip(mpg123_handle*, off_t len) {
    g_pos += (std::size_t)len;
    return len;
}
static int rd_back(mpg123_handle*, off_t len) {
    g_pos -= (std::size_t)len;
    return 0;
}
static off_t rd_tell(mpg123_handle*) { return (off_t)g_pos; }
static ssize_t rd_fullread(mpg123_handle*, unsigned char* buf, ssize_t n) {
    if (g_pos + (std::size_t)n > g_stream.size()) return -1;
    std::memcpy(buf, g_stream.data() + g_pos, (std::size_t)n);
    g_pos += (std::size_t)n;
    return n;
}
static int rd_body(mpg123_handle*, unsigned char* buf, int n) {
    if (g_pos + (std::size_t)n > g_stream.size()) return -1;
    std::memcpy(buf, g_stream.data() + g_pos, (std::size_t)n);
    g_pos += (std::size_t)n;
    return 0;
}
static void rd_forget(mpg123_handle*) {}
static reader g_reader = [] {
    reader r;
    r.head_read = rd_head_read;
    r.head_shift = rd_head_shift;
    r.skip_bytes = rd_skip;
    r.back_bytes = rd_back;
    r.tell = rd_tell;
    r.fullread = rd_fullread;
    r.read_frame_body = rd_body;
    r.forget = rd_forget;
    return r;
}();

static void make_frame(std::vector<unsigned char>& s, unsigned long head,
                       int body) {
    s.push_back((unsigned char)(head >> 24));
    s.push_back((unsigned char)(head >> 16));
    s.push_back((unsigned char)(head >> 8));
    s.push_back((unsigned char)head);
    s.insert(s.end(), body, 0);
}

int main() {
    // --- stringbuf ---
    mpg123_string sb, sb2;
    mpg123_init_string(&sb);
    CHECK(sb.p == nullptr && sb.size == 0 && sb.fill == 0);
    CHECK(mpg123_strlen(&sb, 0) == 0);
    CHECK(mpg123_set_string(&sb, "hello") == 1);
    CHECK(sb.fill == 6 && std::strcmp(sb.p, "hello") == 0);
    CHECK(mpg123_add_string(&sb, " world") == 1);
    CHECK(std::strcmp(sb.p, "hello world") == 0 && sb.fill == 12);
    CHECK(mpg123_add_substring(&sb, "XYZabc", 3, 3) == 1);
    CHECK(std::strcmp(sb.p, "hello worldabc") == 0);
    CHECK(mpg123_set_substring(&sb, "0123456789", 2, 4) == 1);
    CHECK(std::strcmp(sb.p, "2345") == 0 && sb.fill == 5);
    CHECK(mpg123_strlen(&sb, 0) == 4);
    CHECK(mpg123_set_string(&sb, "a\xc3\xa9" "b") == 1); // a é b
    CHECK(mpg123_strlen(&sb, 0) == 4);
    CHECK(mpg123_strlen(&sb, 1) == 3);
    mpg123_init_string(&sb2);
    CHECK(mpg123_copy_string(&sb, &sb2) == 1);
    CHECK(sb2.fill == sb.fill && std::memcmp(sb2.p, sb.p, sb.fill) == 0);
    CHECK(mpg123_copy_string(nullptr, &sb2) == 1 && sb2.fill == 0);
    CHECK(mpg123_copy_string(&sb, nullptr) == -1);
    CHECK(mpg123_grow_string(&sb2, 100) == 1 && sb2.size >= 100);
    std::size_t oldsize = sb2.size;
    CHECK(mpg123_grow_string(&sb2, 10) == 1 && sb2.size == oldsize);
    CHECK(mpg123_resize_string(&sb2, 0) == 1);
    CHECK(sb2.p == nullptr && sb2.size == 0 && sb2.fill == 0);
    mpg123_free_string(&sb);
    CHECK(sb.p == nullptr && sb.fill == 0);
    mpg123_free_string(&sb2);

    // --- optimize basics ---
    CHECK(INT123_defdec() == generic);
    CHECK(INT123_decclass(mmx) == mmxsse);
    CHECK(INT123_decclass(sse) == mmxsse);
    CHECK(INT123_decclass(dreidnowext) == mmxsse);
    CHECK(INT123_decclass(x86_64) == mmxsse);
    CHECK(INT123_decclass(neon) == mmxsse);
    CHECK(INT123_decclass(generic) == normal);
    CHECK(INT123_decclass(arm) == normal);
    CHECK(INT123_decclass(autodec) == normal);
    CHECK(INT123_dectype(nullptr) == autodec);
    CHECK(INT123_dectype("") == autodec);
    CHECK(INT123_dectype("generic") == generic);
    CHECK(INT123_dectype("NEON") == neon);
    CHECK(INT123_dectype("x86-64") == x86_64);
    CHECK(INT123_dectype("bogus") == nodec);
    INT123_check_decoders();
    CHECK(mpg123_decoders() == mpg123_supported_decoders());
    CHECK(std::strcmp(mpg123_decoders()[0], "generic") == 0);
    CHECK(mpg123_decoders()[1] == nullptr);
    CHECK(mpg123_current_decoder(nullptr) == nullptr);

    static mpg123_handle fr;
    fr.p.flags = MPG123_QUIET;
    CHECK(INT123_frame_cpu_opt(&fr, "generic") == 1);
    CHECK(fr.cpu_opts.type == generic && fr.cpu_opts.class_ == normal);
    CHECK(std::strcmp(mpg123_current_decoder(&fr), "generic") == 0);
    CHECK(INT123_frame_cpu_opt(&fr, "neon") == 1); // only generic exists
    CHECK(fr.cpu_opts.type == generic);

    // synth_stereo_wrap
    g_synth_calls = 0;
    fr.synth = INT123_synth_1to1;
    double band[32] = {};
    CHECK(synth_stereo_wrap(band, band, &fr) == 0);
    CHECK(g_synth_calls == 2);

    // --- frame params ---
    fr.lsf = 0; fr.lay = 3; fr.bitrate_index = 9; fr.sampling_frequency = 0;
    CHECK(INT123_frame_freq(&fr) == 44100);
    CHECK(INT123_frame_bitrate(&fr) == 128);
    fr.lsf = 1; fr.lay = 2; fr.bitrate_index = 8; fr.sampling_frequency = 4;
    CHECK(INT123_frame_freq(&fr) == 24000);
    CHECK(INT123_frame_bitrate(&fr) == 64);
    fr.lsf = 0; fr.lay = 3; fr.bitrate_index = 9; fr.sampling_frequency = 0;
    CHECK_NEAR(mpg123_tpf(&fr), 1152.0 / 44100.0, 1e-12);
    CHECK(mpg123_tpf(nullptr) == -1);
    CHECK_NEAR(INT123_compute_bpf(&fr), 128 * 144000.0 / 44100.0, 1e-9);
    fr.lay = 1; fr.bitrate_index = 14; // 448 kbps layer1
    CHECK_NEAR(INT123_compute_bpf(&fr), 448 * 48000.0 / 44100.0, 1e-9);
    fr.lay = 9;
    CHECK(INT123_compute_bpf(&fr) == 1.0);
    fr.lay = 3; fr.bitrate_index = 9;

    // position / songlen
    fr.rd = &g_reader;
    fr.num = 10;
    fr.track_frames = 110;
    fr.af.rate = 44100; fr.af.channels = 2;
    fr.af.encoding = MPG123_ENC_SIGNED_16;
    off_t cur = -1, left = -1;
    double curs = -1, lefts = -1;
    CHECK(mpg123_position(&fr, 0, 0, &cur, &left, &curs, &lefts) == MPG123_OK);
    CHECK(cur == 10 && left == 100);
    CHECK_NEAR(curs, 10 * 1152.0 / 44100.0, 1e-9);
    CHECK_NEAR(lefts, 100 * 1152.0 / 44100.0, 1e-9);
    CHECK(mpg123_position(nullptr, 0, 0, nullptr, nullptr, nullptr, nullptr) ==
          MPG123_ERR);
    CHECK(INT123_get_songlen(&fr, 44100 / 1152 * 10) >= 9);
    CHECK(INT123_get_songlen(nullptr, 5) == 0);
    fr.rdat.filelen = -1;
    CHECK(INT123_get_songlen(&fr, -1) == 0);

    // --- ntom ---
    fr.af.rate = 22050;
    fr.num = 0;
    CHECK(INT123_synth_ntom_set_step(&fr) == 0);
    CHECK(fr.ntom_step == 16384); // 22050*32768/44100
    CHECK(fr.ntom_val[0] == 16384 && fr.ntom_val[1] == 16384);
    CHECK(INT123_ntom_val(&fr, 0) == 16384);
    CHECK(INT123_ntom_frame_outsamples(&fr) == 576);
    CHECK(INT123_ntom_frmouts(&fr, 2) == 1152);
    CHECK(INT123_ntom_frmouts(&fr, 0) == 0);
    CHECK(INT123_ntom_ins2outs(&fr, 1152) == 576);
    CHECK(INT123_ntom_ins2outs(&fr, 0) == 0);
    CHECK(INT123_ntom_frameoff(&fr, 576) == 1);
    CHECK(INT123_ntom_frameoff(&fr, 0) == 0);
    INT123_ntom_set_ntom(&fr, 3);
    CHECK(fr.ntom_val[0] == fr.ntom_val[1]);
    fr.af.rate = 0;
    CHECK(INT123_synth_ntom_set_step(&fr) == -1);
    CHECK(fr.err == MPG123_BAD_RATE);
    fr.af.rate = 44100;
    fr.err = MPG123_OK;

    // --- freq_fit ---
    {
        audioformat nf{};
        nf.channels = 2;
        fr.p.down_sample = 0;
        fr.p.force_rate = 0;
        std::memset(fr.p.audio_caps, 0, sizeof(fr.p.audio_caps));
        fr.p.audio_caps[1][7][0] = 1; // stereo, 44100, signed16
        CHECK(freq_fit(&fr, &nf, 0, 2) == 1);
        CHECK(nf.rate == 44100 && nf.encoding == MPG123_ENC_SIGNED_16);
        std::memset(fr.p.audio_caps, 0, sizeof(fr.p.audio_caps));
        fr.p.audio_caps[1][8][1] = 1; // only 48000 unsigned16: ntom fallback
        CHECK(freq_fit(&fr, &nf, 0, 2) == 1);
        CHECK(nf.rate == 48000 && nf.encoding == MPG123_ENC_UNSIGNED_16);
        std::memset(fr.p.audio_caps, 0, sizeof(fr.p.audio_caps));
        CHECK(freq_fit(&fr, &nf, 0, 2) == 0);
    }

    // --- set_pointer quirk ---
    {
        static mpg123_handle f2;
        f2.bsbuf = f2.bsspace[0] + 512;
        f2.bsbufold = f2.bsspace[1] + 512;
        f2.ssize = 32;
        f2.fsizeold = 100;
        std::memset(f2.bsbufold, 0xAB, 200);
        f2.bitindex = 5;
        INT123_set_pointer(&f2, 0);
        CHECK(f2.wordpointer == f2.bsbuf + 32);
        CHECK(f2.bitindex == 5); // QUIRK: not reset when backstep==0
        INT123_set_pointer(&f2, 10);
        CHECK(f2.wordpointer == f2.bsbuf + 22);
        CHECK(f2.bitindex == 0);
        CHECK(f2.wordpointer[0] == 0xAB && f2.wordpointer[9] == 0xAB);
    }

    // --- layer3 init ---
    INT123_init_layer3();
    CHECK_NEAR(INT123_init_layer3_gainpow2(&fr, -210), 1.0, 1e-12);
    CHECK_NEAR(INT123_init_layer3_gainpow2(&fr, -206), 0.5, 1e-12);
    fr.down_sample_sblimit = 32;
    INT123_init_layer3_stuff(&fr, INT123_init_layer3_gainpow2);
    CHECK_NEAR(fr.gainpow2[256 - 210], 1.0, 1e-12);
    CHECK(fr.longLimit[0][22] == 32);
    CHECK(fr.longLimit[0][0] == 1);
    CHECK(fr.shortLimit[0][13] == 32);

    // dct36 / dct12 with zero input -> zero output
    {
        double in[18] = {}, o1[18] = {}, o2[18] = {}, w[36], ts[18 * 32] = {};
        for (int i = 0; i < 36; i++) w[i] = 1.0;
        INT123_dct36(in, o1, o2, w, ts);
        for (double v : o2) CHECK(v == 0.0);
        for (double v : ts) CHECK(v == 0.0);
        double in12[18] = {}, r1[18] = {}, r2[18] = {}, wi[12], ts12[18 * 32] = {};
        for (int i = 0; i < 12; i++) wi[i] = 1.0;
        dct12(in12, r1, r2, wi, ts12);
        for (double v : r2) CHECK(v == 0.0);
        for (double v : ts12) CHECK(v == 0.0);
        // impulse: finite, nonzero somewhere
        in[0] = 1.0;
        INT123_dct36(in, o1, o2, w, ts);
        bool nonzero = false;
        for (double v : ts) { CHECK(std::isfinite(v)); nonzero |= v != 0; }
        CHECK(nonzero);
    }

    // --- scale factors ---
    {
        static mpg123_handle f3;
        unsigned char buf[64];
        std::memset(buf, 0xFF, sizeof(buf));
        f3.wordpointer = buf;
        f3.bitindex = 0;
        gr_info_s gi;
        gi.block_type = 0;
        gi.scfsi = -1;
        gi.scalefac_compress = 15; // slen 4,3
        int scf[39] = {};
        int bits = III_get_scale_factors_1(&f3, scf, &gi, 0, 0);
        CHECK(bits == (4 + 3) * 10 + 4);
        CHECK(scf[0] == 15 && scf[10] == 15 && scf[11] == 7 && scf[20] == 7);
        CHECK(scf[21] == 0);
        // MPEG2 scale factors, all-zero bits
        std::memset(buf, 0, sizeof(buf));
        f3.wordpointer = buf;
        f3.bitindex = 0;
        gi.block_type = 0;
        gi.scalefac_compress = 0;
        std::memset(scf, 0x55, sizeof(scf));
        bits = III_get_scale_factors_2(&f3, scf, &gi, 0);
        CHECK(bits >= 0);
        CHECK(scf[0] == 0);
    }

    // --- set_synth_functions ---
    fr.af.encoding = MPG123_ENC_SIGNED_16;
    fr.af.channels = 2;
    fr.down_sample = 0;
    CHECK(INT123_frame_cpu_opt(&fr, nullptr) == 1);
    CHECK(INT123_set_synth_functions(&fr) == 0);
    CHECK(fr.synth == INT123_synth_1to1);
    CHECK(fr.synth_stereo == synth_stereo_wrap);
    CHECK(fr.synth_mono == INT123_synth_1to1_m2s);
    CHECK(g_buffers_calls >= 1 && g_tables_calls >= 1 && g_layer12_calls >= 1);
    fr.af.encoding = MPG123_ENC_SIGNED_8;
    int conv_before = g_conv_calls;
    CHECK(INT123_set_synth_functions(&fr) == 0);
    CHECK(g_conv_calls == conv_before + 1);
    fr.af.encoding = 0;
    CHECK(INT123_set_synth_functions(&fr) == -1);
    fr.af.encoding = MPG123_ENC_SIGNED_16;
    fr.down_sample = 7;
    CHECK(INT123_set_synth_functions(&fr) == -1);
    fr.down_sample = 0;
    CHECK(INT123_set_synth_functions(&fr) == 0);

    // --- decode_header ---
    {
        static mpg123_handle f4;
        f4.p.flags = MPG123_QUIET;
        CHECK(decode_header(&f4, 0x12345678UL) == 0);
        CHECK(decode_header(&f4, 0xFFFB9000UL) == 1); // MPEG1 L3 128k 44.1k
        CHECK(f4.lay == 3 && f4.lsf == 0 && f4.stereo == 2);
        CHECK(f4.framesize == 413);
        CHECK(f4.ssize == 32);
        CHECK(f4.do_layer == INT123_do_layer3);
        CHECK(decode_header(&f4, 0xFFFB9200UL) == 1); // padding bit
        CHECK(f4.padding == 1 && f4.framesize == 414);
    }

    // --- read_frame + do_layer3 on silent frames ---
    {
        static mpg123_handle f5;
        f5.p.flags = MPG123_QUIET;
        f5.rd = &g_reader;
        f5.rdat.flags = READER_SEEKABLE;
        f5.rdat.filelen = -1;
        f5.num = -1;
        f5.bsbuf = f5.bsspace[0] + 512;
        f5.bsbufold = f5.bsspace[1] + 512;
        f5.down_sample_sblimit = 32;
        INT123_init_layer3_stuff(&f5, INT123_init_layer3_gainpow2);
        f5.af.encoding = MPG123_ENC_SIGNED_16;
        f5.af.channels = 2;
        f5.af.rate = 44100;
        CHECK(INT123_frame_cpu_opt(&f5, nullptr) == 1);
        CHECK(INT123_set_synth_functions(&f5) == 0);

        g_stream.clear();
        make_frame(g_stream, 0xFFFB9000UL, 413);
        make_frame(g_stream, 0xFFFB9000UL, 413);
        g_pos = 0;
        int rva_before = g_rva_calls;
        CHECK(INT123_read_frame(&f5) == 1);
        CHECK(f5.num == 0 && f5.lay == 3 && f5.framesize == 413);
        CHECK(f5.firsthead == 0xFFFB9000UL);
        CHECK(g_rva_calls == rva_before + 1);
        g_synth_calls = 0;
        CHECK(INT123_do_layer3(&f5) == 0);
        // 2 granules x 18 subband rows x 2 channels via wrap
        CHECK(g_synth_calls == 2 * 18 * 2);
        bool allzero = true;
        for (auto& ch : g_hybrid_out)
            for (auto& row : ch)
                for (double v : row) allzero &= (v == 0.0);
        CHECK(allzero);
        CHECK(INT123_read_frame(&f5) == 1);
        CHECK(f5.num == 1);
        CHECK(INT123_do_layer3(&f5) == 0);
        // EOF
        CHECK(INT123_read_frame(&f5) <= 0);
    }

    // --- read_frame: ID3v1 tag then frame; junk resync ---
    {
        static mpg123_handle f6;
        f6.p.flags = MPG123_QUIET;
        f6.rd = &g_reader;
        f6.rdat.flags = 0;
        f6.num = -1;
        f6.bsbuf = f6.bsspace[0] + 512;
        f6.bsbufold = f6.bsspace[1] + 512;
        g_stream.clear();
        // ID3v1 "TAG" + 125 bytes, but firsthead==0 junk search runs
        // first; give a valid frame first to set firsthead, then TAG.
        make_frame(g_stream, 0xFFFB9000UL, 413);
        g_stream.insert(g_stream.end(), {'T', 'A', 'G'});
        g_stream.insert(g_stream.end(), 125, 0);
        make_frame(g_stream, 0xFFFB9000UL, 413);
        g_pos = 0;
        CHECK(INT123_read_frame(&f6) == 1);
        CHECK(INT123_read_frame(&f6) == 1);
        CHECK(f6.metaflags & MPG123_ID3);
        CHECK(f6.num == 1);
    }

    if (failures == 0) std::printf("all L25 mpg123 tests passed\n");
    else std::printf("%d failures\n", failures);
    return failures ? 1 : 0;
}
