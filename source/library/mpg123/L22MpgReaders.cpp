// L22_mpg123: mpg123 1.13.3 readers.c, reversed from libGTASA.so
// arm64 disassembly (SHA-256 ab39a4ce...073355) + DWARF layout.
// Status: reversed, not verified.
//
// Shortcut (berkomentar): the original error()/debug() macros print
// "[<path>/readers.c:<line>] error: ..." to stderr unless MPG123_QUIET.
// We reproduce the gating, stream and readers.c line numbers
// (TERAMATI), but not the exact message texts.
#include "L22MpgReaders.h"

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>

namespace {

// Reader tables (TERAMATI: relocations at 0x85d718..0x85d958 in the
// original; forget is NULL for bad/default/icy readers).
const L22Reader kBadReader = {
    bad_init, bad_close, bad_fullread, bad_head_read, bad_head_shift,
    bad_skip_bytes, bad_read_frame_body, bad_back_bytes, bad_seek_frame,
    bad_tell, bad_rewind, nullptr,
};
const L22Reader kDefaultReader = {
    default_init, stream_close, plain_fullread, generic_head_read,
    generic_head_shift, stream_skip_bytes, generic_read_frame_body,
    stream_back_bytes, stream_seek_frame, generic_tell, stream_rewind,
    nullptr,
};
const L22Reader kIcyReader = {
    default_init, stream_close, icy_fullread, generic_head_read,
    generic_head_shift, stream_skip_bytes, generic_read_frame_body,
    stream_back_bytes, stream_seek_frame, generic_tell, stream_rewind,
    nullptr,
};
const L22Reader kFeedReader = {
    feed_init, stream_close, feed_read, generic_head_read,
    generic_head_shift, feed_skip_bytes, generic_read_frame_body,
    feed_back_bytes, feed_seek_frame, generic_tell, stream_rewind,
    buffered_forget,
};
const L22Reader kBufferedReader = {
    default_init, stream_close, buffered_fullread, generic_head_read,
    generic_head_shift, stream_skip_bytes, generic_read_frame_body,
    stream_back_bytes, stream_seek_frame, generic_tell, stream_rewind,
    buffered_forget,
};
const L22Reader kBufferedIcyReader = {
    default_init, stream_close, buffered_fullread, generic_head_read,
    generic_head_shift, stream_skip_bytes, generic_read_frame_body,
    stream_back_bytes, stream_seek_frame, generic_tell, stream_rewind,
    buffered_forget,
};

bool quiet(const L22MpgHandle* mh) {
    return (mh->p.flags & L22_MPG123_QUIET) != 0;
}

// error() macro shortcut: see file header.
void log_error(const L22MpgHandle* mh, int line) {
    if (!quiet(mh))
        std::fprintf(stderr, "[readers.c:%d] error\n", line);
}

void free_icy(L22MpgHandle* mh) {
    if (mh->icy.data != nullptr)
        std::free(mh->icy.data);
    mh->icy.data = nullptr;
}

void zero_buffer(L22BufferChain* bc) {
    bc->first = nullptr;
    bc->last = nullptr;
    bc->size = 0;
    bc->pos = 0;
    bc->firstpos = 0;
    bc->fileoff = 0;
}

void free_chain(L22Buffy* buf) {
    while (buf != nullptr) {
        L22Buffy* next = buf->next;
        std::free(buf->data);
        std::free(buf);
        buf = next;
    }
}

// Copy count bytes from the buffer chain at bc->pos, advancing pos
// per chunk (TERAMATI: inlined in feed_read and buffered_fullread).
// Returns bytes copied; 0 when chain empty, pos past end, count < 1.
ssize_t copy_from_chain(L22BufferChain* bc, unsigned char* buf, ssize_t count) {
    L22Buffy* cur = bc->first;
    if (cur == nullptr)
        return 0;
    ssize_t seen = 0; // bytes before cur
    while (seen + cur->size <= bc->pos) {
        seen += cur->size;
        cur = cur->next;
        if (cur == nullptr)
            return 0;
    }
    if (count < 1)
        return 0;
    ssize_t copied = 0;
    while (cur != nullptr) {
        ssize_t off = bc->pos - seen;
        ssize_t avail = cur->size - off;
        ssize_t want = count - copied;
        ssize_t chunk = avail < want ? avail : want;
        std::memcpy(buf + copied, cur->data + off, (std::size_t)chunk);
        copied += chunk;
        bc->pos += chunk;
        if (copied >= count)
            break;
        seen += cur->size;
        cur = cur->next;
    }
    return copied;
}

// Seek via handle callbacks or fd lseek, honouring READER_HANDLE.
// Returns false only when handle mode has no r_lseek_handle
// (TERAMATI: default_init/stream_rewind/stream_skip_bytes treat a
// NULL handle-lseek as failure without calling anything).
bool do_seek(L22MpgHandle* mh, off_t offset, int whence, off_t* result) {
    if (mh->rdat.flags & L22_READER_HANDLE) {
        if (mh->rdat.r_lseek_handle == nullptr)
            return false;
        *result = mh->rdat.r_lseek_handle(mh->rdat.iohandle, offset, whence);
    } else {
        *result = mh->rdat.lseek(mh->rdat.filept, offset, whence);
    }
    return true;
}

} // namespace

extern "C" {

// Reader table exported for L21 (mpg123_open_fd/open_feed index
// [0]=stream [1]=icy [2]=feed, TERAMATI offsets +0x00/+0x60/+0xc0).
// Was only declared extern in L21 and defined nowhere in source:
// in libdtrev the undefined symbol bound outside the reversed
// code (orig table or zero), crashing open_fd/open_feed/decode
// on device (r8 lib2 mpg123 crash x7).
L22Reader INT123_readers[3] = {kDefaultReader, kIcyReader,
                               kFeedReader};

int INT123_open_stream(L22MpgHandle* mh, const char* path, int fd) {
    free_icy(mh);
    int flags = 0;
    if (path != nullptr) {
        fd = ::open(path, O_RDONLY, 0666);
        if (fd < 0) {
            if (!quiet(mh))
                std::fprintf(stderr,
                             "[readers.c:%d] error: cannot open %s: %s\n",
                             0x431, path, std::strerror(errno));
            mh->err = 0x16;
            return -1;
        }
        flags = L22_READER_FD;
    }
    mh->rdat.filelen = -1;
    mh->rdat.filept = fd;
    mh->rdat.flags = flags;
    if (mh->p.icy_interval >= 1) {
        mh->icy.interval = mh->p.icy_interval;
        mh->icy.next = mh->p.icy_interval;
        mh->rd = &kIcyReader;
    } else {
        mh->rd = &kDefaultReader;
    }
    // TERAMATI: return is init() sign-extended (asr #31).
    return mh->rd->init(mh) < 0 ? -1 : 0;
}

int INT123_open_stream_handle(L22MpgHandle* mh, void* iohandle) {
    free_icy(mh);
    mh->rdat.filelen = -1;
    mh->rdat.filept = -1;
    mh->rdat.iohandle = iohandle;
    mh->rdat.flags = L22_READER_HANDLE;
    if (mh->p.icy_interval >= 1) {
        mh->icy.interval = mh->p.icy_interval;
        mh->icy.next = mh->p.icy_interval;
        mh->rd = &kIcyReader;
    } else {
        mh->rd = &kDefaultReader;
    }
    return mh->rd->init(mh) < 0 ? -1 : 0;
}

int INT123_open_feed(L22MpgHandle* mh) {
    if (mh->p.icy_interval >= 1) {
        log_error(mh, 0x3fc);
        return -1;
    }
    free_icy(mh);
    mh->rd = &kFeedReader;
    mh->rdat.flags = 0;
    return mh->rd->init(mh) < 0 ? -1 : 0;
}

int INT123_feed_more(L22MpgHandle* mh, const unsigned char* buf, std::size_t size) {
    if (bc_add(&mh->rdat.buffer, buf, (ssize_t)size) != 0) {
        log_error(mh, 0x29a);
        return -1;
    }
    return 0;
}

off_t INT123_feed_set_pos(L22MpgHandle* mh, off_t pos) {
    L22BufferChain* bc = &mh->rdat.buffer;
    if (bc->fileoff <= pos && pos - bc->fileoff < bc->size) {
        bc->pos = pos - bc->fileoff;
        // TERAMATI quirk: returns end of buffer, not pos.
        return bc->fileoff + bc->size;
    }
    free_chain(bc->first);
    zero_buffer(bc);
    bc->fileoff = pos;
    return pos;
}

int bc_add(L22BufferChain* bc, const unsigned char* buf, ssize_t size) {
    ssize_t done = 0;
    if (bc->last != nullptr) {
        ssize_t free_space = bc->last->alloc - bc->last->size;
        if (free_space > 0) {
            ssize_t chunk = size > free_space ? free_space : size;
            std::memcpy(bc->last->data + bc->last->size, buf, (std::size_t)chunk);
            bc->last->size += chunk;
            bc->size += chunk;
            size -= chunk;
            done = chunk;
            if (size < 1)
                return 0;
        }
    }
    if (size < 1)
        return 0;
    L22Buffy* bufy = (L22Buffy*)std::malloc(sizeof(L22Buffy));
    if (bufy == nullptr)
        return -2;
    bufy->alloc = size > 4096 ? size : 4096;
    bufy->data = (unsigned char*)std::malloc((std::size_t)bufy->alloc);
    if (bufy->data == nullptr) {
        std::free(bufy);
        return -3;
    }
    bufy->size = size;
    bufy->next = nullptr;
    if (bc->last != nullptr)
        bc->last->next = bufy;
    else if (bc->first == nullptr)
        bc->first = bufy;
    // TERAMATI quirk: last==NULL but first!=NULL leaves bufy unlinked
    // from the chain head (still becomes bc->last below).
    bc->last = bufy;
    bc->size += size;
    std::memcpy(bufy->data, buf + done, (std::size_t)size);
    return 0;
}

void INT123_open_bad(L22MpgHandle* mh) {
    free_icy(mh);
    mh->rd = &kBadReader;
    mh->rdat.flags = 0;
    zero_buffer(&mh->rdat.buffer);
}

// --- bad reader: every operation fails with err 0x18 (TERAMATI) ---

int bad_init(L22MpgHandle* mh) {
    mh->err = 0x18;
    return -1;
}

void bad_close(L22MpgHandle*) {}

ssize_t bad_fullread(L22MpgHandle* mh, unsigned char*, ssize_t) {
    mh->err = 0x18;
    return -1;
}

int bad_head_read(L22MpgHandle* mh, unsigned long*) {
    mh->err = 0x18;
    return -1;
}

int bad_head_shift(L22MpgHandle* mh, unsigned long*) {
    mh->err = 0x18;
    return -1;
}

off_t bad_skip_bytes(L22MpgHandle* mh, off_t) {
    mh->err = 0x18;
    return -1;
}

int bad_read_frame_body(L22MpgHandle* mh, unsigned char*, int) {
    mh->err = 0x18;
    return -1;
}

int bad_back_bytes(L22MpgHandle* mh, off_t) {
    mh->err = 0x18;
    return -1;
}

int bad_seek_frame(L22MpgHandle* mh, off_t) {
    mh->err = 0x18;
    return -1;
}

off_t bad_tell(L22MpgHandle* mh) {
    mh->err = 0x18;
    return -1;
}

void bad_rewind(L22MpgHandle*) {}

// --- default / icy / buffered stream reader ---

int default_init(L22MpgHandle* mh) {
    mh->rdat.fdread = plain_read;
    mh->rdat.read = mh->rdat.r_read != nullptr ? mh->rdat.r_read : posix_read;
    off_t (*lseek_fn)(int, off_t, int) =
        mh->rdat.r_lseek != nullptr ? mh->rdat.r_lseek : posix_lseek;
    // TERAMATI: icy interval forces the failing nix_lseek.
    if (mh->p.icy_interval > 0)
        lseek_fn = nix_lseek;
    mh->rdat.lseek = lseek_fn;

    off_t filelen = 0;
    off_t pos = 0;
    bool ok = do_seek(mh, 0, SEEK_END, &filelen);
    if (!ok || filelen < 0)
        goto not_seekable;
    ok = do_seek(mh, -128, SEEK_END, &pos);
    if (!ok || pos < 0)
        goto not_seekable;
    if (mh->rd->fullread(mh, mh->id3buf, 128) != 128)
        goto not_seekable;
    if (std::strncmp((const char*)mh->id3buf, "TAG", 3) == 0)
        filelen -= 128;
    ok = do_seek(mh, 0, SEEK_SET, &pos);
    if (!ok || filelen < 1 || pos < 0)
        goto not_seekable;
    mh->rdat.filelen = filelen;
    mh->rdat.filepos = 0;
    {
        int flags = mh->rdat.flags;
        mh->rdat.flags = flags | L22_READER_SEEKABLE;
        if (std::strncmp((const char*)mh->id3buf, "TAG", 3) != 0)
            return 0;
        mh->rdat.flags = flags | L22_READER_SEEKABLE | L22_READER_ID3TAG;
        mh->metaflags |= 0x01;
        return 0;
    }

not_seekable:
    mh->rdat.filelen = -1;
    mh->rdat.filepos = 0;
    if ((mh->p.flags & L22_MPG123_FORCE_SEEKABLE) == 0)
        return 0;
    if (mh->rd == &kDefaultReader) {
        mh->rd = &kBufferedReader;
        mh->rdat.fullread = plain_fullread;
    } else if (mh->rd == &kIcyReader) {
        mh->rd = &kBufferedIcyReader;
        mh->rdat.fullread = icy_fullread;
    } else {
        log_error(mh, 0x3db);
        return -1;
    }
    zero_buffer(&mh->rdat.buffer);
    mh->rdat.filelen = 0;
    mh->rdat.flags |= L22_READER_BUFFERED;
    return 0;
}

void stream_close(L22MpgHandle* mh) {
    if (mh->rdat.flags & L22_READER_FD)
        ::close(mh->rdat.filept);
    mh->rdat.filept = 0; // TERAMATI: always, even without FD flag.
    if (mh->rdat.flags & L22_READER_BUFFERED) {
        free_chain(mh->rdat.buffer.first);
        zero_buffer(&mh->rdat.buffer);
    }
    if (mh->rdat.flags & L22_READER_HANDLE) {
        if (mh->rdat.cleanup_handle != nullptr)
            mh->rdat.cleanup_handle(mh->rdat.iohandle);
        mh->rdat.iohandle = nullptr;
    }
}

ssize_t plain_fullread(L22MpgHandle* mh, unsigned char* buf, ssize_t count) {
    ssize_t done = 0;
    while (done < count) {
        ssize_t got = mh->rdat.fdread(mh, buf + done, (std::size_t)(count - done));
        if (got < 0)
            return -1;
        if (got == 0)
            break;
        if ((mh->rdat.flags & L22_READER_BUFFERED) == 0)
            mh->rdat.filepos += got;
        done += got;
    }
    return done;
}

int generic_head_read(L22MpgHandle* mh, unsigned long* head) {
    unsigned char buf[4];
    ssize_t got = mh->rd->fullread(mh, buf, 4);
    if (got == -10)
        return -10;
    if (got != 4)
        return 0;
    *head = ((unsigned long)buf[0] << 24) | ((unsigned long)buf[1] << 16) |
            ((unsigned long)buf[2] << 8) | (unsigned long)buf[3];
    return 1;
}

int generic_head_shift(L22MpgHandle* mh, unsigned long* head) {
    unsigned char buf[1];
    ssize_t got = mh->rd->fullread(mh, buf, 1);
    if (got == -10)
        return -10;
    if (got != 1)
        return 0;
    *head = ((*head & 0xffffffUL) << 8) | buf[0];
    return 1;
}

off_t stream_skip_bytes(L22MpgHandle* mh, off_t bytes) {
    if (mh->rdat.flags & L22_READER_SEEKABLE) {
        off_t pos = 0;
        if (!do_seek(mh, bytes, SEEK_CUR, &pos) || pos < 0) {
            mh->err = 0x28;
            return -1;
        }
        mh->rdat.filepos = pos;
        return pos;
    }
    if (bytes < 0) {
        // Only a buffered reader can step back (TERAMATI).
        if ((mh->rdat.flags & L22_READER_BUFFERED) &&
            mh->rdat.buffer.pos >= -bytes) {
            mh->rdat.buffer.pos += bytes;
            return mh->rd->tell(mh);
        }
        mh->err = 0x17;
        return -1;
    }
    unsigned char discard[1024];
    while (bytes >= 1) {
        ssize_t chunk = bytes < 1024 ? bytes : 1024;
        ssize_t got = mh->rd->fullread(mh, discard, chunk);
        if (got < 0)
            return got;
        bytes -= got;
        if (got == 0)
            break;
    }
    return mh->rd->tell(mh);
}

int generic_read_frame_body(L22MpgHandle* mh, unsigned char* buf, int size) {
    ssize_t got = mh->rd->fullread(mh, buf, size);
    // TERAMATI: returns size on success, -10 otherwise.
    return got == size ? (int)got : -10;
}

int stream_back_bytes(L22MpgHandle* mh, off_t bytes) {
    off_t target = mh->rd->tell(mh) - bytes;
    if (target < 0)
        return -1;
    return stream_skip_bytes(mh, -bytes) == target ? 0 : -1;
}

int stream_seek_frame(L22MpgHandle* mh, off_t frame) {
    if ((mh->rdat.flags & L22_READER_SEEKABLE) == 0 && mh->num > frame) {
        mh->err = 0x17;
        return -1;
    }
    off_t bytepos = 0;
    off_t framepos = 0;
    if (mh->p.flags & L22_MPG123_SEEKBUFFER) {
        bytepos = mh->audio_start;
        if (mh->xing_toc != nullptr && mh->track_frames >= 1 &&
            mh->rdat.filelen >= 1) {
            int tocpos = (int)((double)frame * 100.0 / (double)mh->track_frames);
            if (tocpos < 0)
                tocpos = 0;
            if (tocpos > 99)
                tocpos = 99;
            mh->accurate = 0;
            mh->silent_resync = 1;
            framepos = (off_t)((double)tocpos / 100.0 * (double)mh->track_frames);
            // TERAMATI: audio_start is not added here.
            bytepos = (off_t)((double)mh->xing_toc[tocpos] * (1.0 / 256.0) *
                              (double)mh->rdat.filelen);
        } else if (mh->mean_framesize > 0.0) {
            mh->accurate = 0;
            mh->silent_resync = 1;
            bytepos = (off_t)(mh->mean_framesize * (double)frame +
                              (double)mh->audio_start);
            framepos = frame;
        } else {
            framepos = 0;
        }
    } else {
        mh->oldhead = 0;
        mh->firsthead = 0;
    }

    if (mh->num < frame && mh->num >= framepos) {
        // TERAMATI: INT123_read_frame nonzero means a frame was read;
        // zero stops the loop and seek still returns 0.
        while (mh->num < frame) {
            if (INT123_read_frame(mh) == 0)
                return 0;
        }
        return 0;
    }
    if (mh->rd->skip_bytes(mh, bytepos - mh->rd->tell(mh)) != bytepos)
        return -1;
    mh->num = framepos - 1;
    while (mh->num < frame) {
        if (INT123_read_frame(mh) == 0)
            return 0;
    }
    return 0;
}

off_t generic_tell(L22MpgHandle* mh) {
    if (mh->rdat.flags & L22_READER_BUFFERED)
        mh->rdat.filepos = mh->rdat.buffer.fileoff + mh->rdat.buffer.pos;
    return mh->rdat.filepos;
}

void stream_rewind(L22MpgHandle* mh) {
    if (mh->rdat.flags & L22_READER_SEEKABLE) {
        off_t pos = 0;
        if (do_seek(mh, 0, SEEK_SET, &pos) && pos >= 0) {
            mh->rdat.filepos = pos;
        } else {
            mh->err = 0x28;
            mh->rdat.filepos = -1;
        }
        mh->rdat.buffer.fileoff = mh->rdat.filepos;
    }
    if (mh->rdat.flags & L22_READER_BUFFERED) {
        mh->rdat.buffer.firstpos = 0;
        mh->rdat.buffer.pos = 0;
        mh->rdat.filepos = mh->rdat.buffer.fileoff;
    }
}

// --- icy metadata reader ---

ssize_t icy_fullread(L22MpgHandle* mh, unsigned char* buf, ssize_t count) {
    if (mh->rdat.flags & L22_READER_SEEKABLE) {
        log_error(mh, 0x68);
        return -1;
    }
    if (count < 1)
        return 0;
    const bool buffered = (mh->rdat.flags & L22_READER_BUFFERED) != 0;
    ssize_t done = 0;

    // Read one icy metadata block. Returns 1 to continue, 0 on EOF
    // (length byte unread), -1 on error. TERAMATI quirks: filepos
    // grows by the length byte and by only the last metadata chunk.
    auto read_metadata = [&]() -> int {
        unsigned char len = 0;
        ssize_t got = mh->rdat.fdread(mh, &len, 1);
        if (got < 0) {
            log_error(mh, 0x98);
            return -1;
        }
        if (got == 0)
            return 0;
        if (!buffered)
            mh->rdat.filepos += got;
        if (len == 0) {
            mh->icy.next = mh->icy.interval;
            return 1;
        }
        ssize_t metasize = (ssize_t)len << 4;
        char* data = (char*)std::malloc((std::size_t)metasize + 1);
        if (data == nullptr) {
            log_error(mh, 0xb7);
            mh->rd->skip_bytes(mh, metasize);
            mh->icy.next = mh->icy.interval;
            return 1;
        }
        ssize_t remaining = metasize;
        ssize_t last = 0;
        while (remaining >= 1) {
            last = mh->rdat.fdread(mh, data + (metasize - remaining),
                                   (std::size_t)remaining);
            if (last <= 0) {
                log_error(mh, 0xaa);
                return -1; // TERAMATI: data block leaks on this path.
            }
            remaining -= last;
        }
        data[metasize] = '\0';
        if (!buffered)
            mh->rdat.filepos += last;
        if (mh->icy.data != nullptr)
            std::free(mh->icy.data);
        mh->icy.data = data;
        mh->metaflags |= 0x04;
        mh->icy.next = mh->icy.interval;
        return 1;
    };

    while (done < count) {
        ssize_t remaining = count - done;
        if (mh->icy.next >= remaining) {
            // plain_fullread inlined (TERAMATI).
            ssize_t got_total = 0;
            while (got_total < remaining) {
                ssize_t got = mh->rdat.fdread(mh, buf + done + got_total,
                                              (std::size_t)(remaining - got_total));
                if (got < 0) {
                    log_error(mh, 0xc0);
                    return -1;
                }
                if (got == 0)
                    break;
                if (!buffered)
                    mh->rdat.filepos += got;
                got_total += got;
            }
            if (got_total == 0)
                break;
            done += got_total;
            mh->icy.next -= got_total;
        } else if (mh->icy.next < 1) {
            int r = read_metadata();
            if (r < 0)
                return -1;
            if (r == 0)
                break;
        } else {
            ssize_t got = mh->rdat.fdread(mh, buf + done,
                                          (std::size_t)mh->icy.next);
            if (got == 0)
                break;
            if (got < 0) {
                log_error(mh, 0x85);
                return -1;
            }
            if (!buffered)
                mh->rdat.filepos += got;
            done += got;
            mh->icy.next -= got;
            // TERAMATI: metadata is consumed even when done == count.
            if (mh->icy.next <= 0) {
                int r = read_metadata();
                if (r < 0)
                    return -1;
                if (r == 0)
                    break;
            }
        }
    }
    return done;
}

// --- feed reader ---

int feed_init(L22MpgHandle* mh) {
    zero_buffer(&mh->rdat.buffer);
    mh->rdat.filelen = 0;
    mh->rdat.filepos = 0;
    mh->rdat.flags |= L22_READER_BUFFERED;
    return 0;
}

ssize_t feed_read(L22MpgHandle* mh, unsigned char* buf, ssize_t count) {
    L22BufferChain* bc = &mh->rdat.buffer;
    if (bc->size - bc->pos < count) {
        bc->pos = bc->firstpos;
        return -10; // MPG123_NEED_MORE
    }
    ssize_t copied = copy_from_chain(bc, buf, count);
    // TERAMATI: full copy -> count, negative -> itself, else -1.
    if (copied == count)
        return count;
    return copied < 0 ? copied : -1;
}

off_t feed_skip_bytes(L22MpgHandle* mh, off_t bytes) {
    L22BufferChain* bc = &mh->rdat.buffer;
    if (bytes < 0)
        return -1;
    if (bc->size - bc->pos < bytes) {
        bc->pos = bc->firstpos;
        return -10;
    }
    bc->pos += bytes;
    // TERAMATI: negative pos is returned raw, without fileoff.
    return bc->pos < 0 ? bc->pos : bc->fileoff + bc->pos;
}

int feed_back_bytes(L22MpgHandle* mh, off_t bytes) {
    L22BufferChain* bc = &mh->rdat.buffer;
    if (bytes >= 0) {
        if (bc->pos - bytes < 0)
            return -1;
        bc->pos -= bytes;
        return 0;
    }
    // Negative bytes move forward (TERAMATI); need-more still
    // collapses to -1 via the sign shift at the end.
    if (bc->size - bc->pos < -bytes) {
        bc->pos = bc->firstpos;
        return -1;
    }
    bc->pos -= bytes;
    off_t pos = bc->pos < 0 ? bc->pos : bc->fileoff + bc->pos;
    return pos < 0 ? -1 : 0;
}

int feed_seek_frame(L22MpgHandle*, off_t) {
    return -1;
}

void buffered_forget(L22MpgHandle* mh) {
    L22BufferChain* bc = &mh->rdat.buffer;
    L22Buffy* cur = bc->first;
    while (cur != nullptr && bc->pos >= cur->size) {
        L22Buffy* next = cur->next;
        if (next == nullptr)
            bc->last = nullptr;
        bc->fileoff += cur->size;
        bc->pos -= cur->size;
        bc->size -= cur->size;
        std::free(cur->data);
        std::free(cur);
        cur = next;
    }
    bc->first = cur;
    bc->firstpos = bc->pos;
    mh->rdat.filepos = bc->fileoff + bc->pos;
}

ssize_t buffered_fullread(L22MpgHandle* mh, unsigned char* buf, ssize_t count) {
    L22BufferChain* bc = &mh->rdat.buffer;
    if (bc->size - bc->pos < count) {
        ssize_t need = count - (bc->size - bc->pos);
        unsigned char tmp[4096];
        bool eof = false;
        while (need >= 1) {
            ssize_t got = mh->rdat.fullread(mh, tmp, 4096);
            if (got < 0) {
                log_error(mh, 0x2e7);
                return -1;
            }
            if (got == 0) {
                eof = true;
                break;
            }
            int err = bc_add(bc, tmp, got);
            if (err != 0) {
                if (!quiet(mh))
                    std::fprintf(stderr, "[readers.c:%d] error: bc_add %d\n",
                                 0x2ee, err);
                return -1;
            }
            need -= got;
            if (got <= 4095) { // short read means EOF (TERAMATI)
                eof = true;
                break;
            }
        }
        if (eof) {
            if (!quiet(mh) && mh->p.verbose >= 3)
                std::fwrite("Note: Input data end.\n", 22, 1, stderr);
            ssize_t avail = bc->size - bc->pos;
            if (avail < count)
                count = avail;
        }
    }
    if (bc->size - bc->pos < count) {
        bc->pos = bc->firstpos;
        // TERAMATI: count == -10 slips through as the return value.
        if (count != -10) {
            log_error(mh, 0x300);
            return -1;
        }
        return count;
    }
    ssize_t copied = copy_from_chain(bc, buf, count);
    if (copied != count) {
        log_error(mh, 0x300);
        return -1;
    }
    return count;
}

ssize_t plain_read(L22MpgHandle* mh, void* buf, std::size_t count) {
    if (mh->rdat.flags & L22_READER_HANDLE) {
        if (mh->rdat.r_read_handle == nullptr)
            return -1;
        return mh->rdat.r_read_handle(mh->rdat.iohandle, buf, count);
    }
    return mh->rdat.read(mh->rdat.filept, buf, count);
}

ssize_t posix_read(int fd, void* buf, std::size_t count) {
    return ::read(fd, buf, count);
}

off_t posix_lseek(int fd, off_t offset, int whence) {
    return ::lseek(fd, offset, whence);
}

off_t nix_lseek(int, off_t, int) {
    return -1;
}

} // extern "C"
