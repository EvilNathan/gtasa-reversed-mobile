// Tes host L21_mpg123. Stub externals HANYA di sini (callee chunk lain).
#include "../source/library/mpg123/L21Mpg123.h"

#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Triase host-suite: side-effect di dalam assert() hilang saat
// -DNDEBUG (Release) -> global tak terinisialisasi -> SEGV.
// Paksa assert selalu dievaluasi.
#undef assert
#define assert(cond)                                                     \
    do {                                                                 \
        if (!(cond)) {                                                   \
            std::fprintf(stderr, "ASSERT FAIL %s:%d: %s\n", __FILE__,    \
                         __LINE__, #cond);                               \
            std::abort();                                                \
        }                                                                \
    } while (0)

using namespace l21mpg123;

// ---- stub callee ----
static int g_init_calls = 0;
static int g_read_frame_ret = 0;
static long g_seek_frame_arg = -999;
static int g_bc_add_ret = 0;
static int g_do_layer_calls = 0;

extern "C" {
void INT123_init_layer12() { ++g_init_calls; }
void INT123_init_layer3() { ++g_init_calls; }
void INT123_prepare_decode_tables() { ++g_init_calls; }
void INT123_frame_init_par(Mpg123Handle *mh, Mpg123Pars *pars) {
    std::memset(mh, 0, sizeof(*mh));
    if (pars) mh->p = *pars;
    mh->num = -1;
    mh->track_samples = -1;
    mh->track_frames = -1;
    mh->fresh = 1;
}
void INT123_frame_cpu_opt(Mpg123Handle *mh, const char *) { mh->cpu_type = 1; }
int INT123_dectype(const char *name) {
    return (name && std::strcmp(name, "generic") == 0) ? 1 : 15;
}
int frame_fixed_reset(Mpg123Handle *) { return 0; }
void INT123_frame_exit(Mpg123Handle *) {}
int INT123_open_stream(Mpg123Handle *, const char *, int) { return 0; }
int INT123_frame_output_format(Mpg123Handle *mh) {
    mh->af.rate = 44100; mh->af.channels = 2; mh->af.encsize = 2; mh->af.encoding = 0x10;
    return 1;
}
int INT123_synth_ntom_set_step(Mpg123Handle *mh) { mh->ntom_step = 32768; return 0; }
int INT123_set_synth_functions(Mpg123Handle *) { return 0; }
void INT123_do_rva(Mpg123Handle *) {}
int postprocess_buffer(Mpg123Handle *) { return 0; }
int INT123_read_frame(Mpg123Handle *mh) {
    if (g_read_frame_ret == 1) { ++mh->num; mh->to_decode = 1; }
    return g_read_frame_ret;
}
int bc_add(BufferedReader *, const unsigned char *, std::size_t) { return g_bc_add_ret; }
void INT123_frame_set_seek(Mpg123Handle *mh, long sample) {
    mh->firstframe = sample / 1152;
    mh->ignoreframe = mh->firstframe;
}
void INT123_id3_link(Mpg123Handle *) {}
char *INT123_icy2utf8(const char *s, int) {
    char *p = static_cast<char *>(std::malloc(std::strlen(s) + 1));
    std::strcpy(p, s);
    return p;
}
int mpg123_add_substring(Mpg123String *sb, const char *s, std::size_t, std::size_t n) {
    sb->p = static_cast<char *>(std::malloc(n + 1));
    std::memcpy(sb->p, s, n);
    sb->p[n] = '\0';
    sb->size = n + 1;
    sb->fill = n + 1;
    return 1;
}
int convert_utf16bom(Mpg123String *sb, const unsigned char *, std::size_t n, int) {
    sb->p = static_cast<char *>(std::malloc(2));
    sb->p[0] = 'x'; sb->p[1] = '\0';
    sb->size = 2; sb->fill = n ? 2 : 1;
    return 1;
}
static int reader_init(Mpg123Handle *) { return 0; }
static void reader_close(Mpg123Handle *) {}
static int reader_seek_frame(Mpg123Handle *mh, long frame) {
    g_seek_frame_arg = frame;
    mh->num = frame;
    return 0;
}
static long reader_tell(Mpg123Handle *) { return 4242; }
Reader INT123_readers[3] = {
    {reader_init, reader_close, nullptr, nullptr, nullptr, nullptr, nullptr,
     nullptr, reader_seek_frame, reader_tell, reader_close, reader_close},
    {reader_init, reader_close, nullptr, nullptr, nullptr, nullptr, nullptr,
     nullptr, reader_seek_frame, reader_tell, reader_close, reader_close},
    {reader_init, reader_close, nullptr, nullptr, nullptr, nullptr, nullptr,
     nullptr, reader_seek_frame, reader_tell, reader_close, reader_close},
};
} // extern "C"

static int do_layer_stub(Mpg123Handle *mh) {
    ++g_do_layer_calls;
    mh->buffer.fill = 1152 * 2 * 2;
    std::memset(mh->buffer.data, 0x5a, mh->buffer.fill);
    return 3;
}

int main() {
    // safe_buffer / init / new sebelum init
    assert(mpg123_safe_buffer() == 0x24000);
    int err = -99;
    assert(mpg123_new(nullptr, &err) == nullptr && err == MPG123_NOT_INITIALIZED);
    assert(mpg123_init() == 0 && g_init_calls == 3);
    assert(mpg123_init() == 0 && g_init_calls == 3); // sekali saja
    mpg123_exit();

    Mpg123Handle *mh = mpg123_new("generic", &err);
    assert(mh && err == 0);
    assert(mh->buffer.size == 0x48000 && mh->own_buffer == 1 && mh->decoder_change == 1);
    assert(mpg123_outblock(nullptr) == 0x24000);

    // decoder
    assert(mpg123_decoder(mh, "generic") == 0);
    assert(mpg123_decoder(mh, "nope") == -1 && mh->err == MPG123_BAD_DECODER);
    assert(mpg123_decoder(nullptr, "generic") == -1);

    // param/getparam
    assert(mpg123_param(mh, MPG123_FLAGS, MPG123_GAPLESS, 0) == -1);
    assert(mh->err == MPG123_NO_GAPLESS);
    assert(mpg123_param(mh, MPG123_ADD_FLAGS, MPG123_QUIET, 0) == 0);
    assert(mpg123_param(mh, MPG123_FORCE_RATE, 96001, 0) == -1 && mh->err == MPG123_BAD_RATE);
    assert(mpg123_param(mh, MPG123_FORCE_RATE, -5, 0) == 0); // clamp 0
    long v = -1; double fv = 0;
    assert(mpg123_getparam(mh, MPG123_FORCE_RATE, &v, nullptr) == 0 && v == 0);
    assert(mpg123_param(mh, MPG123_OUTSCALE, 16384, 0) == 0);
    assert(mpg123_getparam(mh, MPG123_OUTSCALE, &v, &fv) == 0 && v == 16384 && fv == 0.5);
    assert(mpg123_param(mh, 8, 1, 0) == -1 && mh->err == MPG123_BAD_PARAM);
    assert(mpg123_param(mh, MPG123_INDEX_SIZE, 10, 0) == -1 && mh->err == MPG123_NO_INDEX);
    assert(mpg123_getparam(mh, MPG123_INDEX_SIZE, &v, nullptr) == 0 && v == 0);
    assert(mpg123_param(mh, MPG123_TIMEOUT, 5, 0) == -1 && mh->err == MPG123_NO_TIMEOUT);
    assert(mpg123_par(nullptr, 0, 0, 0) == MPG123_BAD_PARS);
    assert(mpg123_getstate(mh, 1, &v, &fv) == 0 && v == 0 && fv == 0);
    assert(mpg123_getstate(mh, 9, &v, nullptr) == -1 && mh->err == MPG123_BAD_KEY);

    // eq
    assert(mpg123_eq(mh, 3, 5, 2.0) == 0 && mh->have_eq_settings == 1);
    assert(mpg123_geteq(mh, 1, 5) == 2.0 && mpg123_geteq(mh, 3, 5) == 2.0);
    assert(mpg123_eq(mh, 1, 32, 1.0) == -1 && mh->err == MPG123_BAD_BAND);
    assert(mpg123_eq(mh, 7, 0, 1.0) == -1 && mh->err == MPG123_BAD_CHANNEL);
    assert(mpg123_geteq(nullptr, 1, 0) == -1.0 && mpg123_geteq(mh, 1, 99) == 0.0);

    // open/close/feed/replace
    assert(mpg123_open(mh, "x.mp3") == 0);
    assert(mpg123_open_fd(mh, 7) == 0 && mh->rdat.filept == 7 && mh->rd == &INT123_readers[0]);
    assert(mpg123_open_handle(mh, nullptr) == -1 && mh->err == MPG123_BAD_CUSTOM_IO);
    mh->rdat.r_read_handle = reinterpret_cast<void *>(1);
    assert(mpg123_open_handle(mh, reinterpret_cast<void *>(2)) == 0);
    assert(mh->rdat.flags == 0x40 && mh->rdat.filept == -1);
    assert(mpg123_param(mh, MPG123_ICY_INTERVAL, 100, 0) == 0);
    assert(mpg123_open_feed(mh) == -1); // icy+feed ditolak
    assert(mpg123_open_fd(mh, 7) == 0 && mh->rd == &INT123_readers[1]);
    assert(mh->icy.interval == 100 && mh->icy.next == 100);
    assert(mpg123_param(mh, MPG123_ICY_INTERVAL, 0, 0) == 0);
    assert(mpg123_open_feed(mh) == 0 && mh->rd == &INT123_readers[2]);
    assert(mpg123_replace_reader(mh, reinterpret_cast<void *>(3), reinterpret_cast<void *>(4)) == 0);
    assert(mh->rdat.r_read == reinterpret_cast<void *>(3));
    assert(mpg123_replace_reader_handle(mh, reinterpret_cast<void *>(5),
                                        reinterpret_cast<void *>(6),
                                        reinterpret_cast<void *>(7)) == 0);
    assert(mh->rdat.cleanup_handle == reinterpret_cast<void *>(7));
    assert(mpg123_close(mh) == 0 && mh->rd == nullptr);

    // decode_update + frame decode
    mh->num = 0; mh->lay = 3; mh->sampling_frequency = 0; mh->fresh = 0;
    mh->do_layer = do_layer_stub;
    assert(INT123_decode_update(mh) == 0);
    assert(mh->new_format == 1 && mh->down_sample == 0);
    // Batch48: output stereo -> single=-1 (SINGLE_STEREO),
    // bukan 3 (SINGLE_MIX, hanya output mono).
    assert(mh->outblock == 1152 * 2 * 2 && mh->single == -1);
    long num = -1; unsigned char *audio = nullptr; std::size_t bytes = 0;
    mh->to_decode = 1;
    assert(mpg123_framebyframe_decode(mh, &num, &audio, &bytes) == 0);
    assert(num == 0 && bytes == 4608 && audio[0] == 0x5a && mh->to_decode == 0);
    assert(mpg123_framebyframe_decode(mh, &num, nullptr, &bytes) == MPG123_ERR_NULL);
    assert(mpg123_clip(mh) == 3 && mpg123_clip(mh) == 0 && mpg123_clip(nullptr) == 0);

    // get_next_frame / framebyframe_next / decode_frame
    g_read_frame_ret = 1;
    mh->num = 0; mh->firstframe = 0; mh->header_change = 0; mh->decoder_change = 0;
    mh->new_format = 0;
    assert(mpg123_framebyframe_next(mh) == MPG123_NEW_FORMAT); // decode_update set new_format
    assert(mh->num == 1 && mh->to_decode == 1);
    assert(mpg123_decode_frame(mh, &num, &audio, &bytes) == 0 && bytes == 4608);
    g_read_frame_ret = 0;
    mh->rdat.filepos = mh->rdat.filelen = 100;
    mh->to_decode = 0;
    assert(get_next_frame(mh) == MPG123_DONE && mh->track_frames == mh->num + 1);

    // decode/read/feed
    mh->to_decode = 1; mh->new_format = 0; mh->buffer.fill = 0;
    unsigned char out[8192]; std::size_t done = 0;
    assert(mpg123_read(mh, out, sizeof(out), &done) == MPG123_DONE || done == 4608);
    assert(done == 4608 && out[0] == 0x5a);
    const unsigned char inb[4] = {1, 2, 3, 4};
    assert(mpg123_feed(mh, inb, 4) == 0);
    assert(mpg123_feed(mh, nullptr, 4) == -1 && mh->err == MPG123_NULL_BUFFER);
    g_bc_add_ret = -1;
    assert(mpg123_feed(mh, inb, 4) == -1);
    g_bc_add_ret = 0;

    // getformat/timeframe/tell
    long rate = 0; int ch = 0, enc = 0;
    mh->to_decode = 1;
    assert(mpg123_getformat(mh, &rate, &ch, &enc) == 0 && rate == 44100 && ch == 2);
    assert(mpg123_timeframe(mh, 1.0) == 38); // 44100/1152 = 38.28
    mh->num = 10; mh->firstframe = 0; mh->to_decode = 0; mh->buffer.fill = 0;
    assert(mpg123_tell(mh) == 11 * 1152);
    assert(mpg123_tellframe(mh) == 11);
    mh->rd = &INT123_readers[0];
    assert(mpg123_tell_stream(mh) == 4242);
    assert(mpg123_tell(nullptr) == -1 && mpg123_tellframe(nullptr) == -1);

    // seek/scan/do_the_seek/seek_frame/feedseek/length
    mh->rd = &INT123_readers[0];
    mh->rdat.flags = 4;
    mh->track_frames = 100; mh->track_samples = 100 * 1152;
    assert(mpg123_length(mh) == 100 * 1152);
    assert(mpg123_seek(mh, 1152 * 5, 0) == 6 * 1152); // to_decode=0 -> tell frame berikut
    assert(g_seek_frame_arg == 5);
    assert(mpg123_seek(mh, 0, 9) == -1 && mh->err == MPG123_BAD_WHENCE);
    mh->p.preframes = 1; // default asli dari frame_init_par (extern)
    assert(mpg123_seek_frame(mh, 20, 0) == 20);
    long input_offset = -1;
    mh->p.flags |= MPG123_FUZZY;
    mh->mean_framesize = 100.0; mh->audio_start = 0;
    mh->rdat.buffer.size = 1000; mh->rdat.buffer.streampos = 0;
    assert(mpg123_feedseek(mh, 1152 * 3, 0, &input_offset) >= 0);
    assert(input_offset == 1000 && mh->rdat.buffer.pos == 300);
    assert(mpg123_feedseek(mh, 0, 0, nullptr) == -1 && mh->err == MPG123_NULL_POINTER);
    mh->num = 0; mh->to_decode = 1; g_read_frame_ret = 1;
    // scan: seek 0 lalu baca sampai read_frame != 1
    struct ScanGuard { ~ScanGuard() {} };
    // batasi: read_frame stub selalu 1 -> ganti setelah 3 panggilan via num
    // (stub sederhana: pakai track lewat lambda tak bisa; set ret 0 sesudah)
    g_read_frame_ret = 0;
    assert(mpg123_scan(mh) == 0 && mh->track_frames == 1 && mh->track_samples == 1152);
    mh->rdat.flags = 0;
    assert(mpg123_scan(mh) == -1 && mh->err == MPG123_NO_SEEK);
    assert(mpg123_set_filesize(mh, 12345) == 0 && mh->rdat.filelen == 12345);

    // meta/id3/icy/index
    assert(mpg123_meta_check(nullptr) == 0);
    mh->metaflags = 1; mh->rdat.flags = 2;
    unsigned char *v1 = nullptr; Mpg123Id3v2 *v2 = nullptr;
    assert(mpg123_id3(mh, &v1, &v2) == 0 && v1 == mh->id3buf && v2 == &mh->id3v2);
    assert(mh->metaflags == 2);
    mh->metaflags = 4; mh->icy.data = const_cast<char *>("icy!");
    char *icy = nullptr;
    assert(mpg123_icy(mh, &icy) == 0 && icy && std::strcmp(icy, "icy!") == 0);
    assert(mh->metaflags == 8);
    mh->icy.data = nullptr;
    assert(mpg123_icy(mh, nullptr) == -1 && mh->err == MPG123_NULL_POINTER);
    char *u = mpg123_icy2utf8("abc");
    assert(u && std::strcmp(u, "abc") == 0);
    std::free(u);
    assert(mpg123_enc_from_id3(0) == 2 && mpg123_enc_from_id3(3) == 1);
    assert(mpg123_enc_from_id3(9) == 0);
    long *offsets = reinterpret_cast<long *>(1); long step = 9; std::size_t fill = 9;
    assert(mpg123_index(mh, &offsets, &step, &fill) == 0);
    assert(offsets == nullptr && step == 0 && fill == 0);
    assert(mpg123_index(mh, nullptr, &step, &fill) == -1 && mh->err == MPG123_BAD_INDEX_PAR);
    assert(mpg123_set_index(mh, nullptr, 0, 0) == -1 && mh->err == MPG123_MISSING_FEATURE);

    // store_utf8
    Mpg123String sb = {nullptr, 0, 0};
    const unsigned char latin[] = {'a', 0xe9, 'b'};
    assert(mpg123_store_utf8(&sb, 2, latin, 3) == 1);
    assert(sb.fill == 5 && std::memcmp(sb.p, "a\xc3\xa9" "b", 5) == 0);
    const unsigned char utf8[] = {0, 0, 'h', 'i'};
    assert(mpg123_store_utf8(&sb, 1, utf8, 4) == 1 && std::strcmp(sb.p, "hi") == 0);
    const unsigned char icy_s[] = {'x', 'y', 0};
    assert(mpg123_store_utf8(&sb, 3, icy_s, 3) == 1 && std::strcmp(sb.p, "xy") == 0);
    assert(mpg123_store_utf8(&sb, 99, utf8, 4) == 0 && sb.p == nullptr);

    // strerror/errcode/delete
    assert(std::strcmp(mpg123_plain_strerror(0), "No error... (code 0)") == 0);
    assert(std::strcmp(mpg123_plain_strerror(-12), "Message: I am done with this track.") == 0);
    assert(std::strcmp(mpg123_plain_strerror(999), "I have no idea - an unknown error code!") == 0);
    mh->err = MPG123_BAD_HANDLE;
    assert(mpg123_errcode(mh) == 10 && mpg123_errcode(nullptr) == 10);
    assert(std::strcmp(mpg123_strerror(nullptr), "Invalid mpg123 handle. (code 10)") == 0);
    mpg123_delete(mh);
    mpg123_delete(nullptr);

    std::printf("test_lib_l21_mpg123: OK\n");
    return 0;
}
