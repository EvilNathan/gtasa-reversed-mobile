// L34_openal implementasi. Lihat header untuk label TERAMATI/INFERENSI.
// Shortcut berkomentar ditandai "SHORTCUT:".
#include "L34AlBufferFilter.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <csignal>
#include <sched.h>
#include <vector>

namespace {

// alSetError inlined di mana-mana: trap dulu, lalu CAS 0 -> error saja
// (error pertama menang, TERAMATI ldaxr/cbnz/stlxr di ctx+0x60).
void SetError(ALCcontext *ctx, ALenum error) {
    if (TrapALError) raise(5); // SIGTRAP, TERAMATI raise@plt w0=5
    int expected = 0;
    ctx->LastError.compare_exchange_strong(expected, error);
}

void SpinLock(std::atomic<int> &m) {
    for (;;) {
        int old = m.exchange(1);
        if (old != 1) return;
        sched_yield();
    }
}
void SpinUnlock(std::atomic<int> &m) { m.store(0); }

// ReadLock/WriteLock/ReadUnlock/WriteUnlock (bukan di daftar 59; inlined
// di fungsi-fungsi chunk ini, direkonstruksi dari salinan non-inline
// 0x2EF6B0/0x2EF75C/0x2F7B10).
void ReadLock(L34RWLock &l) {
    SpinLock(l.ReadMutex);
    SpinLock(l.WriteMutex);
    if (l.ReadCount.fetch_add(1) == 0) SpinLock(l.ReadWriteMutex);
    SpinUnlock(l.WriteMutex);
    SpinUnlock(l.ReadMutex);
}
void ReadUnlock(L34RWLock &l) {
    if (l.ReadCount.fetch_sub(1) == 1) SpinUnlock(l.ReadWriteMutex);
}
void WriteLock(L34RWLock &l) {
    if (l.WriteCount.fetch_add(1) == 0) SpinLock(l.WriteMutex);
    SpinLock(l.ReadWriteMutex);
}
void WriteUnlock(L34RWLock &l) {
    SpinUnlock(l.ReadWriteMutex);
    if (l.WriteCount.fetch_sub(1) == 1) SpinUnlock(l.WriteMutex);
}

struct FormatInfo { ALenum Format; ALenum ChanConfig; ALenum Type; };
// Tabel format internal LoadData (0x725FB8, 23 entri, TERAMATI).
const FormatInfo kInternalFormats[] = {
    {0x1100,0x1500,0x1400},{0x1101,0x1500,0x1402},{0x10010,0x1500,0x1406},
    {0x1102,0x1501,0x1400},{0x1103,0x1501,0x1402},{0x10011,0x1501,0x1406},
    {0x1207,0x1502,0x1400},{0x1208,0x1502,0x1402},{0x1209,0x1502,0x1406},
    {0x10004,0x1503,0x1400},{0x10005,0x1503,0x1402},{0x1204,0x1503,0x1400},
    {0x1205,0x1503,0x1402},{0x1206,0x1503,0x1406},
    {0x120A,0x1504,0x1400},{0x120B,0x1504,0x1402},{0x120C,0x1504,0x1406},
    {0x120D,0x1505,0x1400},{0x120E,0x1505,0x1402},{0x120F,0x1505,0x1406},
    {0x1210,0x1506,0x1400},{0x1211,0x1506,0x1402},{0x1212,0x1506,0x1406},
};
// Tabel format eksternal alBufferData/SubData (0x725E08, 36 entri).
const FormatInfo kExternalFormats[] = {
    {0x1100,0x1500,0x1401},{0x1101,0x1500,0x1402},{0x10010,0x1500,0x1406},
    {0x10012,0x1500,0x1407},{0x1300,0x1500,0x140C},{0x10014,0x1500,0x140A},
    {0x10016,0x1500,0x140B},
    {0x1102,0x1501,0x1401},{0x1103,0x1501,0x1402},{0x10011,0x1501,0x1406},
    {0x10013,0x1501,0x1407},{0x1301,0x1501,0x140C},{0x10015,0x1501,0x140A},
    {0x10017,0x1501,0x140B},
    {0x1207,0x1502,0x1401},{0x1208,0x1502,0x1402},{0x1209,0x1502,0x1406},
    {0x10022,0x1502,0x140A},
    {0x10004,0x1503,0x1401},{0x10005,0x1503,0x1402},{0x1204,0x1503,0x1401},
    {0x1205,0x1503,0x1402},{0x1206,0x1503,0x1406},{0x10021,0x1503,0x140A},
    {0x120A,0x1504,0x1401},{0x120B,0x1504,0x1402},{0x120C,0x1504,0x1406},
    {0x10023,0x1504,0x140A},
    {0x120D,0x1505,0x1401},{0x120E,0x1505,0x1402},{0x120F,0x1505,0x1406},
    {0x10024,0x1505,0x140A},
    {0x1210,0x1506,0x1401},{0x1211,0x1506,0x1402},{0x1212,0x1506,0x1406},
    {0x10025,0x1506,0x140A},
};
const FormatInfo *FindFormat(const FormatInfo *tab, size_t n, ALenum fmt) {
    for (size_t i = 0; i < n; ++i) if (tab[i].Format == fmt) return &tab[i];
    return nullptr;
}
// Format tujuan per kanal (indeks chanConfig-0x1501, mono = default):
const ALenum kFloatFormatByChan[] = {0x10011,0x1209,0x1206,0x120C,0x120F,0x1212}; // 0x7335D0+4..
const ALenum kShortFormatByChan[] = {0x1103,0x1208,0x1205,0x120B,0x120E,0x1211}; // 0x7335F0
ALenum FormatByChan(const ALenum *tab, ALenum chan, ALenum monoDefault) {
    int i = chan - 0x1501;
    return (i >= 0 && i < 6) ? tab[i] : monoDefault;
}

ALbuffer *LookupBuffer(ALCcontext *ctx, ALuint id) {
    return (ALbuffer *)LookupUIntMapKey(&ctx->Device->BufferMap, id);
}
ALfilter *LookupFilter(ALCcontext *ctx, ALuint id) {
    return (ALfilter *)LookupUIntMapKey(&ctx->Device->FilterMap, id);
}

void SetNullVtable(ALfilter *f) {
    f->SetParami = null_SetParami; f->SetParamiv = null_SetParamiv;
    f->SetParamf = null_SetParamf; f->SetParamfv = null_SetParamfv;
    f->GetParami = null_GetParami; f->GetParamiv = null_GetParamiv;
    f->GetParamf = null_GetParamf; f->GetParamfv = null_GetParamfv;
}
void SetLowPassVtable(ALfilter *f) {
    f->SetParami = lp_SetParami; f->SetParamiv = lp_SetParamiv;
    f->SetParamf = lp_SetParamf; f->SetParamfv = lp_SetParamfv;
    f->GetParami = lp_GetParami; f->GetParamiv = lp_GetParamiv;
    f->GetParamf = lp_GetParamf; f->GetParamfv = lp_GetParamfv;
}

// ---- G.711 (tabel decode TERAMATI cocok 256/256 dengan rumus ini) ----
int16_t DecodeMuLaw(uint8_t u) {
    u = (uint8_t)~u;
    int v = (((u & 0x0F) << 3) + 0x84) << ((u >> 4) & 7);
    v -= 0x84;
    return (int16_t)((u & 0x80) ? -v : v);
}
int16_t DecodeALaw(uint8_t a) {
    a ^= 0x55;
    int exp = (a >> 4) & 7, v = (a & 0x0F) << 4;
    if (exp == 0) v += 8;
    else if (exp == 1) v += 0x108;
    else v = (v + 0x108) << (exp - 1);
    return (int16_t)((a & 0x80) ? v : -v);
}
// Encode: logika TERAMATI dari cabang dst 0x140A/0x140B (clamp 0x7F7B,
// tabel eksponen di 0x725C88/0x725D88 direkonstruksi dari bit tertinggi).
uint8_t EncodeMuLaw(int16_t s) {
    int sign = (s < 0) ? 0x80 : 0;
    int v = s < 0 ? -s : s;
    if (v > 0x7F7B) v = 0x7F7B;
    v += 0x84;
    int exp = 7;
    for (int mask = 0x4000; !(v & mask) && exp > 0; mask >>= 1) --exp;
    int man = (v >> (exp + 3)) & 0x0F;
    return (uint8_t)~(sign | (exp << 4) | man);
}
uint8_t EncodeALaw(int16_t s) {
    int sign = (s >= 0) ? 0x80 : 0;
    int v = s < 0 ? -s : s;
    if (v > 0x7F7B) v = 0x7F7B;
    int exp, man;
    if (v < 0x100) { exp = 0; man = v >> 4; }
    else {
        exp = 1;
        for (int mask = 0x200; !(v & mask) && exp < 7; mask <<= 1) ++exp;
        man = (v >> (exp + 3)) & 0x0F;
    }
    return (uint8_t)((sign | (exp << 4) | man) ^ 0x55);
}

// ---- Konversi sampel tunggal (non-IMA) ----
// INFERENSI skala: decode float = nilai/maks (127,32767,8388607,
// 2147483647; TERAMATI 1/127 dan 1/32767), encode float clamp [-1,1]
// lalu *maks trunc (TERAMATI float->short). Integer<->integer = geser
// bit (TERAMATI byte->short <<8, ubyte->byte xor 0x80, mulaw->byte
// byte tinggi). SHORTCUT: jalur vektor NEON asli tidak direplikasi;
// hasil skalar sama untuk kasus di atas.
bool IsFloatType(ALenum t) { return t == 0x1406 || t == 0x1407; }

double DecodeFloat(const uint8_t *&p, ALenum t) {
    switch (t) {
    case 0x1400: { int v = (int8_t)*p++; return v / 127.0; }
    case 0x1401: { int v = *p++ - 128; return v / 127.0; }
    case 0x1402: { int16_t v; memcpy(&v, p, 2); p += 2; return v / 32767.0; }
    case 0x1403: { uint16_t v; memcpy(&v, p, 2); p += 2; return (v - 32768) / 32767.0; }
    case 0x1404: { int32_t v; memcpy(&v, p, 4); p += 4; return v / 2147483647.0; }
    case 0x1405: { uint32_t v; memcpy(&v, p, 4); p += 4; return ((double)v - 2147483648.0) / 2147483647.0; }
    case 0x1406: { float v; memcpy(&v, p, 4); p += 4; return v; }
    case 0x1407: { double v; memcpy(&v, p, 8); p += 8; return v; }
    case 0x1408: { int32_t v = (int32_t)(p[0] | (p[1] << 8) | (p[2] << 16)); p += 3;
                   if (v & 0x800000) v -= 0x1000000;
                   return v / 8388607.0; }
    case 0x1409: { int32_t v = p[0] | (p[1] << 8) | (p[2] << 16); p += 3;
                   return (v - 8388608) / 8388607.0; }
    case 0x140A: return DecodeMuLaw(*p++) / 32767.0;
    case 0x140B: return DecodeALaw(*p++) / 32767.0;
    default: return 0.0;
    }
}
// Representasi integer skala penuh 32-bit (signed).
int32_t DecodeInt(const uint8_t *&p, ALenum t) {
    switch (t) {
    case 0x1400: return (int32_t)(int8_t)*p++ << 24;
    case 0x1401: return ((int)*p++ - 128) << 24;
    case 0x1402: { int16_t v; memcpy(&v, p, 2); p += 2; return (int32_t)v << 16; }
    case 0x1403: { uint16_t v; memcpy(&v, p, 2); p += 2; return ((int)v - 32768) << 16; }
    case 0x1404: { int32_t v; memcpy(&v, p, 4); p += 4; return v; }
    case 0x1405: { uint32_t v; memcpy(&v, p, 4); p += 4; return (int32_t)(v - 0x80000000u); }
    case 0x1408: { int32_t v = (int32_t)(p[0] | (p[1] << 8) | (p[2] << 16)); p += 3;
                   if (v & 0x800000) v -= 0x1000000;
                   return v << 8; }
    case 0x1409: { int32_t v = p[0] | (p[1] << 8) | (p[2] << 16); p += 3;
                   return (v - 8388608) << 8; }
    case 0x140A: return (int32_t)DecodeMuLaw(*p++) << 16;
    case 0x140B: return (int32_t)DecodeALaw(*p++) << 16;
    default: return 0;
    }
}
void EncodeFloat(uint8_t *&p, ALenum t, double v) {
    double c = std::max(-1.0, std::min(1.0, v));
    switch (t) {
    case 0x1400: *p++ = (uint8_t)(int8_t)(c * 127.0); break;
    case 0x1401: *p++ = (uint8_t)((int)(c * 127.0) + 128); break;
    case 0x1402: { int16_t x = (int16_t)(c * 32767.0); memcpy(p, &x, 2); p += 2; break; }
    case 0x1403: { uint16_t x = (uint16_t)((int)(c * 32767.0) + 32768); memcpy(p, &x, 2); p += 2; break; }
    case 0x1404: { int32_t x = (int32_t)(c * 2147483647.0); memcpy(p, &x, 4); p += 4; break; }
    case 0x1405: { uint32_t x = (uint32_t)(c * 2147483647.0 + 2147483648.0); memcpy(p, &x, 4); p += 4; break; }
    case 0x1406: { float x = (float)v; memcpy(p, &x, 4); p += 4; break; } // tanpa clamp (memcpy TERAMATI)
    case 0x1407: { double x = v; memcpy(p, &x, 8); p += 8; break; }
    case 0x1408: { int32_t x = (int32_t)(c * 8388607.0); p[0] = x; p[1] = x >> 8; p[2] = x >> 16; p += 3; break; }
    case 0x1409: { int32_t x = (int32_t)(c * 8388607.0) + 8388608; p[0] = x; p[1] = x >> 8; p[2] = x >> 16; p += 3; break; }
    case 0x140A: *p++ = EncodeMuLaw((int16_t)(c * 32767.0)); break;
    case 0x140B: *p++ = EncodeALaw((int16_t)(c * 32767.0)); break;
    default: break;
    }
}
void EncodeInt(uint8_t *&p, ALenum t, int32_t v) {
    switch (t) {
    case 0x1400: *p++ = (uint8_t)(v >> 24); break;
    case 0x1401: *p++ = (uint8_t)((v >> 24) + 128); break;
    case 0x1402: { int16_t x = (int16_t)(v >> 16); memcpy(p, &x, 2); p += 2; break; }
    case 0x1403: { uint16_t x = (uint16_t)((v >> 16) + 32768); memcpy(p, &x, 2); p += 2; break; }
    case 0x1404: memcpy(p, &v, 4); p += 4; break;
    case 0x1405: { uint32_t x = (uint32_t)v + 0x80000000u; memcpy(p, &x, 4); p += 4; break; }
    case 0x1408: { int32_t x = v >> 8; p[0] = x; p[1] = x >> 8; p[2] = x >> 16; p += 3; break; }
    case 0x1409: { int32_t x = (v >> 8) + 8388608; p[0] = x; p[1] = x >> 8; p[2] = x >> 16; p += 3; break; }
    case 0x140A: *p++ = EncodeMuLaw((int16_t)(v >> 16)); break;
    case 0x140B: *p++ = EncodeALaw((int16_t)(v >> 16)); break;
    default: break;
    }
}
void ConvertScalar(uint8_t *dst, ALenum dstType, const uint8_t *src,
                   ALenum srcType, ALint count) {
    const uint8_t *sp = src;
    uint8_t *dp = dst;
    if (dstType == srcType) { // memcpy TERAMATI untuk float->float dst
        int bytes = BytesFromUserFmt(srcType);
        if (bytes > 0) memcpy(dst, src, (size_t)count * bytes);
        return;
    }
    for (ALint i = 0; i < count; ++i) {
        if (IsFloatType(srcType) || IsFloatType(dstType))
            EncodeFloat(dp, dstType, DecodeFloat(sp, srcType));
        else
            EncodeInt(dp, dstType, DecodeInt(sp, srcType));
    }
}

} // namespace

extern "C" {
bool TrapALError = false;

// Tabel TERAMATI: 0x733730 / 0x733630 / 0x733750.
ALint ChannelsFromUserFmt(ALenum chanConfig) {
    static const ALint kChan[] = {1, 2, 2, 4, 6, 7, 8};
    int i = chanConfig - 0x1500;
    return (i >= 0 && i <= 6) ? kChan[i] : 0;
}
ALint ChannelsFromFmt(ALenum chanConfig) { return ChannelsFromUserFmt(chanConfig); }
ALint BytesFromFmt(ALenum type) {
    static const ALint kBytes[] = {1, 0, 2, 0, 0, 0, 4};
    int i = type - 0x1400;
    return (i >= 0 && i <= 6) ? kBytes[i] : 0;
}
ALint BytesFromUserFmt(ALenum type) {
    static const ALint kBytes[] = {1, 1, 2, 2, 4, 4, 4, 8, 3, 3, 1, 1};
    int i = type - 0x1400;
    return (i >= 0 && i <= 11) ? kBytes[i] : 0;
}

// ---- IMA4 ----
namespace {
const int kImaStep[89] = {
    7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,
    73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,
    408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,
    1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,
    7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,
    22358,24633,27086,29794,32767};
const int kImaCoeff[16] = {1,3,5,7,9,11,13,15,-1,-3,-5,-7,-9,-11,-13,-15}; // 0x725AA4
const int kImaIndexAdj[16] = {-1,-1,-1,-1,2,4,6,8,-1,-1,-1,-1,2,4,6,8};    // 0x725C48
int ImaClampPred(int v) { return std::max(-32768, std::min(32767, v)); }
int ImaClampIndex(int v) { return std::max(0, std::min(88, v)); }
int ImaDiff(int step, int nibble) {
    int d = step * kImaCoeff[nibble];
    if (d < 0) d += 7; // TERAMATI pembulatan sebelum >>3
    return d >> 3;
}
} // namespace

void DecodeIMA4Block(int16_t *dst, const uint8_t *src, ALint chans) {
    if (chans < 1) return;
    // SHORTCUT: batas array stack asli chans<=8; di sini vector.
    std::vector<int> pred(chans), index(chans);
    const uint8_t *sp = src;
    for (int c = 0; c < chans; ++c) {
        pred[c] = (int16_t)(sp[0] | (sp[1] << 8));
        int idx = (int16_t)(sp[2] | (sp[3] << 8));
        index[c] = ImaClampIndex(idx < 0 ? 0 : idx); // TERAMATI clamp 0..88
        dst[c] = (int16_t)pred[c];
        sp += 4;
    }
    // 64 nibble berikutnya: grup 8 sampel per kanal (TERAMATI loop 8x8).
    for (int group = 0; group < 8; ++group) {
        // Baca 4 byte per kanal = 8 nibble, simpan dulu (interleave asli).
        std::vector<uint32_t> words(chans);
        for (int c = 0; c < chans; ++c) {
            memcpy(&words[c], sp, 4);
            sp += 4;
        }
        for (int s = 0; s < 8; ++s) {
            for (int c = 0; c < chans; ++c) {
                int nib = (words[c] >> (s * 4)) & 0x0F;
                pred[c] = ImaClampPred(pred[c] + ImaDiff(kImaStep[index[c]], nib));
                index[c] = ImaClampIndex(index[c] + kImaIndexAdj[nib]);
                dst[(1 + group * 8 + s) * chans + c] = (int16_t)pred[c];
            }
        }
    }
}

void EncodeIMA4Block(uint8_t *dst, const int16_t *src, ALint *predictor,
                     ALint *index, ALint chans) {
    if (chans < 1) return;
    uint8_t *dp = dst;
    // Sampel pertama tiap kanal di-encode terhadap predictor masuk,
    // lalu header (predictor,index) hasil ditulis (TERAMATI).
    for (int c = 0; c < chans; ++c) {
        int step = kImaStep[ImaClampIndex(index[c])];
        int diff = src[c] - predictor[c];
        int sign = diff < 0 ? 8 : 0;
        int adiff = std::min(std::abs(diff), step * 2);
        int code = (adiff * 8) / step;
        if (code > 0) --code; // TERAMATI: csel lt sesudah sub 1
        int nib = sign | (code >> 1);
        predictor[c] = ImaClampPred(predictor[c] + ImaDiff(step, nib));
        index[c] = ImaClampIndex(index[c] + kImaIndexAdj[nib]);
        dp[0] = (uint8_t)predictor[c];
        dp[1] = (uint8_t)(predictor[c] >> 8);
        dp[2] = (uint8_t)index[c];
        dp[3] = (uint8_t)(index[c] >> 8);
        dp += 4;
    }
    for (int group = 0; group < 8; ++group) {
        for (int c = 0; c < chans; ++c) {
            uint32_t word = 0;
            for (int s = 0; s < 8; ++s) {
                int sample = src[(1 + group * 8 + s) * chans + c];
                int step = kImaStep[ImaClampIndex(index[c])];
                int diff = sample - predictor[c];
                int sign = diff < 0 ? 8 : 0;
                int adiff = std::min(std::abs(diff), step * 2);
                int code = (adiff * 8) / step;
                if (code > 0) --code;
                int nib = sign | (code >> 1);
                predictor[c] = ImaClampPred(predictor[c] + ImaDiff(step, nib));
                index[c] = ImaClampIndex(index[c] + kImaIndexAdj[nib]);
                word |= (uint32_t)nib << (s * 4);
            }
            memcpy(dp, &word, 4);
            dp += 4;
        }
    }
}

void ConvertData(void *dst, ALenum dstType, const void *src, ALenum srcType,
                 ALint chans, ALint samples) {
    if (samples <= 0 || chans <= 0) return; // cbz w5 TERAMATI
    if (dstType - 0x1400 < 0 || dstType - 0x1400 > 12) return;
    if (srcType - 0x1400 < 0 || srcType - 0x1400 > 12) return;
    uint8_t *dp = (uint8_t *)dst;
    const uint8_t *sp = (const uint8_t *)src;
    if (srcType == AL_IMA4_SOFT_L34 && dstType != AL_IMA4_SOFT_L34) {
        // Blok 65 sampel/kanal -> short sementara -> konversi (TERAMATI).
        std::vector<int16_t> tmp((size_t)chans * 65);
        ALint done = 0;
        while (done < samples) {
            DecodeIMA4Block(tmp.data(), sp, chans);
            sp += (size_t)chans * 36;
            ALint n = std::min<ALint>(65, samples - done);
            ConvertScalar(dp, dstType, (const uint8_t *)tmp.data(),
                          AL_SHORT_SOFT_L34, n * chans);
            dp += (size_t)n * chans * BytesFromUserFmt(dstType);
            done += n;
        }
        return;
    }
    if (dstType == AL_IMA4_SOFT_L34) {
        std::vector<int16_t> tmp((size_t)chans * 65);
        std::vector<ALint> pred(chans, 0), index(chans, 0); // nol, persisten antar-blok
        ALint done = 0;
        while (done < samples) {
            ALint n = std::min<ALint>(65, samples - done);
            // Sampel kurang dari 65: sisa tmp lama/nol ikut ter-encode
            // (asli membaca buffer stack; INFERENSI, quirk dipertahankan
            // sebatas tidak meng-nol-kan ulang tmp).
            ConvertScalar((uint8_t *)tmp.data(), AL_SHORT_SOFT_L34, sp,
                          srcType, n * chans);
            sp += (size_t)n * chans * BytesFromUserFmt(srcType);
            EncodeIMA4Block(dp, tmp.data(), pred.data(), index.data(), chans);
            dp += (size_t)chans * 36;
            done += n;
        }
        return;
    }
    ConvertScalar(dp, dstType, sp, srcType, samples * chans);
}

} // extern "C"

extern "C" {

// ---- alBuffer.c ----
void alGenBuffers(ALsizei n, ALuint *buffers) {
    ALCcontext *ctx = GetContextRef();
    if (!ctx) return;
    if (n < 0) { SetError(ctx, AL_INVALID_VALUE_L34); ALCcontext_DecRef(ctx); return; }
    ALint done = 0;
    for (; done < n; ++done) {
        ALbuffer *buf = (ALbuffer *)calloc(1, sizeof(ALbuffer)); // 0x50 TERAMATI
        if (!buf) { SetError(ctx, AL_OUT_OF_MEMORY_L34); break; }
        // calloc meng-nol-kan; asli eksplisit meng-nol-kan 0x34..0x47.
        ALenum err = NewThunkEntry(&buf->Id);
        if (!err) err = InsertUIntMapEntry(&ctx->Device->BufferMap, buf->Id, buf);
        if (err) {
            FreeThunkEntry(buf->Id);
            free(buf);
            SetError(ctx, err);
            break;
        }
        buffers[done] = buf->Id;
    }
    if (done < n && done >= 1) alDeleteBuffers(done, buffers); // rollback TERAMATI
    ALCcontext_DecRef(ctx);
}

void alDeleteBuffers(ALsizei n, const ALuint *buffers) {
    ALCcontext *ctx = GetContextRef();
    if (!ctx) return;
    if (n < 0) { SetError(ctx, AL_INVALID_VALUE_L34); ALCcontext_DecRef(ctx); return; }
    // Validasi dulu semua (TERAMATI dua fase): 0 dilewati, tak dikenal
    // A001, RefCount!=0 A004; bila gagal tidak ada yang dihapus.
    for (ALint i = 0; i < n; ++i) {
        if (!buffers[i]) continue;
        ALbuffer *buf = LookupBuffer(ctx, buffers[i]);
        if (!buf) { SetError(ctx, AL_INVALID_NAME_L34); ALCcontext_DecRef(ctx); return; }
        if (buf->RefCount.load() != 0) { SetError(ctx, AL_INVALID_OPERATION_L34); ALCcontext_DecRef(ctx); return; }
    }
    for (ALint i = 0; i < n; ++i) {
        ALbuffer *buf = (ALbuffer *)RemoveUIntMapKey(&ctx->Device->BufferMap, buffers[i]);
        if (!buf) continue;
        FreeThunkEntry(buf->Id);
        free(buf->Data);
        free(buf);
    }
    ALCcontext_DecRef(ctx);
}

ALboolean alIsBuffer(ALuint buffer) {
    ALCcontext *ctx = GetContextRef();
    if (!ctx) return 0;
    // r19: orig alIsBuffer(0) is true (null buffer quirk);
    // rev lookup-only returned false.
    ALboolean ret = buffer == 0 || LookupBuffer(ctx, buffer) ? 1 : 0;
    ALCcontext_DecRef(ctx);
    return ret;
}

ALenum LoadData(ALbuffer *buffer, ALint freq, ALenum format, ALint samples,
                ALenum chanConfig, ALenum type, const void *data,
                bool userFormat) {
    const FormatInfo *info = FindFormat(kInternalFormats,
        sizeof(kInternalFormats) / sizeof(kInternalFormats[0]), format);
    if (!info) return AL_INVALID_ENUM_L34;
    if (info->ChanConfig != chanConfig) return AL_INVALID_ENUM_L34;
    ALenum internalType = info->Type;
    ALint chans = ChannelsFromFmt(chanConfig);
    ALint bytes = BytesFromFmt(internalType);
    int64_t total = (int64_t)chans * samples * bytes;
    if (total >> 31) return AL_OUT_OF_MEMORY_L34; // lsr #31 TERAMATI
    WriteLock(buffer->Lock);
    if (buffer->RefCount.load() != 0) {
        WriteUnlock(buffer->Lock);
        return AL_INVALID_OPERATION_L34;
    }
    void *newData = realloc(buffer->Data, (size_t)total);
    if (total && !newData) {
        WriteUnlock(buffer->Lock);
        return AL_OUT_OF_MEMORY_L34;
    }
    buffer->Data = newData;
    if (data) ConvertData(buffer->Data, internalType, data, type, chans, samples);
    buffer->ChanConfig = chanConfig;
    buffer->OriginalChanConfig = chanConfig;
    if (userFormat) {
        buffer->OriginalType = type;
        if (type == AL_IMA4_SOFT_L34)
            buffer->OriginalSize = (samples / 65) * 36 * chans; // magic /65 TERAMATI
        else
            buffer->OriginalSize = chans * samples * BytesFromUserFmt(type);
    } else {
        buffer->OriginalType = internalType;
        buffer->OriginalSize = chans * samples * bytes;
    }
    buffer->Samples = samples;
    buffer->Format = format;
    buffer->Frequency = freq;
    buffer->SampleType = internalType;
    buffer->LoopStart = 0;
    buffer->LoopEnd = samples;
    WriteUnlock(buffer->Lock);
    return AL_NO_ERROR_L34;
}

void alBufferData(ALuint buffer, ALenum format, const void *data,
                  ALsizei size, ALsizei freq) {
    ALCcontext *ctx = GetContextRef();
    if (!ctx) return;
    ALbuffer *buf = LookupBuffer(ctx, buffer);
    if (!buf) { SetError(ctx, AL_INVALID_NAME_L34); ALCcontext_DecRef(ctx); return; }
    if (size < 0 || freq < 0) { SetError(ctx, AL_INVALID_VALUE_L34); ALCcontext_DecRef(ctx); return; }
    const FormatInfo *info = FindFormat(kExternalFormats,
        sizeof(kExternalFormats) / sizeof(kExternalFormats[0]), format);
    if (!info) { SetError(ctx, AL_INVALID_ENUM_L34); ALCcontext_DecRef(ctx); return; }
    ALint chans = ChannelsFromUserFmt(info->ChanConfig);
    ALenum loadFormat = format;
    ALint samples;
    switch (info->Type) {
    case 0x1400: case 0x1401: case 0x1402: case 0x1403: case 0x1406: {
        // Frame = kanal * byte tipe (tabel 0x7337A0).
        ALint frame = chans * BytesFromUserFmt(info->Type);
        samples = frame ? size / frame : 0;
        if (frame && size % frame) { SetError(ctx, AL_INVALID_VALUE_L34); ALCcontext_DecRef(ctx); return; }
        break;
    }
    case 0x1404: case 0x1405: case 0x1407: case 0x1408: case 0x1409: {
        ALint frame = chans * BytesFromUserFmt(info->Type);
        samples = frame ? size / frame : 0;
        if (frame && size % frame) { SetError(ctx, AL_INVALID_VALUE_L34); ALCcontext_DecRef(ctx); return; }
        loadFormat = FormatByChan(kFloatFormatByChan, info->ChanConfig, 0x10010);
        break;
    }
    case 0x140A: case 0x140B: { // mu-law/A-law -> format short
        samples = chans ? size / chans : 0;
        if (chans && size % chans) { SetError(ctx, AL_INVALID_VALUE_L34); ALCcontext_DecRef(ctx); return; }
        loadFormat = FormatByChan(kShortFormatByChan, info->ChanConfig, 0x1101);
        break;
    }
    case 0x140C: { // IMA4: blok 36 byte/kanal = 65 sampel
        static const ALint kBlock[] = {36, 72, 72, 144, 216, 252, 288}; // 0x733710
        int ci = info->ChanConfig - 0x1500;
        ALint block = (ci >= 0 && ci <= 6) ? kBlock[ci] : 0;
        ALint blocks = block ? size / block : 0;
        if (block && size % block) { SetError(ctx, AL_INVALID_VALUE_L34); ALCcontext_DecRef(ctx); return; }
        samples = blocks * 65;
        loadFormat = FormatByChan(kShortFormatByChan, info->ChanConfig, 0x1101);
        break;
    }
    default:
        SetError(ctx, AL_INVALID_ENUM_L34); ALCcontext_DecRef(ctx); return;
    }
    ALenum err = LoadData(buf, freq, loadFormat, samples, info->ChanConfig,
                          info->Type, data, true);
    if (err) SetError(ctx, err);
    ALCcontext_DecRef(ctx);
}

void alBufferSubDataSOFT(ALuint buffer, ALenum format, const void *data,
                         ALsizei offset, ALsizei length) {
    ALCcontext *ctx = GetContextRef();
    if (!ctx) return;
    ALbuffer *buf = LookupBuffer(ctx, buffer);
    if (!buf) { SetError(ctx, AL_INVALID_NAME_L34); ALCcontext_DecRef(ctx); return; }
    if (offset < 0 || length < 0) { SetError(ctx, AL_INVALID_VALUE_L34); ALCcontext_DecRef(ctx); return; }
    const FormatInfo *info = FindFormat(kExternalFormats,
        sizeof(kExternalFormats) / sizeof(kExternalFormats[0]), format);
    if (!info) { SetError(ctx, AL_INVALID_ENUM_L34); ALCcontext_DecRef(ctx); return; }
    WriteLock(buf->Lock);
    // Format harus sama persis dengan data asli buffer (TERAMATI).
    if (info->ChanConfig != buf->OriginalChanConfig ||
        info->Type != buf->OriginalType) {
        WriteUnlock(buf->Lock);
        SetError(ctx, AL_INVALID_ENUM_L34);
        ALCcontext_DecRef(ctx);
        return;
    }
    ALint chans = ChannelsFromUserFmt(info->ChanConfig);
    ALint frame;
    if (info->Type == AL_IMA4_SOFT_L34) {
        static const ALint kBlock[] = {36, 72, 72, 144, 216, 252, 288};
        int ci = info->ChanConfig - 0x1500;
        frame = (ci >= 0 && ci <= 6) ? kBlock[ci] : 0;
    } else {
        frame = chans * BytesFromUserFmt(info->Type);
    }
    if (buf->OriginalSize - offset < length ||
        (frame && (offset % frame || length % frame))) {
        WriteUnlock(buf->Lock);
        SetError(ctx, AL_INVALID_VALUE_L34);
        ALCcontext_DecRef(ctx);
        return;
    }
    ALint internalBytes = BytesFromFmt(buf->SampleType);
    ALint dstOffset, samples;
    if (info->Type == AL_IMA4_SOFT_L34) {
        ALint blocks = frame ? offset / frame : 0;
        dstOffset = blocks * 65 * chans * internalBytes;
        samples = (frame ? length / frame : 0) * 65;
    } else {
        ALint div = BytesFromUserFmt(info->Type);
        dstOffset = div ? (offset / div) * internalBytes : 0;
        samples = (div && chans) ? (length / div) / chans : 0;
    }
    ConvertData((uint8_t *)buf->Data + dstOffset, buf->SampleType, data,
                info->Type, chans, samples);
    WriteUnlock(buf->Lock);
    ALCcontext_DecRef(ctx);
}

void alBufferSamplesSOFT(ALuint buffer, ALuint samplerate, ALenum format,
                         ALsizei samples, ALenum channels, ALenum type,
                         const void *data) {
    ALCcontext *ctx = GetContextRef();
    if (!ctx) return;
    ALbuffer *buf = LookupBuffer(ctx, buffer);
    if (!buf) { SetError(ctx, AL_INVALID_NAME_L34); ALCcontext_DecRef(ctx); return; }
    if (!samplerate || samples < 0) { SetError(ctx, AL_INVALID_VALUE_L34); ALCcontext_DecRef(ctx); return; }
    // Kanal 0x1500..0x1506, tipe 0x1400..0x1409 saja (cmp hs 0xA).
    if (channels - 0x1500 < 0 || channels - 0x1500 > 6 ||
        type - 0x1400 < 0 || type - 0x1400 >= 10) {
        SetError(ctx, AL_INVALID_ENUM_L34); ALCcontext_DecRef(ctx); return;
    }
    ALenum err = LoadData(buf, (ALint)samplerate, format, samples, channels,
                          type, data, false);
    if (err) SetError(ctx, err);
    ALCcontext_DecRef(ctx);
}

namespace {
// Inti SubSamples/GetSamples (validasi TERAMATI sama, arah beda).
void BufferSubGetSamples(ALuint buffer, ALsizei offset, ALsizei samples,
                         ALenum channels, ALenum type, void *data, bool get) {
    ALCcontext *ctx = GetContextRef();
    if (!ctx) return;
    ALbuffer *buf = LookupBuffer(ctx, buffer);
    if (!buf) { SetError(ctx, AL_INVALID_NAME_L34); ALCcontext_DecRef(ctx); return; }
    if (offset < 0 || samples < 0) { SetError(ctx, AL_INVALID_VALUE_L34); ALCcontext_DecRef(ctx); return; }
    if (type - 0x1400 < 0 || type - 0x1400 >= 10) {
        SetError(ctx, AL_INVALID_ENUM_L34); ALCcontext_DecRef(ctx); return;
    }
    if (get) ReadLock(buf->Lock); else WriteLock(buf->Lock);
    auto unlock = [&]() { if (get) ReadUnlock(buf->Lock); else WriteUnlock(buf->Lock); };
    if (channels != buf->ChanConfig) {
        unlock(); SetError(ctx, AL_INVALID_ENUM_L34); ALCcontext_DecRef(ctx); return;
    }
    if (buf->Samples - offset < samples) {
        unlock(); SetError(ctx, AL_INVALID_VALUE_L34); ALCcontext_DecRef(ctx); return;
    }
    // Quirk TERAMATI: GetSamples memeriksa samples%65 untuk tipe IMA4,
    // tapi tipe >=0x140A sudah ditolak di atas sehingga tak terjangkau.
    ALint chans = ChannelsFromFmt(buf->ChanConfig);
    ALint bytes = BytesFromFmt(buf->SampleType);
    uint8_t *ptr = (uint8_t *)buf->Data + (size_t)offset * chans * bytes;
    if (get) ConvertData(data, type, ptr, buf->SampleType, chans, samples);
    else ConvertData(ptr, buf->SampleType, data, type, chans, samples);
    unlock();
    ALCcontext_DecRef(ctx);
}
} // namespace

void alBufferSubSamplesSOFT(ALuint buffer, ALsizei offset, ALsizei samples,
                            ALenum channels, ALenum type, const void *data) {
    BufferSubGetSamples(buffer, offset, samples, channels, type,
                        const_cast<void *>(data), false);
}
void alGetBufferSamplesSOFT(ALuint buffer, ALsizei offset, ALsizei samples,
                            ALenum channels, ALenum type, void *data) {
    BufferSubGetSamples(buffer, offset, samples, channels, type, data, true);
}

ALboolean alIsBufferFormatSupportedSOFT(ALenum format) {
    ALCcontext *ctx = GetContextRef();
    if (!ctx) return 0;
    // TERAMATI: 0x1204..0x1212, 0x1100..0x1103, dan 0x10004/05/10/11
    // (mask 0x3003 atas format-0x10004).
    bool ok = (format - 0x1204 >= 0 && format - 0x1204 < 15) ||
              (format - 0x1100 >= 0 && format - 0x1100 < 4) ||
              (format - 0x10004 >= 0 && format - 0x10004 <= 13 &&
               ((1 << (format - 0x10004)) & 0x3003));
    ALCcontext_DecRef(ctx);
    return ok ? 1 : 0;
}

// Setter param buffer: semua A002 kecuali alBufferiv loop points.
namespace {
ALbuffer *BufferForParam(ALCcontext *ctx, ALuint id, bool valuesNull) {
    ALbuffer *buf = LookupBuffer(ctx, id);
    if (!buf) SetError(ctx, AL_INVALID_NAME_L34);
    else if (valuesNull) SetError(ctx, AL_INVALID_VALUE_L34);
    return buf;
}
} // namespace
void alBufferf(ALuint buffer, ALenum, ALfloat) {
    ALCcontext *ctx = GetContextRef(); if (!ctx) return;
    if (BufferForParam(ctx, buffer, false)) SetError(ctx, AL_INVALID_ENUM_L34);
    ALCcontext_DecRef(ctx);
}
void alBuffer3f(ALuint buffer, ALenum, ALfloat, ALfloat, ALfloat) {
    ALCcontext *ctx = GetContextRef(); if (!ctx) return;
    if (BufferForParam(ctx, buffer, false)) SetError(ctx, AL_INVALID_ENUM_L34);
    ALCcontext_DecRef(ctx);
}
void alBufferfv(ALuint buffer, ALenum, const ALfloat *values) {
    ALCcontext *ctx = GetContextRef(); if (!ctx) return;
    if (BufferForParam(ctx, buffer, !values)) SetError(ctx, AL_INVALID_ENUM_L34);
    ALCcontext_DecRef(ctx);
}
void alBufferi(ALuint buffer, ALenum, ALint) {
    ALCcontext *ctx = GetContextRef(); if (!ctx) return;
    if (BufferForParam(ctx, buffer, false)) SetError(ctx, AL_INVALID_ENUM_L34);
    ALCcontext_DecRef(ctx);
}
void alBuffer3i(ALuint buffer, ALenum, ALint, ALint, ALint) {
    ALCcontext *ctx = GetContextRef(); if (!ctx) return;
    if (BufferForParam(ctx, buffer, false)) SetError(ctx, AL_INVALID_ENUM_L34);
    ALCcontext_DecRef(ctx);
}
void alBufferiv(ALuint buffer, ALenum param, const ALint *values) {
    ALCcontext *ctx = GetContextRef(); if (!ctx) return;
    ALbuffer *buf = BufferForParam(ctx, buffer, !values);
    if (!buf || !values) { ALCcontext_DecRef(ctx); return; }
    if (param != 0x2015) { // AL_LOOP_POINTS_SOFT
        SetError(ctx, AL_INVALID_ENUM_L34); ALCcontext_DecRef(ctx); return;
    }
    WriteLock(buf->Lock);
    if (buf->RefCount.load() != 0) {
        WriteUnlock(buf->Lock);
        SetError(ctx, AL_INVALID_OPERATION_L34);
    } else if (values[0] > values[1] || values[1] > buf->Samples) {
        WriteUnlock(buf->Lock);
        SetError(ctx, AL_INVALID_VALUE_L34);
    } else {
        buf->LoopStart = values[0];
        buf->LoopEnd = values[1];
        WriteUnlock(buf->Lock);
    }
    ALCcontext_DecRef(ctx);
}

void alGetBufferf(ALuint buffer, ALenum param, ALfloat *value) {
    ALCcontext *ctx = GetContextRef(); if (!ctx) return;
    ALbuffer *buf = BufferForParam(ctx, buffer, !value);
    if (!buf || !value) { ALCcontext_DecRef(ctx); return; }
    if (param != 0x200B) { // AL_SEC_LENGTH_SOFT
        SetError(ctx, AL_INVALID_ENUM_L34); ALCcontext_DecRef(ctx); return;
    }
    ReadLock(buf->Lock);
    *value = buf->Samples ? (ALfloat)buf->Samples / (ALfloat)buf->Frequency : 0.0f;
    ReadUnlock(buf->Lock);
    ALCcontext_DecRef(ctx);
}
void alGetBufferfv(ALuint buffer, ALenum param, ALfloat *values) {
    alGetBufferf(buffer, param, values); // SHORTCUT: asli duplikat logika sama
}
void alGetBuffer3f(ALuint buffer, ALenum, ALfloat *v1, ALfloat *v2, ALfloat *v3) {
    ALCcontext *ctx = GetContextRef(); if (!ctx) return;
    if (BufferForParam(ctx, buffer, !v1 || !v2 || !v3))
        SetError(ctx, AL_INVALID_ENUM_L34);
    ALCcontext_DecRef(ctx);
}
void alGetBuffer3i(ALuint buffer, ALenum, ALint *v1, ALint *v2, ALint *v3) {
    ALCcontext *ctx = GetContextRef(); if (!ctx) return;
    if (BufferForParam(ctx, buffer, !v1 || !v2 || !v3))
        SetError(ctx, AL_INVALID_ENUM_L34);
    ALCcontext_DecRef(ctx);
}
void alGetBufferi(ALuint buffer, ALenum param, ALint *value) {
    ALCcontext *ctx = GetContextRef(); if (!ctx) return;
    ALbuffer *buf = BufferForParam(ctx, buffer, !value);
    if (!buf || !value) { ALCcontext_DecRef(ctx); return; }
    switch (param) {
    case 0x2001: *value = buf->Frequency; break;               // AL_FREQUENCY
    case 0x2002: {                                             // AL_BITS
        static const ALint kBits[] = {8, 0, 16, 0, 0, 0, 32};  // 0x733610
        int i = buf->SampleType - 0x1400;
        *value = (i >= 0 && i <= 6) ? kBits[i] : 0;
        break;
    }
    case 0x2003: *value = ChannelsFromFmt(buf->ChanConfig); break; // AL_CHANNELS
    case 0x2004: // AL_SIZE (byte internal, di bawah ReadLock TERAMATI)
        ReadLock(buf->Lock);
        *value = buf->Samples * ChannelsFromFmt(buf->ChanConfig) *
                 BytesFromFmt(buf->SampleType);
        ReadUnlock(buf->Lock);
        break;
    case 0x2008: *value = buf->Format; break;                  // format internal
    case 0x2009: *value = buf->OriginalSize; break;
    case 0x200A: *value = buf->Samples; break;
    default: SetError(ctx, AL_INVALID_ENUM_L34); break; // termasuk 2005..2007
    }
    ALCcontext_DecRef(ctx);
}
void alGetBufferiv(ALuint buffer, ALenum param, ALint *values) {
    if (param != 0x2015) { alGetBufferi(buffer, param, values); return; }
    ALCcontext *ctx = GetContextRef(); if (!ctx) return;
    ALbuffer *buf = BufferForParam(ctx, buffer, !values);
    if (!buf || !values) { ALCcontext_DecRef(ctx); return; }
    ReadLock(buf->Lock);
    values[0] = buf->LoopStart;
    values[1] = buf->LoopEnd;
    ReadUnlock(buf->Lock);
    ALCcontext_DecRef(ctx);
}

void ReleaseALBuffers(ALCdevice *device) {
    // Iterasi entri map langsung (TERAMATI), kosongkan value tiap entri.
    for (ALint i = 0; i < device->BufferMap.Size; ++i) {
        ALbuffer *buf = (ALbuffer *)device->BufferMap.Entries[i].Value;
        device->BufferMap.Entries[i].Value = nullptr;
        if (!buf) continue; // SHORTCUT: asli deref tanpa cek
        free(buf->Data);
        FreeThunkEntry(buf->Id);
        free(buf);
    }
}

} // extern "C"

extern "C" {

// ---- alFilter.c ----
void alGenFilters(ALsizei n, ALuint *filters) {
    ALCcontext *ctx = GetContextRef();
    if (!ctx) return;
    if (n < 0) { SetError(ctx, AL_INVALID_VALUE_L34); ALCcontext_DecRef(ctx); return; }
    ALint done = 0;
    for (; done < n; ++done) {
        ALfilter *flt = (ALfilter *)calloc(1, sizeof(ALfilter)); // 0x58 TERAMATI
        if (!flt) { SetError(ctx, AL_OUT_OF_MEMORY_L34); break; }
        flt->Type = 0; // AL_FILTER_NULL
        SetNullVtable(flt);
        ALenum err = NewThunkEntry(&flt->Id);
        if (!err) err = InsertUIntMapEntry(&ctx->Device->FilterMap, flt->Id, flt);
        if (err) {
            FreeThunkEntry(flt->Id);
            free(flt);
            SetError(ctx, err);
            break;
        }
        filters[done] = flt->Id;
    }
    if (done < n && done >= 1) alDeleteFilters(done, filters);
    ALCcontext_DecRef(ctx);
}

void alDeleteFilters(ALsizei n, const ALuint *filters) {
    ALCcontext *ctx = GetContextRef();
    if (!ctx) return;
    if (n < 0) { SetError(ctx, AL_INVALID_VALUE_L34); ALCcontext_DecRef(ctx); return; }
    for (ALint i = 0; i < n; ++i) {
        if (!filters[i]) continue;
        if (!LookupFilter(ctx, filters[i])) {
            SetError(ctx, AL_INVALID_NAME_L34); ALCcontext_DecRef(ctx); return;
        }
    }
    for (ALint i = 0; i < n; ++i) {
        ALfilter *flt = (ALfilter *)RemoveUIntMapKey(&ctx->Device->FilterMap, filters[i]);
        if (!flt) continue;
        FreeThunkEntry(flt->Id);
        free(flt);
    }
    ALCcontext_DecRef(ctx);
}

ALboolean alIsFilter(ALuint filter) {
    ALCcontext *ctx = GetContextRef();
    if (!ctx) return 0;
    // r19: orig alIsFilter(0) is true (AL_FILTER_NULL);
    // rev lookup-only returned false.
    ALboolean ret = filter == 0 || LookupFilter(ctx, filter) ? 1 : 0;
    ALCcontext_DecRef(ctx);
    return ret;
}

void alFilteri(ALuint filter, ALenum param, ALint value) {
    ALCcontext *ctx = GetContextRef();
    if (!ctx) return;
    ALfilter *flt = LookupFilter(ctx, filter);
    if (!flt) { SetError(ctx, AL_INVALID_NAME_L34); ALCcontext_DecRef(ctx); return; }
    if (param != 0x8001) { // AL_FILTER_TYPE
        flt->SetParami(flt, ctx, param, value);
        ALCcontext_DecRef(ctx);
        return;
    }
    if ((ALuint)value > 1) { // cmp hi 1 TERAMATI (negatif ikut invalid)
        SetError(ctx, AL_INVALID_VALUE_L34);
        ALCcontext_DecRef(ctx);
        return;
    }
    if (value == 1) { // AL_FILTER_LOWPASS: gain=gainHF=1.0 TERAMATI
        SetLowPassVtable(flt);
        flt->State.LowPass.Gain = 1.0f;
        flt->State.LowPass.GainHF = 1.0f;
    } else {
        SetNullVtable(flt);
    }
    flt->Type = value;
    ALCcontext_DecRef(ctx);
}
void alFilteriv(ALuint filter, ALenum param, const ALint *values) {
    if (param == 0x8001) { // dibaca sebelum GetContextRef, TERAMATI
        alFilteri(filter, param, values[0]);
        return;
    }
    ALCcontext *ctx = GetContextRef(); if (!ctx) return;
    ALfilter *flt = LookupFilter(ctx, filter);
    if (!flt) SetError(ctx, AL_INVALID_NAME_L34);
    else flt->SetParamiv(flt, ctx, param, values);
    ALCcontext_DecRef(ctx);
}
void alFilterf(ALuint filter, ALenum param, ALfloat value) {
    ALCcontext *ctx = GetContextRef(); if (!ctx) return;
    ALfilter *flt = LookupFilter(ctx, filter);
    if (!flt) SetError(ctx, AL_INVALID_NAME_L34);
    else flt->SetParamf(flt, ctx, param, value);
    ALCcontext_DecRef(ctx);
}
void alFilterfv(ALuint filter, ALenum param, const ALfloat *values) {
    ALCcontext *ctx = GetContextRef(); if (!ctx) return;
    ALfilter *flt = LookupFilter(ctx, filter);
    if (!flt) SetError(ctx, AL_INVALID_NAME_L34);
    else flt->SetParamfv(flt, ctx, param, values);
    ALCcontext_DecRef(ctx);
}
void alGetFilteri(ALuint filter, ALenum param, ALint *value) {
    ALCcontext *ctx = GetContextRef(); if (!ctx) return;
    ALfilter *flt = LookupFilter(ctx, filter);
    if (!flt) SetError(ctx, AL_INVALID_NAME_L34);
    else if (param == 0x8001) *value = flt->Type;
    else flt->GetParami(flt, ctx, param, value);
    ALCcontext_DecRef(ctx);
}
void alGetFilteriv(ALuint filter, ALenum param, ALint *values) {
    // SHORTCUT: asli lookup dua kali untuk param tipe; hasil sama.
    alGetFilteri(filter, param, values);
}
void alGetFilterf(ALuint filter, ALenum param, ALfloat *value) {
    ALCcontext *ctx = GetContextRef(); if (!ctx) return;
    ALfilter *flt = LookupFilter(ctx, filter);
    if (!flt) SetError(ctx, AL_INVALID_NAME_L34);
    else flt->GetParamf(flt, ctx, param, value);
    ALCcontext_DecRef(ctx);
}
void alGetFilterfv(ALuint filter, ALenum param, ALfloat *values) {
    ALCcontext *ctx = GetContextRef(); if (!ctx) return;
    ALfilter *flt = LookupFilter(ctx, filter);
    if (!flt) SetError(ctx, AL_INVALID_NAME_L34);
    else flt->GetParamfv(flt, ctx, param, values);
    ALCcontext_DecRef(ctx);
}

ALfloat lpCoeffCalc(ALfloat gain, ALfloat gainHF) {
    // TERAMATI persis: konstanta 0.9999f / 0.001f dari .rodata.
    if (gain >= 0.9999f) return 0.0f;
    // orig 0x307984: fmaxnm gain,0.001f (NaN gain -> 0.001f); std::max
    // propagates NaN, std::fmax does not.
    gain = std::fmax(gain, 0.001f);
    // FMA order TERAMATI 0x3079b8: s4 = gain^2 - gainHF^2*gain^2,
    // a = (1-gainHF)*2*gain - s4, numerator = 1 - gain*gainHF - sqrt(a).
    float s4 = std::fma(-(gainHF * gainHF), gain * gain, gain * gain);
    float a = std::fma(1.0f - gainHF, gain + gain, -s4);
    return (std::fma(-gain, gainHF, 1.0f) - std::sqrt(a)) / (1.0f - gain);
}

void ReleaseALFilters(ALCdevice *device) {
    for (ALint i = 0; i < device->FilterMap.Size; ++i) {
        ALfilter *flt = (ALfilter *)device->FilterMap.Entries[i].Value;
        device->FilterMap.Entries[i].Value = nullptr;
        if (!flt) continue; // SHORTCUT: asli deref tanpa cek
        FreeThunkEntry(flt->Id);
        free(flt);
    }
}

// ---- Vtable lowpass (param 1=AL_LOWPASS_GAIN, 2=AL_LOWPASS_GAINHF) ----
namespace {
void LpSetGain(ALfilter *f, ALCcontext *ctx, ALenum param, ALfloat v) {
    if (param != 1 && param != 2) { SetError(ctx, AL_INVALID_ENUM_L34); return; }
    if (v < 0.0f || v > 1.0f) { SetError(ctx, AL_INVALID_VALUE_L34); return; }
    if (param == 1) f->State.LowPass.Gain = v;
    else f->State.LowPass.GainHF = v;
}
void LpGetGain(ALfilter *f, ALCcontext *ctx, ALenum param, ALfloat *v) {
    if (param == 1) *v = f->State.LowPass.Gain;
    else if (param == 2) *v = f->State.LowPass.GainHF;
    else SetError(ctx, AL_INVALID_ENUM_L34);
}
} // namespace
void lp_SetParami(ALfilter *, ALCcontext *ctx, ALenum, ALint) {
    SetError(ctx, AL_INVALID_ENUM_L34);
}
void lp_SetParamiv(ALfilter *, ALCcontext *ctx, ALenum, const ALint *) {
    SetError(ctx, AL_INVALID_ENUM_L34);
}
void lp_SetParamf(ALfilter *f, ALCcontext *ctx, ALenum param, ALfloat v) {
    LpSetGain(f, ctx, param, v);
}
void lp_SetParamfv(ALfilter *f, ALCcontext *ctx, ALenum param, const ALfloat *v) {
    LpSetGain(f, ctx, param, v[0]); // v[0] dibaca dulu, TERAMATI
}
void lp_GetParami(ALfilter *, ALCcontext *ctx, ALenum, ALint *) {
    SetError(ctx, AL_INVALID_ENUM_L34);
}
void lp_GetParamiv(ALfilter *, ALCcontext *ctx, ALenum, ALint *) {
    SetError(ctx, AL_INVALID_ENUM_L34);
}
void lp_GetParamf(ALfilter *f, ALCcontext *ctx, ALenum param, ALfloat *v) {
    LpGetGain(f, ctx, param, v);
}
void lp_GetParamfv(ALfilter *f, ALCcontext *ctx, ALenum param, ALfloat *v) {
    LpGetGain(f, ctx, param, v);
}
// ---- Vtable null: semua A002 ----
void null_SetParami(ALfilter *, ALCcontext *ctx, ALenum, ALint) { SetError(ctx, AL_INVALID_ENUM_L34); }
void null_SetParamiv(ALfilter *, ALCcontext *ctx, ALenum, const ALint *) { SetError(ctx, AL_INVALID_ENUM_L34); }
void null_SetParamf(ALfilter *, ALCcontext *ctx, ALenum, ALfloat) { SetError(ctx, AL_INVALID_ENUM_L34); }
void null_SetParamfv(ALfilter *, ALCcontext *ctx, ALenum, const ALfloat *) { SetError(ctx, AL_INVALID_ENUM_L34); }
void null_GetParami(ALfilter *, ALCcontext *ctx, ALenum, ALint *) { SetError(ctx, AL_INVALID_ENUM_L34); }
void null_GetParamiv(ALfilter *, ALCcontext *ctx, ALenum, ALint *) { SetError(ctx, AL_INVALID_ENUM_L34); }
void null_GetParamf(ALfilter *, ALCcontext *ctx, ALenum, ALfloat *) { SetError(ctx, AL_INVALID_ENUM_L34); }
void null_GetParamfv(ALfilter *, ALCcontext *ctx, ALenum, ALfloat *) { SetError(ctx, AL_INVALID_ENUM_L34); }

} // extern "C"
