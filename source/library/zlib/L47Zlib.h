// L47_zlib: zlib 1.1.3 (RWMBR/SDK/tool/png/zlib113/{gzio,deflate,trees,inflate}.c)
// reversed from libGTASA.so SHA-256 ab39a4ce...073355. Status: reversed (not verified).
//
// TERAMATI (disassembly): deflateInit_ forwards method=8, windowBits=15, memLevel=8,
//   strategy=0; inflateInit_ forwards windowBits=15; gzopen forwards fd=-1 to gz_open;
//   gztell = gzseek(f,0,SEEK_CUR); gzeof: NULL->0, mode!='r'->0, else eof flag;
//   gzputs = gzwrite(f,s,strlen(s)); gzgetc/gzputc via gzread/gzwrite of 1 byte, -1 on short;
//   inflateSyncPoint: NULL strm/state/blocks -> Z_STREAM_ERROR, else tail-call
//   inflate_blocks_sync_point (chunk lain); z_stream.state at +0x38, zfree +0x48,
//   opaque +0x50 (layout sama dengan zlib platform LP64).
// INFERENSI: semantik API publik identik zlib platform.
// shortcut: API publik didelegasikan ke zlib platform (1.3.x di host uji) alih-alih
//   port 1.1.3 baris-per-baris; byte hasil kompresi bisa beda dari 1.1.3 walau format
//   sama, upgrade bila byte-identical 1.1.3 dituntut.
// Batch4: DeflateState di bawah layout deflate_state target persis
//   (DWARF internal_state 0x1720, deflate.h:82; ct_data_s 4 byte
//   fc{freq,code}/dl{dad,len} ush; tree_desc_s 0x18; static_tree_desc
//   {static_tree,extra_bits,extra_base,elems,max_length} dari relokasi
//   static_l/d/bl_desc 0x85bdc0/0x85bde0/0x85be00). Field sesudah
//   0x1720 hanya compat host-test (pending_capacity/next_in/avail_in
//   + z_stream tertanam bila strm null), tidak disentuh orig.
#pragma once
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <zlib.h>
#undef gzgetc  // makro platform; fungsi asli 1.1.3 yang dideklarasikan di bawah

namespace gtasa::lib::zlib113 {

inline constexpr int kLengthCodes = 286;   // L_CODES
inline constexpr int kDistCodes = 30;      // D_CODES
inline constexpr int kBlCodes = 19;        // BL_CODES
inline constexpr int kHeapSize = 2 * kLengthCodes + 1;
inline constexpr int kEndBlock = 256;
inline constexpr int kMaxMatch = 258;
inline constexpr int kMinMatch = 3;

enum class BlockState { need_more, block_done, finish_started, finish_done };

struct CtData {
    union { std::uint16_t freq; std::uint16_t code; };
    union { std::uint16_t dad; std::uint16_t len; };
};
static_assert(sizeof(CtData) == 4, "ct_data_s DWARF");

struct StaticTreeDesc {
    const CtData* static_tree = nullptr;  // +0x00
    const int* extra_bits = nullptr;      // +0x08
    int extra_base = 0;                   // +0x10
    int elems = 0;                        // +0x14
    int max_length = 0;                   // +0x18
};
struct TreeDesc {
    CtData* dyn_tree = nullptr;           // +0x00
    int max_code = 0;                     // +0x08
    const StaticTreeDesc* stat_desc = nullptr;  // +0x10
};
static_assert(sizeof(TreeDesc) == 0x18, "tree_desc_s DWARF");

using Pos = std::uint16_t;

// internal_state DWARF 0x1720. Nama pending/pending_count/dist_buf
// dipertahankan untuk host test: pending=pending_buf+0x10,
// pending_count=pending+0x28, dist_buf=d_buf+0x16f8.
struct DeflateState {
    ::z_stream* strm = nullptr;           // 0x00
    int status = 0;                       // 0x08
    char _pad0c[4];
    unsigned char* pending = nullptr;     // 0x10 pending_buf
    unsigned long pending_buf_size = 0;   // 0x18
    unsigned char* pending_out = nullptr; // 0x20
    int pending_count = 0;                // 0x28 pending
    int noheader = 0;                     // 0x2c
    unsigned char data_type = 0;          // 0x30
    unsigned char method = 8;             // 0x31
    char _pad32[2];
    int last_flush = 0;                   // 0x34
    unsigned w_size = 32768;              // 0x38
    unsigned w_bits = 15;                 // 0x3c
    unsigned w_mask = 32767;              // 0x40
    char _pad44[4];
    unsigned char* window = nullptr;      // 0x48
    unsigned long window_size = 0;        // 0x50
    Pos* prev = nullptr;                  // 0x58
    Pos* head = nullptr;                  // 0x60
    unsigned ins_h = 0;                   // 0x68
    unsigned hash_size = 32768;           // 0x6c
    unsigned hash_bits = 15;              // 0x70
    unsigned hash_mask = 32767;           // 0x74
    unsigned hash_shift = 0;              // 0x78
    char _pad7c[4];
    long block_start = 0;                 // 0x80
    unsigned match_length = 0;            // 0x88
    unsigned prev_match = 0;              // 0x8c
    int match_available = 0;              // 0x90
    unsigned strstart = 0;                // 0x94
    unsigned match_start = 0;             // 0x98
    unsigned lookahead = 0;               // 0x9c
    unsigned prev_length = 0;             // 0xa0
    unsigned max_chain_length = 4096;     // 0xa4
    unsigned max_lazy_match = 258;        // 0xa8
    int level = 6;                        // 0xac
    int strategy = 0;                     // 0xb0
    unsigned good_match = 0;              // 0xb4
    int nice_match = 258;                 // 0xb8
    CtData dyn_ltree[kHeapSize];          // 0xbc
    CtData dyn_dtree[2 * kDistCodes + 1]; // 0x9b0
    CtData bl_tree[2 * kBlCodes + 1];     // 0xaa4
    TreeDesc l_desc;                      // 0xb40
    TreeDesc d_desc;                      // 0xb58
    TreeDesc bl_desc;                     // 0xb70
    std::uint16_t bl_count[16] = {};      // 0xb88
    int heap[kHeapSize];                  // 0xba8
    int heap_len = 0;                     // 0x149c
    int heap_max = 0;                     // 0x14a0
    unsigned char depth[kHeapSize] = {};  // 0x14a4
    char _pad16e5[3];
    unsigned char* l_buf = nullptr;       // 0x16e8
    unsigned lit_bufsize = 0;             // 0x16f0
    unsigned last_lit = 0;                // 0x16f4
    std::uint16_t* dist_buf = nullptr;    // 0x16f8 d_buf
    unsigned long opt_len = 0;            // 0x1700
    unsigned long static_len = 0;         // 0x1708
    unsigned matches = 0;                 // 0x1710
    int last_eob_len = 8;                 // 0x1714
    std::uint16_t bi_buf = 0;             // 0x1718
    char _pad171a[2];
    int bi_valid = 0;                     // 0x171c
    // --- compat host-test saja (di luar 0x1720 orig) ---
    std::size_t pending_capacity = 0;
    const unsigned char* next_in = nullptr;
    unsigned avail_in = 0;
    ::z_stream compat_strm{};
    bool compat_strm_active = false;
};
static_assert(offsetof(DeflateState, pending) == 0x10, "");
static_assert(offsetof(DeflateState, pending_count) == 0x28, "");
static_assert(offsetof(DeflateState, window) == 0x48, "");
static_assert(offsetof(DeflateState, dyn_ltree) == 0xbc, "");
static_assert(offsetof(DeflateState, dyn_dtree) == 0x9b0, "");
static_assert(offsetof(DeflateState, bl_tree) == 0xaa4, "");
static_assert(offsetof(DeflateState, l_desc) == 0xb40, "");
static_assert(offsetof(DeflateState, bl_count) == 0xb88, "");
static_assert(offsetof(DeflateState, heap) == 0xba8, "");
static_assert(offsetof(DeflateState, depth) == 0x14a4, "");
static_assert(offsetof(DeflateState, l_buf) == 0x16e8, "");
static_assert(offsetof(DeflateState, dist_buf) == 0x16f8, "");
static_assert(offsetof(DeflateState, opt_len) == 0x1700, "");
static_assert(offsetof(DeflateState, bi_buf) == 0x1718, "");
static_assert(offsetof(DeflateState, pending_capacity) == 0x1720, "");

// gz_stream 1.1.3 layout DWARF (0xb8): stream@0, z_err@0x70,
// z_eof@0x74, file@0x78, inbuf@0x80, outbuf@0x88, crc@0x90,
// msg@0x98, path@0xa0, transparent@0xa8, mode@0xac,
// startpos@0xb0. TERAMATI disasm check_header/destroy ab39a4ce.
struct GzStream {
    ::z_stream stream{};
    int z_err = 0;
    int z_eof = 0;
    std::FILE* file = nullptr;
    unsigned char* inbuf = nullptr;
    unsigned char* outbuf = nullptr;
    unsigned long crc = 0;
    char* msg = nullptr;
    char* path = nullptr;
    int transparent = 0;
    char mode = 'r';
    char pad_[3]{};
    ::z_off_t startpos = 0;
};
static_assert(sizeof(GzStream) == 0xb8, "gz_stream DWARF");
static_assert(offsetof(GzStream, z_err) == 0x70, "");
static_assert(offsetof(GzStream, file) == 0x78, "");
static_assert(offsetof(GzStream, inbuf) == 0x80, "");
static_assert(offsetof(GzStream, msg) == 0x98, "");
static_assert(offsetof(GzStream, transparent) == 0xa8, "");
static_assert(offsetof(GzStream, mode) == 0xac, "");

// --- deflate.c ---
int deflateInit_(::z_streamp strm, int level, const char* version, int stream_size);
int deflateInit2_(::z_streamp strm, int level, int method, int window_bits,
                  int mem_level, int strategy, const char* version, int stream_size);
int deflateEnd(::z_streamp strm);
int deflateReset(::z_streamp strm);
int deflateSetDictionary(::z_streamp strm, const unsigned char* dictionary, unsigned dict_length);
int deflateParams(::z_streamp strm, int level, int strategy);
int deflate(::z_streamp strm, int flush);
int deflateCopy(::z_streamp dest, ::z_streamp source);
BlockState deflate_stored(DeflateState* s, int flush);
BlockState deflate_fast(DeflateState* s, int flush);
BlockState deflate_slow(DeflateState* s, int flush);
void fill_window(DeflateState* s);
unsigned longest_match(DeflateState* s, unsigned cur_match);

// --- gzio.c ---
::gzFile gzopen(const char* path, const char* mode);
::gzFile gz_open(const char* path, const char* mode, int fd);
::gzFile gzdopen(int fd, const char* mode);
int gzsetparams(::gzFile file, int level, int strategy);
int gzread(::gzFile file, void* buf, unsigned len);
int check_header(GzStream* s);
int gzgetc(::gzFile file);
char* gzgets(::gzFile file, char* buf, int len);
int gzwrite(::gzFile file, const void* buf, unsigned len);
int gzprintf(::gzFile file, const char* format, ...);
int gzputc(::gzFile file, int c);
int gzputs(::gzFile file, const char* s);
int gzflush(::gzFile file, int flush);
::z_off_t gzseek(::gzFile file, ::z_off_t offset, int whence);
int gzrewind(::gzFile file);
::z_off_t gztell(::gzFile file);
int gzeof(::gzFile file);
int gzclose(::gzFile file);
int destroy(GzStream* s);
const char* gzerror(::gzFile file, int* errnum);

// --- inflate.c ---
int inflateReset(::z_streamp strm);
int inflateEnd(::z_streamp strm);
int inflateInit2_(::z_streamp strm, int window_bits, const char* version, int stream_size);
int inflateInit_(::z_streamp strm, const char* version, int stream_size);
int inflate(::z_streamp strm, int flush);
int inflateSetDictionary(::z_streamp strm, const unsigned char* dictionary, unsigned dict_length);
int inflateSync(::z_streamp strm);
int inflateSyncPoint(::z_streamp strm);

// --- trees.c ---
void _tr_init(DeflateState* s);
void init_block(DeflateState* s);
void _tr_stored_block(DeflateState* s, const char* buf, unsigned long stored_len, int last);
void _tr_align(DeflateState* s);
void _tr_flush_block(DeflateState* s, const char* buf, unsigned long stored_len, int last);
void build_tree(DeflateState* s, TreeDesc* desc);
void compress_block(DeflateState* s, const CtData* ltree, const CtData* dtree);
int _tr_tally(DeflateState* s, unsigned dist, unsigned lc);
void pqdownheap(DeflateState* s, CtData* tree, int k);
void send_tree(DeflateState* s, CtData* tree, int max_code);

}  // namespace gtasa::lib::zlib113
