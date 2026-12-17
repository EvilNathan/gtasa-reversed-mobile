#pragma once

// L48_zlib: zlib 1.1.3 inflate-side + utility chunk (25 functions)
//   adler32.c compress.c crc32.c infblock.c infcodes.c inffast.c
//   inftrees.c infutil.c uncompr.c zutil.c
//   (DWARF path RWMBR/SDK/tool/png/zlib113/*.c)
// reversed from libGTASA.so SHA-256
// ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355.
// Status: reversed, NOT verified on device.
// Claims TERAMATI (disassembly/DWARF/relocations/table bytes read
// from the binary) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layouts TERAMATI via DWARF + store/load offsets:
//   z_stream_s          0x70, fields at the LP64 zlib offsets.
//   inflate_blocks_state 0x70, inflate_codes_state 0x30 (below).
//   huft                 8 bytes: e@0, b@1, pad@2..3, v.n@4.
//     QUIRK vs upstream 1.1.3: the sub-table link is NOT a pointer;
//     v.n holds the entry offset from the current table entry to
//     the sub-table (TERAMATI in huft_build/inflate_codes/
//     inflate_fast: tree += v.n + (bitb & mask[e])).  This is what
//     lets fixed_tl/fixed_td be plain .data tables (512/32 huft,
//     extracted byte-exact into the .cpp).
//   crc_table            256 x uLong (8-byte entries, TERAMATI
//     ldr x,[table,idx,lsl#3]); values equal the standard
//     polynomial 0xEDB88320 table (verified entry by entry), so
//     the .cpp generates it from the polynomial instead of
//     embedding 256 constants.  get_crc_table returns it.
//
// Dependencies outside this chunk (declared extern "C" below,
// PLT targets TERAMATI via GOT relocations): deflateInit_,
// deflate, deflateEnd, inflateInit_, inflate, inflateEnd.  On the
// host these resolve to platform zlib (z_stream layout identical
// LP64); in the full tree they are chunk L47's.  memcpy/calloc/
// free are libc (zcalloc/zcfree tail-call them, TERAMATI).

#include <cstddef>
#include <cstdint>

namespace gtasa::lib::zlib113 {

using Byte = std::uint8_t;
using uInt = std::uint32_t;
using uLong = std::uint64_t;  // LP64 target (TERAMATI)

inline constexpr int kZOk = 0;
inline constexpr int kZStreamEnd = 1;
inline constexpr int kZNeedDict = 2;
inline constexpr int kZStreamError = -2;
inline constexpr int kZDataError = -3;
inline constexpr int kZMemError = -4;
inline constexpr int kZBufError = -5;

struct ZStream {
    const Byte* next_in;   // 0x00
    uInt avail_in;         // 0x08
    uInt pad0c_;
    uLong total_in;        // 0x10
    Byte* next_out;        // 0x18
    uInt avail_out;        // 0x20
    uInt pad24_;
    uLong total_out;       // 0x28
    const char* msg;       // 0x30
    void* state;           // 0x38
    void* (*zalloc)(void*, uInt, uInt);  // 0x40
    void (*zfree)(void*, void*);         // 0x48
    void* opaque;          // 0x50
    int data_type;         // 0x58
    uInt pad5c_;
    uLong adler;           // 0x60
    uLong reserved;        // 0x68
};
static_assert(sizeof(ZStream) == 0x70, "z_stream_s size");
static_assert(offsetof(ZStream, avail_in) == 0x08, "offset");
static_assert(offsetof(ZStream, total_in) == 0x10, "offset");
static_assert(offsetof(ZStream, next_out) == 0x18, "offset");
static_assert(offsetof(ZStream, avail_out) == 0x20, "offset");
static_assert(offsetof(ZStream, total_out) == 0x28, "offset");
static_assert(offsetof(ZStream, msg) == 0x30, "offset");
static_assert(offsetof(ZStream, zalloc) == 0x40, "offset");
static_assert(offsetof(ZStream, zfree) == 0x48, "offset");
static_assert(offsetof(ZStream, opaque) == 0x50, "offset");
static_assert(offsetof(ZStream, adler) == 0x60, "offset");

struct Huft {
    Byte e;        // 0x00: extra bits / flags (16=len, 32=end, 64=bad)
    Byte b;        // 0x01: bits in this code
    std::uint16_t pad_;
    uInt n;        // 0x04: literal/length/dist base, or sub-table offset
};
static_assert(sizeof(Huft) == 8, "huft size");
static_assert(offsetof(Huft, n) == 4, "offset");

struct InflateCodesState {
    int mode;  // 0x00
    uInt len;  // 0x04
    union {    // 0x08
        struct {
            Huft* tree;  // +0x00
            uInt need;   // +0x08
            uInt pad_;
        } code;
        uInt lit;
        struct {
            uInt get;   // +0x00
            uInt dist;  // +0x04
        } copy;
        char raw[0x10];
    } sub;
    Byte lbits;  // 0x18
    Byte dbits;  // 0x19
    Byte pad1a_[6];
    Huft* ltree;  // 0x20
    Huft* dtree;  // 0x28
};
static_assert(sizeof(InflateCodesState) == 0x30, "codes state size");
static_assert(offsetof(InflateCodesState, lbits) == 0x18, "offset");
static_assert(offsetof(InflateCodesState, ltree) == 0x20, "offset");
static_assert(offsetof(InflateCodesState, dtree) == 0x28, "offset");

using CheckFn = uLong (*)(uLong, const Byte*, uInt);

struct InflateBlocksState {
    int mode;  // 0x00
    uInt pad04_;
    union {  // 0x08, size 0x20
        uInt left;
        struct {
            uInt table;   // +0x00 (abs 0x08)
            uInt index;   // +0x04 (abs 0x0c)
            uInt* blens;  // +0x08 (abs 0x10)
            uInt bb;      // +0x10 (abs 0x18)
            Huft* tb;     // +0x18 (abs 0x20)
        } trees;
        struct {
            InflateCodesState* codes;
        } decode;
        char raw[0x20];
    } sub;
    int last;    // 0x28
    uInt bitk;   // 0x2c
    uLong bitb;  // 0x30
    Huft* hufts;   // 0x38
    Byte* window;  // 0x40
    Byte* end;     // 0x48
    Byte* read;    // 0x50
    Byte* write;   // 0x58
    CheckFn checkfn;  // 0x60
    uLong check;      // 0x68
};
static_assert(sizeof(InflateBlocksState) == 0x70, "blocks state size");
static_assert(offsetof(InflateBlocksState, last) == 0x28, "offset");
static_assert(offsetof(InflateBlocksState, bitk) == 0x2c, "offset");
static_assert(offsetof(InflateBlocksState, bitb) == 0x30, "offset");
static_assert(offsetof(InflateBlocksState, hufts) == 0x38, "offset");
static_assert(offsetof(InflateBlocksState, window) == 0x40, "offset");
static_assert(offsetof(InflateBlocksState, end) == 0x48, "offset");
static_assert(offsetof(InflateBlocksState, read) == 0x50, "offset");
static_assert(offsetof(InflateBlocksState, write) == 0x58, "offset");
static_assert(offsetof(InflateBlocksState, checkfn) == 0x60, "offset");
static_assert(offsetof(InflateBlocksState, check) == 0x68, "offset");

// ---- the 25 functions of chunk L48 (address, size) ----------------
// adler32.c
uLong adler32(uLong adler, const Byte* buf, uInt len);          // 0x2ADD7C 468
// compress.c
int compress2(Byte* dest, uLong* dest_len, const Byte* source,
              uLong source_len, int level);                     // 0x2ADF50 172
int compress(Byte* dest, uLong* dest_len, const Byte* source,
             uLong source_len);                                 // 0x2ADFFC 172
// crc32.c
const uLong* get_crc_table();                                   // 0x2AE0A8 12
uLong crc32(uLong crc, const Byte* buf, uInt len);              // 0x2AE0B4 276
// infblock.c
void inflate_blocks_reset(InflateBlocksState* s, ZStream* z,
                          uLong* c);                            // 0x2B1BD0 148
InflateBlocksState* inflate_blocks_new(ZStream* z, CheckFn checkfn,
                                       uInt w);                 // 0x2B1C64 216
int inflate_blocks(InflateBlocksState* s, ZStream* z, int r);   // 0x2B1D3C 3060
int inflate_blocks_free(InflateBlocksState* s, ZStream* z);     // 0x2B2930 176
void inflate_set_dictionary(InflateBlocksState* s,
                            const Byte* d, uInt n);             // 0x2B29E0 56
int inflate_blocks_sync_point(InflateBlocksState* s);           // 0x2B2A18 16
// infcodes.c
InflateCodesState* inflate_codes_new(uInt lbits, uInt dbits,
                                     Huft* ltree, Huft* dtree,
                                     ZStream* z);               // 0x2B2A28 92
int inflate_codes(InflateBlocksState* s, ZStream* z, int r);    // 0x2B2A84 1740
void inflate_codes_free(InflateCodesState* c, ZStream* z);      // 0x2B3150 20
// inffast.c
int inflate_fast(uInt lbits, uInt dbits, Huft* ltree, Huft* dtree,
                 InflateBlocksState* s, ZStream* z);           // 0x2B3164 1272
// inftrees.c
int inflate_trees_bits(uInt* c, uInt* bb, Huft** tb, Huft* hp,
                       ZStream* z);                            // 0x2B4040 228
// QUIRK signature (TERAMATI): two extra params vs upstream --
// z_used is the in/out huft-entry counter (upstream local `z`,
// shared across the two calls in inflate_trees_dynamic) and
// v is a caller-allocated uInt[n] workspace (upstream local
// v[288]); callers allocate it (19 or 288 entries) and free it.
int huft_build(uInt* b, uInt n, uInt s, const uInt* d,
               const uInt* e, Huft** t, uInt* m, Huft* hp,
               uInt* z_used, uInt* v);                          // 0x2B4124 1504
int inflate_trees_dynamic(uInt nl, uInt nd, uInt* c, uInt* bl,
                          uInt* bd, Huft** tl, Huft** td,
                          Huft* hp, ZStream* z);                // 0x2B4704 432
int inflate_trees_fixed(uInt* bl, uInt* bd, Huft** tl,
                        Huft** td);                             // 0x2B48B4 48
// infutil.c
int inflate_flush(InflateBlocksState* s, ZStream* z, int r);    // 0x2B48E4 352
// uncompr.c
int uncompress(Byte* dest, uLong* dest_len, const Byte* source,
               uLong source_len);                               // 0x2B6770 172
// zutil.c
const char* zlibVersion();                                      // 0x2B681C 12
const char* zError(int err);                                    // 0x2B6828 24
void* zcalloc(void* opaque, uInt items, uInt size);             // 0x2B6840 12
void zcfree(void* opaque, void* ptr);                           // 0x2B684C 8

}  // namespace gtasa::lib::zlib113

// External dependencies (other chunks / platform zlib), C symbols
// exactly as the PLT relocations name them (TERAMATI).
extern "C" {
int deflateInit_(gtasa::lib::zlib113::ZStream* strm, int level,
                 const char* version, int stream_size);
int deflate(gtasa::lib::zlib113::ZStream* strm, int flush);
int deflateEnd(gtasa::lib::zlib113::ZStream* strm);
int inflateInit_(gtasa::lib::zlib113::ZStream* strm,
                 const char* version, int stream_size);
int inflate(gtasa::lib::zlib113::ZStream* strm, int flush);
int inflateEnd(gtasa::lib::zlib113::ZStream* strm);
}
