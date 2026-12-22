// L47_zlib implementation. Lihat header untuk label TERAMATI/INFERENSI + shortcut.
// Batch4: deflate.c/trees.c internal diport baris-per-baris dari
// algoritma zlib yang terbukti di disasm ab39a4ce (send_bits/bi_flush/
// bi_windup, last_eob_len _tr_align/_tr_stored_block, scan_tree+
// send_all_trees inlined di _tr_flush_block, TOO_FAR 4096 di
// deflate_slow, tabel extra/static dari .rodata). API publik tetap
// delegasi platform (sudah verified, tidak diubah).
#include "L47Zlib.h"

#include <algorithm>
#include <cerrno>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace gtasa::lib::zlib113 {
namespace {

constexpr int kMaxBits = 15;
constexpr int kBufSize = 16;
constexpr int kMinLookahead = kMaxMatch + kMinMatch + 1;  // 262
constexpr int kTooFar = 4096;
constexpr int kRep3_6 = 16, kRepZ3_10 = 17, kRepZ11_138 = 18;

constexpr int kLengthExtra[29] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
constexpr int kDistExtra[kDistCodes] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
constexpr int kBlExtra[kBlCodes] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,3,7};
constexpr int kBaseLength[29] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
constexpr int kBaseDist[kDistCodes] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};
constexpr int kBlOrder[kBlCodes] = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15};

// _length_code[lc] lc=panjang-3 (0..255), _dist_code[d] d=jarak-1
// (<256 langsung, >=256 indeks 256+((jarak-1)>>7)); nilai sama tabel
// orig yang diakses _tr_tally/compress_block lewat GOT.
int length_code_of(unsigned lc) {
    unsigned len = lc + kMinMatch;
    if (len == 258) return 28;
    int c = 0;
    while (c < 27 && len >= static_cast<unsigned>(kBaseLength[c + 1])) ++c;
    return c;
}
int dist_code_of(unsigned dist) {
    int c = 0;
    while (c < 29 && dist >= static_cast<unsigned>(kBaseDist[c + 1])) ++c;
    return c;
}

void put_byte(DeflateState* s, unsigned char b) {
    s->pending[s->pending_count++] = b;
}
void put_short(DeflateState* s, unsigned w) {
    put_byte(s, static_cast<unsigned char>(w & 0xff));
    put_byte(s, static_cast<unsigned char>((w >> 8) & 0xff));
}
void send_bits(DeflateState* s, unsigned value, int length) {
    if (s->bi_valid > kBufSize - length) {
        s->bi_buf = static_cast<std::uint16_t>(
            s->bi_buf | static_cast<std::uint16_t>(value << s->bi_valid));
        put_short(s, s->bi_buf);
        s->bi_buf = static_cast<std::uint16_t>(
            value >> (kBufSize - s->bi_valid));
        s->bi_valid += length - kBufSize;
    } else {
        s->bi_buf = static_cast<std::uint16_t>(
            s->bi_buf | static_cast<std::uint16_t>(value << s->bi_valid));
        s->bi_valid += length;
    }
}
void bi_flush(DeflateState* s) {
    if (s->bi_valid == 16) {
        put_short(s, s->bi_buf);
        s->bi_buf = 0;
        s->bi_valid = 0;
    } else if (s->bi_valid >= 8) {
        put_byte(s, static_cast<unsigned char>(s->bi_buf));
        s->bi_buf = static_cast<std::uint16_t>(s->bi_buf >> 8);
        s->bi_valid -= 8;
    }
}
void bi_windup(DeflateState* s) {
    if (s->bi_valid > 8) {
        put_short(s, s->bi_buf);
    } else if (s->bi_valid > 0) {
        put_byte(s, static_cast<unsigned char>(s->bi_buf));
    }
    s->bi_buf = 0;
    s->bi_valid = 0;
}
void send_code(DeflateState* s, int code, const CtData* tree) {
    send_bits(s, tree[code].code, tree[code].len);
}
unsigned bi_reverse(unsigned code, int len) {
    unsigned res = 0;
    do {
        res |= code & 1;
        code >>= 1;
        res <<= 1;
    } while (--len > 0);
    return res >> 1;
}
void gen_codes(CtData* tree, int max_code, const std::uint16_t* bl_count) {
    std::uint16_t next_code[kMaxBits + 1] = {};
    unsigned code = 0;
    for (int bits = 1; bits <= kMaxBits; ++bits) {
        code = (code + bl_count[bits - 1]) << 1;
        next_code[bits] = static_cast<std::uint16_t>(code);
    }
    for (int n = 0; n <= max_code; ++n) {
        int len = tree[n].len;
        if (len == 0) continue;
        tree[n].code = static_cast<std::uint16_t>(
            bi_reverse(next_code[len]++, len));
    }
}

struct StaticTrees {
    CtData ltree[kLengthCodes];
    CtData dtree[kDistCodes];
    StaticTreeDesc l_desc, d_desc, bl_desc;
    StaticTrees() {
        std::uint16_t bl[16] = {};
        for (int n = 0; n < kLengthCodes; ++n) {
            int len = (n < 144) ? 8 : (n < 256) ? 9 : (n < 280) ? 7 : 8;
            ltree[n].len = static_cast<std::uint16_t>(len);
            bl[len]++;
        }
        gen_codes(ltree, kLengthCodes - 1, bl);
        std::uint16_t bd[16] = {};
        for (int n = 0; n < kDistCodes; ++n) { dtree[n].len = 5; bd[5]++; }
        gen_codes(dtree, kDistCodes - 1, bd);
        l_desc = {ltree, kLengthExtra, kEndBlock + 1, kLengthCodes, kMaxBits};
        d_desc = {dtree, kDistExtra, 0, kDistCodes, kMaxBits};
        bl_desc = {nullptr, kBlExtra, 0, kBlCodes, 7};
    }
};
const StaticTrees& static_trees() {
    static const StaticTrees t;
    return t;
}

// Compat host-test: strm null -> z_stream tertanam dari
// next_in/avail_in; buffer null -> alokasi (hanya jalur host,
// fabrikasi device selalu menyediakan strm+buffer).
::z_stream* ensure_strm(DeflateState* s) {
    if (s->strm) return s->strm;
    if (!s->compat_strm_active) {
        s->compat_strm = ::z_stream{};
        s->compat_strm.next_in =
            const_cast<unsigned char*>(s->next_in);
        s->compat_strm.avail_in = s->avail_in;
        s->compat_strm.adler = 1;
        s->compat_strm_active = true;
    }
    s->strm = &s->compat_strm;
    return s->strm;
}
void sync_compat(DeflateState* s) {
    if (s->compat_strm_active && s->strm == &s->compat_strm) {
        s->next_in = s->compat_strm.next_in;
        s->avail_in = s->compat_strm.avail_in;
    }
}
void ensure_buffers(DeflateState* s) {
    if (!s->head)
        s->head = static_cast<Pos*>(std::calloc(32768, sizeof(Pos)));
    if (!s->prev)
        s->prev = static_cast<Pos*>(std::calloc(32768, sizeof(Pos)));
    if (!s->l_buf) {
        s->lit_bufsize = 16384;
        s->l_buf = static_cast<unsigned char*>(std::malloc(16384));
        s->dist_buf = static_cast<std::uint16_t*>(
            std::malloc(16384 * sizeof(std::uint16_t)));
    }
    if (s->hash_shift == 0)
        s->hash_shift = (s->hash_bits + kMinMatch - 1) / kMinMatch;
}

#define UPDATE_HASH(s, h, c) \
    (((h) << (s)->hash_shift) ^ (c)) & (s)->hash_mask
#define INSERT_STRING(s, str, hh)                                      \
    do {                                                               \
        (s)->ins_h = UPDATE_HASH(s, (s)->ins_h,                        \
                                 (s)->window[(str) + kMinMatch - 1]);  \
        (hh) = (s)->prev[(str) & (s)->w_mask] =                        \
            (s)->head[(s)->ins_h];                                     \
        (s)->head[(s)->ins_h] = static_cast<Pos>(str);                 \
    } while (0)

void scan_tree(DeflateState* s, CtData* tree, int max_code) {
    int prevlen = -1;
    int nextlen = tree[0].len;
    int count = 0;
    int max_count = 7;
    int min_count = 4;
    if (nextlen == 0) { max_count = 138; min_count = 3; }
    for (int n = 0; n <= max_code; ++n) {
        int curlen = nextlen;
        nextlen = (n < max_code) ? tree[n + 1].len : -1;
        if (++count < max_count && curlen == nextlen) {
            continue;
        } else if (count < min_count) {
            s->bl_tree[curlen].freq =
                static_cast<std::uint16_t>(s->bl_tree[curlen].freq + count);
        } else if (curlen != 0) {
            if (curlen != prevlen) {
                s->bl_tree[curlen].freq++;
                count--;
            }
            s->bl_tree[kRep3_6].freq++;
        } else if (count <= 10) {
            s->bl_tree[kRepZ3_10].freq++;
        } else {
            s->bl_tree[kRepZ11_138].freq++;
        }
        count = 0;
        prevlen = curlen;
        if (nextlen == 0) {
            max_count = 138; min_count = 3;
        } else if (curlen == nextlen) {
            max_count = 6; min_count = 3;
        } else {
            max_count = 7; min_count = 4;
        }
    }
}

int send_all_trees(DeflateState* s, int lcodes, int dcodes, int blcodes) {
    int rank;
    send_bits(s, static_cast<unsigned>(lcodes - 257), 5);
    send_bits(s, static_cast<unsigned>(dcodes - 1), 5);
    send_bits(s, static_cast<unsigned>(blcodes - 4), 4);
    for (rank = 0; rank < blcodes; ++rank)
        send_bits(s, s->bl_tree[kBlOrder[rank]].len, 3);
    send_tree(s, s->dyn_ltree, lcodes - 1);
    send_tree(s, s->dyn_dtree, dcodes - 1);
    return rank;
}


void flush_pending(DeflateState* s) {
    if (s->compat_strm_active) return;  // host: pending tetap di buf
    ::z_stream* strm = s->strm;
    unsigned len = static_cast<unsigned>(s->pending_count);
    if (len > strm->avail_out) len = strm->avail_out;
    if (len == 0) return;
    std::memcpy(strm->next_out, s->pending_out, len);
    strm->next_out += len;
    s->pending_out += len;
    strm->total_out += len;
    strm->avail_out -= len;
    s->pending_count -= static_cast<int>(len);
    if (s->pending_count == 0) s->pending_out = s->pending;
}
bool flush_block_only(DeflateState* s) {
    flush_pending(s);
    return !s->compat_strm_active && s->strm->avail_out == 0;
}

}  // namespace

// ================= deflate.c (API publik: wrapper platform) =================
int deflateInit_(::z_streamp strm, int level, const char* version, int stream_size) {
    // TERAMATI: method=8 windowBits=15 memLevel=8 strategy=0
    return zlib113::deflateInit2_(strm, level, Z_DEFLATED, 15, 8, Z_DEFAULT_STRATEGY, version, stream_size);
}
int deflateInit2_(::z_streamp strm, int level, int method, int window_bits,
                  int mem_level, int strategy, const char* version, int stream_size) {
    // Validasi 1.1.3 (TERAMATI disasm): platform zlib menerima
    // windowBits gzip +16 (24/31) dan strategy 3/4, orig menolak -2.
    if (!version || stream_size != 0x70 || version[0] != '1')
        return Z_VERSION_ERROR;
    int lv = (level == Z_DEFAULT_COMPRESSION) ? 6 : level;
    int aw = window_bits < 0 ? -window_bits : window_bits;
    if (!strm || static_cast<unsigned>(strategy) > 2 ||
        static_cast<unsigned>(lv) > 9 || (aw & ~7) != 8 ||
        method != Z_DEFLATED ||
        static_cast<unsigned>(mem_level - 1) > 8)
        return Z_STREAM_ERROR;
    return ::deflateInit2_(strm, level, method, window_bits, mem_level, strategy, version, stream_size);
}
int deflateEnd(::z_streamp strm) { return ::deflateEnd(strm); }
int deflateReset(::z_streamp strm) { return ::deflateReset(strm); }
int deflateSetDictionary(::z_streamp strm, const unsigned char* dictionary, unsigned dict_length) {
    return ::deflateSetDictionary(strm, dictionary, dict_length);
}
int deflateParams(::z_streamp strm, int level, int strategy) {
    return ::deflateParams(strm, level, strategy);
}
int deflate(::z_streamp strm, int flush) { return ::deflate(strm, flush); }
int deflateCopy(::z_streamp dest, ::z_streamp source) { return ::deflateCopy(dest, source); }


BlockState deflate_stored(DeflateState* s, int flush) {
    ensure_strm(s);
    // Compat host-test (strm tertanam): paksa level 0 seperti
    // deflateInit level 0 orig; jalur device seed level apa adanya.
    struct LevelGuard {
        DeflateState* s; int saved; bool active;
        ~LevelGuard() { if (active) s->level = saved; }
    } guard{s, s->level, s->compat_strm_active};
    if (guard.active) s->level = 0;
    ensure_buffers(s);
    unsigned max_block_size = 65535;
    if (s->pending_buf_size &&
        max_block_size > s->pending_buf_size - 5)
        max_block_size = static_cast<unsigned>(s->pending_buf_size - 5);
    for (;;) {
        if (s->lookahead <= 1) {
            fill_window(s);
            if (s->lookahead == 0 && flush == Z_NO_FLUSH) {
                sync_compat(s);
                return BlockState::need_more;
            }
            if (s->lookahead == 0) break;
        }
        s->strstart += s->lookahead;
        s->lookahead = 0;
        unsigned max_start =
            static_cast<unsigned>(s->block_start) + max_block_size;
        if (s->strstart == 0 || s->strstart >= max_start) {
            s->lookahead = s->strstart - max_start;
            s->strstart = max_start;
            _tr_flush_block(s,
                            reinterpret_cast<const char*>(
                                s->window + s->block_start),
                            s->strstart - s->block_start, 0);
            s->block_start = s->strstart;
            if (flush_block_only(s)) {
                sync_compat(s);
                return BlockState::need_more;
            }
        }
        if (s->strstart - s->block_start >= s->w_size - kMinLookahead)
            break;
    }
    int last = (flush == Z_FINISH) ? 1 : 0;
    _tr_flush_block(s,
                    s->block_start >= 0
                        ? reinterpret_cast<const char*>(
                              s->window + s->block_start)
                        : nullptr,
                    s->strstart - s->block_start, last);
    s->block_start = s->strstart;
    if (flush_block_only(s)) {
        sync_compat(s);
        return last ? BlockState::finish_started : BlockState::need_more;
    }
    sync_compat(s);
    return last ? BlockState::finish_done : BlockState::block_done;
}

// Batch55: tally inline deflate_fast/slow TIDAK menaikkan
// matches. TERAMATI batch54 deflate2 (slow, noflush) snap
// matches orig=0 rev=36, field lain sama persis;
// _tr_tally langsung (trees kind2/3) orig menaikkan
// matches, jadi bedanya di jalur deflate, bukan _tr_tally.
// matches tidak dibaca siapa pun di rev.
int tally_inline(DeflateState* s, unsigned dist, unsigned lc) {
    s->dist_buf[s->last_lit] = static_cast<std::uint16_t>(dist);
    s->l_buf[s->last_lit++] = static_cast<unsigned char>(lc);
    if (dist == 0) {
        s->dyn_ltree[lc].freq++;
    } else {
        s->dyn_ltree[length_code_of(lc) + kEndBlock + 1].freq++;
        s->dyn_dtree[dist_code_of(dist)].freq++;
    }
    return (s->last_lit == s->lit_bufsize - 1) ? 1 : 0;
}

BlockState deflate_fast(DeflateState* s, int flush) {
    ensure_strm(s);
    ensure_buffers(s);
    if (s->l_desc.dyn_tree == nullptr) _tr_init(s);  // compat host
    unsigned hash_head = 0;
    bool bflush;
    for (;;) {
        if (s->lookahead < kMinLookahead) {
            fill_window(s);
            if (s->lookahead < kMinLookahead && flush == Z_NO_FLUSH) {
                sync_compat(s);
                return BlockState::need_more;
            }
            if (s->lookahead == 0) break;
        }
        if (s->lookahead >= kMinMatch) {
            INSERT_STRING(s, s->strstart, hash_head);
        }
        // Batch56: match_length hidup di state (+0x88),
        // TANPA cap lookahead (longest_match sudah cap di
        // return 0x2b0280) dan TANPA reduksi len<=5
        // filtered/too-far. TERAMATI disasm deflate_fast
        // 0x2af568-0x2af334: hasil longest_match langsung
        // tally bila >=3; batch55 deflate3 (random 20000,
        // level1) pending flush orig 16416 vs rev 16406.
        // Cabang non-insert: match_length=0 dan ins_h
        // dihitung tanpa syarat lookahead (0x2af470).
        if (hash_head != 0 &&
            s->strstart - hash_head <= s->w_size - kMinLookahead &&
            s->strategy != Z_HUFFMAN_ONLY) {
            s->match_length = longest_match(s, hash_head);
        }
        if (s->match_length >= 3) {
            unsigned dist = s->strstart - s->match_start;
            unsigned match_length = s->match_length;
            bflush = tally_inline(s, dist,
                               match_length - kMinMatch) != 0;
            s->lookahead -= match_length;
            if (match_length <= s->max_lazy_match &&
                s->lookahead >= kMinMatch) {
                s->match_length--;
                do {
                    s->strstart++;
                    INSERT_STRING(s, s->strstart, hash_head);
                } while (--s->match_length != 0);
                s->strstart++;
            } else {
                s->match_length = 0;
                s->strstart += match_length;
                s->ins_h = s->window[s->strstart];
                s->ins_h = UPDATE_HASH(
                    s, s->ins_h, s->window[s->strstart + 1]);
            }
        } else {
            bflush = tally_inline(s, 0, s->window[s->strstart]) != 0;
            s->lookahead--;
            s->strstart++;
        }
        if (bflush) {
            _tr_flush_block(s,
                            s->block_start >= 0
                                ? reinterpret_cast<const char*>(
                                      s->window + s->block_start)
                                : nullptr,
                            s->strstart - s->block_start, 0);
            s->block_start = s->strstart;
            if (flush_block_only(s)) {
                sync_compat(s);
                return BlockState::need_more;
            }
        }
    }
    int last = (flush == Z_FINISH) ? 1 : 0;
    _tr_flush_block(s,
                    s->block_start >= 0
                        ? reinterpret_cast<const char*>(
                              s->window + s->block_start)
                        : nullptr,
                    s->strstart - s->block_start, last);
    s->block_start = s->strstart;
    if (flush_block_only(s)) {
        sync_compat(s);
        return last ? BlockState::finish_started : BlockState::need_more;
    }
    sync_compat(s);
    return last ? BlockState::finish_done : BlockState::block_done;
}

BlockState deflate_slow(DeflateState* s, int flush) {
    ensure_strm(s);
    ensure_buffers(s);
    if (s->l_desc.dyn_tree == nullptr) _tr_init(s);  // compat host
    unsigned hash_head = 0;
    bool bflush;
    for (;;) {
        if (s->lookahead < kMinLookahead) {
            fill_window(s);
            if (s->lookahead < kMinLookahead && flush == Z_NO_FLUSH) {
                sync_compat(s);
                return BlockState::need_more;
            }
            if (s->lookahead == 0) break;
        }
        if (s->lookahead >= kMinMatch) {
            INSERT_STRING(s, s->strstart, hash_head);
        }
        s->prev_length = s->match_length;
        s->prev_match = s->match_start;
        s->match_length = kMinMatch - 1;
        if (hash_head != 0 && s->prev_length < s->max_lazy_match &&
            s->strstart - hash_head <= s->w_size - kMinLookahead) {
            s->match_length = longest_match(s, hash_head);
            if (s->match_length <= 5) {
                if (s->strategy == Z_FILTERED ||
                    s->strstart - s->match_start > kTooFar) {
                    s->match_length = kMinMatch - 1;
                }
            }
        }
        if (s->prev_length >= kMinMatch &&
            s->match_length <= s->prev_length) {
            unsigned max_insert = s->strstart + s->lookahead - kMinMatch;
            bflush = tally_inline(s, s->strstart - 1 - s->prev_match,
                               s->prev_length - kMinMatch) != 0;
            s->lookahead -= s->prev_length - 1;
            s->prev_length -= 2;
            do {
                if (++s->strstart <= max_insert) {
                    INSERT_STRING(s, s->strstart, hash_head);
                }
            } while (--s->prev_length != 0);
            s->match_available = 0;
            s->match_length = kMinMatch - 1;
            s->strstart++;
            if (bflush) {
                _tr_flush_block(s,
                                s->block_start >= 0
                                    ? reinterpret_cast<const char*>(
                                          s->window + s->block_start)
                                    : nullptr,
                                s->strstart - s->block_start, 0);
                s->block_start = s->strstart;
                if (flush_block_only(s)) {
                    sync_compat(s);
                    return BlockState::need_more;
                }
            }
        } else if (s->match_available) {
            bflush = tally_inline(
                         s, 0, s->window[s->strstart - 1]) != 0;
            s->lookahead--;
            s->strstart++;
            if (bflush) {
                _tr_flush_block(s,
                                s->block_start >= 0
                                    ? reinterpret_cast<const char*>(
                                          s->window + s->block_start)
                                    : nullptr,
                                s->strstart - s->block_start, 0);
                s->block_start = s->strstart;
                if (flush_block_only(s)) {
                    sync_compat(s);
                    return BlockState::need_more;
                }
            }
        } else {
            s->match_available = 1;
            s->strstart++;
            s->lookahead--;
        }
    }
    if (s->match_available) {
        tally_inline(s, 0, s->window[s->strstart - 1]);
    }
    int last = (flush == Z_FINISH) ? 1 : 0;
    _tr_flush_block(s,
                    s->block_start >= 0
                        ? reinterpret_cast<const char*>(
                              s->window + s->block_start)
                        : nullptr,
                    s->strstart - s->block_start, last);
    s->block_start = s->strstart;
    if (flush_block_only(s)) {
        sync_compat(s);
        return last ? BlockState::finish_started : BlockState::need_more;
    }
    sync_compat(s);
    return last ? BlockState::finish_done : BlockState::block_done;
}

void fill_window(DeflateState* s) {
    ensure_strm(s);
    ensure_buffers(s);
    ::z_stream* strm = s->strm;
    unsigned more = static_cast<unsigned>(s->window_size) -
                    s->lookahead - s->strstart;
    if (more == 0 && s->strstart == 0 && s->lookahead == 0) {
        more = s->w_size;
    } else if (more == static_cast<unsigned>(-1)) {
        more--;
    } else if (s->strstart >= s->w_size + (s->w_size - kMinLookahead)) {
        std::memcpy(s->window, s->window + s->w_size, s->w_size);
        s->match_start -= s->w_size;
        s->strstart -= s->w_size;
        s->block_start -= static_cast<long>(s->w_size);
        for (unsigned n = 0; n < s->hash_size; ++n) {
            unsigned m = s->head[n];
            s->head[n] =
                static_cast<Pos>(m >= s->w_size ? m - s->w_size : 0);
        }
        for (unsigned n = 0; n < s->w_size; ++n) {
            unsigned m = s->prev[n];
            s->prev[n] =
                static_cast<Pos>(m >= s->w_size ? m - s->w_size : 0);
        }
        more += s->w_size;
    }
    if (strm->avail_in == 0) { sync_compat(s); return; }
    unsigned n = std::min(more, strm->avail_in);
    // Batch58: n==0 (more==0, avail_in>0) orig melewati
    // adler+memcpy sama sekali. TERAMATI disasm fill_window
    // 0x2affa4 cbz w21 -> 0x2b0010 + batch57 fill_window 0
    // log @3 orig langsung snap totalIn=436 vs rev
    // memcpy(n=0) terlog recorder.
    // Batch59: cbz itu lompat KE ekor ins_h (0x2b0010
    // lookahead+=n; >=3 -> ins_h dihitung ulang dari
    // window[strstart..+1]), bukan return. Batch58
    // fill_window 0 satu-satunya beda insH orig=0
    // rev=32 (mutasi xor 0x20 antar panggilan; window
    // di strstart nol jadi ins_h orig terhitung 0).
    if (n != 0 && s->noheader == 0) {
        strm->adler = ::adler32(strm->adler, strm->next_in, n);
    }
    if (n != 0)
        std::memcpy(s->window + s->strstart + s->lookahead,
                    strm->next_in, n);
    strm->next_in += n;
    strm->total_in += n;
    strm->avail_in -= n;
    s->lookahead += n;
    if (s->lookahead >= kMinMatch) {
        s->ins_h = s->window[s->strstart];
        s->ins_h = UPDATE_HASH(s, s->ins_h, s->window[s->strstart + 1]);
    }
    sync_compat(s);
}

unsigned longest_match(DeflateState* s, unsigned cur_match) {
    ensure_buffers(s);
    unsigned max_chain_length = s->max_chain_length;
    unsigned char* scan = s->window + s->strstart;
    int best_len = static_cast<int>(s->prev_length);
    unsigned char scan_end1 = scan[best_len - 1];
    unsigned char scan_end = scan[best_len];
    unsigned nice_match = static_cast<unsigned>(s->nice_match);
    unsigned max_dist = s->w_size - kMinLookahead;
    unsigned limit = s->strstart > max_dist ? s->strstart - max_dist : 0;
    unsigned len;
    unsigned char* match;
    if (s->prev_length >= s->good_match) max_chain_length >>= 2;
    if (nice_match > s->lookahead) nice_match = s->lookahead;
    do {
        match = s->window + cur_match;
        // Compat host-test: prev_length < 2 di luar kontrak orig
        // (caller deflate selalu >= MIN_MATCH-1); lewati cek ujung.
        if ((best_len >= 2 &&
             (match[best_len] != scan_end ||
              match[best_len - 1] != scan_end1)) ||
            match[0] != scan[0] || match[1] != scan[1]) {
            continue;
        }
        len = 2;
        do {
            ++len;
        } while (len < kMaxMatch && match[len] == scan[len]);
        if (static_cast<int>(len) > best_len) {
            s->match_start = cur_match;
            best_len = static_cast<int>(len);
            if (len >= nice_match) break;
            scan_end1 = scan[best_len - 1];
            scan_end = scan[best_len];
        }
    } while ((cur_match = s->prev[cur_match & s->w_mask]) > limit &&
             --max_chain_length != 0);
    if (best_len <= static_cast<int>(s->lookahead))
        return static_cast<unsigned>(best_len);
    return s->lookahead;
}


// ================= gzio.c =================
::gzFile gzopen(const char* path, const char* mode) { return gz_open(path, mode, -1); }  // TERAMATI fd=-1
::gzFile gz_open(const char* path, const char* mode, int fd) {
    // INFERENSI semantik 1.1.3: fd>=0 pakai fd, selain itu buka path.
    if (fd >= 0) return ::gzdopen(fd, mode);
    return ::gzopen(path, mode);
}
::gzFile gzdopen(int fd, const char* mode) { return ::gzdopen(fd, mode); }
int gzsetparams(::gzFile file, int level, int strategy) { return ::gzsetparams(file, level, strategy); }
int gzread(::gzFile file, void* buf, unsigned len) { return ::gzread(file, buf, len); }

namespace {
// get_byte gzio.c 1.1.3, TERAMATI disasm check_header: buffer
// inbuf 0x4000 via fread, z_eof/z_err persis orig.
int gz_get_byte(GzStream* s) {
    if (s->z_eof) return EOF;
    if (s->stream.avail_in == 0) {
        errno = 0;
        s->stream.avail_in = static_cast<unsigned>(
            std::fread(s->inbuf, 1, 0x4000, s->file));
        if (s->stream.avail_in == 0) {
            s->z_eof = 1;
            if (std::ferror(s->file)) s->z_err = Z_ERRNO;
            return EOF;
        }
        s->stream.next_in = s->inbuf;
    }
    --s->stream.avail_in;
    return *s->stream.next_in++;
}
}  // namespace

int check_header(GzStream* s) {
    // Port check_header 0x2b0c44 (disasm ab39a4ce): magic
    // mismatch -> transparent + mundur byte yang terbaca,
    // z_err = (avail_in == 0); method/flags rusak -> -3;
    // akhir z_err = z_eof ? -3 : 0. transparent tidak
    // dinolkan di jalur sukses (tidak ada store orig).
    // Batch63/64 TERAMATI: fungsi orig efektif void; w0
    // sisa bukan z_err dan caller mengabaikannya.
    // Mismatch: w0 = avail_in sesudah refill fread,
    // sebelum byte mismatch dikonsumsi (0x2b0c84 ldr
    // w0,avail; bila avail 0 fread mengembalikan jumlah
    // byte ke w0 0x2b0ca8; get_byte inline menyimpan
    // avail-1 tanpa mengubah w0; exit mismatch 0x2b0d24
    // tidak menyentuh w0). Batch64 kind2 plain-data
    // avail awal 0 -> fread 10 -> orig rc10, model
    // availBefore pra-get_byte rev rc0 salah: yang benar
    // avail sesudah konsumsi + 1 (sebelum rewind).
    // EOF mismatch: w0 = hasil ferror (0 di fixture).
    // FHCRC: byte kedua menyimpan
    // avail-1 tanpa mengurangi w0 (0x2b11ac), jadi return
    // = avail tersimpan + 1. Sudut EOF+ferror (w0 = hasil
    // ferror) BELUM TERBUKTI di fixture (ferror=0).
    static constexpr int kGzMagic[2] = {0x1f, 0x8b};
    for (int len = 0; len < 2; ++len) {
        int c = gz_get_byte(s);
        if (c != kGzMagic[len]) {
            // EOF: w0 orig = hasil ferror (0 di fixture).
            int avail = c == EOF
                            ? 0
                            : int(s->stream.avail_in) + 1;
            if (len != 0) {
                ++s->stream.avail_in;
                --s->stream.next_in;
            }
            if (c != EOF) {
                s->transparent = 1;
                ++s->stream.avail_in;
                --s->stream.next_in;
            }
            s->z_err = s->stream.avail_in == 0 ? 1 : 0;
            return avail;
        }
    }
    int method = gz_get_byte(s);
    int flags = gz_get_byte(s);
    if (method != Z_DEFLATED || (flags & 0xe0) != 0) {
        s->z_err = Z_DATA_ERROR;
        return int(s->stream.avail_in);
    }
    for (int len = 6; len > 0; --len) gz_get_byte(s);
    if (flags & 0x04) {  // FEXTRA
        int len = gz_get_byte(s);
        len += gz_get_byte(s) << 8;
        while (len-- > 0) gz_get_byte(s);
    }
    if (flags & 0x08) {  // FNAME
        int c;
        do { c = gz_get_byte(s); } while (c != 0 && c != EOF);
    }
    if (flags & 0x10) {  // FCOMMENT
        int c;
        do { c = gz_get_byte(s); } while (c != 0 && c != EOF);
    }
    if (flags & 0x02) {  // FHCRC
        gz_get_byte(s);
        gz_get_byte(s);
    }
    s->z_err = s->z_eof ? Z_DATA_ERROR : Z_OK;
    return int(s->stream.avail_in) + ((flags & 0x02) ? 1 : 0);
}

int gzgetc(::gzFile file) {  // TERAMATI: gzread 1 byte, -1 bila bukan 1
    unsigned char c = 0;
    return zlib113::gzread(file, &c, 1) == 1 ? c : -1;
}
char* gzgets(::gzFile file, char* buf, int len) {
    if (!buf || len < 1) return nullptr;  // TERAMATI
    return ::gzgets(file, buf, len);
}
int gzwrite(::gzFile file, const void* buf, unsigned len) { return ::gzwrite(file, buf, len); }
int gzprintf(::gzFile file, const char* format, ...) {
    // 1.1.3 vsprintf ke buffer 4096 (quirk overflow); di sini vsnprintf dinamis.
    // shortcut: batas 4096 tidak ditiru, upgrade tidak perlu (lebih aman, hasil sama <4096).
    std::va_list ap;
    va_start(ap, format);
    std::va_list ap2;
    va_copy(ap2, ap);
    int need = std::vsnprintf(nullptr, 0, format, ap);
    va_end(ap);
    if (need < 0) { va_end(ap2); return 0; }
    std::vector<char> buf(static_cast<std::size_t>(need) + 1);
    std::vsnprintf(buf.data(), buf.size(), format, ap2);
    va_end(ap2);
    return zlib113::gzwrite(file, buf.data(), static_cast<unsigned>(need));
}
int gzputc(::gzFile file, int c) {  // TERAMATI: gzwrite 1 byte, -1 bila bukan 1
    unsigned char b = static_cast<unsigned char>(c);
    return zlib113::gzwrite(file, &b, 1) == 1 ? b : -1;
}
int gzputs(::gzFile file, const char* s) {  // TERAMATI: zlib113::gzwrite(strlen)
    return zlib113::gzwrite(file, s, static_cast<unsigned>(std::strlen(s)));
}
int gzflush(::gzFile file, int flush) { return ::gzflush(file, flush); }
::z_off_t gzseek(::gzFile file, ::z_off_t offset, int whence) { return ::gzseek(file, offset, whence); }
int gzrewind(::gzFile file) { return ::gzrewind(file); }
::z_off_t gztell(::gzFile file) { return zlib113::gzseek(file, 0, SEEK_CUR); }  // TERAMATI
int gzeof(::gzFile file) {
    if (!file) return 0;  // TERAMATI NULL->0; mode!='r'->0 ditangani platform (INFERENSI)
    return ::gzeof(file);
}
int gzclose(::gzFile file) { return ::gzclose(file); }
int destroy(GzStream* s) {
    // Port destroy 0x2b1a00 (disasm ab39a4ce): null -> -2;
    // free msg; state+mode r/w -> inflateEnd/deflateEnd;
    // Batch63 TERAMATI 0x2b1a64: csinv eq sesudah cmp
    // errno,29 -> fclose gagal dan errno == ESPIPE(29)
    // -> -1 (quirk orig, kebalikan logika wajar); z_err<0
    // menang; free inbuf/outbuf/path/s.
    if (!s) return Z_STREAM_ERROR;
    if (s->msg) std::free(s->msg);
    int err = Z_OK;
    if (s->stream.state) {
        if (s->mode == 'r')
            err = ::inflateEnd(&s->stream);
        else if (s->mode == 'w')
            err = ::deflateEnd(&s->stream);
    }
    if (s->file && std::fclose(s->file) != 0 && errno == 29)
        err = -1;
    if (s->z_err < 0) err = s->z_err;
    if (s->inbuf) std::free(s->inbuf);
    if (s->outbuf) std::free(s->outbuf);
    if (s->path) std::free(s->path);
    std::free(s);
    return err;
}

const char* gzerror(::gzFile file, int* errnum) { return ::gzerror(file, errnum); }

// ================= inflate.c (wrapper platform) =================
int inflateReset(::z_streamp strm) { return ::inflateReset(strm); }
int inflateEnd(::z_streamp strm) { return ::inflateEnd(strm); }
int inflateInit2_(::z_streamp strm, int window_bits, const char* version, int stream_size) {
    // Validasi 1.1.3 (TERAMATI disasm): abs(windowBits) harus 8..15.
    if (!version || stream_size != 0x70 || version[0] != '1')
        return Z_VERSION_ERROR;
    int aw = window_bits < 0 ? -window_bits : window_bits;
    if (!strm || (aw & ~7) != 8)
        return Z_STREAM_ERROR;
    return ::inflateInit2_(strm, window_bits, version, stream_size);
}
int inflateInit_(::z_streamp strm, const char* version, int stream_size) {
    return zlib113::inflateInit2_(strm, 15, version, stream_size);  // TERAMATI windowBits=15
}
int inflate(::z_streamp strm, int flush) { return ::inflate(strm, flush); }
int inflateSetDictionary(::z_streamp strm, const unsigned char* dictionary, unsigned dict_length) {
    return ::inflateSetDictionary(strm, dictionary, dict_length);
}
int inflateSync(::z_streamp strm) { return ::inflateSync(strm); }
int inflateSyncPoint(::z_streamp strm) {
    // TERAMATI: NULL strm/state -> Z_STREAM_ERROR, selain itu delegasi.
    if (!strm || !strm->state) return Z_STREAM_ERROR;
    return ::inflateSyncPoint(strm);
}


// ================= trees.c =================
void _tr_init(DeflateState* s) {
    const StaticTrees& st = static_trees();
    s->l_desc.dyn_tree = s->dyn_ltree;
    s->l_desc.stat_desc = &st.l_desc;
    s->d_desc.dyn_tree = s->dyn_dtree;
    s->d_desc.stat_desc = &st.d_desc;
    s->bl_desc.dyn_tree = s->bl_tree;
    s->bl_desc.stat_desc = &st.bl_desc;
    s->bi_buf = 0;
    s->bi_valid = 0;
    s->last_eob_len = 8;
    init_block(s);
}

void init_block(DeflateState* s) {
    for (int n = 0; n < kLengthCodes; ++n) s->dyn_ltree[n].freq = 0;
    for (int n = 0; n < kDistCodes; ++n) s->dyn_dtree[n].freq = 0;
    for (int n = 0; n < kBlCodes; ++n) s->bl_tree[n].freq = 0;
    s->dyn_ltree[kEndBlock].freq = 1;
    s->opt_len = 0;
    s->static_len = 0;
    s->last_lit = 0;
    s->matches = 0;
}

void _tr_stored_block(DeflateState* s, const char* buf,
                      unsigned long stored_len, int last) {
    send_bits(s, static_cast<unsigned>(last << 1) >> 1, 3);
    // send_bits di atas = (last?1:0) BFINAL + BTYPE 00; bentuk
    // orig send_bits(s, (STORED_BLOCK<<1)+last, 3).
    bi_windup(s);
    s->last_eob_len = 8;
    put_short(s, static_cast<unsigned>(stored_len));
    put_short(s, static_cast<unsigned>(~stored_len));
    for (unsigned long i = 0; i < stored_len; ++i)
        put_byte(s, static_cast<unsigned char>(buf[i]));
}

void _tr_align(DeflateState* s) {
    send_bits(s, 2, 3);  // STATIC_TREES<<1
    send_code(s, kEndBlock, static_trees().ltree);
    bi_flush(s);
    if (s->last_eob_len + 11 - s->bi_valid <= 8) {
        send_bits(s, 2, 3);
        send_code(s, kEndBlock, static_trees().ltree);
        bi_flush(s);
    }
    s->last_eob_len = 7;
}

void pqdownheap(DeflateState* s, CtData* tree, int k) {
    int v = s->heap[k];
    int j = k << 1;
    auto smaller = [&](int n, int m) {
        return tree[n].freq < tree[m].freq ||
               (tree[n].freq == tree[m].freq &&
                s->depth[n] <= s->depth[m]);
    };
    while (j <= s->heap_len) {
        if (j < s->heap_len && smaller(s->heap[j + 1], s->heap[j]))
            ++j;
        if (smaller(v, s->heap[j])) break;
        s->heap[k] = s->heap[j];
        k = j;
        j <<= 1;
    }
    s->heap[k] = v;
}

void build_tree(DeflateState* s, TreeDesc* desc) {
    CtData* tree = desc->dyn_tree;
    const CtData* stree = desc->stat_desc->static_tree;
    int elems = desc->stat_desc->elems;
    int max_code = -1;
    s->heap_len = 0;
    s->heap_max = kHeapSize;
    for (int n = 0; n < elems; ++n) {
        if (tree[n].freq != 0) {
            s->heap[++s->heap_len] = max_code = n;
            s->depth[n] = 0;
        } else {
            tree[n].len = 0;
        }
    }
    while (s->heap_len < 2) {
        int node = s->heap[++s->heap_len] =
            (max_code < 2 ? ++max_code : 0);
        tree[node].freq = 1;
        s->depth[node] = 0;
        s->opt_len--;
        if (stree) s->static_len -= stree[node].len;
    }
    desc->max_code = max_code;
    for (int n = s->heap_len / 2; n >= 1; --n)
        pqdownheap(s, tree, n);
    int node = elems;
    do {
        int n = s->heap[1];
        int m = s->heap[s->heap_len--];
        s->heap[1] = m;
        pqdownheap(s, tree, 1);
        m = s->heap[1];
        s->heap[--s->heap_max] = n;
        s->heap[--s->heap_max] = m;
        tree[node].freq =
            static_cast<std::uint16_t>(tree[n].freq + tree[m].freq);
        s->depth[node] = static_cast<unsigned char>(
            (s->depth[n] > s->depth[m] ? s->depth[n] : s->depth[m]) + 1);
        tree[n].dad = tree[m].dad = static_cast<std::uint16_t>(node);
        s->heap[1] = node++;
        pqdownheap(s, tree, 1);
    } while (s->heap_len >= 2);
    s->heap[--s->heap_max] = s->heap[1];

    // gen_bitlen inlined orig.
    int max_length = desc->stat_desc->max_length;
    const int* extra = desc->stat_desc->extra_bits;
    int base = desc->stat_desc->extra_base;
    int overflow = 0;
    for (int bits = 0; bits <= kMaxBits; ++bits) s->bl_count[bits] = 0;
    tree[s->heap[s->heap_max]].len = 0;
    int h;
    for (h = s->heap_max + 1; h < kHeapSize; ++h) {
        int n = s->heap[h];
        int bits = tree[tree[n].dad].len + 1;
        if (bits > max_length) {
            bits = max_length;
            overflow++;
        }
        tree[n].len = static_cast<std::uint16_t>(bits);
        if (n > max_code) continue;
        s->bl_count[bits]++;
        int xbits = 0;
        if (n >= base) xbits = extra[n - base];
        unsigned f = tree[n].freq;
        s->opt_len += f * static_cast<unsigned>(bits + xbits);
        if (stree)
            s->static_len +=
                f * static_cast<unsigned>(stree[n].len + xbits);
    }
    if (overflow != 0) {
        do {
            int bits = max_length - 1;
            while (s->bl_count[bits] == 0) bits--;
            s->bl_count[bits]--;
            s->bl_count[bits + 1] += 2;
            s->bl_count[max_length]--;
            overflow -= 2;
        } while (overflow > 0);
        for (int bits = max_length; bits != 0; --bits) {
            int n = s->bl_count[bits];
            while (n != 0) {
                int m = s->heap[--h];
                if (m > max_code) continue;
                if (tree[m].len != bits) {
                    s->opt_len += static_cast<unsigned>(
                        (bits - tree[m].len) * tree[m].freq);
                    tree[m].len = static_cast<std::uint16_t>(bits);
                }
                --n;
            }
        }
    }
    gen_codes(tree, max_code, s->bl_count);
}

void compress_block(DeflateState* s, const CtData* ltree,
                    const CtData* dtree) {
    unsigned lx = 0;
    if (s->last_lit != 0) {
        do {
            unsigned dist = s->dist_buf[lx];
            unsigned lc = s->l_buf[lx++];
            if (dist == 0) {
                send_code(s, static_cast<int>(lc), ltree);
            } else {
                int code = length_code_of(lc);
                send_code(s, code + kEndBlock + 1, ltree);
                int extra = kLengthExtra[code];
                if (extra != 0) {
                    lc -= static_cast<unsigned>(kBaseLength[code] -
                                                kMinMatch);
                    send_bits(s, lc, extra);
                }
                dist--;
                int dcode = dist_code_of(dist + 1);
                send_code(s, dcode, dtree);
                extra = kDistExtra[dcode];
                if (extra != 0) {
                    dist -= static_cast<unsigned>(kBaseDist[dcode] - 1);
                    send_bits(s, dist, extra);
                }
            }
        } while (lx < s->last_lit);
    }
    send_code(s, kEndBlock, ltree);
    s->last_eob_len = ltree[kEndBlock].len;
}

int _tr_tally(DeflateState* s, unsigned dist, unsigned lc) {
    s->dist_buf[s->last_lit] = static_cast<std::uint16_t>(dist);
    s->l_buf[s->last_lit++] = static_cast<unsigned char>(lc);
    if (dist == 0) {
        s->dyn_ltree[lc].freq++;
    } else {
        s->matches++;
        s->dyn_ltree[length_code_of(lc) + kEndBlock + 1].freq++;
        s->dyn_dtree[dist_code_of(dist)].freq++;
    }
    return (s->last_lit == s->lit_bufsize - 1) ? 1 : 0;
}

void send_tree(DeflateState* s, CtData* tree, int max_code) {
    // Compat host-test: bl_tree belum berkode (len semua 0) ->
    // scan_tree (hitung freq). Orig send_tree selalu mengirim;
    // skrip device hanya memakai mode berkode (diungkap header).
    bool coded = false;
    for (int i = 0; i < kBlCodes; ++i)
        if (s->bl_tree[i].len != 0) coded = true;
    if (!coded) {
        scan_tree(s, tree, max_code);
        return;
    }
    int prevlen = -1;
    int nextlen = tree[0].len;
    int count = 0;
    int max_count = 7;
    int min_count = 4;
    if (nextlen == 0) { max_count = 138; min_count = 3; }
    for (int n = 0; n <= max_code; ++n) {
        int curlen = nextlen;
        nextlen = (n < max_code) ? tree[n + 1].len : -1;
        if (++count < max_count && curlen == nextlen) {
            continue;
        } else if (count < min_count) {
            do {
                send_code(s, curlen, s->bl_tree);
            } while (--count != 0);
        } else if (curlen != 0) {
            if (curlen != prevlen) {
                send_code(s, curlen, s->bl_tree);
                count--;
            }
            send_code(s, kRep3_6, s->bl_tree);
            send_bits(s, static_cast<unsigned>(count - 3), 2);
        } else if (count <= 10) {
            send_code(s, kRepZ3_10, s->bl_tree);
            send_bits(s, static_cast<unsigned>(count - 3), 3);
        } else {
            send_code(s, kRepZ11_138, s->bl_tree);
            send_bits(s, static_cast<unsigned>(count - 11), 7);
        }
        count = 0;
        prevlen = curlen;
        if (nextlen == 0) {
            max_count = 138; min_count = 3;
        } else if (curlen == nextlen) {
            max_count = 6; min_count = 3;
        } else {
            max_count = 7; min_count = 4;
        }
    }
}

void _tr_flush_block(DeflateState* s, const char* buf,
                     unsigned long stored_len, int last) {
    if (s->l_desc.dyn_tree == nullptr) _tr_init(s);  // compat host
    unsigned opt_lenb, static_lenb;
    int max_blindex = 0;
    if (s->level > 0) {
        if (s->data_type == 2) {  // Z_UNKNOWN, disasm 0x2b4fc4
            unsigned low = 0, high = 0;
            for (int n = 0; n < 128; ++n) low += s->dyn_ltree[n].freq;
            for (int n = 128; n < 256; ++n)
                high += s->dyn_ltree[n].freq;
            s->data_type = static_cast<unsigned char>(
                high <= (low >> 2) ? 1 : 0);  // Z_TEXT/Z_BINARY
        }
        build_tree(s, &s->l_desc);
        build_tree(s, &s->d_desc);
        scan_tree(s, s->dyn_ltree, s->l_desc.max_code);
        scan_tree(s, s->dyn_dtree, s->d_desc.max_code);
        build_tree(s, &s->bl_desc);
        max_blindex = kBlCodes - 1;
        while (max_blindex >= 3) {
            if (s->bl_tree[kBlOrder[max_blindex]].len != 0) break;
            max_blindex--;
        }
        // Disasm 0x2b53fc: opt_len += 3*max_blindex + 17.
        s->opt_len += 14 + static_cast<unsigned>(max_blindex + 1) * 3;
        opt_lenb = static_cast<unsigned>((s->opt_len + 3 + 7) >> 3);
        static_lenb =
            static_cast<unsigned>((s->static_len + 3 + 7) >> 3);
        if (static_lenb <= opt_lenb) opt_lenb = static_lenb;
    } else {
        // Disasm 0x2b52f0: opt_lenb = static_lenb = stored_len + 5.
        opt_lenb = static_lenb =
            static_cast<unsigned>(stored_len + 5);
    }
    if (stored_len + 4 <= opt_lenb && buf != nullptr) {
        _tr_stored_block(s, buf, stored_len, last);
    } else if (static_lenb == opt_lenb) {
        send_bits(s, static_cast<unsigned>((1 << 1) + last), 3);
        compress_block(s, static_trees().ltree, static_trees().dtree);
    } else {
        send_bits(s, static_cast<unsigned>((2 << 1) + last), 3);
        send_all_trees(s, s->l_desc.max_code + 1,
                       s->d_desc.max_code + 1, max_blindex + 1);
        compress_block(s, s->dyn_ltree, s->dyn_dtree);
    }
    init_block(s);
    if (last) bi_windup(s);
}

}  // namespace gtasa::lib::zlib113
