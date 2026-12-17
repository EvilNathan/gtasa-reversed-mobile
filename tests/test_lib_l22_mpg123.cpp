// Host tests for L22_mpg123 readers.c (reversed, not verified).
// External INT123_read_frame is stubbed here only.
#include "../source/library/mpg123/L22MpgReaders.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <unistd.h>

static int g_failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++g_failures;                                               \
        }                                                               \
    } while (0)

// --- stub: INT123_read_frame (nonzero = frame read, TERAMATI) ---
static int g_read_frame_calls = 0;
static int g_read_frame_ret = 1;
extern "C" int INT123_read_frame(L22MpgHandle* mh) {
    ++g_read_frame_calls;
    if (g_read_frame_ret != 0)
        mh->num += 1;
    return g_read_frame_ret;
}

using HandlePtr = std::unique_ptr<L22MpgHandle, decltype(&std::free)>;
static HandlePtr make_handle() {
    void* p = std::calloc(1, sizeof(L22MpgHandle));
    auto* mh = (L22MpgHandle*)p;
    mh->p.flags = L22_MPG123_QUIET;
    return HandlePtr(mh, &std::free);
}

// --- scripted byte source for fdread / rdat.fullread ---
struct Source {
    const unsigned char* data;
    ssize_t size;
    ssize_t pos;
    ssize_t chunk; // max per call, 0 = unlimited
};
static Source g_src;
static ssize_t src_read(L22MpgHandle*, void* buf, std::size_t count) {
    ssize_t avail = g_src.size - g_src.pos;
    if (avail <= 0)
        return 0;
    ssize_t n = (ssize_t)count < avail ? (ssize_t)count : avail;
    if (g_src.chunk > 0 && n > g_src.chunk)
        n = g_src.chunk;
    std::memcpy(buf, g_src.data + g_src.pos, (std::size_t)n);
    g_src.pos += n;
    return n;
}
static ssize_t src_fullread(L22MpgHandle* mh, unsigned char* buf, ssize_t count) {
    return src_read(mh, buf, (std::size_t)count);
}

// --- fake iohandle callbacks ---
struct FakeIo {
    const unsigned char* data;
    off_t size;
    off_t pos;
    int cleaned;
    bool seekable;
};
static ssize_t fake_read_handle(void* h, void* buf, std::size_t count) {
    auto* io = (FakeIo*)h;
    off_t avail = io->size - io->pos;
    if (avail <= 0)
        return 0;
    ssize_t n = (ssize_t)count < avail ? (ssize_t)count : avail;
    std::memcpy(buf, io->data + io->pos, (std::size_t)n);
    io->pos += n;
    return n;
}
static off_t fake_lseek_handle(void* h, off_t offset, int whence) {
    auto* io = (FakeIo*)h;
    if (!io->seekable)
        return -1;
    off_t base = whence == SEEK_SET ? 0 : whence == SEEK_CUR ? io->pos : io->size;
    io->pos = base + offset;
    return io->pos;
}
static void fake_cleanup(void* h) { ((FakeIo*)h)->cleaned += 1; }

static void test_bc_add_and_feed() {
    auto mh = make_handle();
    CHECK(INT123_open_feed(mh.get()) == 0);
    CHECK(mh->rdat.flags & L22_READER_BUFFERED);
    const unsigned char* msg = (const unsigned char*)"hello world!";
    CHECK(INT123_feed_more(mh.get(), msg, 12) == 0);
    CHECK(mh->rdat.buffer.size == 12);
    CHECK(mh->rdat.buffer.first->alloc == 4096); // min alloc
    unsigned char buf[32] = {};
    // Need more than buffered: pos resets to firstpos, returns -10.
    CHECK(mh->rd->fullread(mh.get(), buf, 20) == -10);
    CHECK(mh->rdat.buffer.pos == 0);
    unsigned long head = 0;
    CHECK(mh->rd->head_read(mh.get(), &head) == 1);
    CHECK(head == 0x68656c6cUL); // "hell"
    CHECK(mh->rd->head_shift(mh.get(), &head) == 1);
    CHECK(head == 0x656c6c6fUL); // "ello"
    CHECK(feed_skip_bytes(mh.get(), 2) == 7);
    CHECK(feed_back_bytes(mh.get(), 3) == 0);
    CHECK(mh->rdat.buffer.pos == 4);
    CHECK(feed_back_bytes(mh.get(), 99) == -1);
    CHECK(feed_skip_bytes(mh.get(), -1) == -1);
    CHECK(feed_skip_bytes(mh.get(), 99) == -10);
    CHECK(mh->rdat.buffer.pos == mh->rdat.buffer.firstpos);
    CHECK(feed_seek_frame(mh.get(), 0) == -1);
    // set_pos inside buffer: quirk return is buffer end.
    mh->rdat.buffer.fileoff = 100;
    CHECK(INT123_feed_set_pos(mh.get(), 105) == 112);
    CHECK(mh->rdat.buffer.pos == 5);
    // set_pos outside: chain dropped, fileoff = pos.
    CHECK(INT123_feed_set_pos(mh.get(), 500) == 500);
    CHECK(mh->rdat.buffer.first == nullptr);
    CHECK(mh->rdat.buffer.fileoff == 500);
    CHECK(generic_tell(mh.get()) == 500);
    // forget drops consumed buffies.
    CHECK(INT123_feed_more(mh.get(), msg, 12) == 0);
    mh->rdat.buffer.pos = 12;
    buffered_forget(mh.get());
    CHECK(mh->rdat.buffer.first == nullptr);
    CHECK(mh->rdat.buffer.last == nullptr);
    CHECK(mh->rdat.buffer.fileoff == 512);
    CHECK(mh->rdat.filepos == 512);
    mh->rd->close(mh.get());
}

static void test_feed_partial_and_bad() {
    auto mh = make_handle();
    CHECK(INT123_open_feed(mh.get()) == 0);
    const unsigned char* msg = (const unsigned char*)"abcd";
    CHECK(INT123_feed_more(mh.get(), msg, 4) == 0);
    mh->rdat.buffer.size = 100; // corrupt: chain shorter than size
    unsigned char buf[64] = {};
    CHECK(feed_read(mh.get(), buf, 50) == -1);
    mh->rd->close(mh.get());

    INT123_open_bad(mh.get());
    unsigned long head = 0;
    CHECK(mh->rd->init(mh.get()) == -1 && mh->err == 0x18);
    CHECK(mh->rd->fullread(mh.get(), buf, 4) == -1 && mh->err == 0x18);
    CHECK(mh->rd->head_read(mh.get(), &head) == -1);
    CHECK(mh->rd->head_shift(mh.get(), &head) == -1);
    CHECK(mh->rd->skip_bytes(mh.get(), 1) == -1);
    CHECK(mh->rd->read_frame_body(mh.get(), buf, 4) == -1);
    CHECK(mh->rd->back_bytes(mh.get(), 1) == -1);
    CHECK(mh->rd->seek_frame(mh.get(), 1) == -1);
    CHECK(mh->rd->tell(mh.get()) == -1);
    mh->rd->rewind(mh.get());
    mh->rd->close(mh.get());
    CHECK(mh->rd->forget == nullptr);
}

static void test_plain_and_generic() {
    auto mh = make_handle();
    const unsigned char* data = (const unsigned char*)"0123456789";
    g_src = {data, 10, 0, 3}; // 3 bytes per fdread call
    mh->rdat.fdread = src_read;
    unsigned char buf[16] = {};
    CHECK(plain_fullread(mh.get(), buf, 10) == 10);
    CHECK(std::memcmp(buf, data, 10) == 0);
    CHECK(mh->rdat.filepos == 10);
    CHECK(plain_fullread(mh.get(), buf, 0) == 0);
    // generic_read_frame_body returns size on success (TERAMATI).
    INT123_open_feed(mh.get());
    CHECK(INT123_feed_more(mh.get(), data, 10) == 0);
    CHECK(generic_read_frame_body(mh.get(), buf, 6) == 6);
    CHECK(generic_read_frame_body(mh.get(), buf, 6) == -10);
    mh->rd->close(mh.get());
    // plain_read handle mode without callback fails.
    mh->rdat.flags = L22_READER_HANDLE;
    mh->rdat.r_read_handle = nullptr;
    CHECK(plain_read(mh.get(), buf, 1) == -1);
    CHECK(nix_lseek(0, 0, SEEK_SET) == -1);
    CHECK(posix_read(-1, buf, 1) == -1);
    CHECK(posix_lseek(-1, 0, SEEK_SET) == -1);
}

static void test_icy() {
    auto mh = make_handle();
    mh->p.icy_interval = 4;
    // "abcd" + len=1 + 16 meta bytes + "efgh" + len=0 + "ij"
    unsigned char stream[64];
    std::memcpy(stream, "abcd", 4);
    stream[4] = 1;
    std::memset(stream + 5, 'M', 16);
    std::memcpy(stream + 21, "efgh", 4);
    stream[25] = 0;
    std::memcpy(stream + 26, "ij", 2);
    FakeIo io{stream, 28, 0, 0, false};
    mh->rdat.r_read_handle = fake_read_handle;
    mh->rdat.r_lseek_handle = fake_lseek_handle;
    mh->rdat.cleanup_handle = fake_cleanup;
    CHECK(INT123_open_stream_handle(mh.get(), &io) == 0);
    CHECK(mh->icy.interval == 4 && mh->icy.next == 4);
    unsigned char buf[16] = {};
    CHECK(mh->rd->fullread(mh.get(), buf, 8) == 8);
    CHECK(std::memcmp(buf, "abcdefgh", 8) == 0);
    CHECK(mh->icy.data != nullptr);
    CHECK(std::strlen(mh->icy.data) == 16);
    CHECK(mh->metaflags & 0x04);
    CHECK(mh->rd->fullread(mh.get(), buf, 2) == 2);
    CHECK(std::memcmp(buf, "ij", 2) == 0);
    mh->rd->close(mh.get());
    CHECK(io.cleaned == 1);
    CHECK(mh->rdat.iohandle == nullptr);
    // open_feed rejects icy interval.
    CHECK(INT123_open_feed(mh.get()) == -1);
}

static void test_buffered_fullread() {
    auto mh = make_handle();
    INT123_open_bad(mh.get());
    mh->rdat.flags = L22_READER_BUFFERED;
    mh->rdat.fullread = src_fullread;
    const unsigned char* data = (const unsigned char*)"abcdef";
    g_src = {data, 6, 0, 0};
    unsigned char buf[8192] = {};
    // Short read = EOF: count clamped to available.
    CHECK(buffered_fullread(mh.get(), buf, 10) == 6);
    CHECK(std::memcmp(buf, "abcdef", 6) == 0);
    stream_close(mh.get());
    CHECK(mh->rdat.buffer.first == nullptr);
    // Fill loop across the 4096 tmp boundary.
    auto mh2 = make_handle();
    INT123_open_bad(mh2.get());
    mh2->rdat.flags = L22_READER_BUFFERED;
    mh2->rdat.fullread = src_fullread;
    static unsigned char big[5000];
    for (int i = 0; i < 5000; ++i)
        big[i] = (unsigned char)(i & 0xff);
    g_src = {big, 5000, 0, 0};
    CHECK(buffered_fullread(mh2.get(), buf, 4500) == 4500);
    CHECK(std::memcmp(buf, big, 4500) == 0);
    CHECK(mh2->rdat.buffer.size == 5000);
    CHECK(mh2->rdat.buffer.pos == 4500);
    // Cleanup chain via stream_close directly.
    stream_close(mh2.get());
    CHECK(mh2->rdat.buffer.first == nullptr);
}

static char g_tmp_path[] = "/tmp/l22_mpg123_testXXXXXX";
static void make_temp_file() {
    int fd = mkstemp(g_tmp_path);
    unsigned char data[300];
    std::memset(data, 'x', sizeof(data));
    std::memcpy(data + 172, "TAG", 3);
    ssize_t w = ::write(fd, data, sizeof(data));
    (void)w;
    ::close(fd);
}

static void test_open_stream_seekable() {
    make_temp_file();
    auto mh = make_handle();
    CHECK(INT123_open_stream(mh.get(), g_tmp_path, -1) == 0);
    CHECK(mh->rdat.filelen == 172); // 300 - 128 ID3v1 tag
    CHECK(mh->rdat.flags & L22_READER_SEEKABLE);
    CHECK(mh->rdat.flags & L22_READER_ID3TAG);
    CHECK(mh->rdat.flags & L22_READER_FD);
    CHECK(mh->metaflags & 0x01);
    CHECK(mh->rd->tell(mh.get()) == 0);
    CHECK(stream_skip_bytes(mh.get(), 10) == 10);
    CHECK(stream_back_bytes(mh.get(), 4) == 0);
    CHECK(mh->rd->tell(mh.get()) == 6);
    stream_rewind(mh.get());
    CHECK(mh->rdat.filepos == 0);
    unsigned char buf[8] = {};
    CHECK(generic_read_frame_body(mh.get(), buf, 4) == 4);

    // seek_frame via mean_framesize estimate.
    mh->p.flags |= L22_MPG123_SEEKBUFFER;
    mh->mean_framesize = 100.0;
    mh->audio_start = 10;
    mh->num = 0;
    g_read_frame_calls = 0;
    g_read_frame_ret = 1;
    CHECK(stream_seek_frame(mh.get(), 5) == 0);
    CHECK(mh->num == 5);
    CHECK(mh->rdat.filepos == 510);
    CHECK(mh->silent_resync == 1 && mh->accurate == 0);
    // seek_frame via Xing TOC.
    static unsigned char toc[100];
    std::memset(toc, 0, sizeof(toc));
    toc[50] = 128;
    mh->xing_toc = toc;
    mh->track_frames = 100;
    mh->num = 0;
    CHECK(stream_seek_frame(mh.get(), 50) == 0);
    CHECK(mh->num == 50);
    CHECK(mh->rdat.filepos == 86); // 128/256 * 172, no audio_start
    mh->rd->close(mh.get());
    CHECK(mh->rdat.filept == 0);

    // Nonexistent path: err 0x16.
    auto mh2 = make_handle();
    CHECK(INT123_open_stream(mh2.get(), "/tmp/l22_no_such_file_xyz", -1) == -1);
    CHECK(mh2->err == 0x16);
    ::unlink(g_tmp_path);
}

static void test_seek_frame_read_loop_and_pipe() {
    auto mh = make_handle();
    INT123_open_feed(mh.get());
    mh->num = 3;
    mh->oldhead = 0x1234;
    g_read_frame_calls = 0;
    g_read_frame_ret = 1;
    CHECK(stream_seek_frame(mh.get(), 5) == 0);
    CHECK(g_read_frame_calls == 2);
    CHECK(mh->oldhead == 0 && mh->firsthead == 0);
    // Not seekable and target behind current frame.
    mh->rdat.flags &= ~L22_READER_SEEKABLE;
    mh->num = 10;
    CHECK(stream_seek_frame(mh.get(), 5) == -1);
    CHECK(mh->err == 0x17);
    mh->rd->close(mh.get());

    // Pipe is not seekable; FORCE_SEEKABLE switches to buffered.
    int fds[2];
    CHECK(::pipe(fds) == 0);
    const char* payload = "pipe-data-0123456789";
    ssize_t w = ::write(fds[1], payload, 20);
    (void)w;
    ::close(fds[1]); // EOF after payload, else plain_fullread blocks
    auto mh2 = make_handle();
    mh2->p.flags |= L22_MPG123_FORCE_SEEKABLE;
    CHECK(INT123_open_stream(mh2.get(), nullptr, fds[0]) == 0);
    CHECK(mh2->rdat.flags & L22_READER_BUFFERED);
    CHECK(mh2->rdat.filelen == 0);
    unsigned char buf[32] = {};
    CHECK(mh2->rd->fullread(mh2.get(), buf, 20) == 20);
    CHECK(std::memcmp(buf, payload, 20) == 0);
    mh2->rd->close(mh2.get());
    ::close(fds[0]);
}

int main() {
    test_bc_add_and_feed();
    test_feed_partial_and_bad();
    test_plain_and_generic();
    test_icy();
    test_buffered_fullread();
    test_open_stream_seekable();
    test_seek_frame_read_loop_and_pipe();
    if (g_failures == 0)
        std::printf("test_lib_l22_mpg123: ALL PASS\n");
    else
        std::printf("test_lib_l22_mpg123: %d FAILURES\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
