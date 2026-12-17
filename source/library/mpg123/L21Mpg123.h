// L21_mpg123 -- mpg123 1.13.3 libmpg123.c (55 fungsi), reversed dari
// libGTASA.so arm64 (SHA-256 ab39a4ce...355), status: reversed (bukan verified).
// Sumber kebenaran: disassembly llvm-objdump + layout DWARF mpg123_handle_struct
// (byte_size 0xb820, frame.h:85). Upstream hanya referensi logika.
// Label: TERAMATI = langsung dari disassembly/DWARF/rodata; INFERENSI = nama
// enum/field ditebak dari perilaku; BELUM TERBUKTI = belum diuji di perangkat.
#pragma once
#include <cstddef>
#include <cstdint>

namespace l21mpg123 {

// Kode error TERAMATI dari tabel string 0x8223b0 (43 entri) + jump table negatif.
enum Mpg123Error : int {
    MPG123_DONE = -12, MPG123_NEW_FORMAT = -11, MPG123_NEED_MORE = -10,
    MPG123_ERR = -1, MPG123_OK = 0,
    MPG123_BAD_OUTFORMAT = 1, MPG123_BAD_CHANNEL = 2, MPG123_BAD_RATE = 3,
    MPG123_ERR_16TO8TABLE = 4, MPG123_BAD_PARAM = 5, MPG123_BAD_BUFFER = 6,
    MPG123_OUT_OF_MEM = 7, MPG123_NOT_INITIALIZED = 8, MPG123_BAD_DECODER = 9,
    MPG123_BAD_HANDLE = 10, MPG123_NO_BUFFERS = 11, MPG123_BAD_RVA = 12,
    MPG123_NO_GAPLESS = 13, MPG123_NO_SPACE = 14, MPG123_BAD_TYPES = 15,
    MPG123_BAD_BAND = 16, MPG123_ERR_NULL = 17, MPG123_ERR_READER = 18,
    MPG123_NO_SEEK_FROM_END = 19, MPG123_BAD_WHENCE = 20, MPG123_NO_TIMEOUT = 21,
    MPG123_BAD_FILE = 22, MPG123_NO_SEEK = 23, MPG123_NO_READER = 24,
    MPG123_BAD_PARS = 25, MPG123_BAD_INDEX_PAR = 26, MPG123_OUT_OF_SYNC = 27,
    MPG123_RESYNC_FAIL = 28, MPG123_NO_8BIT = 29, MPG123_BAD_ALIGN = 30,
    MPG123_NULL_BUFFER = 31, MPG123_NO_RELSEEK = 32, MPG123_NULL_POINTER = 33,
    MPG123_BAD_KEY = 34, MPG123_NO_INDEX = 35, MPG123_INDEX_FAIL = 36,
    MPG123_BAD_DECODER_SETUP = 37, MPG123_MISSING_FEATURE = 38, MPG123_BAD_VALUE = 39,
    MPG123_LSEEK_FAILED = 40, MPG123_BAD_CUSTOM_IO = 41, MPG123_LFS_OVERFLOW = 42,
};

// Tipe parameter TERAMATI dari jump table mpg123_par (0x71a794) / getpar (0x71a7d8).
enum Mpg123Parms : int {
    MPG123_VERBOSE = 0, MPG123_FLAGS = 1, MPG123_ADD_FLAGS = 2,
    MPG123_FORCE_RATE = 3, MPG123_DOWN_SAMPLE = 4, MPG123_RVA = 5,
    MPG123_HALFSPEED = 6, MPG123_DOUBLESPEED = 7,
    // 8,9: ditolak MPG123_BAD_PARAM di build ini (TERAMATI)
    MPG123_ICY_INTERVAL = 10, MPG123_OUTSCALE = 11, MPG123_TIMEOUT = 12,
    MPG123_REMOVE_FLAGS = 13, MPG123_RESYNC_LIMIT = 14, MPG123_INDEX_SIZE = 15,
    MPG123_PREFRAMES = 16,
};

// Bit flag TERAMATI: 0x20 menekan fprintf error (INFERENSI: MPG123_QUIET),
// 0x40 ditolak MPG123_NO_GAPLESS (INFERENSI: MPG123_GAPLESS),
// 0x200 mengaktifkan estimasi feedseek (INFERENSI: MPG123_FUZZY),
// bit 0..2 = pilihan mono (single = (flags&7)-1).
constexpr long MPG123_QUIET = 0x20;
constexpr long MPG123_GAPLESS = 0x40;
constexpr long MPG123_FUZZY = 0x200;

struct Mpg123Handle;
struct Mpg123Pars;

using ReaderInitFn = int (*)(Mpg123Handle *);
using ReaderCloseFn = void (*)(Mpg123Handle *);
using ReaderSeekFrameFn = int (*)(Mpg123Handle *, long);
using ReaderTellFn = long (*)(Mpg123Handle *);

// reader (DWARF byte_size 96): urutan member TERAMATI.
struct Reader {
    ReaderInitFn init;          // 0
    ReaderCloseFn close;        // 8
    void *fullread;             // 16
    void *head_read;            // 24
    void *head_shift;           // 32
    void *skip_bytes;           // 40
    void *read_frame_body;      // 48
    void *back_bytes;           // 56
    ReaderSeekFrameFn seek_frame; // 64
    ReaderTellFn tell;          // 72
    ReaderCloseFn rewind;       // 80
    ReaderCloseFn forget;       // 88
};
static_assert(sizeof(Reader) == 96, "reader size");

// outbuffer (DWARF 32)
struct OutBuffer {
    unsigned char *data; // 0
    unsigned char *p;    // 8
    std::size_t fill;    // 16
    std::size_t size;    // 24
};

// audioformat (DWARF 24)
struct AudioFormat {
    int encoding;  // 0
    int encsize;   // 4
    int channels;  // 8
    int pad_;      // 12
    long rate;     // 16
};

// buffered reader di dalam reader_data+120 (ukuran 48 TERAMATI dari selisih
// member; nama field INFERENSI dari pemakaian di feedseek/bc_add).
struct BufferedReader {
    void *head;      // 0   rantai node {data,?, ?,next@24}
    void *tail;      // 8   INFERENSI
    long size;       // 16  total byte ter-buffer (feedseek)
    long pos;        // 24  posisi baca dalam buffer (feedseek)
    long fill;       // 32  INFERENSI
    long streampos;  // 40  offset stream awal buffer (feedseek)
};

// reader_data (DWARF, 168 byte: 0xb4d0..0xb578)
struct ReaderData {
    long filelen;        // 0
    long filepos;        // 8
    int filept;          // 16
    int pad_;            // 20
    void *iohandle;      // 24
    int flags;           // 32  bit2=seekable, bit6=handle (TERAMATI)
    int pad2_;           // 36
    long timeout_sec;    // 40
    void *fdread;        // 48
    void *r_read;        // 56
    void *r_lseek;       // 64
    void *r_read_handle; // 72
    void *r_lseek_handle;// 80
    void *cleanup_handle;// 88
    void *read;          // 96
    void *lseek;         // 104
    void *fullread;      // 112
    BufferedReader buffer; // 120
};
static_assert(sizeof(ReaderData) == 168, "reader_data size");

// mpg123_pars_struct (DWARF, 336 byte: 0xb578..0xb6c8)
struct Mpg123Pars {
    int verbose;         // 0
    int pad_;            // 4
    long flags;          // 8
    long force_rate;     // 16
    int down_sample;     // 24
    int rva;             // 28
    long halfspeed;      // 32
    long doublespeed;    // 40
    long timeout;        // 48
    unsigned char audio_caps[240]; // 56 (isi di luar chunk ini)
    long icy_interval;   // 296
    double outscale;     // 304
    long resync_limit;   // 312
    long index_size;     // 320
    long preframes;      // 328
};
static_assert(sizeof(Mpg123Pars) == 336, "pars size");

struct Mpg123String {
    char *p;
    std::size_t size;
    std::size_t fill;
};

// mpg123_id3v2 (DWARF 104): field string adalah pointer (TERAMATI tipe).
struct Mpg123Id3v2 {
    unsigned char version[8]; // 0
    Mpg123String *title;     // 8
    Mpg123String *artist;    // 16
    Mpg123String *album;     // 24
    Mpg123String *year;      // 32
    Mpg123String *genre;     // 40
    Mpg123String *comment;   // 48
    void *comment_list;      // 56
    std::size_t comments;    // 64
    void *text;              // 72
    std::size_t texts;       // 80
    void *extra;             // 88
    std::size_t extras;      // 96
};
static_assert(sizeof(Mpg123Id3v2) == 104, "id3v2 size");

// icy_meta (DWARF 24)
struct IcyMeta {
    char *data;    // 0
    long interval; // 8
    long next;     // 16
};

// mpg123_handle_struct (DWARF byte_size 0xb820). Area kerja decoder yang tidak
// disentuh chunk ini dipertahankan sebagai padding agar offset persis.
struct Mpg123Handle {
    int fresh;           // 0x0000
    int new_format;      // 0x0004
    unsigned char hybrid_block[0x4800]; // 0x0008
    long hybrid_blc;     // 0x4808
    unsigned char short_buffs[32]; // 0x4810
    unsigned char real_buffs[32];  // 0x4830
    void *rawbuffs;      // 0x4850
    int rawbuffss;       // 0x4858
    int bo;              // 0x485c
    void *rawdecwin;     // 0x4860
    int rawdecwins;      // 0x4868
    int pad0_;           // 0x486c
    void *decwin;        // 0x4870
    int have_eq_settings;// 0x4878
    int pad1_;           // 0x487c
    double equalizer[2][32]; // 0x4880
    unsigned char ssave[36]; // 0x4a80
    int halfphase;       // 0x4aa4
    void *conv16to8_buf; // 0x4aa8
    unsigned char *conv16to8; // 0x4ab0
    unsigned char decode_tables_[0x91c0 - 0x4ab8]; // longLimit..muls
    long ntom_val[2];    // 0x91c0
    long ntom_step;      // 0x91d0
    unsigned char synths_[0x93d8 - 0x91d8];
    int cpu_type;        // 0x93d8 cpu_opts.type
    int cpu_class;       // 0x93dc cpu_opts.class
    int verbose;         // 0x93e0
    int pad2_;           // 0x93e4
    void *alloc;         // 0x93e8
    void *synth;         // 0x93f0
    void *synth_stereo;  // 0x93f8
    void *synth_mono;    // 0x9400
    void *make_decode_tables; // 0x9408
    int stereo;          // 0x9410
    int jsbound;         // 0x9414
    int single;          // 0x9418
    int ii_sblimit;      // 0x941c
    int down_sample_sblimit; // 0x9420
    int lsf;             // 0x9424
    int mpeg25;          // 0x9428
    int down_sample;     // 0x942c
    int header_change;   // 0x9430
    int lay;             // 0x9434
    int (*do_layer)(Mpg123Handle *); // 0x9438
    int error_protection;// 0x9440
    int bitrate_index;   // 0x9444
    int sampling_frequency; // 0x9448
    int padding;         // 0x944c
    int extension;       // 0x9450
    int mode;            // 0x9454
    int mode_ext;        // 0x9458
    int copyright;       // 0x945c
    int original;        // 0x9460
    int emphasis;        // 0x9464
    int framesize;       // 0x9468
    int freesize;        // 0x946c
    long vbr;            // 0x9470
    long num;            // 0x9478
    long playnum;        // 0x9480
    long audio_start;    // 0x9488
    unsigned char accurate;     // 0x9490
    unsigned char silent_resync;// 0x9491
    unsigned char pad3_[6];     // 0x9492
    unsigned char *xing_toc;    // 0x9498
    int freeformat;      // 0x94a0
    int pad4_;           // 0x94a4
    long freeformat_framesize; // 0x94a8
    int bitindex;        // 0x94b0
    int pad5_;           // 0x94b4
    unsigned char *wordpointer; // 0x94b8
    long ultmp;          // 0x94c0
    unsigned char uctmp[8]; // 0x94c8
    double maxoutburst;  // 0x94d0
    double lastscale;    // 0x94d8
    double rva[3];       // 0x94e0
    long track_frames;   // 0x94f8
    long track_samples;  // 0x9500
    double mean_framesize; // 0x9508
    long mean_frames;    // 0x9510
    int fsizeold;        // 0x9518
    int ssize;           // 0x951c
    int bitreservoir;    // 0x9520
    unsigned char bsspace[0x1f00]; // 0x9524
    int pad6_;           // 0xb424
    unsigned char *bsbuf;    // 0xb428
    unsigned char *bsbufold; // 0xb430
    int bsnum;           // 0xb438
    int pad7_;           // 0xb43c
    long oldhead;        // 0xb440
    long firsthead;      // 0xb448
    int abr_rate;        // 0xb450
    int pad8_;           // 0xb454
    OutBuffer buffer;    // 0xb458
    AudioFormat af;      // 0xb478
    int own_buffer;      // 0xb490
    int pad9_;           // 0xb494
    std::size_t outblock; // 0xb498
    int to_decode;       // 0xb4a0
    int to_ignore;       // 0xb4a4
    long firstframe;     // 0xb4a8
    long lastframe;      // 0xb4b0
    long ignoreframe;    // 0xb4b8
    long crc;            // 0xb4c0
    Reader *rd;          // 0xb4c8
    ReaderData rdat;     // 0xb4d0
    Mpg123Pars p;        // 0xb578
    int err;             // 0xb6c8
    int decoder_change;  // 0xb6cc
    int delayed_change;  // 0xb6d0
    int pad10_;          // 0xb6d4
    long clip;           // 0xb6d8
    int metaflags;       // 0xb6e0
    unsigned char id3buf[132]; // 0xb6e4
    Mpg123Id3v2 id3v2;   // 0xb768
    IcyMeta icy;         // 0xb7d0
    void *layerscratch;  // 0xb7e8
    void *layer1;        // 0xb7f0
    void *layer2;        // 0xb7f8
    void *layer3;        // 0xb800
    long pad11_;         // 0xb808
    void *wrapperdata;   // 0xb810
    void *wrapperclean;  // 0xb818
}; // 0xb820
static_assert(sizeof(Mpg123Handle) == 0xb820, "handle size");
static_assert(offsetof(Mpg123Handle, buffer) == 0xb458, "buffer off");
static_assert(offsetof(Mpg123Handle, af) == 0xb478, "af off");
static_assert(offsetof(Mpg123Handle, rd) == 0xb4c8, "rd off");
static_assert(offsetof(Mpg123Handle, rdat) == 0xb4d0, "rdat off");
static_assert(offsetof(Mpg123Handle, p) == 0xb578, "p off");
static_assert(offsetof(Mpg123Handle, err) == 0xb6c8, "err off");
static_assert(offsetof(Mpg123Handle, id3v2) == 0xb768, "id3v2 off");
static_assert(offsetof(Mpg123Handle, icy) == 0xb7d0, "icy off");
static_assert(offsetof(Mpg123Handle, num) == 0x9478, "num off");
static_assert(offsetof(Mpg123Handle, equalizer) == 0x4880, "eq off");

// ---- 55 fungsi chunk ini (nama mangled = nama C asli) ----
std::size_t mpg123_safe_buffer();                                   // 0x2D0ED0
int mpg123_init();                                                  // 0x2DB4A4
void mpg123_exit();                                                 // 0x2DB664
Mpg123Handle *mpg123_new(const char *decoder, int *error);          // 0x2DB668
Mpg123Handle *mpg123_parnew(Mpg123Pars *pars, const char *decoder, int *error); // 0x2DB680
int mpg123_decoder(Mpg123Handle *mh, const char *decoder);          // 0x2DB8FC
int mpg123_param(Mpg123Handle *mh, int type, long value, double fvalue); // 0x2DBBEC
int mpg123_par(Mpg123Pars *pars, int type, long value, double fvalue);   // 0x2DBC28
int mpg123_getparam(Mpg123Handle *mh, int type, long *value, double *fvalue); // 0x2DBDA4
int mpg123_getpar(Mpg123Pars *pars, int type, long *value, double *fvalue);   // 0x2DBDE0
int mpg123_getstate(Mpg123Handle *mh, int key, long *value, double *fvalue); // 0x2DBF18
int mpg123_eq(Mpg123Handle *mh, int channel, int band, double val); // 0x2DBF68
double mpg123_geteq(Mpg123Handle *mh, int channel, int band);       // 0x2DBFFC
int mpg123_open(Mpg123Handle *mh, const char *path);                // 0x2DC060
int mpg123_close(Mpg123Handle *mh);                                 // 0x2DC198
int mpg123_open_fd(Mpg123Handle *mh, int fd);                       // 0x2DC3D4
int mpg123_open_handle(Mpg123Handle *mh, void *handle);             // 0x2DC568
int mpg123_open_feed(Mpg123Handle *mh);                             // 0x2DC7D4
int mpg123_replace_reader(Mpg123Handle *mh, void *r_read, void *r_lseek); // 0x2DCA18
int mpg123_replace_reader_handle(Mpg123Handle *mh, void *r_read, void *r_lseek, void *cleanup); // 0x2DCB50
int INT123_decode_update(Mpg123Handle *mh);                         // 0x2DCC9C
std::size_t mpg123_outblock(Mpg123Handle *mh);                      // 0x2DD634
int mpg123_framebyframe_decode(Mpg123Handle *mh, long *num, unsigned char **audio, std::size_t *bytes); // 0x2DD650
int decode_the_frame(Mpg123Handle *mh);                             // 0x2DD72C
int mpg123_framebyframe_next(Mpg123Handle *mh);                     // 0x2DD9E4
int get_next_frame(Mpg123Handle *mh);                               // 0x2DDA4C
int mpg123_decode_frame(Mpg123Handle *mh, long *num, unsigned char **audio, std::size_t *bytes); // 0x2DDDCC
int mpg123_read(Mpg123Handle *mh, unsigned char *out, std::size_t outbytes, std::size_t *done); // 0x2DDED8
int mpg123_decode(Mpg123Handle *mh, const unsigned char *in, std::size_t inbytes,
                  unsigned char *out, std::size_t outbytes, std::size_t *done); // 0x2DDEFC
int mpg123_feed(Mpg123Handle *mh, const unsigned char *in, std::size_t size); // 0x2DE12C
long mpg123_clip(Mpg123Handle *mh);                                 // 0x2DE244
int mpg123_getformat(Mpg123Handle *mh, long *rate, int *channels, int *encoding); // 0x2DE25C
long mpg123_timeframe(Mpg123Handle *mh, double sec);                // 0x2DE2F4
long mpg123_tell(Mpg123Handle *mh);                                 // 0x2DE3F0
long mpg123_tellframe(Mpg123Handle *mh);                            // 0x2DE814
long mpg123_tell_stream(Mpg123Handle *mh);                          // 0x2DE86C
long mpg123_seek(Mpg123Handle *mh, long sampleoff, int whence);     // 0x2DE888
int mpg123_scan(Mpg123Handle *mh);                                  // 0x2DEABC
int do_the_seek(Mpg123Handle *mh);                                  // 0x2DECE4
long mpg123_feedseek(Mpg123Handle *mh, long sampleoff, int whence, long *input_offset); // 0x2DEF08
long mpg123_seek_frame(Mpg123Handle *mh, long frameoff, int whence); // 0x2DF3C4
int mpg123_set_filesize(Mpg123Handle *mh, long size);               // 0x2DF51C
long mpg123_length(Mpg123Handle *mh);                               // 0x2DF53C
int mpg123_meta_check(Mpg123Handle *mh);                            // 0x2E0F38
int mpg123_id3(Mpg123Handle *mh, unsigned char **v1, Mpg123Id3v2 **v2); // 0x2E0F48
int mpg123_icy(Mpg123Handle *mh, char **icy_meta);                  // 0x2E0FF4
char *mpg123_icy2utf8(const char *icy_text);                        // 0x2E1058
int mpg123_enc_from_id3(unsigned char id3_enc);                     // 0x2E1060
int mpg123_store_utf8(Mpg123String *sb, int encoding, const unsigned char *source, std::size_t size); // 0x2E1088
int mpg123_index(Mpg123Handle *mh, long **offsets, long *step, std::size_t *fill); // 0x2E13F4
int mpg123_set_index(Mpg123Handle *mh, long *offsets, long step, std::size_t fill); // 0x2E1434
void mpg123_delete(Mpg123Handle *mh);                               // 0x2E144C
const char *mpg123_plain_strerror(int errcode);                     // 0x2E1570
int mpg123_errcode(Mpg123Handle *mh);                               // 0x2E15E4
const char *mpg123_strerror(Mpg123Handle *mh);                      // 0x2E15FC

} // namespace l21mpg123
