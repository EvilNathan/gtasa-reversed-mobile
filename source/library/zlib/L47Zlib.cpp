// L47_zlib implementation. Lihat header untuk label TERAMATI/INFERENSI + shortcut.
#include "L47Zlib.h"

#include <algorithm>
#include <cstdarg>
#include <cstring>
#include <vector>

namespace gtasa::lib::zlib113 {
namespace {

// ---- tabel ekstra bit (deflate format, sama di 1.1.3) ----
constexpr int kLengthExtra[29] = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0};
constexpr int kDistExtra[kDistCodes] = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13};
constexpr int kBlExtra[kBlCodes] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2,3,7};
constexpr int kBaseLength[29] = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258};
constexpr int kBaseDist[kDistCodes] = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577};

int length_code(unsigned len) {  // len 3..258 -> 0..28
    if (len == 258) return 28;
    int c = 0;
    while (c < 27 && len >= static_cast<unsigned>(kBaseLength[c + 1])) ++c;
    return c;
}
int dist_code(unsigned dist) {  // dist 1..32768 -> 0..29
    int c = 0;
    while (c < 29 && dist >= static_cast<unsigned>(kBaseDist[c + 1])) ++c;
    return c;
}

void put_byte(DeflateState* s, unsigned char b) {
    if (s->pending && s->pending_count < s->pending_capacity)
        s->pending[s->pending_count++] = b;
}
void send_bits(DeflateState* s, unsigned value, int length) {
    if (length == 0) return;
    s->bi_buf |= value << s->bi_valid;
    s->bi_valid += length;
    if (s->bi_valid >= 16) {
        put_byte(s, static_cast<unsigned char>(s->bi_buf & 0xff));
        put_byte(s, static_cast<unsigned char>((s->bi_buf >> 8) & 0xff));
        s->bi_buf >>= 16;
        s->bi_valid -= 16;
    }
}
void flush_bits(DeflateState* s) {
    if (s->bi_valid > 8) {
        put_byte(s, static_cast<unsigned char>(s->bi_buf & 0xff));
        put_byte(s, static_cast<unsigned char>((s->bi_buf >> 8) & 0xff));
    } else if (s->bi_valid > 0) {
        put_byte(s, static_cast<unsigned char>(s->bi_buf & 0xff));
    }
    s->bi_buf = 0;
    s->bi_valid = 0;
}
void send_code(DeflateState* s, int code, const CtData* tree) {
    send_bits(s, tree[code].code, tree[code].len);
}

// Kode kanonik dari panjang (gen_codes 1.1.3): kode dibalik bitnya untuk deflate.
unsigned bit_reverse(unsigned code, int len) {
    unsigned r = 0;
    for (int i = 0; i < len; ++i) { r = (r << 1) | (code & 1); code >>= 1; }
    return r;
}
void gen_codes(CtData* tree, int max_code, const unsigned char* bl_count) {
    unsigned next[16] = {};
    unsigned code = 0;
    for (int bits = 1; bits < 16; ++bits) {
        code = (code + bl_count[bits - 1]) << 1;
        next[bits] = code;
    }
    for (int n = 0; n <= max_code; ++n) {
        int len = tree[n].len;
        if (len == 0) continue;
        tree[n].code = static_cast<std::uint16_t>(bit_reverse(next[len]++, len));
    }
}

struct StaticTrees {
    CtData ltree[kLengthCodes];
    CtData dtree[kDistCodes];
    StaticTrees() {
        unsigned char bl[16] = {};
        for (int n = 0; n < kLengthCodes; ++n) {
            int len = (n < 144) ? 8 : (n < 256) ? 9 : (n < 280) ? 7 : 8;
            ltree[n].len = static_cast<std::uint8_t>(len);
            bl[len]++;
        }
        gen_codes(ltree, kLengthCodes - 1, bl);
        unsigned char bd[16] = {};
        for (int n = 0; n < kDistCodes; ++n) { dtree[n].len = 5; bd[5]++; }
        gen_codes(dtree, kDistCodes - 1, bd);
    }
};
const StaticTrees& static_trees() { static const StaticTrees t; return t; }

unsigned update_hash(unsigned h, unsigned c, unsigned shift, unsigned mask) {
    return ((h << shift) ^ c) & mask;
}
void insert_string(DeflateState* s, unsigned str, unsigned& head_out) {
    if (str + kMinMatch > s->strstart + s->lookahead || !s->window) { head_out = 0; return; }
    s->ins_h = update_hash(s->ins_h, s->window[str + kMinMatch - 1], s->hash_shift, s->hash_mask);
    head_out = s->head ? s->head[s->ins_h] : 0;
    if (s->prev) s->prev[str & s->w_mask] = static_cast<Pos>(head_out);
    if (s->head) s->head[s->ins_h] = static_cast<Pos>(str);
}

// Delegasi eksplisit deflate_fast/slow: kompres jendela saat ini sebagai raw deflate
// platform ke pending. shortcut: bukan state machine LZ77 1.1.3 (hash chain hanya
// dipakai longest_match/fill_window), byte bisa beda; upgrade bila port penuh dituntut.
BlockState deflate_delegate(DeflateState* s, int flush, int level) {
    if (!s) return BlockState::need_more;
    if (s->lookahead == 0 && flush != Z_FINISH) return BlockState::need_more;
    ::z_stream zs{};
    if (::deflateInit2(&zs, level, Z_DEFLATED, -15, 8, s->strategy) != Z_OK)
        return BlockState::need_more;
    zs.next_in = s->window ? s->window + s->strstart : nullptr;
    zs.avail_in = s->lookahead;
    std::vector<unsigned char> out(::deflateBound(&zs, s->lookahead) + 64);
    zs.next_out = out.data();
    zs.avail_out = static_cast<unsigned>(out.size());
    int ret = ::deflate(&zs, flush == Z_FINISH ? Z_FINISH : Z_SYNC_FLUSH);
    std::size_t produced = out.size() - zs.avail_out;
    for (std::size_t i = 0; i < produced; ++i) put_byte(s, out[i]);
    unsigned consumed = s->lookahead - zs.avail_in;
    s->strstart += consumed;
    s->lookahead = zs.avail_in;
    ::deflateEnd(&zs);
    if (flush == Z_FINISH && ret == Z_STREAM_END) return BlockState::finish_done;
    return s->lookahead == 0 ? BlockState::block_done : BlockState::need_more;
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
    if (!s || !s->window) return BlockState::need_more;
    // Blok stored asli: potong 65535, header byte-aligned (pending diasumsikan
    // mulai byte-aligned; bi_valid di-flush dulu).
    flush_bits(s);
    while (s->lookahead > 0) {
        unsigned chunk = std::min<unsigned>(s->lookahead, 65535);
        int last = (flush == Z_FINISH && chunk == s->lookahead) ? 1 : 0;
        _tr_stored_block(s, reinterpret_cast<const char*>(s->window + s->strstart), chunk, last);
        s->strstart += chunk;
        s->lookahead -= chunk;
        if (flush != Z_FINISH) break;
    }
    if (flush == Z_FINISH && s->lookahead == 0) {
        if (s->pending_count == 0) _tr_stored_block(s, "", 0, 1);
        return BlockState::finish_done;
    }
    return BlockState::block_done;
}
BlockState deflate_fast(DeflateState* s, int flush) {
    return deflate_delegate(s, flush, std::min(s ? s->level : 1, 3));
}
BlockState deflate_slow(DeflateState* s, int flush) {
    return deflate_delegate(s, flush, s ? s->level : Z_DEFAULT_COMPRESSION);
}

void fill_window(DeflateState* s) {
    if (!s || !s->window) return;
    if (s->hash_shift == 0) s->hash_shift = (s->hash_bits + kMinMatch - 1) / kMinMatch;
    // Geser jendela bila strstart sudah jauh (1.1.3: >= w_size + MAX_DIST).
    if (s->strstart >= s->w_size + (s->w_size - kMinMatch)) {
        unsigned keep = s->w_size;
        std::memmove(s->window, s->window + s->strstart - keep, keep + s->lookahead);
        // Perbaiki prev/head: kurangi offset geser, nolkan yang keluar jendela.
        unsigned shift = s->strstart - keep;
        if (s->prev) for (unsigned i = 0; i < s->w_size; ++i)
            s->prev[i] = s->prev[i] >= shift ? static_cast<Pos>(s->prev[i] - shift) : 0;
        if (s->head) for (unsigned i = 0; i < s->hash_size; ++i)
            s->head[i] = s->head[i] >= shift ? static_cast<Pos>(s->head[i] - shift) : 0;
        s->strstart = keep;
        s->block_start = s->block_start >= static_cast<long>(shift)
                             ? s->block_start - static_cast<long>(shift) : -1;
    }
    unsigned space = 2 * s->w_size - s->strstart - s->lookahead;
    unsigned n = std::min(space, s->avail_in);
    if (n > 0 && s->next_in) {
        std::memcpy(s->window + s->strstart + s->lookahead, s->next_in, n);
        s->next_in += n;
        s->avail_in -= n;
        s->lookahead += n;
        // Masukkan string baru ke hash (kecuali 2 byte terakhir belum lengkap).
        unsigned end = s->strstart + s->lookahead;
        for (unsigned p = (end > n + kMinMatch ? end - n : 0); p + kMinMatch <= end; ++p) {
            unsigned head = 0;
            // ins_h harus dari byte p..p+2; hitung ulang agar konsisten.
            s->ins_h = s->window[p];
            s->ins_h = update_hash(s->ins_h, s->window[p + 1], s->hash_shift, s->hash_mask);
            insert_string(s, p, head);
        }
    }
}

unsigned longest_match(DeflateState* s, unsigned cur_match) {
    if (!s || !s->window || s->lookahead < kMinMatch) return 0;
    unsigned max_len = std::min<unsigned>(s->lookahead, kMaxMatch);
    unsigned limit = s->strstart > (s->w_size - kMinMatch) ? s->strstart - (s->w_size - kMinMatch) : 0;
    unsigned chain = s->max_chain_length;
    unsigned best = std::max<unsigned>(s->prev_length, kMinMatch - 1);
    unsigned nice = std::min(s->nice_length, max_len);
    const unsigned char* scan = s->window + s->strstart;
    unsigned match = cur_match;
    while (match > limit && chain-- > 0) {
        const unsigned char* m = s->window + match;
        // Cek cepat ujung best sebelum banding penuh (ala 1.1.3).
        if (best < max_len && (m[best] != scan[best] || m[best - 1] != scan[best - 1] ||
                               m[0] != scan[0] || m[1] != scan[1])) {
            match = s->prev ? s->prev[match & s->w_mask] : 0;
            continue;
        }
        unsigned len = 0;
        while (len < max_len && m[len] == scan[len]) ++len;
        if (len > best) {
            best = len;
            s->match_start = match;
            if (len >= nice) break;
            // Kurangi chain untuk match panjang (ala 1.1.3).
            if (len >= s->max_lazy && chain > 4) chain >>= 2;
        }
        match = s->prev ? s->prev[match & s->w_mask] : 0;
    }
    return best >= kMinMatch ? std::min(best, max_len) : 0;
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

int check_header(GzStream* s) {
    // Parser header gzip asli atas FILE* (1.1.3 check_header atas gz_stream).
    // Return 0 = header ok / transparan, -1 = rusak. INFERENSI dari format gzip.
    if (!s || !s->file) return -1;
    auto get = [&]() { return std::fgetc(s->file); };
    int c0 = get(), c1 = get();
    if (c0 == EOF || c1 == EOF) { s->eof = 1; return -1; }
    if (c0 != 0x1f || c1 != 0x8b) {  // bukan gzip: transparan, mundur 2 byte
        std::ungetc(c1, s->file);
        std::ungetc(c0, s->file);
        s->transparent = 1;
        return 0;
    }
    int method = get(), flags = get();
    if (method != Z_DEFLATED || flags < 0 || (flags & 0xe0)) return -1;
    for (int i = 0; i < 6; ++i) if (get() == EOF) return -1;  // mtime(4)+xfl+os
    if (flags & 0x04) {  // FEXTRA
        int lo = get(), hi = get();
        if (lo == EOF || hi == EOF) return -1;
        for (int n = lo | (hi << 8); n > 0; --n) if (get() == EOF) return -1;
    }
    if (flags & 0x08) { int c; do { c = get(); if (c == EOF) return -1; } while (c != 0); }  // FNAME
    if (flags & 0x10) { int c; do { c = get(); if (c == EOF) return -1; } while (c != 0); }  // FCOMMENT
    if (flags & 0x02) { if (get() == EOF || get() == EOF) return -1; }  // FHCRC
    s->transparent = 0;
    return 0;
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
int destroy(::gzFile file) {
    // shortcut: 1.1.3 destroy hanya membebaskan state (fd ditutup gzclose);
    // di sini delegasi gzclose ikut menutup fd, upgrade bila pemisahan itu dituntut.
    if (!file) return Z_OK;
    return ::gzclose(file);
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
    if (!s) return;
    const StaticTrees& st = static_trees();
    s->l_desc = {s->dyn_ltree, st.ltree, kLengthExtra, kLengthCodes - 1 - 1, kLengthCodes, 15, 0};
    s->l_desc.extra_base = 257;
    s->d_desc = {s->dyn_dtree, st.dtree, kDistExtra, 0, kDistCodes, 15, 0};
    s->bl_desc = {s->bl_tree, nullptr, kBlExtra, 0, kBlCodes, 7, 0};
    s->bi_buf = 0;    // TERAMATI _tr_init menolkan bi_buf/bi_valid-ish lalu tail init_block
    s->bi_valid = 0;
    init_block(s);
}

void init_block(DeflateState* s) {
    if (!s) return;
    for (auto& c : s->dyn_ltree) c.freq = 0;
    for (auto& c : s->dyn_dtree) c.freq = 0;
    for (auto& c : s->bl_tree) c.freq = 0;
    s->dyn_ltree[kEndBlock].freq = 1;
    s->opt_len = 0;
    s->static_len = 0;
    s->last_lit = 0;
    s->last_dist = 0;
    s->matches = 0;
    s->last_flags = 0;
}

void _tr_stored_block(DeflateState* s, const char* buf, unsigned long stored_len, int last) {
    if (!s) return;
    send_bits(s, (last ? 1u : 0u) + (0u << 1), 3);  // BFINAL + BTYPE=00
    flush_bits(s);
    put_byte(s, static_cast<unsigned char>(stored_len & 0xff));
    put_byte(s, static_cast<unsigned char>((stored_len >> 8) & 0xff));
    put_byte(s, static_cast<unsigned char>(~stored_len & 0xff));
    put_byte(s, static_cast<unsigned char>((~stored_len >> 8) & 0xff));
    for (unsigned long i = 0; i < stored_len; ++i) put_byte(s, static_cast<unsigned char>(buf[i]));
}

void _tr_align(DeflateState* s) {
    if (!s) return;
    const CtData* st = static_trees().ltree;
    send_code(s, kEndBlock, st);
    flush_bits(s);
    send_bits(s, 1u << 1, 3);  // blok static kosong (BTYPE=01, BFINAL=0)
    send_code(s, kEndBlock, st);
    flush_bits(s);
}

void pqdownheap(DeflateState* s, CtData* tree, int k) {
    if (!s || !tree) return;
    int v = s->heap[k];
    int j = k << 1;
    auto smaller = [&](int a, int b) {  // freq kecil dulu, depth kecil sebagai tie-break
        return tree[a].freq < tree[b].freq ||
               (tree[a].freq == tree[b].freq && s->depth[a] <= s->depth[b]);
    };
    while (j <= s->heap_len) {
        if (j < s->heap_len && smaller(s->heap[j + 1], s->heap[j])) ++j;
        if (smaller(v, s->heap[j])) break;
        s->heap[k] = s->heap[j];
        k = j;
        j <<= 1;
    }
    s->heap[k] = v;
}

void build_tree(DeflateState* s, TreeDesc* desc) {
    if (!s || !desc || !desc->dyn_tree) return;
    CtData* tree = desc->dyn_tree;
    const CtData* st = desc->static_tree;
    int max_code = -1;
    s->heap_len = 0;
    s->heap_max = kHeapSize;
    for (int n = 0; n < desc->elems; ++n) {
        if (tree[n].freq != 0) {
            s->heap[++s->heap_len] = max_code = n;
            s->depth[n] = 0;
        } else {
            tree[n].len = 0;
        }
    }
    while (s->heap_len < 2) {  // minimal 2 simbol (ala 1.1.3)
        int node = max_code < 2 ? ++max_code : 0;
        tree[node].freq = 1;
        s->heap[++s->heap_len] = node;
        s->depth[node] = 0;
        s->opt_len--;
        if (st) s->static_len -= st[node].len;
    }
    desc->max_code = max_code;
    for (int n = s->heap_len / 2; n >= 1; --n) pqdownheap(s, tree, n);
    int node = desc->elems;
    do {
        int n = s->heap[1];
        int m = s->heap[s->heap_len--];
        s->heap[1] = m;
        pqdownheap(s, tree, 1);
        m = s->heap[1];
        s->heap[--s->heap_max] = n;
        s->heap[--s->heap_max] = m;
        tree[node].freq = static_cast<std::uint16_t>(tree[n].freq + tree[m].freq);
        s->depth[node] = static_cast<unsigned>(std::max<int>(s->depth[n], s->depth[m]) + 1);
        tree[n].dad = tree[m].dad = static_cast<std::uint16_t>(node);
        s->heap[1] = node++;
        pqdownheap(s, tree, 1);
    } while (s->heap_len >= 2);
    s->heap[--s->heap_max] = s->heap[1];

    // gen_bitlen: kedalaman dari dad, cap max_length, perbaiki overflow.
    std::memset(s->bl_count, 0, sizeof(s->bl_count));
    tree[s->heap[s->heap_max]].len = 0;
    int overflow = 0;
    for (int h = s->heap_max + 1; h < kHeapSize; ++h) {
        int n = s->heap[h];
        int bits = tree[tree[n].dad].len + 1;
        if (bits > desc->max_length) { bits = desc->max_length; ++overflow; }
        tree[n].len = static_cast<std::uint8_t>(bits);
        if (n > max_code) continue;
        s->bl_count[bits]++;
        int xbits = 0;
        if (n >= desc->extra_base) xbits = desc->extra_bits[n - desc->extra_base];
        s->opt_len += static_cast<int>(tree[n].freq) * (bits + xbits);
        if (st) s->static_len += static_cast<int>(tree[n].freq) * (st[n].len + xbits);
    }
    if (overflow == 0) { gen_codes(tree, max_code, s->bl_count); return; }
    do {  // pindahkan simbol terpanjang ke bit lebih pendek (ala 1.1.3)
        int bits = desc->max_length - 1;
        while (s->bl_count[bits] == 0) --bits;
        s->bl_count[bits]--;
        s->bl_count[bits + 1] += 2;
        s->bl_count[desc->max_length]--;
        overflow -= 2;
    } while (overflow > 0);
    // Sebarkan ulang panjang baru ke simbol terpanjang dulu.
    int h = kHeapSize;
    for (int bits = desc->max_length; bits != 0; --bits) {
        int n = s->bl_count[bits];
        while (n != 0) {
            int m = s->heap[--h];
            if (m > max_code) continue;
            if (tree[m].len != bits) {
                s->opt_len += (bits - tree[m].len) * static_cast<int>(tree[m].freq);
                tree[m].len = static_cast<std::uint8_t>(bits);
            }
            --n;
        }
    }
    gen_codes(tree, max_code, s->bl_count);
}

void compress_block(DeflateState* s, const CtData* ltree, const CtData* dtree) {
    if (!s || !ltree || !dtree) return;
    for (unsigned lx = 0; lx < s->last_lit; ++lx) {
        unsigned dist = s->dist_buf ? s->dist_buf[lx] : 0;
        unsigned lc = s->l_buf ? s->l_buf[lx] : 0;
        if (dist == 0) {
            send_code(s, static_cast<int>(lc), ltree);
        } else {
            int code = length_code(lc + kMinMatch);  // lc match = panjang-3 (konvensi 1.1.3)
            send_code(s, code + 257, ltree);
            if (kLengthExtra[code])
                send_bits(s, lc + kMinMatch - static_cast<unsigned>(kBaseLength[code]), kLengthExtra[code]);
            int dcode = dist_code(dist);
            send_code(s, dcode, dtree);
            if (kDistExtra[dcode])
                send_bits(s, dist - static_cast<unsigned>(kBaseDist[dcode]), kDistExtra[dcode]);
        }
    }
    send_code(s, kEndBlock, ltree);
}

int _tr_tally(DeflateState* s, unsigned dist, unsigned lc) {
    if (!s) return 0;
    // TERAMATI urutan: simpan dist+lc, last_lit++, freq literal atau match, return penuh.
    if (s->dist_buf && s->last_lit < s->lit_bufsize)
        s->dist_buf[s->last_lit] = static_cast<std::uint16_t>(dist);
    if (s->l_buf && s->last_lit < s->lit_bufsize)
        s->l_buf[s->last_lit] = static_cast<unsigned char>(lc);
    s->last_lit++;
    if (dist == 0) {
        s->dyn_ltree[lc].freq++;
    } else {
        s->matches++;
        s->dyn_ltree[length_code(lc + kMinMatch) + 257].freq++;
        s->dyn_dtree[dist_code(dist)].freq++;
    }
    return (s->last_lit == s->lit_bufsize - 1) ? 1 : 0;
}

void send_tree(DeflateState* s, CtData* tree, int max_code)
    asm("send_tree");
void send_tree(DeflateState* s, CtData* tree, int max_code) {
    if (!s || !tree) return;
    // RLE panjang kode (16=ulang 3-6, 17=nol 3-10, 18=nol 11-138).
    // Bila bl_tree belum berkode: hanya hitung freq (ala scan_tree+send_tree
    // 1.1.3 digabung); bila sudah berkode: kirim bitnya.
    bool emit = s->bl_tree[0].len != 0 || s->bl_tree[16].len != 0 ||
                s->bl_tree[17].len != 0 || s->bl_tree[18].len != 0;
    auto sym = [&](int code, unsigned extra, int extra_bits) {
        if (emit) { send_code(s, code, s->bl_tree); if (extra_bits) send_bits(s, extra, extra_bits); }
        else s->bl_tree[code].freq++;
    };
    int n = 0;
    while (n <= max_code) {
        int len = tree[n].len;
        int run = 1;
        while (n + run <= max_code && tree[n + run].len == len) ++run;
        n += run;
        if (len == 0) {
            while (run >= 11) { int c = std::min(run, 138); sym(18, c - 11, 7); run -= c; }
            if (run >= 3) { sym(17, run - 3, 3); run = 0; }
            while (run-- > 0) sym(0, 0, 0);
        } else {
            sym(len, 0, 0); --run;
            while (run >= 3) { int c = std::min(run, 6); sym(16, c - 3, 2); run -= c; }
            while (run-- > 0) sym(len, 0, 0);
        }
    }
}

void _tr_flush_block(DeflateState* s, const char* buf, unsigned long stored_len, int last) {
    if (!s) return;
    build_tree(s, &s->l_desc);
    build_tree(s, &s->d_desc);
    // shortcut: hanya stored vs static (header dynamic/send_all_trees di luar
    // chunk); output tetap deflate valid, upgrade bila dynamic dituntut.
    unsigned static_bytes = static_cast<unsigned>((s->static_len + 3 + 7) / 8);
    if (stored_len + 4 <= static_bytes || s->last_lit == 0) {
        _tr_stored_block(s, buf, stored_len, last);
    } else {
        send_bits(s, (last ? 1u : 0u) + (1u << 1), 3);  // BTYPE=01 static
        compress_block(s, static_trees().ltree, static_trees().dtree);
        flush_bits(s);
    }
    init_block(s);
    if (last) flush_bits(s);
}

}  // namespace gtasa::lib::zlib113
