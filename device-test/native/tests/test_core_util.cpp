// Differential A/B: CORE UTIL murni — CGeneral, CKeyGen (CRC-32),
// CClock, CTimer, CFileMgr (path + CD stub).
//
// Tidak ada CString/CCRC32/base64/hex di ledger game: hash string
// satu-satunya adalah CKeyGen (CRC-32 IEEE tanpa final-xor). CGeneral
// tidak punya random (7 simbol sudut/kuadratik, tanpa state global).
//
// State global: simbol data CClock/CTimer/CFileMgr ter-export di
// libGTASA.so dan terdefinisi (rev_) di libdtrev.so, jadi adapter
// me-resolve pointer global kedua sisi, men-seed state identik sebelum
// tiap operasi, lalu membandingkan snapshot field-per-field sesudahnya
// (layout rev tidak diasumsikan kontigu seperti orig). Orig dan rev
// punya salinan global sendiri-sendiri; seed ulang sebelum tiap op
// membuat divergensi satu op tidak menular ke op berikutnya.
//
// CTimer::Update/Suspend/Resume dibuat deterministik dengan memasang
// fake timerFunction ke timerDef kedua sisi (oldTimerValue file-local
// disinkronkan lewat satu Update pemanasan yang tidak dibandingkan).
// GetCurrentTimeInCycles membaca jam asli (OS_TimeAccurate) sehingga
// hanya dicek toleransi dan TIDAK dimasukkan daftar DT_TEST.
// CFileMgr::Initialise/LoadFile/OpenFileForWriting/Read*/Write/Close/
// Tell/GetTotalSize menyentuh layer OS/file: di luar cakupan murni,
// tidak dipanggil. OpenFile hanya jalur tolak mode 'a' (tanpa OS),
// Seek hanya whence tidak valid (tanpa OS).
#include "../framework.h"

#include <limits>

namespace {

uint32_t urand(dt::Ctx& c) { return static_cast<uint32_t>(c.rng()); }

template <typename T>
bool dataPair(dt::Ctx& c, const char* mangled, T*& o, T*& r) {
    return c.pair<T*>(mangled, o, r);
}

// ---------------------------------------------------------------- CGeneral
using Angle4Fn = float (*)(float, float, float, float);
using Angle1Fn = float (*)(float);
using ATanFn = float (*)(float, float);
using HeadingFn = uint16_t (*)(float, float);
using QuadFn = bool (*)(float, float, float, float&, float&);

// ----------------------------------------------------------------- CKeyGen
using KeyLenFn = uint32_t (*)(const char*, int);
using KeyFn = uint32_t (*)(const char*);
using AppendKeyFn = uint32_t (*)(uint32_t, const char*);

// ------------------------------------------------------------------ CClock
using ClockInitFn = void (*)(uint32_t);
using ClockSetFn = void (*)(uint8_t, uint8_t, uint8_t);
using ClockVoidFn = void (*)();
using ClockUntilFn = uint32_t (*)(uint8_t, uint8_t);
using ClockRangeFn = bool (*)(uint8_t, uint8_t);
using ClockOffsetFn = void (*)(uint32_t);

struct ClockState {
    uint32_t perMinute = 0, lastTick = 0;
    uint8_t months = 0, days = 0, hours = 0, minutes = 0;
    uint16_t seconds = 0;
    uint8_t currentDay = 0;
    uint8_t sMonths = 0, sDays = 0, sHours = 0, sMinutes = 0;
    uint16_t sSeconds = 0;
    uint8_t storedFlag = 0;
};
struct ClockPtrs {
    uint32_t *perMinute, *lastTick;
    uint8_t *months, *days, *hours, *minutes;
    uint16_t* seconds;
    uint8_t* currentDay;
    uint8_t *sMonths, *sDays, *sHours, *sMinutes;
    uint16_t* sSeconds;
    uint8_t* storedFlag;
};

bool resolveClock(dt::Ctx& c, ClockPtrs& o, ClockPtrs& r) {
    bool ok = true;
    ok = dataPair(c, "_ZN6CClock29ms_nMillisecondsPerGameMinuteE", o.perMinute, r.perMinute) && ok;
    ok = dataPair(c, "_ZN6CClock17ms_nLastClockTickE", o.lastTick, r.lastTick) && ok;
    ok = dataPair(c, "_ZN6CClock19ms_nGameClockMonthsE", o.months, r.months) && ok;
    ok = dataPair(c, "_ZN6CClock17ms_nGameClockDaysE", o.days, r.days) && ok;
    ok = dataPair(c, "_ZN6CClock18ms_nGameClockHoursE", o.hours, r.hours) && ok;
    ok = dataPair(c, "_ZN6CClock20ms_nGameClockMinutesE", o.minutes, r.minutes) && ok;
    ok = dataPair(c, "_ZN6CClock20ms_nGameClockSecondsE", o.seconds, r.seconds) && ok;
    ok = dataPair(c, "_ZN6CClock10CurrentDayE", o.currentDay, r.currentDay) && ok;
    ok = dataPair(c, "_ZN6CClock26ms_Stored_nGameClockMonthsE", o.sMonths, r.sMonths) && ok;
    ok = dataPair(c, "_ZN6CClock24ms_Stored_nGameClockDaysE", o.sDays, r.sDays) && ok;
    ok = dataPair(c, "_ZN6CClock25ms_Stored_nGameClockHoursE", o.sHours, r.sHours) && ok;
    ok = dataPair(c, "_ZN6CClock27ms_Stored_nGameClockMinutesE", o.sMinutes, r.sMinutes) && ok;
    ok = dataPair(c, "_ZN6CClock27ms_Stored_nGameClockSecondsE", o.sSeconds, r.sSeconds) && ok;
    ok = dataPair(c, "_ZN6CClock19bClockHasBeenStoredE", o.storedFlag, r.storedFlag) && ok;
    return ok;
}
void seedClock(const ClockPtrs& p, const ClockState& s) {
    *p.perMinute = s.perMinute; *p.lastTick = s.lastTick;
    *p.months = s.months; *p.days = s.days;
    *p.hours = s.hours; *p.minutes = s.minutes;
    *p.seconds = s.seconds; *p.currentDay = s.currentDay;
    *p.sMonths = s.sMonths; *p.sDays = s.sDays;
    *p.sHours = s.sHours; *p.sMinutes = s.sMinutes;
    *p.sSeconds = s.sSeconds; *p.storedFlag = s.storedFlag;
}
ClockState snapClock(const ClockPtrs& p) {
    ClockState s{}; // zero padding (@19/@23 not clock state)
    s.perMinute = *p.perMinute; s.lastTick = *p.lastTick;
    s.months = *p.months; s.days = *p.days;
    s.hours = *p.hours; s.minutes = *p.minutes;
    s.seconds = *p.seconds; s.currentDay = *p.currentDay;
    s.sMonths = *p.sMonths; s.sDays = *p.sDays;
    s.sHours = *p.sHours; s.sMinutes = *p.sMinutes;
    s.sSeconds = *p.sSeconds; s.storedFlag = *p.storedFlag;
    return s;
}

// ------------------------------------------------------------------ CTimer
using TimerVoidFn = void (*)();
using TimerVarFn = void (*)(float);
using TimerU32Fn = uint32_t (*)();
using TimerBoolFn = bool (*)();

struct TimerDef { // ABI lokal: fn + cyclesPerMillisecond + pad
    uint64_t (*fn)();
    uint32_t cyclesPerMs;
    uint32_t pad;
};
uint64_t g_fakeNow = 0;
uint64_t fakeTimerFn() { return g_fakeNow; }

struct TimerState {
    uint32_t timeMs = 0, timeNonClipped = 0, timePause = 0;
    uint32_t prev = 0, pPrev = 0, ppPrev = 0, pppPrev = 0, prevNonClipped = 0;
    float timeScale = 0, slowScale = 0, timeStep = 0;
    float timeStepNonClipped = 0, oldTimeStep = 0, fps = 0;
    uint32_t frameCounter = 0;
    uint8_t userPause = 0, codePause = 0, slowActive = 0, skipFrame = 0;
};
struct TimerPtrs {
    uint32_t *timeMs, *timeNonClipped, *timePause;
    uint32_t *prev, *pPrev, *ppPrev, *pppPrev, *prevNonClipped;
    float *timeScale, *slowScale, *timeStep;
    float *timeStepNonClipped, *oldTimeStep, *fps;
    uint32_t* frameCounter;
    uint8_t *userPause, *codePause, *slowActive, *skipFrame;
};

bool resolveTimer(dt::Ctx& c, TimerPtrs& o, TimerPtrs& r) {
    bool ok = true;
    ok = dataPair(c, "_ZN6CTimer22m_snTimeInMillisecondsE", o.timeMs, r.timeMs) && ok;
    ok = dataPair(c, "_ZN6CTimer32m_snTimeInMillisecondsNonClippedE", o.timeNonClipped, r.timeNonClipped) && ok;
    ok = dataPair(c, "_ZN6CTimer31m_snTimeInMillisecondsPauseModeE", o.timePause, r.timePause) && ok;
    ok = dataPair(c, "_ZN6CTimer30m_snPreviousTimeInMillisecondsE", o.prev, r.prev) && ok;
    ok = dataPair(c, "_ZN6CTimer31m_snPPreviousTimeInMillisecondsE", o.pPrev, r.pPrev) && ok;
    ok = dataPair(c, "_ZN6CTimer32m_snPPPreviousTimeInMillisecondsE", o.ppPrev, r.ppPrev) && ok;
    ok = dataPair(c, "_ZN6CTimer33m_snPPPPreviousTimeInMillisecondsE", o.pppPrev, r.pppPrev) && ok;
    ok = dataPair(c, "_ZN6CTimer40m_snPreviousTimeInMillisecondsNonClippedE", o.prevNonClipped, r.prevNonClipped) && ok;
    ok = dataPair(c, "_ZN6CTimer13ms_fTimeScaleE", o.timeScale, r.timeScale) && ok;
    ok = dataPair(c, "_ZN6CTimer19ms_fSlowMotionScaleE", o.slowScale, r.slowScale) && ok;
    ok = dataPair(c, "_ZN6CTimer12ms_fTimeStepE", o.timeStep, r.timeStep) && ok;
    ok = dataPair(c, "_ZN6CTimer22ms_fTimeStepNonClippedE", o.timeStepNonClipped, r.timeStepNonClipped) && ok;
    ok = dataPair(c, "_ZN6CTimer15ms_fOldTimeStepE", o.oldTimeStep, r.oldTimeStep) && ok;
    ok = dataPair(c, "_ZN6CTimer8game_FPSE", o.fps, r.fps) && ok;
    ok = dataPair(c, "_ZN6CTimer14m_FrameCounterE", o.frameCounter, r.frameCounter) && ok;
    ok = dataPair(c, "_ZN6CTimer11m_UserPauseE", o.userPause, r.userPause) && ok;
    ok = dataPair(c, "_ZN6CTimer11m_CodePauseE", o.codePause, r.codePause) && ok;
    ok = dataPair(c, "_ZN6CTimer17bSlowMotionActiveE", o.slowActive, r.slowActive) && ok;
    ok = dataPair(c, "_ZN6CTimer21bSkipProcessThisFrameE", o.skipFrame, r.skipFrame) && ok;
    return ok;
}
void seedTimer(const TimerPtrs& p, const TimerState& s) {
    *p.timeMs = s.timeMs; *p.timeNonClipped = s.timeNonClipped;
    *p.timePause = s.timePause; *p.prev = s.prev; *p.pPrev = s.pPrev;
    *p.ppPrev = s.ppPrev; *p.pppPrev = s.pppPrev;
    *p.prevNonClipped = s.prevNonClipped;
    *p.timeScale = s.timeScale; *p.slowScale = s.slowScale;
    *p.timeStep = s.timeStep; *p.timeStepNonClipped = s.timeStepNonClipped;
    *p.oldTimeStep = s.oldTimeStep; *p.fps = s.fps;
    *p.frameCounter = s.frameCounter;
    *p.userPause = s.userPause; *p.codePause = s.codePause;
    *p.slowActive = s.slowActive; *p.skipFrame = s.skipFrame;
}
TimerState snapTimer(const TimerPtrs& p) {
    TimerState s;
    s.timeMs = *p.timeMs; s.timeNonClipped = *p.timeNonClipped;
    s.timePause = *p.timePause; s.prev = *p.prev; s.pPrev = *p.pPrev;
    s.ppPrev = *p.ppPrev; s.pppPrev = *p.pppPrev;
    s.prevNonClipped = *p.prevNonClipped;
    s.timeScale = *p.timeScale; s.slowScale = *p.slowScale;
    s.timeStep = *p.timeStep; s.timeStepNonClipped = *p.timeStepNonClipped;
    s.oldTimeStep = *p.oldTimeStep; s.fps = *p.fps;
    s.frameCounter = *p.frameCounter;
    s.userPause = *p.userPause; s.codePause = *p.codePause;
    s.slowActive = *p.slowActive; s.skipFrame = *p.skipFrame;
    return s;
}

// ---------------------------------------------------------------- CFileMgr
using DirFn = void (*)(const char*);
using VoidFn = void (*)();
using OpenFn = unsigned long long (*)(const char*, const char*);
using Open1Fn = unsigned long long (*)(const char*);
using SeekFn = bool (*)(unsigned long long, int, int);
using CdErrStrFn = const char* (*)(int);
using CdFileFn = int (*)(const char*, uint32_t&, uint32_t&);
using ReadCdFn = int (*)(uint32_t, char*, uint32_t);
using IntFn = int (*)();
using Int1Fn = int (*)(unsigned long long);

} // namespace

DT_TEST(core, util_general_angles,
        "_ZN8CGeneral21GetAngleBetweenPointsEffff",
        "_ZN8CGeneral27GetRadianAngleBetweenPointsEffff",
        "_ZN8CGeneral11GetATanOfXYEff",
        "_ZN8CGeneral24GetNodeHeadingFromVectorEff") {
    Angle4Fn oDeg, rDeg, oRad, rRad;
    ATanFn oAtan, rAtan;
    HeadingFn oHead, rHead;
    if (!c.pair("_ZN8CGeneral21GetAngleBetweenPointsEffff", oDeg, rDeg)) return;
    if (!c.pair("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff", oRad, rRad)) return;
    if (!c.pair("_ZN8CGeneral11GetATanOfXYEff", oAtan, rAtan)) return;
    if (!c.pair("_ZN8CGeneral24GetNodeHeadingFromVectorEff", oHead, rHead)) return;

    const float pts[][4] = {
        {0, 0, 0, 0}, {0, 0, 1, 0}, {0, 0, -1, 0}, {0, 0, 0, 1}, {0, 0, 0, -1},
        {0, 0, 1, 1}, {0, 0, -1, 1}, {0, 0, 1, -1}, {0, 0, -1, -1},
        {5, 5, 5, 5}, {5, 5, 6, 5}, {-3, 7, 4, -2}, {1e30f, 0, -1e30f, 1},
        {-1e30f, 0, 1e30f, 1}, {0, 0, 1e-30f, 0}, {0, 0, 0, 1e-30f},
        {0, 0, -0.0f, -0.0f}, {0, 0, 3, 4}, {0, 0, 4, 3}, {0, 0, -3, -4},
    };
    for (auto& p : pts) {
        c.expectF32(oDeg(p[0], p[1], p[2], p[3]), rDeg(p[0], p[1], p[2], p[3]), "GetAngleBetweenPoints edge");
        c.expectF32(oRad(p[0], p[1], p[2], p[3]), rRad(p[0], p[1], p[2], p[3]), "GetRadianAngleBetweenPoints edge");
        c.expectF32(oAtan(p[2] - p[0], p[3] - p[1]), rAtan(p[2] - p[0], p[3] - p[1]), "GetATanOfXY edge");
        c.expectEq<int>(oHead(p[2] - p[0], p[3] - p[1]), rHead(p[2] - p[0], p[3] - p[1]), "GetNodeHeadingFromVector edge");
    }
    // Sumbu + diagonal heading (8 arah) dan atan kuadran.
    const float dirs[][2] = {{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1},
                             {2,1},{1,2},{-2,1},{-1,-2},{0.5f,-0.5f},{-0.0f,1},{1,-0.0f}};
    for (auto& d : dirs) {
        c.expectF32(oAtan(d[0], d[1]), rAtan(d[0], d[1]), "GetATanOfXY dir");
        c.expectEq<int>(oHead(d[0], d[1]), rHead(d[0], d[1]), "GetNodeHeadingFromVector dir");
    }
    for (int i = 0; i < 2000; ++i) {
        float x1 = c.frand(-1000, 1000), y1 = c.frand(-1000, 1000);
        float x2 = c.frand(-1000, 1000), y2 = c.frand(-1000, 1000);
        c.expectF32(oDeg(x1, y1, x2, y2), rDeg(x1, y1, x2, y2), "GetAngleBetweenPoints random");
        c.expectF32(oRad(x1, y1, x2, y2), rRad(x1, y1, x2, y2), "GetRadianAngleBetweenPoints random");
        c.expectF32(oAtan(x2, y2), rAtan(x2, y2), "GetATanOfXY random");
        c.expectEq<int>(oHead(x2, y2), rHead(x2, y2), "GetNodeHeadingFromVector random");
    }
}

DT_TEST(core, util_general_limit_quadratic,
        "_ZN8CGeneral10LimitAngleEf",
        "_ZN8CGeneral16LimitRadianAngleEf",
        "_ZN8CGeneral14SolveQuadraticEfffRfS0_") {
    Angle1Fn oLim, rLim, oLimR, rLimR;
    QuadFn oQuad, rQuad;
    if (!c.pair("_ZN8CGeneral10LimitAngleEf", oLim, rLim)) return;
    if (!c.pair("_ZN8CGeneral16LimitRadianAngleEf", oLimR, rLimR)) return;
    if (!c.pair("_ZN8CGeneral14SolveQuadraticEfffRfS0_", oQuad, rQuad)) return;

    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();
    const float pi = 3.1415927f;
    // LimitAngle: loop +-360; jangan input raksasa (loop tak berujung
    // di magnitudo float besar — perilaku asli, bukan diuji di sini).
    const float degs[] = {0, -0.0f, 180, -180, 179.999f, -179.999f, 360, -360,
                          540, -540, 720.5f, -720.5f, 3600 + 45, -3600 - 45,
                          10000, -10000};
    for (float a : degs)
        c.expectF32(oLim(a), rLim(a), "LimitAngle edge");
    // LimitRadianAngle: clamp [-25,25] dulu (NaN/inf ikut ter-clamp).
    const float rads[] = {0, -0.0f, pi, -pi, pi - 1e-6f, -pi + 1e-6f,
                          2 * pi, -2 * pi, 25, -25, 100, -100, 6.0f, -6.0f}; // inf/nan hang original loop
    for (float a : rads)
        c.expectF32(oLimR(a), rLimR(a), "LimitRadianAngle edge");
    for (int i = 0; i < 2000; ++i) {
        float a = c.frand(-10000, 10000);
        c.expectF32(oLim(a), rLim(a), "LimitAngle random");
        float b = c.frand(-100, 100);
        c.expectF32(oLimR(b), rLimR(b), "LimitRadianAngle random");
        float d = c.frand(-4, 4);
        c.expectF32(oLimR(d), rLimR(d), "LimitRadianAngle random small");
    }

    const float quads[][3] = {
        {1, 0, -1}, {1, -3, 2}, {1, 2, 1}, {1, 0, 1}, {2, 4, 2},
        {0, 2, 1}, {0, 0, 0}, {0, 0, 5}, {1, 0, 0}, {-1, 0, 1},
        {1e30f, 1e30f, 1e30f}, {1e-30f, 1e-30f, -1e-30f},
        {nan, 1, 1}, {1, nan, 1}, {1, 1, nan}, {inf, 1, 1}, {1, inf, 1},
        {3, -7, 2}, {-2, 5, -3}, {0.5f, 0.25f, -0.125f},
    };
    auto runQuad = [&](float a, float b, float cc, const char* what) {
        float o1 = 123.5f, o2 = -987.25f, r1 = 123.5f, r2 = -987.25f;
        bool ob = oQuad(a, b, cc, o1, o2);
        bool rb = rQuad(a, b, cc, r1, r2);
        c.check(ob == rb, what);
        float oo[2] = {o1, o2}, rr[2] = {r1, r2};
        c.expectMem(oo, rr, sizeof oo, what);
    };
    for (auto& q : quads) runQuad(q[0], q[1], q[2], "SolveQuadratic edge");
    for (int i = 0; i < 2000; ++i)
        runQuad(c.frand(-10, 10), c.frand(-10, 10), c.frand(-10, 10),
                "SolveQuadratic random");
}

DT_TEST(core, util_keygen_crc,
        "_ZN7CKeyGen6GetKeyEPKci",
        "_ZN7CKeyGen6GetKeyEPKc",
        "_ZN7CKeyGen15GetUppercaseKeyEPKc",
        "_ZN7CKeyGen17AppendStringToKeyEjPKc") {
    KeyLenFn oKeyLen, rKeyLen;
    KeyFn oKey, rKey, oUp, rUp;
    AppendKeyFn oApp, rApp;
    if (!c.pair("_ZN7CKeyGen6GetKeyEPKci", oKeyLen, rKeyLen)) return;
    if (!c.pair("_ZN7CKeyGen6GetKeyEPKc", oKey, rKey)) return;
    if (!c.pair("_ZN7CKeyGen15GetUppercaseKeyEPKc", oUp, rUp)) return;
    if (!c.pair("_ZN7CKeyGen17AppendStringToKeyEjPKc", oApp, rApp)) return;

    // Tabel CRC kedua sisi harus byte-identik (data, bukan kredit fungsi).
    const uint8_t *oTab, *rTab;
    if (dataPair(c, "_ZN7CKeyGen8keyTableE", oTab, rTab))
        c.expectMem(oTab, rTab, 1024, "CKeyGen::keyTable bytes");

    const char* strs[] = {"", "a", "A", "z", "Z", "0", " ", "landstal",
                          "LANDSTAL", "LandStal", "infernus", "cheetah",
                          "data\\maps\\LA\\LAw2.ipl", "a b\tc\nd",
                          "zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz",
                          "!@#$%^&*()_+-=[]{}|;':\",./<>?"};
    for (const char* s : strs) {
        c.expectEq<uint32_t>(oKey(s), rKey(s), "GetKey str edge");
        c.expectEq<uint32_t>(oUp(s), rUp(s), "GetUppercaseKey edge");
        c.expectEq<uint32_t>(oKeyLen(s, (int)std::strlen(s)),
                             rKeyLen(s, (int)std::strlen(s)), "GetKey len edge");
        c.expectEq<uint32_t>(oApp(0xFFFFFFFFu, s), rApp(0xFFFFFFFFu, s),
                             "AppendStringToKey seed edge");
        c.expectEq<uint32_t>(oApp(0u, s), rApp(0u, s), "AppendStringToKey zero edge");
        c.expectEq<uint32_t>(oApp(0x12345678u, s), rApp(0x12345678u, s),
                             "AppendStringToKey key edge");
    }
    // Semua byte 0..255 lewat varian length (termasuk NUL tertanam).
    char all[256];
    for (int i = 0; i < 256; ++i) all[i] = (char)i;
    for (int len : {0, -1, -100, 1, 2, 127, 128, 255, 256})
        c.expectEq<uint32_t>(oKeyLen(all, len), rKeyLen(all, len),
                             "GetKey all-bytes len");
    // Byte tinggi 1..255 sebagai C-string (toupper byte >=128).
    char hi[256];
    for (int i = 0; i < 255; ++i) hi[i] = (char)(i + 1);
    hi[255] = 0;
    c.expectEq<uint32_t>(oKey(hi), rKey(hi), "GetKey hi-bytes");
    c.expectEq<uint32_t>(oUp(hi), rUp(hi), "GetUppercaseKey hi-bytes");
    c.expectEq<uint32_t>(oApp(0xDEADBEEFu, hi), rApp(0xDEADBEEFu, hi),
                         "AppendStringToKey hi-bytes");
    // String panjang.
    static char big[4097];
    for (int i = 0; i < 4096; ++i) big[i] = (char)('a' + (i * 7) % 26);
    big[4096] = 0;
    c.expectEq<uint32_t>(oKey(big), rKey(big), "GetKey long");
    c.expectEq<uint32_t>(oUp(big), rUp(big), "GetUppercaseKey long");
    c.expectEq<uint32_t>(oKeyLen(big, 4096), rKeyLen(big, 4096), "GetKey long len");

    for (int i = 0; i < 500; ++i) {
        char buf[80];
        int n = c.irand(0, 64);
        for (int j = 0; j < n; ++j) buf[j] = (char)c.irand(1, 255);
        buf[n] = 0;
        c.expectEq<uint32_t>(oKey(buf), rKey(buf), "GetKey random");
        c.expectEq<uint32_t>(oUp(buf), rUp(buf), "GetUppercaseKey random");
        uint32_t k = urand(c);
        c.expectEq<uint32_t>(oApp(k, buf), rApp(k, buf), "AppendStringToKey random");
        int len = c.irand(-2, 80);
        // len > n membaca byte sesudah NUL di dalam buf (masih milik kita).
        c.expectEq<uint32_t>(oKeyLen(buf, len), rKeyLen(buf, len),
                             "GetKey len random");
    }
}

DT_TEST(core, util_clock_state,
        "_ZN6CClock10InitialiseEj",
        "_ZN6CClock12SetGameClockEhhh",
        "_ZN6CClock18NormaliseGameClockEv",
        "_ZN6CClock24GetGameClockMinutesUntilEhh",
        "_ZN6CClock16GetIsTimeInRangeEhh",
        "_ZN6CClock6UpdateEv",
        "_ZN6CClock10StoreClockEv",
        "_ZN6CClock12RestoreClockEv",
        "_ZN6CClock17OffsetClockByADayEj") {
    ClockInitFn oInit, rInit;
    ClockSetFn oSet, rSet;
    ClockVoidFn oNorm, rNorm, oUpd, rUpd, oStore, rStore, oRestore, rRestore;
    ClockUntilFn oUntil, rUntil;
    ClockRangeFn oRange, rRange;
    ClockOffsetFn oOffset, rOffset;
    if (!c.pair("_ZN6CClock10InitialiseEj", oInit, rInit)) return;
    if (!c.pair("_ZN6CClock12SetGameClockEhhh", oSet, rSet)) return;
    if (!c.pair("_ZN6CClock18NormaliseGameClockEv", oNorm, rNorm)) return;
    if (!c.pair("_ZN6CClock24GetGameClockMinutesUntilEhh", oUntil, rUntil)) return;
    if (!c.pair("_ZN6CClock16GetIsTimeInRangeEhh", oRange, rRange)) return;
    if (!c.pair("_ZN6CClock6UpdateEv", oUpd, rUpd)) return;
    if (!c.pair("_ZN6CClock10StoreClockEv", oStore, rStore)) return;
    if (!c.pair("_ZN6CClock12RestoreClockEv", oRestore, rRestore)) return;
    if (!c.pair("_ZN6CClock17OffsetClockByADayEj", oOffset, rOffset)) return;

    ClockPtrs po, pr;
    if (!resolveClock(c, po, pr)) return;
    uint32_t *oTimerMs, *rTimerMs;
    if (!dataPair(c, "_ZN6CTimer22m_snTimeInMillisecondsE", oTimerMs, rTimerMs)) return;
    uint8_t *oCheat, *rCheat;
    if (!dataPair(c, "_ZN6CCheat15m_aCheatsActiveE", oCheat, rCheat)) return;

    // Seed identik kedua sisi (state + tick CTimer + byte cheat yang
    // dibaca Update), jalankan op, bandingkan snapshot penuh.
    auto seedBoth = [&](const ClockState& s, uint32_t timerMs, int cheatMask) {
        seedClock(po, s); seedClock(pr, s);
        *oTimerMs = timerMs; *rTimerMs = timerMs;
        oCheat[0x12] = rCheat[0x12] = (cheatMask & 1) ? 1 : 0;
        oCheat[0x3F] = rCheat[0x3F] = (cheatMask & 2) ? 1 : 0;
        oCheat[0x40] = rCheat[0x40] = (cheatMask & 4) ? 1 : 0;
    };
    auto compareSnap = [&](const char* what) {
        // Clock state is all integers: compare exactly.
        // expectMem's float-lane tolerance masked real
        // day/hour differences inside one lane (435 near
        // misses in the 2026-12-17 run hid the Normalise
        // hours >= 48 divergence behind 10 counted fails).
        ClockState so = snapClock(po), sr = snapClock(pr);
        // Pad bytes @19/@23: return-by-value copy leaves them
        // uninitialised (r3: 349 fails, first diff @19).
        reinterpret_cast<unsigned char*>(&so)[19] = 0;
        reinterpret_cast<unsigned char*>(&so)[23] = 0;
        reinterpret_cast<unsigned char*>(&sr)[19] = 0;
        reinterpret_cast<unsigned char*>(&sr)[23] = 0;
        if (std::memcmp(&so, &sr, sizeof so) != 0) {
            const auto* x = reinterpret_cast<const unsigned char*>(&so);
            const auto* y = reinterpret_cast<const unsigned char*>(&sr);
            size_t i = 0;
            while (i < sizeof so && x[i] == y[i]) ++i;
            char buf[512];
            std::snprintf(buf, sizeof buf,
                          "%s (first diff @%zu: orig=%02x rev=%02x)",
                          what, i, x[i], y[i]);
            c.check(false, buf);
        } else {
            c.check(true, what);
        }
    };
    auto runVoid = [&](const ClockState& s, uint32_t timerMs, int cheatMask,
                       ClockVoidFn fo, ClockVoidFn fr, const char* what) {
        seedBoth(s, timerMs, cheatMask);
        fo(); fr();
        compareSnap(what);
    };

    ClockState base;
    base.perMinute = 1000; base.lastTick = 5000;
    base.months = 6; base.days = 15; base.hours = 12; base.minutes = 30;
    base.seconds = 0; base.currentDay = 4;
    base.sMonths = 1; base.sDays = 2; base.sHours = 3; base.sMinutes = 4;
    base.sSeconds = 5; base.storedFlag = 0;

    // Initialise dari state sampah.
    for (uint32_t per : {0u, 1u, 1000u, 60000u, 0xFFFFFFFFu}) {
        ClockState junk = base;
        junk.months = 99; junk.days = 88; junk.hours = 77; junk.minutes = 66;
        junk.seconds = 555; junk.currentDay = 44; junk.storedFlag = 1;
        seedBoth(junk, 424242, 0);
        oInit(per); rInit(per);
        compareSnap("CClock::Initialise");
    }
    // SetGameClock: normal, rollover, quirk jam/menit besar, day!=0.
    const uint8_t sets[][3] = {{0,0,0},{23,59,0},{24,0,0},{12,60,0},{25,61,1},
                               {255,255,255},{48,0,7},{47,59,2},{0,0,1},{13,37,0}};
    for (auto& s : sets) {
        seedBoth(base, 777, 0);
        oSet(s[0], s[1], s[2]); rSet(s[0], s[1], s[2]);
        compareSnap("CClock::SetGameClock");
    }
    // Grid jam: getter konversi dari state ternormalisasi.
    for (int h = 0; h < 24; ++h) {
        for (int m : {0, 1, 29, 30, 59}) {
            ClockState s = base;
            s.hours = (uint8_t)h; s.minutes = (uint8_t)m;
            seedBoth(s, 0, 0);
            for (auto& t : {0, 6, 12, 18, 23}) {
                c.expectEq<uint32_t>(oUntil((uint8_t)t, 0), rUntil((uint8_t)t, 0),
                                     "GetGameClockMinutesUntil grid");
                c.expectEq<uint32_t>(oUntil((uint8_t)t, 59), rUntil((uint8_t)t, 59),
                                     "GetGameClockMinutesUntil grid59");
            }
            c.check(oRange(6, 18) == rRange(6, 18), "GetIsTimeInRange grid");
            c.check(oRange(18, 6) == rRange(18, 6), "GetIsTimeInRange wrap grid");
            c.check(oRange(6, 6) == rRange(6, 6), "GetIsTimeInRange equal grid");
            compareSnap("CClock getters no-mutate");
        }
    }
    // Getter dari state di luar rentang (jam/menit byte penuh).
    for (int i = 0; i < 200; ++i) {
        ClockState s = base;
        s.hours = (uint8_t)c.irand(0, 255);
        s.minutes = (uint8_t)c.irand(0, 255);
        seedBoth(s, 0, 0);
        uint8_t th = (uint8_t)c.irand(0, 255), tm = (uint8_t)c.irand(0, 255);
        c.expectEq<uint32_t>(oUntil(th, tm), rUntil(th, tm),
                             "GetGameClockMinutesUntil random");
        c.check(oRange(th, tm) == rRange(th, tm), "GetIsTimeInRange random");
    }
    // NormaliseGameClock: detik besar, menit/jam di luar rentang,
    // dan jalan-turun jam 231 -> <24 lewat panggilan berulang.
    for (uint16_t sec : {(uint16_t)0, (uint16_t)59, (uint16_t)60, (uint16_t)61,
                         (uint16_t)3600, (uint16_t)65535}) {
        ClockState s = base; s.seconds = sec;
        runVoid(s, 0, 0, oNorm, rNorm, "NormaliseGameClock seconds");
    }
    {
        ClockState s = base;
        s.hours = 231; s.minutes = 15; s.days = 30; s.months = 12;
        seedBoth(s, 0, 0);
        for (int i = 0; i < 12; ++i) {
            oNorm(); rNorm();
            compareSnap("NormaliseGameClock walk-down");
        }
    }
    // Store/Restore (termasuk restore tanpa store).
    runVoid(base, 0, 0, oStore, rStore, "StoreClock");
    runVoid(base, 0, 0, oRestore, rRestore, "RestoreClock");
    {
        seedBoth(base, 0, 0);
        oStore(); rStore();
        ClockState moved = base; moved.hours = 1; moved.minutes = 2;
        // Pindah jam tanpa menyentuh stored: seed ulang hanya field aktif
        // lewat SetGameClock kedua sisi, lalu restore.
        oSet(1, 2, 0); rSet(1, 2, 0);
        oRestore(); rRestore();
        compareSnap("Store+Set+Restore");
        (void)moved;
    }
    // OffsetClockByADay: batas bulan/tahun (daysInMonth Feb=29).
    const struct { uint8_t mo, d, cd; uint32_t fwd; } offs[] = {
        {1,31,7,1},{12,31,7,1},{2,29,1,1},{2,28,1,1},{4,30,3,1},
        {1,1,1,0},{3,1,1,0},{12,1,7,0},{6,15,4,1},{6,15,4,0},
        {1,1,7,2},{6,15,0,1},{6,15,0,0},{6,15,255,1},{6,15,255,0},
    };
    for (auto& t : offs) {
        ClockState s = base;
        s.months = t.mo; s.days = t.d; s.currentDay = t.cd;
        seedBoth(s, 0, 0);
        oOffset(t.fwd); rOffset(t.fwd);
        compareSnap("OffsetClockByADay");
    }
    // Update: belum due, due, rollover menit/jam/hari/bulan, cheat
    // cepat (0x12) dan cheat beku (0x3F/0x40), perMinute=0.
    struct Upd { ClockState s; uint32_t timerMs; int cheat; };
    auto updCase = [&](ClockState s, uint32_t timerMs, int cheat) {
        runVoid(s, timerMs, cheat, oUpd, rUpd, "CClock::Update");
    };
    updCase(base, 5000, 0);            // elapsed 0, belum due
    updCase(base, 6000, 0);            // elapsed == perMinute, belum due (>)
    updCase(base, 6001, 0);            // due
    updCase(base, 5500, 0);            // detik = 30
    { ClockState s = base; s.minutes = 59; updCase(s, 6001, 0); }
    { ClockState s = base; s.hours = 23; s.minutes = 59; s.currentDay = 7;
      updCase(s, 6001, 0); }          // rollover hari + IncrementStat
    { ClockState s = base; s.months = 12; s.days = 30; s.hours = 23;
      s.minutes = 59; updCase(s, 6001, 0); }  // quirk >= daysInMonth
    { ClockState s = base; s.months = 2; s.days = 28; s.hours = 23;
      s.minutes = 59; updCase(s, 6001, 0); }
    { ClockState s = base; s.perMinute = 0; updCase(s, 999999, 0); }
    updCase(base, 5000, 1);            // cheat cepat: due walau elapsed 0
    updCase(base, 6001, 2);            // cheat beku 0x3F
    updCase(base, 6001, 4);            // cheat beku 0x40
    updCase(base, 6001, 1 | 2);        // cepat + beku
    { ClockState s = base; s.lastTick = 0xFFFFFF00u;
      updCase(s, 0x00000100u, 0); }   // tick wrap
    // Update beruntun dari satu seed (state berevolusi kedua sisi).
    {
        seedBoth(base, 5000, 0);
        for (int i = 0; i < 200; ++i) {
            uint32_t now = 5000 + (uint32_t)i * 1001;
            *oTimerMs = now; *rTimerMs = now;
            oUpd(); rUpd();
            compareSnap("CClock::Update sequence");
        }
    }
    // Acak: seed acak (bulan valid 1..12 agar daysInMonth aman) + op acak.
    for (int i = 0; i < 400; ++i) {
        ClockState s;
        s.perMinute = (uint32_t)c.irand(0, 4) == 0 ? 0 : (uint32_t)c.irand(1, 60000);
        s.lastTick = urand(c);
        s.months = (uint8_t)c.irand(1, 12);
        s.days = (uint8_t)c.irand(1, 31);
        s.hours = (uint8_t)c.irand(0, 255);
        s.minutes = (uint8_t)c.irand(0, 255);
        s.seconds = (uint16_t)c.irand(0, 65535);
        s.currentDay = (uint8_t)c.irand(0, 255);
        s.sMonths = (uint8_t)c.irand(0, 255);
        s.sDays = (uint8_t)c.irand(0, 255);
        s.sHours = (uint8_t)c.irand(0, 255);
        s.sMinutes = (uint8_t)c.irand(0, 255);
        s.sSeconds = (uint16_t)c.irand(0, 65535);
        s.storedFlag = (uint8_t)c.irand(0, 1);
        uint32_t timerMs = s.lastTick + (uint32_t)c.irand(-2000, 200000);
        int cheat = c.irand(0, 7);
        seedBoth(s, timerMs, cheat);
        switch (c.irand(0, 6)) {
        case 0: { uint8_t h = (uint8_t)c.irand(0, 255), m = (uint8_t)c.irand(0, 255),
                         d = (uint8_t)c.irand(0, 255);
                  oSet(h, m, d); rSet(h, m, d); break; }
        case 1: oNorm(); rNorm(); break;
        case 2: oUpd(); rUpd(); break;
        case 3: oStore(); rStore(); break;
        case 4: oRestore(); rRestore(); break;
        case 5: { uint32_t f = (uint32_t)c.irand(0, 2);
                  oOffset(f); rOffset(f); break; }
        default: { uint32_t per = urand(c); oInit(per); rInit(per); break; }
        }
        compareSnap("CClock random op");
    }
    oCheat[0x12] = rCheat[0x12] = oCheat[0x3F] = rCheat[0x3F] =
        oCheat[0x40] = rCheat[0x40] = 0;
}

DT_TEST(core, util_timer_state,
        "_ZN6CTimer10InitialiseEv",
        "_ZN6CTimer8ShutdownEv",
        "_ZN6CTimer6UpdateEv",
        "_ZN6CTimer15UpdateVariablesEf",
        "_ZN6CTimer7SuspendEv",
        "_ZN6CTimer6ResumeEv",
        "_ZN6CTimer23GetCyclesPerMillisecondEv",
        "_ZN6CTimer17GetCyclesPerFrameEv",
        "_ZN6CTimer4StopEv",
        "_ZN6CTimer21GetIsSlowMotionActiveEv",
        "_ZN6CTimer14StartUserPauseEv",
        "_ZN6CTimer12EndUserPauseEv") {
    TimerVoidFn oInit, rInit, oShutdown, rShutdown, oUpdate, rUpdate;
    TimerVoidFn oSuspend, rSuspend, oResume, rResume, oStop, rStop;
    TimerVoidFn oStartPause, rStartPause, oEndPause, rEndPause;
    TimerVarFn oVar, rVar;
    TimerU32Fn oCycMs, rCycMs, oCycFrame, rCycFrame, oCurrCyc, rCurrCyc;
    TimerBoolFn oSlow, rSlow;
    if (!c.pair("_ZN6CTimer10InitialiseEv", oInit, rInit)) return;
    if (!c.pair("_ZN6CTimer8ShutdownEv", oShutdown, rShutdown)) return;
    if (!c.pair("_ZN6CTimer6UpdateEv", oUpdate, rUpdate)) return;
    if (!c.pair("_ZN6CTimer15UpdateVariablesEf", oVar, rVar)) return;
    if (!c.pair("_ZN6CTimer7SuspendEv", oSuspend, rSuspend)) return;
    if (!c.pair("_ZN6CTimer6ResumeEv", oResume, rResume)) return;
    if (!c.pair("_ZN6CTimer23GetCyclesPerMillisecondEv", oCycMs, rCycMs)) return;
    if (!c.pair("_ZN6CTimer17GetCyclesPerFrameEv", oCycFrame, rCycFrame)) return;
    if (!c.pair("_ZN6CTimer4StopEv", oStop, rStop)) return;
    if (!c.pair("_ZN6CTimer21GetIsSlowMotionActiveEv", oSlow, rSlow)) return;
    if (!c.pair("_ZN6CTimer14StartUserPauseEv", oStartPause, rStartPause)) return;
    if (!c.pair("_ZN6CTimer12EndUserPauseEv", oEndPause, rEndPause)) return;
    // Jam asli: hanya toleransi, tidak masuk daftar DT_TEST.
    if (!c.pair("_ZN6CTimer22GetCurrentTimeInCyclesEv", oCurrCyc, rCurrCyc)) return;

    TimerPtrs po, pr;
    if (!resolveTimer(c, po, pr)) return;
    TimerDef *oDef, *rDef;
    if (!dataPair(c, "timerDef", oDef, rDef)) return;
    uint8_t *oSnap, *rSnap;
    if (!dataPair(c, "_ZN10CSpecialFX15bSnapShotActiveE", oSnap, rSnap)) return;

    TimerState base;
    base.timeMs = 100000; base.timeNonClipped = 100000; base.timePause = 100000;
    base.prev = 99980; base.pPrev = 99960; base.ppPrev = 99940;
    base.pppPrev = 99920; base.prevNonClipped = 99980;
    base.timeScale = 1.0f; base.slowScale = -1.0f; base.timeStep = 1.0f;
    base.timeStepNonClipped = 1.0f; base.oldTimeStep = 1.0f; base.fps = 50.0f;
    base.frameCounter = 5000;

    auto seedBoth = [&](const TimerState& s, uint32_t cyclesPerMs, int snap) {
        seedTimer(po, s); seedTimer(pr, s);
        oDef->fn = &fakeTimerFn; rDef->fn = &fakeTimerFn;
        oDef->cyclesPerMs = cyclesPerMs; rDef->cyclesPerMs = cyclesPerMs;
        *oSnap = *rSnap = (uint8_t)snap;
    };
    auto compareSnap = [&](const char* what) {
        TimerState so = snapTimer(po), sr = snapTimer(pr);
        c.expectMem(&so, &sr, sizeof so, what);
    };

    // Initialise dari state sampah (ms_fTimeStepNonClipped tidak di-reset
    // asli; di-seed sama jadi tetap terbanding). fn hasil: non-null saja
    // (alamat orig vs rev memang beda).
    {
        TimerState junk = base;
        junk.timeMs = 0xDEADBEEF; junk.timeScale = 7.5f; junk.fps = -3;
        junk.userPause = 1; junk.codePause = 1; junk.slowActive = 1;
        junk.frameCounter = 999;
        seedBoth(junk, 777, 0);
        oInit(); rInit();
        compareSnap("CTimer::Initialise state");
        c.check(oDef->fn != nullptr && rDef->fn != nullptr, "Initialise timerFn set");
        c.expectEq<uint32_t>(oDef->cyclesPerMs, rDef->cyclesPerMs,
                             "Initialise cyclesPerMs");
        c.expectEq<uint32_t>(oCycMs(), rCycMs(), "GetCyclesPerMillisecond init");
        c.expectEq<uint32_t>(oCycFrame(), rCycFrame(), "GetCyclesPerFrame init");
        c.check(oSlow() == rSlow(), "GetIsSlowMotionActive init");
    }
    // Sinkronkan oldTimerValue file-local kedua sisi ke g_fakeNow.
    g_fakeNow = 1000000000ull;
    seedBoth(base, 1000, 0);
    oUpdate(); rUpdate(); // pemanasan, tidak dibandingkan

    // UpdateVariables: nilai elapsed, pause, snapshot, cyclesPerMs.
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();
    const float elapsedVals[] = {0, 1, 999, 1000, 10000, 20000, 300000,
                                 1000000, 1e9f, -1000, -1e9f, nan, inf, -inf};
    for (float e : elapsedVals) {
        for (int pause : {0, 1}) {
            for (int snap : {0, 1}) {
                if (e != e && (pause || snap)) continue; // NaN step tak ter-floor
                TimerState s = base;
                s.userPause = (uint8_t)pause;
                seedBoth(s, 1000, snap);
                oVar(e); rVar(e);
                compareSnap("UpdateVariables");
            }
        }
    }
    for (uint32_t cpm : {0u, 1u, 7u, 100000u}) {
        seedBoth(base, cpm, 0);
        oVar(20000); rVar(20000);
        compareSnap("UpdateVariables cyclesPerMs");
    }
    // GetCyclesPerFrame/Millisecond dari cyclesPerMs ter-seed.
    for (uint32_t cpm : {0u, 1u, 7u, 1000u, 123456u, 0xFFFFFFFFu}) {
        seedBoth(base, cpm, 0);
        c.expectEq<uint32_t>(oCycMs(), rCycMs(), "GetCyclesPerMillisecond");
        c.expectEq<uint32_t>(oCycFrame(), rCycFrame(), "GetCyclesPerFrame");
    }
    // GetIsSlowMotionActive membaca ms_fTimeScale.
    for (float ts : {0.0f, 0.5f, 0.999f, 1.0f, 1.001f, -1.0f, nan, inf}) {
        TimerState s = base; s.timeScale = ts;
        seedBoth(s, 1000, 0);
        c.check(oSlow() == rSlow(), "GetIsSlowMotionActive");
    }
    // Start/EndUserPause + Stop (rantai previous).
    seedBoth(base, 1000, 0);
    oStartPause(); rStartPause(); compareSnap("StartUserPause");
    oEndPause(); rEndPause(); compareSnap("EndUserPause");
    oStop(); rStop(); compareSnap("CTimer::Stop");

    // Update deterministik: majukan fake clock, bandingkan penuh.
    // (Stop di atas mematikan running; Update menyalakannya lagi.)
    for (uint64_t adv : {0ull, 1ull, 999ull, 1000ull, 16666ull, 20000ull,
                         300000ull, 5000000ull}) {
        seedBoth(base, 1000, 0);
        g_fakeNow += adv;
        oUpdate(); rUpdate();
        compareSnap("CTimer::Update fake clock");
    }
    // Update saat pause (game time beku, PauseMode jalan).
    {
        TimerState s = base; s.userPause = 1;
        seedBoth(s, 1000, 0);
        g_fakeNow += 50000;
        oUpdate(); rUpdate();
        compareSnap("CTimer::Update paused");
        s.userPause = 0; s.codePause = 1;
        seedBoth(s, 1000, 0);
        g_fakeNow += 50000;
        oUpdate(); rUpdate();
        compareSnap("CTimer::Update code-paused");
    }
    // Suspend/Resume bersarang: span tersuspend tidak jadi elapsed.
    {
        seedBoth(base, 1000, 0);
        oSuspend(); rSuspend();
        oSuspend(); rSuspend();
        g_fakeNow += 4000000;
        oResume(); rResume();       // depth 2->1, belum fold
        g_fakeNow += 1000000;
        oResume(); rResume();       // depth 1->0, fold total
        g_fakeNow += 20000;
        oUpdate(); rUpdate();
        compareSnap("Suspend/Resume nested");
    }
    // Shutdown: sesudahnya Suspend/Resume harus no-op (span jadi elapsed).
    {
        seedBoth(base, 1000, 0);
        oShutdown(); rShutdown();
        oSuspend(); rSuspend();
        g_fakeNow += 5000000;
        oResume(); rResume();
        g_fakeNow += 20000;
        oUpdate(); rUpdate();       // running nyala lagi di sini
        compareSnap("Shutdown gates Suspend/Resume");
    }
    // GetCurrentTimeInCycles: jam asli, toleransi 2 detik (tak dikreditkan).
    {
        uint32_t o = oCurrCyc(), r = rCurrCyc();
        int32_t diff = (int32_t)(o - r);
        c.check(diff >= -2000000 && diff <= 2000000,
                "GetCurrentTimeInCycles tolerance");
    }
    // Acak: seed acak + op acak; state file-local (old/depth/running)
    // berevolusi simetris karena urutan op kedua sisi identik dan
    // timerFunction selalu fake yang sama.
    for (int i = 0; i < 300; ++i) {
        TimerState s;
        s.timeMs = urand(c) % 100000000;
        s.timeNonClipped = s.timeMs + (uint32_t)c.irand(0, 1000);
        s.timePause = s.timeMs;
        s.prev = s.timeMs - 20; s.pPrev = s.timeMs - 40;
        s.ppPrev = s.timeMs - 60; s.pppPrev = s.timeMs - 80;
        s.prevNonClipped = s.timeNonClipped - (uint32_t)c.irand(1, 100);
        s.timeScale = c.frand(0, 2);
        s.slowScale = c.frand(-2, 2);
        s.timeStep = c.frand(0, 3);
        s.timeStepNonClipped = c.frand(0, 3);
        s.oldTimeStep = c.frand(0, 3);
        s.fps = c.frand(0, 240);
        s.frameCounter = urand(c);
        s.userPause = (uint8_t)c.irand(0, 1);
        s.codePause = (uint8_t)c.irand(0, 1);
        s.slowActive = (uint8_t)c.irand(0, 1);
        s.skipFrame = (uint8_t)c.irand(0, 1);
        uint32_t cpm = c.irand(0, 3) == 0 ? 1000 : (uint32_t)c.irand(1, 100000);
        seedBoth(s, cpm, c.irand(0, 1));
        g_fakeNow += (uint64_t)c.irand(0, 100000);
        switch (c.irand(0, 7)) {
        case 0: oUpdate(); rUpdate(); break;
        case 1: { float e = c.frand(-100000, 1000000); oVar(e); rVar(e); break; }
        case 2: oSuspend(); rSuspend(); break;
        case 3: oResume(); rResume(); break;
        case 4: oStop(); rStop(); break;
        case 5: oShutdown(); rShutdown(); break;
        case 6: oStartPause(); rStartPause(); break;
        default: oEndPause(); rEndPause(); break;
        }
        compareSnap("CTimer random op");
    }
    *oSnap = *rSnap = 0;
}

DT_TEST(core, util_filemgr_path_cd,
        "_ZN8CFileMgr9ChangeDirEPKc",
        "_ZN8CFileMgr6SetDirEPKc",
        "_ZN8CFileMgr17SetDirMyDocumentsEv",
        "_ZN8CFileMgr8OpenFileEPKcS1_",
        "_ZN8CFileMgr20OpenFileForAppendingEPKc",
        "_ZN8CFileMgr4SeekEyii",
        "_ZN8CFileMgr12InitCdSystemEv",
        "_ZN8CFileMgr6InitCdEv",
        "_ZN8CFileMgr17GetErrorReadWriteEy",
        "_ZN8CFileMgr10GetCdErrorEv",
        "_ZN8CFileMgr16GetCdErrorStringEi",
        "_ZN8CFileMgr9GetCdFileEPKcRjS2_",
        "_ZN8CFileMgr6ReadCdEjPcj",
        "_ZN8CFileMgr6SyncCdEv") {
    DirFn oChange, rChange, oSetDir, rSetDir;
    VoidFn oSetDocs, rSetDocs, oInitCdSys, rInitCdSys, oInitCd, rInitCd;
    OpenFn oOpen, rOpen;
    Open1Fn oOpenApp, rOpenApp;
    SeekFn oSeek, rSeek;
    Int1Fn oErrRW, rErrRW;
    IntFn oCdErr, rCdErr, oSyncCd, rSyncCd;
    CdErrStrFn oCdStr, rCdStr;
    CdFileFn oCdFile, rCdFile;
    ReadCdFn oReadCd, rReadCd;
    if (!c.pair("_ZN8CFileMgr9ChangeDirEPKc", oChange, rChange)) return;
    if (!c.pair("_ZN8CFileMgr6SetDirEPKc", oSetDir, rSetDir)) return;
    if (!c.pair("_ZN8CFileMgr17SetDirMyDocumentsEv", oSetDocs, rSetDocs)) return;
    if (!c.pair("_ZN8CFileMgr8OpenFileEPKcS1_", oOpen, rOpen)) return;
    if (!c.pair("_ZN8CFileMgr20OpenFileForAppendingEPKc", oOpenApp, rOpenApp)) return;
    if (!c.pair("_ZN8CFileMgr4SeekEyii", oSeek, rSeek)) return;
    if (!c.pair("_ZN8CFileMgr12InitCdSystemEv", oInitCdSys, rInitCdSys)) return;
    if (!c.pair("_ZN8CFileMgr6InitCdEv", oInitCd, rInitCd)) return;
    if (!c.pair("_ZN8CFileMgr17GetErrorReadWriteEy", oErrRW, rErrRW)) return;
    if (!c.pair("_ZN8CFileMgr10GetCdErrorEv", oCdErr, rCdErr)) return;
    if (!c.pair("_ZN8CFileMgr16GetCdErrorStringEi", oCdStr, rCdStr)) return;
    if (!c.pair("_ZN8CFileMgr9GetCdFileEPKcRjS2_", oCdFile, rCdFile)) return;
    if (!c.pair("_ZN8CFileMgr6ReadCdEjPcj", oReadCd, rReadCd)) return;
    if (!c.pair("_ZN8CFileMgr6SyncCdEv", oSyncCd, rSyncCd)) return;

    char *oDir, *rDir, *oRoot, *rRoot;
    int32_t *oArea, *rArea;
    if (!dataPair(c, "_ZN8CFileMgr10ms_dirNameE", oDir, rDir)) return;
    if (!dataPair(c, "_ZN8CFileMgr14ms_rootDirNameE", oRoot, rRoot)) return;
    if (!dataPair(c, "_ZN8CFileMgr12fileDataAreaE", oArea, rArea)) return;

    auto seedBoth = [&](const char* root, const char* dir, int32_t area) {
        std::memset(oDir, 0, 128); std::memset(rDir, 0, 128);
        std::memset(oRoot, 0, 128); std::memset(rRoot, 0, 128);
        std::strcpy(oRoot, root); std::strcpy(rRoot, root);
        std::strcpy(oDir, dir); std::strcpy(rDir, dir);
        *oArea = area; *rArea = area;
    };
    auto compareSnap = [&](const char* what) {
        c.expectMem(oDir, rDir, 128, what);
        c.expectMem(oRoot, rRoot, 128, what);
        c.expectEq<int>(*oArea, *rArea, what);
    };

    // SetDir/ChangeDir dari berbagai root (total path dijaga < 110
    // agar buffer 128 asli tidak overflow).
    const char* roots[] = {"", "ROOT\\", "C:\\games\\gtasa\\", "data"};
    const char* dirs[] = {"", "data", "data\\", "models\\txd", "\\abs",
                          "\\", "a", "UPPER_case-1.2", "data/models",
                          "trailing\\\\", ".", ".."};
    for (const char* root : roots) {
        for (const char* d : dirs) {
            seedBoth(root, "seed\\", 9);
            oSetDir(d); rSetDir(d);
            compareSnap("CFileMgr::SetDir");
            seedBoth(root, "seed\\", 9);
            oChange(d); rChange(d);
            compareSnap("CFileMgr::ChangeDir");
        }
    }
    // Urutan beruntun (state berevolusi; SetDirMyDocuments mengubah area,
    // ChangeDir/SetDir mengembalikannya ke 0).
    {
        seedBoth("ROOT\\", "", 0);
        const char* seq[] = {"data", "maps", "\\models", "txd\\", "", "anim"};
        for (const char* d : seq) {
            oChange(d); rChange(d);
            compareSnap("ChangeDir sequence");
        }
        oSetDocs(); rSetDocs(); compareSnap("SetDirMyDocuments");
        oChange("x"); rChange("x"); compareSnap("ChangeDir after docs");
        oSetDocs(); rSetDocs(); compareSnap("SetDirMyDocuments again");
        oSetDir("fresh"); rSetDir("fresh"); compareSnap("SetDir after docs");
    }
    // Acak: komponen path aman, jaga panjang.
    const char* comps[] = {"data", "models", "txd", "a", "long_name-1.2",
                           "UPPER", "maps\\LA", "anim\\ped"};
    for (int i = 0; i < 200; ++i) {
        seedBoth(c.irand(0, 1) ? "ROOT\\" : "", "", c.irand(0, 1));
        for (int step = 0; step < 6; ++step) {
            if (std::strlen(oDir) > 90) { oSetDir(""); rSetDir(""); }
            const char* d = comps[c.irand(0, 7)];
            char buf[64];
            std::snprintf(buf, sizeof buf, "%s%s%s",
                          c.irand(0, 3) == 0 ? "\\" : "", d,
                          c.irand(0, 2) == 0 ? "\\" : "");
            if (c.irand(0, 1)) { oChange(buf); rChange(buf); }
            else { oSetDir(buf); rSetDir(buf); }
            compareSnap("CFileMgr path random");
        }
    }
    // Jalur murni tanpa OS: OpenFile menolak mode 'a' (quirk asli,
    // membuat OpenFileForAppending selalu gagal), Seek whence invalid.
    for (const char* mode : {"a", "ab", "append", "a+"}) {
        c.check(oOpen("file.dat", mode) == rOpen("file.dat", mode),
                "OpenFile mode-a reject");
        c.check(oOpen("file.dat", mode) == 0, "OpenFile mode-a is zero");
    }
    for (const char* name : {"", "x", "data\\file.dat"}) {
        c.check(oOpenApp(name) == rOpenApp(name), "OpenFileForAppending");
        c.check(oOpenApp(name) == 0, "OpenFileForAppending is zero");
    }
    for (int whence : {3, -1, 100, -100}) {
        c.check(oSeek(0, 0, whence) == rSeek(0, 0, whence), "Seek invalid whence");
        c.check(oSeek(0xDEAD, 123, whence) == rSeek(0xDEAD, 123, whence),
                "Seek invalid whence handle");
    }
    // CD stub: return persis, out-param/buffer tak disentuh.
    oInitCdSys(); rInitCdSys();
    oInitCd(); rInitCd();
    c.check(true, "InitCdSystem/InitCd call");
    for (unsigned long long h : {0ull, 1ull, 0xDEADBEEFull})
        c.expectEq<int>(oErrRW(h), rErrRW(h), "GetErrorReadWrite");
    c.expectEq<int>(oCdErr(), rCdErr(), "GetCdError");
    c.expectEq<int>(oSyncCd(), rSyncCd(), "SyncCd");
    for (int e : {0, 1, -1, 999}) {
        const char* os = oCdStr(e);
        const char* rs = rCdStr(e);
        c.check((os == nullptr) == (rs == nullptr), "GetCdErrorString null-ness");
        if (os && rs) c.check(std::strcmp(os, rs) == 0, "GetCdErrorString text");
    }
    for (const char* name : {"", "file.dat", "models\\x.dff"}) {
        uint32_t oOff = 111, oSize = 222, rOff = 111, rSize = 222;
        int orc = oCdFile(name, oOff, oSize);
        int rrc = rCdFile(name, rOff, rSize);
        c.expectEq<int>(orc, rrc, "GetCdFile rc");
        c.expectEq<uint32_t>(oOff, rOff, "GetCdFile offset untouched");
        c.expectEq<uint32_t>(oSize, rSize, "GetCdFile size untouched");
    }
    for (uint32_t off : {0u, 1u, 0xFFFFFFFFu}) {
        char ob[32], rb[32];
        std::memset(ob, 0x5A, sizeof ob); std::memset(rb, 0x5A, sizeof rb);
        c.expectEq<int>(oReadCd(off, ob, sizeof ob), rReadCd(off, rb, sizeof rb),
                        "ReadCd rc");
        c.expectMem(ob, rb, sizeof ob, "ReadCd buffer untouched");
    }
}
