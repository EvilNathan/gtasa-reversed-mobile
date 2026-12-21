// L25_mpg123 implementation. See header for provenance, build
// configuration and the layout shortcut. Logic adapted from mpg123
// 1.13.3 (LGPL 2.1) after checking constants/tables/calls/quirks
// against the arm64 disassembly of libGTASA.so (ab39a4ce...).
// Error messages reproduce the binary's strings (TERAMATI), including
// the "[C:/Projects/OSWrapper\MPG123/...:%i] error: " prefix form;
// line numbers are INFERENSI (upstream line of the same message).
#include "L25MpgParse.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <strings.h> // strcasecmp (PLT target TERAMATI)
#include <limits>

using namespace l25mpg;

static_assert(sizeof(mpg123_string) == 24, "mpg123_string size");
static_assert(offsetof(mpg123_string, p) == 0, "p offset");
static_assert(offsetof(mpg123_string, size) == 8, "size offset");
static_assert(offsetof(mpg123_string, fill) == 16, "fill offset");

namespace {

#define NOQUIET(fr) (!((fr)->p.flags & MPG123_QUIET))
#define VERBOSE(fr) (NOQUIET(fr) && (fr)->p.verbose)
#define VERBOSE2(fr) (NOQUIET(fr) && (fr)->p.verbose > 1)
#define VERBOSE3(fr) (NOQUIET(fr) && (fr)->p.verbose > 2)

// tabsel_123[lsf][lay-1][bitrate_index], read back from .rodata
// (TERAMATI, all 96 entries match upstream).
const int tabsel_123[2][3][16] = {
    {{0, 32, 64, 96, 128, 160, 192, 224, 256, 288, 320, 352, 384, 416, 448, 0},
     {0, 32, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 384, 0},
     {0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 0}},
    {{0, 32, 48, 56, 64, 80, 96, 112, 128, 144, 160, 176, 192, 224, 256, 0},
     {0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 0},
     {0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 0}}};
// freqs[sampling_frequency] (TERAMATI from .rodata)
const long freqs[9] = {44100, 48000, 32000, 22050, 24000, 16000, 11025, 12000, 8000};

constexpr unsigned long HDRCMPMASK = 0xfffe0c00UL;
constexpr unsigned long HDRSAMPMASK = 0x180c00UL;

bool head_check(unsigned long head) {
    if (((head & 0xffe00000UL) != 0xffe00000UL) || !((head >> 17) & 3) ||
        (((head >> 12) & 0xf) == 0xf) || (((head >> 10) & 0x3) == 0x3))
        return false;
    return true;
}
bool free_format_header(unsigned long head) {
    return ((head & 0xffe00000UL) == 0xffe00000UL) && ((head >> 17) & 3) &&
           (((head >> 12) & 0xf) == 0x0) && (((head >> 10) & 0x3) != 0x3);
}
int header_mono(unsigned long newhead) {
    return ((newhead >> 6) & 0x3) == 3 /*MPG_MD_MONO*/ ? 1 : 0;
}

// getbits family (inlined in the binary, TERAMATI from call absence)
inline unsigned int getbits(mpg123_handle* fr, int nob) {
    unsigned long rval = fr->wordpointer[0];
    rval <<= 8; rval |= fr->wordpointer[1];
    rval <<= 8; rval |= fr->wordpointer[2];
    rval <<= fr->bitindex;
    rval &= 0xffffffUL;
    fr->bitindex += nob;
    rval >>= (24 - nob);
    fr->wordpointer += (fr->bitindex >> 3);
    fr->bitindex &= 7;
    return (unsigned int)rval;
}
inline unsigned long getbits_fast(mpg123_handle* fr, int nob) {
    fr->ultmp = (unsigned char)(fr->wordpointer[0] << fr->bitindex);
    fr->ultmp |= ((unsigned long)fr->wordpointer[1] << fr->bitindex) >> 8;
    fr->ultmp <<= nob; fr->ultmp >>= 8;
    fr->bitindex += nob;
    fr->wordpointer += (fr->bitindex >> 3);
    fr->bitindex &= 7;
    return fr->ultmp;
}
inline unsigned int get1bit(mpg123_handle* fr) {
    fr->uctmp = (unsigned char)(*fr->wordpointer << fr->bitindex);
    fr->bitindex++;
    fr->wordpointer += (fr->bitindex >> 3);
    fr->bitindex &= 7;
    return fr->uctmp >> 7;
}
inline void backbits(mpg123_handle* fr, int nob) {
    fr->bitindex -= nob;
    fr->wordpointer += (fr->bitindex >> 3);
    fr->bitindex &= 0x7;
}
inline void skipbits(mpg123_handle* fr, int nob) { (void)getbits(fr, nob); }
inline int getbitoffset(mpg123_handle* fr) { return (-fr->bitindex) & 0x7; }
inline unsigned char getbyte(mpg123_handle* fr) { return *fr->wordpointer++; }

void* safe_realloc(void* ptr, std::size_t size) {
    // Inlined in the binary (malloc/realloc PLT pair, TERAMATI).
    if (ptr == nullptr) return std::malloc(size);
    return std::realloc(ptr, size);
}

} // namespace

// ================= stringbuf.c =================

extern "C" void mpg123_init_string(mpg123_string* sb) {
    sb->p = nullptr;
    sb->size = 0;
    sb->fill = 0;
}

extern "C" void mpg123_free_string(mpg123_string* sb) {
    if (sb->p != nullptr) std::free(sb->p);
    mpg123_init_string(sb); // inlined in binary (TERAMATI)
}

extern "C" int mpg123_resize_string(mpg123_string* sb, std::size_t newsize) {
    if (newsize == 0) {
        if (sb->size && sb->p != nullptr) std::free(sb->p);
        mpg123_init_string(sb);
        return 1;
    }
    if (sb->size != newsize) {
        char* t = (char*)safe_realloc(sb->p, newsize * sizeof(char));
        if (t != nullptr) {
            sb->p = t;
            sb->size = newsize;
            return 1;
        }
        return 0;
    }
    return 1;
}

extern "C" int mpg123_grow_string(mpg123_string* sb, std::size_t newsize) {
    if (sb->size < newsize) return mpg123_resize_string(sb, newsize);
    return 1;
}

extern "C" int mpg123_copy_string(mpg123_string* from, mpg123_string* to) {
    std::size_t fill;
    char* text;
    if (to == nullptr) return -1;
    if (from == nullptr) {
        fill = 0;
        text = nullptr;
    } else {
        fill = from->fill;
        text = from->p;
    }
    if (mpg123_resize_string(to, fill)) {
        // fill==0 (from==nullptr or empty): text and to->p are
        // both nullptr after resize(0); memcpy(nullptr,
        // nullptr, 0) is formal UB (UBSan nonnull), so skip.
        if (fill != 0) std::memcpy(to->p, text, fill);
        to->fill = fill;
        return 1;
    }
    return 0;
}

extern "C" int mpg123_add_substring(mpg123_string* sb, const char* stuff,
                                    std::size_t from, std::size_t count) {
    if (sb->fill) { // includes zero byte
        if ((std::numeric_limits<std::size_t>::max() - sb->fill >= count) &&
            (sb->size >= sb->fill + count ||
             mpg123_grow_string(sb, sb->fill + count))) {
            std::memcpy(sb->p + sb->fill - 1, stuff + from, count);
            sb->fill += count;
            sb->p[sb->fill - 1] = 0;
        } else
            return 0;
    } else {
        if (count < std::numeric_limits<std::size_t>::max() &&
            mpg123_grow_string(sb, count + 1)) {
            std::memcpy(sb->p, stuff + from, count);
            sb->fill = count + 1;
            sb->p[sb->fill - 1] = 0;
        } else
            return 0;
    }
    return 1;
}

extern "C" int mpg123_add_string(mpg123_string* sb, const char* stuff) {
    return mpg123_add_substring(sb, stuff, 0, std::strlen(stuff));
}

extern "C" int mpg123_set_substring(mpg123_string* sb, const char* stuff,
                                    std::size_t from, std::size_t count) {
    sb->fill = 0; // binary: str xzr,[x0,#0x10] then tail-call (TERAMATI)
    return mpg123_add_substring(sb, stuff, from, count);
}

extern "C" int mpg123_set_string(mpg123_string* sb, const char* stuff) {
    sb->fill = 0;
    return mpg123_add_string(sb, stuff);
}

extern "C" std::size_t mpg123_strlen(mpg123_string* sb, int utf8) {
    std::size_t i;
    std::size_t bytelen;
    if (sb->fill < 2 || sb->p[0] == 0) return 0;
    for (i = sb->fill - 2; i > 0; --i)
        if (sb->p[i] != 0) break;
    bytelen = i + 1;
    if (!utf8) return bytelen;
    std::size_t len = 0;
    for (i = 0; i < bytelen; ++i)
        if ((sb->p[i] & 0xc0) != 0x80) len++;
    return len;
}

// ================= parse.c: small helpers =================

extern "C" int INT123_frame_bitrate(mpg123_handle* fr) {
    return tabsel_123[fr->lsf][fr->lay - 1][fr->bitrate_index];
}

extern "C" long INT123_frame_freq(mpg123_handle* fr) {
    return freqs[fr->sampling_frequency];
}

extern "C" void INT123_set_pointer(mpg123_handle* fr, long backstep) {
    fr->wordpointer = fr->bsbuf + fr->ssize - backstep;
    if (backstep) {
        std::memcpy(fr->wordpointer, fr->bsbufold + fr->fsizeold - backstep,
                    (std::size_t)backstep);
        // QUIRK (TERAMATI): bitindex is reset ONLY when backstep != 0;
        // upstream resets it unconditionally. Binary: cbz backstep
        // jumps past both memcpy and the bitindex store.
        fr->bitindex = 0;
    }
}

extern "C" double INT123_compute_bpf(mpg123_handle* fr) {
    double bpf;
    switch (fr->lay) {
    case 1:
        bpf = tabsel_123[fr->lsf][0][fr->bitrate_index];
        bpf *= 12000.0 * 4.0;
        bpf /= (double)(freqs[fr->sampling_frequency] << fr->lsf);
        break;
    case 2:
    case 3:
        bpf = tabsel_123[fr->lsf][fr->lay - 1][fr->bitrate_index];
        bpf *= 144000;
        bpf /= (double)(freqs[fr->sampling_frequency] << fr->lsf);
        break;
    default:
        bpf = 1.0;
    }
    return bpf;
}

extern "C" double mpg123_tpf(mpg123_handle* fr) {
    static const int bs[4] = {0, 384, 1152, 1152}; // TERAMATI
    if (fr == nullptr) return -1;
    double tpf = (double)bs[fr->lay];
    tpf /= (double)(freqs[fr->sampling_frequency] << fr->lsf);
    return tpf;
}

extern "C" int mpg123_position(mpg123_handle* fr, off_t no, off_t buffsize,
                               off_t* current_frame, off_t* frames_left,
                               double* current_seconds, double* seconds_left) {
    double dt = 0.0;
    off_t cur, left;
    double curs, lefts;
    if (!fr || !fr->rd) return MPG123_ERR;
    no += fr->num;
    cur = no;
    double tpf = mpg123_tpf(fr); // inlined in binary (TERAMATI)
    if (buffsize > 0 && fr->af.rate > 0 && fr->af.channels > 0) {
        dt = (double)buffsize / (double)fr->af.rate / fr->af.channels;
        if (fr->af.encoding & MPG123_ENC_16) dt *= 0.5;
    }
    left = 0;
    if ((fr->track_frames != 0) && (fr->track_frames >= fr->num))
        left = no < fr->track_frames ? fr->track_frames - no : 0;
    else if (fr->rdat.filelen >= 0) {
        off_t t = fr->rd->tell(fr);
        double bpf = fr->mean_framesize ? fr->mean_framesize
                                         : INT123_compute_bpf(fr);
        left = (off_t)((double)(fr->rdat.filelen - t) / bpf);
        if (fr->num != no) {
            if (fr->num > no)
                left += fr->num - no;
            else {
                if (left >= (no - fr->num)) left -= no - fr->num;
                else left = 0;
            }
        }
    }
    curs = (double)no * tpf - dt;
    lefts = (double)left * tpf + dt;
    if (left < 0 || lefts < 0) {
        left = 0;
        lefts = 0.0;
    }
    if (current_frame != nullptr) *current_frame = cur;
    if (frames_left != nullptr) *frames_left = left;
    if (current_seconds != nullptr) *current_seconds = curs;
    if (seconds_left != nullptr) *seconds_left = lefts;
    return MPG123_OK;
}

extern "C" int INT123_get_songlen(mpg123_handle* fr, int no) {
    if (!fr) return 0;
    if (no < 0) {
        if (!fr->rd || fr->rdat.filelen < 0) return 0;
        no = (int)((double)fr->rdat.filelen / INT123_compute_bpf(fr));
    }
    double tpf = mpg123_tpf(fr);
    return (int)(no * tpf);
}

// ================= ntom.c =================
// NTOM_MUL=32768, NTOM_MAX=8, NTOM_MAX_FREQ=96000 (TERAMATI constants
// 0x4000/0x7fff/0x180/0x240/0x480 in the ntom functions).
namespace {
constexpr long NTOM_MUL = 32768;
constexpr long NTOM_MAX = 8;
constexpr long NTOM_MAX_FREQ = 96000;
} // namespace

extern "C" unsigned long INT123_ntom_val(mpg123_handle* fr, off_t frame) {
    // SAFE_NTOM iterative form (TERAMATI: loop, no multiplication of
    // frame*step; ntom_val(fr,0) inlined into the callers below).
    off_t ntm = NTOM_MUL >> 1;
    for (off_t f = 0; f < frame; ++f) {
        ntm += (off_t)spf(fr) * (off_t)fr->ntom_step;
        ntm -= (ntm / NTOM_MUL) * NTOM_MUL;
    }
    return (unsigned long)ntm;
}

extern "C" void INT123_ntom_set_ntom(mpg123_handle* fr, off_t num) {
    fr->ntom_val[1] = fr->ntom_val[0] = INT123_ntom_val(fr, num);
}

extern "C" off_t INT123_ntom_frame_outsamples(mpg123_handle* fr) {
    long ntm = (long)fr->ntom_val[0];
    ntm += (long)spf(fr) * (long)fr->ntom_step;
    return ntm / NTOM_MUL;
}

extern "C" off_t INT123_ntom_frmouts(mpg123_handle* fr, off_t frame) {
    off_t soff = 0;
    off_t ntm = INT123_ntom_val(fr, 0);
    if (frame <= 0) return 0;
    for (off_t f = 0; f < frame; ++f) {
        ntm += (off_t)spf(fr) * (off_t)fr->ntom_step;
        soff += ntm / NTOM_MUL;
        ntm -= (ntm / NTOM_MUL) * NTOM_MUL;
    }
    return soff;
}

extern "C" off_t INT123_ntom_ins2outs(mpg123_handle* fr, off_t ins) {
    off_t soff = 0;
    off_t ntm = INT123_ntom_val(fr, 0);
    off_t block = spf(fr);
    if (ins <= 0) return 0;
    do {
        off_t nowblock = ins > block ? block : ins;
        ntm += nowblock * (off_t)fr->ntom_step;
        soff += ntm / NTOM_MUL;
        ntm -= (ntm / NTOM_MUL) * NTOM_MUL;
        ins -= nowblock;
    } while (ins > 0);
    return soff;
}

extern "C" off_t INT123_ntom_frameoff(mpg123_handle* fr, off_t soff) {
    off_t ioff = 0;
    off_t ntm = INT123_ntom_val(fr, 0);
    if (soff <= 0) return 0;
    for (ioff = 0; 1; ++ioff) {
        ntm += (off_t)spf(fr) * (off_t)fr->ntom_step;
        if (ntm / NTOM_MUL > soff) break;
        soff -= ntm / NTOM_MUL;
        ntm -= (ntm / NTOM_MUL) * NTOM_MUL;
    }
    return ioff;
}

extern "C" int INT123_synth_ntom_set_step(mpg123_handle* fr) {
    long m = INT123_frame_freq(fr);
    long n = fr->af.rate;
    if (VERBOSE2(fr))
        std::fprintf(stderr, "Init rate converter: %ld->%ld\n", m, n);
    if (n > NTOM_MAX_FREQ || m > NTOM_MAX_FREQ || m <= 0 || n <= 0) {
        if (NOQUIET(fr))
            std::fprintf(stderr,
                "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/ntom.c:%i] error: NtoM converter: illegal rates\n", 25);
        fr->err = MPG123_BAD_RATE;
        return -1;
    }
    n *= NTOM_MUL;
    fr->ntom_step = (unsigned long)n / (unsigned long)m;
    if (fr->ntom_step > (unsigned long)NTOM_MAX * NTOM_MUL) {
        if (NOQUIET(fr))
            std::fprintf(stderr,
                "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/ntom.c:%i] error: max. 1:%i conversion allowed (%lu vs %lu)!\n",
                33, (int)NTOM_MAX, fr->ntom_step, (unsigned long)8 * NTOM_MUL);
        fr->err = MPG123_BAD_RATE;
        return -1;
    }
    fr->ntom_val[0] = fr->ntom_val[1] = INT123_ntom_val(fr, fr->num);
    return 0;
}

// ================= optimize.c =================

namespace {
// Must match enum optdec; names TERAMATI from INT123_dectype.
const char* const decname[] = {
    "auto", "generic", "generic_dither", "i386", "i486", "i586",
    "i586_dither", "MMX", "3DNow", "3DNowExt", "AltiVec", "SSE",
    "x86-64", "ARM", "NEON", "nodec"};

// synth_base: generic synths, stereo slots are synth_stereo_wrap.
// Layout [resample][format], format order 16/8/real/32 (TERAMATI:
// 0x200-byte table copied in frame_cpu_opt).
const synth_s synth_base = {
    {// plain
     {INT123_synth_1to1, INT123_synth_1to1_8bit, INT123_synth_1to1_real, INT123_synth_1to1_s32},
     {INT123_synth_2to1, INT123_synth_2to1_8bit, INT123_synth_2to1_real, INT123_synth_2to1_s32},
     {INT123_synth_4to1, INT123_synth_4to1_8bit, INT123_synth_4to1_real, INT123_synth_4to1_s32},
     {INT123_synth_ntom, INT123_synth_ntom_8bit, INT123_synth_ntom_real, INT123_synth_ntom_s32}},
    {// stereo
     {synth_stereo_wrap, synth_stereo_wrap, synth_stereo_wrap, synth_stereo_wrap},
     {synth_stereo_wrap, synth_stereo_wrap, synth_stereo_wrap, synth_stereo_wrap},
     {synth_stereo_wrap, synth_stereo_wrap, synth_stereo_wrap, synth_stereo_wrap},
     {synth_stereo_wrap, synth_stereo_wrap, synth_stereo_wrap, synth_stereo_wrap}},
    {// mono2stereo
     {INT123_synth_1to1_m2s, INT123_synth_1to1_8bit_m2s, INT123_synth_1to1_real_m2s, INT123_synth_1to1_s32_m2s},
     {INT123_synth_2to1_m2s, INT123_synth_2to1_8bit_m2s, INT123_synth_2to1_real_m2s, INT123_synth_2to1_s32_m2s},
     {INT123_synth_4to1_m2s, INT123_synth_4to1_8bit_m2s, INT123_synth_4to1_real_m2s, INT123_synth_4to1_s32_m2s},
     {INT123_synth_ntom_m2s, INT123_synth_ntom_8bit_m2s, INT123_synth_ntom_real_m2s, INT123_synth_ntom_s32_m2s}},
    {// mono
     {INT123_synth_1to1_mono, INT123_synth_1to1_8bit_mono, INT123_synth_1to1_real_mono, INT123_synth_1to1_s32_mono},
     {INT123_synth_2to1_mono, INT123_synth_2to1_8bit_mono, INT123_synth_2to1_real_mono, INT123_synth_2to1_s32_mono},
     {INT123_synth_4to1_mono, INT123_synth_4to1_8bit_mono, INT123_synth_4to1_real_mono, INT123_synth_4to1_s32_mono},
     {INT123_synth_ntom_mono, INT123_synth_ntom_8bit_mono, INT123_synth_ntom_real_mono, INT123_synth_ntom_s32_mono}}};

// Only one decoder compiled in (TERAMATI: decoders == supported).
const char* mpg123_decoder_list[] = {"generic", nullptr};

bool find_synth(func_synth synth, const func_synth synths[r_limit][f_limit]) {
    for (int ri = 0; ri < r_limit; ++ri)
        for (int fi = 0; fi < f_limit; ++fi)
            if (synth == synths[ri][fi]) return true;
    return false;
}

// find_dectype, inlined into INT123_set_synth_functions in the binary
// (TERAMATI: 16 comparisons against the plain table, no call).
int find_dectype(mpg123_handle* fr) {
    optdec type = nodec;
    func_synth basic_synth = fr->synth;
    if (basic_synth == INT123_synth_1to1_8bit_wrap)
        basic_synth = fr->synths.plain[r_1to1][f_16];
    if (find_synth(basic_synth, synth_base.plain)) type = generic;
    if (type != nodec) {
        fr->cpu_opts.type = type;
        fr->cpu_opts.class_ = INT123_decclass(type);
        return MPG123_OK;
    }
    if (NOQUIET(fr))
        std::fprintf(stderr,
            "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/optimize.c:%i] error: Unable to determine active decoder type -- this is SERIOUS b0rkage!\n", 297);
    fr->err = MPG123_BAD_DECODER_SETUP;
    return MPG123_ERR;
}
} // namespace

extern "C" int synth_stereo_wrap(real* bandPtr_l, real* bandPtr_r,
                                 mpg123_handle* fr) {
    int clip = fr->synth(bandPtr_l, 0, fr, 0);
    clip += fr->synth(bandPtr_r, 1, fr, 1);
    return clip;
}

extern "C" optdec INT123_defdec(void) {
    return generic; // binary: mov w0,#1 (TERAMATI)
}

extern "C" optcla INT123_decclass(optdec type) {
    // mmx/sse/dreidnowext/x86_64/neon -> mmxsse, else normal
    // (TERAMATI: mask 0x35 over type-7, plus type==14).
    return (type == mmx || type == sse || type == dreidnowext ||
            type == x86_64 || type == neon)
               ? mmxsse
               : normal;
}

extern "C" optdec INT123_dectype(const char* decoder) {
    if (decoder == nullptr || decoder[0] == 0) return autodec;
    for (int dt = autodec; dt < nodec; ++dt)
        if (!strcasecmp(decoder, decname[dt])) return (optdec)dt;
    return nodec;
}

extern "C" void INT123_check_decoders(void) {
    // Non-multi build: bare ret in the binary (TERAMATI, 4 bytes).
}

extern "C" const char* mpg123_current_decoder(mpg123_handle* mh) {
    if (mh == nullptr) return nullptr;
    return decname[mh->cpu_opts.type];
}

extern "C" const char** mpg123_decoders(void) { return mpg123_decoder_list; }

extern "C" const char** mpg123_supported_decoders(void) {
    return mpg123_decoder_list; // same pointer (TERAMATI)
}

extern "C" int INT123_frame_cpu_opt(mpg123_handle* fr, const char* cpu) {
    optdec want_dec = INT123_dectype(cpu);
    int auto_choose = want_dec == autodec;
    fr->synths = synth_base;
    // Single-decoder build: only generic exists.
    if (!auto_choose && want_dec != generic) {
        if (NOQUIET(fr))
            std::fprintf(stderr,
                "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/optimize.c:%i] error: you wanted decoder type %i, I only have %i\n",
                460, (int)want_dec, (int)generic);
    }
    auto_choose = 1;
    (void)auto_choose;
    fr->cpu_opts.type = generic;
    fr->cpu_opts.class_ = INT123_decclass(fr->cpu_opts.type);
    // 8bit wrapper over an optimized 16bit synth (present in binary,
    // TERAMATI; never taken with the generic table because
    // plain[r_1to1][f_16] == synth_base's).
    if (fr->cpu_opts.type != ifuenf_dither &&
        fr->cpu_opts.type != generic_dither &&
        fr->synths.plain[r_1to1][f_16] != synth_base.plain[r_1to1][f_16]) {
        fr->synths.plain[r_1to1][f_8] = INT123_synth_1to1_8bit_wrap;
        fr->synths.mono[r_1to1][f_8] = INT123_synth_1to1_8bit_wrap_mono;
        fr->synths.mono2stereo[r_1to1][f_8] = INT123_synth_1to1_8bit_wrap_m2s;
    }
    if (VERBOSE(fr)) std::fprintf(stderr, "Decoder: %s\n", "generic");
    return 1;
}

extern "C" int INT123_set_synth_functions(mpg123_handle* fr) {
    synth_resample resample = r_none;
    synth_format basic_format = f_none;
    if (fr->af.encoding & MPG123_ENC_16)
        basic_format = f_16;
    else if (fr->af.encoding & MPG123_ENC_8)
        basic_format = f_8;
    else if (fr->af.encoding & MPG123_ENC_FLOAT)
        basic_format = f_real;
    else if ((fr->af.encoding & MPG123_ENC_32) ||
             (fr->af.encoding & MPG123_ENC_24))
        basic_format = f_32;
    if (basic_format == f_none) {
        if (NOQUIET(fr))
            std::fprintf(stderr,
                "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/optimize.c:%i] error: set_synth_functions: This output format is disabled in this build!\n", 339);
        return -1;
    }
    switch (fr->down_sample) {
    case 0: resample = r_1to1; break;
    case 1: resample = r_2to1; break;
    case 2: resample = r_4to1; break;
    case 3: resample = r_ntom; break;
    }
    if (resample == r_none) {
        if (NOQUIET(fr))
            std::fprintf(stderr,
                "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/optimize.c:%i] error: set_synth_functions: This resampling mode is not supported in this build!\n", 359);
        return -1;
    }
    fr->synth = fr->synths.plain[resample][basic_format];
    fr->synth_stereo = fr->synths.stereo[resample][basic_format];
    fr->synth_mono = fr->af.channels == 2
                         ? fr->synths.mono2stereo[resample][basic_format]
                         : fr->synths.mono[resample][basic_format];
    if (find_dectype(fr) != MPG123_OK) {
        fr->err = MPG123_BAD_DECODER_SETUP;
        return MPG123_ERR;
    }
    if (INT123_frame_buffers(fr) != 0) {
        fr->err = MPG123_NO_BUFFERS;
        if (NOQUIET(fr))
            std::fprintf(stderr,
                "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/optimize.c:%i] error: Failed to set up decoder buffers!\n", 383);
        return MPG123_ERR;
    }
    if (basic_format == f_8) {
        if (INT123_make_conv16to8_table(fr) != 0) {
            if (NOQUIET(fr))
                std::fprintf(stderr,
                    "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/optimize.c:%i] error: Failed to set up conv16to8 table!\n", 395);
            return -1;
        }
    }
    // Generic class: normal tables. In the binary init_layer3_stuff
    // and init_layer12_stuff are inlined here (TERAMATI: exp2 calls,
    // no call to either); calling them is the same logic.
    INT123_init_layer3_stuff(fr, INT123_init_layer3_gainpow2);
    INT123_init_layer12_stuff(fr, INT123_init_layer12_table);
    fr->make_decode_tables = INT123_make_decode_tables;
    fr->make_decode_tables(fr);
    return 0;
}

// ================= format.c: freq_fit =================
// (DWARF attributes it to parse.c in this build; cap_fit/rate2num
// inlined, TERAMATI from the rate constants 8000..48000 in the code.)
namespace {
const long my_rates[9] = {8000, 11025, 12000, 16000, 22050,
                          24000, 32000, 44100, 48000};
const int my_encodings[12] = {
    MPG123_ENC_SIGNED_16, MPG123_ENC_UNSIGNED_16, MPG123_ENC_SIGNED_32,
    MPG123_ENC_UNSIGNED_32, MPG123_ENC_SIGNED_24, MPG123_ENC_UNSIGNED_24,
    MPG123_ENC_FLOAT_32, MPG123_ENC_FLOAT_64, MPG123_ENC_SIGNED_8,
    MPG123_ENC_UNSIGNED_8, MPG123_ENC_ULAW_8, MPG123_ENC_ALAW_8};

int rate2num(mpg123_pars_struct* mp, long r) {
    for (int i = 0; i < 9; i++)
        if (my_rates[i] == r) return i;
    if (mp && mp->force_rate != 0 && mp->force_rate == r) return 9;
    return -1;
}

int cap_fit(mpg123_handle* fr, audioformat* nf, int f0, int f2) {
    int c = nf->channels - 1;
    int rn = rate2num(&fr->p, nf->rate);
    if (rn >= 0)
        for (int i = f0; i < f2; i++) {
            if (fr->p.audio_caps[c][rn][i]) {
                nf->encoding = my_encodings[i];
                return 1;
            }
        }
    return 0;
}
} // namespace

extern "C" int freq_fit(mpg123_handle* fr, audioformat* nf, int f0, int f2) {
    nf->rate = INT123_frame_freq(fr) >> fr->p.down_sample;
    if (cap_fit(fr, nf, f0, f2)) return 1;
    nf->rate >>= 1;
    if (cap_fit(fr, nf, f0, f2)) return 1;
    nf->rate >>= 1;
    if (cap_fit(fr, nf, f0, f2)) return 1;
    if (!fr->p.force_rate && fr->p.down_sample == 0) {
        int c = nf->channels - 1;
        int rn = rate2num(&fr->p, INT123_frame_freq(fr));
        if (rn < 0) return 0;
        for (int i = f0; i < f2; i++)
            for (int rrn = rn + 1; rrn < 9; ++rrn)
                if (fr->p.audio_caps[c][rrn][i]) {
                    nf->rate = my_rates[rrn];
                    nf->encoding = my_encodings[i];
                    return 1;
                }
        for (int i = f0; i < f2; i++)
            for (int rrn = rn - 1; rrn >= 0; --rrn)
                if (fr->p.audio_caps[c][rrn][i]) {
                    nf->rate = my_rates[rrn];
                    nf->encoding = my_encodings[i];
                    return 1;
                }
    }
    return 0;
}

// ================= parse.c: decode_header / read_frame =================
namespace {

int guess_freeformat_framesize(mpg123_handle* fr) {
    long i;
    int ret;
    unsigned long head;
    if (!(fr->rdat.flags & (READER_SEEKABLE | READER_BUFFERED))) {
        if (NOQUIET(fr))
            std::fprintf(stderr,
                "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/parse.c:%i] error: Cannot look for freeformat frame size with non-seekable and non-buffered stream!\n", 828);
        return 0;
    }
    if ((ret = fr->rd->head_read(fr, &head)) <= 0) return ret;
    for (i = 4; i < 65536; i++) {
        if ((ret = fr->rd->head_shift(fr, &head)) <= 0) return ret;
        if (head_check(head)) {
            int sampling_frequency, mpeg25, lsf;
            if (head & (1UL << 20)) {
                lsf = (head & (1UL << 19)) ? 0x0 : 0x1;
                mpeg25 = 0;
            } else {
                lsf = 1;
                mpeg25 = 1;
            }
            if (mpeg25)
                sampling_frequency = 6 + (int)((head >> 10) & 0x3);
            else
                sampling_frequency = (int)((head >> 10) & 0x3) + (lsf * 3);
            if ((lsf == fr->lsf) && (mpeg25 == fr->mpeg25) &&
                (sampling_frequency == fr->sampling_frequency)) {
                fr->rd->back_bytes(fr, i + 1);
                fr->framesize = (int)(i - 3);
                return 1;
            }
        }
    }
    fr->rd->back_bytes(fr, i);
    return 0;
}

// check_lame_tag, inlined into INT123_read_frame in the binary
// (TERAMATI: Xing/LAME strings + frame_fill_toc logic inlined).
// GAPLESS off (INFERENSI), so no frame_gapless_init calls.
int check_lame_tag(mpg123_handle* fr) {
    int lame_offset = (fr->stereo == 2) ? (fr->lsf ? 17 : 32)
                                        : (fr->lsf ? 9 : 17);
    if (fr->framesize >= 120 + lame_offset) {
        int i;
        int lame_type = 0;
        for (i = 2; i < lame_offset; ++i)
            if (fr->bsbuf[i] != 0) break;
        if (i == lame_offset) {
            if (fr->bsbuf[lame_offset] == 'I' &&
                fr->bsbuf[lame_offset + 1] == 'n' &&
                fr->bsbuf[lame_offset + 2] == 'f' &&
                fr->bsbuf[lame_offset + 3] == 'o') {
                lame_type = 1;
            } else if (fr->bsbuf[lame_offset] == 'X' &&
                       fr->bsbuf[lame_offset + 1] == 'i' &&
                       fr->bsbuf[lame_offset + 2] == 'n' &&
                       fr->bsbuf[lame_offset + 3] == 'g') {
                lame_type = 2;
                fr->vbr = MPG123_VBR;
            }
            if (lame_type) {
                unsigned long xing_flags;
                if (VERBOSE2(fr))
                    std::fprintf(stderr, "Note: Xing/Lame/Info header detected\n");
                lame_offset += 4;
                auto make_long = [](unsigned char* a, int o) -> unsigned long {
                    return (((unsigned long)a[o]) << 24) |
                           (((unsigned long)a[o + 1]) << 16) |
                           (((unsigned long)a[o + 2]) << 8) |
                           ((unsigned long)a[o + 3]);
                };
                auto make_short = [](unsigned char* a, int o) -> unsigned short {
                    return (unsigned short)((((unsigned short)a[o]) << 8) |
                                            ((unsigned short)a[o + 1]));
                };
                xing_flags = make_long(fr->bsbuf, lame_offset);
                lame_offset += 4;
                if (xing_flags & 1) { // frames
                    if (fr->p.flags & MPG123_IGNORE_STREAMLENGTH) {
                        if (VERBOSE3(fr))
                            std::fprintf(stderr, "Note: Ignoring Xing frames because of MPG123_IGNORE_STREAMLENGTH\n");
                    } else {
                        fr->track_frames = (off_t)make_long(fr->bsbuf, lame_offset);
                        // TRACK_MAX_FRAMES = ULONG_MAX/4/1152
                        if ((unsigned long)fr->track_frames >
                            (~0UL / 4 / 1152))
                            fr->track_frames = 0;
                        if (VERBOSE3(fr))
                            std::fprintf(stderr, "Note: Xing: %lu frames\n",
                                         (long unsigned)fr->track_frames);
                    }
                    lame_offset += 4;
                }
                if (xing_flags & 0x2) { // bytes
                    if (fr->p.flags & MPG123_IGNORE_STREAMLENGTH) {
                        if (VERBOSE3(fr))
                            std::fprintf(stderr, "Note: Ignoring Xing bytes because of MPG123_IGNORE_STREAMLENGTH\n");
                    } else {
                        unsigned long xing_bytes =
                            make_long(fr->bsbuf, lame_offset);
                        if (fr->rdat.filelen < 1)
                            fr->rdat.filelen = (off_t)xing_bytes;
                        else if ((off_t)xing_bytes != fr->rdat.filelen &&
                                 NOQUIET(fr)) {
                            double diff = 1.0 / (double)fr->rdat.filelen *
                                          (double)(fr->rdat.filelen -
                                                   (off_t)xing_bytes);
                            if (diff < 0.) diff = -diff;
                            if (VERBOSE3(fr))
                                std::fprintf(stderr,
                                    "Note: Xing stream size %lu differs by %f%% from determined/given file size!\n",
                                    xing_bytes, diff);
                            if (diff > 1.)
                                std::fprintf(stderr,
                                    "Warning: Xing stream size off by more than 1%%, fuzzy seeking may be even more fuzzy than by design!\n");
                        }
                        if (VERBOSE3(fr))
                            std::fprintf(stderr, "Note: Xing: %lu bytes\n",
                                         (long unsigned)xing_bytes);
                    }
                    lame_offset += 4;
                }
                if (xing_flags & 0x4) { // TOC
                    INT123_frame_fill_toc(fr, fr->bsbuf + lame_offset);
                    lame_offset += 100;
                }
                if (xing_flags & 0x8) { // VBR quality
                    if (VERBOSE3(fr))
                        std::fprintf(stderr, "Note: Xing: quality = %lu\n",
                                     (long unsigned)make_long(fr->bsbuf, lame_offset));
                    lame_offset += 4;
                }
                if (fr->bsbuf[lame_offset] != 0) {
                    unsigned char lame_vbr;
                    float replay_gain[2] = {0, 0};
                    float peak = 0;
                    char nb[10];
                    std::memcpy(nb, fr->bsbuf + lame_offset, 9);
                    nb[9] = 0;
                    if (VERBOSE3(fr))
                        std::fprintf(stderr, "Note: Info: Encoder: %s\n", nb);
                    lame_offset += 9;
                    lame_vbr = fr->bsbuf[lame_offset] & 15;
                    if (VERBOSE3(fr)) {
                        std::fprintf(stderr, "Note: Info: rev %u\n",
                                     fr->bsbuf[lame_offset] >> 4);
                        std::fprintf(stderr, "Note: Info: vbr mode %u\n",
                                     lame_vbr);
                    }
                    lame_offset += 1;
                    switch (lame_vbr) {
                    case 1:
                    case 8: fr->vbr = MPG123_CBR; break;
                    case 2:
                    case 9: fr->vbr = MPG123_ABR; break;
                    default: fr->vbr = MPG123_VBR;
                    }
                    lame_offset += 1; // lowpass
                    if (VERBOSE3(fr))
                        std::fprintf(stderr,
                            "Note: Info: peak = %f (I won't use this)\n", peak);
                    peak = 0;
                    lame_offset += 4; // peak
                    for (i = 0; i < 2; ++i) {
                        unsigned char origin =
                            (fr->bsbuf[lame_offset] >> 2) & 0x7;
                        if (origin != 0) {
                            unsigned char gt = fr->bsbuf[lame_offset] >> 5;
                            if (gt == 1) gt = 0;
                            else if (gt == 2) gt = 1;
                            else continue;
                            replay_gain[0] = (float)(
                                ((fr->bsbuf[lame_offset] & 0x2) ? -0.1 : 0.1) *
                                (make_short(fr->bsbuf, lame_offset) & 0x1f));
                        }
                        lame_offset += 2;
                    }
                    if (VERBOSE3(fr)) {
                        std::fprintf(stderr, "Note: Info: Radio Gain = %03.1fdB\n",
                                     replay_gain[0]);
                        std::fprintf(stderr, "Note: Info: Audiophile Gain = %03.1fdB\n",
                                     replay_gain[1]);
                    }
                    for (i = 0; i < 2; i++) {
                        if (fr->rva.level[i] <= 0) {
                            fr->rva.peak[i] = 0;
                            fr->rva.gain[i] = replay_gain[i];
                            fr->rva.level[i] = 0;
                        }
                    }
                    lame_offset += 1; // encoding flags
                    if (fr->vbr == MPG123_ABR) {
                        fr->abr_rate = fr->bsbuf[lame_offset];
                        if (VERBOSE3(fr))
                            std::fprintf(stderr, "Note: Info: ABR rate = %u\n",
                                         fr->abr_rate);
                    }
                    lame_offset += 1;
                    if (VERBOSE3(fr))
                        std::fprintf(stderr,
                            "Note: Encoder delay = %i; padding = %i\n",
                            ((((int)fr->bsbuf[lame_offset]) << 4) |
                             (((int)fr->bsbuf[lame_offset + 1]) >> 4)),
                            (((((int)fr->bsbuf[lame_offset + 1]) << 8) |
                              (((int)fr->bsbuf[lame_offset + 2]))) & 0xfff));
                }
                fr->bsbuf = fr->bsspace[fr->bsnum] + 512;
                fr->bsnum = (fr->bsnum + 1) & 1;
                return 1;
            }
        }
    }
    return 0;
}
} // namespace

extern "C" int decode_header(mpg123_handle* fr, unsigned long newhead) {
    if (!head_check(newhead)) {
        if (NOQUIET(fr))
            std::fprintf(stderr,
                "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/parse.c:%i] error: tried to decode obviously invalid header\n", 888);
        return 0;
    }
    if (newhead & (1UL << 20)) {
        fr->lsf = (newhead & (1UL << 19)) ? 0x0 : 0x1;
        fr->mpeg25 = 0;
    } else {
        fr->lsf = 1;
        fr->mpeg25 = 1;
    }
    if ((fr->p.flags & MPG123_NO_RESYNC) || !fr->oldhead ||
        (((fr->oldhead >> 19) & 0x3) ^ ((newhead >> 19) & 0x3))) {
        fr->lay = 4 - (int)((newhead >> 17) & 3);
        if (((newhead >> 10) & 0x3) == 0x3) {
            if (NOQUIET(fr))
                std::fprintf(stderr,
                    "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/parse.c:%i] error: Stream error\n", 911);
            return 0;
        }
        if (fr->mpeg25)
            fr->sampling_frequency = 6 + (int)((newhead >> 10) & 0x3);
        else
            fr->sampling_frequency =
                (int)((newhead >> 10) & 0x3) + (fr->lsf * 3);
    }
    fr->error_protection = (int)(((newhead >> 16) & 0x1) ^ 0x1);
    fr->bitrate_index = (int)((newhead >> 12) & 0xf);
    fr->padding = (int)((newhead >> 9) & 0x1);
    fr->extension = (int)((newhead >> 8) & 0x1);
    fr->mode = (int)((newhead >> 6) & 0x3);
    fr->mode_ext = (int)((newhead >> 4) & 0x3);
    fr->copyright = (int)((newhead >> 3) & 0x1);
    fr->original = (int)((newhead >> 2) & 0x1);
    fr->emphasis = (int)(newhead & 0x3);
    fr->freeformat = free_format_header(newhead) ? 1 : 0;
    fr->stereo = (fr->mode == 3 /*MPG_MD_MONO*/) ? 1 : 2;
    fr->oldhead = newhead;
    if (fr->freeformat) {
        if (fr->freeformat_framesize < 0) {
            int ret = guess_freeformat_framesize(fr);
            if (ret > 0) {
                fr->freeformat_framesize = fr->framesize - fr->padding;
                if (VERBOSE2(fr))
                    std::fprintf(stderr, "Note: free format frame size %li\n",
                                 fr->freeformat_framesize);
            } else {
                if (ret != MPG123_NEED_MORE && NOQUIET(fr))
                    std::fprintf(stderr,
                        "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/parse.c:%i] error: Encountered free format header, but failed to guess frame size.\n", 961);
                return ret;
            }
        } else {
            fr->framesize = (int)(fr->freeformat_framesize + fr->padding);
        }
    }
    switch (fr->lay) {
    case 1:
        fr->do_layer = INT123_do_layer1;
        if (!fr->freeformat) {
            fr->framesize = (long)tabsel_123[fr->lsf][0][fr->bitrate_index] * 12000;
            fr->framesize /= (int)freqs[fr->sampling_frequency];
            fr->framesize = ((fr->framesize + fr->padding) << 2) - 4;
        }
        break;
    case 2:
        fr->do_layer = INT123_do_layer2;
        if (!fr->freeformat) {
            fr->framesize = (long)tabsel_123[fr->lsf][1][fr->bitrate_index] * 144000;
            fr->framesize /= (int)freqs[fr->sampling_frequency];
            fr->framesize += fr->padding - 4;
        }
        break;
    case 3:
        fr->do_layer = INT123_do_layer3;
        if (fr->lsf)
            fr->ssize = (fr->stereo == 1) ? 9 : 17;
        else
            fr->ssize = (fr->stereo == 1) ? 17 : 32;
        if (fr->error_protection) fr->ssize += 2;
        if (!fr->freeformat) {
            fr->framesize = (long)tabsel_123[fr->lsf][2][fr->bitrate_index] * 144000;
            fr->framesize /= (int)(freqs[fr->sampling_frequency] << fr->lsf);
            fr->framesize = fr->framesize + fr->padding - 4;
        }
        break;
    default:
        if (NOQUIET(fr))
            std::fprintf(stderr,
                "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/parse.c:%i] error: Layer type %i not supported in this build!\n",
                1014, fr->lay);
        return 0;
    }
    if (fr->framesize > MAXFRAMESIZE) {
        if (NOQUIET(fr))
            std::fprintf(stderr,
                "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/parse.c:%i] error: Frame size too big: %d\n",
                1020, fr->framesize + 4 - fr->padding);
        return 0;
    }
    return 1;
}

extern "C" int INT123_read_frame(mpg123_handle* fr) {
    unsigned long newhead;
    off_t framepos;
    int ret;
    int oldsize = fr->framesize;
    int oldphase = fr->halfphase;
    int headcount = 0;
    fr->fsizeold = fr->framesize;
    if (fr->p.halfspeed) {
        if (fr->halfphase) {
            fr->to_decode = fr->to_ignore = 1;
            --fr->halfphase;
            fr->bitindex = 0;
            fr->wordpointer = fr->bsbuf;
            if (fr->lay == 3) std::memcpy(fr->bsbuf, fr->ssave, fr->ssize);
            if (fr->error_protection) fr->crc = getbits(fr, 16);
            return 1;
        }
        fr->halfphase = (int)fr->p.halfspeed - 1;
    }
read_again:
    if (fr->rd->forget != nullptr) fr->rd->forget(fr);
    if ((ret = fr->rd->head_read(fr, &newhead)) <= 0) goto read_frame_bad;
init_resync:
    fr->header_change = 2;
    if (fr->oldhead) {
        if (fr->oldhead == newhead)
            fr->header_change = 0;
        else if ((fr->oldhead & HDRSAMPMASK) == (newhead & HDRSAMPMASK)) {
            if (header_mono(fr->oldhead) == header_mono(newhead))
                fr->header_change = 1;
        }
    }
    // SKIP_JUNK (TERAMATI: ID3/RIFF/64K search strings present)
    if (!fr->firsthead && !head_check(newhead)) {
        if ((newhead & 0xffffff00UL) == 0x49443300UL) { // "ID3"
            int id3ret = INT123_parse_new_id3(fr, newhead);
            if (id3ret < 0) { ret = id3ret; goto read_frame_bad; }
            if (id3ret > 0) fr->metaflags |= MPG123_NEW_ID3 | MPG123_ID3;
            fr->oldhead = 0;
            goto read_again;
        }
        if (VERBOSE2(fr) && fr->silent_resync == 0)
            std::fprintf(stderr, "Note: Junk at the beginning (0x%08lx)\n", newhead);
        if (newhead == (unsigned long)(('R' << 24) + ('I' << 16) + ('F' << 8) + 'F')) {
            if (VERBOSE2(fr) && fr->silent_resync == 0)
                std::fprintf(stderr, "Note: Looks like a RIFF header.\n");
            if ((ret = fr->rd->head_read(fr, &newhead)) <= 0) goto read_frame_bad;
            while (newhead != (unsigned long)(('d' << 24) + ('a' << 16) + ('t' << 8) + 'a')) {
                if ((ret = fr->rd->head_shift(fr, &newhead)) <= 0) goto read_frame_bad;
            }
            if ((ret = fr->rd->head_read(fr, &newhead)) <= 0) goto read_frame_bad;
            if (VERBOSE2(fr) && fr->silent_resync == 0)
                std::fprintf(stderr, "Note: Skipped RIFF header!\n");
            fr->oldhead = 0;
            goto read_again;
        }
        ret = 0;
        for (; headcount < 65536; headcount++) {
            if ((ret = fr->rd->head_shift(fr, &newhead)) <= 0) goto read_frame_bad;
            if (head_check(newhead) && (ret = decode_header(fr, newhead)))
                break;
        }
        if (ret < 0) goto read_frame_bad;
        if (headcount == 65536) {
            if (NOQUIET(fr))
                std::fprintf(stderr,
                    "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/parse.c:%i] error: Giving up searching valid MPEG header after (over) 64K of junk.\n", 550);
            return 0;
        }
    }
    // Read-ahead check for the first header.
    if (!fr->firsthead &&
        (fr->rdat.flags & (READER_SEEKABLE | READER_BUFFERED)) &&
        head_check(newhead) && (ret = decode_header(fr, newhead))) {
        unsigned long nexthead = 0;
        int hd = 0;
        off_t start = fr->rd->tell(fr);
        if (ret < 0) goto read_frame_bad;
        if ((ret = (int)fr->rd->skip_bytes(fr, fr->framesize)) < 0) {
            if (ret == MPG123_ERR && NOQUIET(fr))
                std::fprintf(stderr,
                    "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/parse.c:%i] error: cannot seek!\n", 575);
            goto read_frame_bad;
        }
        hd = fr->rd->head_read(fr, &nexthead);
        if (hd == MPG123_NEED_MORE) { ret = hd; goto read_frame_bad; }
        if ((ret = fr->rd->back_bytes(fr, fr->rd->tell(fr) - start)) < 0) {
            if (ret == MPG123_ERR && NOQUIET(fr))
                std::fprintf(stderr,
                    "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/parse.c:%i] error: cannot seek!\n", 586);
            goto read_frame_bad;
        }
        if (!hd) {
            if (NOQUIET(fr))
                std::fprintf(stderr,
                    "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/parse.c:%i] warning: cannot read next header, a one-frame stream? Duh...\n", 592);
        } else if (!head_check(nexthead) ||
                   (nexthead & HDRCMPMASK) != (newhead & HDRCMPMASK)) {
            fr->oldhead = 0;
            if ((ret = fr->rd->back_bytes(fr, 3)) < 0) {
                if (NOQUIET(fr))
                    std::fprintf(stderr,
                        "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/parse.c:%i] error: cannot seek!\n", 605);
                goto read_frame_bad;
            }
            goto read_again;
        }
    }
    ret = head_check(newhead) ? 1 : 0;
    if (ret) {
        ret = decode_header(fr, newhead);
        if (ret < 0) goto read_frame_bad;
    }
    if (!ret) {
        if ((newhead & 0xffffff00UL) ==
            (unsigned long)(('T' << 24) + ('A' << 16) + ('G' << 8))) {
            fr->id3buf[0] = (unsigned char)((newhead >> 24) & 0xff);
            fr->id3buf[1] = (unsigned char)((newhead >> 16) & 0xff);
            fr->id3buf[2] = (unsigned char)((newhead >> 8) & 0xff);
            fr->id3buf[3] = (unsigned char)(newhead & 0xff);
            if ((ret = (int)fr->rd->fullread(fr, fr->id3buf + 4, 124)) < 0)
                goto read_frame_bad;
            fr->metaflags |= MPG123_NEW_ID3 | MPG123_ID3;
            fr->rdat.flags |= READER_ID3TAG;
            if (VERBOSE3(fr)) std::fprintf(stderr, "Note: Skipped ID3v1 tag.\n");
            goto read_again;
        }
        if ((newhead & 0xffffff00UL) == 0x49443300UL) {
            int id3length = INT123_parse_new_id3(fr, newhead);
            if (id3length < 0) { ret = id3length; goto read_frame_bad; }
            fr->metaflags |= MPG123_NEW_ID3 | MPG123_ID3;
            goto read_again;
        }
        if (NOQUIET(fr) && fr->silent_resync == 0)
            std::fprintf(stderr,
                "Note: Illegal Audio-MPEG-Header 0x%08lx at offset %li.\n",
                newhead, (long)fr->rd->tell(fr) - 4);
        if (NOQUIET(fr) &&
            (newhead & 0xffffff00UL) ==
                (unsigned long)(('b' << 24) + ('m' << 16) + ('p' << 8)))
            std::fprintf(stderr, "Note: Could be a BMP album art.\n");
        if (!(fr->p.flags & MPG123_NO_RESYNC)) {
            long try_ = 0;
            long limit = fr->p.resync_limit;
            fr->bitreservoir = 0;
            if (NOQUIET(fr) && fr->silent_resync == 0)
                std::fprintf(stderr, "Note: Trying to resync...\n");
            do {
                ++try_;
                if (limit >= 0 && try_ >= limit) break;
                if ((ret = fr->rd->head_shift(fr, &newhead)) <= 0) {
                    if (NOQUIET(fr))
                        std::fprintf(stderr,
                            "Note: Hit end of (available) data during resync.\n");
                    goto read_frame_bad;
                }
                if (!fr->oldhead) goto init_resync;
            } while (!head_check(newhead));
            if (NOQUIET(fr) && fr->silent_resync == 0)
                std::fprintf(stderr, "Note: Skipped %li bytes in input.\n", try_);
            if (limit >= 0 && try_ >= limit) {
                if (NOQUIET(fr))
                    std::fprintf(stderr,
                        "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/parse.c:%i] error: Giving up resync after %li bytes - your stream is not nice... (maybe increasing resync limit could help).\n",
                        698, try_);
                fr->err = MPG123_RESYNC_FAIL;
                return MPG123_ERR;
            }
            fr->firsthead = 0;
            goto init_resync;
        }
        if (NOQUIET(fr))
            std::fprintf(stderr,
                "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/parse.c:%i] error: not attempting to resync...\n", 708);
        fr->err = MPG123_OUT_OF_SYNC;
        return MPG123_ERR;
    }
    framepos = fr->rd->tell(fr) - 4;
    {
        unsigned char* newbuf = fr->bsspace[fr->bsnum] + 512;
        if ((ret = fr->rd->read_frame_body(fr, newbuf, fr->framesize)) < 0)
            goto read_frame_bad;
        fr->bsbufold = fr->bsbuf;
        fr->bsbuf = newbuf;
    }
    fr->bsnum = (fr->bsnum + 1) & 1;
    if (!fr->firsthead) {
        fr->firsthead = newhead;
        if (fr->num < 0) {
            fr->audio_start = framepos;
            if (fr->lay == 3 && check_lame_tag(fr) == 1) {
                if (fr->rd->forget != nullptr) fr->rd->forget(fr);
                fr->oldhead = 0;
                goto read_again;
            }
            INT123_do_rva(fr);
        }
    }
    fr->bitindex = 0;
    fr->wordpointer = fr->bsbuf;
    if (++fr->mean_frames != 0) {
        fr->mean_framesize =
            ((fr->mean_frames - 1) * fr->mean_framesize +
             INT123_compute_bpf(fr)) /
            (double)fr->mean_frames;
    }
    ++fr->num;
    if (fr->p.halfspeed && fr->lay == 3)
        std::memcpy(fr->ssave, fr->bsbuf, fr->ssize);
    if (fr->silent_resync > 0) --fr->silent_resync;
    if (fr->rd->forget != nullptr) fr->rd->forget(fr);
    fr->to_decode = fr->to_ignore = 1;
    if (fr->error_protection) fr->crc = getbits(fr, 16);
    return 1;
read_frame_bad:
    if (fr->rd->forget != nullptr) fr->rd->forget(fr);
    fr->silent_resync = 0;
    if (fr->err == MPG123_OK) fr->err = MPG123_ERR_READER;
    fr->framesize = oldsize;
    fr->halfphase = oldphase;
    return ret;
}

// ================= layer3.c =================
namespace {
// bandInfo values read back from .rodata (TERAMATI); the binary packs
// longIdx/shortIdx as unsigned short and the diffs as unsigned char
// (110-byte entries) -- values identical to upstream, storage here
// is plain int (shortcut, commented).
struct bandInfoStruct {
    int longIdx[23]; int longDiff[22]; int shortIdx[14]; int shortDiff[13];
};
const bandInfoStruct bandInfo[9] = {
    {{0,4,8,12,16,20,24,30,36,44,52,62,74,90,110,134,162,196,238,288,342,418,576},{4,4,4,4,4,4,6,6,8,8,10,12,16,20,24,28,34,42,50,54,76,158},{0,12,24,36,48,66,90,120,156,198,252,318,408,576},{4,4,4,4,6,8,10,12,14,18,22,30,56}},
    {{0,4,8,12,16,20,24,30,36,42,50,60,72,88,106,128,156,190,230,276,330,384,576},{4,4,4,4,4,4,6,6,6,8,10,12,16,18,22,28,34,40,46,54,54,192},{0,12,24,36,48,66,84,114,150,192,240,300,378,576},{4,4,4,4,6,6,10,12,14,16,20,26,66}},
    {{0,4,8,12,16,20,24,30,36,44,54,66,82,102,126,156,194,240,296,364,448,550,576},{4,4,4,4,4,4,6,6,8,10,12,16,20,24,30,38,46,56,68,84,102,26},{0,12,24,36,48,66,90,126,174,234,312,414,540,576},{4,4,4,4,6,8,12,16,20,26,34,42,12}},
    {{0,6,12,18,24,30,36,44,54,66,80,96,116,140,168,200,238,284,336,396,464,522,576},{6,6,6,6,6,6,8,10,12,14,16,20,24,28,32,38,46,52,60,68,58,54},{0,12,24,36,54,72,96,126,168,222,300,396,522,576},{4,4,4,6,6,8,10,14,18,26,32,42,18}},
    {{0,6,12,18,24,30,36,44,54,66,80,96,114,136,162,194,232,278,332,394,464,540,576},{6,6,6,6,6,6,8,10,12,14,16,18,22,26,32,38,46,54,62,70,76,36},{0,12,24,36,54,78,108,144,186,240,312,408,540,576},{4,4,4,6,8,10,12,14,18,24,32,44,12}},
    {{0,6,12,18,24,30,36,44,54,66,80,96,116,140,168,200,238,284,336,396,464,522,576},{6,6,6,6,6,6,8,10,12,14,16,20,24,28,32,38,46,52,60,68,58,54},{0,12,24,36,54,78,108,144,186,240,312,402,522,576},{4,4,4,6,8,10,12,14,18,24,30,40,18}},
    {{0,6,12,18,24,30,36,44,54,66,80,96,116,140,168,200,238,284,336,396,464,522,576},{6,6,6,6,6,6,8,10,12,14,16,20,24,28,32,38,46,52,60,68,58,54},{0,12,24,36,54,78,108,144,186,240,312,402,522,576},{4,4,4,6,8,10,12,14,18,24,30,40,18}},
    {{0,6,12,18,24,30,36,44,54,66,80,96,116,140,168,200,238,284,336,396,464,522,576},{6,6,6,6,6,6,8,10,12,14,16,20,24,28,32,38,46,52,60,68,58,54},{0,12,24,36,54,78,108,144,186,240,312,402,522,576},{4,4,4,6,8,10,12,14,18,24,30,40,18}},
    {{0,12,24,36,48,60,72,88,108,132,160,192,232,280,336,400,476,566,568,570,572,574,576},{12,12,12,12,12,12,16,20,24,28,32,40,48,56,64,76,90,2,2,2,2,2},{0,24,48,72,108,156,216,288,372,480,486,492,498,576},{8,8,8,12,16,20,24,28,36,2,2,2,26}},
};
real ispow[8207];
real aa_ca[8], aa_cs[8];
real win[4][36];
real win1[4][36];
real COS9[9];
real COS6_1, COS6_2;
real tfcos36[9];
real tfcos12[3];
real cos9[3], cos18[3];
real tan1_1[16], tan2_1[16], tan1_2[16], tan2_2[16];
// TERAMATI batch40: tabel orig 0x200 byte (64 double) =
// [2][32], bukan [2][16] (sum snapshot orig 39.36).
real pow1_1[2][32], pow2_1[2][32], pow1_2[2][32], pow2_2[2][32];
int mapbuf0[9][152];
int mapbuf1[9][156];
int mapbuf2[9][44];
int* map_[9][3];
int* mapend[9][3];
unsigned int n_slen2[512];
unsigned int i_slen2[256];
struct newhuff { unsigned int linbits; short* table; };
// Huffman tables: linbits read back from binary ht/htc (TERAMATI);
// table contents are the standard MPEG layer3 tables (INFERENSI
// identity with upstream).
short tab0[] = { 0 };

short tab1[] =
{
  -5,  -3,  -1,  17,   1,  16,   0
};

short tab2[] =
{
 -15, -11,  -9,  -5,  -3,  -1,  34,   2,  18,  -1,  33,  32,  17,  -1,   1,
  16,   0
};

short tab3[] =
{
 -13, -11,  -9,  -5,  -3,  -1,  34,   2,  18,  -1,  33,  32,  16,  17,  -1,
   1,   0
};

short tab5[] =
{
 -29, -25, -23, -15,  -7,  -5,  -3,  -1,  51,  35,  50,  49,  -3,  -1,  19,
   3,  -1,  48,  34,  -3,  -1,  18,  33,  -1,   2,  32,  17,  -1,   1,  16,
   0
};

short tab6[] =
{
 -25, -19, -13,  -9,  -5,  -3,  -1,  51,   3,  35,  -1,  50,  48,  -1,  19,
  49,  -3,  -1,  34,   2,  18,  -3,  -1,  33,  32,   1,  -1,  17,  -1,  16,
   0
};

short tab7[] =
{
 -69, -65, -57, -39, -29, -17, -11,  -7,  -3,  -1,  85,  69,  -1,  84,  83,
  -1,  53,  68,  -3,  -1,  37,  82,  21,  -5,  -1,  81,  -1,   5,  52,  -1,
  80,  -1,  67,  51,  -5,  -3,  -1,  36,  66,  20,  -1,  65,  64, -11,  -7,
  -3,  -1,   4,  35,  -1,  50,   3,  -1,  19,  49,  -3,  -1,  48,  34,  18,
  -5,  -1,  33,  -1,   2,  32,  17,  -1,   1,  16,   0
};

short tab8[] =
{
 -65, -63, -59, -45, -31, -19, -13,  -7,  -5,  -3,  -1,  85,  84,  69,  83,
  -3,  -1,  53,  68,  37,  -3,  -1,  82,   5,  21,  -5,  -1,  81,  -1,  52,
  67,  -3,  -1,  80,  51,  36,  -5,  -3,  -1,  66,  20,  65,  -3,  -1,   4,
  64,  -1,  35,  50,  -9,  -7,  -3,  -1,  19,  49,  -1,   3,  48,  34,  -1,
   2,  32,  -1,  18,  33,  17,  -3,  -1,   1,  16,   0
};

short tab9[] =
{
 -63, -53, -41, -29, -19, -11,  -5,  -3,  -1,  85,  69,  53,  -1,  83,  -1,
  84,   5,  -3,  -1,  68,  37,  -1,  82,  21,  -3,  -1,  81,  52,  -1,  67,
  -1,  80,   4,  -7,  -3,  -1,  36,  66,  -1,  51,  64,  -1,  20,  65,  -5,
  -3,  -1,  35,  50,  19,  -1,  49,  -1,   3,  48,  -5,  -3,  -1,  34,   2,
  18,  -1,  33,  32,  -3,  -1,  17,   1,  -1,  16,   0
};

short tab10[] =
{
-125,-121,-111, -83, -55, -35, -21, -13,  -7,  -3,  -1, 119, 103,  -1, 118,
  87,  -3,  -1, 117, 102,  71,  -3,  -1, 116,  86,  -1, 101,  55,  -9,  -3,
  -1, 115,  70,  -3,  -1,  85,  84,  99,  -1,  39, 114, -11,  -5,  -3,  -1,
 100,   7, 112,  -1,  98,  -1,  69,  53,  -5,  -1,   6,  -1,  83,  68,  23,
 -17,  -5,  -1, 113,  -1,  54,  38,  -5,  -3,  -1,  37,  82,  21,  -1,  81,
  -1,  52,  67,  -3,  -1,  22,  97,  -1,  96,  -1,   5,  80, -19, -11,  -7,
  -3,  -1,  36,  66,  -1,  51,   4,  -1,  20,  65,  -3,  -1,  64,  35,  -1,
  50,   3,  -3,  -1,  19,  49,  -1,  48,  34,  -7,  -3,  -1,  18,  33,  -1,
   2,  32,  17,  -1,   1,  16,   0
};

short tab11[] =
{
-121,-113, -89, -59, -43, -27, -17,  -7,  -3,  -1, 119, 103,  -1, 118, 117,
  -3,  -1, 102,  71,  -1, 116,  -1,  87,  85,  -5,  -3,  -1,  86, 101,  55,
  -1, 115,  70,  -9,  -7,  -3,  -1,  69,  84,  -1,  53,  83,  39,  -1, 114,
  -1, 100,   7,  -5,  -1, 113,  -1,  23, 112,  -3,  -1,  54,  99,  -1,  96,
  -1,  68,  37, -13,  -7,  -5,  -3,  -1,  82,   5,  21,  98,  -3,  -1,  38,
   6,  22,  -5,  -1,  97,  -1,  81,  52,  -5,  -1,  80,  -1,  67,  51,  -1,
  36,  66, -15, -11,  -7,  -3,  -1,  20,  65,  -1,   4,  64,  -1,  35,  50,
  -1,  19,  49,  -5,  -3,  -1,   3,  48,  34,  33,  -5,  -1,  18,  -1,   2,
  32,  17,  -3,  -1,   1,  16,   0
};

short tab12[] =
{
-115, -99, -73, -45, -27, -17,  -9,  -5,  -3,  -1, 119, 103, 118,  -1,  87,
 117,  -3,  -1, 102,  71,  -1, 116, 101,  -3,  -1,  86,  55,  -3,  -1, 115,
  85,  39,  -7,  -3,  -1, 114,  70,  -1, 100,  23,  -5,  -1, 113,  -1,   7,
 112,  -1,  54,  99, -13,  -9,  -3,  -1,  69,  84,  -1,  68,  -1,   6,   5,
  -1,  38,  98,  -5,  -1,  97,  -1,  22,  96,  -3,  -1,  53,  83,  -1,  37,
  82, -17,  -7,  -3,  -1,  21,  81,  -1,  52,  67,  -5,  -3,  -1,  80,   4,
  36,  -1,  66,  20,  -3,  -1,  51,  65,  -1,  35,  50, -11,  -7,  -5,  -3,
  -1,  64,   3,  48,  19,  -1,  49,  34,  -1,  18,  33,  -7,  -5,  -3,  -1,
   2,  32,   0,  17,  -1,   1,  16
};

short tab13[] =
{
-509,-503,-475,-405,-333,-265,-205,-153,-115, -83, -53, -35, -21, -13,  -9,
  -7,  -5,  -3,  -1, 254, 252, 253, 237, 255,  -1, 239, 223,  -3,  -1, 238,
 207,  -1, 222, 191,  -9,  -3,  -1, 251, 206,  -1, 220,  -1, 175, 233,  -1,
 236, 221,  -9,  -5,  -3,  -1, 250, 205, 190,  -1, 235, 159,  -3,  -1, 249,
 234,  -1, 189, 219, -17,  -9,  -3,  -1, 143, 248,  -1, 204,  -1, 174, 158,
  -5,  -1, 142,  -1, 127, 126, 247,  -5,  -1, 218,  -1, 173, 188,  -3,  -1,
 203, 246, 111, -15,  -7,  -3,  -1, 232,  95,  -1, 157, 217,  -3,  -1, 245,
 231,  -1, 172, 187,  -9,  -3,  -1,  79, 244,  -3,  -1, 202, 230, 243,  -1,
  63,  -1, 141, 216, -21,  -9,  -3,  -1,  47, 242,  -3,  -1, 110, 156,  15,
  -5,  -3,  -1, 201,  94, 171,  -3,  -1, 125, 215,  78, -11,  -5,  -3,  -1,
 200, 214,  62,  -1, 185,  -1, 155, 170,  -1,  31, 241, -23, -13,  -5,  -1,
 240,  -1, 186, 229,  -3,  -1, 228, 140,  -1, 109, 227,  -5,  -1, 226,  -1,
  46,  14,  -1,  30, 225, -15,  -7,  -3,  -1, 224,  93,  -1, 213, 124,  -3,
  -1, 199,  77,  -1, 139, 184,  -7,  -3,  -1, 212, 154,  -1, 169, 108,  -1,
 198,  61, -37, -21,  -9,  -5,  -3,  -1, 211, 123,  45,  -1, 210,  29,  -5,
  -1, 183,  -1,  92, 197,  -3,  -1, 153, 122, 195,  -7,  -5,  -3,  -1, 167,
 151,  75, 209,  -3,  -1,  13, 208,  -1, 138, 168, -11,  -7,  -3,  -1,  76,
 196,  -1, 107, 182,  -1,  60,  44,  -3,  -1, 194,  91,  -3,  -1, 181, 137,
  28, -43, -23, -11,  -5,  -1, 193,  -1, 152,  12,  -1, 192,  -1, 180, 106,
  -5,  -3,  -1, 166, 121,  59,  -1, 179,  -1, 136,  90, -11,  -5,  -1,  43,
  -1, 165, 105,  -1, 164,  -1, 120, 135,  -5,  -1, 148,  -1, 119, 118, 178,
 -11,  -3,  -1,  27, 177,  -3,  -1,  11, 176,  -1, 150,  74,  -7,  -3,  -1,
  58, 163,  -1,  89, 149,  -1,  42, 162, -47, -23,  -9,  -3,  -1,  26, 161,
  -3,  -1,  10, 104, 160,  -5,  -3,  -1, 134,  73, 147,  -3,  -1,  57,  88,
  -1, 133, 103,  -9,  -3,  -1,  41, 146,  -3,  -1,  87, 117,  56,  -5,  -1,
 131,  -1, 102,  71,  -3,  -1, 116,  86,  -1, 101, 115, -11,  -3,  -1,  25,
 145,  -3,  -1,   9, 144,  -1,  72, 132,  -7,  -5,  -1, 114,  -1,  70, 100,
  40,  -1, 130,  24, -41, -27, -11,  -5,  -3,  -1,  55,  39,  23,  -1, 113,
  -1,  85,   7,  -7,  -3,  -1, 112,  54,  -1,  99,  69,  -3,  -1,  84,  38,
  -1,  98,  53,  -5,  -1, 129,  -1,   8, 128,  -3,  -1,  22,  97,  -1,   6,
  96, -13,  -9,  -5,  -3,  -1,  83,  68,  37,  -1,  82,   5,  -1,  21,  81,
  -7,  -3,  -1,  52,  67,  -1,  80,  36,  -3,  -1,  66,  51,  20, -19, -11,
  -5,  -1,  65,  -1,   4,  64,  -3,  -1,  35,  50,  19,  -3,  -1,  49,   3,
  -1,  48,  34,  -3,  -1,  18,  33,  -1,   2,  32,  -3,  -1,  17,   1,  16,
   0
};

short tab15[] =
{
-495,-445,-355,-263,-183,-115, -77, -43, -27, -13,  -7,  -3,  -1, 255, 239,
  -1, 254, 223,  -1, 238,  -1, 253, 207,  -7,  -3,  -1, 252, 222,  -1, 237,
 191,  -1, 251,  -1, 206, 236,  -7,  -3,  -1, 221, 175,  -1, 250, 190,  -3,
  -1, 235, 205,  -1, 220, 159, -15,  -7,  -3,  -1, 249, 234,  -1, 189, 219,
  -3,  -1, 143, 248,  -1, 204, 158,  -7,  -3,  -1, 233, 127,  -1, 247, 173,
  -3,  -1, 218, 188,  -1, 111,  -1, 174,  15, -19, -11,  -3,  -1, 203, 246,
  -3,  -1, 142, 232,  -1,  95, 157,  -3,  -1, 245, 126,  -1, 231, 172,  -9,
  -3,  -1, 202, 187,  -3,  -1, 217, 141,  79,  -3,  -1, 244,  63,  -1, 243,
 216, -33, -17,  -9,  -3,  -1, 230,  47,  -1, 242,  -1, 110, 240,  -3,  -1,
  31, 241,  -1, 156, 201,  -7,  -3,  -1,  94, 171,  -1, 186, 229,  -3,  -1,
 125, 215,  -1,  78, 228, -15,  -7,  -3,  -1, 140, 200,  -1,  62, 109,  -3,
  -1, 214, 227,  -1, 155, 185,  -7,  -3,  -1,  46, 170,  -1, 226,  30,  -5,
  -1, 225,  -1,  14, 224,  -1,  93, 213, -45, -25, -13,  -7,  -3,  -1, 124,
 199,  -1,  77, 139,  -1, 212,  -1, 184, 154,  -7,  -3,  -1, 169, 108,  -1,
 198,  61,  -1, 211, 210,  -9,  -5,  -3,  -1,  45,  13,  29,  -1, 123, 183,
  -5,  -1, 209,  -1,  92, 208,  -1, 197, 138, -17,  -7,  -3,  -1, 168,  76,
  -1, 196, 107,  -5,  -1, 182,  -1, 153,  12,  -1,  60, 195,  -9,  -3,  -1,
 122, 167,  -1, 166,  -1, 192,  11,  -1, 194,  -1,  44,  91, -55, -29, -15,
  -7,  -3,  -1, 181,  28,  -1, 137, 152,  -3,  -1, 193,  75,  -1, 180, 106,
  -5,  -3,  -1,  59, 121, 179,  -3,  -1, 151, 136,  -1,  43,  90, -11,  -5,
  -1, 178,  -1, 165,  27,  -1, 177,  -1, 176, 105,  -7,  -3,  -1, 150,  74,
  -1, 164, 120,  -3,  -1, 135,  58, 163, -17,  -7,  -3,  -1,  89, 149,  -1,
  42, 162,  -3,  -1,  26, 161,  -3,  -1,  10, 160, 104,  -7,  -3,  -1, 134,
  73,  -1, 148,  57,  -5,  -1, 147,  -1, 119,   9,  -1,  88, 133, -53, -29,
 -13,  -7,  -3,  -1,  41, 103,  -1, 118, 146,  -1, 145,  -1,  25, 144,  -7,
  -3,  -1,  72, 132,  -1,  87, 117,  -3,  -1,  56, 131,  -1, 102,  71,  -7,
  -3,  -1,  40, 130,  -1,  24, 129,  -7,  -3,  -1, 116,   8,  -1, 128,  86,
  -3,  -1, 101,  55,  -1, 115,  70, -17,  -7,  -3,  -1,  39, 114,  -1, 100,
  23,  -3,  -1,  85, 113,  -3,  -1,   7, 112,  54,  -7,  -3,  -1,  99,  69,
  -1,  84,  38,  -3,  -1,  98,  22,  -3,  -1,   6,  96,  53, -33, -19,  -9,
  -5,  -1,  97,  -1,  83,  68,  -1,  37,  82,  -3,  -1,  21,  81,  -3,  -1,
   5,  80,  52,  -7,  -3,  -1,  67,  36,  -1,  66,  51,  -1,  65,  -1,  20,
   4,  -9,  -3,  -1,  35,  50,  -3,  -1,  64,   3,  19,  -3,  -1,  49,  48,
  34,  -9,  -7,  -3,  -1,  18,  33,  -1,   2,  32,  17,  -3,  -1,   1,  16,
   0
};

short tab16[] =
{
-509,-503,-461,-323,-103, -37, -27, -15,  -7,  -3,  -1, 239, 254,  -1, 223,
 253,  -3,  -1, 207, 252,  -1, 191, 251,  -5,  -1, 175,  -1, 250, 159,  -3,
  -1, 249, 248, 143,  -7,  -3,  -1, 127, 247,  -1, 111, 246, 255,  -9,  -5,
  -3,  -1,  95, 245,  79,  -1, 244, 243, -53,  -1, 240,  -1,  63, -29, -19,
 -13,  -7,  -5,  -1, 206,  -1, 236, 221, 222,  -1, 233,  -1, 234, 217,  -1,
 238,  -1, 237, 235,  -3,  -1, 190, 205,  -3,  -1, 220, 219, 174, -11,  -5,
  -1, 204,  -1, 173, 218,  -3,  -1, 126, 172, 202,  -5,  -3,  -1, 201, 125,
  94, 189, 242, -93,  -5,  -3,  -1,  47,  15,  31,  -1, 241, -49, -25, -13,
  -5,  -1, 158,  -1, 188, 203,  -3,  -1, 142, 232,  -1, 157, 231,  -7,  -3,
  -1, 187, 141,  -1, 216, 110,  -1, 230, 156, -13,  -7,  -3,  -1, 171, 186,
  -1, 229, 215,  -1,  78,  -1, 228, 140,  -3,  -1, 200,  62,  -1, 109,  -1,
 214, 155, -19, -11,  -5,  -3,  -1, 185, 170, 225,  -1, 212,  -1, 184, 169,
  -5,  -1, 123,  -1, 183, 208, 227,  -7,  -3,  -1,  14, 224,  -1,  93, 213,
  -3,  -1, 124, 199,  -1,  77, 139, -75, -45, -27, -13,  -7,  -3,  -1, 154,
 108,  -1, 198,  61,  -3,  -1,  92, 197,  13,  -7,  -3,  -1, 138, 168,  -1,
 153,  76,  -3,  -1, 182, 122,  60, -11,  -5,  -3,  -1,  91, 137,  28,  -1,
 192,  -1, 152, 121,  -1, 226,  -1,  46,  30, -15,  -7,  -3,  -1, 211,  45,
  -1, 210, 209,  -5,  -1,  59,  -1, 151, 136,  29,  -7,  -3,  -1, 196, 107,
  -1, 195, 167,  -1,  44,  -1, 194, 181, -23, -13,  -7,  -3,  -1, 193,  12,
  -1,  75, 180,  -3,  -1, 106, 166, 179,  -5,  -3,  -1,  90, 165,  43,  -1,
 178,  27, -13,  -5,  -1, 177,  -1,  11, 176,  -3,  -1, 105, 150,  -1,  74,
 164,  -5,  -3,  -1, 120, 135, 163,  -3,  -1,  58,  89,  42, -97, -57, -33,
 -19, -11,  -5,  -3,  -1, 149, 104, 161,  -3,  -1, 134, 119, 148,  -5,  -3,
  -1,  73,  87, 103, 162,  -5,  -1,  26,  -1,  10, 160,  -3,  -1,  57, 147,
  -1,  88, 133,  -9,  -3,  -1,  41, 146,  -3,  -1, 118,   9,  25,  -5,  -1,
 145,  -1, 144,  72,  -3,  -1, 132, 117,  -1,  56, 131, -21, -11,  -5,  -3,
  -1, 102,  40, 130,  -3,  -1,  71, 116,  24,  -3,  -1, 129, 128,  -3,  -1,
   8,  86,  55,  -9,  -5,  -1, 115,  -1, 101,  70,  -1,  39, 114,  -5,  -3,
  -1, 100,  85,   7,  23, -23, -13,  -5,  -1, 113,  -1, 112,  54,  -3,  -1,
  99,  69,  -1,  84,  38,  -3,  -1,  98,  22,  -1,  97,  -1,   6,  96,  -9,
  -5,  -1,  83,  -1,  53,  68,  -1,  37,  82,  -1,  81,  -1,  21,   5, -33,
 -23, -13,  -7,  -3,  -1,  52,  67,  -1,  80,  36,  -3,  -1,  66,  51,  20,
  -5,  -1,  65,  -1,   4,  64,  -1,  35,  50,  -3,  -1,  19,  49,  -3,  -1,
   3,  48,  34,  -3,  -1,  18,  33,  -1,   2,  32,  -3,  -1,  17,   1,  16,
   0
};

short tab24[] =
{
-451,-117, -43, -25, -15,  -7,  -3,  -1, 239, 254,  -1, 223, 253,  -3,  -1,
 207, 252,  -1, 191, 251,  -5,  -1, 250,  -1, 175, 159,  -1, 249, 248,  -9,
  -5,  -3,  -1, 143, 127, 247,  -1, 111, 246,  -3,  -1,  95, 245,  -1,  79,
 244, -71,  -7,  -3,  -1,  63, 243,  -1,  47, 242,  -5,  -1, 241,  -1,  31,
 240, -25,  -9,  -1,  15,  -3,  -1, 238, 222,  -1, 237, 206,  -7,  -3,  -1,
 236, 221,  -1, 190, 235,  -3,  -1, 205, 220,  -1, 174, 234, -15,  -7,  -3,
  -1, 189, 219,  -1, 204, 158,  -3,  -1, 233, 173,  -1, 218, 188,  -7,  -3,
  -1, 203, 142,  -1, 232, 157,  -3,  -1, 217, 126,  -1, 231, 172, 255,-235,
-143, -77, -45, -25, -15,  -7,  -3,  -1, 202, 187,  -1, 141, 216,  -5,  -3,
  -1,  14, 224,  13, 230,  -5,  -3,  -1, 110, 156, 201,  -1,  94, 186,  -9,
  -5,  -1, 229,  -1, 171, 125,  -1, 215, 228,  -3,  -1, 140, 200,  -3,  -1,
  78,  46,  62, -15,  -7,  -3,  -1, 109, 214,  -1, 227, 155,  -3,  -1, 185,
 170,  -1, 226,  30,  -7,  -3,  -1, 225,  93,  -1, 213, 124,  -3,  -1, 199,
  77,  -1, 139, 184, -31, -15,  -7,  -3,  -1, 212, 154,  -1, 169, 108,  -3,
  -1, 198,  61,  -1, 211,  45,  -7,  -3,  -1, 210,  29,  -1, 123, 183,  -3,
  -1, 209,  92,  -1, 197, 138, -17,  -7,  -3,  -1, 168, 153,  -1,  76, 196,
  -3,  -1, 107, 182,  -3,  -1, 208,  12,  60,  -7,  -3,  -1, 195, 122,  -1,
 167,  44,  -3,  -1, 194,  91,  -1, 181,  28, -57, -35, -19,  -7,  -3,  -1,
 137, 152,  -1, 193,  75,  -5,  -3,  -1, 192,  11,  59,  -3,  -1, 176,  10,
  26,  -5,  -1, 180,  -1, 106, 166,  -3,  -1, 121, 151,  -3,  -1, 160,   9,
 144,  -9,  -3,  -1, 179, 136,  -3,  -1,  43,  90, 178,  -7,  -3,  -1, 165,
  27,  -1, 177, 105,  -1, 150, 164, -17,  -9,  -5,  -3,  -1,  74, 120, 135,
  -1,  58, 163,  -3,  -1,  89, 149,  -1,  42, 162,  -7,  -3,  -1, 161, 104,
  -1, 134, 119,  -3,  -1,  73, 148,  -1,  57, 147, -63, -31, -15,  -7,  -3,
  -1,  88, 133,  -1,  41, 103,  -3,  -1, 118, 146,  -1,  25, 145,  -7,  -3,
  -1,  72, 132,  -1,  87, 117,  -3,  -1,  56, 131,  -1, 102,  40, -17,  -7,
  -3,  -1, 130,  24,  -1,  71, 116,  -5,  -1, 129,  -1,   8, 128,  -1,  86,
 101,  -7,  -5,  -1,  23,  -1,   7, 112, 115,  -3,  -1,  55,  39, 114, -15,
  -7,  -3,  -1,  70, 100,  -1,  85, 113,  -3,  -1,  54,  99,  -1,  69,  84,
  -7,  -3,  -1,  38,  98,  -1,  22,  97,  -5,  -3,  -1,   6,  96,  53,  -1,
  83,  68, -51, -37, -23, -15,  -9,  -3,  -1,  37,  82,  -1,  21,  -1,   5,
  80,  -1,  81,  -1,  52,  67,  -3,  -1,  36,  66,  -1,  51,  20,  -9,  -5,
  -1,  65,  -1,   4,  64,  -1,  35,  50,  -1,  19,  49,  -7,  -5,  -3,  -1,
   3,  48,  34,  18,  -1,  33,  -1,   2,  32,  -3,  -1,  17,   1,  -1,  16,
   0
};

short tab_c0[] =
{
 -29, -21, -13,  -7,  -3,  -1,  11,  15,  -1,  13,  14,  -3,  -1,   7,   5,
   9,  -3,  -1,   6,   3,  -1,  10,  12,  -3,  -1,   2,   1,  -1,   4,   8,
   0
};

short tab_c1[] =
{
 -15,  -7,  -3,  -1,  15,  14,  -1,  13,  12,  -3,  -1,  11,  10,  -1,   9,
   8,  -7,  -3,  -1,   7,   6,  -1,   5,   4,  -3,  -1,   3,   2,  -1,   1,
   0
};



newhuff ht[] = 
{
 { /* 0 */ 0 , tab0  } ,
 { /* 2 */ 0 , tab1  } ,
 { /* 3 */ 0 , tab2  } ,
 { /* 3 */ 0 , tab3  } ,
 { /* 0 */ 0 , tab0  } ,
 { /* 4 */ 0 , tab5  } ,
 { /* 4 */ 0 , tab6  } ,
 { /* 6 */ 0 , tab7  } ,
 { /* 6 */ 0 , tab8  } ,
 { /* 6 */ 0 , tab9  } ,
 { /* 8 */ 0 , tab10 } ,
 { /* 8 */ 0 , tab11 } ,
 { /* 8 */ 0 , tab12 } ,
 { /* 16 */ 0 , tab13 } ,
 { /* 0  */ 0 , tab0  } ,
 { /* 16 */ 0 , tab15 } ,

 { /* 16 */ 1 , tab16 } ,
 { /* 16 */ 2 , tab16 } ,
 { /* 16 */ 3 , tab16 } ,
 { /* 16 */ 4 , tab16 } ,
 { /* 16 */ 6 , tab16 } ,
 { /* 16 */ 8 , tab16 } ,
 { /* 16 */ 10, tab16 } ,
 { /* 16 */ 13, tab16 } ,
 { /* 16 */ 4 , tab24 } ,
 { /* 16 */ 5 , tab24 } ,
 { /* 16 */ 6 , tab24 } ,
 { /* 16 */ 7 , tab24 } ,
 { /* 16 */ 8 , tab24 } ,
 { /* 16 */ 9 , tab24 } ,
 { /* 16 */ 11, tab24 } ,
 { /* 16 */ 13, tab24 }
};

newhuff htc[] = 
{
 { /* 1 , 1 , */ 0 , tab_c0 } ,
 { /* 1 , 1 , */ 0 , tab_c1 }
};


} // namespace

extern "C" double INT123_init_layer3_gainpow2(mpg123_handle* /*fr*/, int i) {
    // Binary: exp2(-0.25 * (i + 210)), fr unused (TERAMATI).
    return std::exp2(-0.25 * (double)(i + 210));
}

extern "C" void INT123_init_layer3(void) {
    const double M_PI_ = 3.14159265358979323846;
    const double M_SQRT2_ = 1.41421356237309504880;
    int i, j, k, l;
    for (i = 0; i < 8207; i++)
        ispow[i] = std::pow((double)i, 4.0 / 3.0);
    for (i = 0; i < 8; i++) {
        const double Ci[8] = {-0.6, -0.535, -0.33, -0.185,
                              -0.095, -0.041, -0.0142, -0.0037};
        double sq = std::sqrt(1.0 + Ci[i] * Ci[i]);
        aa_cs[i] = 1.0 / sq;
        aa_ca[i] = Ci[i] / sq;
    }
    for (i = 0; i < 18; i++) {
        win[0][i] = win[1][i] =
            0.5 * std::sin(M_PI_ / 72.0 * (2 * i + 1)) /
            std::cos(M_PI_ * (2 * i + 19) / 72.0);
        win[0][i + 18] = win[3][i + 18] =
            0.5 * std::sin(M_PI_ / 72.0 * (2 * (i + 18) + 1)) /
            std::cos(M_PI_ * (2 * (i + 18) + 19) / 72.0);
    }
    for (i = 0; i < 6; i++) {
        win[1][i + 18] = 0.5 / std::cos(M_PI_ * (2 * (i + 18) + 19) / 72.0);
        win[3][i + 12] = 0.5 / std::cos(M_PI_ * (2 * (i + 12) + 19) / 72.0);
        win[1][i + 24] = 0.5 * std::sin(M_PI_ / 24.0 * (2 * i + 13)) /
                         std::cos(M_PI_ * (2 * (i + 24) + 19) / 72.0);
        win[1][i + 30] = win[3][i] = 0.0;
        win[3][i + 6] = 0.5 * std::sin(M_PI_ / 24.0 * (2 * i + 1)) /
                        std::cos(M_PI_ * (2 * (i + 6) + 19) / 72.0);
    }
    for (i = 0; i < 9; i++) COS9[i] = std::cos(M_PI_ / 18.0 * i);
    for (i = 0; i < 9; i++)
        tfcos36[i] = 0.5 / std::cos(M_PI_ * (i * 2 + 1) / 36.0);
    for (i = 0; i < 3; i++)
        tfcos12[i] = 0.5 / std::cos(M_PI_ * (i * 2 + 1) / 12.0);
    COS6_1 = std::cos(M_PI_ / 6.0);
    COS6_2 = std::cos(M_PI_ / 6.0 * 2);
    cos9[0] = std::cos(1.0 * M_PI_ / 9.0);
    cos9[1] = std::cos(5.0 * M_PI_ / 9.0);
    cos9[2] = std::cos(7.0 * M_PI_ / 9.0);
    cos18[0] = std::cos(1.0 * M_PI_ / 18.0);
    cos18[1] = std::cos(11.0 * M_PI_ / 18.0);
    cos18[2] = std::cos(13.0 * M_PI_ / 18.0);
    for (i = 0; i < 12; i++)
        win[2][i] = 0.5 * std::sin(M_PI_ / 24.0 * (2 * i + 1)) /
                    std::cos(M_PI_ * (2 * i + 7) / 24.0);
    for (i = 0; i < 32; i++) {
        if (i < 16) {
            double t = std::tan((double)i * M_PI_ / 12.0);
            tan1_1[i] = t / (1.0 + t);
            tan2_1[i] = 1.0 / (1.0 + t);
            tan1_2[i] = M_SQRT2_ * t / (1.0 + t);
            tan2_2[i] = M_SQRT2_ / (1.0 + t);
        }
        for (j = 0; j < 2; j++) {
            double base = std::pow(2.0, -0.25 * (j + 1.0));
            double p1 = 1.0, p2 = 1.0;
            if (i > 0) {
                if (i & 1) p1 = std::pow(base, (i + 1.0) * 0.5);
                else p2 = std::pow(base, i * 0.5);
            }
            pow1_1[j][i] = p1;
            pow2_1[j][i] = p2;
            pow1_2[j][i] = M_SQRT2_ * p1;
            pow2_2[j][i] = M_SQRT2_ * p2;
        }
    }
    for (j = 0; j < 4; j++) {
        const int len[4] = {36, 36, 12, 36};
        for (i = 0; i < len[j]; i += 2) win1[j][i] = +win[j][i];
        for (i = 1; i < len[j]; i += 2) win1[j][i] = -win[j][i];
    }
    for (j = 0; j < 9; j++) {
        const bandInfoStruct* bi = &bandInfo[j];
        int* mp;
        int cb, lwin;
        const int* bdf;
        mp = map_[j][0] = mapbuf0[j];
        bdf = bi->longDiff;
        for (i = 0, cb = 0; cb < 8; cb++, i += *bdf++) {
            *mp++ = (*bdf) >> 1;
            *mp++ = i;
            *mp++ = 3;
            *mp++ = cb;
        }
        bdf = bi->shortDiff + 3;
        for (cb = 3; cb < 13; cb++) {
            int len = (*bdf++) >> 1;
            for (lwin = 0; lwin < 3; lwin++) {
                *mp++ = len;
                *mp++ = i + lwin;
                *mp++ = lwin;
                *mp++ = cb;
            }
            i += 6 * len;
        }
        mapend[j][0] = mp;
        mp = map_[j][1] = mapbuf1[j];
        bdf = bi->shortDiff;
        for (i = 0, cb = 0; cb < 13; cb++) {
            int len = (*bdf++) >> 1;
            for (lwin = 0; lwin < 3; lwin++) {
                *mp++ = len;
                *mp++ = i + lwin;
                *mp++ = lwin;
                *mp++ = cb;
            }
            i += 6 * len;
        }
        mapend[j][1] = mp;
        mp = map_[j][2] = mapbuf2[j];
        bdf = bi->longDiff;
        for (cb = 0; cb < 22; cb++) {
            *mp++ = (*bdf++) >> 1;
            *mp++ = cb;
        }
        mapend[j][2] = mp;
    }
    for (i = 0; i < 5; i++)
        for (j = 0; j < 6; j++)
            for (k = 0; k < 6; k++) {
                int n = k + j * 6 + i * 36;
                i_slen2[n] = (unsigned)(i | (j << 3) | (k << 6) | (3 << 12));
            }
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            for (k = 0; k < 4; k++) {
                int n = k + j * 4 + i * 16;
                i_slen2[n + 180] = (unsigned)(i | (j << 3) | (k << 6) | (4 << 12));
            }
    for (i = 0; i < 4; i++)
        for (j = 0; j < 3; j++) {
            int n = j + i * 3;
            i_slen2[n + 244] = (unsigned)(i | (j << 3) | (5 << 12));
            n_slen2[n + 500] = (unsigned)(i | (j << 3) | (2 << 12) | (1 << 15));
        }
    for (i = 0; i < 5; i++)
        for (j = 0; j < 5; j++)
            for (k = 0; k < 4; k++)
                for (l = 0; l < 4; l++) {
                    int n = l + k * 4 + j * 16 + i * 80;
                    n_slen2[n] = (unsigned)(i | (j << 3) | (k << 6) | (l << 9));
                }
    for (i = 0; i < 5; i++)
        for (j = 0; j < 5; j++)
            for (k = 0; k < 4; k++) {
                int n = k + j * 4 + i * 20;
                n_slen2[n + 400] = (unsigned)(i | (j << 3) | (k << 6) | (1 << 12));
            }
}

extern "C" void INT123_init_layer3_stuff(
    mpg123_handle* fr, double (*gainpow2)(mpg123_handle*, int)) {
    // i in [-256,122): 378 entries (TERAMATI loop bounds).
    for (int i = -256; i < 118 + 4; i++) fr->gainpow2[i + 256] = gainpow2(fr, i);
    for (int j = 0; j < 9; j++) {
        for (int i = 0; i < 23; i++) {
            fr->longLimit[j][i] = (bandInfo[j].longIdx[i] - 1 + 8) / 18 + 1;
            if (fr->longLimit[j][i] > fr->down_sample_sblimit)
                fr->longLimit[j][i] = fr->down_sample_sblimit;
        }
        for (int i = 0; i < 14; i++) {
            fr->shortLimit[j][i] = (bandInfo[j].shortIdx[i] - 1) / 18 + 1;
            if (fr->shortLimit[j][i] > fr->down_sample_sblimit)
                fr->shortLimit[j][i] = fr->down_sample_sblimit;
        }
    }
}

extern "C" int III_get_scale_factors_1(mpg123_handle* fr, int* scf,
                                       gr_info_s* gr_info, int /*ch*/,
                                       int /*gr*/) {
    const unsigned char slen[2][16] = {
        {0, 0, 0, 0, 3, 1, 1, 1, 2, 2, 2, 3, 3, 3, 4, 4},
        {0, 1, 2, 3, 0, 1, 2, 3, 1, 2, 3, 1, 2, 3, 2, 3}};
    int numbits;
    int num0 = slen[0][gr_info->scalefac_compress];
    int num1 = slen[1][gr_info->scalefac_compress];
    if (gr_info->block_type == 2) {
        int i = 18;
        numbits = (num0 + num1) * 18;
        if (gr_info->mixed_block_flag) {
            for (i = 8; i; i--) *scf++ = (int)getbits_fast(fr, num0);
            i = 9;
            numbits -= num0;
        }
        for (; i; i--) *scf++ = (int)getbits_fast(fr, num0);
        for (i = 18; i; i--) *scf++ = (int)getbits_fast(fr, num1);
        *scf++ = 0; *scf++ = 0; *scf++ = 0;
    } else {
        int i;
        int scfsi = gr_info->scfsi;
        if (scfsi < 0) {
            for (i = 11; i; i--) *scf++ = (int)getbits_fast(fr, num0);
            for (i = 10; i; i--) *scf++ = (int)getbits_fast(fr, num1);
            numbits = (num0 + num1) * 10 + num0;
            *scf++ = 0;
        } else {
            numbits = 0;
            if (!(scfsi & 0x8)) {
                for (i = 0; i < 6; i++) *scf++ = (int)getbits_fast(fr, num0);
                numbits += num0 * 6;
            } else scf += 6;
            if (!(scfsi & 0x4)) {
                for (i = 0; i < 5; i++) *scf++ = (int)getbits_fast(fr, num0);
                numbits += num0 * 5;
            } else scf += 5;
            if (!(scfsi & 0x2)) {
                for (i = 0; i < 5; i++) *scf++ = (int)getbits_fast(fr, num1);
                numbits += num1 * 5;
            } else scf += 5;
            if (!(scfsi & 0x1)) {
                for (i = 0; i < 5; i++) *scf++ = (int)getbits_fast(fr, num1);
                numbits += num1 * 5;
            } else scf += 5;
            *scf++ = 0;
        }
    }
    return numbits;
}

extern "C" int III_get_scale_factors_2(mpg123_handle* fr, int* scf,
                                       gr_info_s* gr_info, int i_stereo) {
    const unsigned char* pnt;
    int i, j, n = 0, numbits = 0;
    unsigned int slen;
    const unsigned char stab[3][6][4] = {
        {{6, 5, 5, 5}, {6, 5, 7, 3}, {11, 10, 0, 0},
         {7, 7, 7, 0}, {6, 6, 6, 3}, {8, 8, 5, 0}},
        {{9, 9, 9, 9}, {9, 9, 12, 6}, {18, 18, 0, 0},
         {12, 12, 12, 0}, {12, 9, 9, 6}, {15, 12, 9, 0}},
        {{6, 9, 9, 9}, {6, 9, 12, 6}, {15, 18, 0, 0},
         {6, 15, 12, 0}, {6, 12, 9, 6}, {6, 18, 9, 0}}};
    if (i_stereo)
        slen = i_slen2[gr_info->scalefac_compress >> 1];
    else
        slen = n_slen2[gr_info->scalefac_compress];
    gr_info->preflag = (slen >> 15) & 0x1;
    n = 0;
    if (gr_info->block_type == 2) {
        n++;
        if (gr_info->mixed_block_flag) n++;
    }
    pnt = stab[n][(slen >> 12) & 0x7];
    for (i = 0; i < 4; i++) {
        int num = (int)(slen & 0x7);
        slen >>= 3;
        if (num) {
            for (j = 0; j < (int)pnt[i]; j++)
                *scf++ = (int)getbits_fast(fr, num);
            numbits += pnt[i] * num;
        } else
            for (j = 0; j < (int)pnt[i]; j++) *scf++ = 0;
    }
    n = (n << 1) + 1;
    for (i = 0; i < n; i++) *scf++ = 0;
    return numbits;
}

namespace {
const int pretab1[22] = {0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,2,2,3,3,3,2,0};
const int pretab2[22] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
} // namespace

extern "C" int III_dequantize_sample(mpg123_handle* fr,
                                     real xr[SBLIMIT][SSLIMIT], int* scf,
                                     gr_info_s* gr_info, int sfreq,
                                     int part2bits) {
    int shift = 1 + (int)gr_info->scalefac_scale;
    real* xrpnt = (real*)xr;
    int l[3], l3;
    int part2remain = (int)gr_info->part2_3_length - part2bits;
    int* me = nullptr;
    // QUIRK (TERAMATI): mask is 32-bit and BITSHIFT == 24
    // (cmp num,#0x17 in REFRESH_MASK), i.e. the build's long is
    // 32-bit (Windows LLP64 heritage), not arm64 LP64's 56.
    constexpr int BITSHIFT = 24;
    int num = getbitoffset(fr);
    std::int32_t mask;
    mask = (std::int32_t)(((std::uint32_t)getbits(fr, num)) << BITSHIFT);
    mask = (std::int32_t)((std::uint32_t)mask << (8 - num));
    part2remain -= num;
#define REFRESH_MASK()                                                     \
    while (num < BITSHIFT) {                                               \
        mask |= (std::int32_t)(((std::uint32_t)getbyte(fr)) << (BITSHIFT - num));          \
        num += 8;                                                          \
        part2remain -= 8;                                                  \
    }
    {
        int bv = (int)gr_info->big_values;
        int region1 = (int)gr_info->region1start;
        int region2 = (int)gr_info->region2start;
        // QUIRK (TERAMATI): no region1>region2 guard/message in the
        // binary (string absent, l[] computed directly); upstream
        // returns 1 there. Reproduced as-is.
        l3 = ((576 >> 1) - bv) >> 1;
        if (bv <= region1) {
            l[0] = bv; l[1] = 0; l[2] = 0;
        } else {
            l[0] = region1;
            if (bv <= region2) {
                l[1] = bv - l[0]; l[2] = 0;
            } else {
                l[1] = region2 - l[0]; l[2] = bv - region2;
            }
        }
    }
    if (gr_info->block_type == 2) {
        int i, max[4];
        int step = 0, lwin = 3, cb = 0;
        real v = 0.0;
        int *m, mc;
        if (gr_info->mixed_block_flag) {
            max[3] = -1;
            max[0] = max[1] = max[2] = 2;
            m = map_[sfreq][0];
            me = mapend[sfreq][0];
        } else {
            max[0] = max[1] = max[2] = max[3] = -1;
            m = map_[sfreq][1];
            me = mapend[sfreq][1];
        }
        mc = 0;
        for (i = 0; i < 2; i++) {
            int lp = l[i];
            newhuff* h = ht + gr_info->table_select[i];
            for (; lp; lp--, mc--) {
                int x, y;
                if (!mc) {
                    mc = *m++;
                    xrpnt = ((real*)xr) + (*m++);
                    lwin = *m++;
                    cb = *m++;
                    if (lwin == 3) {
                        v = gr_info->pow2gain[(*scf++) << shift];
                        step = 1;
                    } else {
                        v = gr_info->full_gain[lwin][(*scf++) << shift];
                        step = 3;
                    }
                }
                {
                    short* val = h->table;
                    REFRESH_MASK();
                    while ((y = *val++) < 0) {
                        if (mask < 0) val -= y;
                        num--;
                        mask = (std::int32_t)((std::uint32_t)mask << 1);
                    }
                    x = y >> 4;
                    y &= 0xf;
                }
                if (x == 15 && h->linbits) {
                    max[lwin] = cb;
                    REFRESH_MASK();
                    x += (int)(((std::uint32_t)mask) >>
                               (BITSHIFT + 8 - (int)h->linbits));
                    num -= (int)h->linbits + 1;
                    mask = (std::int32_t)((std::uint32_t)mask << h->linbits);
                    *xrpnt = (mask < 0 ? -ispow[x] : ispow[x]) * v;
                    mask = (std::int32_t)((std::uint32_t)mask << 1);
                } else if (x) {
                    max[lwin] = cb;
                    *xrpnt = (mask < 0 ? -ispow[x] : ispow[x]) * v;
                    num--;
                    mask = (std::int32_t)((std::uint32_t)mask << 1);
                } else *xrpnt = 0.0;
                xrpnt += step;
                if (y == 15 && h->linbits) {
                    max[lwin] = cb;
                    REFRESH_MASK();
                    y += (int)(((std::uint32_t)mask) >>
                               (BITSHIFT + 8 - (int)h->linbits));
                    num -= (int)h->linbits + 1;
                    mask = (std::int32_t)((std::uint32_t)mask << h->linbits);
                    *xrpnt = (mask < 0 ? -ispow[y] : ispow[y]) * v;
                    mask = (std::int32_t)((std::uint32_t)mask << 1);
                } else if (y) {
                    max[lwin] = cb;
                    *xrpnt = (mask < 0 ? -ispow[y] : ispow[y]) * v;
                    num--;
                    mask = (std::int32_t)((std::uint32_t)mask << 1);
                } else *xrpnt = 0.0;
                xrpnt += step;
            }
        }
        for (; l3 && (part2remain + num > 0); l3--) {
            newhuff* h;
            short* val;
            short a;
            if (!(xrpnt < &xr[SBLIMIT][0] + 5)) {
                if (NOQUIET(fr))
                    std::fprintf(stderr,
                        "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/layer3.c:%i] error: attempted xrpnt overflow (%p !< %p)\n",
                        840, (void*)xrpnt, (void*)&xr[SBLIMIT][0]);
                return 2;
            }
            h = htc + gr_info->count1table_select;
            val = h->table;
            REFRESH_MASK();
            while ((a = *val++) < 0) {
                if (mask < 0) val -= a;
                num--;
                mask = (std::int32_t)((std::uint32_t)mask << 1);
            }
            if (part2remain + num <= 0) {
                num -= part2remain + num;
                break;
            }
            for (i = 0; i < 4; i++) {
                if (!(i & 1)) {
                    if (!mc) {
                        mc = *m++;
                        xrpnt = ((real*)xr) + (*m++);
                        lwin = *m++;
                        cb = *m++;
                        if (lwin == 3) {
                            v = gr_info->pow2gain[(*scf++) << shift];
                            step = 1;
                        } else {
                            v = gr_info->full_gain[lwin][(*scf++) << shift];
                            step = 3;
                        }
                    }
                    mc--;
                }
                if (a & (0x8 >> i)) {
                    max[lwin] = cb;
                    if (part2remain + num <= 0) break;
                    *xrpnt = mask < 0 ? -v : v;
                    num--;
                    mask = (std::int32_t)((std::uint32_t)mask << 1);
                } else *xrpnt = 0.0;
                xrpnt += step;
            }
        }
        if (lwin < 3) {
            while (true) {
                for (; mc > 0; mc--) {
                    *xrpnt = 0.0; xrpnt += 3;
                    *xrpnt = 0.0; xrpnt += 3;
                }
                if (m >= me) break;
                mc = *m++;
                xrpnt = ((real*)xr) + *m++;
                if (*m++ == 0) break;
                m++; // cb
            }
        }
        gr_info->maxband[0] = max[0] + 1;
        gr_info->maxband[1] = max[1] + 1;
        gr_info->maxband[2] = max[2] + 1;
        gr_info->maxbandl = max[3] + 1;
        {
            int rmax = max[0] > max[1] ? max[0] : max[1];
            rmax = (rmax > max[2] ? rmax : max[2]) + 1;
            gr_info->maxb = (unsigned)(rmax ? fr->shortLimit[sfreq][rmax]
                                            : fr->longLimit[sfreq][max[3] + 1]);
        }
    } else {
        const int* pretab = gr_info->preflag ? pretab1 : pretab2;
        int i, max = -1;
        int cb = 0;
        int* m = map_[sfreq][2];
        real v = 0.0;
        int mc = 0;
        for (i = 0; i < 3; i++) {
            int lp = l[i];
            newhuff* h = ht + gr_info->table_select[i];
            for (; lp; lp--, mc--) {
                int x, y;
                if (!mc) {
                    mc = *m++;
                    cb = *m++;
                    v = gr_info->pow2gain[((*scf++) + (*pretab++)) << shift];
                }
                {
                    short* val = h->table;
                    REFRESH_MASK();
                    while ((y = *val++) < 0) {
                        if (mask < 0) val -= y;
                        num--;
                        mask = (std::int32_t)((std::uint32_t)mask << 1);
                    }
                    x = y >> 4;
                    y &= 0xf;
                }
                if (x == 15 && h->linbits) {
                    max = cb;
                    REFRESH_MASK();
                    x += (int)(((std::uint32_t)mask) >>
                               (BITSHIFT + 8 - (int)h->linbits));
                    num -= (int)h->linbits + 1;
                    mask = (std::int32_t)((std::uint32_t)mask << h->linbits);
                    *xrpnt++ = (mask < 0 ? -ispow[x] : ispow[x]) * v;
                    mask = (std::int32_t)((std::uint32_t)mask << 1);
                } else if (x) {
                    max = cb;
                    *xrpnt++ = (mask < 0 ? -ispow[x] : ispow[x]) * v;
                    num--;
                    mask = (std::int32_t)((std::uint32_t)mask << 1);
                } else *xrpnt++ = 0.0;
                if (y == 15 && h->linbits) {
                    max = cb;
                    REFRESH_MASK();
                    y += (int)(((std::uint32_t)mask) >>
                               (BITSHIFT + 8 - (int)h->linbits));
                    num -= (int)h->linbits + 1;
                    mask = (std::int32_t)((std::uint32_t)mask << h->linbits);
                    *xrpnt++ = (mask < 0 ? -ispow[y] : ispow[y]) * v;
                    mask = (std::int32_t)((std::uint32_t)mask << 1);
                } else if (y) {
                    max = cb;
                    *xrpnt++ = (mask < 0 ? -ispow[y] : ispow[y]) * v;
                    num--;
                    mask = (std::int32_t)((std::uint32_t)mask << 1);
                } else *xrpnt++ = 0.0;
            }
        }
        for (; l3 && (part2remain + num > 0); l3--) {
            newhuff* h = htc + gr_info->count1table_select;
            short* val = h->table;
            short a;
            REFRESH_MASK();
            while ((a = *val++) < 0) {
                if (mask < 0) val -= a;
                num--;
                mask = (std::int32_t)((std::uint32_t)mask << 1);
            }
            if (part2remain + num <= 0) {
                num -= part2remain + num;
                break;
            }
            for (i = 0; i < 4; i++) {
                if (!(i & 1)) {
                    if (!mc) {
                        mc = *m++;
                        cb = *m++;
                        v = gr_info->pow2gain[((*scf++) + (*pretab++)) << shift];
                    }
                    mc--;
                }
                if (a & (0x8 >> i)) {
                    max = cb;
                    if (part2remain + num <= 0) break;
                    *xrpnt++ = mask < 0 ? -v : v;
                    num--;
                    mask = (std::int32_t)((std::uint32_t)mask << 1);
                } else *xrpnt++ = 0.0;
            }
        }
        gr_info->maxbandl = max + 1;
        gr_info->maxb = (unsigned)fr->longLimit[sfreq][gr_info->maxbandl];
    }
    part2remain += num;
    backbits(fr, num);
    while (xrpnt < &xr[SBLIMIT][0]) *xrpnt++ = 0.0;
    while (part2remain > 16) {
        skipbits(fr, 16);
        part2remain -= 16;
    }
    if (part2remain > 0) skipbits(fr, part2remain);
    else if (part2remain < 0) {
        return 1; // can't rewind
    }
    return 0;
#undef REFRESH_MASK
}

extern "C" void INT123_dct36(real* inbuf, real* o1, real* o2, real* wintab,
                             real* tsbuf) {
    real tmp[18];
    real* in = inbuf;
    in[17] += in[16]; in[16] += in[15]; in[15] += in[14];
    in[14] += in[13]; in[13] += in[12]; in[12] += in[11];
    in[11] += in[10]; in[10] += in[9];  in[9] += in[8];
    in[8] += in[7];   in[7] += in[6];   in[6] += in[5];
    in[5] += in[4];   in[4] += in[3];   in[3] += in[2];
    in[2] += in[1];   in[1] += in[0];
    in[17] += in[15]; in[15] += in[13]; in[13] += in[11]; in[11] += in[9];
    in[9] += in[7];   in[7] += in[5];   in[5] += in[3];   in[3] += in[1];
    {
        real t3;
        {
            real t0, t1, t2;
            t0 = COS6_2 * (in[8] + in[16] - in[4]);
            t1 = COS6_2 * in[12];
            t3 = in[0];
            t2 = t3 - t1 - t1;
            tmp[1] = tmp[7] = t2 - t0;
            tmp[4] = t2 + t0 + t0;
            t3 += t1;
            t2 = COS6_1 * (in[10] + in[14] - in[2]);
            tmp[1] -= t2;
            tmp[7] += t2;
        }
        {
            real t0, t1, t2;
            t0 = cos9[0] * (in[4] + in[8]);
            t1 = cos9[1] * (in[8] - in[16]);
            t2 = cos9[2] * (in[4] + in[16]);
            tmp[2] = tmp[6] = t3 - t0 - t2;
            tmp[0] = tmp[8] = t3 + t0 + t1;
            tmp[3] = tmp[5] = t3 - t1 + t2;
        }
    }
    {
        real t1, t2, t3;
        t1 = cos18[0] * (in[2] + in[10]);
        t2 = cos18[1] * (in[10] - in[14]);
        t3 = COS6_1 * in[6];
        {
            real t0 = t1 + t2 + t3;
            tmp[0] += t0;
            tmp[8] -= t0;
        }
        t2 -= t3;
        t1 -= t3;
        t3 = cos18[2] * (in[2] + in[14]);
        t1 += t3;
        tmp[3] += t1;
        tmp[5] -= t1;
        t2 -= t3;
        tmp[2] += t2;
        tmp[6] -= t2;
    }
    {
        real t0, t1, t2, t3, t4, t5, t6, t7;
        t1 = COS6_2 * in[13];
        t2 = COS6_2 * (in[9] + in[17] - in[5]);
        t3 = in[1] + t1;
        t4 = in[1] - t1 - t1;
        t5 = t4 - t2;
        t0 = cos9[0] * (in[5] + in[9]);
        t1 = cos9[1] * (in[9] - in[17]);
        tmp[13] = (t4 + t2 + t2) * tfcos36[17 - 13];
        t2 = cos9[2] * (in[5] + in[17]);
        t6 = t3 - t0 - t2;
        t0 += t3 + t1;
        t3 += t2 - t1;
        t2 = cos18[0] * (in[3] + in[11]);
        t4 = cos18[1] * (in[11] - in[15]);
        t7 = COS6_1 * in[7];
        t1 = t2 + t4 + t7;
        tmp[17] = (t0 + t1) * tfcos36[17 - 17];
        tmp[9] = (t0 - t1) * tfcos36[17 - 9];
        t1 = cos18[2] * (in[3] + in[15]);
        t2 += t1 - t7;
        tmp[14] = (t3 + t2) * tfcos36[17 - 14];
        t0 = COS6_1 * (in[11] + in[15] - in[3]);
        tmp[12] = (t3 - t2) * tfcos36[17 - 12];
        t4 -= t1 + t7;
        tmp[16] = (t5 - t0) * tfcos36[17 - 16];
        tmp[10] = (t5 + t0) * tfcos36[17 - 10];
        tmp[15] = (t6 + t4) * tfcos36[17 - 15];
        tmp[11] = (t6 - t4) * tfcos36[17 - 11];
    }
    for (int v = 0; v < 9; v++) {
        real tmpval = tmp[v] + tmp[17 - v];
        o2[9 + v] = tmpval * wintab[27 + v];
        o2[8 - v] = tmpval * wintab[26 - v];
        tmpval = tmp[v] - tmp[17 - v];
        tsbuf[SBLIMIT * (8 - v)] = o1[8 - v] + tmpval * wintab[8 - v];
        tsbuf[SBLIMIT * (9 + v)] = o1[9 + v] + tmpval * wintab[9 + v];
    }
}

extern "C" void dct12(real* in, real* rawout1, real* rawout2, real* wi,
                      real* ts) {
#define DCT12_PART1(in_)                                                   \
    in5 = in_[5 * 3]; in5 += (in4 = in_[4 * 3]);                           \
    in4 += (in3 = in_[3 * 3]); in3 += (in2 = in_[2 * 3]);                  \
    in2 += (in1 = in_[1 * 3]); in1 += (in0 = in_[0 * 3]);                  \
    in5 += in3; in3 += in1;                                                \
    in2 = in2 * COS6_1; in3 = in3 * COS6_1;
#define DCT12_PART2                                                        \
    in0 += in4 * COS6_2;                                                   \
    in4 = in0 + in2; in0 -= in2;                                           \
    in1 += in5 * COS6_2;                                                   \
    in5 = (in1 + in3) * tfcos12[0];                                        \
    in1 = (in1 - in3) * tfcos12[2];                                        \
    in3 = in4 + in5; in4 -= in5;                                           \
    in2 = in0 + in1; in0 -= in1;
    {
        real in0, in1, in2, in3, in4, in5;
        real* out1 = rawout1;
        ts[SBLIMIT * 0] = out1[0]; ts[SBLIMIT * 1] = out1[1];
        ts[SBLIMIT * 2] = out1[2]; ts[SBLIMIT * 3] = out1[3];
        ts[SBLIMIT * 4] = out1[4]; ts[SBLIMIT * 5] = out1[5];
        DCT12_PART1(in)
        {
            real tmp0, tmp1 = (in0 - in4);
            real tmp2 = (in1 - in5) * tfcos12[1];
            tmp0 = tmp1 + tmp2;
            tmp1 -= tmp2;
            ts[(17 - 1) * SBLIMIT] = out1[17 - 1] + tmp0 * wi[11 - 1];
            ts[(12 + 1) * SBLIMIT] = out1[12 + 1] + tmp0 * wi[6 + 1];
            ts[(6 + 1) * SBLIMIT] = out1[6 + 1] + tmp1 * wi[1];
            ts[(11 - 1) * SBLIMIT] = out1[11 - 1] + tmp1 * wi[5 - 1];
        }
        DCT12_PART2
        ts[(17 - 0) * SBLIMIT] = out1[17 - 0] + in2 * wi[11 - 0];
        ts[(12 + 0) * SBLIMIT] = out1[12 + 0] + in2 * wi[6 + 0];
        ts[(12 + 2) * SBLIMIT] = out1[12 + 2] + in3 * wi[6 + 2];
        ts[(17 - 2) * SBLIMIT] = out1[17 - 2] + in3 * wi[11 - 2];
        ts[(6 + 0) * SBLIMIT] = out1[6 + 0] + in0 * wi[0];
        ts[(11 - 0) * SBLIMIT] = out1[11 - 0] + in0 * wi[5 - 0];
        ts[(6 + 2) * SBLIMIT] = out1[6 + 2] + in4 * wi[2];
        ts[(11 - 2) * SBLIMIT] = out1[11 - 2] + in4 * wi[5 - 2];
    }
    in++;
    {
        real in0, in1, in2, in3, in4, in5;
        real* out2 = rawout2;
        DCT12_PART1(in)
        {
            real tmp0, tmp1 = (in0 - in4);
            real tmp2 = (in1 - in5) * tfcos12[1];
            tmp0 = tmp1 + tmp2;
            tmp1 -= tmp2;
            out2[5 - 1] = tmp0 * wi[11 - 1];
            out2[0 + 1] = tmp0 * wi[6 + 1];
            ts[(12 + 1) * SBLIMIT] += tmp1 * wi[1];
            ts[(17 - 1) * SBLIMIT] += tmp1 * wi[5 - 1];
        }
        DCT12_PART2
        out2[5 - 0] = in2 * wi[11 - 0];
        out2[0 + 0] = in2 * wi[6 + 0];
        out2[0 + 2] = in3 * wi[6 + 2];
        out2[5 - 2] = in3 * wi[11 - 2];
        ts[(12 + 0) * SBLIMIT] += in0 * wi[0];
        ts[(17 - 0) * SBLIMIT] += in0 * wi[5 - 0];
        ts[(12 + 2) * SBLIMIT] += in4 * wi[2];
        ts[(17 - 2) * SBLIMIT] += in4 * wi[5 - 2];
    }
    in++;
    {
        real in0, in1, in2, in3, in4, in5;
        real* out2 = rawout2;
        out2[12] = out2[13] = out2[14] = out2[15] = out2[16] = out2[17] = 0.0;
        DCT12_PART1(in)
        {
            real tmp0, tmp1 = (in0 - in4);
            real tmp2 = (in1 - in5) * tfcos12[1];
            tmp0 = tmp1 + tmp2;
            tmp1 -= tmp2;
            out2[11 - 1] = tmp0 * wi[11 - 1];
            out2[6 + 1] = tmp0 * wi[6 + 1];
            out2[0 + 1] += tmp1 * wi[1];
            out2[5 - 1] += tmp1 * wi[5 - 1];
        }
        DCT12_PART2
        out2[11 - 0] = in2 * wi[11 - 0];
        out2[6 + 0] = in2 * wi[6 + 0];
        out2[6 + 2] = in3 * wi[6 + 2];
        out2[11 - 2] = in3 * wi[11 - 2];
        out2[0 + 0] += in0 * wi[0];
        out2[5 - 0] += in0 * wi[5 - 0];
        out2[0 + 2] += in4 * wi[2];
        out2[5 - 2] += in4 * wi[5 - 2];
    }
#undef DCT12_PART1
#undef DCT12_PART2
}

namespace {
struct III_sideinfo {
    unsigned main_data_begin = 0;
    unsigned private_bits = 0;
    struct { gr_info_s gr[2]; } ch[2];
};

// III_get_side_info, inlined into INT123_do_layer3 (TERAMATI strings).
int III_get_side_info(mpg123_handle* fr, III_sideinfo* si, int stereo,
                      int ms_stereo, long sfreq, int single) {
    int ch, gr;
    int powdiff = (single == SINGLE_MIX) ? 4 : 0;
    const int tabs[2][5] = {{2, 9, 5, 3, 4}, {1, 8, 1, 2, 9}};
    const int* tab = tabs[fr->lsf];
    si->main_data_begin = getbits(fr, tab[1]);
    if (si->main_data_begin > fr->bitreservoir) {
        if (VERBOSE2(fr))
            std::fprintf(stderr,
                "Note: missing %d bytes in bit reservoir for frame %li\n",
                (int)(si->main_data_begin - fr->bitreservoir),
                (long)fr->num);
        backbits(fr, tab[1]);
        if (fr->lsf == 0) {
            fr->wordpointer[0] = (unsigned char)(fr->bitreservoir >> 1);
            fr->wordpointer[1] =
                (unsigned char)((fr->bitreservoir & 1) << 7);
        } else
            fr->wordpointer[0] = (unsigned char)fr->bitreservoir;
        std::memset(fr->wordpointer + 2, 0, fr->ssize - 2);
        si->main_data_begin = getbits(fr, tab[1]);
    }
    fr->bitreservoir = fr->bitreservoir + (unsigned)fr->framesize -
                       (unsigned)fr->ssize -
                       (fr->error_protection ? 2u : 0u);
    if (fr->bitreservoir > (unsigned int)(fr->lsf == 0 ? 511 : 255))
        fr->bitreservoir = (unsigned)(fr->lsf == 0 ? 511 : 255);
    if (stereo == 1)
        si->private_bits = (unsigned)getbits_fast(fr, tab[2]);
    else
        si->private_bits = (unsigned)getbits_fast(fr, tab[3]);
    if (!fr->lsf)
        for (ch = 0; ch < stereo; ch++) {
            si->ch[ch].gr[0].scfsi = -1;
            si->ch[ch].gr[1].scfsi = (int)getbits_fast(fr, 4);
        }
    for (gr = 0; gr < tab[0]; gr++)
        for (ch = 0; ch < stereo; ch++) {
            gr_info_s* gr_info = &(si->ch[ch].gr[gr]);
            gr_info->part2_3_length = getbits(fr, 12);
            gr_info->big_values = getbits(fr, 9);
            if (gr_info->big_values > 288) {
                if (NOQUIET(fr))
                    std::fprintf(stderr,
                        "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/layer3.c:%i] error: big_values too large!\n", 459);
                gr_info->big_values = 288;
            }
            gr_info->pow2gain =
                fr->gainpow2 + 256 - getbits_fast(fr, 8) + powdiff;
            if (ms_stereo) gr_info->pow2gain += 2;
            gr_info->scalefac_compress = (unsigned)getbits(fr, tab[4]);
            if (get1bit(fr)) {
                int i;
                gr_info->block_type = (unsigned)getbits_fast(fr, 2);
                gr_info->mixed_block_flag = get1bit(fr);
                gr_info->table_select[0] = (unsigned)getbits_fast(fr, 5);
                gr_info->table_select[1] = (unsigned)getbits_fast(fr, 5);
                gr_info->table_select[2] = 0;
                for (i = 0; i < 3; i++)
                    gr_info->full_gain[i] =
                        gr_info->pow2gain + (getbits_fast(fr, 3) << 3);
                if (gr_info->block_type == 0) {
                    if (NOQUIET(fr))
                        std::fprintf(stderr,
                            "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/layer3.c:%i] error: Blocktype == 0 and window-switching == 1 not allowed.\n", 485);
                    return 1;
                }
                if ((!fr->lsf || (gr_info->block_type == 2)) && !fr->mpeg25) {
                    gr_info->region1start = 36 >> 1;
                    gr_info->region2start = 576 >> 1;
                } else if (fr->mpeg25) {
                    int r0c, r1c;
                    if ((gr_info->block_type == 2) &&
                        (!gr_info->mixed_block_flag)) r0c = 5;
                    else r0c = 7;
                    r1c = 20 - r0c;
                    gr_info->region1start =
                        (unsigned)(bandInfo[sfreq].longIdx[r0c + 1] >> 1);
                    gr_info->region2start =
                        (unsigned)(bandInfo[sfreq].longIdx[r0c + 1 + r1c + 1] >> 1);
                } else {
                    gr_info->region1start = 54 >> 1;
                    gr_info->region2start = 576 >> 1;
                }
            } else {
                int i, r0c, r1c;
                for (i = 0; i < 3; i++)
                    gr_info->table_select[i] =
                        (unsigned)getbits_fast(fr, 5);
                r0c = (int)getbits_fast(fr, 4);
                r1c = (int)getbits_fast(fr, 3);
                gr_info->region1start =
                    (unsigned)(bandInfo[sfreq].longIdx[r0c + 1] >> 1);
                gr_info->region2start =
                    (unsigned)(bandInfo[sfreq].longIdx[r0c + 1 + r1c + 1] >> 1);
                if (r0c + r1c + 2 > 22) gr_info->region2start = 576 >> 1;
                gr_info->block_type = 0;
                gr_info->mixed_block_flag = 0;
            }
            if (!fr->lsf) gr_info->preflag = get1bit(fr);
            gr_info->scalefac_scale = get1bit(fr);
            gr_info->count1table_select = get1bit(fr);
        }
    return 0;
}

// III_i_stereo, inlined into INT123_do_layer3.
void III_i_stereo(real xr_buf[2][SBLIMIT][SSLIMIT], int* scalefac,
                  gr_info_s* gr_info, int sfreq, int ms_stereo, int lsf) {
    real (*xr)[SBLIMIT * SSLIMIT] = (real (*)[SBLIMIT * SSLIMIT])xr_buf;
    const bandInfoStruct* bi = &bandInfo[sfreq];
    const real *tab1, *tab2;
    const real* tabs[3][2][2] = {
        {{tan1_1, tan2_1}, {tan1_2, tan2_2}},
        {{pow1_1[0], pow2_1[0]}, {pow1_2[0], pow2_2[0]}},
        {{pow1_1[1], pow2_1[1]}, {pow1_2[1], pow2_2[1]}}};
    int tab = lsf + (int)(gr_info->scalefac_compress & (unsigned)lsf);
    tab1 = tabs[tab][ms_stereo][0];
    tab2 = tabs[tab][ms_stereo][1];
    if (gr_info->block_type == 2) {
        int lwin, do_l = 0;
        if (gr_info->mixed_block_flag) do_l = 1;
        for (lwin = 0; lwin < 3; lwin++) {
            int is_p, sb, idx, sfb = gr_info->maxband[lwin];
            if (sfb > 3) do_l = 0;
            for (; sfb < 12; sfb++) {
                is_p = scalefac[sfb * 3 + lwin -
                                (int)gr_info->mixed_block_flag];
                if (is_p != 7) {
                    real t1 = tab1[is_p], t2 = tab2[is_p];
                    sb = bi->shortDiff[sfb];
                    idx = bi->shortIdx[sfb] + lwin;
                    for (; sb > 0; sb--, idx += 3) {
                        real v = xr[0][idx];
                        xr[0][idx] = v * t1;
                        xr[1][idx] = v * t2;
                    }
                }
            }
            is_p = scalefac[11 * 3 + lwin - (int)gr_info->mixed_block_flag];
            sb = bi->shortDiff[12];
            idx = bi->shortIdx[12] + lwin;
            if (is_p != 7) {
                real t1 = tab1[is_p], t2 = tab2[is_p];
                for (; sb > 0; sb--, idx += 3) {
                    real v = xr[0][idx];
                    xr[0][idx] = v * t1;
                    xr[1][idx] = v * t2;
                }
            }
        }
        if (do_l) {
            int sfb = gr_info->maxbandl;
            int idx;
            if (sfb > 21) return;
            idx = bi->longIdx[sfb];
            for (; sfb < 8; sfb++) {
                int sb = bi->longDiff[sfb];
                int is_p = scalefac[sfb];
                if (is_p != 7) {
                    real t1 = tab1[is_p], t2 = tab2[is_p];
                    for (; sb > 0; sb--, idx++) {
                        real v = xr[0][idx];
                        xr[0][idx] = v * t1;
                        xr[1][idx] = v * t2;
                    }
                } else idx += sb;
            }
        }
    } else {
        int sfb = gr_info->maxbandl;
        int is_p, idx;
        if (sfb > 21) return;
        idx = bi->longIdx[sfb];
        for (; sfb < 21; sfb++) {
            int sb = bi->longDiff[sfb];
            is_p = scalefac[sfb];
            if (is_p != 7) {
                real t1 = tab1[is_p], t2 = tab2[is_p];
                for (; sb > 0; sb--, idx++) {
                    real v = xr[0][idx];
                    xr[0][idx] = v * t1;
                    xr[1][idx] = v * t2;
                }
            } else idx += sb;
        }
        is_p = scalefac[20];
        if (is_p != 7) {
            real t1 = tab1[is_p], t2 = tab2[is_p];
            for (int sb = bi->longDiff[21]; sb > 0; sb--, idx++) {
                real v = xr[0][idx];
                xr[0][idx] = v * t1;
                xr[1][idx] = v * t2;
            }
        }
    }
}

// III_antialias, inlined into INT123_do_layer3.
void III_antialias(real xr[SBLIMIT][SSLIMIT], gr_info_s* gr_info) {
    int sblim;
    if (gr_info->block_type == 2) {
        if (!gr_info->mixed_block_flag) return;
        sblim = 1;
    } else sblim = (int)gr_info->maxb - 1;
    real* xr1 = (real*)xr[1];
    for (int sb = sblim; sb; sb--, xr1 += 10) {
        real *cs = aa_cs, *ca = aa_ca;
        real* xr2 = xr1;
        for (int ss = 7; ss >= 0; ss--) {
            real bu = *--xr2, bd = *xr1;
            *xr2 = bu * *cs - bd * *ca;
            *xr1++ = bd * *cs++ + bu * *ca++;
        }
    }
}

// III_hybrid, inlined into INT123_do_layer3 (dct36/dct12 calls
// TERAMATI: 4x INT123_dct36, 2x dct12).
void III_hybrid(real fsIn[SBLIMIT][SSLIMIT], real tsOut[SSLIMIT][SBLIMIT],
                int ch, gr_info_s* gr_info, mpg123_handle* fr) {
    real* tspnt = (real*)tsOut;
    real *rawout1, *rawout2;
    int bt = 0;
    std::size_t sb = 0;
    {
        int b = fr->hybrid_blc[ch];
        rawout1 = fr->hybrid_block[b][ch];
        b = -b + 1;
        rawout2 = fr->hybrid_block[b][ch];
        fr->hybrid_blc[ch] = b;
    }
    if (gr_info->mixed_block_flag) {
        sb = 2;
        INT123_dct36(fsIn[0], rawout1, rawout2, win[0], tspnt);
        INT123_dct36(fsIn[1], rawout1 + 18, rawout2 + 18, win1[0], tspnt + 1);
        rawout1 += 36; rawout2 += 36; tspnt += 2;
    }
    bt = (int)gr_info->block_type;
    if (bt == 2) {
        for (; sb < gr_info->maxb; sb += 2, tspnt += 2, rawout1 += 36,
             rawout2 += 36) {
            dct12(fsIn[sb], rawout1, rawout2, win[2], tspnt);
            dct12(fsIn[sb + 1], rawout1 + 18, rawout2 + 18, win1[2], tspnt + 1);
        }
    } else {
        for (; sb < gr_info->maxb; sb += 2, tspnt += 2, rawout1 += 36,
             rawout2 += 36) {
            INT123_dct36(fsIn[sb], rawout1, rawout2, win[bt], tspnt);
            INT123_dct36(fsIn[sb + 1], rawout1 + 18, rawout2 + 18, win1[bt],
                         tspnt + 1);
        }
    }
    for (; sb < SBLIMIT; sb++, tspnt++) {
        for (int i = 0; i < SSLIMIT; i++) {
            tspnt[i * SBLIMIT] = *rawout1++;
            *rawout2++ = 0.0;
        }
    }
}
} // namespace

extern "C" int INT123_do_layer3(mpg123_handle* fr) {
    int gr, ch, ss, clip = 0;
    int scalefacs[2][39];
    III_sideinfo sideinfo;
    int stereo = fr->stereo;
    int single = fr->single;
    int ms_stereo, i_stereo;
    int sfreq = fr->sampling_frequency;
    int stereo1, granules;
    if (stereo == 1) {
        stereo1 = 1;
        single = SINGLE_LEFT;
    } else if (single != SINGLE_STEREO)
        stereo1 = 1;
    else
        stereo1 = 2;
    if (fr->mode == 1 /*MPG_MD_JOINT_STEREO*/) {
        ms_stereo = (fr->mode_ext & 0x2) >> 1;
        i_stereo = fr->mode_ext & 0x1;
    } else ms_stereo = i_stereo = 0;
    granules = fr->lsf ? 1 : 2;
    if (III_get_side_info(fr, &sideinfo, stereo, ms_stereo, sfreq, single)) {
        if (NOQUIET(fr))
            std::fprintf(stderr,
                "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/layer3.c:%i] error: bad frame - unable to get valid sideinfo\n", 1928);
        return clip;
    }
    INT123_set_pointer(fr, sideinfo.main_data_begin);
    for (gr = 0; gr < granules; gr++) {
        real (*hybridIn)[SBLIMIT][SSLIMIT] = fr->layer3.hybrid_in;
        real (*hybridOut)[SSLIMIT][SBLIMIT] = fr->layer3.hybrid_out;
        {
            gr_info_s* gr_info = &(sideinfo.ch[0].gr[gr]);
            long part2bits;
            if (fr->lsf)
                part2bits = III_get_scale_factors_2(fr, scalefacs[0], gr_info, 0);
            else
                part2bits = III_get_scale_factors_1(fr, scalefacs[0], gr_info, 0, gr);
            if (III_dequantize_sample(fr, hybridIn[0], scalefacs[0], gr_info,
                                      sfreq, (int)part2bits)) {
                if (VERBOSE2(fr))
                    std::fprintf(stderr,
                        "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/layer3.c:%i] error: dequantization failed!\n", 1951);
                return clip;
            }
        }
        if (stereo == 2) {
            gr_info_s* gr_info = &(sideinfo.ch[1].gr[gr]);
            long part2bits;
            if (fr->lsf)
                part2bits = III_get_scale_factors_2(fr, scalefacs[1], gr_info,
                                                    i_stereo);
            else
                part2bits = III_get_scale_factors_1(fr, scalefacs[1], gr_info,
                                                    1, gr);
            if (III_dequantize_sample(fr, hybridIn[1], scalefacs[1], gr_info,
                                      sfreq, (int)part2bits)) {
                if (VERBOSE2(fr))
                    std::fprintf(stderr,
                        "[C:/Projects/OSWrapper\\MPG123/mpg123-1.13.3/src/libmpg123/layer3.c:%i] error: dequantization failed!\n", 1967);
                return clip;
            }
            if (ms_stereo) {
                unsigned int maxb = sideinfo.ch[0].gr[gr].maxb;
                if (sideinfo.ch[1].gr[gr].maxb > maxb)
                    maxb = sideinfo.ch[1].gr[gr].maxb;
                for (int i = 0; i < SSLIMIT * (int)maxb; i++) {
                    real tmp0 = ((real*)hybridIn[0])[i];
                    real tmp1 = ((real*)hybridIn[1])[i];
                    ((real*)hybridIn[0])[i] = tmp0 + tmp1;
                    ((real*)hybridIn[1])[i] = tmp0 - tmp1;
                }
            }
            if (i_stereo)
                III_i_stereo(hybridIn, scalefacs[1], gr_info, sfreq,
                             ms_stereo, fr->lsf);
            if (ms_stereo || i_stereo || (single == SINGLE_MIX)) {
                if (gr_info->maxb > sideinfo.ch[0].gr[gr].maxb)
                    sideinfo.ch[0].gr[gr].maxb = gr_info->maxb;
                else
                    gr_info->maxb = sideinfo.ch[0].gr[gr].maxb;
            }
            switch (single) {
            case SINGLE_MIX: {
                real *in0 = (real*)hybridIn[0], *in1 = (real*)hybridIn[1];
                for (int i = 0; i < SSLIMIT * (int)gr_info->maxb; i++, in0++)
                    *in0 = (*in0 + *in1++);
            } break;
            case SINGLE_RIGHT: {
                real *in0 = (real*)hybridIn[0], *in1 = (real*)hybridIn[1];
                for (int i = 0; i < SSLIMIT * (int)gr_info->maxb; i++)
                    *in0++ = *in1++;
            } break;
            }
        }
        for (ch = 0; ch < stereo1; ch++) {
            gr_info_s* gr_info = &(sideinfo.ch[ch].gr[gr]);
            III_antialias(hybridIn[ch], gr_info);
            III_hybrid(hybridIn[ch], hybridOut[ch], ch, gr_info, fr);
        }
        for (ss = 0; ss < SSLIMIT; ss++) {
            if (single != SINGLE_STEREO)
                clip += fr->synth_mono(hybridOut[0][ss], fr);
            else
                clip += fr->synth_stereo(hybridOut[0][ss], hybridOut[1][ss],
                                         fr);
        }
    }
    return clip;
}
