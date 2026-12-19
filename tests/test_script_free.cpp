// Host tests for the Control/script*.cpp free functions
// (ScriptFree, reversed, not device-verified). Strong out-of-line
// stubs for external symbols (weak until the batch30 dedupe:
// IsVecIn2dAngledArea's sole definition moved to Script12Free.cpp,
// and pulling that TU from the archive also pulls the real
// GetRadian/DrawDebug/CSprite2d-dtor/... members, which override
// weak stubs; strong stubs in this object win under
// --allow-multiple-definition, as in test_script12_free.cpp),
// inert stubs for the not-yet-reversed ones (OS_ScreenGetWidth/
// Height, ledger unmapped at writing). No libc/libm/std::/new/
// delete/vtable/typeinfo stubs: sinf/cosf/sqrtf are the real
// ones.

#undef NDEBUG
#include "../source/game/Core/ScriptFree.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

static std::vector<std::string> log_;
static void Log(const std::string& name) { log_.push_back(name); }
static bool LogEq(std::vector<std::string> want) {
    if (log_ == want)
        return true;
    std::printf("log mismatch:\n got:");
    for (auto& s : log_)
        std::printf(" %s", s.c_str());
    std::printf("\n want:");
    for (auto& s : want)
        std::printf(" %s", s.c_str());
    std::printf("\n");
    return false;
}

// ---- external storage (data symbols, defined here) ----
alignas(16) char g_scriptSprites[1024]
    asm("_ZN11CTheScripts13ScriptSpritesE");
uint8 g_dbgFlag asm("_ZN11CTheScripts7DbgFlagE");
int32 g_multiScriptArray[200]
    asm("_ZN11CTheScripts16MultiScriptArrayE");
uint16 g_numExclusive
    asm("_ZN11CTheScripts31NumberOfExclusiveMissionScriptsE");
uint8 g_alreadyRunning
    asm("_ZN11CTheScripts29bAlreadyRunningAMissionScriptE");
alignas(16) uint8 g_scriptSpace[339000]
    asm("_ZN11CTheScripts11ScriptSpaceE");
uint8 g_missionPack asm("_ZN5CGame16bMissionPackGameE");
struct RsGlobalView {
    char pad00[8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
    char pad10[0x50 - 0x10];
};
RsGlobalView g_rsGlobal asm("RsGlobal");

// ---- controllable stub state ----
static std::vector<int32> ctlWidths, ctlHeights;
static std::size_t ctlWidthIdx, ctlHeightIdx;
static float ctlAngle;
static float ctlDrawArgs[8];
static char fakeScript[0x130];
static void* ctlStartArg;
static long ctlSeekOffset;
static void* ctlReadBuf;
static int32 ctlReadSize;

// ---- strong inert stubs: not-yet-reversed externals ----
int32 stubScreenWidth() asm("_Z17OS_ScreenGetWidthv");
int32 stubScreenWidth() {
    Log("Width");
    return ctlWidths[ctlWidthIdx++];
}
int32 stubScreenHeight() asm("_Z18OS_ScreenGetHeightv");
int32 stubScreenHeight() {
    Log("Height");
    return ctlHeights[ctlHeightIdx++];
}

// ---- strong stubs: reversed externals (see header) ----
static std::vector<int> dtorOrder;
void stubSpriteDtor(void* self)
    asm("_ZN9CSprite2dD1Ev");
void stubSpriteDtor(void* self) {
    dtorOrder.push_back(static_cast<int>(
        (static_cast<char*>(self) - g_scriptSprites) / 8));
}
float stubGetRadian(float x1, float y1,
                                          float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float stubGetRadian(float x1, float y1, float x2, float y2) {
    Log("GetRadian");
    CHECK_F(x1, 0.0f);
    CHECK_F(y2, 0.0f);
    (void)y1;
    (void)x2;
    return ctlAngle;
}
void stubDrawDebug(float a, float b, float c,
                                         float d, float e, float f,
                                         float g, float h)
    asm("_ZN11CTheScripts21DrawDebugAngledSquareEffffffff");
void stubDrawDebug(float a, float b, float c, float d, float e,
                   float f, float g, float h) {
    Log("DrawDebug");
    ctlDrawArgs[0] = a; ctlDrawArgs[1] = b; ctlDrawArgs[2] = c;
    ctlDrawArgs[3] = d; ctlDrawArgs[4] = e; ctlDrawArgs[5] = f;
    ctlDrawArgs[6] = g; ctlDrawArgs[7] = h;
}
void stubSuspend()
    asm("_ZN6CTimer7SuspendEv");
void stubSuspend() { Log("Suspend"); }
void stubResume()
    asm("_ZN6CTimer6ResumeEv");
void stubResume() { Log("Resume"); }
void stubChangeDir(const char* dir)
    asm("_ZN8CFileMgr9ChangeDirEPKc");
void stubChangeDir(const char* dir) {
    Log(std::string("ChangeDir:") + dir);
}
void stubSetDir(const char* dir)
    asm("_ZN8CFileMgr6SetDirEPKc");
void stubSetDir(const char* dir) {
    Log(std::string("SetDir:") + dir);
}
unsigned long long stubOpenFile(
    const char* name, const char* mode)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
unsigned long long stubOpenFile(
    const char* name, const char* mode) {
    Log(std::string("OpenFile:") + name + "," + mode);
    return 42;
}
bool stubSeek(unsigned long long file,
                                    int32 offset, int32 whence)
    asm("_ZN8CFileMgr4SeekEyii");
bool stubSeek(unsigned long long file,
                                    int32 offset, int32 whence) {
    Log("Seek");
    CHECK(file == 42);
    CHECK(whence == 0);
    ctlSeekOffset = offset;
    return true;
}
int32 stubReadBytes(unsigned long long file,
                                          char* buf, int32 size)
    asm("_ZN8CFileMgr9ReadBytesEyPci");
int32 stubReadBytes(unsigned long long file,
                                          char* buf, int32 size) {
    Log("ReadBytes");
    CHECK(file == 42);
    ctlReadBuf = buf;
    ctlReadSize = size;
    return size;
}
int32 stubCloseFile(unsigned long long file)
    asm("_ZN8CFileMgr9CloseFileEy");
int32 stubCloseFile(unsigned long long file) {
    Log("CloseFile");
    CHECK(file == 42);
    return 0;
}
void stubWipe()
    asm("_ZN11CTheScripts39WipeLocalVariableMemoryForMissionScriptEv");
void stubWipe() { Log("Wipe"); }
void* stubStartNewScript(uint8* ip)
    asm("_ZN11CTheScripts14StartNewScriptEPh");
void* stubStartNewScript(uint8* ip) {
    Log("StartNewScript");
    ctlStartArg = ip;
    return fakeScript;
}
void stubClearSkip(bool arg)
    asm("_ZN10CGameLogic9ClearSkipEb");
void stubClearSkip(bool arg) {
    Log(arg ? "ClearSkip:1" : "ClearSkip:0");
}

extern "C" int wave_br_scriptfree_anchor;
int main() {
    if (wave_br_scriptfree_anchor != 1) return 99;
    // ---- array dtors ----
    ScriptFreeGlobalArrayDtor();
    ScriptFreeGlobalArrayDtor10();
    ScriptFreeGlobalArrayDtor12();
    CHECK(dtorOrder.size() == 128);
    bool reverse = dtorOrder.size() == 128;
    for (int i = 0; i < 128 && reverse; i++)
        reverse = dtorOrder[i] == 127 - i;
    CHECK(reverse);

    // ---- CorrectAspect ----
    g_rsGlobal.maximumWidth = 1280;  // scaleX 2
    g_rsGlobal.maximumHeight = 896;  // scaleY 2
    // First pair discarded, second gives aspect, third offset.
    ctlWidths = {111, 1920, 1920};
    ctlHeights = {222, 1080, 1080};
    ctlWidthIdx = ctlHeightIdx = 0;
    log_.clear();
    float x = 100.0f, y = 50.0f, sx = 10.0f, sy = 20.0f;
    CorrectAspect(x, y, sx, sy);
    CHECK(LogEq({"Width", "Height", "Width", "Height", "Width",
                 "Height"}));
    // aspect = (4/3) / (1920/1080) = 0.75
    CHECK_F(sx, 10.0f * 2.0f * 0.75f);
    CHECK_F(sy, 40.0f);
    // x = 0.75*100*2 + (1920 - 4*1080/3)/2 = 150 + 240
    CHECK_F(x, 390.0f);
    CHECK_F(y, 100.0f);

    // Narrower than 4:3: unsigned offset wraps huge (quirk).
    ctlWidths = {800, 800, 800};
    ctlHeights = {1080, 1080, 1080};
    ctlWidthIdx = ctlHeightIdx = 0;
    x = 0.0f; y = 0.0f; sx = 0.0f; sy = 0.0f;
    CorrectAspect(x, y, sx, sy);
    CHECK(x > 1.0e9f);

    // ---- IsVecIn2dAngledArea ----
    // Segment (0,0)->(10,0), depth 10; angle stub -pi/2 makes
    // the extrusion direction (sin 0, -cos 0) = (0,-1).
    ctlAngle = -1.5707964f;
    g_dbgFlag = 0;
    auto in2d = [](float px, float py) {
        CVector v(px, py, 0.0f);
        return IsVecIn2dAngledArea(v, 0.0f, 0.0f, 10.0f, 0.0f,
                                   10.0f);
    };
    CHECK(in2d(5.0f, -5.0f));
    CHECK(!in2d(5.0f, 5.0f));
    CHECK(!in2d(11.0f, -5.0f));
    CHECK(!in2d(-1.0f, -5.0f));
    CHECK(!in2d(5.0f, -11.0f));
    CHECK(in2d(0.0f, 0.0f));       // inclusive boundaries
    CHECK(in2d(10.0f, -10.0f));
    // Degenerate segment: dx forced to 1, dy stays 0 (quirk),
    // so the origin column still tests inside.
    {
        CVector v(0.0f, -5.0f, 0.0f);
        CHECK(IsVecIn2dAngledArea(v, 0.0f, 0.0f, 0.0f, 0.0f,
                                  10.0f));
        CVector w(1.0f, -5.0f, 0.0f);
        CHECK(!IsVecIn2dAngledArea(w, 0.0f, 0.0f, 0.0f, 0.0f,
                                   10.0f));
    }
    // Angle normalisation: +4pi of turns changes nothing.
    ctlAngle = -1.5707964f + 4.0f * 6.2831855f;
    CHECK(in2d(5.0f, -5.0f));
    ctlAngle = -1.5707964f - 4.0f * 6.2831855f;
    CHECK(in2d(5.0f, -5.0f));
    ctlAngle = -1.5707964f;
    // Debug draw happens inside or outside when DbgFlag set.
    g_dbgFlag = 1;
    log_.clear();
    CHECK(!in2d(5.0f, 5.0f));
    CHECK(LogEq({"GetRadian", "DrawDebug"}));
    const float wantDraw[8] = {0, 0, 10, 0, 10, -10, 0, -10};
    for (int i = 0; i < 8; i++)
        CHECK_F(ctlDrawArgs[i], wantDraw[i]);
    g_dbgFlag = 0;

    // ---- IsVecIn3dAngledArea ----
    auto in3d = [](float px, float py, float pz) {
        CVector v(px, py, pz);
        return IsVecIn3dAngledArea(v, 0.0f, 0.0f, 5.0f, 10.0f,
                                   0.0f, -5.0f, 10.0f);
    };
    CHECK(in3d(5.0f, -5.0f, 0.0f));
    CHECK(in3d(5.0f, -5.0f, 5.0f));   // inclusive, swapped z
    CHECK(in3d(5.0f, -5.0f, -5.0f));
    CHECK(!in3d(5.0f, -5.0f, 5.1f));
    CHECK(!in3d(5.0f, -5.0f, -5.1f));
    CHECK(!in3d(5.0f, 5.0f, 0.0f));   // 2d test still applies
    CHECK(in3d(5.0f, -5.0f, NAN));    // NaN z passes (quirk)

    // ---- LoadMissionScript ----
    std::memset(fakeScript, 0, sizeof(fakeScript));
    g_multiScriptArray[2] = 12345;
    g_numExclusive = 0;
    g_missionPack = 0;
    g_alreadyRunning = 0;
    log_.clear();
    LoadMissionScript(2);
    CHECK(LogEq({"Suspend", "ChangeDir:\\", "SetDir:",
                 "OpenFile:data\\script\\mainV1.scm,rb", "Seek",
                 "ReadBytes", "CloseFile", "Wipe",
                 "StartNewScript", "ClearSkip:0", "Resume"}));
    CHECK(ctlSeekOffset == 12345);
    CHECK(ctlReadBuf == g_scriptSpace + 0x41EB0);
    CHECK(ctlReadSize == 0x1D88);
    CHECK(ctlStartArg == g_scriptSpace + 0x41EB0);
    CHECK(*reinterpret_cast<uint8**>(fakeScript + 0x18) ==
          g_scriptSpace + 0x41EB0);
    CHECK(fakeScript[0x116] == 1);
    CHECK(fakeScript[0x12C] == 1);
    CHECK(g_alreadyRunning == 1);

    // Exclusive scripts: index remapped 65535-index.
    g_numExclusive = 1;
    g_alreadyRunning = 0;
    log_.clear();
    LoadMissionScript(65533); // -> MultiScriptArray[2]
    CHECK(ctlSeekOffset == 12345);
    CHECK(g_alreadyRunning == 1);

    // Exclusive scripts: index < -3 returns before anything.
    log_.clear();
    LoadMissionScript(-4);
    CHECK(log_.empty());

    // Signed read: 0xFFFF is -1, so no remap/early return.
    g_numExclusive = 0xFFFF;
    log_.clear();
    LoadMissionScript(2);
    CHECK(ctlSeekOffset == 12345);

    // Mission-pack game: no load, but timer/dir still touched.
    g_numExclusive = 0;
    g_missionPack = 1;
    g_alreadyRunning = 0;
    log_.clear();
    LoadMissionScript(2);
    CHECK(LogEq({"Suspend", "ChangeDir:\\", "SetDir:", "Resume"}));
    CHECK(g_alreadyRunning == 0);

    if (failures == 0)
        std::printf("test_script_free: all checks passed\n");
    return failures ? 1 : 0;
}
