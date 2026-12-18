// L48_zlib implementation.  See L48ZlibInf.h for provenance.
// Logic follows the disassembly; upstream zlib 1.1.3 was used only
// as a reading aid for the state machines, every constant, bound,
// message string and branch outcome below was checked against the
// binary (TERAMATI unless noted).

#include "L48ZlibInf.h"

#include <cstdlib>
#include <cstring>

namespace gtasa::lib::zlib113 {
namespace {

// inflate_mask[17] @ 0x85BD7C (TERAMATI values).
constexpr uInt kMask[17] = {0,     1,     3,     7,     15,    31,
                            63,    127,   255,   511,   1023,  2047,
                            4095,  8191,  16383, 32767, 65535};
// border[19] @ 0x719274 (TERAMATI).
constexpr uInt kBorder[19] = {16, 17, 18, 0, 8,  7,  9,  6,  10, 5,
                              11, 4,  12, 3, 13, 2,  14, 1,  15};
// cplens[31] @ 0x71947C, cplext[31] @ 0x7194F8,
// cpdist[30] @ 0x719574, cpdext[30] @ 0x7195EC (TERAMATI).
constexpr uInt kCplens[31] = {3,  4,  5,  6,  7,  8,  9,  10, 11, 13, 15,
                              17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83,
                              99, 115, 131, 163, 195, 227, 258, 0, 0};
constexpr uInt kCplext[31] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2,
                              2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0,
                              112, 112};
constexpr uInt kCpdist[30] = {1,    2,    3,    4,    5,    7,    9,    13,
                              17,   25,   33,   49,   65,   97,   129,  193,
                              257,  385,  513,  769,  1025, 1537, 2049, 3073,
                              4097, 6145, 8193, 12289, 16385, 24577};
constexpr uInt kCpdext[30] = {0, 0, 0, 0, 1,  1,  2,  2,  3,  3,  4,  4,
                              5, 5, 6, 6, 7,  7,  8,  8,  9,  9,  10, 10,
                              11, 11, 12, 12, 13, 13};

// fixed_tl[512] @ 0x85AC7C and fixed_td[32] @ 0x85BC7C, extracted
// byte-exact from the binary (e, b, pad, n per entry).
constexpr Huft kFixedTl[512] = {
    {96,7,0,256},{0,8,0,80},{0,8,0,16},{84,8,0,115},
    {82,7,0,31},{0,8,0,112},{0,8,0,48},{0,9,0,192},
    {80,7,0,10},{0,8,0,96},{0,8,0,32},{0,9,0,160},
    {0,8,0,0},{0,8,0,128},{0,8,0,64},{0,9,0,224},
    {80,7,0,6},{0,8,0,88},{0,8,0,24},{0,9,0,144},
    {83,7,0,59},{0,8,0,120},{0,8,0,56},{0,9,0,208},
    {81,7,0,17},{0,8,0,104},{0,8,0,40},{0,9,0,176},
    {0,8,0,8},{0,8,0,136},{0,8,0,72},{0,9,0,240},
    {80,7,0,4},{0,8,0,84},{0,8,0,20},{85,8,0,227},
    {83,7,0,43},{0,8,0,116},{0,8,0,52},{0,9,0,200},
    {81,7,0,13},{0,8,0,100},{0,8,0,36},{0,9,0,168},
    {0,8,0,4},{0,8,0,132},{0,8,0,68},{0,9,0,232},
    {80,7,0,8},{0,8,0,92},{0,8,0,28},{0,9,0,152},
    {84,7,0,83},{0,8,0,124},{0,8,0,60},{0,9,0,216},
    {82,7,0,23},{0,8,0,108},{0,8,0,44},{0,9,0,184},
    {0,8,0,12},{0,8,0,140},{0,8,0,76},{0,9,0,248},
    {80,7,0,3},{0,8,0,82},{0,8,0,18},{85,8,0,163},
    {83,7,0,35},{0,8,0,114},{0,8,0,50},{0,9,0,196},
    {81,7,0,11},{0,8,0,98},{0,8,0,34},{0,9,0,164},
    {0,8,0,2},{0,8,0,130},{0,8,0,66},{0,9,0,228},
    {80,7,0,7},{0,8,0,90},{0,8,0,26},{0,9,0,148},
    {84,7,0,67},{0,8,0,122},{0,8,0,58},{0,9,0,212},
    {82,7,0,19},{0,8,0,106},{0,8,0,42},{0,9,0,180},
    {0,8,0,10},{0,8,0,138},{0,8,0,74},{0,9,0,244},
    {80,7,0,5},{0,8,0,86},{0,8,0,22},{192,8,0,0},
    {83,7,0,51},{0,8,0,118},{0,8,0,54},{0,9,0,204},
    {81,7,0,15},{0,8,0,102},{0,8,0,38},{0,9,0,172},
    {0,8,0,6},{0,8,0,134},{0,8,0,70},{0,9,0,236},
    {80,7,0,9},{0,8,0,94},{0,8,0,30},{0,9,0,156},
    {84,7,0,99},{0,8,0,126},{0,8,0,62},{0,9,0,220},
    {82,7,0,27},{0,8,0,110},{0,8,0,46},{0,9,0,188},
    {0,8,0,14},{0,8,0,142},{0,8,0,78},{0,9,0,252},
    {96,7,0,256},{0,8,0,81},{0,8,0,17},{85,8,0,131},
    {82,7,0,31},{0,8,0,113},{0,8,0,49},{0,9,0,194},
    {80,7,0,10},{0,8,0,97},{0,8,0,33},{0,9,0,162},
    {0,8,0,1},{0,8,0,129},{0,8,0,65},{0,9,0,226},
    {80,7,0,6},{0,8,0,89},{0,8,0,25},{0,9,0,146},
    {83,7,0,59},{0,8,0,121},{0,8,0,57},{0,9,0,210},
    {81,7,0,17},{0,8,0,105},{0,8,0,41},{0,9,0,178},
    {0,8,0,9},{0,8,0,137},{0,8,0,73},{0,9,0,242},
    {80,7,0,4},{0,8,0,85},{0,8,0,21},{80,8,0,258},
    {83,7,0,43},{0,8,0,117},{0,8,0,53},{0,9,0,202},
    {81,7,0,13},{0,8,0,101},{0,8,0,37},{0,9,0,170},
    {0,8,0,5},{0,8,0,133},{0,8,0,69},{0,9,0,234},
    {80,7,0,8},{0,8,0,93},{0,8,0,29},{0,9,0,154},
    {84,7,0,83},{0,8,0,125},{0,8,0,61},{0,9,0,218},
    {82,7,0,23},{0,8,0,109},{0,8,0,45},{0,9,0,186},
    {0,8,0,13},{0,8,0,141},{0,8,0,77},{0,9,0,250},
    {80,7,0,3},{0,8,0,83},{0,8,0,19},{85,8,0,195},
    {83,7,0,35},{0,8,0,115},{0,8,0,51},{0,9,0,198},
    {81,7,0,11},{0,8,0,99},{0,8,0,35},{0,9,0,166},
    {0,8,0,3},{0,8,0,131},{0,8,0,67},{0,9,0,230},
    {80,7,0,7},{0,8,0,91},{0,8,0,27},{0,9,0,150},
    {84,7,0,67},{0,8,0,123},{0,8,0,59},{0,9,0,214},
    {82,7,0,19},{0,8,0,107},{0,8,0,43},{0,9,0,182},
    {0,8,0,11},{0,8,0,139},{0,8,0,75},{0,9,0,246},
    {80,7,0,5},{0,8,0,87},{0,8,0,23},{192,8,0,0},
    {83,7,0,51},{0,8,0,119},{0,8,0,55},{0,9,0,206},
    {81,7,0,15},{0,8,0,103},{0,8,0,39},{0,9,0,174},
    {0,8,0,7},{0,8,0,135},{0,8,0,71},{0,9,0,238},
    {80,7,0,9},{0,8,0,95},{0,8,0,31},{0,9,0,158},
    {84,7,0,99},{0,8,0,127},{0,8,0,63},{0,9,0,222},
    {82,7,0,27},{0,8,0,111},{0,8,0,47},{0,9,0,190},
    {0,8,0,15},{0,8,0,143},{0,8,0,79},{0,9,0,254},
    {96,7,0,256},{0,8,0,80},{0,8,0,16},{84,8,0,115},
    {82,7,0,31},{0,8,0,112},{0,8,0,48},{0,9,0,193},
    {80,7,0,10},{0,8,0,96},{0,8,0,32},{0,9,0,161},
    {0,8,0,0},{0,8,0,128},{0,8,0,64},{0,9,0,225},
    {80,7,0,6},{0,8,0,88},{0,8,0,24},{0,9,0,145},
    {83,7,0,59},{0,8,0,120},{0,8,0,56},{0,9,0,209},
    {81,7,0,17},{0,8,0,104},{0,8,0,40},{0,9,0,177},
    {0,8,0,8},{0,8,0,136},{0,8,0,72},{0,9,0,241},
    {80,7,0,4},{0,8,0,84},{0,8,0,20},{85,8,0,227},
    {83,7,0,43},{0,8,0,116},{0,8,0,52},{0,9,0,201},
    {81,7,0,13},{0,8,0,100},{0,8,0,36},{0,9,0,169},
    {0,8,0,4},{0,8,0,132},{0,8,0,68},{0,9,0,233},
    {80,7,0,8},{0,8,0,92},{0,8,0,28},{0,9,0,153},
    {84,7,0,83},{0,8,0,124},{0,8,0,60},{0,9,0,217},
    {82,7,0,23},{0,8,0,108},{0,8,0,44},{0,9,0,185},
    {0,8,0,12},{0,8,0,140},{0,8,0,76},{0,9,0,249},
    {80,7,0,3},{0,8,0,82},{0,8,0,18},{85,8,0,163},
    {83,7,0,35},{0,8,0,114},{0,8,0,50},{0,9,0,197},
    {81,7,0,11},{0,8,0,98},{0,8,0,34},{0,9,0,165},
    {0,8,0,2},{0,8,0,130},{0,8,0,66},{0,9,0,229},
    {80,7,0,7},{0,8,0,90},{0,8,0,26},{0,9,0,149},
    {84,7,0,67},{0,8,0,122},{0,8,0,58},{0,9,0,213},
    {82,7,0,19},{0,8,0,106},{0,8,0,42},{0,9,0,181},
    {0,8,0,10},{0,8,0,138},{0,8,0,74},{0,9,0,245},
    {80,7,0,5},{0,8,0,86},{0,8,0,22},{192,8,0,0},
    {83,7,0,51},{0,8,0,118},{0,8,0,54},{0,9,0,205},
    {81,7,0,15},{0,8,0,102},{0,8,0,38},{0,9,0,173},
    {0,8,0,6},{0,8,0,134},{0,8,0,70},{0,9,0,237},
    {80,7,0,9},{0,8,0,94},{0,8,0,30},{0,9,0,157},
    {84,7,0,99},{0,8,0,126},{0,8,0,62},{0,9,0,221},
    {82,7,0,27},{0,8,0,110},{0,8,0,46},{0,9,0,189},
    {0,8,0,14},{0,8,0,142},{0,8,0,78},{0,9,0,253},
    {96,7,0,256},{0,8,0,81},{0,8,0,17},{85,8,0,131},
    {82,7,0,31},{0,8,0,113},{0,8,0,49},{0,9,0,195},
    {80,7,0,10},{0,8,0,97},{0,8,0,33},{0,9,0,163},
    {0,8,0,1},{0,8,0,129},{0,8,0,65},{0,9,0,227},
    {80,7,0,6},{0,8,0,89},{0,8,0,25},{0,9,0,147},
    {83,7,0,59},{0,8,0,121},{0,8,0,57},{0,9,0,211},
    {81,7,0,17},{0,8,0,105},{0,8,0,41},{0,9,0,179},
    {0,8,0,9},{0,8,0,137},{0,8,0,73},{0,9,0,243},
    {80,7,0,4},{0,8,0,85},{0,8,0,21},{80,8,0,258},
    {83,7,0,43},{0,8,0,117},{0,8,0,53},{0,9,0,203},
    {81,7,0,13},{0,8,0,101},{0,8,0,37},{0,9,0,171},
    {0,8,0,5},{0,8,0,133},{0,8,0,69},{0,9,0,235},
    {80,7,0,8},{0,8,0,93},{0,8,0,29},{0,9,0,155},
    {84,7,0,83},{0,8,0,125},{0,8,0,61},{0,9,0,219},
    {82,7,0,23},{0,8,0,109},{0,8,0,45},{0,9,0,187},
    {0,8,0,13},{0,8,0,141},{0,8,0,77},{0,9,0,251},
    {80,7,0,3},{0,8,0,83},{0,8,0,19},{85,8,0,195},
    {83,7,0,35},{0,8,0,115},{0,8,0,51},{0,9,0,199},
    {81,7,0,11},{0,8,0,99},{0,8,0,35},{0,9,0,167},
    {0,8,0,3},{0,8,0,131},{0,8,0,67},{0,9,0,231},
    {80,7,0,7},{0,8,0,91},{0,8,0,27},{0,9,0,151},
    {84,7,0,67},{0,8,0,123},{0,8,0,59},{0,9,0,215},
    {82,7,0,19},{0,8,0,107},{0,8,0,43},{0,9,0,183},
    {0,8,0,11},{0,8,0,139},{0,8,0,75},{0,9,0,247},
    {80,7,0,5},{0,8,0,87},{0,8,0,23},{192,8,0,0},
    {83,7,0,51},{0,8,0,119},{0,8,0,55},{0,9,0,207},
    {81,7,0,15},{0,8,0,103},{0,8,0,39},{0,9,0,175},
    {0,8,0,7},{0,8,0,135},{0,8,0,71},{0,9,0,239},
    {80,7,0,9},{0,8,0,95},{0,8,0,31},{0,9,0,159},
    {84,7,0,99},{0,8,0,127},{0,8,0,63},{0,9,0,223},
    {82,7,0,27},{0,8,0,111},{0,8,0,47},{0,9,0,191},
    {0,8,0,15},{0,8,0,143},{0,8,0,79},{0,9,0,255},
};
constexpr Huft kFixedTd[32] = {
    {80,5,0,1},{87,5,0,257},{83,5,0,17},{91,5,0,4097},
    {81,5,0,5},{89,5,0,1025},{85,5,0,65},{93,5,0,16385},
    {80,5,0,3},{88,5,0,513},{84,5,0,33},{92,5,0,8193},
    {82,5,0,9},{90,5,0,2049},{86,5,0,129},{192,5,0,24577},
    {80,5,0,2},{87,5,0,385},{83,5,0,25},{91,5,0,6145},
    {81,5,0,7},{89,5,0,1537},{85,5,0,97},{93,5,0,24577},
    {80,5,0,4},{88,5,0,769},{84,5,0,49},{92,5,0,12289},
    {82,5,0,13},{90,5,0,3073},{86,5,0,193},{192,5,0,24577},
};

// crc_table[256] @ 0x7189D8: generated from polynomial 0xEDB88320;
// verified identical to all 256 uLong entries in the binary.
struct CrcTable {
    uLong v[256];
    constexpr CrcTable() : v{} {
        for (uInt n = 0; n < 256; n++) {
            uLong c = n;
            for (int k = 0; k < 8; k++)
                c = (c & 1) ? (0xEDB88320UL ^ (c >> 1)) : (c >> 1);
            v[n] = c;
        }
    }
};
constexpr CrcTable kCrcTable;

void* zalloc_of(ZStream* z, uInt items, uInt size) {
    return z->zalloc(z->opaque, items, size);
}
void zfree_of(ZStream* z, void* p) { z->zfree(z->opaque, p); }

}  // namespace

// ---- zutil.c ------------------------------------------------------
// zlibVersion @ 0x2B681C: returns "1.1.3" @ 0x717220 (TERAMATI).
const char* zlibVersion() { return "1.1.3"; }

// zError @ 0x2B6828: return z_errmsg[2 - err], no bounds check
// (TERAMATI).  Table @ 0x85BE20 via RELATIVE relocations; the two
// empty strings point at a shared NUL byte (TERAMATI).
const char* zError(int err) {
    static const char* const kErrmsg[10] = {
        "need dictionary",      //  2
        "stream end",           //  1
        "",                     //  0
        "file error",           // -1
        "stream error",         // -2
        "data error",           // -3
        "insufficient memory",  // -4
        "buffer error",         // -5
        "incompatible version", // -6
        "",                     // -7
    };
    return kErrmsg[2 - err];
}

// zcalloc @ 0x2B6840: tail-call calloc(items, size), opaque dropped.
void* zcalloc(void* /*opaque*/, uInt items, uInt size) {
    return std::calloc(items, size);
}

// zcfree @ 0x2B684C: tail-call free(ptr), opaque dropped.
void zcfree(void* /*opaque*/, void* ptr) { std::free(ptr); }

// ---- adler32.c ----------------------------------------------------
// adler32 @ 0x2ADD7C: buf==NULL -> 1 (TERAMATI); BASE 65521,
// NMAX 5552 (0x15B0, TERAMATI), 16-byte unroll in the original
// (shortcut: plain loop, same arithmetic; s1/s2 reduced mod BASE
// per NMAX block exactly as the original).
uLong adler32(uLong adler, const Byte* buf, uInt len) {
    if (buf == nullptr) return 1;
    uLong s1 = adler & 0xffff;
    uLong s2 = (adler >> 16) & 0xffff;
    while (len != 0) {
        uInt k = len < 5552 ? len : 5552;
        len -= k;
        while (k-- != 0) {
            s1 += *buf++;
            s2 += s1;
        }
        s1 %= 65521;
        s2 %= 65521;
    }
    return (s2 << 16) | s1;
}

// ---- crc32.c ------------------------------------------------------
// get_crc_table @ 0x2AE0A8: returns crc_table (TERAMATI).
const uLong* get_crc_table() { return kCrcTable.v; }

// crc32 @ 0x2AE0B4: buf==NULL -> 0 (TERAMATI); pre/post xor with
// 0xFFFFFFFF, 8-byte unroll in the original (shortcut: plain loop).
uLong crc32(uLong crc, const Byte* buf, uInt len) {
    if (buf == nullptr) return 0;
    crc ^= 0xFFFFFFFFUL;
    while (len-- != 0) crc = kCrcTable.v[(crc ^ *buf++) & 0xff] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFUL;
}

// ---- compress.c / uncompr.c ---------------------------------------
// compress2 @ 0x2ADF50, compress @ 0x2ADFFC (level -1, TERAMATI),
// uncompress @ 0x2B6770.  Shared shape (TERAMATI): a length that
// does not fit uInt (high 32 bits set) -> Z_BUF_ERROR before any
// init; only next_in/avail_in/next_out/avail_out/zalloc/zfree/
// opaque are stored (the rest of the stack stream is left for
// deflateInit_/inflateInit_); Z_FINISH; Z_STREAM_END -> *dest_len
// = total_out and return that code path's 0... precisely: on
// Z_STREAM_END the End call's result is returned (the original
// falls through with w0 from deflateEnd); on Z_OK the result is
// rewritten to Z_BUF_ERROR; other codes pass through.  Init
// failure returns immediately with no End call.
namespace {
int compress_impl(Byte* dest, uLong* dest_len, const Byte* source,
                  uLong source_len, int level) {
    ZStream stream;
    stream.next_in = source;
    stream.avail_in = static_cast<uInt>(source_len);
    stream.next_out = dest;
    stream.avail_out = static_cast<uInt>(*dest_len);
    if (stream.avail_out != *dest_len) return kZBufError;
    stream.zalloc = nullptr;
    stream.zfree = nullptr;
    stream.opaque = nullptr;
    int err = deflateInit_(&stream, level, zlibVersion(),
                           static_cast<int>(sizeof(stream)));
    if (err != kZOk) return err;
    err = deflate(&stream, 4 /* Z_FINISH */);
    if (err == kZStreamEnd) {
        *dest_len = stream.total_out;
        return deflateEnd(&stream);
    }
    deflateEnd(&stream);
    return err == kZOk ? kZBufError : err;
}
}  // namespace

int compress2(Byte* dest, uLong* dest_len, const Byte* source,
              uLong source_len, int level) {
    return compress_impl(dest, dest_len, source, source_len, level);
}

int compress(Byte* dest, uLong* dest_len, const Byte* source,
             uLong source_len) {
    return compress_impl(dest, dest_len, source, source_len, -1);
}

int uncompress(Byte* dest, uLong* dest_len, const Byte* source,
               uLong source_len) {
    ZStream stream;
    stream.next_in = source;
    stream.avail_in = static_cast<uInt>(source_len);
    // QUIRK order (TERAMATI): source_len fit is checked before
    // *dest_len is even read into avail_out.
    if (stream.avail_in != source_len) return kZBufError;
    stream.next_out = dest;
    stream.avail_out = static_cast<uInt>(*dest_len);
    if (stream.avail_out != *dest_len) return kZBufError;
    stream.zalloc = nullptr;
    stream.zfree = nullptr;
    stream.opaque = nullptr;
    int err = inflateInit_(&stream, zlibVersion(),
                           static_cast<int>(sizeof(stream)));
    if (err != kZOk) return err;
    err = inflate(&stream, 4 /* Z_FINISH */);
    if (err == kZStreamEnd) {
        *dest_len = stream.total_out;
        return inflateEnd(&stream);
    }
    inflateEnd(&stream);
    return err == kZOk ? kZBufError : err;
}

// ---- inftrees.c ---------------------------------------------------
// huft_build @ 0x2B4124.  Bounds/constants TERAMATI: BMAX 15,
// table-entry budget 1440 (0x5A0, error when *z_used + (1<<j)
// exceeds it), literal e=0 / end-block e=96 (0x60), length/dist
// e = extra+80 (0x50), incomplete-table e=192 (0xC0) with v.n
// retaining the previous symbol's value (upstream quirk, the
// original never stores n on that path -- TERAMATI).
// Assumes b[i] <= 15 like the original (its c[16] would overflow
// otherwise; BELUM TERBUKTI what the target does then).
int huft_build(uInt* b, uInt n, uInt s, const uInt* d, const uInt* e,
               Huft** t, uInt* m, Huft* hp, uInt* z_used, uInt* v) {
    uInt c[16] = {0};   // bit-length counts
    uInt x[16] = {0};   // offsets / saved starting codes
    Huft* u[15];        // table stack (BMAX levels)
    for (uInt i = 0; i < n; i++) c[b[i]]++;
    if (c[0] == n) {  // no symbols at all
        *t = nullptr;
        *m = 0;
        return kZOk;
    }
    uInt l = 1;  // minimum code length
    while (l <= 15 && c[l] == 0) l++;
    uInt g = 15;  // maximum code length
    while (g != 0 && c[g] == 0) g--;
    if (*m < l) *m = l;
    if (*m > g) *m = g;
    // Adjust last length count to fill out the tree; detect
    // oversubscribed (negative) sets.
    int y = 1 << l;
    for (uInt k = l; k < g; k++) {
        y -= static_cast<int>(c[k]);
        if (y < 0) return kZDataError;
        y <<= 1;
    }
    y -= static_cast<int>(c[g]);
    if (y < 0) return kZDataError;
    c[g] += static_cast<uInt>(y);
    // Offsets into the symbol table for each length.
    x[1] = 0;
    for (uInt k = 1; k < g; k++) x[k + 1] = x[k] + c[k];
    for (uInt i = 0; i < n; i++) {
        uInt j = b[i];
        if (j != 0) v[x[j]++] = i;
    }
    const uInt* p = v;                 // symbol pointer
    const uInt* const v_end = v + x[g];  // past last real symbol
    int hn = -1;                       // table level
    int w = -static_cast<int>(*m);     // bits before this table
    u[0] = nullptr;
    Huft* q = nullptr;                 // current table
    uInt tsize = 0;                    // entries in current table
    uInt i = 0;                        // current code
    uInt r_n = 0;                      // entry n (persists, see above)
    for (uInt k = l; k <= g; k++) {
        uInt a = c[k];
        while (a-- != 0) {
            while (static_cast<int>(k) > w + static_cast<int>(*m)) {
                hn++;
                w += static_cast<int>(*m);
                // Table bits: start at k-w, grow up to
                // min(*m, g-w) until it covers the remaining
                // codes (TERAMATI register flow).
                uInt j = k - static_cast<uInt>(w);
                uInt j_max = g - static_cast<uInt>(w);
                if (j_max > *m) j_max = *m;
                uInt f = 1u << (k - static_cast<uInt>(w));
                if (f > a + 1) {
                    f -= a + 1;
                    const uInt* xp = c + k;
                    while (++j < j_max) {
                        f <<= 1;
                        if (f <= *++xp) break;
                        f -= *xp;
                    }
                }
                if (*z_used + (1u << j) > 1440) return kZMemError;
                q = hp + *z_used;
                *z_used += 1u << j;
                tsize = 1u << j;
                u[hn] = q;
                if (hn == 0) {
                    *t = q;
                } else {
                    x[hn] = i;
                    Huft& link = u[hn - 1][i >> (w - static_cast<int>(*m))];
                    link.e = static_cast<Byte>(j);
                    link.b = static_cast<Byte>(*m);
                    link.pad_ = 0;
                    link.n = static_cast<uInt>(q - u[hn - 1]) -
                             (i >> (w - static_cast<int>(*m)));
                }
            }
            Byte r_e;
            if (p < v_end) {
                uInt symbol = *p++;
                if (symbol < s) {
                    r_e = symbol < 256 ? 0 : 96;
                    r_n = symbol;
                } else {
                    r_e = static_cast<Byte>(e[symbol - s] + 80);
                    r_n = d[symbol - s];
                }
            } else {
                r_e = 192;  // incomplete tree: invalid code
            }
            const Byte r_b = static_cast<Byte>(k - static_cast<uInt>(w));
            const uInt f = 1u << (k - static_cast<uInt>(w));
            for (uInt j = i >> w; j < tsize; j += f) {
                q[j].e = r_e;
                q[j].b = r_b;
                q[j].pad_ = 0;
                q[j].n = r_n;
            }
            // Increment the code, reversing bit order.
            uInt j = 1u << (k - 1);
            while (i & j) {
                i ^= j;
                j >>= 1;
            }
            i ^= j;
            // Back up over finished tables.
            while ((i & ((1u << w) - 1)) != x[hn]) {
                hn--;
                w -= static_cast<int>(*m);
            }
        }
    }
    return (y != 0 && g != 1) ? kZBufError : kZOk;
}

// inflate_trees_bits @ 0x2B4040.  Workspace v = 19 uInt allocated
// through z (TERAMATI); branch outcomes TERAMATI: r==-5 ->
// "incomplete...", r==-3 -> "oversubscribed...", any other r
// (including 0) with *bb==0 -> "incomplete..."; all become -3.
// v is freed on every path past allocation.
int inflate_trees_bits(uInt* c, uInt* bb, Huft** tb, Huft* hp,
                       ZStream* z) {
    uInt* v = static_cast<uInt*>(zalloc_of(z, 19, sizeof(uInt)));
    if (v == nullptr) return kZMemError;
    uInt z_used = 0;
    int r = huft_build(c, 19, 19, nullptr, nullptr, tb, bb, hp,
                       &z_used, v);
    if (r == kZBufError || (r != kZDataError && *bb == 0)) {
        z->msg = "incomplete dynamic bit lengths tree";
        r = kZDataError;
    } else if (r == kZDataError) {
        z->msg = "oversubscribed dynamic bit lengths tree";
    }
    zfree_of(z, v);
    return r;
}

// inflate_trees_dynamic @ 0x2B4704.  Workspace v = 288 uInt;
// z_used is shared by both huft_build calls (TERAMATI).  Message
// selection per return code TERAMATI (see header notes in repo
// history): literal -4 passes through, -3 oversubscribed, other
// nonzero or *bl==0 incomplete; distance -5 incomplete, -4
// passes through, -3 oversubscribed, anything else (incl. the
// nl>257 && *bd==0 empty-distance case) "empty distance tree
// with lengths".
int inflate_trees_dynamic(uInt nl, uInt nd, uInt* c, uInt* bl,
                          uInt* bd, Huft** tl, Huft** td, Huft* hp,
                          ZStream* z) {
    uInt* v = static_cast<uInt*>(zalloc_of(z, 288, sizeof(uInt)));
    if (v == nullptr) return kZMemError;
    uInt z_used = 0;
    int r = huft_build(c, nl, 257, kCplens, kCplext, tl, bl, hp,
                       &z_used, v);
    if (r == kZMemError) {
        zfree_of(z, v);
        return r;
    }
    if (r == kZDataError) {
        z->msg = "oversubscribed literal/length tree";
        zfree_of(z, v);
        return r;
    }
    if (r != kZOk || *bl == 0) {
        z->msg = "incomplete literal/length tree";
        zfree_of(z, v);
        return kZDataError;
    }
    r = huft_build(c + nl, nd, 0, kCpdist, kCpdext, td, bd, hp,
                   &z_used, v);
    if (r == kZOk && (nl <= 257 || *bd != 0)) {
        zfree_of(z, v);
        return kZOk;
    }
    if (r == kZMemError) {
        zfree_of(z, v);
        return r;
    }
    if (r == kZBufError) {
        z->msg = "incomplete distance tree";
    } else if (r == kZDataError) {
        z->msg = "oversubscribed distance tree";
    } else {
        z->msg = "empty distance tree with lengths";
    }
    zfree_of(z, v);
    return kZDataError;
}

// inflate_trees_fixed @ 0x2B48B4: *bl=9, *bd=5, fixed tables.
int inflate_trees_fixed(uInt* bl, uInt* bd, Huft** tl, Huft** td) {
    *bl = 9;
    *bd = 5;
    *tl = const_cast<Huft*>(kFixedTl);
    *td = const_cast<Huft*>(kFixedTd);
    return kZOk;
}

// ---- infutil.c ----------------------------------------------------
// inflate_flush @ 0x2B48E4.  Copies window[read..] to next_out,
// wrapping once at end; runs checkfn over each copied span and
// mirrors the result into z->adler; a Z_BUF_ERROR result becomes
// Z_OK when anything was copied (TERAMATI, both spans).
int inflate_flush(InflateBlocksState* s, ZStream* z, int r) {
    Byte* p = s->write < s->read ? s->end : s->write;
    uInt n = static_cast<uInt>(p - s->read);
    if (n > z->avail_out) n = z->avail_out;
    if (n != 0 && r == kZBufError) r = kZOk;
    if (n != 0) {
        if (s->checkfn != nullptr)
            s->check = z->adler = s->checkfn(s->check, s->read, n);
        std::memcpy(z->next_out, s->read, n);
        z->next_out += n;
        z->avail_out -= n;
        z->total_out += n;
        s->read += n;
        if (s->read == s->end) {
            s->read = s->window;
            if (s->write == s->end) s->write = s->window;
            n = static_cast<uInt>(s->write - s->read);
            if (n > z->avail_out) n = z->avail_out;
            if (n != 0 && r == kZBufError) r = kZOk;
            if (n != 0) {
                if (s->checkfn != nullptr)
                    s->check = z->adler =
                        s->checkfn(s->check, s->read, n);
                std::memcpy(z->next_out, s->read, n);
                z->next_out += n;
                z->avail_out -= n;
                z->total_out += n;
                s->read += n;
            }
        }
    }
    return r;
}

// ---- infblock.c (state management) --------------------------------
namespace {
// Shared reset/free cleanup (TERAMATI, identical in both):
// mode 4/5 ((mode & ~1) == 4) frees sub.trees.blens, mode 6
// frees the codes state; then mode/bitk/bitb cleared,
// read=write=window, check restarted through checkfn.
void blocks_clear(InflateBlocksState* s, ZStream* z) {
    if ((s->mode & ~1) == 4) zfree_of(z, s->sub.trees.blens);
    if (s->mode == 6) inflate_codes_free(s->sub.decode.codes, z);
    s->mode = 0;
    s->bitk = 0;
    s->bitb = 0;
    s->read = s->write = s->window;
    if (s->checkfn != nullptr)
        s->check = z->adler = s->checkfn(0, nullptr, 0);
}
}  // namespace

// inflate_blocks_reset @ 0x2B1BD0: *c = s->check first when c
// given (TERAMATI, before any clearing).
void inflate_blocks_reset(InflateBlocksState* s, ZStream* z,
                          uLong* c) {
    if (c != nullptr) *c = s->check;
    blocks_clear(s, z);
}

// inflate_blocks_new @ 0x2B1C64.  Allocation sizes TERAMATI:
// state 1x0x70, hufts 8x0x5A0 bytes (= 1440 Huft, matching the
// huft_build budget), window 1xw.  Failure unwinds in reverse
// order; only mode/bitk/bitb/end/read/write/checkfn are stored
// (sub/last left uninitialised, TERAMATI).
InflateBlocksState* inflate_blocks_new(ZStream* z, CheckFn checkfn,
                                       uInt w) {
    auto* s = static_cast<InflateBlocksState*>(
        zalloc_of(z, 1, sizeof(InflateBlocksState)));
    if (s == nullptr) return nullptr;
    s->hufts = static_cast<Huft*>(zalloc_of(z, 8, 0x5A0));
    if (s->hufts == nullptr) {
        zfree_of(z, s);
        return nullptr;
    }
    s->window = static_cast<Byte*>(zalloc_of(z, 1, w));
    if (s->window == nullptr) {
        zfree_of(z, s->hufts);
        zfree_of(z, s);
        return nullptr;
    }
    s->end = s->window + w;
    s->read = s->window;
    s->write = s->window;
    s->checkfn = checkfn;
    s->mode = 0;
    s->bitk = 0;
    s->bitb = 0;
    if (checkfn != nullptr)
        s->check = z->adler = checkfn(0, nullptr, 0);
    return s;
}

// inflate_blocks_free @ 0x2B2930: clear, then free window, hufts,
// state in that order (TERAMATI); returns 0.
int inflate_blocks_free(InflateBlocksState* s, ZStream* z) {
    blocks_clear(s, z);
    zfree_of(z, s->window);
    zfree_of(z, s->hufts);
    zfree_of(z, s);
    return kZOk;
}

// inflate_set_dictionary @ 0x2B29E0: memcpy to window start,
// read=write=window+n (TERAMATI, no bounds check).
void inflate_set_dictionary(InflateBlocksState* s, const Byte* d,
                            uInt n) {
    std::memcpy(s->window, d, n);
    s->read = s->write = s->window + n;
}

// inflate_blocks_sync_point @ 0x2B2A18: mode == 1 (LENS).
int inflate_blocks_sync_point(InflateBlocksState* s) {
    return s->mode == 1 ? 1 : 0;
}

// ---- infcodes.c (state management) --------------------------------
// inflate_codes_new @ 0x2B2A28: alloc 1x0x30, store mode=0 and
// the four tree parameters; len/sub left uninitialised (TERAMATI).
InflateCodesState* inflate_codes_new(uInt lbits, uInt dbits,
                                     Huft* ltree, Huft* dtree,
                                     ZStream* z) {
    auto* c = static_cast<InflateCodesState*>(
        zalloc_of(z, 1, sizeof(InflateCodesState)));
    if (c == nullptr) return nullptr;
    c->mode = 0;
    c->lbits = static_cast<Byte>(lbits);
    c->dbits = static_cast<Byte>(dbits);
    c->ltree = ltree;
    c->dtree = dtree;
    return c;
}

// inflate_codes_free @ 0x2B3150: tail-call zfree(opaque, c).
void inflate_codes_free(InflateCodesState* c, ZStream* z) {
    zfree_of(z, c);
}

// ---- inffast.c ----------------------------------------------------
// inflate_fast @ 0x2B3164.  Entry contract (from inflate_codes):
// avail_in >= 10, window space >= 258.  Bit loads TERAMATI:
// 20 bits before a literal/length code, 14 before a distance
// code, exact extra-bit counts otherwise.  The original copies
// matches with wide vector loads when non-overlapping (shortcut:
// byte loop, identical results including overlap semantics).
// Exit adjustment QUIRK (TERAMATI): whole bytes are pushed back
// by min(bitk/8, avail_in - n) -- the second term guards the
// counter n against having been decremented past the real input.
// bitb is NOT masked to the remaining bitk bits, so the pushed-
// back bytes are still present above them; every bit LOAD in
// this file therefore ORs (TERAMATI orr) instead of adding, or
// reloading those bytes would carry-corrupt the accumulator.
int inflate_fast(uInt lbits, uInt dbits, Huft* ltree, Huft* dtree,
                 InflateBlocksState* s, ZStream* z) {
    const Byte* p = z->next_in;
    uInt n = z->avail_in;
    Byte* q = s->write;
    uInt m = q < s->read
                 ? static_cast<uInt>(s->read - q - 1)
                 : static_cast<uInt>(s->end - q);
    uLong bitb = s->bitb;
    uInt bitk = s->bitk;
    const uInt ml = kMask[lbits];
    const uInt md = kMask[dbits];
    int r = kZOk;

#define L48_NEEDBITS(k)                                       \
    do {                                                      \
        while (bitk < (k)) {                                  \
            n--;                                              \
            bitb |= static_cast<uLong>(*p++) << bitk;         \
            bitk += 8;                                        \
        }                                                     \
    } while (0)

    for (;;) {
        L48_NEEDBITS(20);
        const Huft* t = ltree + (bitb & ml);
        uInt e = t->e;
        if (e == 0) {  // literal
            bitb >>= t->b;
            bitk -= t->b;
            *q++ = static_cast<Byte>(t->n);
            m--;
        } else {
            for (;;) {
                bitb >>= t->b;
                bitk -= t->b;
                if (e & 16) {  // length code
                    uInt len = t->n;
                    e &= 15;
                    L48_NEEDBITS(e);
                    len += static_cast<uInt>(bitb) & kMask[e];
                    bitb >>= e;
                    bitk -= e;
                    L48_NEEDBITS(14);
                    t = dtree + (bitb & md);
                    e = t->e;
                    for (;;) {
                        bitb >>= t->b;
                        bitk -= t->b;
                        if (e & 16) {  // distance code
                            uInt dist = t->n;
                            e &= 15;
                            L48_NEEDBITS(e);
                            dist += static_cast<uInt>(bitb) & kMask[e];
                            bitb >>= e;
                            bitk -= e;
                            m -= len;
                            if (dist > static_cast<uInt>(q - s->window)) {
                                Byte* f = s->end -
                                          (dist - static_cast<uInt>(
                                                      q - s->window));
                                while (len-- != 0) {
                                    *q++ = *f++;
                                    if (f == s->end) f = s->window;
                                }
                            } else {
                                Byte* f = q - dist;
                                while (len-- != 0) *q++ = *f++;
                            }
                            break;
                        }
                        if (e & 64) {
                            z->msg = "invalid distance code";
                            r = kZDataError;
                            goto fast_end;
                        }
                        t += t->n + (bitb & kMask[e]);
                        e = t->e;
                    }
                    break;
                }
                if (e & 64) {
                    if (e & 32) {
                        r = kZStreamEnd;
                    } else {
                        z->msg = "invalid literal/length code";
                        r = kZDataError;
                    }
                    goto fast_end;
                }
                t += t->n + (bitb & kMask[e]);
                e = t->e;
                if (e == 0) {  // literal in sub-table
                    bitb >>= t->b;
                    bitk -= t->b;
                    *q++ = static_cast<Byte>(t->n);
                    m--;
                    break;
                }
            }
        }
        if (n < 10 || m < 258) break;
    }
fast_end:
    {
        uInt back = bitk >> 3;
        const uInt consumed = z->avail_in - n;
        if (back > consumed) back = consumed;
        n += back;
        p -= back;
        bitk -= back << 3;
    }
    s->bitb = bitb;
    s->bitk = bitk;
    z->avail_in = n;
    z->total_in += p - z->next_in;
    z->next_in = p;
    s->write = q;
    return r;
#undef L48_NEEDBITS
}

// ---- infcodes.c ---------------------------------------------------
// inflate_codes @ 0x2B2A84.  Modes (jump table @ 0x719330,
// TERAMATI): 0 START, 1 LEN, 2 LENEXT, 3 DIST, 4 DISTEXT,
// 5 COPY, 6 LIT, 7 WASH, 8 END, 9 BAD; >9 returns
// inflate_flush(..., Z_STREAM_ERROR).  START hands off to
// inflate_fast when avail_in >= 10 and window space >= 258
// (TERAMATI thresholds); fast's 0 continues at LEN, 1 -> WASH,
// anything else -> BAD.  Every exit goes through inflate_flush.
int inflate_codes(InflateBlocksState* s, ZStream* z, int r) {
    InflateCodesState* c = s->sub.decode.codes;
    const Byte* p = z->next_in;
    uInt n = z->avail_in;
    Byte* q = s->write;
    uInt m = q < s->read
                 ? static_cast<uInt>(s->read - q - 1)
                 : static_cast<uInt>(s->end - q);
    uLong bitb = s->bitb;
    uInt bitk = s->bitk;

#define L48_LOAD()                                            \
    do {                                                      \
        if (n == 0) goto codes_leave;                         \
        r = kZOk;                                             \
        n--;                                                  \
        bitb |= static_cast<uLong>(*p++) << bitk;             \
        bitk += 8;                                            \
    } while (0)
#define L48_NEEDBITS(k)                                       \
    do {                                                      \
        while (bitk < (k)) L48_LOAD();                        \
    } while (0)
#define L48_FLUSH_WINDOW()                                    \
    do {                                                      \
        if (q == s->end && s->read != s->window) {            \
            q = s->window;                                    \
            m = static_cast<uInt>(s->read - q - 1);           \
        }                                                     \
        if (m == 0) {                                         \
            s->write = q;                                     \
            r = inflate_flush(s, z, r);                       \
            q = s->write;                                     \
            m = q < s->read                                   \
                    ? static_cast<uInt>(s->read - q - 1)      \
                    : static_cast<uInt>(s->end - q);          \
            if (m == 0) goto codes_leave;                     \
        }                                                     \
    } while (0)

    for (;;) {
        switch (c->mode) {
        case 0:  // START
            if (n >= 10 && m >= 258) {
                s->bitb = bitb;
                s->bitk = bitk;
                z->avail_in = n;
                z->total_in += p - z->next_in;
                z->next_in = p;
                s->write = q;
                r = inflate_fast(c->lbits, c->dbits, c->ltree,
                                 c->dtree, s, z);
                p = z->next_in;
                n = z->avail_in;
                q = s->write;
                m = q < s->read
                        ? static_cast<uInt>(s->read - q - 1)
                        : static_cast<uInt>(s->end - q);
                bitb = s->bitb;
                bitk = s->bitk;
                if (r != kZOk) {
                    c->mode = r == kZStreamEnd ? 7 : 9;
                    break;
                }
            }
            c->sub.code.tree = c->ltree;
            c->sub.code.need = c->lbits;
            c->mode = 1;
            [[fallthrough]];
        case 1: {  // LEN
            L48_NEEDBITS(c->sub.code.need);
            const Huft* t =
                c->sub.code.tree + (bitb & kMask[c->sub.code.need]);
            const uInt e = t->e;
            bitb >>= t->b;
            bitk -= t->b;
            if (e == 0) {
                c->len = t->n;
                c->mode = 6;
            } else if (e & 16) {
                c->len = t->n;
                c->sub.copy.get = e & 15;
                c->mode = 2;
            } else if ((e & 64) == 0) {
                c->sub.code.tree = const_cast<Huft*>(t) + t->n;
                c->sub.code.need = e;
                // mode stays 1
            } else if (e & 32) {
                c->mode = 7;
            } else {
                z->msg = "invalid literal/length code";
                c->mode = 9;
                r = kZDataError;
                goto codes_leave;
            }
            break;
        }
        case 2:  // LENEXT
            L48_NEEDBITS(c->sub.copy.get);
            c->len += static_cast<uInt>(bitb) & kMask[c->sub.copy.get];
            bitb >>= c->sub.copy.get;
            bitk -= c->sub.copy.get;
            c->sub.code.tree = c->dtree;
            c->sub.code.need = c->dbits;
            c->mode = 3;
            [[fallthrough]];
        case 3: {  // DIST
            L48_NEEDBITS(c->sub.code.need);
            const Huft* t =
                c->sub.code.tree + (bitb & kMask[c->sub.code.need]);
            const uInt e = t->e;
            bitb >>= t->b;
            bitk -= t->b;
            if (e & 16) {
                c->sub.copy.dist = t->n;
                c->sub.copy.get = e & 15;
                c->mode = 4;
            } else if ((e & 64) == 0) {
                c->sub.code.tree = const_cast<Huft*>(t) + t->n;
                c->sub.code.need = e;
                // mode stays 3
            } else {
                z->msg = "invalid distance code";
                c->mode = 9;
                r = kZDataError;
                goto codes_leave;
            }
            break;
        }
        case 4:  // DISTEXT
            L48_NEEDBITS(c->sub.copy.get);
            c->sub.copy.dist +=
                static_cast<uInt>(bitb) & kMask[c->sub.copy.get];
            bitb >>= c->sub.copy.get;
            bitk -= c->sub.copy.get;
            c->mode = 5;
            [[fallthrough]];
        case 5: {  // COPY
            Byte* f = q - c->sub.copy.dist;
            if (f < s->window) f += s->end - s->window;
            while (c->len != 0) {
                if (m == 0) {
                    L48_FLUSH_WINDOW();
                    // f may need the wrap recomputed after q
                    // wrapped; the original keeps f and wraps it
                    // at s->end in the copy loop (TERAMATI).
                }
                *q++ = *f++;
                if (f == s->end) f = s->window;
                m--;
                c->len--;
            }
            c->mode = 0;
            break;
        }
        case 6:  // LIT
            if (m == 0) L48_FLUSH_WINDOW();
            *q++ = static_cast<Byte>(c->len);
            m--;
            c->mode = 0;
            break;
        case 7:  // WASH
            if (bitk > 7) {
                bitk -= 8;
                n++;
                p--;
            }
            s->write = q;
            r = inflate_flush(s, z, r);
            q = s->write;
            if (s->read != s->write) goto codes_leave;
            c->mode = 8;
            r = kZStreamEnd;
            goto codes_leave;
        case 8:  // END
            r = kZStreamEnd;
            goto codes_leave;
        case 9:  // BAD
            r = kZDataError;
            goto codes_leave;
        default:
            r = kZStreamError;
            goto codes_leave;
        }
    }
codes_leave:
    s->bitb = bitb;
    s->bitk = bitk;
    z->avail_in = n;
    z->total_in += p - z->next_in;
    z->next_in = p;
    s->write = q;
    return inflate_flush(s, z, r);
#undef L48_LOAD
#undef L48_NEEDBITS
#undef L48_FLUSH_WINDOW
}

// ---- infblock.c ---------------------------------------------------
// inflate_blocks @ 0x2B1D3C.  Modes (jump table @ 0x71924C,
// TERAMATI): 0 TYPE, 1 LENS, 2 STORED, 3 TABLE, 4 BTREE,
// 5 DTREE, 6 CODES, 7 DRY, 8 DONE, 9 BAD; >9 flushes with
// Z_STREAM_ERROR.  All exits go through inflate_flush with the
// stream/window state written back first.
int inflate_blocks(InflateBlocksState* s, ZStream* z, int r) {
    const Byte* p = z->next_in;
    uInt n = z->avail_in;
    Byte* q = s->write;
    uInt m = q < s->read
                 ? static_cast<uInt>(s->read - q - 1)
                 : static_cast<uInt>(s->end - q);
    uLong bitb = s->bitb;
    uInt bitk = s->bitk;

#define L48_LOAD()                                            \
    do {                                                      \
        if (n == 0) goto blocks_leave;                        \
        r = kZOk;                                             \
        n--;                                                  \
        bitb |= static_cast<uLong>(*p++) << bitk;             \
        bitk += 8;                                            \
    } while (0)
#define L48_NEEDBITS(k)                                       \
    do {                                                      \
        while (bitk < (k)) L48_LOAD();                        \
    } while (0)
#define L48_SAVE()                                            \
    do {                                                      \
        s->bitb = bitb;                                       \
        s->bitk = bitk;                                       \
        z->avail_in = n;                                      \
        z->total_in += p - z->next_in;                        \
        z->next_in = p;                                       \
        s->write = q;                                         \
    } while (0)
#define L48_RELOAD()                                          \
    do {                                                      \
        p = z->next_in;                                       \
        n = z->avail_in;                                      \
        q = s->write;                                         \
        m = q < s->read                                       \
                ? static_cast<uInt>(s->read - q - 1)          \
                : static_cast<uInt>(s->end - q);              \
        bitb = s->bitb;                                       \
        bitk = s->bitk;                                       \
    } while (0)

    for (;;) {
        switch (s->mode) {
        case 0: {  // TYPE
            L48_NEEDBITS(3);
            s->last = static_cast<int>(bitb & 1);
            const uInt type = static_cast<uInt>((bitb >> 1) & 3);
            // The 3 header bits are consumed in each branch; on
            // fixed-tree allocation failure they are NOT (the
            // original stores bitb unshifted, TERAMATI).
            if (type == 0) {  // stored: align to byte boundary
                bitb >>= 3;
                bitk -= 3;
                bitb >>= bitk & 7;
                bitk -= bitk & 7;
                s->mode = 1;
            } else if (type == 1) {  // fixed trees
                uInt bl, bd;
                Huft *tl, *td;
                inflate_trees_fixed(&bl, &bd, &tl, &td);
                InflateCodesState* codes =
                    inflate_codes_new(bl, bd, tl, td, z);
                if (codes == nullptr) {
                    r = kZMemError;
                    goto blocks_leave;
                }
                s->sub.decode.codes = codes;
                s->mode = 6;
                bitb >>= 3;
                bitk -= 3;
            } else if (type == 2) {  // dynamic trees
                s->mode = 3;
                bitb >>= 3;
                bitk -= 3;
            } else {
                bitb >>= 3;
                bitk -= 3;
                z->msg = "invalid block type";
                s->mode = 9;
                r = kZDataError;
                goto blocks_leave;
            }
            break;
        }
        case 1:  // LENS
            L48_NEEDBITS(32);
            if ((bitb & 0xffff) != ((~bitb >> 16) & 0xffff)) {
                z->msg = "invalid stored block lengths";
                s->mode = 9;
                r = kZDataError;
                goto blocks_leave;
            }
            s->sub.left = static_cast<uInt>(bitb & 0xffff);
            bitb = 0;
            bitk = 0;
            s->mode = s->sub.left != 0 ? 2 : (s->last ? 7 : 0);
            break;
        case 2: {  // STORED
            if (n == 0) goto blocks_leave;
            if (m == 0) {
                if (q == s->end && s->read != s->window) {
                    q = s->window;
                    m = static_cast<uInt>(s->read - q - 1);
                }
                if (m == 0) {
                    L48_SAVE();
                    r = inflate_flush(s, z, r);
                    L48_RELOAD();
                    if (m == 0) goto blocks_leave;
                }
            }
            r = kZOk;
            uInt copy = s->sub.left;
            if (copy > n) copy = n;
            if (copy > m) copy = m;
            std::memcpy(q, p, copy);
            p += copy;
            n -= copy;
            q += copy;
            m -= copy;
            s->sub.left -= copy;
            if (s->sub.left == 0) s->mode = s->last ? 7 : 0;
            break;
        }
        case 3: {  // TABLE
            L48_NEEDBITS(14);
            const uInt table = static_cast<uInt>(bitb & 0x3fff);
            if ((table & 0x1f) > 29 || ((table >> 5) & 0x1f) > 29) {
                z->msg = "too many length or distance symbols";
                s->mode = 9;
                r = kZDataError;
                goto blocks_leave;
            }
            const uInt count =
                (table & 0x1f) + ((table >> 5) & 0x1f) + 258;
            s->sub.trees.blens = static_cast<uInt*>(
                zalloc_of(z, count, sizeof(uInt)));
            if (s->sub.trees.blens == nullptr) {
                r = kZMemError;
                goto blocks_leave;
            }
            s->sub.trees.table = table;
            s->sub.trees.index = 0;
            bitb >>= 14;
            bitk -= 14;
            s->mode = 4;
            break;
        }
        case 4: {  // BTREE
            const uInt need = (s->sub.trees.table >> 10) + 4;
            while (s->sub.trees.index < need) {
                L48_NEEDBITS(3);
                s->sub.trees.blens[kBorder[s->sub.trees.index++]] =
                    static_cast<uInt>(bitb & 7);
                bitb >>= 3;
                bitk -= 3;
            }
            while (s->sub.trees.index < 19)
                s->sub.trees.blens[kBorder[s->sub.trees.index++]] = 0;
            s->sub.trees.bb = 7;
            r = inflate_trees_bits(s->sub.trees.blens,
                                   &s->sub.trees.bb, &s->sub.trees.tb,
                                   s->hufts, z);
            if (r != kZOk) {
                if (r == kZDataError) s->mode = 9;
                zfree_of(z, s->sub.trees.blens);
                goto blocks_leave;
            }
            s->sub.trees.index = 0;
            s->mode = 5;
            break;
        }
        case 5: {  // DTREE
            const uInt total = (s->sub.trees.table & 0x1f) +
                               ((s->sub.trees.table >> 5) & 0x1f) + 258;
            while (s->sub.trees.index < total) {
                L48_NEEDBITS(s->sub.trees.bb);
                const Huft* t = s->sub.trees.tb +
                                (bitb & kMask[s->sub.trees.bb]);
                // The bit-length symbol itself is in t->n (the
                // BTREE huft was built with s=19, so e==0).
                const uInt e = t->n;
                if (e <= 15) {
                    s->sub.trees.blens[s->sub.trees.index++] = e;
                    bitb >>= t->b;
                    bitk -= t->b;
                } else {
                    const uInt i = e == 18 ? 7 : e - 14;
                    uInt j = e == 18 ? 11 : 3;
                    L48_NEEDBITS(s->sub.trees.bb + i);
                    bitb >>= t->b;
                    bitk -= t->b;
                    j += static_cast<uInt>(bitb) & kMask[i];
                    bitb >>= i;
                    bitk -= i;
                    if (s->sub.trees.index + j > total ||
                        (e == 16 && s->sub.trees.index == 0)) {
                        zfree_of(z, s->sub.trees.blens);
                        z->msg = "invalid bit length repeat";
                        s->mode = 9;
                        r = kZDataError;
                        goto blocks_leave;
                    }
                    const uInt fill =
                        e == 16
                            ? s->sub.trees
                                  .blens[s->sub.trees.index - 1]
                            : 0;
                    while (j-- != 0)
                        s->sub.trees.blens[s->sub.trees.index++] = fill;
                }
            }
            uInt bl = 9, bd = 6;
            Huft *tl, *td;
            r = inflate_trees_dynamic(
                (s->sub.trees.table & 0x1f) + 257,
                ((s->sub.trees.table >> 5) & 0x1f) + 1,
                s->sub.trees.blens, &bl, &bd, &tl, &td, s->hufts, z);
            zfree_of(z, s->sub.trees.blens);
            if (r != kZOk) {
                if (r == kZDataError) s->mode = 9;
                goto blocks_leave;
            }
            InflateCodesState* codes =
                inflate_codes_new(bl, bd, tl, td, z);
            if (codes == nullptr) {
                r = kZMemError;
                goto blocks_leave;
            }
            s->sub.decode.codes = codes;
            s->mode = 6;
            break;
        }
        case 6:  // CODES
            L48_SAVE();
            r = inflate_codes(s, z, r);
            L48_RELOAD();
            if (r != kZStreamEnd) goto blocks_leave;
            inflate_codes_free(s->sub.decode.codes, z);
            if (s->last) {
                s->mode = 7;
            } else {
                s->mode = 0;
                r = kZOk;
            }
            break;
        case 7:  // DRY
            s->mode = 7;
            L48_SAVE();
            r = inflate_flush(s, z, kZOk);
            L48_RELOAD();
            if (s->read != s->write) goto blocks_leave;
            s->mode = 8;
            r = kZStreamEnd;
            goto blocks_leave;
        case 8:  // DONE
            r = kZStreamEnd;
            goto blocks_leave;
        case 9:  // BAD
            r = kZDataError;
            goto blocks_leave;
        default:
            r = kZStreamError;
            goto blocks_leave;
        }
    }
blocks_leave:
    L48_SAVE();
    return inflate_flush(s, z, r);
#undef L48_LOAD
#undef L48_NEEDBITS
#undef L48_SAVE
#undef L48_RELOAD
}

}  // namespace gtasa::lib::zlib113

// Alias nama polos asli (audit undefined-only arsip rev): impl
// reversed ada di namespace chunk ini, tetapi referensi TU lain
// + adapter mengacu nama polos dynsym asli; tanpa alias simbol
// itu undefined di arsip rev dan mengikat libGTASA.so asli,
// rev_<nama> adapter tidak ada. Badan = impl namespace persis
// (alias, bukan salinan).
extern "C" gtasa::lib::zlib113::uLong adler32(gtasa::lib::zlib113::uLong, const gtasa::lib::zlib113::Byte*, gtasa::lib::zlib113::uInt) __attribute__((alias("_ZN5gtasa3lib7zlib1137adler32EmPKhj")));
extern "C" gtasa::lib::zlib113::uLong crc32(gtasa::lib::zlib113::uLong, const gtasa::lib::zlib113::Byte*, gtasa::lib::zlib113::uInt) __attribute__((alias("_ZN5gtasa3lib7zlib1135crc32EmPKhj")));
