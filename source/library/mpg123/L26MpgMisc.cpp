// L26_mpg123 implementation. See L26MpgMisc.h for provenance/labels.
#include "L26MpgMisc.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <unistd.h>

using l26mpg::AlTable;
using l26mpg::FrameIndex;
using l26mpg::IcyMeta;
using l26mpg::Mpg123Handle;

namespace {

// ---- bit reader (inlined getbits/getbits_fast in layer1/layer2) ----
// TERAMATI: 24-bit big-endian window at wordpointer, bitindex in [0,7];
// value is the top n bits; wordpointer/bitindex advance by n.
inline unsigned getbits(Mpg123Handle* fr, int n) {
    const unsigned char* p = fr->wordpointer;
    unsigned window = (unsigned(p[0]) << 16) | (unsigned(p[1]) << 8) | p[2];
    unsigned value = (window << fr->bitindex) & 0xffffffu;
    value >>= (24 - n);
    int total = fr->bitindex + n;
    fr->wordpointer = const_cast<unsigned char*>(p) + (total >> 3);
    fr->bitindex = total & 7;
    return value;
}

// TERAMATI: 16-bit window via ultmp; only used with n=2 and n=6 here.
inline unsigned getbits_fast(Mpg123Handle* fr, int n) {
    const unsigned char* p = fr->wordpointer;
    unsigned window = ((unsigned(p[0]) << fr->bitindex) & 0xffu) |
                      ((unsigned(p[1]) << fr->bitindex) >> 8);
    fr->ultmp = window >> (8 - n);
    int total = fr->bitindex + n;
    fr->wordpointer = const_cast<unsigned char*>(p) + (total >> 3);
    fr->bitindex = total & 7;
    return unsigned(fr->ultmp) & ((1u << n) - 1u);
}

double bits_from_u64(uint64_t bits) {
    double v;
    std::memcpy(&v, &bits, sizeof(v));
    return v;
}

} // namespace

// ================= compat.c =================

extern "C" void* INT123_safe_realloc(void* ptr, size_t size) {
    // TERAMATI: malloc when ptr is NULL, realloc otherwise (so size 0
    // with a live ptr goes to realloc, unlike plain safe wrappers).
    if (ptr == nullptr) return std::malloc(size);
    return std::realloc(ptr, size);
}

extern "C" char* strdup(const char* s) L26_STRDUP_NOEXCEPT {
    // TERAMATI: own copy; NULL in would crash in strlen, as in original.
    size_t len = std::strlen(s);
    char* copy = static_cast<char*>(std::malloc(len + 1));
    if (copy == nullptr) return nullptr;
    return std::strcpy(copy, s);
}

extern "C" int INT123_compat_open(const char* path, int flags) {
    // TERAMATI: mode 0x1b6 (0666) always passed.
    return ::open(path, flags, 0666);
}

extern "C" int INT123_compat_close(int fd) {
    return ::close(fd);
}

// ================= equalizer.c =================

extern "C" void INT123_do_equalizer(double* band, int channel, const double* eq) {
    // TERAMATI: 32 doubles, eq row stride 32 doubles.
    const double* row = eq + channel * 32;
    for (int i = 0; i < 32; i++) band[i] *= row[i];
}

// ================= feature.c =================

extern "C" int mpg123_feature(int key) {
    // TERAMATI: table at 0x71cd80, keys 0..13, unsigned compare so
    // negative keys also return 0.
    static const int kFeatures[14] = {0, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 0};
    if (unsigned(key) > 13u) return 0;
    return kFeatures[key];
}

// ================= icy.c =================

extern "C" void INT123_init_icy(IcyMeta* icy) {
    icy->data = nullptr; // TERAMATI: only the first qword is zeroed.
}

extern "C" void INT123_clear_icy(IcyMeta* icy) {
    if (icy->data != nullptr) std::free(icy->data);
    icy->data = nullptr;
}

extern "C" void INT123_reset_icy(IcyMeta* icy) {
    // TERAMATI: byte-for-byte the same behaviour as clear_icy here.
    if (icy->data != nullptr) std::free(icy->data);
    icy->data = nullptr;
}

// ================= icy2utf8.c =================

namespace {

// Returns true if the string passes the original UTF-8 validity scan.
// TERAMATI quirks: lead bytes 0xc2 (next < 0xa0 rejected), 0xef 0xbf
// (third > 0xbd rejected), continuation bytes must be 10xxxxxx, lead
// ranges give 1..5 continuation bytes (0xfc/0xfd give 5, others >=0xf8
// give 4); a high byte whose (byte+0x3e)&0xff > 0x3b (i.e. 0xfe/0xff)
// is invalid immediately.
bool icy_looks_like_utf8(const unsigned char* s) {
    const unsigned char* p = s;
    while (*p != 0) {
        unsigned char c = *p++;
        if ((c & 0x80) == 0) continue;
        if (((c + 0x3e) & 0xff) > 0x3b) return false;
        int cont;
        if (c == 0xef) {
            if (p[0] == 0xbf) {
                if (p[1] > 0xbd) return false;
                cont = 2;
            } else {
                cont = 2;
            }
        } else if (c == 0xc2) {
            if (p[0] < 0xa0) return false;
            cont = 1;
        } else if (c < 0xe0) {
            cont = 1;
        } else if (c < 0xf0) {
            cont = 2;
        } else if (c < 0xf8) {
            cont = 3;
        } else if (c < 0xfc) {
            cont = 4;
        } else {
            cont = 5;
        }
        for (int i = 0; i < cont; i++) {
            if ((p[i] & 0xc0) != 0x80) return false;
        }
        p += cont;
    }
    return true;
}

// CP1252-ish conversion table for bytes 0x80..0x9f, extracted from the
// rodata blob at 0x71ab66 (offsets at 0x71a964). TERAMATI.
const char* const kIcyHigh[32] = {
    "\xe2\x82\xac", "\xef\xbf\xbd", "\xe2\x80\x9a", "\xc6\x92",
    "\xe2\x80\x9e", "\xe2\x80\xa6", "\xe2\x80\xa0", "\xe2\x80\xa1",
    "\xcb\x86",     "\xe2\x80\xb0", "\xc5\xa0",     "\xe2\x80\xb9",
    "\xc5\x92",     "\xef\xbf\xbd", "\xc5\xbd",     "\xef\xbf\xbd",
    "\xef\xbf\xbd", "\xe2\x80\x98", "\xe2\x80\x99", "\xe2\x80\x9c",
    "\xe2\x80\x9d", "\xe2\x80\xa2", "\xe2\x80\x93", "\xe2\x80\x94",
    "\xcb\x9c",     "\xe2\x84\xa2", "\xc5\xa1",     "\xe2\x80\xba",
    "\xc5\x93",     "\xef\xbf\xbd", "\xc5\xbe",     "\xc5\xb8",
};

} // namespace

extern "C" char* INT123_icy2utf8(const char* in, int force) {
    const unsigned char* s = reinterpret_cast<const unsigned char*>(in);
    if (force == 0 && icy_looks_like_utf8(s)) {
        size_t len = std::strlen(in);
        char* copy = static_cast<char*>(std::malloc(len + 1));
        if (copy == nullptr) return nullptr;
        return std::strcpy(copy, in);
    }
    // Convert every byte including the terminating NUL (len+1 bytes),
    // allocating 3*(len+1) up front. TERAMATI.
    size_t count = std::strlen(in) + 1;
    char* out = static_cast<char*>(std::malloc(count * 3));
    if (out == nullptr) return nullptr;
    size_t used = 0;
    for (size_t i = 0; i < count; i++) {
        unsigned char c = s[i];
        if (c < 0x80) {
            out[used++] = char(c);
        } else if (c < 0xa0) {
            const char* rep = kIcyHigh[c - 0x80];
            size_t n = std::strlen(rep);
            std::memcpy(out + used, rep, n);
            used += n;
        } else {
            // Latin-1 supplement: two-byte UTF-8. TERAMATI from blob.
            out[used++] = char(0xc0 | (c >> 6));
            out[used++] = char(0x80 | (c & 0x3f));
        }
    }
    // TERAMATI quirk: shrink with realloc; on failure the buffer is
    // freed and NULL returned.
    char* shrunk = static_cast<char*>(std::realloc(out, used));
    if (shrunk == nullptr) {
        std::free(out);
        return nullptr;
    }
    return shrunk;
}

// ================= index.c =================

namespace {

// fi_shrink (inlined): halve fill, double step, keep every second entry.
void fi_shrink(FrameIndex* fi) {
    fi->fill /= 2;
    fi->step *= 2;
    for (size_t c = 0; c < fi->fill; c++) fi->data[c] = fi->data[2 * c];
    fi->next = fi->step * int64_t(fi->fill);
}

} // namespace

extern "C" void INT123_fi_init(FrameIndex* fi) {
    fi->data = nullptr;
    fi->step = 1;
    fi->next = 0;
    fi->size = 0;
    fi->fill = 0;
    fi->grow_size = 0;
}

extern "C" void INT123_fi_exit(FrameIndex* fi) {
    // TERAMATI: frees only when both size and data are non-zero.
    if (fi->size != 0 && fi->data != nullptr) std::free(fi->data);
    INT123_fi_init(fi);
}

extern "C" int INT123_fi_resize(FrameIndex* fi, size_t newsize) {
    if (fi->size == newsize) return 0;
    if (newsize != 0 && fi->size > newsize && fi->fill > newsize) {
        // Shrink the index density until fill fits. TERAMATI loop,
        // including the fill<=1 clamp to 1.
        while (fi->fill > newsize) {
            if (fi->fill <= 1) {
                fi->fill = 1;
                break;
            }
            fi_shrink(fi);
        }
    }
    int64_t* newdata;
    if (fi->data == nullptr) {
        newdata = static_cast<int64_t*>(std::malloc(newsize * sizeof(int64_t)));
    } else {
        newdata = static_cast<int64_t*>(
            std::realloc(fi->data, newsize * sizeof(int64_t)));
    }
    if (newsize != 0 && newdata == nullptr) {
        std::fprintf(stderr,
                     "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/"
                     "libmpg123/index.c:%i] error: failed to resize index!\n",
                     82);
        return -1;
    }
    fi->data = newdata;
    fi->size = newsize;
    if (fi->fill > newsize) fi->fill = newsize;
    fi->next = fi->step * int64_t(fi->fill);
    return 0;
}

extern "C" void INT123_fi_add(FrameIndex* fi, int64_t pos) {
    if (fi->fill == fi->size) {
        int64_t expected_next = fi->step * int64_t(fi->fill);
        bool grew = false;
        if (fi->grow_size != 0) {
            grew = INT123_fi_resize(fi, fi->size + fi->grow_size) == 0;
        }
        if (!grew && fi->fill >= 2) fi_shrink(fi);
        // TERAMATI: after a failed grow/shrink path the entry is only
        // stored when next still equals step*old_fill.
        if (fi->next != expected_next) return;
    }
    if (fi->fill < fi->size) {
        fi->data[fi->fill] = pos;
        fi->fill += 1;
        fi->next = fi->step * int64_t(fi->fill);
    }
}

extern "C" int INT123_fi_set(FrameIndex* fi, const int64_t* data,
                             int64_t step, size_t fill) {
    if (INT123_fi_resize(fi, fill) == -1) return -1;
    fi->step = step;
    if (data != nullptr) {
        std::memcpy(fi->data, data, fill * sizeof(int64_t));
    } else {
        fill = 0; // TERAMATI: NULL data forces fill/next to 0.
    }
    fi->fill = fill;
    fi->next = step * int64_t(fill);
    return 0;
}

extern "C" void INT123_fi_reset(FrameIndex* fi) {
    // TERAMATI: step=1, next=0, fill=0; data/size/grow_size untouched.
    fi->step = 1;
    fi->next = 0;
    fi->fill = 0;
}


// ================= dct64.c =================
//
// Butterfly stages TERAMATI from the unrolled disassembly. Each stage
// splits a block into a sum half and a scaled difference half; the
// second sub-block of stages B/C/D (and odd pairs of stage E) uses the
// reversed difference sign. The final cumulative-sum stage is written
// out literally from the disassembly (symbolically traced), because
// its in-place update order is part of the observed behaviour.

extern "C" void INT123_dct64(double* out1, double* out2, const double* in) {
    double tmp[64];
    double* const tmp1 = tmp + 32;

    // Stage A (pnts[0], 16 values).
    for (int i = 0; i < 16; i++) {
        tmp[i] = in[i] + in[31 - i];
        tmp[16 + i] = (in[15 - i] - in[16 + i]) * INT123_pnts[0][15 - i];
    }
    // Stage B (pnts[1], 8 values): tmp -> tmp1.
    for (int i = 0; i < 8; i++) {
        tmp1[i] = tmp[i] + tmp[15 - i];
        tmp1[8 + i] = (tmp[7 - i] - tmp[8 + i]) * INT123_pnts[1][7 - i];
        tmp1[16 + i] = tmp[16 + i] + tmp[31 - i];
        tmp1[24 + i] = (tmp[24 + i] - tmp[23 - i]) * INT123_pnts[1][7 - i];
    }
    // Stage C (pnts[2], 4 values): tmp1 -> tmp, two 16-blocks.
    for (int base = 0; base < 32; base += 16) {
        for (int i = 0; i < 4; i++) {
            tmp[base + i] = tmp1[base + i] + tmp1[base + 7 - i];
            tmp[base + 4 + i] =
                (tmp1[base + 3 - i] - tmp1[base + 4 + i]) * INT123_pnts[2][3 - i];
            tmp[base + 8 + i] = tmp1[base + 8 + i] + tmp1[base + 15 - i];
            tmp[base + 12 + i] =
                (tmp1[base + 12 + i] - tmp1[base + 11 - i]) * INT123_pnts[2][3 - i];
        }
    }
    // Stage D (pnts[3], 2 values): tmp -> tmp1, four 8-blocks.
    for (int base = 0; base < 32; base += 8) {
        for (int i = 0; i < 2; i++) {
            tmp1[base + i] = tmp[base + i] + tmp[base + 3 - i];
            tmp1[base + 2 + i] =
                (tmp[base + 1 - i] - tmp[base + 2 + i]) * INT123_pnts[3][1 - i];
            tmp1[base + 4 + i] = tmp[base + 4 + i] + tmp[base + 7 - i];
            tmp1[base + 6 + i] =
                (tmp[base + 6 + i] - tmp[base + 5 - i]) * INT123_pnts[3][1 - i];
        }
    }
    // Stage E (pnts[4], 1 value): pairs, alternating difference sign.
    for (int i = 0; i < 16; i++) {
        tmp[2 * i] = tmp1[2 * i] + tmp1[2 * i + 1];
        double diff = (i % 2 == 0) ? (tmp1[2 * i] - tmp1[2 * i + 1])
                                   : (tmp1[2 * i + 1] - tmp1[2 * i]);
        tmp[2 * i + 1] = diff * INT123_pnts[4][0];
    }

    // Final stage, literal from disassembly. t[i] = tmp[i] after stage E.
    const double* t = tmp;
    out1[256] = t[0];
    out1[0] = t[1];
    out2[0] = t[1];
    out1[128] = (t[3] + t[2]);
    out2[128] = t[3];
    out1[64] = (t[5] + (t[7] + t[6])); // orig 0x2cdd94 final stage: t5+(t7+t6), not t26
    out2[64] = (t[7] + t[5]);
    out1[192] = ((t[7] + t[6]) + t[4]);
    out2[192] = t[7];
    out1[32] = (((t[13] + (t[15] + t[14])) + t[9]));
    out2[32] = (t[9] + (t[13] + t[15]));
    out1[96] = ((t[11] + t[10]) + (t[13] + (t[15] + t[14])));
    out2[96] = ((t[13] + t[15]) + t[11]);
    out1[160] = ((t[11] + t[10]) + ((t[15] + t[14]) + t[12]));
    out2[160] = (t[11] + t[15]);
    out1[224] = (((t[15] + t[14]) + t[12]) + t[8]);
    out2[224] = t[15];
    out1[16] = ((((t[29] + (t[31] + t[30])) + t[25]) + t[17]));
    out2[16] = (t[17] + (t[25] + (t[29] + t[31])));
    out1[80] = ((((t[27] + t[26]) + (t[29] + (t[31] + t[30]))) +
                 (t[21] + (t[23] + t[22]))));
    out2[80] = ((t[21] + t[23]) + ((t[29] + t[31]) + t[27]));
    out1[48] = (((t[21] + (t[23] + t[22])) +
                 ((t[29] + (t[31] + t[30])) + t[25])));
    out2[48] = ((t[25] + (t[29] + t[31])) + (t[21] + t[23]));
    out1[112] = (((t[19] + t[18]) + ((t[27] + t[26]) + (t[29] + (t[31] + t[30])))));
    out2[112] = (((t[29] + t[31]) + t[27]) + t[19]);
    out1[144] = ((((t[27] + t[26]) + ((t[31] + t[30]) + t[28])) + (t[19] + t[18])));
    out2[144] = (t[19] + (t[27] + t[31]));
    out1[176] = ((((t[23] + t[22]) + t[20]) +
                  ((t[27] + t[26]) + ((t[31] + t[30]) + t[28]))));
    out2[176] = ((t[27] + t[31]) + t[23]);
    out1[208] = (((((t[31] + t[30]) + t[28]) + t[24]) + ((t[23] + t[22]) + t[20])));
    out2[208] = (t[23] + t[31]);
    out1[240] = (t[16] + (((t[31] + t[30]) + t[28]) + t[24]));
    out2[240] = t[31];
}

// pnts storage (data symbol in the original; prepare_decode_tables fills it)
static double pnts_storage[5][16];
extern "C" { double* INT123_pnts[5] = {pnts_storage[0], pnts_storage[1],
                                     pnts_storage[2], pnts_storage[3],
                                     pnts_storage[4]}; }

// ================= tabinit.c =================

extern "C" void INT123_prepare_decode_tables(void) {
    // TERAMATI: exact bit patterns. pnts[0] from rodata 0x71a670, the
    // rest from mov/movk immediates.
    static const uint64_t kPnts0[16] = {
        0x3fe004f09436640eULL, 0x3fe02cd16f3ace41ULL, 0x3fe07e8b5b5db921ULL,
        0x3fe0fe4d0830706dULL, 0x3fe1b306f118428cULL, 0x3fe2a7673c047c11ULL,
        0x3fe3eb8dc44206e3ULL, 0x3fe59807a9b3c084ULL, 0x3fe7d33dbad48055ULL,
        0x3feadbf3c99f0119ULL, 0x3fef1f476cd7dae5ULL, 0x3ff2b606a5cbb0c5ULL,
        0x3ff7bf23658f321aULL, 0x40007655e3e0a354ULL, 0x400b42c833d72df0ULL,
        0x40246148bea939ecULL,
    };
    static const uint64_t kPnts1[8] = {
        0x3fe013d19c61d971ULL, 0x3fe0b84f03ebe15eULL, 0x3fe22467d1065a74ULL,
        0x3fe4b2c398bbe3c6ULL, 0x3fe938900b7d4210ULL, 0x3ff0f8892a4eced7ULL,
        0x3ffb8f24b0406142ULL, 0x4014679380e538d4ULL,
    };
    static const uint64_t kPnts2[4] = {
        0x3fe0503ed17cba53ULL, 0x3fe33e37a1e0173eULL,
        0x3feccc9aefb18d57ULL, 0x400480d9d073b426ULL,
    };
    static const uint64_t kPnts3[2] = {
        0x3fe1517a7bdb3895ULL, 0x3ff4e7ae9144f0fbULL,
    };
    for (int i = 0; i < 16; i++) INT123_pnts[0][i] = bits_from_u64(kPnts0[i]);
    for (int i = 0; i < 8; i++) INT123_pnts[1][i] = bits_from_u64(kPnts1[i]);
    for (int i = 0; i < 4; i++) INT123_pnts[2][i] = bits_from_u64(kPnts2[i]);
    for (int i = 0; i < 2; i++) INT123_pnts[3][i] = bits_from_u64(kPnts3[i]);
    INT123_pnts[4][0] = bits_from_u64(0x3fe6a09e667f3bccULL);
}

extern "C" int INT123_make_conv16to8_table(Mpg123Handle* fr) {
    int encoding = fr->af_encoding;
    if (fr->conv16to8_buf == nullptr) {
        fr->conv16to8_buf = static_cast<unsigned char*>(std::malloc(0x2000));
        if (fr->conv16to8_buf == nullptr) {
            fr->err = 4;
            if ((fr->p_flags & 0x20) == 0) {
                std::fprintf(stderr,
                             "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/"
                             "src/libmpg123/tabinit.c:%i] error: Can't "
                             "allocate 16 to 8 converter table!\n",
                             253);
            }
            return -1;
        }
        fr->conv16to8 = fr->conv16to8_buf + 0x1000;
    }
    unsigned char* conv = fr->conv16to8;
    if (encoding == 1) {
        // Unsigned 8-bit. TERAMATI formula.
        for (int i = -4096; i < 4096; i++) {
            conv[i] = static_cast<unsigned char>(
                (unsigned(i) >> 5) + 0x80);
        }
    } else if (encoding == 130) {
        // Signed 8-bit. TERAMATI.
        for (int i = -4096; i < 4096; i++) {
            conv[i] = static_cast<unsigned char>(unsigned(i) >> 5);
        }
    } else if (encoding == 4) {
        // Mu-law-ish curve. TERAMATI constants and formula:
        //   v = 255 - int(log(|i|*255*8/32768 + 1) * 22.902783774112294)
        // with sign folded into the high bit; 0 is stored as 2.
        for (int i = -4096; i < 4096; i++) {
            double x = double(i) * 255.0 * 8.0;
            x = (i < 0) ? -(x * 3.0517578125e-05) : (x * 3.0517578125e-05);
            x += 1.0;
            int v = ((i >> 31) & ~0x7f) + 0xff -
                    int(std::log(x) * 22.902783774112294);
            if (unsigned(v) >= 0x100u && (fr->p_flags & 0x20) == 0) {
                std::fprintf(stderr,
                             "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/"
                             "src/libmpg123/tabinit.c:%i] error: "
                             "Converror %d %d\n",
                             269, i, v);
            }
            conv[i] = static_cast<unsigned char>(v == 0 ? 2 : v);
        }
    } else {
        for (int i = -4096; i < 4096; i++) conv[i] = 0;
    }
    return 0;
}

namespace {
// Decoder window table (int64[257] at rodata 0x71b400). TERAMATI values.
const long long kDecwinTable[257] = {
    0, -1, -1, -1, -1, -1, -1, -2, -2, -2,
    -2, -3, -3, -4, -4, -5, -5, -6, -7, -7,
    -8, -9, -10, -11, -13, -14, -16, -17, -19, -21,
    -24, -26, -29, -31, -35, -38, -41, -45, -49, -53,
    -58, -63, -68, -73, -79, -85, -91, -97, -104, -111,
    -117, -125, -132, -139, -147, -154, -161, -169, -176, -183,
    -190, -196, -202, -208, -213, -218, -222, -225, -227, -228,
    -228, -227, -224, -221, -215, -208, -200, -189, -177, -163,
    -146, -127, -106, -83, -57, -29, 2, 36, 72, 111,
    153, 197, 244, 294, 347, 401, 459, 519, 581, 645,
    711, 779, 848, 919, 991, 1064, 1137, 1210, 1283, 1356,
    1428, 1498, 1567, 1634, 1698, 1759, 1817, 1870, 1919, 1962,
    2001, 2032, 2057, 2075, 2085, 2087, 2080, 2063, 2037, 2000,
    1952, 1893, 1822, 1739, 1644, 1535, 1414, 1280, 1131, 970,
    794, 605, 402, 185, -45, -288, -545, -814, -1095, -1388,
    -1692, -2006, -2330, -2663, -3004, -3351, -3705, -4063, -4425, -4788,
    -5153, -5517, -5879, -6237, -6589, -6935, -7271, -7597, -7910, -8209,
    -8491, -8755, -8998, -9219, -9416, -9585, -9727, -9838, -9916, -9959,
    -9966, -9935, -9863, -9750, -9592, -9389, -9139, -8840, -8492, -8092,
    -7640, -7134, -6574, -5959, -5288, -4561, -3776, -2935, -2037, -1082,
    -70, 998, 2122, 3300, 4533, 5818, 7154, 8540, 9975, 11455,
    12980, 14548, 16155, 17799, 19478, 21189, 22929, 24694, 26482, 28289,
    30112, 31947, 33791, 35640, 37489, 39336, 41176, 43006, 44821, 46617,
    48390, 50137, 51853, 53534, 55178, 56778, 58333, 59838, 61289, 62684,
    64019, 65290, 66494, 67629, 68692, 69679, 70590, 71420, 72169, 72835,
    73415, 73908, 74313, 74630, 74856, 74992, 75038,
};
} // namespace

extern "C" void INT123_make_decode_tables(Mpg123Handle* fr) {
    // TERAMATI: scale source switches on the sign of maxoutburst.
    double scale = (fr->maxoutburst < 0.0 ? fr->p_outscale : fr->maxoutburst) *
                   -0.5;
    int index = 0;
    // First pass: table[0..255] in order.
    for (int i = 0; i < 256; i++) {
        if (index <= 0x20f) {
            double v = scale * double(kDecwinTable[i]);
            fr->decwin[index] = v;
            fr->decwin[index + 16] = v;
        }
        if (i % 32 == 31) index -= 0x3ff;
        if (i % 64 == 63) scale = -scale;
        index += 32;
    }
    // Second pass: table[256..1] in reverse. TERAMATI.
    for (int i = 256; i < 512; i++) {
        if (index <= 0x20f) {
            double v = scale * double(kDecwinTable[512 - i]);
            fr->decwin[index] = v;
            fr->decwin[index + 16] = v;
        }
        if (i % 32 == 31) index -= 0x3ff;
        if (i % 64 == 63) scale = -scale;
        index += 32;
    }
}

// ================= synth_8bit.h wrappers =================
//
// All three swap fr->buffer.data to a stack int16 buffer, zero
// buffer.fill, call the 1to1 synth, restore buffer.data, then convert
// through conv16to8 with (sample >> 3) indexing. TERAMATI.

extern "C" void INT123_synth_1to1_8bit_wrap(double* band, int channel,
                                            Mpg123Handle* fr, int outmode) {
    int16_t tmp[64];
    unsigned char* old_data = fr->buffer_data;
    int64_t old_fill = fr->buffer_fill;
    fr->buffer_data = reinterpret_cast<unsigned char*>(tmp);
    fr->buffer_fill = 0;
    fr->synth_1to1(band, channel, fr, 0);
    fr->buffer_data = old_data;
    // TERAMATI: reads tmp[channel + 0,2,4,...] and writes 32 bytes at
    // old_data + old_fill + channel, stepping the destination by 2.
    for (int i = 0; i < 64; i += 2) {
        old_data[old_fill + channel + i] =
            fr->conv16to8[tmp[channel + i] >> 3];
    }
    // TERAMATI quirk: fill only advances when outmode != 0.
    fr->buffer_fill = old_fill + (outmode != 0 ? 64 : 0);
}

extern "C" void INT123_synth_1to1_8bit_wrap_mono(double* band,
                                                 Mpg123Handle* fr) {
    int16_t tmp[64];
    unsigned char* old_data = fr->buffer_data;
    int64_t old_fill = fr->buffer_fill;
    fr->buffer_data = reinterpret_cast<unsigned char*>(tmp);
    fr->buffer_fill = 0;
    fr->synth_1to1(band, 0, fr, 0);
    fr->buffer_data = old_data;
    for (int i = 0; i < 32; i++) {
        old_data[old_fill + i] = fr->conv16to8[tmp[2 * i] >> 3];
    }
    // TERAMATI: 32-bit wrap then sign-extend.
    fr->buffer_fill = int32_t(old_fill) + 32;
}

extern "C" void INT123_synth_1to1_8bit_wrap_m2s(double* band,
                                                Mpg123Handle* fr) {
    int16_t tmp[64];
    unsigned char* old_data = fr->buffer_data;
    int64_t old_fill = fr->buffer_fill;
    fr->buffer_data = reinterpret_cast<unsigned char*>(tmp);
    fr->buffer_fill = 0;
    fr->synth_1to1(band, 0, fr, 0);
    fr->buffer_data = old_data;
    for (int i = 0; i < 32; i++) {
        unsigned char v = fr->conv16to8[tmp[2 * i] >> 3];
        old_data[old_fill + 2 * i] = v;
        old_data[old_fill + 2 * i + 1] = v;
    }
    fr->buffer_fill = int32_t(old_fill) + 64;
}


// ================= layer1.c =================

extern "C" int INT123_do_layer1(Mpg123Handle* fr) {
    // Batch54: muls[ba+1], bukan muls[ba]. kScale[m] di
    // init_layer12_table = 2/(2^m-1) untuk m>=2, yaitu
    // faktor requantisasi sample ba=m-1 bit alokasi
    // (sample ba+1 bit); baris 1/2 = -/+2/3 grouped
    // layer2. TERAMATI batch53 fraction0 head orig
    // -1.079932,-1.714286 vs rev -2.519842,-4 (rasio
    // 3/7 = kScale[3]/kScale[2]). Layer2 muls[bits]
    // tetap: bits adalah jumlah bit sample.
    double (*fraction)[32] = fr->layer1_fraction;
    int single = fr->single;
    // Batch60: jsbound DISIMPAN ke handle. TERAMATI
    // disasm INT123_do_layer1 0x2d47a4-0x2d47c0:
    // x11=fr+0x9414, str w8,[x11] (w8=mode_ext*4+4
    // bila mode==1, selain itu 32). Batch46 lokal
    // salah baca: mh-pre orig 0 itu handle baru
    // (dinolkan batch47 L23), bukan sesudah layer1.
    // Batch59 do_layer1 mh orig jsbound=32 rev 0.
    const int jsbound = (fr->mode == 1) ? (fr->mode_ext << 2) + 4 : 32;
    fr->jsbound = jsbound;
    // TERAMATI: single==3 with stereo==1 collapses to single==0.
    if (single == 3 && fr->stereo == 1) single = 0;

    int balloc[32][2] = {};
    int scale[32][2] = {};
    if (fr->stereo == 2) {
        for (int i = 0; i < jsbound; i++) {
            balloc[i][0] = int(getbits(fr, 4));
            balloc[i][1] = int(getbits(fr, 4));
        }
        for (int i = jsbound; i < 32; i++) {
            balloc[i][0] = balloc[i][1] = int(getbits(fr, 4));
        }
    } else {
        for (int i = 0; i < 32; i++) balloc[i][0] = int(getbits(fr, 4));
    }
    // Scale factors, only where balloc is non-zero (bit order TERAMATI).
    if (fr->stereo == 2) {
        for (int i = 0; i < jsbound; i++) {
            if (balloc[i][0]) scale[i][0] = int(getbits(fr, 6));
            if (balloc[i][1]) scale[i][1] = int(getbits(fr, 6));
        }
        for (int i = jsbound; i < 32; i++) {
            if (balloc[i][0]) {
                scale[i][0] = int(getbits(fr, 6));
                scale[i][1] = int(getbits(fr, 6));
            }
        }
    } else {
        for (int i = 0; i < 32; i++) {
            if (balloc[i][0]) scale[i][0] = int(getbits(fr, 6));
        }
    }

    int total = 0;
    for (int iter = 0; iter < 12; iter++) {
        if (fr->stereo == 2) {
            for (int i = 0; i < jsbound; i++) {
                for (int ch = 0; ch < 2; ch++) {
                    int ba = balloc[i][ch];
                    if (ba) {
                        int sample = int(getbits(fr, ba + 1));
                        fraction[ch][i] =
                            double((-(1 << ba)) + sample + 1) *
                            fr->muls[ba + 1][scale[i][ch]];
                    } else {
                        fraction[ch][i] = 0.0;
                    }
                }
            }
            for (int i = jsbound; i < 32; i++) {
                int ba = balloc[i][0];
                if (ba) {
                    int sample = int(getbits(fr, ba + 1));
                    double value = double((-(1 << ba)) + sample + 1);
                    fraction[0][i] = value * fr->muls[ba + 1][scale[i][0]];
                    fraction[1][i] = value * fr->muls[ba + 1][scale[i][1]];
                } else {
                    fraction[0][i] = 0.0;
                    fraction[1][i] = 0.0;
                }
            }
        } else {
            for (int i = 0; i < 32; i++) {
                int ba = balloc[i][0];
                if (ba) {
                    int sample = int(getbits(fr, ba + 1));
                    fraction[0][i] = double((-(1 << ba)) + sample + 1) *
                                     fr->muls[ba + 1][scale[i][0]];
                } else {
                    fraction[0][i] = 0.0;
                }
            }
        }
        for (int ch = 0; ch < fr->stereo; ch++) {
            for (int i = fr->down_sample_sblimit; i <= 31; i++) {
                fraction[ch][i] = 0.0;
            }
        }
        if (single == -1) {
            total += fr->synth_stereo(fraction[0], fraction[1], fr);
        } else {
            total += fr->synth_mono(fraction[single], fr);
        }
    }
    return total;
}

// ================= layer2.c =================

namespace {

// Grouped-quantization tables, built by INT123_init_layer12. Sizes and
// BSS placement TERAMATI (grp_3tab int[96], grp_5tab int[384],
// grp_9tab int[3072]); only the first 27/125/729 entries x3 are filled.
int grp_3tab[96];
int grp_5tab[384];
int grp_9tab[3072];

// Allocation tables from rodata (l2tables.h). TERAMATI values.
const AlTable kAlloc0[288] = {
    {4,0}, {5,3}, {3,-3}, {4,-7}, {5,-15}, {6,-31}, {7,-63}, {8,-127},
    {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {14,-8191}, {15,-16383}, {16,-32767},
    {4,0}, {5,3}, {3,-3}, {4,-7}, {5,-15}, {6,-31}, {7,-63}, {8,-127},
    {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {14,-8191}, {15,-16383}, {16,-32767},
    {4,0}, {5,3}, {3,-3}, {4,-7}, {5,-15}, {6,-31}, {7,-63}, {8,-127},
    {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {14,-8191}, {15,-16383}, {16,-32767},
    {4,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {6,-31},
    {7,-63}, {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {16,-32767},
    {4,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {6,-31},
    {7,-63}, {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {16,-32767},
    {4,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {6,-31},
    {7,-63}, {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {16,-32767},
    {4,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {6,-31},
    {7,-63}, {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {16,-32767},
    {4,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {6,-31},
    {7,-63}, {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {16,-32767},
    {4,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {6,-31},
    {7,-63}, {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {16,-32767},
    {4,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {6,-31},
    {7,-63}, {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {16,-32767},
    {4,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {6,-31},
    {7,-63}, {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {2,0}, {5,3}, {7,5}, {16,-32767}, {2,0}, {5,3}, {7,5}, {16,-32767},
    {2,0}, {5,3}, {7,5}, {16,-32767}, {2,0}, {5,3}, {7,5}, {16,-32767},
};
const AlTable kAlloc1[300] = {
    {4,0}, {5,3}, {3,-3}, {4,-7}, {5,-15}, {6,-31}, {7,-63}, {8,-127},
    {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {14,-8191}, {15,-16383}, {16,-32767},
    {4,0}, {5,3}, {3,-3}, {4,-7}, {5,-15}, {6,-31}, {7,-63}, {8,-127},
    {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {14,-8191}, {15,-16383}, {16,-32767},
    {4,0}, {5,3}, {3,-3}, {4,-7}, {5,-15}, {6,-31}, {7,-63}, {8,-127},
    {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {14,-8191}, {15,-16383}, {16,-32767},
    {4,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {6,-31},
    {7,-63}, {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {16,-32767},
    {4,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {6,-31},
    {7,-63}, {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {16,-32767},
    {4,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {6,-31},
    {7,-63}, {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {16,-32767},
    {4,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {6,-31},
    {7,-63}, {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {16,-32767},
    {4,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {6,-31},
    {7,-63}, {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {16,-32767},
    {4,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {6,-31},
    {7,-63}, {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {16,-32767},
    {4,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {6,-31},
    {7,-63}, {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {16,-32767},
    {4,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {6,-31},
    {7,-63}, {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {3,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {16,-32767},
    {2,0}, {5,3}, {7,5}, {16,-32767}, {2,0}, {5,3}, {7,5}, {16,-32767},
    {2,0}, {5,3}, {7,5}, {16,-32767}, {2,0}, {5,3}, {7,5}, {16,-32767},
    {2,0}, {5,3}, {7,5}, {16,-32767}, {2,0}, {5,3}, {7,5}, {16,-32767},
    {2,0}, {5,3}, {7,5}, {16,-32767},
};
const AlTable kAlloc2[80] = {
    {4,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {14,-8191}, {15,-16383},
    {4,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {14,-8191}, {15,-16383},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
};
const AlTable kAlloc3[112] = {
    {4,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {14,-8191}, {15,-16383},
    {4,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {14,-8191}, {15,-16383},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
};
const AlTable kAlloc4[196] = {
    {4,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {6,-31},
    {7,-63}, {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {14,-8191},
    {4,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {6,-31},
    {7,-63}, {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {14,-8191},
    {4,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {6,-31},
    {7,-63}, {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {14,-8191},
    {4,0}, {5,3}, {7,5}, {3,-3}, {10,9}, {4,-7}, {5,-15}, {6,-31},
    {7,-63}, {8,-127}, {9,-255}, {10,-511}, {11,-1023}, {12,-2047}, {13,-4095}, {14,-8191},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {3,0}, {5,3}, {7,5}, {10,9}, {4,-7}, {5,-15}, {6,-31}, {7,-63},
    {2,0}, {5,3}, {7,5}, {10,9}, {2,0}, {5,3}, {7,5}, {10,9},
    {2,0}, {5,3}, {7,5}, {10,9}, {2,0}, {5,3}, {7,5}, {10,9},
    {2,0}, {5,3}, {7,5}, {10,9}, {2,0}, {5,3}, {7,5}, {10,9},
    {2,0}, {5,3}, {7,5}, {10,9}, {2,0}, {5,3}, {7,5}, {10,9},
    {2,0}, {5,3}, {7,5}, {10,9}, {2,0}, {5,3}, {7,5}, {10,9},
    {2,0}, {5,3}, {7,5}, {10,9}, {2,0}, {5,3}, {7,5}, {10,9},
    {2,0}, {5,3}, {7,5}, {10,9}, {2,0}, {5,3}, {7,5}, {10,9},
    {2,0}, {5,3}, {7,5}, {10,9}, {2,0}, {5,3}, {7,5}, {10,9},
    {2,0}, {5,3}, {7,5}, {10,9}, {2,0}, {5,3}, {7,5}, {10,9},
    {2,0}, {5,3}, {7,5}, {10,9},
};

const AlTable* const kAllocTables[5] = {kAlloc0, kAlloc1, kAlloc2, kAlloc3,
                                        kAlloc4};
const int kSblims[5] = {27, 30, 8, 12, 30};
// translate[3][2][16] at rodata 0x71bc08. TERAMATI.
const int kTranslate[3][2][16] = {
    {{0, 2, 2, 2, 2, 2, 2, 0, 0, 0, 1, 1, 1, 1, 1, 0},
     {0, 2, 2, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0}},
    {{0, 2, 2, 2, 2, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0},
     {0, 2, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}},
    {{0, 3, 3, 3, 3, 3, 3, 0, 0, 0, 1, 1, 1, 1, 1, 0},
     {0, 3, 3, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0}},
};

// II_select_table (inlined). TERAMATI.
void ii_select_table(Mpg123Handle* fr) {
    int table;
    if (fr->sampling_frequency > 2) {
        table = 4;
    } else {
        table = kTranslate[fr->sampling_frequency][2 - fr->stereo]
                          [fr->bitrate_index];
    }
    fr->alloc = kAllocTables[table];
    fr->II_sblimit = kSblims[table];
}

} // namespace

extern "C" void INT123_init_layer12(void) {
    // TERAMATI digit order: entry c*3+g holds the muls row for digit g
    // of c in base N (least significant digit first).
    static const int kGrp3Rows[3] = {1, 0, 2};
    static const int kGrp5Rows[5] = {17, 18, 0, 19, 20};
    static const int kGrp9Rows[9] = {21, 1, 22, 23, 0, 24, 25, 2, 26};
    for (int c = 0; c < 27; c++) {
        grp_3tab[c * 3 + 0] = kGrp3Rows[c % 3];
        grp_3tab[c * 3 + 1] = kGrp3Rows[(c / 3) % 3];
        grp_3tab[c * 3 + 2] = kGrp3Rows[c / 9];
    }
    for (int c = 0; c < 125; c++) {
        grp_5tab[c * 3 + 0] = kGrp5Rows[c % 5];
        grp_5tab[c * 3 + 1] = kGrp5Rows[(c / 5) % 5];
        grp_5tab[c * 3 + 2] = kGrp5Rows[c / 25];
    }
    for (int c = 0; c < 729; c++) {
        grp_9tab[c * 3 + 0] = kGrp9Rows[c % 9];
        grp_9tab[c * 3 + 1] = kGrp9Rows[(c / 9) % 9];
        grp_9tab[c * 3 + 2] = kGrp9Rows[c / 81];
    }
}

extern "C" void INT123_init_layer12_stuff(
    Mpg123Handle* fr, double* (*init_table)(Mpg123Handle*, double*, int)) {
    for (int k = 0; k < 27; k++) {
        double* table = init_table(fr, fr->muls[k], k);
        *table = 0.0; // TERAMATI: writes 8 zero bytes at returned ptr.
    }
}

extern "C" double* INT123_init_layer12_table(Mpg123Handle* fr, double* table,
                                             int m) {
    (void)fr;
    // Scale factors per muls row, rodata 0x71ad80. TERAMATI.
    static const double kScale[27] = {
        0.0, -0.6666666666666666, 0.6666666666666666, 0.2857142857142857,
        0.13333333333333333, 0.06451612903225806, 0.031746031746031744,
        0.015748031496062992, 0.00784313725490196, 0.003913894324853229,
        0.0019550342130987292, 0.0009770395701025891, 0.0004884004884004884,
        0.00024417043096081065, 0.00012207776353537203, 6.103701895199438e-05,
        3.0518043793392844e-05, -0.8, -0.4, 0.4, 0.8, -0.8888888888888888,
        -0.4444444444444444, -0.2222222222222222, 0.2222222222222222,
        0.4444444444444444, 0.8888888888888888,
    };
    double scale = kScale[m];
    // TERAMATI: table[i] = scale * exp2((3-i)/3) for i in [0,62),
    // table[62] = scale * 1.201554345984337e-06, returns table+63.
    for (int i = 0; i < 62; i++) {
        table[i] = scale * std::exp2(double(3 - i) / 3.0);
    }
    table[62] = scale * bits_from_u64(0x3eb428a2f98d7286ULL);
    return table + 63;
}

extern "C" int INT123_do_layer2(Mpg123Handle* fr) {
    double (*fraction)[4][32] = fr->layer2_fraction;
    int single = fr->single;

    ii_select_table(fr);
    fr->jsbound = (fr->mode == 1) ? (fr->mode_ext << 2) + 4 : fr->II_sblimit;
    if (fr->jsbound > fr->II_sblimit) {
        // TERAMATI: fwrite to stderr, then clamp.
        std::fwrite("Truncating stereo boundary to sideband limit.\n", 1, 46,
                    stderr);
        fr->jsbound = fr->II_sblimit;
    }
    if (single == 3 && fr->stereo == 1) single = 0;

    const int stereo = fr->stereo;
    const int sblimit = fr->II_sblimit;
    const int jsbound = fr->jsbound;
    const AlTable* alloc = fr->alloc;

    // II_step_one (inlined): bit allocation, scfsi, scale factors.
    // scale[] is compacted: 3 entries per non-zero balloc, in order.
    int bit_alloc[64] = {};
    int scale[192] = {};
    {
        const AlTable* a = alloc;
        if (stereo == 2) {
            for (int i = 0; i < jsbound; i++) {
                int bits = a[0].bits;
                bit_alloc[2 * i] = int(getbits(fr, bits));
                bit_alloc[2 * i + 1] = int(getbits(fr, bits));
                a += 1 << bits;
            }
            for (int i = jsbound; i < sblimit; i++) {
                int bits = a[0].bits;
                bit_alloc[2 * i] = bit_alloc[2 * i + 1] =
                    int(getbits(fr, bits));
                a += 1 << bits;
            }
        } else {
            for (int i = 0; i < sblimit; i++) {
                int bits = a[0].bits;
                bit_alloc[i] = int(getbits(fr, bits));
                a += 1 << bits;
            }
        }
    }
    const int entries = sblimit << (stereo - 1);
    int scfsi[64] = {};
    {
        int* out = scfsi;
        for (int i = 0; i < entries; i++) {
            if (bit_alloc[i]) *out++ = int(getbits_fast(fr, 2));
        }
    }
    {
        int* sc = scale;
        const int* sf = scfsi;
        for (int i = 0; i < entries; i++) {
            if (!bit_alloc[i]) continue;
            int v0 = int(getbits_fast(fr, 6));
            switch (*sf++) {
                case 0: {
                    int v1 = int(getbits_fast(fr, 6));
                    int v2 = int(getbits_fast(fr, 6));
                    sc[0] = v0; sc[1] = v1; sc[2] = v2;
                    break;
                }
                case 1: { // TERAMATI: {a, a, b}
                    int v1 = int(getbits_fast(fr, 6));
                    sc[0] = v0; sc[1] = v0; sc[2] = v1;
                    break;
                }
                case 2: // TERAMATI: {a, a, a}
                    sc[0] = v0; sc[1] = v0; sc[2] = v0;
                    break;
                default: { // case 3, TERAMATI: {a, b, b}
                    int v1 = int(getbits_fast(fr, 6));
                    sc[0] = v0; sc[1] = v1; sc[2] = v1;
                    break;
                }
            }
            sc += 3;
        }
    }

    // II_step_two (inlined) + synth, 12 iterations.
    const int* grp_tables[10] = {nullptr, nullptr, nullptr, grp_3tab, nullptr,
                                 grp_5tab, nullptr, nullptr, nullptr, grp_9tab};
    int total = 0;
    for (int iter = 0; iter < 12; iter++) {
        const int scale_idx = iter >> 2;
        const AlTable* a = alloc;
        const int* sc = scale;
        // Joint-stereo region: per subband, per channel.
        for (int i = 0; i < jsbound; i++) {
            for (int ch = 0; ch < stereo; ch++) {
                int ba = bit_alloc[stereo == 2 ? 2 * i + ch : i];
                if (ba) {
                    const AlTable* entry = a + ba;
                    int bits = entry->bits;
                    int d = entry->d;
                    int sf = sc[scale_idx];
                    if (d >= 0) {
                        unsigned code = getbits(fr, bits);
                        const int* grp = grp_tables[d] + code * 3;
                        for (int g = 0; g < 3; g++) {
                            fraction[ch][g][i] = fr->muls[grp[g]][sf];
                        }
                    } else {
                        double mul = fr->muls[bits][sf];
                        for (int g = 0; g < 3; g++) {
                            fraction[ch][g][i] =
                                double(int(getbits(fr, bits)) + d) * mul;
                        }
                    }
                    sc += 3;
                } else {
                    fraction[ch][0][i] = 0.0;
                    fraction[ch][1][i] = 0.0;
                    fraction[ch][2][i] = 0.0;
                }
            }
            a += 1 << a[0].bits;
        }
        // Remaining subbands: one sample, both channels. TERAMATI:
        // balloc is read from the odd slot bit_alloc[2*i+1].
        for (int i = jsbound; i < sblimit; i++) {
            int ba = bit_alloc[2 * i + 1];
            if (ba) {
                const AlTable* entry = a + ba;
                int bits = entry->bits;
                int d = entry->d;
                if (d >= 0) {
                    unsigned code = getbits(fr, bits);
                    const int* grp = grp_tables[d] + code * 3;
                    for (int g = 0; g < 3; g++) {
                        fraction[0][g][i] = fr->muls[grp[g]][sc[scale_idx]];
                        fraction[1][g][i] =
                            fr->muls[grp[g]][sc[3 + scale_idx]];
                    }
                } else {
                    double mul0 = fr->muls[bits][sc[scale_idx]];
                    double mul1 = fr->muls[bits][sc[3 + scale_idx]];
                    for (int g = 0; g < 3; g++) {
                        double value = double(int(getbits(fr, bits)) + d);
                        fraction[0][g][i] = value * mul0;
                        fraction[1][g][i] = value * mul1;
                    }
                }
                sc += 6;
            } else {
                for (int ch = 0; ch < 2; ch++) {
                    fraction[ch][0][i] = 0.0;
                    fraction[ch][1][i] = 0.0;
                    fraction[ch][2][i] = 0.0;
                }
            }
            a += 1 << a[0].bits;
        }
        int zero_from = fr->down_sample_sblimit < sblimit
                            ? fr->down_sample_sblimit
                            : sblimit;
        for (int ch = 0; ch < stereo; ch++) {
            for (int g = 0; g < 3; g++) {
                for (int i = zero_from; i < 32; i++) fraction[ch][g][i] = 0.0;
            }
        }
        for (int g = 0; g < 3; g++) {
            if (single == -1) {
                total += fr->synth_stereo(fraction[0][g], fraction[1][g], fr);
            } else {
                total += fr->synth_mono(fraction[single][g], fr);
            }
        }
    }
    return total;
}
