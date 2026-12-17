// Differential A/B: LIBRARY mpg123 + OpenAL + OSWrapper (pure helpers).
//
// Scope: stateless / buffer-only helpers only. No device, context,
// thread, JNI or file-content init: OpenAL al* entries used here are
// the no-context paths, OSWrapper zip entries only probe missing
// files, and mpg123 handles are zeroed raw buffers (never opened).
//
// Signatures from source/library/{mpg123,openal,os_base,os_android}
// headers; symbol names are the exact ledger mangled names
// (ledger/functions-arm64.csv). Adapter typedefs are local; no source
// header is included. Only symbols called on BOTH sides are listed in
// each DT_TEST.
//
// Layout notes (TERAMATI from the reversed headers):
//  - mpg123_string { char* p; size_t size; size_t fill; } (0x18).
//  - mpg123_handle: original layout 0xb820 (L21 offsets), reversed
//    L25 layout 0xb390 with different field offsets. The header case
//    therefore writes logical fields at BOTH offset sets in both
//    buffers and compares each side at its own offsets; a whole-buffer
//    memcmp would compare two different struct layouts, not behaviour.
//    p.flags (MPG123_QUIET=0x20) is set at both offsets to keep the
//    invalid-header path silent. do_layer (a function pointer into
//    each side's own code) is intentionally not compared.
//  - ALeffect 0xe0, ALCcontext LastError at +0x60 (fake zeroed
//    context; SetError CASes that word, reset before every op).
//  - bs2b state 0x68 (L37 offsets).
#include "../framework.h"

#include <climits>
#include <cstdlib>
#include <string>
#include <vector>

namespace {

void expectStr(dt::Ctx& c, const char* o, const char* r, const char* what) {
    if (!o || !r) {
        c.check(o == r, what);
        return;
    }
    c.check(std::strcmp(o, r) == 0, what);
}

struct MpgStr {
    char* p = nullptr;
    size_t size = 0;
    size_t fill = 0;
};

void expectMpgStr(dt::Ctx& c, const MpgStr& o, const MpgStr& r,
                  const char* what) {
    c.expectEq(o.size, r.size, what);
    c.expectEq(o.fill, r.fill, what);
    c.check((o.p == nullptr) == (r.p == nullptr), what);
    if (o.p && r.p && o.fill == r.fill && o.fill > 0)
        c.expectMem(o.p, r.p, o.fill, what);
}

void freeMpgStr(MpgStr& s) {
    std::free(s.p);
    s = MpgStr{};
}

int32_t readI32(const unsigned char* buf, size_t off) {
    int32_t v;
    std::memcpy(&v, buf + off, 4);
    return v;
}
void writeI32(unsigned char* buf, size_t off, int32_t v) {
    std::memcpy(buf + off, &v, 4);
}

// Double-buffer compare: framework expectMem applies float32-lane
// tolerance, which rejects 1-ULP double differences. Use a relative
// double tolerance instead (NaN==NaN, inf sign must match).
void expectMemDouble(dt::Ctx& c, const double* o, const double* r,
                     size_t n, const char* what) {
    bool ok = true;
    for (size_t i = 0; i < n; ++i) {
        double a = o[i], b = r[i];
        if (a == b) continue;
        if (std::isnan(a) && std::isnan(b)) continue;
        double d = std::fabs(a - b);
        double m = std::fmax(std::fabs(a), std::fabs(b));
        if (!(d <= 1e-12 || d <= 1e-12 * m)) { ok = false; break; }
    }
    c.check(ok, what);
}

} // namespace

// ---------------------------------------------------------------- mpg123

DT_TEST(library, mpg123_tables,
        "mpg123_encsize", "mpg123_rates", "mpg123_encodings",
        "mpg123_feature", "mpg123_decoders", "mpg123_supported_decoders",
        "INT123_dectype", "INT123_defdec", "INT123_decclass",
        "INT123_check_decoders", "mpg123_current_decoder") {
    using EncSizeFn = int (*)(int);
    using RatesFn = void (*)(const long**, size_t*);
    using EncodingsFn = void (*)(const int**, size_t*);
    using FeatureFn = int (*)(int);
    using DecodersFn = const char** (*)();
    using DecTypeFn = int (*)(const char*);
    using DefDecFn = int (*)();
    using DecClassFn = int (*)(int);
    using CheckDecFn = void (*)();
    using CurrentDecFn = const char* (*)(void*);
    EncSizeFn oEnc, rEnc;
    RatesFn oRates, rRates;
    EncodingsFn oEncs, rEncs;
    FeatureFn oFeat, rFeat;
    DecodersFn oDecs, rDecs, oSup, rSup;
    DecTypeFn oType, rType;
    DefDecFn oDef, rDef;
    DecClassFn oCls, rCls;
    CheckDecFn oChk, rChk;
    CurrentDecFn oCur, rCur;
    if (!c.pair("mpg123_encsize", oEnc, rEnc)) return;
    if (!c.pair("mpg123_rates", oRates, rRates)) return;
    if (!c.pair("mpg123_encodings", oEncs, rEncs)) return;
    if (!c.pair("mpg123_feature", oFeat, rFeat)) return;
    if (!c.pair("mpg123_decoders", oDecs, rDecs)) return;
    if (!c.pair("mpg123_supported_decoders", oSup, rSup)) return;
    if (!c.pair("INT123_dectype", oType, rType)) return;
    if (!c.pair("INT123_defdec", oDef, rDef)) return;
    if (!c.pair("INT123_decclass", oCls, rCls)) return;
    if (!c.pair("INT123_check_decoders", oChk, rChk)) return;
    if (!c.pair("mpg123_current_decoder", oCur, rCur)) return;

    const int encEdge[] = {0, 1, 2, 4, 8, 0xf, 0x10, 0x40, 0x80, 0x100,
                           0x200, 0x400, 0x800, 0x1000, 0x4000, 0x8000,
                           -1, INT_MIN, INT_MAX, 0x1234};
    for (int e : encEdge) c.expectEq(oEnc(e), rEnc(e), "encsize edge");
    for (int i = 0; i < 1000; ++i) {
        int e = c.irand(-100000, 100000);
        c.expectEq(oEnc(e), rEnc(e), "encsize random");
    }

    for (int combo = 0; combo < 4; ++combo) {
        const long *oPtr = nullptr, *rPtr = nullptr;
        size_t oCnt = 777, rCnt = 777;
        oRates(combo & 1 ? &oPtr : nullptr, combo & 2 ? &oCnt : nullptr);
        rRates(combo & 1 ? &rPtr : nullptr, combo & 2 ? &rCnt : nullptr);
        c.expectEq(oCnt, rCnt, "rates count");
        c.check((oPtr == nullptr) == (rPtr == nullptr), "rates ptr nullness");
        if (oPtr && rPtr && oCnt == rCnt && oCnt <= 64)
            c.expectMem(oPtr, rPtr, oCnt * sizeof(long), "rates table");
        const int *oEPtr = nullptr, *rEPtr = nullptr;
        size_t oECnt = 777, rECnt = 777;
        oEncs(combo & 1 ? &oEPtr : nullptr, combo & 2 ? &oECnt : nullptr);
        rEncs(combo & 1 ? &rEPtr : nullptr, combo & 2 ? &rECnt : nullptr);
        c.expectEq(oECnt, rECnt, "encodings count");
        c.check((oEPtr == nullptr) == (rEPtr == nullptr),
                "encodings ptr nullness");
        if (oEPtr && rEPtr && oECnt == rECnt && oECnt <= 64)
            c.expectMem(oEPtr, rEPtr, oECnt * sizeof(int), "encodings table");
    }

    for (int k = -5; k <= 20; ++k)
        c.expectEq(oFeat(k), rFeat(k), "feature edge");
    for (int i = 0; i < 200; ++i) {
        int k = c.irand(-1000, 1000);
        c.expectEq(oFeat(k), rFeat(k), "feature random");
    }

    auto cmpDecList = [&](DecodersFn o, DecodersFn r, const char* what) {
        const char** ol = o();
        const char** rl = r();
        c.check((ol == nullptr) == (rl == nullptr), what);
        if (!ol || !rl) return;
        for (int i = 0; i < 32; ++i) {
            expectStr(c, ol[i], rl[i], what);
            if (!ol[i] || !rl[i]) break;
        }
    };
    cmpDecList(oDecs, rDecs, "decoders list");
    cmpDecList(oSup, rSup, "supported decoders list");

    const char* names[] = {nullptr, "", "auto", "AUTO", "generic",
                           "Generic", "generic_dither", "i386", "MMX",
                           "mmx", "3DNow", "3dnowext", "AltiVec", "SSE",
                           "x86-64", "ARM", "NEON", "nodec", "junk",
                           "generic ", " generic", "a"};
    for (const char* n : names)
        c.expectEq(oType(n), rType(n), "dectype name");
    for (int i = 0; i < 300; ++i) {
        char buf[16];
        int len = c.irand(0, 12);
        for (int j = 0; j < len; ++j)
            buf[j] = static_cast<char>('a' + c.irand(0, 25));
        buf[len] = 0;
        c.expectEq(oType(buf), rType(buf), "dectype random");
    }

    c.expectEq(oDef(), rDef(), "defdec");
    for (int t = -3; t <= 20; ++t)
        c.expectEq(oCls(t), rCls(t), "decclass edge");
    oChk();
    rChk();
    c.check(true, "check_decoders ran");

    expectStr(c, oCur(nullptr), rCur(nullptr), "current_decoder null");
    // cpu_opts.type: orig +0x93d8, rev +0x9150 (write both, both sides).
    static unsigned char bufO[0xc000], bufR[0xc000];
    for (int t = 0; t <= 15; ++t) {
        std::memset(bufO, 0, sizeof bufO);
        std::memset(bufR, 0, sizeof bufR);
        writeI32(bufO, 0x93d8, t);
        writeI32(bufO, 0x9150, t);
        writeI32(bufR, 0x93d8, t);
        writeI32(bufR, 0x9150, t);
        expectStr(c, oCur(bufO), rCur(bufR), "current_decoder type");
    }
}

DT_TEST(library, mpg123_header_parse,
        "decode_header", "INT123_frame_freq", "INT123_frame_bitrate",
        "mpg123_tpf", "INT123_compute_bpf") {
    using DecodeHeaderFn = int (*)(void*, unsigned long);
    using FrameFreqFn = long (*)(void*);
    using FrameBitrateFn = int (*)(void*);
    using TpfFn = double (*)(void*);
    using BpfFn = double (*)(void*);
    DecodeHeaderFn oDec, rDec;
    FrameFreqFn oFreq, rFreq;
    FrameBitrateFn oBr, rBr;
    TpfFn oTpf, rTpf;
    BpfFn oBpf, rBpf;
    if (!c.pair("decode_header", oDec, rDec)) return;
    if (!c.pair("INT123_frame_freq", oFreq, rFreq)) return;
    if (!c.pair("INT123_frame_bitrate", oBr, rBr)) return;
    if (!c.pair("mpg123_tpf", oTpf, rTpf)) return;
    if (!c.pair("INT123_compute_bpf", oBpf, rBpf)) return;

    struct HField {
        size_t origOff, revOff;
        const char* name;
    };
    // orig: L21Mpg123.h offsets; rev: L25MpgParse.h struct offsets.
    const HField fields[] = {
        {0x9410, 0x9178, "stereo"},   {0x9424, 0x9184, "lsf"},
        {0x9428, 0x9188, "mpeg25"},   {0x9434, 0x9194, "lay"},
        {0x9440, 0x91a0, "error_protection"},
        {0x9444, 0x91a4, "bitrate_index"},
        {0x9448, 0x91a8, "sampling_frequency"},
        {0x944c, 0x91ac, "padding"},  {0x9450, 0x91b0, "extension"},
        {0x9454, 0x91b4, "mode"},     {0x9458, 0x91b8, "mode_ext"},
        {0x945c, 0x91bc, "copyright"}, {0x9460, 0x91c0, "original"},
        {0x9464, 0x91c4, "emphasis"}, {0x9468, 0x91c8, "framesize"},
        {0x951c, 0x9254, "ssize"},    {0x94a0, 0x91f0, "freeformat"},
    };
    static unsigned char bufO[0xc000], bufR[0xc000];
    auto setup = [&]() {
        std::memset(bufO, 0, sizeof bufO);
        std::memset(bufR, 0, sizeof bufR);
        // p.flags |= MPG123_QUIET at orig +0xb580 / rev +0xb1e0.
        for (unsigned char* b : {bufO, bufR}) {
            int64_t quiet = 0x20;
            std::memcpy(b + 0xb580, &quiet, 8);
            std::memcpy(b + 0xb1e0, &quiet, 8);
        }
    };
    auto cmpFields = [&](const char* what) {
        for (const HField& f : fields)
            c.expectEq(readI32(bufO, f.origOff), readI32(bufR, f.revOff),
                       f.name);
        int64_t oOld, rOld; // oldhead: orig +0xb440, rev +0xb178
        std::memcpy(&oOld, bufO + 0xb440, 8);
        std::memcpy(&rOld, bufR + 0xb178, 8);
        c.expectEq(oOld, rOld, what);
    };
    auto oneHeader = [&](uint32_t head, const char* what) {
        setup();
        int ro = oDec(bufO, head);
        int rr = rDec(bufR, head);
        c.expectEq(ro, rr, what);
        cmpFields(what);
    };

    const uint32_t edge[] = {0u, 0xffffffffu, 0xfffb9000u, 0xfffb9200u,
                             0xffe00000u, 0xfff00000u, 0xfffe0000u,
                             0x12345678u, 0xfffb0000u, 0xfffbffffu};
    for (uint32_t h : edge) oneHeader(h, "decode_header edge");
    // Systematic sweep: version x layer x bitrate x samplerate x
    // padding x mode (freeformat bitrate index 0 included; the zeroed
    // freeformat_framesize takes the already-known-size path).
    for (int ver = 0; ver < 4; ++ver)
        for (int lay = 0; lay < 4; ++lay)
            for (int br : {0, 1, 9, 14, 15})
                for (int sr = 0; sr < 4; ++sr)
                    for (int pad = 0; pad < 2; ++pad)
                        for (int mode : {0, 3}) {
                            uint32_t h = 0xffe00000u | (ver << 19) |
                                         (lay << 17) | (1u << 16) |
                                         (br << 12) | (sr << 10) |
                                         (pad << 9) | (mode << 6) | 0x2u;
                            oneHeader(h, "decode_header sweep");
                        }
    for (int i = 0; i < 2000; ++i)
        oneHeader(static_cast<uint32_t>(c.rng()), "decode_header random");
    for (int i = 0; i < 2000; ++i)
        oneHeader(0xffe00000u |
                      (static_cast<uint32_t>(c.rng()) & 0x1fffffu),
                  "decode_header random sync");
    // Sequential headers on one handle (oldhead / resync path).
    setup();
    const uint32_t seq[] = {0xfffb9000u, 0xfffb9000u, 0xfffb9200u,
                            0xfff39000u, 0x00000000u, 0xfffb9000u,
                            0xffeb9000u, 0xfffb9000u};
    for (uint32_t h : seq) {
        int ro = oDec(bufO, h);
        int rr = rDec(bufR, h);
        c.expectEq(ro, rr, "decode_header sequence ret");
        cmpFields("decode_header sequence");
    }

    // frame_freq / bitrate / tpf / bpf over logical field combos.
    auto setBoth = [&](const HField& f, int32_t v) {
        writeI32(bufO, f.origOff, v);
        writeI32(bufO, f.revOff, v);
        writeI32(bufR, f.origOff, v);
        writeI32(bufR, f.revOff, v);
    };
    // fields[] indices: lsf=1, lay=3, bitrate_index=5, sampling_freq=6.
    c.expectF64(oTpf(nullptr), rTpf(nullptr), "tpf null");
    for (int lsf = 0; lsf <= 1; ++lsf)
        for (int lay = 1; lay <= 3; ++lay)
            for (int br = 0; br < 16; ++br)
                for (int sf = 0; sf <= 8; ++sf) {
                    setup();
                    setBoth(fields[1], lsf);
                    setBoth(fields[3], lay);
                    setBoth(fields[5], br);
                    setBoth(fields[6], sf);
                    c.expectEq(oFreq(bufO), rFreq(bufR), "frame_freq");
                    c.expectEq(oBr(bufO), rBr(bufR), "frame_bitrate");
                    c.expectF64(oTpf(bufO), rTpf(bufR), "tpf");
                    c.expectF64(oBpf(bufO), rBpf(bufR), "compute_bpf");
                }
    // lay 0 only: tpf indexes bs[lay] (4 entries), so lay outside
    // 0..3 would be an out-of-bounds read on both sides.
    for (int lay : {0}) { // tpf/bpf default paths (no bitrate)
        setup();
        setBoth(fields[1], 0);
        setBoth(fields[3], lay);
        setBoth(fields[5], 9);
        setBoth(fields[6], 0);
        c.expectF64(oTpf(bufO), rTpf(bufR), "tpf lay edge");
        c.expectF64(oBpf(bufO), rBpf(bufR), "compute_bpf lay edge");
    }
}

DT_TEST(library, mpg123_synth_helpers,
        "INT123_prepare_decode_tables", "INT123_dct64",
        "INT123_do_equalizer", "INT123_dct36", "dct12") {
    using PrepareFn = void (*)();
    using Dct64Fn = void (*)(double*, double*, const double*);
    using EqualizerFn = void (*)(double*, int, const double*);
    using Dct36Fn = void (*)(double*, double*, double*, double*, double*);
    using Dct12Fn = void (*)(double*, double*, double*, double*, double*);
    PrepareFn oPrep, rPrep;
    Dct64Fn oD64, rD64;
    EqualizerFn oEq, rEq;
    Dct36Fn oD36, rD36;
    Dct12Fn oD12, rD12;
    if (!c.pair("INT123_prepare_decode_tables", oPrep, rPrep)) return;
    if (!c.pair("INT123_dct64", oD64, rD64)) return;
    if (!c.pair("INT123_do_equalizer", oEq, rEq)) return;
    if (!c.pair("INT123_dct36", oD36, rD36)) return;
    if (!c.pair("dct12", oD12, rD12)) return;

    oPrep();
    rPrep();
    oPrep(); // idempotent on both sides
    rPrep();

    auto fillRand = [&](double* p, int n, float lo, float hi) {
        for (int i = 0; i < n; ++i) p[i] = c.frand(lo, hi);
    };
    for (int iter = 0; iter < 300; ++iter) {
        double in[32] = {};
        if (iter == 1) in[0] = 1.0;
        if (iter == 2)
            for (double& v : in) v = 1e100;
        if (iter == 3)
            for (double& v : in) v = 1e-320; // denormal
        if (iter >= 4) fillRand(in, 32, -10.f, 10.f);
        static double o1[272], o2[272], r1[272], r2[272];
        for (int i = 0; i < 272; ++i) o1[i] = o2[i] = r1[i] = r2[i] = 123.5;
        oD64(o1, o2, in);
        rD64(r1, r2, in);
        expectMemDouble(c, o1, r1, 272, "dct64 out1");
        expectMemDouble(c, o2, r2, 272, "dct64 out2");
    }
    for (int iter = 0; iter < 300; ++iter) {
        double bandO[32], bandR[32], eq[128];
        fillRand(bandO, 32, -5.f, 5.f);
        std::memcpy(bandR, bandO, sizeof bandO);
        fillRand(eq, 128, -2.f, 2.f);
        if (iter == 0)
            for (double& v : eq) v = 0.0;
        int chan = c.irand(0, 3);
        oEq(bandO, chan, eq);
        rEq(bandR, chan, eq);
        c.expectMem(bandO, bandR, sizeof bandO, "do_equalizer");
    }
    for (int iter = 0; iter < 300; ++iter) {
        double inO[18] = {}, inR[18] = {}, o1[18], o2[18], q1[18], q2[18];
        double w[36], tsO[18 * 32], tsR[18 * 32];
        if (iter == 1) inO[0] = inR[0] = 1.0;
        if (iter >= 2) {
            fillRand(inO, 18, -5.f, 5.f);
            std::memcpy(inR, inO, sizeof inO);
        }
        fillRand(o1, 18, -1.f, 1.f);
        std::memcpy(q1, o1, sizeof o1);
        fillRand(w, 36, -2.f, 2.f);
        for (int i = 0; i < 18; ++i) o2[i] = q2[i] = 7.25;
        for (int i = 0; i < 18 * 32; ++i) tsO[i] = tsR[i] = -3.5;
        oD36(inO, o1, o2, w, tsO);
        rD36(inR, q1, q2, w, tsR);
        c.expectMem(inO, inR, sizeof inO, "dct36 in mutated");
        c.expectMem(o2, q2, sizeof o2, "dct36 o2");
        c.expectMem(tsO, tsR, sizeof tsO, "dct36 tsbuf");
    }
    for (int iter = 0; iter < 300; ++iter) {
        double inO[18] = {}, inR[18] = {}, o1[18], o2[18], q1[18], q2[18];
        double wi[12], tsO[18 * 32], tsR[18 * 32];
        if (iter == 1) inO[0] = inR[0] = 1.0;
        if (iter >= 2) {
            fillRand(inO, 18, -5.f, 5.f);
            std::memcpy(inR, inO, sizeof inO);
        }
        fillRand(o1, 18, -1.f, 1.f);
        std::memcpy(q1, o1, sizeof o1);
        fillRand(wi, 12, -2.f, 2.f);
        for (int i = 0; i < 18; ++i) o2[i] = q2[i] = 7.25;
        for (int i = 0; i < 18 * 32; ++i) tsO[i] = tsR[i] = -3.5;
        oD12(inO, o1, o2, wi, tsO);
        rD12(inR, q1, q2, wi, tsR);
        c.expectMem(inO, inR, sizeof inO, "dct12 in");
        c.expectMem(o1, q1, sizeof o1, "dct12 out1");
        c.expectMem(o2, q2, sizeof o2, "dct12 out2");
        c.expectMem(tsO, tsR, sizeof tsO, "dct12 ts");
    }
}

DT_TEST(library, mpg123_string_id3,
        "mpg123_init_string", "mpg123_set_string", "mpg123_add_string",
        "mpg123_add_substring", "mpg123_set_substring",
        "mpg123_grow_string", "mpg123_resize_string", "mpg123_copy_string",
        "mpg123_strlen", "mpg123_free_string", "check_bom",
        "convert_latin1", "convert_utf8", "convert_utf16bom",
        "INT123_id3_to_utf8", "store_id3_text") {
    using InitFn = void (*)(MpgStr*);
    using SetFn = int (*)(MpgStr*, const char*);
    using AddSubFn = int (*)(MpgStr*, const char*, size_t, size_t);
    using GrowFn = int (*)(MpgStr*, size_t);
    using CopyFn = int (*)(MpgStr*, MpgStr*);
    using StrlenFn = size_t (*)(MpgStr*, int);
    using FreeFn = void (*)(MpgStr*);
    using CheckBomFn = int (*)(const unsigned char**, size_t*);
    using ConvertFn = void (*)(void*, const unsigned char*, size_t, int);
    using Id3ToUtf8Fn = void (*)(void*, unsigned char, const unsigned char*,
                                 size_t, int);
    using StoreFn = void (*)(void*, const unsigned char*, size_t, int, int);
    InitFn oInit, rInit;
    SetFn oSet, rSet, oAdd, rAdd;
    AddSubFn oAddSub, rAddSub, oSetSub, rSetSub;
    GrowFn oGrow, rGrow, oResize, rResize;
    CopyFn oCopy, rCopy;
    StrlenFn oLen, rLen;
    FreeFn oFree, rFree;
    CheckBomFn oBom, rBom;
    ConvertFn oLat, rLat, oU8, rU8, oU16, rU16;
    Id3ToUtf8Fn oId3, rId3;
    StoreFn oStore, rStore;
    if (!c.pair("mpg123_init_string", oInit, rInit)) return;
    if (!c.pair("mpg123_set_string", oSet, rSet)) return;
    if (!c.pair("mpg123_add_string", oAdd, rAdd)) return;
    if (!c.pair("mpg123_add_substring", oAddSub, rAddSub)) return;
    if (!c.pair("mpg123_set_substring", oSetSub, rSetSub)) return;
    if (!c.pair("mpg123_grow_string", oGrow, rGrow)) return;
    if (!c.pair("mpg123_resize_string", oResize, rResize)) return;
    if (!c.pair("mpg123_copy_string", oCopy, rCopy)) return;
    if (!c.pair("mpg123_strlen", oLen, rLen)) return;
    if (!c.pair("mpg123_free_string", oFree, rFree)) return;
    if (!c.pair("check_bom", oBom, rBom)) return;
    if (!c.pair("convert_latin1", oLat, rLat)) return;
    if (!c.pair("convert_utf8", oU8, rU8)) return;
    if (!c.pair("convert_utf16bom", oU16, rU16)) return;
    if (!c.pair("INT123_id3_to_utf8", oId3, rId3)) return;
    if (!c.pair("store_id3_text", oStore, rStore)) return;

    MpgStr so, sr, to, tr;
    // Poison then init: init must zero all three fields.
    so.p = reinterpret_cast<char*>(uintptr_t(0x1234));
    so.size = 99;
    so.fill = 88;
    sr = so;
    oInit(&so);
    rInit(&sr);
    expectMpgStr(c, so, sr, "init_string");
    oInit(&to);
    rInit(&tr);

    std::string longStr(500, 'x');
    const char* stuffs[] = {"", "a", "hello", "\xc3\xa9\xe2\x82\xac",
                            longStr.c_str()};
    for (const char* s : stuffs) {
        c.expectEq(oSet(&so, s), rSet(&sr, s), "set_string ret");
        expectMpgStr(c, so, sr, "set_string");
        c.expectEq(oAdd(&so, s), rAdd(&sr, s), "add_string ret");
        expectMpgStr(c, so, sr, "add_string");
        c.expectEq(oLen(&so, 0), rLen(&sr, 0), "strlen plain");
        c.expectEq(oLen(&so, 1), rLen(&sr, 1), "strlen utf8");
    }
    const char* sub = "0123456789";
    for (size_t from : {size_t(0), size_t(1), size_t(9), size_t(10)})
        for (size_t cnt : {size_t(0), size_t(1), size_t(10 - from)}) {
            c.expectEq(oSetSub(&so, sub, from, cnt),
                       rSetSub(&sr, sub, from, cnt), "set_substring ret");
            expectMpgStr(c, so, sr, "set_substring");
            c.expectEq(oAddSub(&so, sub, from, cnt),
                       rAddSub(&sr, sub, from, cnt), "add_substring ret");
            expectMpgStr(c, so, sr, "add_substring");
        }
    for (size_t n : {size_t(0), size_t(1), size_t(10), size_t(1000),
                     size_t(3)}) {
        c.expectEq(oGrow(&so, n), rGrow(&sr, n), "grow_string ret");
        expectMpgStr(c, so, sr, "grow_string");
        c.expectEq(oResize(&so, n), rResize(&sr, n), "resize_string ret");
        expectMpgStr(c, so, sr, "resize_string");
    }
    // Copy: filled, empty (fill 0), null source, null target.
    oSet(&so, "copy me \xc3\xa9");
    rSet(&sr, "copy me \xc3\xa9");
    c.expectEq(oCopy(&so, &to), rCopy(&sr, &tr), "copy_string ret");
    expectMpgStr(c, to, tr, "copy_string");
    oSet(&so, "");
    rSet(&sr, "");
    c.expectEq(oCopy(&so, &to), rCopy(&sr, &tr), "copy_string empty ret");
    expectMpgStr(c, to, tr, "copy_string empty");
    c.expectEq(oCopy(nullptr, &to), rCopy(nullptr, &tr),
               "copy_string null from ret");
    expectMpgStr(c, to, tr, "copy_string null from");
    c.expectEq(oCopy(&so, nullptr), rCopy(&sr, nullptr),
               "copy_string null to ret");
    // strlen with embedded NULs / trailing zeros (crafted identically).
    oResize(&so, 8);
    rResize(&sr, 8);
    const char pat[8] = {'a', 0, 'b', 0, 0, '\xc3', '\xa9', 0};
    std::memcpy(so.p, pat, 8);
    std::memcpy(sr.p, pat, 8);
    so.fill = sr.fill = 8;
    c.expectEq(oLen(&so, 0), rLen(&sr, 0), "strlen embedded nul");
    c.expectEq(oLen(&so, 1), rLen(&sr, 1), "strlen embedded nul utf8");
    so.fill = sr.fill = 1;
    c.expectEq(oLen(&so, 0), rLen(&sr, 0), "strlen fill 1");
    so.fill = sr.fill = 0;
    c.expectEq(oLen(&so, 1), rLen(&sr, 1), "strlen fill 0");

    // Random mirrored string ops.
    for (int i = 0; i < 300; ++i) {
        char buf[40];
        int len = c.irand(0, 32);
        for (int j = 0; j < len; ++j)
            buf[j] = static_cast<char>(c.irand(1, 255));
        buf[len] = 0;
        switch (c.irand(0, 3)) {
        case 0:
            c.expectEq(oSet(&so, buf), rSet(&sr, buf), "rand set ret");
            break;
        case 1:
            c.expectEq(oAdd(&so, buf), rAdd(&sr, buf), "rand add ret");
            break;
        case 2: {
            size_t from = len ? c.irand(0, len) : 0;
            size_t cnt = c.irand(0, len - static_cast<int>(from));
            c.expectEq(oAddSub(&so, buf, from, cnt),
                       rAddSub(&sr, buf, from, cnt), "rand add_sub ret");
            break;
        }
        default:
            c.expectEq(oCopy(&so, &to), rCopy(&sr, &tr), "rand copy ret");
            expectMpgStr(c, to, tr, "rand copy");
            break;
        }
        expectMpgStr(c, so, sr, "rand string state");
        c.expectEq(oLen(&so, i & 1), rLen(&sr, i & 1), "rand strlen");
    }
    oFree(&so);
    rFree(&sr);
    oFree(&to);
    rFree(&tr);
    expectMpgStr(c, so, sr, "free_string");
    expectMpgStr(c, to, tr, "free_string copy target");
    oFree(&so); // double free of an init'ed string is a no-op path
    rFree(&sr);

    // --- ID3 text conversion ---
    auto cmpBom = [&](const std::vector<unsigned char>& data,
                      const char* what) {
        const unsigned char* po = data.data();
        const unsigned char* pr = data.data();
        size_t no = data.size(), nr = data.size();
        int ro = oBom(&po, &no);
        int rr = rBom(&pr, &nr);
        c.expectEq(ro, rr, what);
        c.expectEq(no, nr, what);
        c.expectEq(static_cast<long long>(po - data.data()),
                   static_cast<long long>(pr - data.data()), what);
    };
    cmpBom({}, "check_bom empty");
    cmpBom({0xff}, "check_bom 1 byte");
    cmpBom({0xff, 0xfe}, "check_bom LE");
    cmpBom({0xfe, 0xff}, "check_bom BE");
    cmpBom({0xff, 0xfe, 0xff, 0xfe, 'A', 0}, "check_bom double LE");
    cmpBom({0xfe, 0xff, 0xff, 0xfe, 'A', 0}, "check_bom mixed");
    cmpBom({'A', 'B', 'C'}, "check_bom none");
    for (int i = 0; i < 200; ++i) {
        std::vector<unsigned char> d(c.irand(0, 8));
        for (auto& b : d) b = static_cast<unsigned char>(c.irand(0, 255));
        if (d.size() >= 2 && (i & 1)) {
            d[0] = 0xff;
            d[1] = 0xfe;
        }
        cmpBom(d, "check_bom random");
    }

    auto cmpConvert = [&](ConvertFn o, ConvertFn r,
                          const std::vector<unsigned char>& data,
                          const char* what) {
        MpgStr a, b;
        o(&a, data.data(), data.size(), 0);
        r(&b, data.data(), data.size(), 0);
        expectMpgStr(c, a, b, what);
        freeMpgStr(a);
        freeMpgStr(b);
    };
    std::vector<unsigned char> allBytes(256);
    for (int i = 0; i < 256; ++i) allBytes[i] = static_cast<unsigned char>(i);
    cmpConvert(oLat, rLat, allBytes, "convert_latin1 all bytes");
    cmpConvert(oLat, rLat, {}, "convert_latin1 empty");
    cmpConvert(oU8, rU8, allBytes, "convert_utf8 all bytes");
    cmpConvert(oU8, rU8, {}, "convert_utf8 empty");
    // UTF-16: LE/BE BOM, no BOM, surrogate pair, lone surrogate, odd size.
    cmpConvert(oU16, rU16, {0xff, 0xfe, 'A', 0, 0xe9, 0x00, 0x3d, 0xd8,
                            0x00, 0xde},
               "convert_utf16 LE surrogate");
    cmpConvert(oU16, rU16, {0xfe, 0xff, 0, 'A', 0, 0xe9, 0xd8, 0x3d, 0xde,
                            0x00},
               "convert_utf16 BE surrogate");
    cmpConvert(oU16, rU16, {0, 'A', 0x4e, 0x2d}, "convert_utf16 no BOM");
    cmpConvert(oU16, rU16, {0xff, 0xfe, 0x3d, 0xd8, 'A', 0},
               "convert_utf16 lone surrogate");
    cmpConvert(oU16, rU16, {0xff, 0xfe, 'A'}, "convert_utf16 odd size");
    cmpConvert(oU16, rU16, {}, "convert_utf16 empty");
    for (int i = 0; i < 200; ++i) {
        std::vector<unsigned char> d(c.irand(0, 40));
        for (auto& b : d) b = static_cast<unsigned char>(c.irand(0, 255));
        cmpConvert(oLat, rLat, d, "convert_latin1 random");
        cmpConvert(oU8, rU8, d, "convert_utf8 random");
        cmpConvert(oU16, rU16, d, "convert_utf16 random");
    }

    auto cmpId3 = [&](unsigned char enc,
                      const std::vector<unsigned char>& data,
                      const char* what) {
        MpgStr a, b;
        oId3(&a, enc, data.data(), data.size(), 0);
        rId3(&b, enc, data.data(), data.size(), 0);
        expectMpgStr(c, a, b, what);
        freeMpgStr(a);
        freeMpgStr(b);
    };
    for (int enc : {0, 1, 2, 3, 4, 255}) {
        cmpId3(static_cast<unsigned char>(enc), {'h', 'i', 0xe9},
               "id3_to_utf8 enc");
        cmpId3(static_cast<unsigned char>(enc), {0, 0, 'h', 0, 'i', 0},
               "id3_to_utf8 leading zeros");
        cmpId3(static_cast<unsigned char>(enc), {}, "id3_to_utf8 empty");
        cmpId3(static_cast<unsigned char>(enc), {0xff, 0xfe, 'A', 0, 'B'},
               "id3_to_utf8 odd");
    }
    auto cmpStore = [&](const std::vector<unsigned char>& data, int plain,
                        const char* what) {
        MpgStr a, b;
        oStore(&a, data.data(), data.size(), 0, plain);
        rStore(&b, data.data(), data.size(), 0, plain);
        expectMpgStr(c, a, b, what);
        freeMpgStr(a);
        freeMpgStr(b);
    };
    for (int plain : {0, 1}) {
        cmpStore({}, plain, "store_id3_text empty");
        cmpStore({0}, plain, "store_id3_text enc only");
        cmpStore({0, 'h', 'i', 0xe9}, plain, "store_id3_text latin1");
        cmpStore({3, 'h', 'i'}, plain, "store_id3_text utf8");
        cmpStore({1, 0xff, 0xfe, 'A', 0}, plain, "store_id3_text utf16");
        cmpStore({9, 'x', 'y'}, plain, "store_id3_text bad enc");
        cmpStore(allBytes, plain, "store_id3_text all bytes");
    }
    for (int i = 0; i < 200; ++i) {
        std::vector<unsigned char> d(c.irand(0, 40));
        for (auto& b : d) b = static_cast<unsigned char>(c.irand(0, 255));
        cmpId3(static_cast<unsigned char>(c.irand(0, 5)), d,
               "id3_to_utf8 random");
        cmpStore(d, i & 1, "store_id3_text random");
    }
}

// ---------------------------------------------------------------- OpenAL

DT_TEST(library, openal_fmt_math,
        "BytesFromDevFmt", "ChannelsFromDevFmt", "DevFmtTypeString",
        "DevFmtChannelsString", "ChannelsFromUserFmt", "ChannelsFromFmt",
        "BytesFromFmt", "BytesFromUserFmt", "lpCoeffCalc",
        "CalcHrtfDelta", "alIsBufferFormatSupportedSOFT") {
    using FmtFn = int (*)(int);
    using FmtStrFn = const char* (*)(int);
    using LpFn = float (*)(float, float);
    using HrtfFn = float (*)(const float*, const float*, float, float);
    FmtFn oBytesDev, rBytesDev, oChanDev, rChanDev, oChanUser, rChanUser,
        oChanFmt, rChanFmt, oBytesFmt, rBytesFmt, oBytesUser, rBytesUser,
        oSupported, rSupported;
    FmtStrFn oTypeStr, rTypeStr, oChanStr, rChanStr;
    LpFn oLp, rLp;
    HrtfFn oHrtf, rHrtf;
    if (!c.pair("BytesFromDevFmt", oBytesDev, rBytesDev)) return;
    if (!c.pair("ChannelsFromDevFmt", oChanDev, rChanDev)) return;
    if (!c.pair("DevFmtTypeString", oTypeStr, rTypeStr)) return;
    if (!c.pair("DevFmtChannelsString", oChanStr, rChanStr)) return;
    if (!c.pair("ChannelsFromUserFmt", oChanUser, rChanUser)) return;
    if (!c.pair("ChannelsFromFmt", oChanFmt, rChanFmt)) return;
    if (!c.pair("BytesFromFmt", oBytesFmt, rBytesFmt)) return;
    if (!c.pair("BytesFromUserFmt", oBytesUser, rBytesUser)) return;
    if (!c.pair("lpCoeffCalc", oLp, rLp)) return;
    if (!c.pair("CalcHrtfDelta", oHrtf, rHrtf)) return;
    if (!c.pair("alIsBufferFormatSupportedSOFT", oSupported, rSupported))
        return;

    auto sweepFmt = [&](int v) {
        c.expectEq(oBytesDev(v), rBytesDev(v), "BytesFromDevFmt");
        c.expectEq(oChanDev(v), rChanDev(v), "ChannelsFromDevFmt");
        expectStr(c, oTypeStr(v), rTypeStr(v), "DevFmtTypeString");
        expectStr(c, oChanStr(v), rChanStr(v), "DevFmtChannelsString");
        c.expectEq(oChanUser(v), rChanUser(v), "ChannelsFromUserFmt");
        c.expectEq(oChanFmt(v), rChanFmt(v), "ChannelsFromFmt");
        c.expectEq(oBytesFmt(v), rBytesFmt(v), "BytesFromFmt");
        c.expectEq(oBytesUser(v), rBytesUser(v), "BytesFromUserFmt");
        c.expectEq(oSupported(v), rSupported(v),
                   "alIsBufferFormatSupportedSOFT");
    };
    for (int v = 0x13f0; v <= 0x1510; ++v) sweepFmt(v);
    for (int v : {0, -1, 1, 0x1100, 0x1103, 0x1104, 0x1204, 0x1212,
                  0x1213, 0x10004, 0x10005, 0x10010, 0x10011, 0x7fffffff})
        sweepFmt(v);
    // DevFmtX51Side == INT_MIN: switch-based channel helpers only
    // (the subtraction-based ones would be signed-overflow UB).
    c.expectEq(oChanDev(INT_MIN), rChanDev(INT_MIN),
               "ChannelsFromDevFmt X51Side");
    expectStr(c, oChanStr(INT_MIN), rChanStr(INT_MIN),
              "DevFmtChannelsString X51Side");
    for (int i = 0; i < 500; ++i) sweepFmt(c.irand(-100, 0x20000));

    const float gains[] = {-1.f, 0.f, 0.001f, 0.01f, 0.5f, 0.89f,
                           0.9999f, 0.99999f, 1.f, 2.f, 100.f};
    for (float g : gains)
        for (float hf : gains)
            c.expectF32(oLp(g, hf), rLp(g, hf), "lpCoeffCalc edge");
    c.expectF32(oLp(NAN, 0.5f), rLp(NAN, 0.5f), "lpCoeffCalc NaN gain");
    c.expectF32(oLp(0.5f, NAN), rLp(0.5f, NAN), "lpCoeffCalc NaN gainHF");
    c.expectF32(oLp(INFINITY, 0.5f), rLp(INFINITY, 0.5f),
                "lpCoeffCalc inf gain");
    for (int i = 0; i < 2000; ++i) {
        float g = c.frand(-2.f, 2.f), hf = c.frand(-2.f, 2.f);
        c.expectF32(oLp(g, hf), rLp(g, hf), "lpCoeffCalc random");
    }

    const float zeroDir[3] = {0, 0, 0};
    const float xDir[3] = {1, 0, 0};
    const float yDir[3] = {0, 1, 0};
    const float negDir[3] = {-1, 0, 0};
    for (float og : {0.f, 1e-5f, 1e-4f, 0.5f, 1.f, 10.f, -1.f})
        for (float ng : {0.f, 1e-5f, 1e-4f, 0.5f, 1.f, 10.f, -1.f}) {
            c.expectF32(oHrtf(xDir, xDir, og, ng),
                        rHrtf(xDir, xDir, og, ng), "CalcHrtfDelta same dir");
            c.expectF32(oHrtf(xDir, yDir, og, ng),
                        rHrtf(xDir, yDir, og, ng), "CalcHrtfDelta 90deg");
            c.expectF32(oHrtf(xDir, negDir, og, ng),
                        rHrtf(xDir, negDir, og, ng), "CalcHrtfDelta 180deg");
            c.expectF32(oHrtf(zeroDir, zeroDir, og, ng),
                        rHrtf(zeroDir, zeroDir, og, ng),
                        "CalcHrtfDelta zero dir");
        }
    for (int i = 0; i < 2000; ++i) {
        float a[3] = {c.frand(-1.f, 1.f), c.frand(-1.f, 1.f),
                      c.frand(-1.f, 1.f)};
        float b[3] = {c.frand(-1.f, 1.f), c.frand(-1.f, 1.f),
                      c.frand(-1.f, 1.f)};
        float og = c.frand(-1.f, 2.f), ng = c.frand(-1.f, 2.f);
        c.expectF32(oHrtf(a, b, og, ng), rHrtf(a, b, og, ng),
                    "CalcHrtfDelta random");
    }
}

DT_TEST(library, openal_ima_resample,
        "DecodeIMA4Block", "EncodeIMA4Block", "Resample_copy32_C",
        "Resample_point32_C", "Resample_lerp32_C", "Resample_cubic32_C") {
    using DecodeFn = void (*)(int16_t*, const uint8_t*, int);
    using EncodeFn = void (*)(uint8_t*, const int16_t*, int*, int*, int);
    using ResampleFn = void (*)(const float*, uint32_t, uint32_t, float*,
                                uint32_t);
    DecodeFn oDec, rDec;
    EncodeFn oEnc, rEnc;
    ResampleFn oCopy, rCopy, oPoint, rPoint, oLerp, rLerp, oCubic, rCubic;
    if (!c.pair("DecodeIMA4Block", oDec, rDec)) return;
    if (!c.pair("EncodeIMA4Block", oEnc, rEnc)) return;
    if (!c.pair("Resample_copy32_C", oCopy, rCopy)) return;
    if (!c.pair("Resample_point32_C", oPoint, rPoint)) return;
    if (!c.pair("Resample_lerp32_C", oLerp, rLerp)) return;
    if (!c.pair("Resample_cubic32_C", oCubic, rCubic)) return;

    for (int chans : {0, -1, 1, 2, 4, 8}) {
        for (int iter = 0; iter < 60; ++iter) {
            int nCh = chans < 1 ? 1 : chans;
            std::vector<uint8_t> src(nCh * 36);
            for (auto& b : src) b = static_cast<uint8_t>(c.irand(0, 255));
            if (iter == 0)
                for (auto& b : src) b = 0xff; // pred -1, index clamp
            if (iter == 1)
                for (auto& b : src) b = 0;
            std::vector<int16_t> dstO(65 * nCh, 0x1234), dstR = dstO;
            oDec(dstO.data(), src.data(), chans);
            rDec(dstR.data(), src.data(), chans);
            c.expectMem(dstO.data(), dstR.data(),
                        dstO.size() * sizeof(int16_t), "DecodeIMA4Block");
        }
    }
    for (int chans : {0, -1, 1, 2, 4, 8}) {
        for (int iter = 0; iter < 60; ++iter) {
            int nCh = chans < 1 ? 1 : chans;
            std::vector<int16_t> src(65 * nCh);
            for (auto& s : src)
                s = static_cast<int16_t>(c.irand(-32768, 32767));
            if (iter == 0)
                for (auto& s : src) s = 32767;
            if (iter == 1)
                for (auto& s : src) s = -32768;
            std::vector<uint8_t> dstO(nCh * 36, 0xa5), dstR = dstO;
            std::vector<int> predO(nCh), predR, idxO(nCh), idxR;
            for (int i = 0; i < nCh; ++i) {
                predO[i] = c.irand(-32768, 32767);
                // Orig EncodeIMA4Block indexes step[89] unchecked
                // (0x3161d0): initial index domain is 0..88 only.
                idxO[i] = c.irand(0, 88);
            }
            predR = predO;
            idxR = idxO;
            oEnc(dstO.data(), src.data(), predO.data(), idxO.data(), chans);
            rEnc(dstR.data(), src.data(), predR.data(), idxR.data(), chans);
            c.expectMem(dstO.data(), dstR.data(), dstO.size(),
                        "EncodeIMA4Block dst");
            c.expectMem(predO.data(), predR.data(), nCh * sizeof(int),
                        "EncodeIMA4Block predictor");
            c.expectMem(idxO.data(), idxR.data(), nCh * sizeof(int),
                        "EncodeIMA4Block index");
        }
    }

    // Resamplers write samples+1 floats; cubic also reads in[-1].
    static float inBuf[512];
    for (int iter = 0; iter < 400; ++iter) {
        for (float& v : inBuf) v = c.frand(-10.f, 10.f);
        if (iter == 0)
            for (float& v : inBuf) v = 0.f;
        uint32_t samples = static_cast<uint32_t>(c.irand(0, 64));
        uint32_t frac = static_cast<uint32_t>(c.irand(0, 0x3fff));
        uint32_t inc = static_cast<uint32_t>(
            iter % 5 == 0 ? 0 : c.irand(0, 0x10000));
        const float* in = inBuf + 2;
        auto cmpResample = [&](ResampleFn o, ResampleFn r, uint32_t useInc,
                               const char* what) {
            float outO[80], outR[80];
            for (int i = 0; i < 80; ++i) outO[i] = outR[i] = 999.f;
            o(in, frac, useInc, outO, samples);
            r(in, frac, useInc, outR, samples);
            c.expectMem(outO, outR, sizeof outO, what);
        };
        cmpResample(oPoint, rPoint, inc, "Resample_point32_C");
        cmpResample(oLerp, rLerp, inc, "Resample_lerp32_C");
        cmpResample(oCubic, rCubic, inc, "Resample_cubic32_C");
        // copy32 aborts unless increment == FRACTIONONE (0x4000).
        cmpResample(oCopy, rCopy, 0x4000u, "Resample_copy32_C");
    }
}

DT_TEST(library, openal_bs2b_effect_params,
        "bs2b_set_level", "bs2b_get_level", "bs2b_set_srate",
        "bs2b_get_srate", "bs2b_clear", "bs2b_cross_feed",
        "reverb_SetParamf", "reverb_GetParamf", "reverb_SetParami",
        "reverb_GetParami", "echo_SetParamf", "echo_GetParamf",
        "echo_SetParami", "echo_GetParami", "alEffect_null_SetParamf",
        "alEffect_null_GetParamf") {
    using Bs2bSetFn = void (*)(void*, uint32_t);
    using Bs2bGetFn = uint32_t (*)(void*);
    using Bs2bClearFn = void (*)(void*);
    using Bs2bFeedFn = void (*)(void*, float*);
    using SetParamfFn = void (*)(void*, void*, int, float);
    using GetParamfFn = void (*)(void*, void*, int, float*);
    using SetParamiFn = void (*)(void*, void*, int, int);
    using GetParamiFn = void (*)(void*, void*, int, int*);
    Bs2bSetFn oSetLvl, rSetLvl, oSetRate, rSetRate;
    Bs2bGetFn oGetLvl, rGetLvl, oGetRate, rGetRate;
    Bs2bClearFn oClear, rClear;
    Bs2bFeedFn oFeed, rFeed;
    SetParamfFn oRevSetF, rRevSetF, oEchoSetF, rEchoSetF, oNullSetF,
        rNullSetF;
    GetParamfFn oRevGetF, rRevGetF, oEchoGetF, rEchoGetF, oNullGetF,
        rNullGetF;
    SetParamiFn oRevSetI, rRevSetI, oEchoSetI, rEchoSetI;
    GetParamiFn oRevGetI, rRevGetI, oEchoGetI, rEchoGetI;
    if (!c.pair("bs2b_set_level", oSetLvl, rSetLvl)) return;
    if (!c.pair("bs2b_get_level", oGetLvl, rGetLvl)) return;
    if (!c.pair("bs2b_set_srate", oSetRate, rSetRate)) return;
    if (!c.pair("bs2b_get_srate", oGetRate, rGetRate)) return;
    if (!c.pair("bs2b_clear", oClear, rClear)) return;
    if (!c.pair("bs2b_cross_feed", oFeed, rFeed)) return;
    if (!c.pair("reverb_SetParamf", oRevSetF, rRevSetF)) return;
    if (!c.pair("reverb_GetParamf", oRevGetF, rRevGetF)) return;
    if (!c.pair("reverb_SetParami", oRevSetI, rRevSetI)) return;
    if (!c.pair("reverb_GetParami", oRevGetI, rRevGetI)) return;
    if (!c.pair("echo_SetParamf", oEchoSetF, rEchoSetF)) return;
    if (!c.pair("echo_GetParamf", oEchoGetF, rEchoGetF)) return;
    if (!c.pair("echo_SetParami", oEchoSetI, rEchoSetI)) return;
    if (!c.pair("echo_GetParami", oEchoGetI, rEchoGetI)) return;
    if (!c.pair("alEffect_null_SetParamf", oNullSetF, rNullSetF)) return;
    if (!c.pair("alEffect_null_GetParamf", oNullGetF, rNullGetF)) return;

    // --- bs2b mirrored op sequence over a 0x68 state buffer ---
    unsigned char bsO[0x68] = {}, bsR[0x68] = {};
    auto cmpBs = [&](const char* what) {
        // Fieldwise: coeffs/state are doubles (float-lane expectMem
        // would reject 1-ULP double diffs), gain is float at +0x30.
        double dO[11], dR[11];
        const size_t offs[11] = {0x08, 0x10, 0x18, 0x20, 0x28, 0x38,
                                 0x40, 0x48, 0x50, 0x58, 0x60};
        for (int i = 0; i < 11; ++i) {
            std::memcpy(&dO[i], bsO + offs[i], 8);
            std::memcpy(&dR[i], bsR + offs[i], 8);
        }
        expectMemDouble(c, dO, dR, 11, what);
        float gO, gR;
        std::memcpy(&gO, bsO + 0x30, 4);
        std::memcpy(&gR, bsR + 0x30, 4);
        c.expectF32(gO, gR, "bs2b gain");
        c.expectEq(oGetLvl(bsO), rGetLvl(bsR), "bs2b_get_level");
        c.expectEq(oGetRate(bsO), rGetRate(bsR), "bs2b_get_srate");
    };
    cmpBs("bs2b zero state");
    for (uint32_t rate : {0u, 1999u, 2000u, 8000u, 44100u, 48000u,
                          191744u, 191745u, 191746u, 1000000u, 44100u}) {
        oSetRate(bsO, rate);
        rSetRate(bsR, rate);
        cmpBs("bs2b_set_srate");
    }
    for (uint32_t lvl : {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 100u, 0xffffffffu,
                         1u}) {
        oSetLvl(bsO, lvl);
        rSetLvl(bsR, lvl);
        cmpBs("bs2b_set_level");
    }
    for (int i = 0; i < 200; ++i) {
        float sO[2] = {c.frand(-1.f, 1.f), c.frand(-1.f, 1.f)};
        float sR[2] = {sO[0], sO[1]};
        oFeed(bsO, sO);
        rFeed(bsR, sR);
        c.expectMem(sO, sR, sizeof sO, "bs2b_cross_feed sample");
        if (i % 50 == 49) cmpBs("bs2b_cross_feed state");
    }
    oClear(bsO);
    rClear(bsR);
    cmpBs("bs2b_clear");
    for (int i = 0; i < 20; ++i) {
        float sO[2] = {c.frand(-1.f, 1.f), c.frand(-1.f, 1.f)};
        float sR[2] = {sO[0], sO[1]};
        oFeed(bsO, sO);
        rFeed(bsR, sR);
        c.expectMem(sO, sR, sizeof sO, "bs2b_cross_feed after clear");
    }
    cmpBs("bs2b final state");

    // --- effect param setters/getters on a zeroed ALeffect (0xe0)
    //     with a fake zeroed ALCcontext (LastError at +0x60) ---
    unsigned char effO[0xe0] = {}, effR[0xe0] = {};
    unsigned char ctxO[0xb8] = {}, ctxR[0xb8] = {};
    auto resetErr = [&]() {
        writeI32(ctxO, 0x60, 0);
        writeI32(ctxR, 0x60, 0);
    };
    auto cmpEff = [&](const char* what) {
        c.expectMem(effO, effR, sizeof effO, what);
        c.expectEq(readI32(ctxO, 0x60), readI32(ctxR, 0x60),
                   "effect LastError");
        // Resync after a divergence: the buffers are stateful, so one
        // differing write would otherwise fail every later compare
        // (cascade) and hide how many ops actually diverge.
        if (std::memcmp(effO, effR, sizeof effO) != 0)
            std::memcpy(effR, effO, sizeof effO);
        if (std::memcmp(ctxO, ctxR, sizeof ctxO) != 0)
            std::memcpy(ctxR, ctxO, sizeof ctxO);
    };
    char effWhat[128];
    auto setF = [&](SetParamfFn o, SetParamfFn r, int param, float v,
                    const char* what) {
        resetErr();
        o(effO, ctxO, param, v);
        r(effR, ctxR, param, v);
        std::snprintf(effWhat, sizeof effWhat, "%s param=%d v=%g",
                      what, param, double(v));
        cmpEff(effWhat);
    };
    auto getF = [&](GetParamfFn o, GetParamfFn r, int param,
                    const char* what) {
        resetErr();
        float vo = 12345.f, vr = 12345.f;
        o(effO, ctxO, param, &vo);
        r(effR, ctxR, param, &vr);
        std::snprintf(effWhat, sizeof effWhat, "%s param=%d", what,
                      param);
        c.expectF32(vo, vr, effWhat);
        cmpEff(effWhat);
    };
    auto setI = [&](SetParamiFn o, SetParamiFn r, int param, int v,
                    const char* what) {
        resetErr();
        o(effO, ctxO, param, v);
        r(effR, ctxR, param, v);
        std::snprintf(effWhat, sizeof effWhat, "%s param=%d v=%d",
                      what, param, v);
        cmpEff(effWhat);
    };
    auto getI = [&](GetParamiFn o, GetParamiFn r, int param,
                    const char* what) {
        resetErr();
        int vo = 12345, vr = 12345;
        o(effO, ctxO, param, &vo);
        r(effR, ctxR, param, &vr);
        std::snprintf(effWhat, sizeof effWhat, "%s param=%d", what,
                      param);
        c.expectEq(vo, vr, effWhat);
        cmpEff(effWhat);
    };
    // Reverb float params 1..12, echo 1..5; sweep valid, boundary,
    // out-of-range (error path), NaN (range check passes) and junk ids.
    for (int param = -1; param <= 14; ++param) {
        for (float v : {-1.f, 0.f, 0.1f, 0.5f, 1.f, 3.16f, 20.f}) {
            setF(oRevSetF, rRevSetF, param, v, "reverb_SetParamf");
            setF(oEchoSetF, rEchoSetF, param, v, "echo_SetParamf");
            setF(oNullSetF, rNullSetF, param, v, "null_SetParamf");
        }
        setF(oRevSetF, rRevSetF, param, NAN, "reverb_SetParamf NaN");
        getF(oRevGetF, rRevGetF, param, "reverb_GetParamf");
        getF(oEchoGetF, rEchoGetF, param, "echo_GetParamf");
        getF(oNullGetF, rNullGetF, param, "null_GetParamf");
        for (int v : {-1, 0, 1, 2}) {
            setI(oRevSetI, rRevSetI, param, v, "reverb_SetParami");
            setI(oEchoSetI, rEchoSetI, param, v, "echo_SetParami");
        }
        getI(oRevGetI, rRevGetI, param, "reverb_GetParami");
        getI(oEchoGetI, rEchoGetI, param, "echo_GetParami");
    }
    for (int i = 0; i < 500; ++i) {
        int param = c.irand(-2, 16);
        float v = c.frand(-2.f, 22.f);
        setF(oRevSetF, rRevSetF, param, v, "reverb_SetParamf random");
        setF(oEchoSetF, rEchoSetF, param, v, "echo_SetParamf random");
        getF(oRevGetF, rRevGetF, param, "reverb_GetParamf random");
        getF(oEchoGetF, rEchoGetF, param, "echo_GetParamf random");
    }
}

DT_TEST(library, openal_enum_nocontext,
        "alGetEnumValue", "alGetProcAddress", "alGetError",
        "alIsExtensionPresent") {
    using EnumFn = int (*)(const char*);
    using ProcFn = void* (*)(const char*);
    using ErrorFn = int (*)();
    EnumFn oEnum, rEnum, oExt, rExt;
    ProcFn oProc, rProc;
    ErrorFn oErr, rErr;
    if (!c.pair("alGetEnumValue", oEnum, rEnum)) return;
    if (!c.pair("alGetProcAddress", oProc, rProc)) return;
    if (!c.pair("alGetError", oErr, rErr)) return;
    if (!c.pair("alIsExtensionPresent", oExt, rExt)) return;

    const char* names[] = {nullptr, "", "AL_GAIN", "AL_POSITION",
                           "AL_VELOCITY", "AL_ORIENTATION", "AL_BUFFER",
                           "AL_SOURCE_STATE", "AL_INVALID_ENUM",
                           "AL_INVALID_OPERATION", "AL_NO_ERROR",
                           "ALC_FREQUENCY", "ALC_DEVICE_SPECIFIER",
                           "AL_FORMAT_MONO16", "AL_FORMAT_STEREO16",
                           "al_gain", "AL_GAIN ", " AL_GAIN", "junk",
                           "AL_EFFECT_REVERB", "AL_FILTER_LOWPASS"};
    for (const char* n : names) {
        c.expectEq(oEnum(n), rEnum(n), "alGetEnumValue");
        // Proc addresses differ by construction (own code / rev index
        // placeholder); only null-ness is comparable.
        c.check((oProc(n) == nullptr) == (rProc(n) == nullptr),
                "alGetProcAddress nullness");
        c.expectEq(oExt(n), rExt(n), "alIsExtensionPresent");
    }
    const char* procs[] = {"alGenSources", "alDeleteSources",
                           "alSourcePlay", "alcOpenDevice",
                           "alcCreateContext", "alGetEnumValue",
                           "alGenEffects", "alAuxiliaryEffectSloti"};
    for (const char* n : procs)
        c.check((oProc(n) == nullptr) == (rProc(n) == nullptr),
                "alGetProcAddress known nullness");
    for (int i = 0; i < 300; ++i) {
        char buf[24];
        int len = c.irand(0, 20);
        for (int j = 0; j < len; ++j)
            buf[j] = static_cast<char>(
                c.irand(0, 1) ? 'A' + c.irand(0, 25) : '_');
        buf[len] = 0;
        c.expectEq(oEnum(buf), rEnum(buf), "alGetEnumValue random");
        c.check((oProc(buf) == nullptr) == (rProc(buf) == nullptr),
                "alGetProcAddress random nullness");
        c.expectEq(oExt(buf), rExt(buf), "alIsExtensionPresent random");
    }
    // No context is ever created in this process: both sides take the
    // no-context error path. Called twice (error state is consumed).
    c.expectEq(oErr(), rErr(), "alGetError no context");
    c.expectEq(oErr(), rErr(), "alGetError no context again");
}

// ------------------------------------------------------------- OSWrapper

DT_TEST(library, oswrapper_string_getters,
        "_Z21OS_ConvertUTF16toUTF8PtPhi", "_Z17OS_PointerGetTypei",
        "_Z19OS_PointerGetNumberv", "_Z16OS_SystemVersionv",
        "_Z13OS_SystemChipv", "_Z13OS_SystemFormv",
        "_Z15OS_SystemDevicev", "_Z23OS_LanguageDeviceRegionv",
        "_Z17OS_ScreenGetWidthv", "_Z18OS_ScreenGetHeightv") {
    using ConvertFn = int (*)(uint16_t*, unsigned char*, int);
    using GetterFn = int (*)();
    using PointerTypeFn = int (*)(int);
    ConvertFn oConv, rConv;
    PointerTypeFn oPtrType, rPtrType;
    GetterFn oPtrNum, rPtrNum, oVer, rVer, oChip, rChip, oForm, rForm,
        oDev, rDev, oRegion, rRegion, oWidth, rWidth, oHeight, rHeight;
    if (!c.pair("_Z21OS_ConvertUTF16toUTF8PtPhi", oConv, rConv)) return;
    if (!c.pair("_Z17OS_PointerGetTypei", oPtrType, rPtrType)) return;
    if (!c.pair("_Z19OS_PointerGetNumberv", oPtrNum, rPtrNum)) return;
    if (!c.pair("_Z16OS_SystemVersionv", oVer, rVer)) return;
    if (!c.pair("_Z13OS_SystemChipv", oChip, rChip)) return;
    if (!c.pair("_Z13OS_SystemFormv", oForm, rForm)) return;
    if (!c.pair("_Z15OS_SystemDevicev", oDev, rDev)) return;
    if (!c.pair("_Z23OS_LanguageDeviceRegionv", oRegion, rRegion)) return;
    if (!c.pair("_Z17OS_ScreenGetWidthv", oWidth, rWidth)) return;
    if (!c.pair("_Z18OS_ScreenGetHeightv", oHeight, rHeight)) return;

    auto cmpConvert = [&](std::vector<uint16_t> src, int maxLen,
                          const char* what) {
        unsigned char dstO[128], dstR[128];
        std::memset(dstO, 0xa5, sizeof dstO);
        std::memset(dstR, 0xa5, sizeof dstR);
        int ro = oConv(src.empty() ? nullptr : src.data(), dstO, maxLen);
        int rr = rConv(src.empty() ? nullptr : src.data(), dstR, maxLen);
        c.expectEq(ro, rr, what);
        c.expectMem(dstO, dstR, sizeof dstO, what);
    };
    // Null src (empty vector passes nullptr), empty, ascii, latin-1,
    // BMP, surrogate pair (CESU-8 quirk), lone surrogates.
    const std::vector<std::vector<uint16_t>> srcs = {
        {},
        {0},
        {'h', 'i', 0},
        {0xe9, 0xff, 0x100, 0x7ff, 0x800, 0xffff, 0},
        {0xd83d, 0xde00, 0},
        {0xd800, 0},
        {0xdc00, 'A', 0},
        {'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 0},
    };
    for (const auto& s : srcs)
        for (int maxLen : {-2, -1, 0, 1, 2, 3, 4, 5, 8, 16, 64})
            cmpConvert(s, maxLen, "OS_ConvertUTF16toUTF8 edge");
    for (int i = 0; i < 500; ++i) {
        int len = c.irand(0, 24);
        std::vector<uint16_t> s;
        for (int j = 0; j < len; ++j)
            s.push_back(static_cast<uint16_t>(c.irand(1, 0xffff)));
        s.push_back(0);
        cmpConvert(s, c.irand(-2, 80), "OS_ConvertUTF16toUTF8 random");
    }

    for (int i = -3; i <= 5; ++i)
        c.expectEq(oPtrType(i), rPtrType(i), "OS_PointerGetType");
    for (int i = 0; i < 100; ++i) {
        int v = c.irand(-1000000, 1000000);
        c.expectEq(oPtrType(v), rPtrType(v), "OS_PointerGetType random");
    }
    // Pure getters. Chip/form/device/region/screen read globals whose
    // defaults both sides start from in this process (no game init
    // runs here); a mismatch would flag differing default state.
    c.expectEq(oPtrNum(), rPtrNum(), "OS_PointerGetNumber");
    c.expectEq(oVer(), rVer(), "OS_SystemVersion");
    c.expectEq(oChip(), rChip(), "OS_SystemChip default");
    c.expectEq(oForm(), rForm(), "OS_SystemForm default");
    c.expectEq(oDev(), rDev(), "OS_SystemDevice default");
    c.expectEq(oRegion(), rRegion(), "OS_LanguageDeviceRegion default");
    c.expectEq(oWidth(), rWidth(), "OS_ScreenGetWidth default");
    c.expectEq(oHeight(), rHeight(), "OS_ScreenGetHeight default");
}

DT_TEST(library, oswrapper_zip_missing,
        "_Z14ZIP_FileCreatePKc", "_Z11ZIP_FileSetPKc",
        "_Z7NvFOpenPKcS0_bb") {
    using ZipCreateFn = void* (*)(const char*);
    using ZipSetFn = bool (*)(const char*);
    using NvFOpenFn = void* (*)(const char*, const char*, bool, bool);
    ZipCreateFn oCreate, rCreate;
    ZipSetFn oSet, rSet;
    NvFOpenFn oNvOpen, rNvOpen;
    if (!c.pair("_Z14ZIP_FileCreatePKc", oCreate, rCreate)) return;
    if (!c.pair("_Z11ZIP_FileSetPKc", oSet, rSet)) return;
    if (!c.pair("_Z7NvFOpenPKcS0_bb", oNvOpen, rNvOpen)) return;

    // State init, equal on both sides: without NvAPKInit the asset
    // manager is null and orig NvFOpen (0x31bd00) calls
    // AAssetManager_open(nullptr, ...) unchecked -> crash before any
    // missing-file logic runs. Opening a "/data/app/..." path sets
    // the ReadApkAsZip static on both sides, skipping the asset
    // branch so the plain fopen missing-file path is what is tested.
    c.check(oNvOpen(nullptr, "/data/app/dt_no_such_9f3", false,
                    true) == nullptr,
            "NvFOpen /data/app missing orig");
    c.check(rNvOpen(nullptr, "/data/app/dt_no_such_9f3", false,
                    true) == nullptr,
            "NvFOpen /data/app missing rev");

    // Missing-file path only: no archive is opened or registered.
    // (If a file unexpectedly existed, the created object would leak
    // in this forked child; only null-ness is compared.)
    const char* names[] = {"dt_no_such_9f3.zip", "dt_no_such_9f3.apk",
                           "dt_no_such_9f3.obb", "dt_no_such_9f3",
                           "a/b/dt_no_such_9f3.zip"};
    for (const char* n : names) {
        void* zo = oCreate(n);
        void* zr = rCreate(n);
        c.check((zo == nullptr) == (zr == nullptr),
                "ZIP_FileCreate missing nullness");
        bool so = oSet(n);
        bool sr = rSet(n);
        c.expectEq(so, sr, "ZIP_FileSet missing");
    }
}
