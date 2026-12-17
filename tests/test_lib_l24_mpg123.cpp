// Host tests for L24_mpg123 (reversed, not device-verified).
#undef NDEBUG
#include "../source/library/mpg123/L24MpgFormat.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- externals stubbed in test only ----
static int g_freq_fit_calls = 0;
static int g_freq_fit_result = 0;
extern "C" int freq_fit(void *, void *af, int, int) {
    ++g_freq_fit_calls;
    if (g_freq_fit_result) {
        char *a = static_cast<char *>(af);
        *reinterpret_cast<int *>(a) = 0xd0;
        *reinterpret_cast<long *>(a + 0x10) = 44100;
    }
    return g_freq_fit_result;
}
extern "C" void INT123_dct64(double *out0, double *out1,
                             double *bandPtr) {
    // Deterministic: spread bandPtr[0] so window sums are
    // computable: out0[i]=bandPtr[0], out1[i]=bandPtr[0].
    for (int i = 0; i < 64; ++i) {
        out0[i] = bandPtr[0];
        out1[i] = bandPtr[0];
    }
}

namespace {
template <typename T> T &At(void *b, std::size_t o) {
    return *reinterpret_cast<T *>(static_cast<char *>(b) + o);
}
struct Handle {
    std::vector<unsigned char> mem = std::vector<unsigned char>(0xb820, 0);
    void *p() { return mem.data(); }
};
struct Str {
    char *p = nullptr;
    std::size_t size = 0, fill = 0;
};
} // namespace

int main() {
    // rates / encodings / encsize
    const long *rates; std::size_t n;
    mpg123_rates(&rates, &n);
    CHECK(n == 9 && rates[0] == 8000 && rates[7] == 44100);
    mpg123_rates(nullptr, nullptr);
    const int *encs;
    mpg123_encodings(&encs, &n);
    CHECK(n == 11 && encs[0] == 0xd0 && encs[10] == 0x8);
    CHECK(mpg123_encsize(0xd0) == 2);
    CHECK(mpg123_encsize(0x60) == 2);
    CHECK(mpg123_encsize(0x5080) == 3);
    CHECK(mpg123_encsize(0x200) == 4);
    CHECK(mpg123_encsize(0x1180) == 4);
    CHECK(mpg123_encsize(0x400) == 8);
    CHECK(mpg123_encsize(0x82) == 1);
    CHECK(mpg123_encsize(0) == 0);

    // fmt none/all/format/support
    Handle h;
    void *fmt = static_cast<char *>(h.p()) + 0xb578;
    At<long>(h.p(), 0xb580) = 0x20; // quiet
    CHECK(mpg123_fmt_none(nullptr) == 25);
    CHECK(mpg123_format_none(nullptr) == -1);
    CHECK(mpg123_format_all(h.p()) == 0);
    CHECK(mpg123_format_support(h.p(), 44100, 0xd0) == 3);
    CHECK(mpg123_format_support(h.p(), 44100, 0x200) == 0); // quirk
    CHECK(mpg123_format_support(h.p(), 12345, 0xd0) == 0);
    CHECK(mpg123_format_none(h.p()) == 0);
    CHECK(mpg123_format_support(h.p(), 44100, 0xd0) == 0);
    CHECK(mpg123_format(h.p(), 44100, 1, 0xd0) == 0);
    CHECK(mpg123_format_support(h.p(), 44100, 0xd0) == 1);
    CHECK(mpg123_format(h.p(), 44100, 2, 0x60) == 0);
    CHECK(mpg123_format_support(h.p(), 44100, 0x60) == 2);
    CHECK(mpg123_format(h.p(), 44100, 0, 0xd0) == -1);
    CHECK(At<int>(h.p(), 0xb6c8) == 2);
    CHECK(mpg123_format(h.p(), 9999, 3, 0xd0) == -1);
    CHECK(At<int>(h.p(), 0xb6c8) == 3);
    CHECK(mpg123_fmt(fmt, 48000, 3, 0x7fff) == 0);
    CHECK(mpg123_fmt_support(fmt, 48000, 0x400) == 3);
    CHECK(mpg123_fmt_support(nullptr, 48000, 0xd0) == 0);

    // invalidate + storage math
    unsigned char af[0x18] = {};
    At<int>(af, 0) = 0xd0; At<int>(af, 4) = 2;
    At<int>(af, 8) = 2; At<long>(af, 0x10) = 44100;
    INT123_invalidate_format(af);
    CHECK(At<int>(af, 0) == 0 && At<int>(af, 8) == 0 &&
          At<long>(af, 0x10) == 0 && At<int>(af, 4) == 2);
    At<int>(h.p(), 0xb478) = 0x5080;
    At<int>(h.p(), 0xb47c) = 3;
    At<int>(h.p(), 0xb480) = 2;
    CHECK(samples_to_storage(h.p(), 10) == 80); // 24bit in 4B
    CHECK(INT123_samples_to_bytes(h.p(), 10) == 60);
    CHECK(INT123_bytes_to_samples(h.p(), 60) == 10);

    // postprocess: unsigned16, unsigned24, signed24
    unsigned char buf[16];
    At<unsigned char *>(h.p(), 0xb458) = buf;
    At<int>(h.p(), 0xb478) = 0x60;
    std::uint16_t u16[2] = {0, 0xffff};
    std::memcpy(buf, u16, 4);
    At<long>(h.p(), 0xb468) = 4;
    postprocess_buffer(h.p());
    std::memcpy(u16, buf, 4);
    CHECK(u16[0] == 0x8000 && u16[1] == 0x7fff);
    At<int>(h.p(), 0xb478) = 0x6000;
    std::uint32_t w = 0x12345678;
    std::memcpy(buf, &w, 4);
    At<long>(h.p(), 0xb468) = 4;
    postprocess_buffer(h.p());
    CHECK(At<long>(h.p(), 0xb468) == 3);
    CHECK(buf[0] == 0x56 && buf[1] == 0x34 && buf[2] == 0x92);
    At<int>(h.p(), 0xb478) = 0x5080;
    std::memcpy(buf, &w, 4);
    At<long>(h.p(), 0xb468) = 4;
    postprocess_buffer(h.p());
    CHECK(buf[0] == 0x56 && buf[1] == 0x34 && buf[2] == 0x12);

    // frame_output_format: forced rate path
    Handle h2;
    At<long>(h2.p(), 0xb580) = 0x20; // quiet
    At<long>(h2.p(), 0xb588) = 44100;
    At<int>(h2.p(), 0x9410) = 2;
    CHECK(mpg123_format_all(h2.p()) == 0);
    CHECK(INT123_frame_output_format(h2.p()) == 1);
    CHECK(At<int>(h2.p(), 0xb478) == 0xd0);
    CHECK(At<int>(h2.p(), 0xb47c) == 2);
    CHECK(INT123_frame_output_format(h2.p()) == 0); // unchanged
    mpg123_format_none(h2.p());
    CHECK(INT123_frame_output_format(h2.p()) == -1);
    CHECK(At<int>(h2.p(), 0xb6c8) == 1);
    // freq_fit path
    At<long>(h2.p(), 0xb588) = 0;
    At<int>(h2.p(), 0xb480) = 1;
    g_freq_fit_result = 1;
    CHECK(INT123_frame_output_format(h2.p()) == 1);
    CHECK(At<long>(h2.p(), 0xb488) == 44100);
    g_freq_fit_result = 0;

    // ID3 strings
    Str sb;
    convert_latin1(&sb, reinterpret_cast<const unsigned char *>("caf\xe9"),
                   4, 0);
    CHECK(sb.fill == 6 && std::strcmp(sb.p, "caf\xc3\xa9") == 0);
    convert_utf8(&sb, reinterpret_cast<const unsigned char *>("abc"), 3, 0);
    CHECK(sb.fill == 4 && std::strcmp(sb.p, "abc") == 0);
    const unsigned char utf16le[] = {0xff, 0xfe, 'A', 0, 0xe9, 0};
    convert_utf16bom(&sb, utf16le, sizeof(utf16le), 0);
    CHECK(std::strcmp(sb.p, "A\xc3\xa9") == 0);
    const unsigned char utf16be[] = {0, 'A', 0xd8, 0x3d, 0xde, 0x00};
    convert_utf16bom(&sb, utf16be, sizeof(utf16be), 0);
    CHECK(std::strcmp(sb.p, "A\xf0\x9f\x98\x80") == 0);
    const unsigned char *bp = utf16le;
    std::size_t bs = sizeof(utf16le);
    CHECK(check_bom(&bp, &bs) == -1 && bs == 4);
    // store plain vs encoded
    store_id3_text(&sb, reinterpret_cast<const unsigned char *>("xy"), 2,
                   0, 1);
    CHECK(sb.fill == 2 && sb.p[0] == 'x');
    const unsigned char enc0[] = {0, 'H', 'i'};
    store_id3_text(&sb, enc0, 3, 0, 0);
    CHECK(std::strcmp(sb.p, "Hi") == 0);
    INT123_id3_to_utf8(&sb, 9, enc0, 3, 0); // unknown encoding
    CHECK(sb.p == nullptr && sb.fill == 0);

    // parse_new_id3 with fake reader
    struct Reader {
        void *vt[8];
        const unsigned char *data;
        std::size_t pos, len;
    };
    static Reader reader;
    static auto read_fn = [](void *fr, void *dst, long count) -> int {
        (void)fr;
        if (reader.pos + count > reader.len) return -1;
        std::memcpy(dst, reader.data + reader.pos, count);
        reader.pos += count;
        return static_cast<int>(count);
    };
    static auto skip_fn = [](void *, long count) -> int {
        reader.pos += count;
        return 1;
    };
    reader.vt[0x28 / 8] = reinterpret_cast<void *>(+skip_fn);
    reader.vt[0x30 / 8] = reinterpret_cast<void *>(+read_fn);
    // Tag body: TIT2 (enc0 "Title") + COMM (enc0 eng "" "Hi")
    std::vector<unsigned char> tag;
    auto add_frame = [&](const char *id,
                         std::vector<unsigned char> payload) {
        tag.insert(tag.end(), id, id + 4);
        std::size_t s = payload.size();
        tag.push_back(0); tag.push_back(0);
        tag.push_back(static_cast<unsigned char>(s >> 8));
        tag.push_back(static_cast<unsigned char>(s));
        tag.push_back(0); tag.push_back(0);
        tag.insert(tag.end(), payload.begin(), payload.end());
    };
    add_frame("TIT2", {0, 'T', 'i', 't', 'l', 'e'});
    add_frame("COMM", {0, 'e', 'n', 'g', 0, 'H', 'i'});
    std::vector<unsigned char> stream = {0, 0}; // rev, flags
    std::size_t ts = tag.size();
    stream.push_back(static_cast<unsigned char>((ts >> 21) & 0x7f));
    stream.push_back(static_cast<unsigned char>((ts >> 14) & 0x7f));
    stream.push_back(static_cast<unsigned char>((ts >> 7) & 0x7f));
    stream.push_back(static_cast<unsigned char>(ts & 0x7f));
    stream.insert(stream.end(), tag.begin(), tag.end());
    Handle h3;
    At<long>(h3.p(), 0xb580) = 0x20; // quiet
    At<void *>(h3.p(), 0xb4c8) = &reader;
    reader.data = stream.data();
    reader.pos = 0;
    reader.len = stream.size();
    INT123_init_id3(h3.p());
    CHECK(INT123_parse_new_id3(h3.p(), 3) == 1);
    INT123_id3_link(h3.p());
    Str *title = At<Str *>(h3.p(), 0xb770);
    CHECK(title && std::strcmp(title->p, "Title") == 0);
    Str *comment = At<Str *>(h3.p(), 0xb798);
    CHECK(comment && std::strcmp(comment->p, "Hi") == 0);
    INT123_reset_id3(h3.p());
    CHECK(At<void *>(h3.p(), 0xb7b0) == nullptr);
    INT123_exit_id3(h3.p());

    // synth smoke: zero decwin -> zero samples, fill grows
    Handle h4;
    std::vector<double> decwin(1024, 0.0);
    std::vector<double> hist0(1024, 0.0), hist1(1024, 0.0);
    std::vector<unsigned char> out(8192, 0xaa);
    At<double *>(h4.p(), 0x4830) = hist0.data();
    At<double *>(h4.p(), 0x4838) = hist1.data();
    At<double *>(h4.p(), 0x4840) = hist0.data();
    At<double *>(h4.p(), 0x4848) = hist1.data();
    At<double *>(h4.p(), 0x4870) = decwin.data();
    At<unsigned char *>(h4.p(), 0xb458) = out.data();
    At<long>(h4.p(), 0xb468) = 0;
    At<int>(h4.p(), 0x485c) = 0;
    double band[32] = {};
    band[0] = 100.0;
    CHECK(INT123_synth_1to1(band, 0, h4.p(), 1) == 0);
    CHECK(At<long>(h4.p(), 0xb468) == 128);
    CHECK(At<int>(h4.p(), 0x485c) == 15); // bo advanced
    // clipping: decwin all 1, hist from dct = band[0] huge
    std::fill(decwin.begin(), decwin.end(), 1.0);
    band[0] = 1e6;
    At<long>(h4.p(), 0xb468) = 0;
    int clip = INT123_synth_1to1(band, 0, h4.p(), 1);
    CHECK(clip > 0);
    // other variants fill sizes
    At<long>(h4.p(), 0xb468) = 0;
    INT123_synth_2to1(band, 0, h4.p(), 1);
    CHECK(At<long>(h4.p(), 0xb468) == 64);
    static unsigned char table[16384];
    std::memset(table, 0x80, sizeof(table));
    At<unsigned char *>(h4.p(), 0x4ab0) = table + 8192;
    At<long>(h4.p(), 0xb468) = 0;
    INT123_synth_4to1_8bit(band, 0, h4.p(), 1);
    CHECK(At<long>(h4.p(), 0xb468) == 16);
    At<long>(h4.p(), 0xb468) = 0;
    INT123_synth_1to1_8bit(band, 0, h4.p(), 1);
    CHECK(At<long>(h4.p(), 0xb468) == 64);
    CHECK(out[0] == 0x80);
    At<long>(h4.p(), 0xb468) = 0;
    INT123_synth_1to1_real(band, 0, h4.p(), 1);
    CHECK(At<long>(h4.p(), 0xb468) == 512);
    At<long>(h4.p(), 0xb468) = 0;
    INT123_synth_1to1_s32(band, 0, h4.p(), 1);
    CHECK(At<long>(h4.p(), 0xb468) == 256);
    // ntom: step 0x8000 -> every sum written once
    At<int>(h4.p(), 0x91d0) = 0x8000;
    At<long>(h4.p(), 0x91c0) = 0;
    At<long>(h4.p(), 0xb468) = 0;
    INT123_synth_ntom(band, 0, h4.p(), 1);
    CHECK(At<long>(h4.p(), 0xb468) == 128);
    // ntom step 0x4000 -> half
    At<int>(h4.p(), 0x91d0) = 0x4000;
    At<long>(h4.p(), 0x91c0) = 0;
    At<long>(h4.p(), 0xb468) = 0;
    INT123_synth_ntom(band, 0, h4.p(), 1);
    CHECK(At<long>(h4.p(), 0xb468) == 64);
    // mono + m2s
    At<int>(h4.p(), 0x91d0) = 0x8000;
    At<long>(h4.p(), 0x91c0) = 0;
    At<long>(h4.p(), 0xb468) = 0;
    INT123_synth_ntom_mono(band, h4.p());
    CHECK(At<long>(h4.p(), 0xb468) == 64);
    At<long>(h4.p(), 0x91c0) = 0;
    At<long>(h4.p(), 0xb468) = 0;
    INT123_synth_ntom_m2s(band, h4.p());
    CHECK(At<long>(h4.p(), 0xb468) == 128);
    CHECK(std::memcmp(out.data(), out.data() + 2, 2) == 0);
    // remaining ntom variants smoke
    At<long>(h4.p(), 0x91c0) = 0;
    At<long>(h4.p(), 0xb468) = 0;
    INT123_synth_ntom_real_mono(band, h4.p());
    CHECK(At<long>(h4.p(), 0xb468) == 256);
    At<long>(h4.p(), 0x91c0) = 0;
    At<long>(h4.p(), 0xb468) = 0;
    INT123_synth_ntom_s32_m2s(band, h4.p());
    CHECK(At<long>(h4.p(), 0xb468) == 256);
    At<long>(h4.p(), 0x91c0) = 0;
    At<long>(h4.p(), 0xb468) = 0;
    INT123_synth_ntom_8bit_mono(band, h4.p());
    CHECK(At<long>(h4.p(), 0xb468) == 32);

    if (failures == 0) std::printf("ALL OK\n");
    return failures ? 1 : 0;
}
