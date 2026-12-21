// L24_mpg123 implementation. See header for layouts.
// Labels: TERAMATI = read from disassembly/rodata of the
// ab39a4ce build; INFERENSI = upstream mpg123 1.13.3 logic
// used where the asm was inlined/optimized; shortcuts are
// commented at the site.
#include "L24MpgFormat.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <strings.h>

namespace {

// Byte-offset accessors into opaque structs.
template <typename T> T &At(void *base, std::size_t off) {
    return *reinterpret_cast<T *>(static_cast<char *>(base) + off);
}
template <typename T> T AtC(const void *base, std::size_t off) {
    return *reinterpret_cast<const T *>(
        static_cast<const char *>(base) + off);
}
char *Bytes(void *base, std::size_t off) {
    return static_cast<char *>(base) + off;
}

// Handle offsets (TERAMATI).
constexpr std::size_t kBufData = 0xb458, kBufFill = 0xb468;
constexpr std::size_t kAfEnc = 0xb478, kAfEncSize = 0xb47c;
constexpr std::size_t kAfChan = 0xb480, kAfRate = 0xb488;
constexpr std::size_t kVerbose = 0xb578, kFlags = 0xb580;
constexpr std::size_t kForceRate = 0xb588, kAllowed = 0xb5b0;
constexpr std::size_t kErr = 0xb6c8;
constexpr std::size_t kId3Changed = 0xb768, kId3v2 = 0xb770;
constexpr std::size_t kReader = 0xb4c8;
// fmt-struct relative offsets (fmt == handle + kVerbose).
constexpr std::size_t kFmtAllowed = 0x38;

// Param flags (TERAMATI bit positions): mono bits 0..2,
// force-stereo/mix bit 3, force-8bit 0x10, quiet 0x20,
// force-float 0x400, plain-id3text 0x800, skip-id3v2 0x2000.
constexpr long kFlagQuiet = 0x20;

// TERAMATI rodata tables.
const long kRates[9] = {8000, 11025, 12000, 16000, 22050,
                        24000, 32000, 44100, 48000};
// mpg123_encodings list: 11 entries, float32 (0x200) absent
// (quirk: it is recognised by encsize/support but cannot be
// enabled through mpg123_fmt/fmt_all).
const int kEncodings[11] = {0xd0, 0x60, 0x1180, 0x2100, 0x5080,
                            0x6000, 0x400, 0x82, 0x1, 0x4, 0x8};
// Encoding by allowed[][] index (12 entries, incl. float32).
const int kEncByIdx[12] = {0xd0, 0x60, 0x1180, 0x2100, 0x5080,
                           0x6000, 0x200, 0x400, 0x82, 0x1, 0x4, 0x8};

int RateIndex(long rate) {
    for (int i = 0; i < 9; ++i)
        if (kRates[i] == rate) return i;
    return -1;
}
int EncIndex(int enc) {
    for (int i = 0; i < 12; ++i)
        if (kEncByIdx[i] == enc) return i;
    return -1;
}
bool Quiet(const void *fmt) {
    return (AtC<long>(fmt, 8) & kFlagQuiet) != 0;
}
bool VerboseAtLeast(const void *fmt, int level) {
    return !Quiet(fmt) && AtC<int>(fmt, 0) >= level;
}

} // namespace

extern "C" {

void mpg123_rates(const long **rates, std::size_t *count) {
    if (rates) *rates = kRates;
    if (count) *count = 9;
}
void mpg123_encodings(const int **encodings, std::size_t *count) {
    if (encodings) *encodings = kEncodings;
    if (count) *count = 11;
}

int mpg123_encsize(int encoding) {
    // TERAMATI order/masks.
    if (encoding & 0xf) return 1;        // ENC_8
    if (encoding & 0x40) return 2;       // ENC_16
    if (encoding & 0x4000) return 3;     // ENC_24
    if (encoding == 0x200 || (encoding & 0x100)) return 4;
    if (encoding == 0x400) return 8;     // float64
    return 0;
}

int mpg123_fmt_none(void *fmt) {
    if (!fmt) return 25; // MPG123_BAD_HANDLE-ish (TERAMATI)
    if (VerboseAtLeast(fmt, 3))
        std::fwrite("Note: Disabling all formats.\n", 29, 1, stderr);
    std::memset(Bytes(fmt, kFmtAllowed), 0, 0xf0);
    return 0;
}

int mpg123_format_none(void *mh) {
    // Quirk TERAMATI: inlined fmt_none on the handle, returns
    // -1/0 directly and does not store mh->err.
    if (!mh) return -1;
    void *fmt = Bytes(mh, kVerbose);
    if (VerboseAtLeast(fmt, 3))
        std::fwrite("Note: Disabling all formats.\n", 29, 1, stderr);
    std::memset(Bytes(mh, kAllowed), 0, 0xf0);
    return 0;
}

int mpg123_fmt_all(void *fmt) {
    if (!fmt) return 25;
    if (VerboseAtLeast(fmt, 3))
        std::fwrite("Note: Enabling all formats.\n", 28, 1, stderr);
    // TERAMATI pattern per 12: all 1 except index 6 (float32).
    unsigned char *allowed =
        reinterpret_cast<unsigned char *>(Bytes(fmt, kFmtAllowed));
    for (int i = 0; i < 0xf0; ++i) allowed[i] = (i % 12 == 6) ? 0 : 1;
    return 0;
}

int mpg123_format_all(void *mh) {
    if (!mh) return -1;
    int ret = mpg123_fmt_all(Bytes(mh, kVerbose));
    if (ret == 0) return 0;
    At<int>(mh, kErr) = ret;
    return -1;
}

int mpg123_fmt(void *fmt, long rate, int channels, int encodings) {
    if (!fmt) return 25;
    if ((channels & 3) == 0) return 2;
    if (VerboseAtLeast(fmt, 3))
        std::fprintf(stderr,
                     "Note: Want to enable format %li/%i for "
                     "encodings 0x%x.\n",
                     rate, channels, encodings);
    // chan[2]: mono-only {0,0}, stereo-only {1,1}, both {0,1}.
    int chan[2] = {0, 1};
    if (!(channels & 2)) chan[1] = 0;
    else if (!(channels & 1)) chan[0] = 1;
    int rate_idx = RateIndex(rate);
    if (rate_idx < 0) {
        long custom = AtC<long>(fmt, 0x10); // force_rate slot
        if (custom == 0 || custom != rate) return 3;
        rate_idx = 9;
    }
    unsigned char *allowed =
        reinterpret_cast<unsigned char *>(Bytes(fmt, kFmtAllowed));
    for (int c = 0; c < 2; ++c) {
        if (c == 1 && chan[1] == chan[0]) break;
        unsigned char *row =
            allowed + chan[c] * 120 + rate_idx * 12;
        // TERAMATI tests, in encodings-list order; an encoding
        // is enabled when all its bits are present in the mask
        // (0x60/0x6000 via mask test, 0x400 via single bit).
        if ((0xd0 & ~encodings) == 0) row[0] = 1;
        if ((encodings & 0x60) == 0x60) row[1] = 1;
        if ((0x1180 & ~encodings) == 0) row[2] = 1;
        if ((0x2100 & ~encodings) == 0) row[3] = 1;
        if ((0x5080 & ~encodings) == 0) row[4] = 1;
        if ((encodings & 0x6000) == 0x6000) row[5] = 1;
        if (encodings & 0x400) row[7] = 1;
        if ((0x82 & ~encodings) == 0) row[8] = 1;
        if (encodings & 0x1) row[9] = 1;
        if (encodings & 0x4) row[10] = 1;
        if (encodings & 0x8) row[11] = 1;
    }
    return 0;
}

int mpg123_format(void *mh, long rate, int channels, int encodings) {
    if (!mh) return -1;
    int ret = mpg123_fmt(Bytes(mh, kVerbose), rate, channels, encodings);
    if (ret == 0) return 0;
    At<int>(mh, kErr) = ret;
    return -1;
}

int mpg123_fmt_support(void *fmt, long rate, int encoding) {
    int rate_idx = RateIndex(rate);
    if (rate_idx < 0 && fmt) {
        long custom = AtC<long>(fmt, 0x10);
        if (custom != 0 && custom == rate) rate_idx = 9;
    }
    int enc_idx = EncIndex(encoding);
    if (!fmt || rate_idx < 0 || enc_idx < 0) return 0;
    const unsigned char *allowed =
        reinterpret_cast<const unsigned char *>(
            static_cast<const char *>(fmt) + kFmtAllowed);
    int mono = allowed[rate_idx * 12 + enc_idx] ? 1 : 0;
    int stereo = allowed[120 + rate_idx * 12 + enc_idx] ? 2 : 0;
    return mono | stereo;
}

int mpg123_format_support(void *mh, long rate, int encoding) {
    // TERAMATI: inlined fmt_support; null handle returns 0
    // (falls into the ret with w0 untouched from cbz path --
    // INFERENSI: upstream returns 0 for no handle).
    if (!mh) return 0;
    return mpg123_fmt_support(Bytes(mh, kVerbose), rate, encoding);
}

void INT123_invalidate_format(void *af) {
    // TERAMATI: encoding, channels, rate zeroed; encsize kept.
    At<int>(af, 0) = 0;
    At<int>(af, 8) = 0;
    At<long>(af, 0x10) = 0;
}

long samples_to_storage(void *fr, long samples) {
    // 24-bit encodings are stored in 4 bytes/sample.
    long per = (AtC<int>(fr, kAfEnc) & 0x4000)
                   ? 4
                   : AtC<int>(fr, kAfEncSize);
    return per * samples * AtC<int>(fr, kAfChan);
}
long INT123_samples_to_bytes(void *fr, long samples) {
    return static_cast<long>(AtC<int>(fr, kAfEncSize)) * samples *
           AtC<int>(fr, kAfChan);
}
long INT123_bytes_to_samples(void *fr, long bytes) {
    return bytes / AtC<int>(fr, kAfEncSize) / AtC<int>(fr, kAfChan);
}

void postprocess_buffer(void *fr) {
    int enc = AtC<int>(fr, kAfEnc);
    unsigned char *data = At<unsigned char *>(fr, kBufData);
    long &fill = At<long>(fr, kBufFill);
    if (enc == 0x6000 || enc == 0x2100) {
        // Unsigned 24/32: flip sign bit of each 32-bit word.
        std::uint32_t *w = reinterpret_cast<std::uint32_t *>(data);
        for (long i = 0; i < fill / 4; ++i) w[i] ^= 0x80000000u;
    }
    if (enc == 0x6000 || enc == 0x5080) {
        // 24-bit: compact 4-byte storage to 3 bytes (drop the
        // low byte of each little-endian word). TERAMATI loop
        // copies bytes 1..3 of each word; fill shrinks to 3/4.
        if (fill >= 4) {
            unsigned char *dst = data;
            for (long off = 0; off + 4 <= fill; off += 4) {
                dst[0] = data[off + 1];
                dst[1] = data[off + 2];
                dst[2] = data[off + 3];
                dst += 3;
            }
            fill = dst - data;
        } else {
            fill = 0;
        }
    }
    if (enc == 0x60) {
        // Unsigned 16: add 0x8000 to each sample.
        std::uint16_t *w = reinterpret_cast<std::uint16_t *>(data);
        for (long i = 0; i < fill / 2; ++i)
            w[i] = static_cast<std::uint16_t>(w[i] + 0x8000);
    }
}

} // extern "C"

// --- INT123_frame_output_format ---
// Local audioformat passed to freq_fit: encoding/encsize/
// channels/rate at 0/4/8/0x10 (TERAMATI stack layout).
namespace {
struct LocalAf {
    int encoding;
    int encsize;
    int channels;
    int pad;
    long rate;
};
} // namespace

extern "C" int INT123_frame_output_format(void *fr) {
    long flags = AtC<long>(fr, kFlags);
    long force_rate = AtC<long>(fr, kForceRate);
    int stereo = AtC<int>(fr, 0x9410);
    // Encoding index range to try (TERAMATI).
    int enc_start, enc_end;
    if (flags & 0x400) {          // force float
        enc_start = 6;
        enc_end = 8;
    } else {
        enc_start = (flags & 0x10) ? 8 : 0; // force 8bit
        enc_end = 12;
    }
    LocalAf af{};
    af.channels = stereo;
    if (flags & 0xf) {
        af.channels = (flags & 7) ? 1 : stereo;
        if (flags & 8) af.channels = 2;
    }
    af.rate = force_rate;

    auto adjust_channels = [&]() {
        // TERAMATI second-attempt channel flip.
        if (af.channels == 1) {
            if (!(flags & 7)) af.channels = 2;
        } else if (af.channels == 2) {
            if (!(flags & 8)) af.channels = 1;
        }
    };
    auto try_enc_range = [&](int rate_idx, int lo, int hi) -> bool {
        const unsigned char *allowed =
            reinterpret_cast<const unsigned char *>(Bytes(fr, kAllowed));
        for (int e = lo; e < hi; ++e) {
            if (allowed[(af.channels - 1) * 120 + rate_idx * 12 + e]) {
                af.encoding = kEncByIdx[e];
                return true;
            }
        }
        return false;
    };

    bool ok = false;
    if (force_rate == 0) {
        for (int attempt = 0; attempt < 2 && !ok; ++attempt) {
            if (attempt == 1) adjust_channels();
            // freq_fit returns nonzero on success (TERAMATI).
            if (freq_fit(fr, &af, enc_start, 2)) ok = true;
            else if (freq_fit(fr, &af,
                              enc_start > 2 ? enc_start : 2, enc_end))
                ok = true;
        }
        if (!ok && !(flags & kFlagQuiet)) {
            // Shortcut: message text/args simplified vs asm
            // (two constraint-string variants); behaviour
            // (stderr only, err=1, return -1) is TERAMATI.
            long base = 44100;
            int si = AtC<int>(fr, 0x9448);
            static const long kFreqs[4] = {44100, 48000, 32000, 22050};
            if (si >= 0 && si < 4) base = kFreqs[si];
            std::fprintf(stderr,
                         "[format.c:%i] error: Unable to set up "
                         "output format! Constraints: %s%s%li, %li "
                         "or %liHz.\n",
                         0x109, (flags & 0xf) ? "mono, " : "",
                         (flags & 0x10) ? "8bit, " : "", base,
                         base / 2, base / 4);
        }
    } else {
        int rate_idx = RateIndex(force_rate);
        if (rate_idx < 0) rate_idx = 9; // custom rate slot
        for (int attempt = 0; attempt < 2 && !ok; ++attempt) {
            if (attempt == 1) adjust_channels();
            if (enc_start <= 1)
                ok = try_enc_range(rate_idx, enc_start, 2);
            if (!ok)
                ok = try_enc_range(rate_idx,
                                   enc_start > 2 ? enc_start : 2,
                                   enc_end);
        }
        if (!ok && !(flags & kFlagQuiet)) {
            std::fprintf(stderr,
                         "[format.c:%i] error: Unable to set up "
                         "output format! Constraints: %s%s%liHz.\n",
                         0xf0, (flags & 0xf) ? "mono, " : "",
                         (flags & 0x10) ? "8bit, " : "", force_rate);
        }
    }
    if (!ok) {
        At<int>(fr, kErr) = 1;
        return -1;
    }
    if (af.rate == AtC<long>(fr, kAfRate) &&
        af.channels == AtC<int>(fr, kAfChan) &&
        af.encoding == AtC<int>(fr, kAfEnc))
        return 0; // unchanged
    At<long>(fr, kAfRate) = af.rate;
    At<int>(fr, kAfChan) = af.channels;
    At<int>(fr, kAfEnc) = af.encoding;
    int encsize = mpg123_encsize(af.encoding);
    At<int>(fr, kAfEncSize) = encsize;
    if (encsize == 0) {
        // Quirk TERAMATI: af already updated, encsize 0.
        if (!(flags & kFlagQuiet))
            std::fprintf(stderr,
                         "[format.c:%i] error: Some unknown "
                         "encoding??? (%i)\n",
                         0x121, af.encoding);
        At<int>(fr, kErr) = 1;
        return -1;
    }
    return 1; // format changed
}

// --- synth.h / synth_ntom.h ---
// One 32-sample block per call (16+1+15 sums); downsampling
// picks every 2nd/4th sum. Sum formulas transcribed from the
// unrolled asm (TERAMATI signs/indices):
//  A j=0..15: window=decwin+16-bo1+32j, buff=b0+16j,
//    sum=sum_{k=0..15} (k even?+:-) wk*bk
//  B j=16: sum=sum_{k=0..7} decwin[528-bo1+2k]*b0[256+2k]
//  C j=17..31: buff=b0+512-16j, win=decwin+495+bo1-32(j-17),
//    sum=-sum_{k=0..15} win[-k]*buff[k]
//    Batch59: semantik FMA AArch64 yang benar (terverifikasi
//    clang --target=aarch64: fmaf(a,b,-c)=fnmsub,
//    fmaf(-a,b,c)=fmsub): FNMSUB Rd,Rn,Rm,Ra = Rn*Rm-Ra,
//    FMSUB = Ra-Rn*Rm, FNMADD = -(Ra+Rn*Rm). Model lama
//    membaca fnmsub/fnmadd terbalik. TERAMATI disasm
//    synth_1to1 sum A 0x2e2e78-0x2e2ee4: d3=w1*b1,
//    fnmsub d2,w0,b0,d3 = w0*b0-w1*b1, lalu fmadd/fmsub
//    bergantian +w2b2-w3b3...; sum C 0x2e2ff4-0x2e3060:
//    d2=W0*B0, fnmadd d2,W[-1],B1,d2 = -(W0B0+W[-1]B1),
//    lalu fmsub berurutan mengurangi W[-k]*B[k] -- semua
//    suku negatif. Menjelaskan batch58 do_layer1 out0
//    negasi persis (decwin/bufs/bo identik).
namespace {

struct SynthState {
    double *samples; // byte pointer as double* for arithmetic
    unsigned char *out;
    int sample_size;
    double *b0;
    const double *decwin;
    int bo1;
    int clip;
};

double SynthSum(const SynthState &st, int j) {
    const double *w = st.decwin;
    if (j < 16) {
        const double *win = w + 16 - st.bo1 + 32 * j;
        const double *buf = st.b0 + 16 * j;
        double sum = win[0] * buf[0] - win[1] * buf[1];
        for (int k = 2; k < 16; ++k)
            sum += ((k & 1) ? -1.0 : 1.0) * win[k] * buf[k];
        return sum;
    }
    if (j == 16) {
        double sum = 0;
        for (int k = 0; k < 8; ++k)
            sum += w[528 - st.bo1 + 2 * k] * st.b0[256 + 2 * k];
        return sum;
    }
    const double *buf = st.b0 + 512 - 16 * j;
    const double *win = w + 495 + st.bo1 - 32 * (j - 17);
    double sum = -win[0] * buf[0];
    for (int k = 1; k < 16; ++k) sum -= win[-k] * buf[k];
    return sum;
}

enum class SampleKind { S16, U8Table, Real, S32 };

int WriteSample(void *fr, SampleKind kind, unsigned char *dst,
                double sum) {
    switch (kind) {
    case SampleKind::S16: {
        std::int16_t v;
        int clip = 0;
        if (sum > 32767.0) { v = 32767; clip = 1; }
        else if (sum < -32768.0) { v = -32768; clip = 1; }
        else v = static_cast<std::int16_t>(sum);
        std::memcpy(dst, &v, 2);
        return clip;
    }
    case SampleKind::U8Table: {
        // Clip to s16, index conv table at fr+0x4ab0 with
        // (v>>3) in [-4096,4095] (TERAMATI sbfx).
        int v, clip = 0;
        if (sum > 32767.0) { v = 32767; clip = 1; }
        else if (sum < -32768.0) { v = -32768; clip = 1; }
        else v = static_cast<int>(sum);
        const unsigned char *table = At<const unsigned char *>(fr, 0x4ab0);
        *dst = table[v >> 3];
        return clip;
    }
    case SampleKind::Real: {
        double v = sum * (1.0 / 32768.0); // TERAMATI 0x71ce50
        std::memcpy(dst, &v, 8);
        return 0;
    }
    case SampleKind::S32: {
        double scaled = sum * 65536.0; // TERAMATI 0x71ce98
        std::int32_t v;
        int clip = 0;
        if (scaled > 2147483647.0) { v = 2147483647; clip = 1; }
        else if (scaled < -2147483648.0) { v = -2147483648; clip = 1; }
        else v = static_cast<std::int32_t>(scaled);
        std::memcpy(dst, &v, 4);
        return clip;
    }
    }
    return 0;
}

int SampleSize(SampleKind kind) {
    switch (kind) {
    case SampleKind::S16: return 2;
    case SampleKind::U8Table: return 1;
    case SampleKind::Real: return 8;
    case SampleKind::S32: return 4;
    }
    return 2;
}

// Common prologue: equalizer, bo/dct64, returns state.
SynthState SynthBegin(double *bandPtr, int channel, void *fr,
                      SampleKind kind) {
    SynthState st{};
    st.sample_size = SampleSize(kind);
    unsigned char *data = At<unsigned char *>(fr, kBufData);
    long fill = AtC<long>(fr, kBufFill);
    st.out = data + fill + (channel ? st.sample_size : 0);
    if (AtC<int>(fr, 0x4878)) { // have_eq_settings
        const double *eq = reinterpret_cast<const double *>(
            Bytes(fr, 0x4880 + channel * 256));
        for (int i = 0; i < 32; ++i) bandPtr[i] *= eq[i];
    }
    int bo = AtC<int>(fr, 0x485c);
    // Batch56: channel 0 memakai bo BARU sesudah update,
    // bukan bo lama. TERAMATI disasm synth_1to1
    // 0x2e2dac-0x2e2dd0 (bo=(bo+15)&15 disimpan lalu w24
    // itu yang dipakai dct64/sum; channel 1 membaca bo
    // tersimpan) + batch55 synthdiag: bufs ch1 identik,
    // ch0 rev buf0 = orig buf1, output sign-flip.
    if (channel == 0) {
        bo = (bo + 15) & 15;
        At<int>(fr, 0x485c) = bo;
    }
    double *buf0 = At<double *>(fr, 0x4830 + channel * 16);
    double *buf1 = At<double *>(fr, 0x4838 + channel * 16);
    if (bo & 1) {
        INT123_dct64(buf1 + ((bo + 1) & 15), buf0 + bo, bandPtr);
        st.b0 = buf0;
        st.bo1 = bo;
    } else {
        INT123_dct64(buf0 + bo, buf1 + bo + 1, bandPtr);
        st.b0 = buf1;
        st.bo1 = bo + 1;
    }
    st.decwin = At<const double *>(fr, 0x4870);
    st.clip = 0;
    return st;
}

int SynthPlain(double *bandPtr, int channel, void *fr, int final,
               SampleKind kind, int downsample) {
    SynthState st = SynthBegin(bandPtr, channel, fr, kind);
    unsigned char *dst = st.out;
    for (int j = 0; j < 32; j += downsample) {
        st.clip += WriteSample(fr, kind, dst, SynthSum(st, j));
        dst += 2 * st.sample_size; // stereo stride
    }
    if (final)
        At<long>(fr, kBufFill) +=
            (32 / downsample) * 2 * st.sample_size;
    return st.clip;
}

int SynthNtom(double *bandPtr, int channel, void *fr, int final,
              SampleKind kind) {
    SynthState st = SynthBegin(bandPtr, channel, fr, kind);
    unsigned char *dst = st.out;
    // ntom_phase[channel] at 0x91c0, ntom_step at 0x91d0.
    long phase = AtC<long>(fr, 0x91c0 + channel * 8);
    if (channel == 0) At<long>(fr, 0x91c8) = phase; // TERAMATI
    long step = AtC<int>(fr, 0x91d0);
    for (int j = 0; j < 32; ++j) {
        phase += step;
        if (phase < 0x8000) continue; // sum not computed (asm)
        double sum = SynthSum(st, j);
        while (phase >= 0x8000) {
            st.clip += WriteSample(fr, kind, dst, sum);
            dst += 2 * st.sample_size;
            phase -= 0x8000;
        }
    }
    At<long>(fr, 0x91c0 + channel * 8) =
        static_cast<std::int32_t>(phase);
    if (final) {
        unsigned char *data = At<unsigned char *>(fr, kBufData);
        At<long>(fr, kBufFill) =
            (dst - (channel ? st.sample_size : 0)) - data;
    }
    return st.clip;
}

using SynthFn = int (*)(double *, int, void *, int);

int SynthMono(double *bandPtr, void *fr, SampleKind kind,
              SynthFn fn) {
    // TERAMATI: synth into stack temp as stereo channel 0,
    // then deinterleave to mono; fill grows by half.
    unsigned char tmp[4096];
    unsigned char *old_data = At<unsigned char *>(fr, kBufData);
    long old_fill = AtC<long>(fr, kBufFill);
    At<unsigned char *>(fr, kBufData) = tmp;
    At<long>(fr, kBufFill) = 0;
    int clip = fn(bandPtr, 0, fr, 1);
    long tmp_fill = AtC<long>(fr, kBufFill);
    At<unsigned char *>(fr, kBufData) = old_data;
    int ss = SampleSize(kind);
    for (long i = 0; i < tmp_fill / (2 * ss); ++i)
        std::memcpy(old_data + old_fill + i * ss,
                    tmp + i * 2 * ss, ss);
    At<long>(fr, kBufFill) = old_fill + tmp_fill / 2;
    return clip;
}

int SynthM2s(double *bandPtr, void *fr, SampleKind kind,
             SynthFn fn) {
    unsigned char *data = At<unsigned char *>(fr, kBufData);
    long old_fill = AtC<long>(fr, kBufFill);
    int clip = fn(bandPtr, 0, fr, 1);
    long new_fill = AtC<long>(fr, kBufFill);
    int ss = SampleSize(kind);
    for (long i = 0; i < (new_fill - old_fill) / (2 * ss); ++i)
        std::memcpy(data + old_fill + i * 2 * ss + ss,
                    data + old_fill + i * 2 * ss, ss);
    return clip;
}

} // namespace

extern "C" {

int INT123_synth_1to1(double *b, int c, void *fr, int f) {
    return SynthPlain(b, c, fr, f, SampleKind::S16, 1);
}
int INT123_synth_2to1(double *b, int c, void *fr, int f) {
    return SynthPlain(b, c, fr, f, SampleKind::S16, 2);
}
int INT123_synth_4to1(double *b, int c, void *fr, int f) {
    return SynthPlain(b, c, fr, f, SampleKind::S16, 4);
}
int INT123_synth_ntom(double *b, int c, void *fr, int f) {
    return SynthNtom(b, c, fr, f, SampleKind::S16);
}
int INT123_synth_ntom_mono(double *b, void *fr) {
    return SynthMono(b, fr, SampleKind::S16, INT123_synth_ntom);
}
int INT123_synth_ntom_m2s(double *b, void *fr) {
    return SynthM2s(b, fr, SampleKind::S16, INT123_synth_ntom);
}
int INT123_synth_1to1_8bit(double *b, int c, void *fr, int f) {
    return SynthPlain(b, c, fr, f, SampleKind::U8Table, 1);
}
int INT123_synth_2to1_8bit(double *b, int c, void *fr, int f) {
    return SynthPlain(b, c, fr, f, SampleKind::U8Table, 2);
}
int INT123_synth_4to1_8bit(double *b, int c, void *fr, int f) {
    return SynthPlain(b, c, fr, f, SampleKind::U8Table, 4);
}
int INT123_synth_ntom_8bit(double *b, int c, void *fr, int f) {
    return SynthNtom(b, c, fr, f, SampleKind::U8Table);
}
int INT123_synth_ntom_8bit_mono(double *b, void *fr) {
    return SynthMono(b, fr, SampleKind::U8Table,
                     INT123_synth_ntom_8bit);
}
int INT123_synth_ntom_8bit_m2s(double *b, void *fr) {
    return SynthM2s(b, fr, SampleKind::U8Table,
                    INT123_synth_ntom_8bit);
}
int INT123_synth_1to1_real(double *b, int c, void *fr, int f) {
    return SynthPlain(b, c, fr, f, SampleKind::Real, 1);
}
int INT123_synth_2to1_real(double *b, int c, void *fr, int f) {
    return SynthPlain(b, c, fr, f, SampleKind::Real, 2);
}
int INT123_synth_4to1_real(double *b, int c, void *fr, int f) {
    return SynthPlain(b, c, fr, f, SampleKind::Real, 4);
}
int INT123_synth_ntom_real(double *b, int c, void *fr, int f) {
    return SynthNtom(b, c, fr, f, SampleKind::Real);
}
int INT123_synth_ntom_real_mono(double *b, void *fr) {
    return SynthMono(b, fr, SampleKind::Real,
                     INT123_synth_ntom_real);
}
int INT123_synth_ntom_real_m2s(double *b, void *fr) {
    return SynthM2s(b, fr, SampleKind::Real,
                    INT123_synth_ntom_real);
}
int INT123_synth_1to1_s32(double *b, int c, void *fr, int f) {
    return SynthPlain(b, c, fr, f, SampleKind::S32, 1);
}
int INT123_synth_2to1_s32(double *b, int c, void *fr, int f) {
    return SynthPlain(b, c, fr, f, SampleKind::S32, 2);
}
int INT123_synth_4to1_s32(double *b, int c, void *fr, int f) {
    return SynthPlain(b, c, fr, f, SampleKind::S32, 4);
}
int INT123_synth_ntom_s32(double *b, int c, void *fr, int f) {
    return SynthNtom(b, c, fr, f, SampleKind::S32);
}
int INT123_synth_ntom_s32_mono(double *b, void *fr) {
    return SynthMono(b, fr, SampleKind::S32, INT123_synth_ntom_s32);
}
int INT123_synth_ntom_s32_m2s(double *b, void *fr) {
    return SynthM2s(b, fr, SampleKind::S32, INT123_synth_ntom_s32);
}

} // extern "C"

// --- id3.c ---
namespace {

struct MpgString {
    char *p;
    std::size_t size;
    std::size_t fill;
};

// Resize string buffer to exactly `need` (TERAMATI: malloc if
// p null else realloc; on failure free + zero whole string).
// Returns false on allocation failure.
bool StringResize(MpgString *sb, std::size_t need) {
    if (sb->size == need) return true;
    char *np = sb->p ? static_cast<char *>(std::realloc(sb->p, need))
                     : static_cast<char *>(std::malloc(need));
    if (!np) {
        std::free(sb->p);
        sb->p = nullptr;
        sb->size = 0;
        sb->fill = 0;
        return false;
    }
    sb->p = np;
    sb->size = need;
    return true;
}
void StringClear(MpgString *sb) {
    std::free(sb->p);
    sb->p = nullptr;
    sb->size = 0;
    sb->fill = 0;
}

void ExitTextArray(void *fr, std::size_t ptr_off) {
    // Array of mpg123_text (0x38) at ptr_off, count at +8.
    char *base = At<char *>(fr, ptr_off);
    std::size_t count = AtC<std::size_t>(fr, ptr_off + 8);
    for (std::size_t i = 0; i < count; ++i) {
        char *entry = base + i * 0x38;
        // TERAMATI order: free text.p, then description.p,
        // zero both strings (lang/id kept).
        StringClear(reinterpret_cast<MpgString *>(entry + 0x20));
        StringClear(reinterpret_cast<MpgString *>(entry + 8));
    }
    std::free(base);
    At<char *>(fr, ptr_off) = nullptr;
    At<std::size_t>(fr, ptr_off + 8) = 0;
}

} // namespace

extern "C" {

void INT123_init_id3(void *fr) {
    At<unsigned char>(fr, kId3Changed) = 0;
    std::memset(Bytes(fr, kId3v2), 0, 0x60);
}

void INT123_exit_id3(void *fr) {
    // TERAMATI order: comments, extras, texts.
    ExitTextArray(fr, kId3v2 + 0x30);
    ExitTextArray(fr, kId3v2 + 0x50);
    ExitTextArray(fr, kId3v2 + 0x40);
}

void INT123_reset_id3(void *fr) {
    INT123_exit_id3(fr);
    At<unsigned char>(fr, kId3Changed) = 0;
    std::memset(Bytes(fr, kId3v2), 0, 0x60);
}

void INT123_id3_link(void *fr) {
    char *v2 = Bytes(fr, kId3v2);
    std::memset(v2, 0, 0x30); // title..comment pointers
    char *texts = At<char *>(fr, kId3v2 + 0x40);
    std::size_t ntexts = AtC<std::size_t>(fr, kId3v2 + 0x48);
    static const char *kIds[5] = {"TIT2", "TALB", "TPE1", "TYER",
                                  "TCON"};
    // title, album, artist, year, genre slots (TERAMATI).
    static const int kSlots[5] = {0x00, 0x10, 0x08, 0x18, 0x20};
    for (std::size_t i = 0; i < ntexts; ++i) {
        char *entry = texts + i * 0x38;
        for (int k = 0; k < 5; ++k) {
            if (std::strncmp(kIds[k], entry + 3, 4) == 0) {
                At<char *>(v2, kSlots[k]) = entry + 0x20;
                break;
            }
        }
    }
    char *comments = At<char *>(fr, kId3v2 + 0x30);
    std::size_t ncomments = AtC<std::size_t>(fr, kId3v2 + 0x38);
    char *chosen = nullptr;
    for (std::size_t i = 0; i < ncomments; ++i) {
        char *entry = comments + i * 0x38;
        MpgString *desc =
            reinterpret_cast<MpgString *>(entry + 8);
        if (desc->fill == 0 || (desc->p && desc->p[0] == 0))
            chosen = entry + 0x20; // last empty-description wins
    }
    if (!chosen && ncomments > 0)
        chosen = comments + (ncomments - 1) * 0x38 + 0x20;
    if (ncomments > 0) At<char *>(v2, 0x28) = chosen;
}

int check_bom(const unsigned char **src, std::size_t *size) {
    if (*size < 2) return 0;
    int bom;
    if ((*src)[0] == 0xff && (*src)[1] == 0xfe) bom = -1; // LE
    else if ((*src)[0] == 0xfe && (*src)[1] == 0xff) bom = 1; // BE
    else return 0;
    *src += 2;
    *size -= 2;
    int inner = check_bom(src, size); // strip repeated BOMs
    return inner != 0 ? inner : bom;
}

void convert_latin1(void *sb_, const unsigned char *src,
                    std::size_t size, int /*verbose*/) {
    MpgString *sb = static_cast<MpgString *>(sb_);
    std::size_t out_len = size;
    for (std::size_t i = 0; i < size; ++i)
        if (src[i] & 0x80) ++out_len;
    if (!StringResize(sb, out_len + 1)) return;
    char *dst = sb->p;
    for (std::size_t i = 0; i < size; ++i) {
        unsigned char c = src[i];
        if (c < 0x80) {
            *dst++ = static_cast<char>(c);
        } else {
            *dst++ = static_cast<char>(0xc0 | (c >> 6));
            *dst++ = static_cast<char>(0x80 | (c & 0x3f));
        }
    }
    *dst = 0;
    sb->fill = out_len + 1; // TERAMATI: fill includes NUL
}

void convert_utf8(void *sb_, const unsigned char *src,
                  std::size_t size, int /*verbose*/) {
    MpgString *sb = static_cast<MpgString *>(sb_);
    if (!StringResize(sb, size + 1)) return;
    std::memcpy(sb->p, src, size);
    sb->p[size] = 0;
    sb->fill = size + 1;
}

void convert_utf16bom(void *sb_, const unsigned char *src,
                      std::size_t size, int verbose) {
    MpgString *sb = static_cast<MpgString *>(sb_);
    int bom = check_bom(&src, &size);
    bool little = (bom == -1); // default BE when no BOM
    auto unit_at = [&](std::size_t i) -> unsigned {
        return little ? (src[i] | (src[i + 1] << 8))
                      : ((src[i] << 8) | src[i + 1]);
    };
    // First pass: UTF-8 length; truncate at bad surrogate.
    std::size_t usable = size & ~std::size_t(1);
    std::size_t out_len = 0;
    for (std::size_t i = 0; i < usable; i += 2) {
        unsigned u = unit_at(i);
        if ((u & 0xd800) == 0xd800) { // orig 0x2e9a74 quirk: also D800-DFFF/F800-FFFF
            bool ok = i + 3 < size &&
                      (src[i + 2 + (little ? 1 : 0)] & 0xdc) == 0xdc; // orig quirk: DC-DF and FC-FF
            if (!ok) {
                if (verbose)
                    std::fprintf(stderr,
                                 "[id3.c:%i] error: Bad UTF-16 "
                                 "surrogate at %lu\n",
                                 0x3ac, static_cast<unsigned long>(i));
                usable = i;
                break;
            }
            out_len += 4;
            i += 2;
        } else if (u < 0x80) out_len += 1;
        else if (u < 0x800) out_len += 2;
        else out_len += 3;
    }
    if (!StringResize(sb, out_len + 1)) return;
    char *dst = sb->p;
    for (std::size_t i = 0; i < usable; i += 2) {
        unsigned u = unit_at(i);
        unsigned cp = u;
        if ((u & 0xd800) == 0xd800) { // orig 0x2e9a74 quirk: also D800-DFFF/F800-FFFF
            unsigned lo = unit_at(i + 2);
            cp = 0x10000 + ((u & 0x3ff) << 10) + (lo & 0x3ff);
            i += 2;
        }
        if (cp < 0x80) {
            *dst++ = static_cast<char>(cp);
        } else if (cp < 0x800) {
            *dst++ = static_cast<char>(0xc0 | (cp >> 6));
            *dst++ = static_cast<char>(0x80 | (cp & 0x3f));
        } else if (cp < 0x10000) {
            *dst++ = static_cast<char>(0xe0 | (cp >> 12));
            *dst++ = static_cast<char>(0x80 | ((cp >> 6) & 0x3f));
            *dst++ = static_cast<char>(0x80 | (cp & 0x3f));
        } else {
            *dst++ = static_cast<char>(0xf0 | (cp >> 18));
            *dst++ = static_cast<char>(0x80 | ((cp >> 12) & 0x3f));
            *dst++ = static_cast<char>(0x80 | ((cp >> 6) & 0x3f));
            *dst++ = static_cast<char>(0x80 | (cp & 0x3f));
        }
    }
    *dst = 0;
    sb->fill = out_len + 1;
}

void INT123_id3_to_utf8(void *sb_, unsigned char encoding,
                        const unsigned char *src, std::size_t size,
                        int verbose) {
    MpgString *sb = static_cast<MpgString *>(sb_);
    if (encoding >= 4) {
        if (verbose)
            std::fprintf(stderr,
                         "[id3.c:%i] error: Unknown text encoding "
                         "%u, I take no chances, ...\n",
                         0xe3, encoding);
        StringClear(sb);
        return;
    }
    static const std::size_t kUnit[4] = {1, 2, 2, 1}; // TERAMATI
    std::size_t unit = kUnit[encoding];
    if (encoding != 2) {
        while (size > unit && src[0] == 0) {
            ++src;
            --size;
        }
    }
    if (size % unit != 0) {
        if (verbose)
            std::fprintf(stderr,
                         "[id3.c:%i] warning: Weird tag size %d "
                         "for encoding %u - I will ...\n",
                         0xf4, static_cast<int>(size), encoding);
        size -= size % unit;
    }
    switch (encoding) {
    case 0: convert_latin1(sb, src, size, verbose); break;
    case 1:
    case 2: convert_utf16bom(sb, src, size, verbose); break;
    case 3: convert_utf8(sb, src, size, verbose); break;
    }
}

void store_id3_text(void *sb_, const unsigned char *src,
                    std::size_t size, int verbose, int plain) {
    MpgString *sb = static_cast<MpgString *>(sb_);
    if (size == 0) return;
    if (plain) {
        if (!StringResize(sb, size)) {
            if (verbose)
                std::fprintf(stderr,
                             "[id3.c:%i] error: Cannot resize "
                             "target string, out of memory?\n",
                             0xcb);
            return;
        }
        std::memcpy(sb->p, src, size);
        sb->fill = size; // TERAMATI: no NUL counted here
        return;
    }
    INT123_id3_to_utf8(sb, src[0], src + 1, size - 1, verbose);
    if (verbose && sb->fill == 0)
        std::fprintf(stderr,
                     "[id3.c:%i] error: unable to convert string "
                     "to UTF-8 (out of memory, junk input?)!\n",
                     0xd7);
}

} // extern "C"

// --- INT123_parse_new_id3 ---
// Reader: vtable ptr at fr+0xb4c8, skip at +0x28, read at
// +0x30 (TERAMATI). Caller already consumed "ID3"+major;
// this reads revision/flags/synchsafe-size (6 bytes).
// Shortcut: verbose diagnostic strings are shortened; frame
// classification/storage follows the asm (COMM/USLT ->
// comments, TXXX -> extras, RVA2/replaygain -> rva fields,
// other T* -> texts, rest skipped).
namespace {

using ReaderRead = int (*)(void *, void *, long);
using ReaderSkip = int (*)(void *, long);
ReaderRead GetRead(void *fr) {
    void *vt = At<void *>(fr, kReader);
    return At<ReaderRead>(vt, 0x30);
}
ReaderSkip GetSkip(void *fr) {
    void *vt = At<void *>(fr, kReader);
    return At<ReaderSkip>(vt, 0x28);
}

bool Synchsafe(const unsigned char *p, std::size_t *out) {
    if ((p[0] | p[1] | p[2] | p[3]) & 0x80) return false;
    *out = (std::size_t(p[0]) << 21) | (std::size_t(p[1]) << 14) |
           (std::size_t(p[2]) << 7) | p[3];
    return true;
}

// Append a zeroed mpg123_text entry; nullptr on OOM.
char *AppendText(void *fr, std::size_t ptr_off) {
    std::size_t count = AtC<std::size_t>(fr, ptr_off + 8);
    char *base = At<char *>(fr, ptr_off);
    char *nb = base ? static_cast<char *>(
                          std::realloc(base, (count + 1) * 0x38))
                    : static_cast<char *>(std::malloc(0x38));
    if (!nb) return nullptr;
    At<char *>(fr, ptr_off) = nb;
    At<std::size_t>(fr, ptr_off + 8) = count + 1;
    char *entry = nb + count * 0x38;
    std::memset(entry, 0, 0x38);
    return entry;
}

// Find description terminator inside frame data (encoding
// aware); returns offset just past terminator or npos.
std::size_t FindTerminator(const unsigned char *data,
                           std::size_t size, unsigned char enc) {
    std::size_t unit = (enc == 1 || enc == 2) ? 2 : 1;
    if (size < unit) return std::size_t(-1);
    for (std::size_t i = 0; i + unit <= size; i += unit) {
        bool zero = true;
        for (std::size_t k = 0; k < unit; ++k)
            if (data[i + k] != 0) zero = false;
        if (zero) return i + unit;
    }
    return std::size_t(-1);
}

const char *kV2Ids[] = {
    "COM", "TAL", "TBP", "TCM", "TCO", "TCR", "TDA", "TDY",
    "TEN", "TFT", "TIM", "TKE", "TLA", "TLE", "TMT", "TOA",
    "TOF", "TOL", "TOR", "TOT", "TP1", "TP2", "TP3", "TP4",
    "TPA", "TPB", "TRC", "TRK", "TSI", "TSS", "TT1", "TT2",
    "TT3", "TXT", "TXX", "TYE",
};
const char *kV2ToV3[] = {
    "COMM", "TALB", "TBPM", "TCOM", "TCON", "TCOP", "TDAT",
    "TDLY", "TENC", "TFLT", "TIME", "TKEY", "TLAN", "TLEN",
    "TMED", "TOPE", "TOFN", "TOLY", "TORY", "TOAL", "TPE2",
    "TPE3", "TPE4", "TPOS", "TPUB", "TSRC", "TRDA", "TRCK",
    "TSIZ", "TSSE", "TIT1", "TIT2", "TIT3", "TEXT", "TXXX",
    "TYER",
};

void StoreRva(void *fr, bool album, bool peak, float value,
              bool verbose) {
    // rva mode ints at 0x94e0/0x94e4, gains 0x94e8/0x94f0
    // region (TERAMATI offsets, INFERENSI assignment).
    int &mode = At<int>(fr, 0x94e0 + (album ? 4 : 0));
    if (mode > 2) return;
    At<float>(fr, (peak ? 0x94f0 : 0x94e8) + (album ? 4 : 0)) =
        value;
    mode = 2;
    if (verbose)
        std::fprintf(stderr, "Note: RVA value %fdB\n",
                     static_cast<double>(value));
}

} // namespace

extern "C" int INT123_parse_new_id3(void *fr, unsigned char major) {
    if (major == 0xff) return 0;
    unsigned char header[6];
    int ret = GetRead(fr)(fr, header, 6);
    if (ret < 0) return ret;
    if (header[0] == 0xff) return 0; // bad revision
    unsigned char tag_flags = header[1];
    std::size_t tag_size = 0;
    long flags = AtC<long>(fr, kFlags);
    bool quiet = (flags & kFlagQuiet) != 0;
    int verbose = AtC<int>(fr, kVerbose);
    if (!Synchsafe(header + 2, &tag_size)) {
        if (!quiet)
            std::fprintf(stderr,
                         "[id3.c:%i] error: Bad tag length (not "
                         "synchsafe): 0x%02x%02x%02x%02x\n",
                         0x247, header[2], header[3], header[4],
                         header[5]);
        return 0;
    }
    if (!quiet && verbose >= 2)
        std::fprintf(stderr,
                     "Note: ID3v2.%i rev %i tag of %lu bytes\n",
                     major, header[0],
                     static_cast<unsigned long>(tag_size));
    bool skip = (flags & 0x2000) != 0 || major < 2 || major > 4 ||
                (tag_flags & 0x0f) != 0;
    if (skip) {
        if (!quiet && verbose >= 3)
            std::fwrite("Note: Skipping ID3v2 tag per user "
                        "request.\n",
                        43, 1, stderr);
        ret = GetSkip(fr)(fr, static_cast<long>(tag_size));
        if (ret < 0) return ret;
        if ((tag_flags & 0x10) && ret >= 1) {
            int ret2 = GetSkip(fr)(fr, static_cast<long>(tag_size));
            if (ret2 < ret) ret = ret2;
        }
        return ret > 0 ? 1 : ret;
    }

    At<unsigned char>(fr, kId3Changed) = major;
    unsigned char *buf = static_cast<unsigned char *>(
        std::malloc(tag_size + 1));
    if (!buf) {
        if (!quiet)
            std::fprintf(stderr,
                         "[id3.c:%i] error: Arrg! Unable to "
                         "allocate %lu bytes for ID3v2 tag\n",
                         0x32f,
                         static_cast<unsigned long>(tag_size + 1));
        ret = GetSkip(fr)(fr, static_cast<long>(tag_size));
        return ret < 0 ? ret : 0;
    }
    ret = GetRead(fr)(fr, buf, static_cast<long>(tag_size));
    if (ret < 1) {
        if (tag_size != 0 && ret != -10 && !quiet)
            std::fprintf(stderr,
                         "[id3.c:%i] error: Duh, not able to read "
                         "ID3v2 tag data.\n",
                         0x327);
        std::free(buf);
        if ((tag_flags & 0x10) && ret >= 1) {
            int ret2 = GetSkip(fr)(fr, static_cast<long>(tag_size));
            if (ret2 < ret) ret = ret2;
        }
        return ret;
    }
    buf[tag_size] = 0;

    std::size_t offset = 0;
    if (tag_flags & 0x40) { // extended header
        if (tag_size < 4) {
            std::free(buf);
            return 1;
        }
        if (major == 3) {
            offset = (std::size_t(buf[0]) << 24) |
                     (std::size_t(buf[1]) << 16) |
                     (std::size_t(buf[2]) << 8) | buf[3];
        } else if (!Synchsafe(buf, &offset)) {
            if (!quiet)
                std::fprintf(stderr,
                             "[id3.c:%i] error: Bad (non-"
                             "synchsafe) tag offset\n",
                             0x272);
            std::free(buf);
            return 0;
        }
    }
    if (offset + 10 >= tag_size && tag_size >= 10) {
        // TERAMATI: offset >= tag_size-10 ends parsing.
        if (offset >= tag_size - 10) {
            std::free(buf);
            if (tag_flags & 0x10)
                GetSkip(fr)(fr, static_cast<long>(tag_size));
            return 1;
        }
    }

    int plain = (flags & 0x800) ? 1 : 0;
    int store_verbose = quiet ? 0 : 1;
    std::size_t id_len = (major == 2) ? 3 : 4;
    while (offset + id_len + 3 < tag_size) {
        const unsigned char *frame = buf + offset;
        bool id_ok = true;
        for (std::size_t i = 0; i < id_len; ++i) {
            unsigned char c = frame[i];
            if (!((c >= '0' && c <= '9') ||
                  (c >= 'A' && c <= 'Z')))
                id_ok = false;
        }
        if (!id_ok) break;
        char id[5] = {0, 0, 0, 0, 0};
        std::memcpy(id, frame, id_len);
        if (major == 2) {
            // Translate known v2 ids to v3 ids (TERAMATI
            // table); unknown T** kept, others skipped.
            bool found = false;
            for (std::size_t i = 0;
                 i < sizeof(kV2Ids) / sizeof(kV2Ids[0]); ++i) {
                if (std::strncmp(id, kV2Ids[i], 3) == 0) {
                    std::strncpy(id, kV2ToV3[i], 4);
                    found = true;
                    break;
                }
            }
            if (!found && id[0] != 'T') {
                if (!quiet && verbose >= 3)
                    std::fprintf(stderr,
                                 "[id3.c] warning: skipping "
                                 "invalid/unsupported frame "
                                 "%c%c%c\n",
                                 id[0], id[1], id[2]);
                // still need frame size to advance (below)
            }
        }
        std::size_t frame_size;
        std::size_t header_len;
        if (major == 2) {
            frame_size = (std::size_t(frame[3]) << 16) |
                         (std::size_t(frame[4]) << 8) | frame[5];
            header_len = 6;
        } else if (major == 3) {
            frame_size = (std::size_t(frame[4]) << 24) |
                         (std::size_t(frame[5]) << 16) |
                         (std::size_t(frame[6]) << 8) | frame[7];
            header_len = 10;
        } else {
            if (!Synchsafe(frame + 4, &frame_size)) {
                if (!quiet)
                    std::fprintf(stderr,
                                 "[id3.c:%i] error: ID3v2: "
                                 "non-syncsafe size of %s frame, "
                                 "skipping\n",
                                 0x299, id);
                break;
            }
            header_len = 10;
        }
        std::size_t data_off = offset + header_len;
        if (data_off + frame_size > tag_size) {
            if (!quiet)
                std::fprintf(stderr,
                             "[id3.c:%i] error: Whoa! ID3v2 frame "
                             "claims to be larger than the tag\n",
                             0x2a0);
            break;
        }
        const unsigned char *data = buf + data_off;
        // Unsynchronisation: FF 00 -> FF (TERAMATI when tag
        // flag 0x80 set and frame flag bit clear; simplified
        // to tag flag only).
        unsigned char *work = nullptr;
        std::size_t work_size = frame_size;
        if ((tag_flags & 0x80) && frame_size > 0) {
            work = static_cast<unsigned char *>(
                std::malloc(frame_size));
            if (work) {
                std::size_t w = 0;
                for (std::size_t i = 0; i < frame_size; ++i) {
                    work[w++] = data[i];
                    if (data[i] == 0xff && i + 1 < frame_size &&
                        data[i + 1] == 0)
                        ++i;
                }
                work_size = w;
                data = work;
            }
        }

        enum { kSkip, kText, kComment, kExtra, kRva } type = kSkip;
        if (std::strcmp(id, "COMM") == 0 ||
            std::strcmp(id, "USLT") == 0)
            type = kComment;
        else if (std::strcmp(id, "TXXX") == 0)
            type = kExtra;
        else if (std::strcmp(id, "RVA2") == 0)
            type = kRva;
        else if (id[0] == 'T')
            type = kText;

        if (type == kText && work_size > 0) {
            char *entry = AppendText(fr, kId3v2 + 0x40);
            if (entry) {
                std::memcpy(entry + 3, id, 4);
                store_id3_text(entry + 0x20, data, work_size,
                               store_verbose, plain);
            }
        } else if ((type == kComment || type == kExtra) &&
                   work_size > 0) {
            // COMM/USLT: enc + lang[3] + desc + text.
            // TXXX: enc + desc + text.
            std::size_t pre = (type == kComment) ? 4 : 1;
            if (work_size > pre) {
                std::size_t term = FindTerminator(
                    data + pre, work_size - pre, data[0]);
                if (term != std::size_t(-1)) {
                    char *entry = AppendText(
                        fr, kId3v2 + (type == kComment ? 0x30
                                                       : 0x50));
                    if (entry) {
                        std::memcpy(entry + 3, id, 4);
                        if (type == kComment)
                            std::memcpy(entry, data + 1, 3);
                        // Description stored with encoding
                        // byte prepended (TERAMATI).
                        unsigned char *desc =
                            static_cast<unsigned char *>(
                                std::malloc(term + 1));
                        if (desc) {
                            desc[0] = data[0];
                            std::memcpy(desc + 1, data + pre,
                                        term);
                            store_id3_text(entry + 8, desc,
                                           term + 1,
                                           store_verbose, plain);
                            std::free(desc);
                        }
                        std::size_t text_off = pre + term;
                        if (text_off < work_size) {
                            unsigned char *text =
                                static_cast<unsigned char *>(
                                    std::malloc(work_size -
                                                text_off + 1));
                            if (text) {
                                text[0] = data[0];
                                std::memcpy(
                                    text + 1, data + text_off,
                                    work_size - text_off);
                                store_id3_text(
                                    entry + 0x20, text,
                                    work_size - text_off + 1,
                                    store_verbose, plain);
                                std::free(text);
                            }
                        }
                        // Replaygain via TXXX description.
                        if (type == kExtra) {
                            MpgString *d = reinterpret_cast<
                                MpgString *>(entry + 8);
                            MpgString *t = reinterpret_cast<
                                MpgString *>(entry + 0x20);
                            if (d->p && t->p) {
                                bool album = strncasecmp(
                                                 d->p,
                                                 "replaygain_"
                                                 "album_",
                                                 15) == 0;
                                bool track = strncasecmp(
                                                 d->p,
                                                 "replaygain_"
                                                 "track_",
                                                 15) == 0;
                                if (album || track) {
                                    bool peak =
                                        strcasestr(d->p, "peak") !=
                                        nullptr;
                                    StoreRva(
                                        fr, album, peak,
                                        static_cast<float>(
                                            std::atof(t->p)),
                                        !quiet && verbose >= 3);
                                }
                            }
                        }
                    }
                }
            }
        } else if (type == kRva && work_size > 0) {
            // RVA2: identification NUL, then channel/gain
            // pairs. Simplified (shortcut): first pair only.
            const unsigned char *nul = static_cast<
                const unsigned char *>(
                std::memchr(data, 0, work_size));
            if (nul && nul + 4 < data + work_size) {
                if (!quiet && verbose >= 3)
                    std::fprintf(stderr,
                                 "Note: RVA2 identification "
                                 "\"%s\"\n",
                                 data);
                const unsigned char *p = nul + 1;
                // channel type, gain (signed 16, /512 dB)
                std::int16_t gain = static_cast<std::int16_t>(
                    (p[1] << 8) | p[2]);
                bool album = strcasestr(
                                 reinterpret_cast<const char *>(
                                     data),
                                 "album") != nullptr;
                StoreRva(fr, album, false, gain / 512.0f,
                         !quiet && verbose >= 3);
            }
        }
        std::free(work);
        offset = data_off + frame_size;
    }
    std::free(buf);
    if (tag_flags & 0x10) // footer present: skip it
        GetSkip(fr)(fr, static_cast<long>(tag_size));
    return 1;
}
