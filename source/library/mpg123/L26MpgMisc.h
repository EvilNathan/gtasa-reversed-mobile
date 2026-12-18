// L26_mpg123: mpg123 1.13.3 misc (compat/dct64/equalizer/feature/icy/
// icy2utf8/index/layer1/layer2/tabinit/synth_8bit) reversed from
// libGTASA.so arm64 (SHA-256 ab39a4ce...). Status: reversed (not verified).
// Layouts from DWARF (mpg123_handle_struct 0xb820, frame_index 0x30,
// al_table 0x04); behaviour from disassembly. Upstream 1.13.3 was used
// only as a logic reference. Labels: TERAMATI = seen in disassembly,
// INFERENSI = inferred name/meaning, BELUM TERBUKTI = not proven.
#pragma once

#include <cstddef>
#include <cstdint>

// glibc declares strdup noexcept, bionic does not; match the
// platform declaration so both host and arm64 compile.
#ifdef __ANDROID__
#define L26_STRDUP_NOEXCEPT
#else
#define L26_STRDUP_NOEXCEPT noexcept
#endif

namespace l26mpg {

struct Mpg123Handle;

// al_table (DWARF frame.h:32, size 4): bits + d. TERAMATI.
struct AlTable {
    int16_t bits;
    int16_t d;
};
static_assert(sizeof(AlTable) == 4, "al_table size");

// frame_index (DWARF index.h:26, size 0x30). TERAMATI offsets.
struct FrameIndex {
    int64_t* data;    // 0x00 off_t*
    int64_t step;     // 0x08 off_t
    int64_t next;     // 0x10 off_t
    size_t size;      // 0x18
    size_t fill;      // 0x20
    size_t grow_size; // 0x28
};
static_assert(sizeof(FrameIndex) == 0x30, "frame_index size");
static_assert(offsetof(FrameIndex, step) == 0x08, "step offset");
static_assert(offsetof(FrameIndex, next) == 0x10, "next offset");
static_assert(offsetof(FrameIndex, size) == 0x18, "size offset");
static_assert(offsetof(FrameIndex, fill) == 0x20, "fill offset");
static_assert(offsetof(FrameIndex, grow_size) == 0x28, "grow offset");

// icy_meta: only the first field (char* data) is touched by the three
// functions in this chunk. TERAMATI. Rest of the struct is not modelled.
struct IcyMeta {
    char* data;
    char reserved[0x10];
};

// mpg123_handle_struct (DWARF frame.h:85, size 0xb820). Only fields used
// by this chunk are named; padding preserves the original offsets.
struct Mpg123Handle {
    char pad_0000[0x4870];
    double* decwin;                    // 0x4870
    char pad_4878[0x4aa8 - 0x4878];
    unsigned char* conv16to8_buf;      // 0x4aa8
    unsigned char* conv16to8;          // 0x4ab0
    char pad_4ab8[0x5bc0 - 0x4ab8];
    double muls[27][64];               // 0x5bc0
    char pad_91c0[0x91d8 - 0x91c0];
    // synths (synth_s) at 0x91d8; first entry is the 1to1 synth used by
    // the 8bit wrappers. INFERENSI for the name, TERAMATI for the call.
    int (*synth_1to1)(double* band, int channel, Mpg123Handle* fr, int outmode);
    char pad_91e0[0x93e8 - 0x91e0];
    const AlTable* alloc;              // 0x93e8
    char pad_93f0[0x93f8 - 0x93f0];
    int (*synth_stereo)(double* band0, double* band1, Mpg123Handle* fr); // 0x93f8
    int (*synth_mono)(double* band, Mpg123Handle* fr);                   // 0x9400
    char pad_9408[0x9410 - 0x9408];
    int stereo;                        // 0x9410
    int jsbound;                       // 0x9414
    int single;                        // 0x9418
    int II_sblimit;                    // 0x941c
    int down_sample_sblimit;           // 0x9420
    char pad_9424[0x9444 - 0x9424];
    int bitrate_index;                 // 0x9444
    int sampling_frequency;            // 0x9448
    char pad_944c[0x9454 - 0x944c];
    int mode;                          // 0x9454
    int mode_ext;                      // 0x9458
    char pad_945c[0x94b0 - 0x945c];
    int bitindex;                      // 0x94b0
    unsigned char* wordpointer;        // 0x94b8
    uint64_t ultmp;                    // 0x94c0
    char pad_94c8[0x94d0 - 0x94c8];
    double maxoutburst;                // 0x94d0
    char pad_94d8[0xb458 - 0x94d8];
    unsigned char* buffer_data;        // 0xb458 (outbuffer.data)
    char pad_b460[0xb468 - 0xb460];
    int64_t buffer_fill;               // 0xb468 (outbuffer.fill, off_t)
    char pad_b470[0xb478 - 0xb470];
    int af_encoding;                   // 0xb478 (audioformat.encoding)
    char pad_b47c[0xb580 - 0xb47c];
    unsigned char p_flags;             // 0xb580 (pars+8; bit5 = quiet) INFERENSI
    char pad_b581[0xb6a8 - 0xb581];
    double p_outscale;                 // 0xb6a8 (inside pars) INFERENSI
    char pad_b6b0[0xb6c8 - 0xb6b0];
    int err;                           // 0xb6c8
    char pad_b6cc[0xb7f0 - 0xb6cc];
    double (*layer1_fraction)[32];     // 0xb7f0
    double (*layer2_fraction)[4][32];  // 0xb7f8
    char pad_b800[0xb820 - 0xb800];
};
static_assert(sizeof(Mpg123Handle) == 0xb820, "mpg123_handle size");
static_assert(offsetof(Mpg123Handle, decwin) == 0x4870, "decwin");
static_assert(offsetof(Mpg123Handle, conv16to8) == 0x4ab0, "conv16to8");
static_assert(offsetof(Mpg123Handle, muls) == 0x5bc0, "muls");
static_assert(offsetof(Mpg123Handle, synth_1to1) == 0x91d8, "synths");
static_assert(offsetof(Mpg123Handle, alloc) == 0x93e8, "alloc");
static_assert(offsetof(Mpg123Handle, synth_stereo) == 0x93f8, "synth_stereo");
static_assert(offsetof(Mpg123Handle, synth_mono) == 0x9400, "synth_mono");
static_assert(offsetof(Mpg123Handle, stereo) == 0x9410, "stereo");
static_assert(offsetof(Mpg123Handle, jsbound) == 0x9414, "jsbound");
static_assert(offsetof(Mpg123Handle, single) == 0x9418, "single");
static_assert(offsetof(Mpg123Handle, II_sblimit) == 0x941c, "II_sblimit");
static_assert(offsetof(Mpg123Handle, down_sample_sblimit) == 0x9420, "down sblimit");
static_assert(offsetof(Mpg123Handle, bitrate_index) == 0x9444, "bitrate_index");
static_assert(offsetof(Mpg123Handle, sampling_frequency) == 0x9448, "sampling_frequency");
static_assert(offsetof(Mpg123Handle, mode) == 0x9454, "mode");
static_assert(offsetof(Mpg123Handle, mode_ext) == 0x9458, "mode_ext");
static_assert(offsetof(Mpg123Handle, bitindex) == 0x94b0, "bitindex");
static_assert(offsetof(Mpg123Handle, wordpointer) == 0x94b8, "wordpointer");
static_assert(offsetof(Mpg123Handle, ultmp) == 0x94c0, "ultmp");
static_assert(offsetof(Mpg123Handle, maxoutburst) == 0x94d0, "maxoutburst");
static_assert(offsetof(Mpg123Handle, buffer_data) == 0xb458, "buffer.data");
static_assert(offsetof(Mpg123Handle, buffer_fill) == 0xb468, "buffer.fill");
static_assert(offsetof(Mpg123Handle, af_encoding) == 0xb478, "af.encoding");
static_assert(offsetof(Mpg123Handle, err) == 0xb6c8, "err");
static_assert(offsetof(Mpg123Handle, layer1_fraction) == 0xb7f0, "layer1.fraction");
static_assert(offsetof(Mpg123Handle, layer2_fraction) == 0xb7f8, "layer2.fraction");

} // namespace l26mpg

// The 28 assigned functions, with their exact (C) symbol names.
extern "C" {

// compat.c
void* INT123_safe_realloc(void* ptr, size_t size);          // 0x2CDD3C
char* strdup(const char* s) L26_STRDUP_NOEXCEPT;                                // 0x2CDD4C (own copy)
int INT123_compat_open(const char* path, int flags);        // 0x2CDD88
int INT123_compat_close(int fd);                            // 0x2CDD90

// dct64.c: out1/out2 are strided by 16 doubles. TERAMATI.
void INT123_dct64(double* out1, double* out2, const double* in); // 0x2CDD94

// equalizer.c: band[32] *= eq[channel][32]
void INT123_do_equalizer(double* band, int channel, const double* eq); // 0x2CE844

// feature.c
int mpg123_feature(int key);                                // 0x2CE970

// icy.c
void INT123_init_icy(l26mpg::IcyMeta* icy);                 // 0x2D0B9C
void INT123_clear_icy(l26mpg::IcyMeta* icy);                // 0x2D1558
void INT123_reset_icy(l26mpg::IcyMeta* icy);                // 0x2D2690

// icy2utf8.c: force != 0 skips the UTF-8 validity check. TERAMATI.
char* INT123_icy2utf8(const char* in, int force);           // 0x2D26BC

// index.c
void INT123_fi_init(l26mpg::FrameIndex* fi);                // 0x2D4440
void INT123_fi_exit(l26mpg::FrameIndex* fi);                // 0x2D4454
int INT123_fi_resize(l26mpg::FrameIndex* fi, size_t newsize); // 0x2D4494
void INT123_fi_add(l26mpg::FrameIndex* fi, int64_t pos);    // 0x2D45C8
int INT123_fi_set(l26mpg::FrameIndex* fi, const int64_t* data,
                  int64_t step, size_t fill);               // 0x2D46AC
void INT123_fi_reset(l26mpg::FrameIndex* fi);               // 0x2D4720

// layer1.c / layer2.c
int INT123_do_layer1(l26mpg::Mpg123Handle* fr);             // 0x2D4734
void INT123_init_layer12(void);                             // 0x2D501C
void INT123_init_layer12_stuff(
    l26mpg::Mpg123Handle* fr,
    double* (*init_table)(l26mpg::Mpg123Handle*, double*, int)); // 0x2D52FC
double* INT123_init_layer12_table(l26mpg::Mpg123Handle* fr,
                                  double* table, int m);    // 0x2D5354
int INT123_do_layer2(l26mpg::Mpg123Handle* fr);             // 0x2D5410

// tabinit.c
void INT123_prepare_decode_tables(void);                     // 0x2DB4E0
int INT123_make_conv16to8_table(l26mpg::Mpg123Handle* fr);  // 0x2E1714
void INT123_make_decode_tables(l26mpg::Mpg123Handle* fr);   // 0x2E1918

// synth_8bit.h wrappers. Return value is whatever the inner synth left
// in the return register in the original (not set by the wrapper);
// modelled as void. BELUM TERBUKTI that callers ignore it.
void INT123_synth_1to1_8bit_wrap(double* band, int channel,
                                 l26mpg::Mpg123Handle* fr, int outmode); // 0x2E1A50
void INT123_synth_1to1_8bit_wrap_mono(double* band,
                                      l26mpg::Mpg123Handle* fr);         // 0x2E1B18
void INT123_synth_1to1_8bit_wrap_m2s(double* band,
                                     l26mpg::Mpg123Handle* fr);          // 0x2E1BC4

// External global used by dct64/prepare_decode_tables (defined in
// L26MpgMisc.cpp, pre-initialised to pnts_storage). TERAMATI:
// double* pnts[5].
extern double* INT123_pnts[5];

} // extern "C"
