// Differential A/B: AUDIO UTIL murni (tanpa OpenAL/device/file).
// CAEAudioUtility (log10/dB, konversi bytes<->ms per sample-rate/
// channels, piecewise-linear kurva volume/pan, random, script-slot
// bank/sound), CAEDataStream/CAEBankLoader ctor/dtor + GetBankLookup
// (parsing helper, struct fabrikasi), CAEStreamTransformer XOR,
// CAEAudioEnvironment sound math (attenuation/directional/doppler).
// Adapter ABI struct lokal; header source tidak di-include.
// Sengaja TIDAK diuji di sini: fungsi yang menyentuh file/OS
// (DataStream FillBuffer/Seek/Close/Initialise, BankLoader
// Load*/Initialise), FindVehicleOfPlayer/GetCurrentTimeInMilliseconds
// (state game/jam), GetPositionRelativeToCamera/
// GetReverbEnvironmentAndDepth (global kamera/zona), dan event
// script-slot 1800..1999 (membaca tabel global gScriptBanksLookup
// yang isinya bisa beda antar lib).
#include "../framework.h"

#include <climits>
#include <cstdlib>

namespace {

// ---- adapter ABI (layout dari header source, TERAMATI) ----
struct Vec { float x, y, z; };

// CAEDataStream, size 0x38.
struct DataStream {
    void* header;       // 0x00
    void* file;         // 0x08 (tidak disentuh ctor)
    char* fileName;     // 0x10
    bool initialised;   // 0x18
    uint8_t pad19[3];
    uint32_t cur;       // 0x1C
    uint32_t start;     // 0x20
    uint32_t size;      // 0x24
    int32_t id;         // 0x28
    bool encrypted;     // 0x2C
    uint8_t pad2D[3];
    long cRefs;         // 0x30
};
static_assert(sizeof(DataStream) == 0x38, "DataStream size");

// CAEBankLoader, size 0x28 (+ tail padding).
struct BankLoader {
    void* bankSlotData;   // 0x00
    void* bankLookupData; // 0x08
    void* sfxPakData;     // 0x10
    int16_t bankSlotCount;   // 0x18
    int16_t bankCount;       // 0x1A
    int16_t sfxPakCount;     // 0x1C
    int16_t lastSlotLoaded;  // 0x1E
    uint8_t initialised;     // 0x20
    uint8_t pad21[7];
};
static_assert(sizeof(BankLoader) == 0x28, "BankLoader size");

// tBankLookup, size 0xC.
struct BankLookup {
    uint8_t packFile;
    uint8_t pad[3];
    uint32_t fileOffset;
    uint32_t numBytes;
};
static_assert(sizeof(BankLookup) == 0xC, "BankLookup size");

using AudioLog10Fn = float (*)(float);
using ConvertFn = int32_t (*)(uint32_t, uint32_t, uint16_t);
using PiecewiseFn = float (*)(float, int16_t, float (*)[2]);
using BankSoundFn = uint8_t (*)(int32_t*, int32_t*, int32_t*, int32_t);
using RandIntFn = int32_t (*)(int32_t, int32_t);
using RandFloatFn = float (*)(float, float);
using ResolveProbFn = uint8_t (*)(float);
using VoidFn = void (*)();
using DataStreamCtorFn = void (*)(void*, int, char*, int, int, bool);
using ThisFn = void (*)(void*);
using GetBankLookupFn = void* (*)(void*, uint16_t);
using TransformFn = void (*)(void*, void*, unsigned long, unsigned long);
using DistanceAttFn = float (*)(float);
using DirectionalFn = float (*)(const Vec*);
using DopplerFn = float (*)(float, float, uint32_t, uint32_t, float);

float nanF() { return std::nanf(""); }
float infF() { return INFINITY; }

} // namespace

DT_TEST(audio, audio_utility_log_convert,
        "_ZN15CAEAudioUtility10AudioLog10Ef",
        "_ZN15CAEAudioUtility20ConvertFromBytesToMSEjjt",
        "_ZN15CAEAudioUtility20ConvertFromMSToBytesEjjt") {
    AudioLog10Fn oLog, rLog;
    ConvertFn oB2M, rB2M, oM2B, rM2B;
    if (!c.pair("_ZN15CAEAudioUtility10AudioLog10Ef", oLog, rLog)) return;
    if (!c.pair("_ZN15CAEAudioUtility20ConvertFromBytesToMSEjjt", oB2M, rB2M)) return;
    if (!c.pair("_ZN15CAEAudioUtility20ConvertFromMSToBytesEjjt", oM2B, rM2B)) return;

    const float logCases[] = {-infF(), -100.f, -1.f, -0.f, 0.f, 1e-30f,
                              1e-6f, 9.999e-6f, 1e-5f, 1.0001e-5f, 1e-4f,
                              0.001f, 0.1f, 0.5f, 1.f, 2.f, 10.f, 100.f,
                              1000.f, 1e10f, 1e30f, 3.4028235e38f, infF(),
                              nanF()};
    for (float v : logCases)
        c.expectF32(oLog(v), rLog(v), "AudioLog10 edge");
    for (int i = 0; i < 2000; ++i) {
        float v = std::pow(10.f, c.frand(-7.f, 7.f));
        c.expectF32(oLog(v), rLog(v), "AudioLog10 random pow10");
        float w = c.frand(-10.f, 1000.f);
        c.expectF32(oLog(w), rLog(w), "AudioLog10 random");
    }

    struct Conv { uint32_t n, rate; uint16_t ch; };
    const Conv convCases[] = {
        {0, 44100, 2}, {1, 44100, 2}, {2, 44100, 2}, {3, 44100, 2},
        {100, 44100, 2}, {101, 44100, 2}, {176400, 44100, 2},
        {1000, 8000, 1}, {1000, 22050, 1}, {1000, 48000, 6},
        {1000, 0, 2}, {1000, 44100, 0}, {0, 0, 0}, {1, 0, 0},
        {1000, 1, 1}, {0xFFFFFFFFu, 44100, 2}, {0xFFFFFFFFu, 1, 1},
        {1000, 0xFFFFFFFFu, 2}, {1000, 0xFFFFFFFFu, 65535},
        {123456789u, 32000, 2}, {999, 11025, 1},
    };
    for (auto v : convCases) {
        c.expectEq(oB2M(v.n, v.rate, v.ch), rB2M(v.n, v.rate, v.ch),
                   "ConvertFromBytesToMS edge");
        c.expectEq(oM2B(v.n, v.rate, v.ch), rM2B(v.n, v.rate, v.ch),
                   "ConvertFromMSToBytes edge");
    }
    const uint32_t rates[] = {8000, 11025, 16000, 22050, 32000, 44100, 48000, 96000};
    for (int i = 0; i < 2000; ++i) {
        uint32_t n = (uint32_t)c.irand(0, 10000000);
        uint32_t rate = rates[c.irand(0, 7)];
        uint16_t ch = (uint16_t)c.irand(0, 8);
        c.expectEq(oB2M(n, rate, ch), rB2M(n, rate, ch), "ConvertFromBytesToMS random");
        c.expectEq(oM2B(n, rate, ch), rM2B(n, rate, ch), "ConvertFromMSToBytes random");
        uint32_t big = (uint32_t)c.rng();
        c.expectEq(oB2M(big, rate, ch), rB2M(big, rate, ch), "ConvertFromBytesToMS random big");
        c.expectEq(oM2B(big, rate, ch), rM2B(big, rate, ch), "ConvertFromMSToBytes random big");
    }
}

DT_TEST(audio, audio_utility_piecewise_bank,
        "_ZN15CAEAudioUtility18GetPiecewiseLinearEfsPA2_f",
        "_ZN15CAEAudioUtility39GetBankAndSoundFromScriptSlotAudioEventEPiS0_S0_i") {
    PiecewiseFn oP, rP;
    BankSoundFn oB, rB;
    if (!c.pair("_ZN15CAEAudioUtility18GetPiecewiseLinearEfsPA2_f", oP, rP)) return;
    if (!c.pair("_ZN15CAEAudioUtility39GetBankAndSoundFromScriptSlotAudioEventEPiS0_S0_i",
                oB, rB)) return;

    // Kurva volume/pan: clamp ujung, knot persis, duplikat x, tak urut.
    float one[][2] = {{0.5f, -3.f}};
    float pan[][2] = {{-1.f, 1.f}, {-0.5f, 0.75f}, {0.f, 0.5f},
                      {0.5f, 0.75f}, {1.f, 1.f}};
    float dup[][2] = {{0.f, 0.f}, {1.f, 10.f}, {1.f, 20.f}, {2.f, 30.f}};
    float unsorted[][2] = {{0.f, 0.f}, {2.f, 10.f}, {1.f, 20.f}};
    float neg[][2] = {{-10.f, 5.f}, {-5.f, -5.f}, {10.f, 5.f}};
    struct Pw { float (*pts)[2]; int16_t n; };
    const Pw tables[] = {{one, 1}, {pan, 5}, {dup, 4}, {unsorted, 3}, {neg, 3}};
    const float xs[] = {-infF(), -100.f, -10.f, -1.f, -0.5f, -0.f, 0.f,
                        0.25f, 0.5f, 1.f, 1.5f, 2.f, 10.f, 100.f, infF(),
                        nanF()};
    for (auto t : tables)
        for (float x : xs)
            c.expectF32(oP(x, t.n, t.pts), rP(x, t.n, t.pts),
                        "GetPiecewiseLinear edge");
    for (int i = 0; i < 2000; ++i) {
        float pts[8][2];
        int16_t n = (int16_t)c.irand(1, 8);
        float x0 = c.frand(-50.f, 0.f);
        for (int k = 0; k < n; ++k) {
            x0 += c.frand(0.f, 20.f); // monoton naik (boleh duplikat)
            pts[k][0] = x0;
            pts[k][1] = c.frand(-100.f, 100.f);
        }
        float x = c.frand(-60.f, 120.f);
        c.expectF32(oP(x, n, pts), rP(x, n, pts), "GetPiecewiseLinear random");
    }

    // Script-slot: <1800 (tanpa tulis), 0xFFFF per slot, >=2000 aritmetika.
    // 1800..1999 dilewati: membaca gScriptBanksLookup global.
    auto bankCase = [&](int32_t event, int32_t slot) {
        int32_t evA = event, evB = event;
        int32_t bankA = 0x11111111, soundA = 0x22222222;
        int32_t bankB = 0x11111111, soundB = 0x22222222;
        uint8_t ra = oB(&evA, &bankA, &soundA, slot);
        uint8_t rb = rB(&evB, &bankB, &soundB, slot);
        c.expectEq<int>(ra, rb, "GetBankAndSound ret");
        c.expectEq(bankA, bankB, "GetBankAndSound bank");
        c.expectEq(soundA, soundB, "GetBankAndSound sound");
        c.expectEq(evA, evB, "GetBankAndSound event untouched");
    };
    const int32_t events[] = {INT_MIN, -1, 0, 1, 1799, 2000, 2001, 2199,
                              2200, 10000, 65534, 65536, 100000, INT_MAX};
    for (int32_t e : events) bankCase(e, 0);
    const int32_t slots[] = {INT_MIN, -1, 0, 1, 2, 3, 4, 100, INT_MAX};
    for (int32_t s : slots) bankCase(0xFFFF, s);
    for (int i = 0; i < 2000; ++i) {
        int32_t e = c.irand(0, 1) ? c.irand(-1000, 1799)
                                  : c.irand(2000, 300000);
        bankCase(e, c.irand(-5, 10));
    }
}

DT_TEST(audio, audio_utility_random,
        "_ZN15CAEAudioUtility22GetRandomNumberInRangeEii",
        "_ZN15CAEAudioUtility22GetRandomNumberInRangeEff",
        "_ZN15CAEAudioUtility18ResolveProbabilityEf") {
    RandIntFn oI, rI;
    RandFloatFn oF, rF;
    ResolveProbFn oR, rR;
    if (!c.pair("_ZN15CAEAudioUtility22GetRandomNumberInRangeEii", oI, rI)) return;
    if (!c.pair("_ZN15CAEAudioUtility22GetRandomNumberInRangeEff", oF, rF)) return;
    if (!c.pair("_ZN15CAEAudioUtility18ResolveProbabilityEf", oR, rR)) return;

    // Kedua sisi memanggil rand() libc proses yang sama: seed ulang
    // sebelum tiap panggilan agar urutan rand identik dua sisi.
    auto randInt = [&](int32_t lo, int32_t hi, unsigned seed) {
        std::srand(seed);
        int32_t a = oI(lo, hi);
        std::srand(seed);
        int32_t b = rI(lo, hi);
        c.expectEq(a, b, "GetRandomNumberInRange(int)");
    };
    auto randFloat = [&](float lo, float hi, unsigned seed) {
        std::srand(seed);
        float a = oF(lo, hi);
        std::srand(seed);
        float b = rF(lo, hi);
        c.expectF32(a, b, "GetRandomNumberInRange(float)");
    };
    auto resolve = [&](float p, unsigned seed) {
        std::srand(seed);
        uint8_t a = oR(p);
        std::srand(seed);
        uint8_t b = rR(p);
        c.expectEq<int>(a, b, "ResolveProbability");
    };

    const int32_t intRanges[][2] = {{0, 0}, {0, 1}, {-1, 1}, {-5, 5},
                                    {5, -5}, {100, 200}, {-1000000, 1000000},
                                    {0, 65535}, {0, 65536}, {-32768, 32767}};
    for (auto r : intRanges)
        for (unsigned s = 0; s < 20; ++s) randInt(r[0], r[1], 12345u + s);
    const float floatRanges[][2] = {{0.f, 1.f}, {-1.f, 1.f}, {5.f, 5.f},
                                    {10.f, -10.f}, {-100.f, -50.f},
                                    {0.f, 1e30f}, {1e-30f, 2e-30f}};
    for (auto r : floatRanges)
        for (unsigned s = 0; s < 20; ++s) randFloat(r[0], r[1], 777u + s);
    const float probs[] = {-infF(), -1.f, -0.f, 0.f, 1e-30f, 0.25f, 0.5f,
                           0.999999f, 1.f, 1.000001f, 2.f, infF(), nanF()};
    for (float p : probs)
        for (unsigned s = 0; s < 20; ++s) resolve(p, 4242u + s);
    for (int i = 0; i < 1000; ++i) {
        unsigned seed = (unsigned)c.rng();
        randInt(c.irand(-10000, 0), c.irand(0, 10000), seed);
        randFloat(c.frand(-100.f, 0.f), c.frand(0.f, 100.f), seed ^ 0x5A5Au);
        resolve(c.frand(-0.5f, 1.5f), seed ^ 0xA5A5u);
    }
}

DT_TEST(audio, audio_utility_static_initialise,
        "_ZN15CAEAudioUtility16StaticInitialiseEv") {
    VoidFn oInit, rInit;
    if (!c.pair("_ZN15CAEAudioUtility16StaticInitialiseEv", oInit, rInit)) return;
    // Tabel data m_sfLogLookup[50][2] kedua lib (bukan simbol ledger;
    // hanya dibaca untuk membandingkan hasil tulis StaticInitialise).
    float* oTab = c.orig<float*>("_ZN15CAEAudioUtility13m_sfLogLookupE");
    float* rTab = c.rev<float*>("_ZN15CAEAudioUtility13m_sfLogLookupE");
    c.check(oTab && rTab, "m_sfLogLookup resolve");
    if (!oTab || !rTab) return;
    for (int round = 0; round < 2; ++round) {
        oInit();
        rInit();
        // Hanya sel yang ditulis fungsi: [0][*], [1][*], [2..49][0].
        // Kolom [1] baris 2..49 tidak ditulis (isi BSS lama bisa beda).
        c.expectF32(oTab[0], rTab[0], "m_sfLogLookup[0][0]");
        c.expectF32(oTab[1], rTab[1], "m_sfLogLookup[0][1]");
        c.expectF32(oTab[2], rTab[2], "m_sfLogLookup[1][0]");
        c.expectF32(oTab[3], rTab[3], "m_sfLogLookup[1][1]");
        for (int i = 2; i < 50; ++i)
            c.expectF32(oTab[i * 2], rTab[i * 2], "m_sfLogLookup[i][0]");
    }
}

DT_TEST(audio, audio_datastream_ctor_dtor,
        "_ZN13CAEDataStreamC1EiPciib",
        "_ZN13CAEDataStreamC2EiPciib",
        "_ZN13CAEDataStreamD1Ev",
        "_ZN13CAEDataStreamD2Ev") {
    DataStreamCtorFn oC1, rC1, oC2, rC2;
    ThisFn oD1, rD1, oD2, rD2;
    if (!c.pair("_ZN13CAEDataStreamC1EiPciib", oC1, rC1)) return;
    if (!c.pair("_ZN13CAEDataStreamC2EiPciib", oC2, rC2)) return;
    if (!c.pair("_ZN13CAEDataStreamD1Ev", oD1, rD1)) return;
    if (!c.pair("_ZN13CAEDataStreamD2Ev", oD2, rD2)) return;

    static char name[] = "AUDIO\\STREAMS\\TEST.MP3";
    struct Args { int id; char* file; int start; int size; bool enc; };
    const Args cases[] = {
        {0, name, 0, 0, false}, {1, name, 100, 2000, true},
        {-1, nullptr, -100, -2000, false},
        {INT_MAX, name, INT_MAX, INT_MAX, true},
        {INT_MIN, nullptr, INT_MIN, INT_MIN, true},
        {42, name, 0x7FFFFFFF, 1, false},
    };
    auto ctorCase = [&](DataStreamCtorFn o, DataStreamCtorFn r, const Args& a,
                        const char* what) {
        DataStream sa, sb;
        std::memset(&sa, 0xA5, sizeof sa); // m_File/padding tak disentuh
        std::memset(&sb, 0xA5, sizeof sb);
        o(&sa, a.id, a.file, a.start, a.size, a.enc);
        r(&sb, a.id, a.file, a.start, a.size, a.enc);
        c.expectMem(&sa, &sb, sizeof(DataStream), what);
    };
    for (auto a : cases) {
        ctorCase(oC1, rC1, a, "CAEDataStream C1");
        ctorCase(oC2, rC2, a, "CAEDataStream C2");
    }
    for (int i = 0; i < 500; ++i) {
        Args a{c.irand(-100000, 100000), c.irand(0, 1) ? name : nullptr,
               c.irand(-1000000, 1000000), c.irand(-1000000, 1000000),
               c.irand(0, 1) != 0};
        ctorCase(oC1, rC1, a, "CAEDataStream C1 random");
    }

    // Dtor tanpa file terbuka: initialised=0 => OS_FileClose tidak
    // dipanggil; filename heap di-delete[] lalu di-null-kan.
    auto dtorCase = [&](ThisFn o, ThisFn r, bool withName, const char* what) {
        DataStream sa, sb;
        std::memset(&sa, 0x5A, sizeof sa);
        std::memset(&sb, 0x5A, sizeof sb);
        sa.initialised = false;
        sb.initialised = false;
        sa.fileName = withName ? new char[16] : nullptr;
        sb.fileName = withName ? new char[16] : nullptr;
        if (withName) {
            std::strcpy(sa.fileName, "stream.dat");
            std::strcpy(sb.fileName, "stream.dat");
        }
        o(&sa);
        r(&sb);
        c.expectMem(&sa, &sb, sizeof(DataStream), what);
    };
    dtorCase(oD1, rD1, true, "CAEDataStream D1 heap name");
    dtorCase(oD1, rD1, false, "CAEDataStream D1 null name");
    dtorCase(oD2, rD2, true, "CAEDataStream D2 heap name");
    dtorCase(oD2, rD2, false, "CAEDataStream D2 null name");
}

DT_TEST(audio, audio_bankloader,
        "_ZN13CAEBankLoaderC1Ev",
        "_ZN13CAEBankLoaderC2Ev",
        "_ZN13CAEBankLoaderD1Ev",
        "_ZN13CAEBankLoaderD2Ev",
        "_ZN13CAEBankLoader13GetBankLookupEt") {
    ThisFn oC1, rC1, oC2, rC2, oD1, rD1, oD2, rD2;
    GetBankLookupFn oGet, rGet;
    if (!c.pair("_ZN13CAEBankLoaderC1Ev", oC1, rC1)) return;
    if (!c.pair("_ZN13CAEBankLoaderC2Ev", oC2, rC2)) return;
    if (!c.pair("_ZN13CAEBankLoaderD1Ev", oD1, rD1)) return;
    if (!c.pair("_ZN13CAEBankLoaderD2Ev", oD2, rD2)) return;
    if (!c.pair("_ZN13CAEBankLoader13GetBankLookupEt", oGet, rGet)) return;

    auto ctorCase = [&](ThisFn o, ThisFn r, const char* what) {
        BankLoader sa, sb;
        std::memset(&sa, 0xA5, sizeof sa);
        std::memset(&sb, 0xA5, sizeof sb);
        o(&sa);
        r(&sb);
        c.expectMem(&sa, &sb, sizeof(BankLoader), what);
    };
    ctorCase(oC1, rC1, "CAEBankLoader C1");
    ctorCase(oC2, rC2, "CAEBankLoader C2");

    // Dtor: initialised=1 + array nullptr (delete[] nullptr aman);
    // initialised=0 + pointer sentinel (tidak boleh di-free).
    auto dtorCase = [&](ThisFn o, ThisFn r, uint8_t init, const char* what) {
        BankLoader sa, sb;
        std::memset(&sa, 0x5A, sizeof sa);
        std::memset(&sb, 0x5A, sizeof sb);
        sa.initialised = init;
        sb.initialised = init;
        if (init) {
            sa.bankSlotData = sb.bankSlotData = nullptr;
            sa.bankLookupData = sb.bankLookupData = nullptr;
        }
        o(&sa);
        r(&sb);
        c.expectMem(&sa, &sb, sizeof(BankLoader), what);
    };
    dtorCase(oD1, rD1, 1, "CAEBankLoader D1 initialised null arrays");
    dtorCase(oD1, rD1, 0, "CAEBankLoader D1 not initialised");
    dtorCase(oD2, rD2, 1, "CAEBankLoader D2 initialised null arrays");
    dtorCase(oD2, rD2, 0, "CAEBankLoader D2 not initialised");

    BankLookup table[4] = {{0, {0, 0, 0}, 0, 100}, {1, {0, 0, 0}, 100, 200},
                           {2, {0, 0, 0}, 300, 50}, {3, {0, 0, 0}, 350, 0}};
    auto getCase = [&](uint8_t init, int16_t count, uint16_t bank) {
        BankLoader sa, sb;
        std::memset(&sa, 0, sizeof sa);
        std::memset(&sb, 0, sizeof sb);
        sa.bankLookupData = sb.bankLookupData = table;
        sa.bankCount = sb.bankCount = count;
        sa.initialised = sb.initialised = init;
        void* pa = oGet(&sa, bank);
        void* pb = rGet(&sb, bank);
        long long oa = pa ? (char*)pa - (char*)table : -1;
        long long ob = pb ? (char*)pb - (char*)table : -1;
        c.expectEq(oa, ob, "GetBankLookup offset");
        c.expectMem(&sa, &sb, sizeof(BankLoader), "GetBankLookup no side effect");
    };
    const int16_t counts[] = {-32768, -2, -1, 0, 1, 4, 100, 32767};
    const uint16_t banks[] = {0, 1, 3, 4, 99, 100, 65535};
    for (uint8_t init : {(uint8_t)0, (uint8_t)1, (uint8_t)2})
        for (int16_t count : counts)
            for (uint16_t bank : banks) getCase(init, count, bank);
    for (int i = 0; i < 500; ++i)
        getCase((uint8_t)c.irand(0, 1), (int16_t)c.irand(-5, 10),
                (uint16_t)c.irand(0, 12));
}

DT_TEST(audio, audio_environment_math,
        "_ZN19CAEAudioEnvironment22GetDistanceAttenuationEf",
        "_ZN19CAEAudioEnvironment29GetDirectionalMikeAttenuationERK7CVector",
        "_ZN19CAEAudioEnvironment27GetDopplerRelativeFrequencyEffjjf") {
    DistanceAttFn oDist, rDist;
    DirectionalFn oDir, rDir;
    DopplerFn oDop, rDop;
    if (!c.pair("_ZN19CAEAudioEnvironment22GetDistanceAttenuationEf", oDist, rDist)) return;
    if (!c.pair("_ZN19CAEAudioEnvironment29GetDirectionalMikeAttenuationERK7CVector",
                oDir, rDir)) return;
    if (!c.pair("_ZN19CAEAudioEnvironment27GetDopplerRelativeFrequencyEffjjf",
                oDop, rDop)) return;

    // Jarak negatif dilewati: indeks tabel < 0 (baca OOB di asli).
    const float dists[] = {-0.f, 0.f, 0.05f, 0.099f, 0.1f, 0.5f, 1.f,
                           12.34f, 63.9f, 127.f, 127.9f, 127.99f, 128.f,
                           128.1f, 1000.f, 1e30f, infF(), nanF()};
    for (float d : dists)
        c.expectF32(oDist(d), rDist(d), "GetDistanceAttenuation edge");
    for (int i = 0; i < 2000; ++i) {
        float d = c.frand(0.f, 200.f);
        c.expectF32(oDist(d), rDist(d), "GetDistanceAttenuation random");
    }

    const Vec vecs[] = {{0, 0, 0}, {1, 0, 0}, {-1, 0, 0}, {0, 1, 0},
                        {0, -1, 0}, {0, 0, 1}, {0, 0, -1}, {1, 1, 0},
                        {1, -1, 0}, {3, 4, 5}, {-3, -4, -5},
                        {1e-30f, 0, 0}, {0, 1e30f, 0}, {-0.f, -0.f, -0.f},
                        {0.707f, 0.707f, 0}, {0.707f, -0.707f, 0}};
    for (auto v : vecs)
        c.expectF32(oDir(&v), rDir(&v), "GetDirectionalMikeAttenuation edge");
    for (int i = 0; i < 2000; ++i) {
        Vec v{c.frand(-10.f, 10.f), c.frand(-10.f, 10.f), c.frand(-10.f, 10.f)};
        c.expectF32(oDir(&v), rDir(&v), "GetDirectionalMikeAttenuation random");
    }

    // Catatan: fungsi membaca status just-switched kamera global;
    // di proses test (game tidak jalan) keduanya diasumsikan 0.
    struct Dop { float last, dist; uint32_t t0, t1; float dop; };
    const Dop dops[] = {
        {10.f, 10.f, 0, 1000, 1.f},    // delta 0
        {10.f, 20.f, 1000, 1000, 1.f}, // waktu sama
        {10.f, 20.f, 2000, 1000, 1.f}, // waktu mundur
        {10.f, 20.f, 0, 1000, 0.f},    // doppler 0
        {10.f, 45.f, 0, 1000, 1.f},    // v = +35 (batas clamp)
        {45.f, 10.f, 0, 1000, 1.f},    // v = -35
        {10.f, 46.f, 0, 1000, 1.f},    // v = +36 -> clamp
        {46.f, 10.f, 0, 1000, 1.f},    // v = -36 -> clamp
        {0.f, 340.f, 0, 1000, 1.f},    // v = 340 -> 1.0
        {340.f, 0.f, 0, 1000, 1.f},    // v = -340 -> 1.0
        {0.f, 1000.f, 0, 1000, 1.f},   // v >> 340
        {10.f, 20.f, 0, 1000, -1.f},   // doppler negatif
        {10.f, 20.f, 0, 1000, 2.f},
        {10.f, 20.f, 0, 16, 1.f},      // dt kecil, v besar
        {10.f, 10.1f, 0, 16, 1.f},
        {nanF(), 20.f, 0, 1000, 1.f},  // v NaN -> 340/375 (quirk)
        {10.f, infF(), 0, 1000, 1.f},
        {0.f, 1.f, 0xFFFFFFF0u, 0x10u, 1.f}, // delta waktu wrap u32
    };
    for (auto d : dops)
        c.expectF32(oDop(d.last, d.dist, d.t0, d.t1, d.dop),
                    rDop(d.last, d.dist, d.t0, d.t1, d.dop),
                    "GetDopplerRelativeFrequency edge");
    for (int i = 0; i < 2000; ++i) {
        float last = c.frand(0.f, 200.f);
        float dist = last + c.frand(-5.f, 5.f);
        uint32_t t0 = (uint32_t)c.irand(0, 1000000);
        uint32_t t1 = t0 + (uint32_t)c.irand(0, 2000);
        float dop = c.frand(-2.f, 2.f);
        c.expectF32(oDop(last, dist, t0, t1, dop),
                    rDop(last, dist, t0, t1, dop),
                    "GetDopplerRelativeFrequency random");
    }
}

DT_TEST(audio, audio_stream_transformer,
        "_ZN20CAEStreamTransformer10InitialiseEv",
        "_ZN20CAEStreamTransformer15TransformBufferEPvmm") {
    ThisFn oInit, rInit;
    TransformFn oT, rT;
    if (!c.pair("_ZN20CAEStreamTransformer10InitialiseEv", oInit, rInit)) return;
    if (!c.pair("_ZN20CAEStreamTransformer15TransformBufferEPvmm", oT, rT)) return;

    uint8_t keyA[16], keyB[16];
    std::memset(keyA, 0xA5, sizeof keyA);
    std::memset(keyB, 0xA5, sizeof keyB);
    oInit(keyA);
    rInit(keyB);
    c.expectMem(keyA, keyB, sizeof keyA, "CAEStreamTransformer::Initialise key");

    auto transformCase = [&](const uint8_t* key, unsigned long size,
                             unsigned long pos) {
        uint8_t ka[16], kb[16];
        std::memcpy(ka, key, 16);
        std::memcpy(kb, key, 16);
        uint8_t bufA[128], bufB[128];
        for (int i = 0; i < 128; ++i)
            bufA[i] = bufB[i] = (uint8_t)(i * 37 + 11);
        oT(ka, size ? bufA : nullptr, size, pos);
        rT(kb, size ? bufB : nullptr, size, pos);
        c.expectMem(bufA, bufB, sizeof bufA, "TransformBuffer data");
        c.expectMem(ka, kb, sizeof ka, "TransformBuffer key unchanged");
    };
    const unsigned long sizes[] = {0, 1, 15, 16, 17, 64, 128};
    const unsigned long poss[] = {0, 1, 15, 16, 17, 1000000,
                                  ~0ul - 3, ~0ul};
    for (unsigned long s : sizes)
        for (unsigned long p : poss) transformCase(keyA, s, p);
    uint8_t zeroKey[16] = {};
    transformCase(zeroKey, 64, 5); // belum Initialise: identitas
    for (int i = 0; i < 500; ++i) {
        uint8_t key[16];
        for (auto& b : key) b = (uint8_t)c.rng();
        transformCase(key, (unsigned long)c.irand(0, 128),
                      (unsigned long)(uint32_t)c.rng());
    }
}
