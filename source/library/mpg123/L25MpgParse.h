#pragma once
// L25_mpg123 -- 46 functions from mpg123 1.13.3 parse.c / optimize.c /
// stringbuf.c / layer3.c / ntom.c (plus freq_fit, whose DWARF source in
// this build is attributed to parse.c; upstream it lives in format.c).
// Reimplemented from the arm64 disassembly/DWARF of libGTASA.so
// (SHA-256 ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355).
// Upstream mpg123 1.13.3 (LGPL 2.1) used only as a logic reference;
// constants, tables, call targets and quirks below were checked
// against the binary. Status: reversed, NOT verified on device.
// Claims are TERAMATI (read from binary) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Build configuration established from the binary (TERAMATI):
// - real == double (d-registers, 8-byte stride in dct36/dct12/gainpow2).
// - Single generic decoder: INT123_defdec() returns 1 (generic),
//   mpg123_decoders() == mpg123_supported_decoders(), decoder list is
//   {"generic", NULL}, INT123_check_decoders() is a bare ret.
// - All 4 resample modes x 4 output formats in synth_base
//   (frame_cpu_opt memcpys 0x200 bytes of synth table).
// - GAPLESS / FRAME_INDEX off (INFERENSI: no frame_gapless_*/fi_add
//   calls in read_frame; check_lame_tag/guess_freeformat_framesize/
//   head_check/frame_fill_toc inlined into INT123_read_frame).
//
// SHORTCUT (commented, deliberate): the handle layout below is a
// logical reconstruction containing every field these 46 functions
// touch; it is NOT byte-identical to the binary layout (binary
// offsets e.g. cpu_opts.type +0x93d8, synth +0x93f0, lsf +0x9424,
// lay +0x9434, sampling_frequency +0x9448, p.verbose +0xb578,
// p.flags +0xb580, err +0xb6c8, bsbuf +0xb428 -- TERAMATI).
// mpg123_string layout IS exact: p +0, size +8, fill +16 (TERAMATI).

#include <cstddef>
#include <cstdint>
#include <sys/types.h> // off_t

namespace l25mpg {

using real = double; // TERAMATI
constexpr int SBLIMIT = 32;
constexpr int SSLIMIT = 18;
constexpr int MAXFRAMESIZE = 3456;

// mpg123 error/message codes (values TERAMATI where used, e.g.
// NEED_MORE=-10, ERR=-1, OK=0; rest INFERENSI from upstream enum order)
enum : int {
    MPG123_DONE = -12, MPG123_NEW_FORMAT = -11, MPG123_NEED_MORE = -10,
    MPG123_ERR = -1, MPG123_OK = 0, MPG123_BAD_OUTFORMAT = 1,
    MPG123_BAD_CHANNEL = 2, MPG123_BAD_RATE = 3,
    MPG123_ERR_16TO8TABLE = 4, MPG123_BAD_PARAM = 5,
    MPG123_BAD_BUFFER = 6, MPG123_OUT_OF_MEM = 7,
    MPG123_NOT_INITIALIZED = 8, MPG123_BAD_DECODER = 9,
    MPG123_BAD_HANDLE = 10, MPG123_NO_BUFFERS = 11,
    MPG123_BAD_RVA = 12, MPG123_NO_GAPLESS = 13, MPG123_NO_SPACE = 14,
    MPG123_BAD_TYPES = 15, MPG123_BAD_BAND = 16, MPG123_ERR_NULL = 17,
    MPG123_ERR_READER = 18, MPG123_NO_SEEK_FROM_END = 19,
    MPG123_BAD_WHENCE = 20, MPG123_NO_TIMEOUT = 21, MPG123_BAD_FILE = 22,
    MPG123_NO_SEEK = 23, MPG123_NO_READER = 24, MPG123_BAD_PARS = 25,
    MPG123_BAD_INDEX_PAR = 26, MPG123_OUT_OF_SYNC = 27,
    MPG123_RESYNC_FAIL = 28, MPG123_NO_8BIT = 29, MPG123_BAD_ALIGN = 30,
    MPG123_NULL_BUFFER = 31, MPG123_NO_RELSEEK = 32,
    MPG123_NULL_POINTER = 33, MPG123_BAD_KEY = 34, MPG123_NO_INDEX = 35,
    MPG123_INDEX_FAIL = 36, MPG123_BAD_DECODER_SETUP = 37,
    MPG123_MISSING_FEATURE = 38, MPG123_BAD_VALUE = 39,
    MPG123_LSEEK_FAILED = 40, MPG123_BAD_CUSTOM_IO = 41,
    MPG123_LFS_OVERFLOW = 42,
};

// Parameter flags (QUIET=0x20 TERAMATI: bit 5 test in frame_cpu_opt)
enum : long {
    MPG123_FORCE_MONO = 0x7, MPG123_FORCE_STEREO = 0x8,
    MPG123_FORCE_8BIT = 0x10, MPG123_QUIET = 0x20,
    MPG123_GAPLESS = 0x40, MPG123_NO_RESYNC = 0x80,
    MPG123_FORCE_FLOAT = 0x400, MPG123_IGNORE_STREAMLENGTH = 0x1000,
};

// Encodings
enum : int {
    MPG123_ENC_8 = 0x00f, MPG123_ENC_16 = 0x040, MPG123_ENC_24 = 0x4000,
    MPG123_ENC_32 = 0x100, MPG123_ENC_SIGNED = 0x080,
    MPG123_ENC_FLOAT = 0xe00,
    MPG123_ENC_SIGNED_16 = (MPG123_ENC_16 | MPG123_ENC_SIGNED | 0x10),
    MPG123_ENC_UNSIGNED_16 = (MPG123_ENC_16 | 0x20),
    MPG123_ENC_UNSIGNED_8 = 0x01, MPG123_ENC_SIGNED_8 = (MPG123_ENC_SIGNED | 0x02),
    MPG123_ENC_ULAW_8 = 0x04, MPG123_ENC_ALAW_8 = 0x08,
    MPG123_ENC_SIGNED_32 = MPG123_ENC_32 | MPG123_ENC_SIGNED | 0x1000,
    MPG123_ENC_UNSIGNED_32 = MPG123_ENC_32 | 0x2000,
    MPG123_ENC_SIGNED_24 = MPG123_ENC_24 | MPG123_ENC_SIGNED | 0x1000,
    MPG123_ENC_UNSIGNED_24 = MPG123_ENC_24 | 0x2000,
    MPG123_ENC_FLOAT_32 = 0x200, MPG123_ENC_FLOAT_64 = 0x400,
};

enum mpg123_vbr { MPG123_CBR = 0, MPG123_VBR = 1, MPG123_ABR = 2 };
#define MPG123_ID3 0x3
#define MPG123_NEW_ID3 0x1

// Decoder types; order TERAMATI via INT123_dectype name table:
// auto generic generic_dither i386 i486 i586 i586_dither MMX 3DNow
// 3DNowExt AltiVec SSE x86-64 ARM NEON (nodec last, not in table)
enum optdec {
    autodec = 0, generic, generic_dither, idrei, ivier, ifuenf,
    ifuenf_dither, mmx, dreidnow, dreidnowext, altivec, sse, x86_64,
    arm, neon, nodec
};
enum optcla { nocla = 0, normal, mmxsse };

struct mpg123_string {
    char* p = nullptr;      // +0x00 TERAMATI
    std::size_t size = 0;   // +0x08 TERAMATI
    std::size_t fill = 0;   // +0x10 TERAMATI (includes trailing NUL)
};

struct audioformat {
    int encoding = 0;
    int encsize = 0;
    int channels = 0;
    long rate = 0;
};

struct mpg123_handle_struct;
using mpg123_handle = mpg123_handle_struct;

using func_synth = int (*)(real*, int, mpg123_handle*, int);
using func_synth_mono = int (*)(real*, mpg123_handle*);
using func_synth_stereo = int (*)(real*, real*, mpg123_handle*);

enum synth_resample { r_none = -1, r_1to1 = 0, r_2to1, r_4to1, r_ntom, r_limit };
enum synth_format { f_none = -1, f_16 = 0, f_8, f_real, f_32, f_limit };

struct synth_s {
    func_synth plain[r_limit][f_limit];
    func_synth_stereo stereo[r_limit][f_limit];
    func_synth_mono mono2stereo[r_limit][f_limit];
    func_synth_mono mono[r_limit][f_limit];
};

// Reader vtable (only the slots these functions call)
struct reader {
    int (*init)(mpg123_handle*) = nullptr;
    void (*close)(mpg123_handle*) = nullptr;
    ssize_t (*fullread)(mpg123_handle*, unsigned char*, ssize_t) = nullptr;
    int (*head_read)(mpg123_handle*, unsigned long*) = nullptr;
    int (*head_shift)(mpg123_handle*, unsigned long*) = nullptr;
    off_t (*skip_bytes)(mpg123_handle*, off_t) = nullptr;
    int (*read_frame_body)(mpg123_handle*, unsigned char*, int) = nullptr;
    int (*back_bytes)(mpg123_handle*, off_t) = nullptr;
    int (*seek_frame)(mpg123_handle*, off_t) = nullptr;
    off_t (*tell)(mpg123_handle*) = nullptr;
    void (*rewind)(mpg123_handle*) = nullptr;
    void (*forget)(mpg123_handle*) = nullptr;
};

enum : int {
    READER_FD_OPENED = 0x1, READER_ID3TAG = 0x2, READER_SEEKABLE = 0x4,
    READER_BUFFERED = 0x8, READER_NONBLOCK = 0x20, READER_HANDLEIO = 0x40,
};

struct reader_data {
    off_t filelen = -1;
    off_t filepos = 0;
    int flags = 0;
};

struct mpg123_pars_struct {
    int verbose = 0;
    long flags = 0;
    long force_rate = 0;
    int down_sample = 0;
    long halfspeed = 0;
    // [channels-1][rate index 0..9 (9 = forced rate)][encoding index]
    char audio_caps[2][10][12] = {};
    long resync_limit = -1;
};

struct gr_info_s {
    int scfsi = 0;
    unsigned part2_3_length = 0;
    unsigned big_values = 0;
    unsigned scalefac_compress = 0;
    unsigned block_type = 0;
    unsigned mixed_block_flag = 0;
    unsigned table_select[3] = {};
    int maxband[3] = {};
    int maxbandl = 0;
    unsigned maxb = 0;
    unsigned region1start = 0;
    unsigned region2start = 0;
    unsigned preflag = 0;
    unsigned scalefac_scale = 0;
    unsigned count1table_select = 0;
    real* full_gain[3] = {};
    real* pow2gain = nullptr;
};

struct mpg123_handle_struct {
    // layer3 hybrid state
    real hybrid_block[2][2][SBLIMIT * SSLIMIT] = {};
    int hybrid_blc[2] = {};
    unsigned char ssave[34] = {};
    int halfphase = 0;
    int longLimit[9][23] = {};
    int shortLimit[9][14] = {};
    real gainpow2[256 + 118 + 4] = {};
    real muls[27][64] = {}; // layer1/2, filled by external stuff
    unsigned long ntom_val[2] = {};
    unsigned long ntom_step = 0;
    synth_s synths{};
    struct {
        optdec type = nodec;
        optcla class_ = nocla;
    } cpu_opts;
    func_synth synth = nullptr;
    func_synth_stereo synth_stereo = nullptr;
    func_synth_mono synth_mono = nullptr;
    void (*make_decode_tables)(mpg123_handle*) = nullptr;
    int stereo = 0;
    int single = -1; // SINGLE_STEREO
    int down_sample_sblimit = SBLIMIT;
    int lsf = 0;
    int mpeg25 = 0;
    int down_sample = 0;
    int header_change = 0;
    int lay = 0;
    int (*do_layer)(mpg123_handle*) = nullptr;
    int error_protection = 0;
    int bitrate_index = 0;
    int sampling_frequency = 0;
    int padding = 0;
    int extension = 0;
    int mode = 0;
    int mode_ext = 0;
    int copyright = 0;
    int original = 0;
    int emphasis = 0;
    int framesize = 0;
    mpg123_vbr vbr = MPG123_CBR;
    off_t num = -1;
    off_t audio_start = 0;
    char silent_resync = 0;
    unsigned char* xing_toc = nullptr;
    int freeformat = 0;
    long freeformat_framesize = -1;
    int bitindex = 0;
    unsigned char* wordpointer = nullptr;
    unsigned long ultmp = 0;
    unsigned char uctmp = 0;
    struct {
        int level[2] = {};
        float gain[2] = {};
        float peak[2] = {};
    } rva;
    off_t track_frames = 0;
    double mean_framesize = 0;
    off_t mean_frames = 0;
    int fsizeold = 0;
    int ssize = 0;
    unsigned int bitreservoir = 0;
    unsigned char bsspace[2][MAXFRAMESIZE + 512] = {};
    unsigned char* bsbuf = nullptr;
    unsigned char* bsbufold = nullptr;
    int bsnum = 0;
    unsigned long oldhead = 0;
    unsigned long firsthead = 0;
    int abr_rate = 0;
    audioformat af;
    int to_decode = 0;
    int to_ignore = 0;
    unsigned int crc = 0;
    reader* rd = nullptr;
    reader_data rdat;
    mpg123_pars_struct p;
    int err = MPG123_OK;
    int metaflags = 0;
    unsigned char id3buf[128] = {};
    struct {
        real (*hybrid_in)[SBLIMIT][SSLIMIT] = nullptr;
        real (*hybrid_out)[SSLIMIT][SBLIMIT] = nullptr;
    } layer3;
};

constexpr int SINGLE_STEREO = -1;
constexpr int SINGLE_LEFT = 0;
constexpr int SINGLE_RIGHT = 1;
constexpr int SINGLE_MIX = 3;

inline int spf(const mpg123_handle* fr) {
    return fr->lay == 1 ? 384
         : fr->lay == 2 ? 1152
         : (fr->lsf || fr->mpeg25) ? 576 : 1152;
}

} // namespace l25mpg

// ---- The 46 assigned functions (exact symbol names) ----
extern "C" {
int freq_fit(l25mpg::mpg123_handle* fr, l25mpg::audioformat* nf, int f0, int f2);
long INT123_frame_freq(l25mpg::mpg123_handle* fr);
l25mpg::optdec INT123_defdec(void);
l25mpg::optcla INT123_decclass(l25mpg::optdec type);
int INT123_frame_bitrate(l25mpg::mpg123_handle* fr);
off_t INT123_ntom_ins2outs(l25mpg::mpg123_handle* fr, off_t ins);
off_t INT123_ntom_frmouts(l25mpg::mpg123_handle* fr, off_t frame);
off_t INT123_ntom_frame_outsamples(l25mpg::mpg123_handle* fr);
off_t INT123_ntom_frameoff(l25mpg::mpg123_handle* fr, off_t soff);
void INT123_set_pointer(l25mpg::mpg123_handle* fr, long backstep);
void INT123_ntom_set_ntom(l25mpg::mpg123_handle* fr, off_t num);
void mpg123_free_string(l25mpg::mpg123_string* sb);
double INT123_init_layer3_gainpow2(l25mpg::mpg123_handle* fr, int i);
void INT123_init_layer3(void);
void INT123_init_layer3_stuff(l25mpg::mpg123_handle* fr,
                             double (*gainpow2)(l25mpg::mpg123_handle*, int));
void INT123_dct36(double* inbuf, double* o1, double* o2, double* wintab, double* tsbuf);
int INT123_do_layer3(l25mpg::mpg123_handle* fr);
int III_get_scale_factors_2(l25mpg::mpg123_handle* fr, int* scf,
                            l25mpg::gr_info_s* gr_info, int i_stereo);
int III_get_scale_factors_1(l25mpg::mpg123_handle* fr, int* scf,
                            l25mpg::gr_info_s* gr_info, int ch, int gr);
int III_dequantize_sample(l25mpg::mpg123_handle* fr,
                          double xr[l25mpg::SBLIMIT][l25mpg::SSLIMIT], int* scf,
                          l25mpg::gr_info_s* gr_info, int sfreq, int part2bits);
void INT123_check_decoders(void);
int INT123_frame_cpu_opt(l25mpg::mpg123_handle* fr, const char* cpu);
l25mpg::optdec INT123_dectype(const char* decoder);
int INT123_synth_ntom_set_step(l25mpg::mpg123_handle* fr);
int INT123_set_synth_functions(l25mpg::mpg123_handle* fr);
double mpg123_tpf(l25mpg::mpg123_handle* fr);
double INT123_compute_bpf(l25mpg::mpg123_handle* fr);
int INT123_read_frame(l25mpg::mpg123_handle* fr);
int mpg123_set_string(l25mpg::mpg123_string* sb, const char* stuff);
unsigned long INT123_ntom_val(l25mpg::mpg123_handle* fr, off_t frame);
const char* mpg123_current_decoder(l25mpg::mpg123_handle* mh);
const char** mpg123_decoders(void);
const char** mpg123_supported_decoders(void);
int decode_header(l25mpg::mpg123_handle* fr, unsigned long newhead);
int mpg123_position(l25mpg::mpg123_handle* fr, off_t no, off_t buffsize,
                    off_t* current_frame, off_t* frames_left,
                    double* current_seconds, double* seconds_left);
int INT123_get_songlen(l25mpg::mpg123_handle* fr, int no);
void mpg123_init_string(l25mpg::mpg123_string* sb);
int mpg123_grow_string(l25mpg::mpg123_string* sb, std::size_t newsize);
int mpg123_resize_string(l25mpg::mpg123_string* sb, std::size_t newsize);
int mpg123_copy_string(l25mpg::mpg123_string* from, l25mpg::mpg123_string* to);
int mpg123_add_string(l25mpg::mpg123_string* sb, const char* stuff);
int mpg123_add_substring(l25mpg::mpg123_string* sb, const char* stuff,
                         std::size_t from, std::size_t count);
int mpg123_set_substring(l25mpg::mpg123_string* sb, const char* stuff,
                         std::size_t from, std::size_t count);
std::size_t mpg123_strlen(l25mpg::mpg123_string* sb, int utf8);
void dct12(double* in, double* rawout1, double* rawout2, double* wi, double* ts);
int synth_stereo_wrap(double* bandPtr_l, double* bandPtr_r, l25mpg::mpg123_handle* fr);
}

// ---- Externals owned by other chunks (stubbed only in the test) ----
extern "C" {
int INT123_do_layer1(l25mpg::mpg123_handle* fr);
int INT123_do_layer2(l25mpg::mpg123_handle* fr);
int INT123_parse_new_id3(l25mpg::mpg123_handle* fr, unsigned long first4bytes);
void INT123_do_rva(l25mpg::mpg123_handle* fr);
int INT123_frame_fill_toc(l25mpg::mpg123_handle* fr, unsigned char* in);
int INT123_frame_buffers(l25mpg::mpg123_handle* fr);
int INT123_make_conv16to8_table(l25mpg::mpg123_handle* fr);
void INT123_make_decode_tables(l25mpg::mpg123_handle* fr);
void INT123_init_layer12_stuff(l25mpg::mpg123_handle* fr,
    double* (*init_table)(l25mpg::mpg123_handle*, double*, int));
double* INT123_init_layer12_table(l25mpg::mpg123_handle* fr, double* table, int m);
// Generic synth functions referenced by synth_base (plain/mono/m2s).
#define L25_SYNTH_DECL(name) \
    int INT123_##name(double*, int, l25mpg::mpg123_handle*, int);
#define L25_SYNTH_MONO_DECL(name) \
    int INT123_##name(double*, l25mpg::mpg123_handle*);
L25_SYNTH_DECL(synth_1to1) L25_SYNTH_DECL(synth_1to1_8bit)
L25_SYNTH_DECL(synth_1to1_real) L25_SYNTH_DECL(synth_1to1_s32)
L25_SYNTH_DECL(synth_2to1) L25_SYNTH_DECL(synth_2to1_8bit)
L25_SYNTH_DECL(synth_2to1_real) L25_SYNTH_DECL(synth_2to1_s32)
L25_SYNTH_DECL(synth_4to1) L25_SYNTH_DECL(synth_4to1_8bit)
L25_SYNTH_DECL(synth_4to1_real) L25_SYNTH_DECL(synth_4to1_s32)
L25_SYNTH_DECL(synth_ntom) L25_SYNTH_DECL(synth_ntom_8bit)
L25_SYNTH_DECL(synth_ntom_real) L25_SYNTH_DECL(synth_ntom_s32)
L25_SYNTH_DECL(synth_1to1_8bit_wrap)
L25_SYNTH_MONO_DECL(synth_1to1_mono) L25_SYNTH_MONO_DECL(synth_1to1_8bit_mono)
L25_SYNTH_MONO_DECL(synth_1to1_real_mono) L25_SYNTH_MONO_DECL(synth_1to1_s32_mono)
L25_SYNTH_MONO_DECL(synth_2to1_mono) L25_SYNTH_MONO_DECL(synth_2to1_8bit_mono)
L25_SYNTH_MONO_DECL(synth_2to1_real_mono) L25_SYNTH_MONO_DECL(synth_2to1_s32_mono)
L25_SYNTH_MONO_DECL(synth_4to1_mono) L25_SYNTH_MONO_DECL(synth_4to1_8bit_mono)
L25_SYNTH_MONO_DECL(synth_4to1_real_mono) L25_SYNTH_MONO_DECL(synth_4to1_s32_mono)
L25_SYNTH_MONO_DECL(synth_ntom_mono) L25_SYNTH_MONO_DECL(synth_ntom_8bit_mono)
L25_SYNTH_MONO_DECL(synth_ntom_real_mono) L25_SYNTH_MONO_DECL(synth_ntom_s32_mono)
L25_SYNTH_MONO_DECL(synth_1to1_m2s) L25_SYNTH_MONO_DECL(synth_1to1_8bit_m2s)
L25_SYNTH_MONO_DECL(synth_1to1_real_m2s) L25_SYNTH_MONO_DECL(synth_1to1_s32_m2s)
L25_SYNTH_MONO_DECL(synth_2to1_m2s) L25_SYNTH_MONO_DECL(synth_2to1_8bit_m2s)
L25_SYNTH_MONO_DECL(synth_2to1_real_m2s) L25_SYNTH_MONO_DECL(synth_2to1_s32_m2s)
L25_SYNTH_MONO_DECL(synth_4to1_m2s) L25_SYNTH_MONO_DECL(synth_4to1_8bit_m2s)
L25_SYNTH_MONO_DECL(synth_4to1_real_m2s) L25_SYNTH_MONO_DECL(synth_4to1_s32_m2s)
L25_SYNTH_MONO_DECL(synth_ntom_m2s) L25_SYNTH_MONO_DECL(synth_ntom_8bit_m2s)
L25_SYNTH_MONO_DECL(synth_ntom_real_m2s) L25_SYNTH_MONO_DECL(synth_ntom_s32_m2s)
L25_SYNTH_MONO_DECL(synth_1to1_8bit_wrap_mono)
L25_SYNTH_MONO_DECL(synth_1to1_8bit_wrap_m2s)
#undef L25_SYNTH_DECL
#undef L25_SYNTH_MONO_DECL
}
