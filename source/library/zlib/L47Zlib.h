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
// shortcut: DeflateState di bawah layout-nya sendiri, TIDAK binary-compatible dengan
//   deflate_state target (TERAMATI stride ct_data target 4 byte) dan tidak bisa
//   dipertukarkan dengan state platform; upgrade bila interop biner dituntut.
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
    std::uint16_t freq = 0;
    std::uint16_t code = 0;  // union code/dad di 1.1.3
    std::uint16_t dad = 0;
    std::uint8_t len = 0;
    std::uint8_t depth = 0;
};

struct TreeDesc {
    CtData* dyn_tree = nullptr;
    const CtData* static_tree = nullptr;
    const int* extra_bits = nullptr;
    int extra_base = 0;
    int elems = 0;
    int max_length = 0;
    int max_code = 0;
};

using Pos = std::uint16_t;

struct DeflateState {
    ::z_stream* strm = nullptr;
    int status = 0;
    unsigned char* pending = nullptr;
    std::size_t pending_capacity = 0;
    std::size_t pending_count = 0;  // byte valid di pending
    unsigned bi_buf = 0;
    int bi_valid = 0;

    unsigned char* window = nullptr;
    unsigned w_size = 32768;
    unsigned w_bits = 15;
    unsigned w_mask = 32767;
    Pos* prev = nullptr;   // ukuran w_size
    Pos* head = nullptr;   // ukuran hash_size
    unsigned hash_size = 32768;
    unsigned hash_bits = 15;
    unsigned hash_mask = 32767;
    unsigned hash_shift = 0;
    unsigned ins_h = 0;

    unsigned prev_length = 0;
    unsigned match_available = 0;
    unsigned match_start = 0;
    unsigned strstart = 0;
    long block_start = 0;
    unsigned lookahead = 0;
    unsigned max_chain_length = 4096;
    unsigned max_lazy = 258;
    unsigned nice_length = 258;
    int level = 6;
    int strategy = 0;

    const unsigned char* next_in = nullptr;
    unsigned avail_in = 0;
    unsigned long adler = 1;

    CtData dyn_ltree[kHeapSize];
    CtData dyn_dtree[2 * kDistCodes + 1];
    CtData bl_tree[2 * kBlCodes + 1];
    TreeDesc l_desc, d_desc, bl_desc;
    int heap[kHeapSize];
    int heap_len = 0;
    int heap_max = 0;
    unsigned depth[kHeapSize] = {};
    unsigned char bl_count[16] = {};
    int opt_len = 0;
    int static_len = 0;
    unsigned matches = 0;
    unsigned last_lit = 0;
    unsigned last_dist = 0;
    unsigned last_flags = 0;
    unsigned char* l_buf = nullptr;  // literal, atau panjang-3 untuk match (1.1.3)
    std::uint16_t* dist_buf = nullptr;
    unsigned lit_bufsize = 0;
};

// gz_stream minimal untuk check_header (layout sendiri, bukan gz_stream 1.1.3).
struct GzStream {
    std::FILE* file = nullptr;
    int transparent = 0;
    int mode = 'r';
    int eof = 0;
};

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
int destroy(::gzFile file);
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
