// L22_mpg123: mpg123 1.13.3 src/libmpg123/readers.c (41 functions).
// Reversed from libGTASA.so arm64 disassembly + DWARF layout
// (SHA-256 ab39a4ce...073355). Status: reversed, not verified.
// Upstream mpg123 1.13.3 used as logic reference only; quirks follow
// the disassembly and are labelled TERAMATI in the .cpp.
#pragma once

#include <cstddef>
#include <cstdint>
#include <sys/types.h>

#include "../../core/Types.h"

struct L22MpgHandle;

// DWARF: struct buffy (offsets from bc_add/feed_read disassembly:
// data+0x00, size+0x08, alloc+0x10, next+0x18).
struct L22Buffy {
    unsigned char* data;  // 0x00
    ssize_t size;         // 0x08
    ssize_t alloc;        // 0x10
    L22Buffy* next;       // 0x18
};

// DWARF: struct bufferchain, size 0x30.
struct L22BufferChain {
    L22Buffy* first;  // 0x00
    L22Buffy* last;   // 0x08
    ssize_t size;     // 0x10
    ssize_t pos;      // 0x18
    ssize_t firstpos; // 0x20
    off_t fileoff;    // 0x28
};

// DWARF: struct reader, size 0x60.
struct L22Reader {
    int (*init)(L22MpgHandle*);                                        // 0x00
    void (*close)(L22MpgHandle*);                                      // 0x08
    ssize_t (*fullread)(L22MpgHandle*, unsigned char*, ssize_t);       // 0x10
    int (*head_read)(L22MpgHandle*, unsigned long*);                   // 0x18
    int (*head_shift)(L22MpgHandle*, unsigned long*);                  // 0x20
    off_t (*skip_bytes)(L22MpgHandle*, off_t);                         // 0x28
    int (*read_frame_body)(L22MpgHandle*, unsigned char*, int);        // 0x30
    int (*back_bytes)(L22MpgHandle*, off_t);                           // 0x38
    int (*seek_frame)(L22MpgHandle*, off_t);                           // 0x40
    off_t (*tell)(L22MpgHandle*);                                      // 0x48
    void (*rewind)(L22MpgHandle*);                                     // 0x50
    void (*forget)(L22MpgHandle*);                                     // 0x58
};

// DWARF: struct reader_data, size 0xa8.
struct L22ReaderData {
    off_t filelen;     // 0x00
    off_t filepos;     // 0x08
    int filept;        // 0x10
    char _pad14[4];
    void* iohandle;    // 0x18
    int flags;         // 0x20
    char _pad24[4];
    long timeout_sec;  // 0x28
    ssize_t (*fdread)(L22MpgHandle*, void*, std::size_t);        // 0x30
    ssize_t (*r_read)(int, void*, std::size_t);                  // 0x38
    off_t (*r_lseek)(int, off_t, int);                           // 0x40
    ssize_t (*r_read_handle)(void*, void*, std::size_t);         // 0x48
    off_t (*r_lseek_handle)(void*, off_t, int);                  // 0x50
    void (*cleanup_handle)(void*);                               // 0x58
    ssize_t (*read)(int, void*, std::size_t);                    // 0x60
    off_t (*lseek)(int, off_t, int);                             // 0x68
    ssize_t (*fullread)(L22MpgHandle*, unsigned char*, ssize_t); // 0x70
    L22BufferChain buffer;                                       // 0x78
};

// DWARF: struct icy_meta, size 0x18.
struct L22IcyMeta {
    char* data;    // 0x00
    off_t interval; // 0x08
    off_t next;     // 0x10
};

// Partial mpg123_pars_struct (DWARF size 0x150): only fields readers.c
// touches, at their exact offsets.
struct L22MpgPars {
    int verbose;        // 0x00
    char _pad04[4];
    long flags;         // 0x08
    char _pad10[0x118];
    long icy_interval;  // 0x128
    char _pad130[0x20];
};

// Partial mpg123_handle_struct (DWARF size 0xb820): fields readers.c
// touches, at their exact DWARF offsets.
struct L22MpgHandle {
    char _pad0000[0x9478];
    off_t num;              // 0x9478
    char _pad9480[8];
    off_t audio_start;      // 0x9488
    char accurate;          // 0x9490
    char silent_resync;     // 0x9491
    char _pad9492[6];
    unsigned char* xing_toc; // 0x9498
    char _pad94a0[0x58];
    off_t track_frames;     // 0x94f8
    char _pad9500[8];
    double mean_framesize;  // 0x9508
    char _pad9510[0x1f30];
    unsigned long oldhead;   // 0xb440
    unsigned long firsthead; // 0xb448
    char _padb450[0x78];
    const L22Reader* rd;    // 0xb4c8
    L22ReaderData rdat;     // 0xb4d0
    L22MpgPars p;           // 0xb578
    int err;                // 0xb6c8
    char _padb6cc[0x14];
    int metaflags;          // 0xb6e0
    unsigned char id3buf[128]; // 0xb6e4
    char _padb764[0x6c];
    L22IcyMeta icy;         // 0xb7d0
    char _padb7e8[0x38];
};

VALIDATE_OFFSET(L22MpgHandle, num, 0x9478);
VALIDATE_OFFSET(L22MpgHandle, audio_start, 0x9488);
VALIDATE_OFFSET(L22MpgHandle, accurate, 0x9490);
VALIDATE_OFFSET(L22MpgHandle, xing_toc, 0x9498);
VALIDATE_OFFSET(L22MpgHandle, track_frames, 0x94f8);
VALIDATE_OFFSET(L22MpgHandle, mean_framesize, 0x9508);
VALIDATE_OFFSET(L22MpgHandle, oldhead, 0xb440);
VALIDATE_OFFSET(L22MpgHandle, rd, 0xb4c8);
VALIDATE_OFFSET(L22MpgHandle, rdat, 0xb4d0);
VALIDATE_OFFSET(L22MpgHandle, p, 0xb578);
VALIDATE_OFFSET(L22MpgHandle, err, 0xb6c8);
VALIDATE_OFFSET(L22MpgHandle, metaflags, 0xb6e0);
VALIDATE_OFFSET(L22MpgHandle, id3buf, 0xb6e4);
VALIDATE_OFFSET(L22MpgHandle, icy, 0xb7d0);
VALIDATE_SIZE(L22MpgHandle, 0xb820);
VALIDATE_SIZE(L22Reader, 0x60);
VALIDATE_SIZE(L22ReaderData, 0xa8);
VALIDATE_SIZE(L22BufferChain, 0x30);
VALIDATE_OFFSET(L22ReaderData, buffer, 0x78);
VALIDATE_OFFSET(L22MpgPars, icy_interval, 0x128);

// rdat.flags bits (TERAMATI from disassembly).
enum {
    L22_READER_FD = 0x01,
    L22_READER_ID3TAG = 0x02,
    L22_READER_SEEKABLE = 0x04,
    L22_READER_BUFFERED = 0x08,
    L22_READER_HANDLE = 0x40,
};
// p.flags bits (TERAMATI).
enum {
    L22_MPG123_QUIET = 0x20,
    L22_MPG123_FORCE_SEEKABLE = 0x100,
    L22_MPG123_SEEKBUFFER = 0x200,
};

extern "C" {

// External (other chunk; stubbed in tests only).
int INT123_read_frame(L22MpgHandle* mh);

// The 41 assigned functions, exact original names.
int INT123_open_stream(L22MpgHandle* mh, const char* path, int fd);
int INT123_open_stream_handle(L22MpgHandle* mh, void* iohandle);
int INT123_open_feed(L22MpgHandle* mh);
int INT123_feed_more(L22MpgHandle* mh, const unsigned char* buf, std::size_t size);
off_t INT123_feed_set_pos(L22MpgHandle* mh, off_t pos);
int bc_add(L22BufferChain* bc, const unsigned char* buf, ssize_t size);
void INT123_open_bad(L22MpgHandle* mh);

int bad_init(L22MpgHandle* mh);
void bad_close(L22MpgHandle* mh);
ssize_t bad_fullread(L22MpgHandle* mh, unsigned char* buf, ssize_t count);
int bad_head_read(L22MpgHandle* mh, unsigned long* head);
int bad_head_shift(L22MpgHandle* mh, unsigned long* head);
off_t bad_skip_bytes(L22MpgHandle* mh, off_t bytes);
int bad_read_frame_body(L22MpgHandle* mh, unsigned char* buf, int size);
int bad_back_bytes(L22MpgHandle* mh, off_t bytes);
int bad_seek_frame(L22MpgHandle* mh, off_t frame);
off_t bad_tell(L22MpgHandle* mh);
void bad_rewind(L22MpgHandle* mh);

int default_init(L22MpgHandle* mh);
void stream_close(L22MpgHandle* mh);
ssize_t plain_fullread(L22MpgHandle* mh, unsigned char* buf, ssize_t count);
int generic_head_read(L22MpgHandle* mh, unsigned long* head);
int generic_head_shift(L22MpgHandle* mh, unsigned long* head);
off_t stream_skip_bytes(L22MpgHandle* mh, off_t bytes);
int generic_read_frame_body(L22MpgHandle* mh, unsigned char* buf, int size);
int stream_back_bytes(L22MpgHandle* mh, off_t bytes);
int stream_seek_frame(L22MpgHandle* mh, off_t frame);
off_t generic_tell(L22MpgHandle* mh);
void stream_rewind(L22MpgHandle* mh);
ssize_t icy_fullread(L22MpgHandle* mh, unsigned char* buf, ssize_t count);

int feed_init(L22MpgHandle* mh);
ssize_t feed_read(L22MpgHandle* mh, unsigned char* buf, ssize_t count);
off_t feed_skip_bytes(L22MpgHandle* mh, off_t bytes);
int feed_back_bytes(L22MpgHandle* mh, off_t bytes);
int feed_seek_frame(L22MpgHandle* mh, off_t frame);
void buffered_forget(L22MpgHandle* mh);
ssize_t buffered_fullread(L22MpgHandle* mh, unsigned char* buf, ssize_t count);
ssize_t plain_read(L22MpgHandle* mh, void* buf, std::size_t count);
ssize_t posix_read(int fd, void* buf, std::size_t count);
off_t posix_lseek(int fd, off_t offset, int whence);
off_t nix_lseek(int fd, off_t offset, int whence);

} // extern "C"
