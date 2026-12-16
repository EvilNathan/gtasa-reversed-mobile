// Host tests for MobileMenuFree (source/game/HUD/
// MobileMenuFree.cpp).
// Build:
//   g++ -std=c++17 -Wall -Wextra -O2 -Isource
//       tests/test_mobile_menu_free.cpp
//       source/game/HUD/MobileMenuFree.cpp
//       -o /tmp/test_mobile_menu_free
// Stubs for already-reversed classes (MobileMenu,
// TextureDatabaseRuntime, CHID, CAudioEngine, CFont,
// CLocalisation) are weak out-of-line definitions; the rest
// (OSWrapper, ZIP, RwTextureDestroy, LIB_KeyboardState,
// Menu_DrawLoadScreen/Menu_RetryMission) are strong test
// doubles. No libc/libm/std/new/delete/vtable stubs.
#include "../source/game/HUD/MobileMenuFree.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

static int failures = 0;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.01f)
#define WEAK __attribute__((weak))

// ---- stub state ------------------------------------------------------------
static bool stubAmazon = false, stubGerman = false;
static std::string stubDownloaded; // "name;" list for IsDownloaded
static std::string lastCmd, lastArg, lastRatePackage;
static int32 stubStateQueue[8];
static int stubStateCount = 0, stubStateIndex = 0;
static int32 stubBytes = 0;
static int cntSleep, cntLaunch, cntZipCreate, cntZipAdd;
static int cntTexLoad, cntReportEvent, lastReportEvent;
static int cntAudioInit, cntUpdateDownload, lastUpdatePercent;
static bool lastUpdateFinished;
static int cntInitSignedOut, cntDrawLoad, cntRetry, cntDestroyTex;
static int cntFontScale;
static float stubFontScale, stubFontHeight = 20.0f;
static uint32 stubTimeMS = 1000;
static double stubTimeAccurate = 100.0;
static int32 stubKeyboardState = 1;
static int32 stubFileOpenResult = 0, stubFileSize = 0;
static bool hidImpl[128], hidReleased[128], hidPressed[128];
static bool hidNeg[128], hidPos[128];
static RwTexture stubTexture;
static void* stubLaunchFunc;

// ---- globals ---------------------------------------------------------------
alignas(16) uint8 stubRsGlobal[0x20] asm("RsGlobal");
RwOpenGLVertex stubMaVertices[8] asm("maVertices");
alignas(16) uint8 stubAudioEngine[0x100] asm("AudioEngine");
int32 stubLastDevice asm("lastDevice");
uint8 stubUseCloudSaves asm("UseCloudSaves");
int32 stubAllowMissionReplay asm("AllowMissionReplay");
MobileMenu gMobileMenu;
// File-statics of the TU under test (asm labels, see header).
extern int32 currentDownloadFile asm("_ZL19currentDownloadFile");
extern float fLastAnalogTime asm("_ZL15fLastAnalogTime");
extern bool bInputDialogActive asm("_ZL18bInputDialogActive");
extern void OnSelectKey(void*, int32)
    asm("_ZL11OnSelectKeyP12SelectScreeni");

static void SetScreen(int32 w, int32 h) {
    *reinterpret_cast<int32*>(stubRsGlobal + 8) = w;
    *reinterpret_cast<int32*>(stubRsGlobal + 0xC) = h;
}

// ---- weak stubs: already-reversed classes ----------------------------------
WEAK MobileMenu::MobileMenu() {
    std::memset(static_cast<void*>(this), 0, sizeof(*this));
}
WEAK CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
WEAK CRGBA::~CRGBA() {}
WEAK MobileMenu::~MobileMenu() {}
WEAK void MobileMenu::UpdateDownload(int32 percent, bool finished) {
    cntUpdateDownload++;
    lastUpdatePercent = percent;
    lastUpdateFinished = finished;
}
WEAK void MobileMenu::InitForSignedOut() { cntInitSignedOut++; }

#define EXT(ret, name, sym, args)                                          \
    extern "C" ret name args asm(sym);                                     \
    extern "C" ret name args
#define WEXT(ret, name, sym, args)                                         \
    extern "C" ret name args asm(sym);                                     \
    extern "C" WEAK ret name args

WEXT(void, TexDbLoad, "_ZN22TextureDatabaseRuntime4LoadEPKcb21TextureDatabaseFormat",
     (const char*, bool, int32)) {
    cntTexLoad++;
}
WEXT(RwTexture*, TexDbGetTexture,
     "_ZN22TextureDatabaseRuntime10GetTextureEPKc", (const char*)) {
    return &stubTexture;
}
WEXT(bool, CHIDImplements, "_ZN4CHID10ImplementsE10HIDMapping",
     (int32 m)) {
    return hidImpl[m];
}
WEXT(bool, CHIDIsReleased, "_ZN4CHID10IsReleasedE10HIDMapping",
     (int32 m)) {
    return hidReleased[m];
}
WEXT(bool, CHIDIsPressed, "_ZN4CHID9IsPressedE10HIDMappingPf",
     (int32 m, float*)) {
    return hidPressed[m];
}
WEXT(bool, CHIDIsPressedNegative,
     "_ZN4CHID17IsPressedNegativeE10HIDMapping", (int32 m)) {
    return hidNeg[m];
}
WEXT(bool, CHIDIsPressedPositive,
     "_ZN4CHID17IsPressedPositiveE10HIDMapping", (int32 m)) {
    return hidPos[m];
}
WEXT(void, AudioReport,
     "_ZN12CAudioEngine24ReportFrontendAudioEventEiff",
     (void*, int32 event, float, float)) {
    cntReportEvent++;
    lastReportEvent = event;
}
WEXT(void, AudioInitialise, "_ZN12CAudioEngine10InitialiseEv",
     (void*)) {
    cntAudioInit++;
}
WEXT(void, FontSetScale, "_ZN5CFont8SetScaleEf", (float s)) {
    cntFontScale++;
    stubFontScale = s;
}
WEXT(float, FontGetHeight, "_ZN5CFont9GetHeightEb", (bool)) {
    return stubFontHeight;
}
WEXT(uint8, GermanGame, "_ZN13CLocalisation10GermanGameEv", ()) {
    return stubGerman ? 1 : 0;
}

// ---- strong stubs: not yet reversed ----------------------------------------
EXT(bool, OSServiceAppCommand, "_Z20OS_ServiceAppCommandPKcS0_",
    (const char* cmd, const char* arg)) {
    lastCmd = cmd;
    lastArg = arg;
    if (!std::strcmp(cmd, "IsAmazonBuild"))
        return stubAmazon;
    if (!std::strcmp(cmd, "IsDownloaded")) {
        std::string name = std::string(arg).substr(
            0, std::string(arg).find(';'));
        return stubDownloaded.find(name + ";") !=
               std::string::npos;
    }
    return true;
}
EXT(int32, OSServiceAppCommandValue,
    "_Z25OS_ServiceAppCommandValuePKcS0_",
    (const char* cmd, const char*)) {
    if (!std::strcmp(cmd, "GetDownloadState")) {
        if (stubStateIndex < stubStateCount)
            return stubStateQueue[stubStateIndex++];
        return 3;
    }
    if (!std::strcmp(cmd, "GetDownloadBytes"))
        return stubBytes;
    return 7; // GetNetworkState
}
EXT(void, OSServiceRateApp, "_Z17OS_ServiceRateAppPKc",
    (const char* package)) {
    lastRatePackage = package;
}
EXT(int32, OSFileOpen,
    "_Z11OS_FileOpen14OSFileDataAreaPPvPKc16OSFileAccessType",
    (int32, void** file, const char*, int32)) {
    *file = reinterpret_cast<void*>(0x1234);
    return stubFileOpenResult;
}
EXT(int32, OSFileSize, "_Z11OS_FileSizePv", (void*)) {
    return stubFileSize;
}
EXT(void, OSFileClose, "_Z12OS_FileClosePv", (void*)) {}
EXT(void*, ZIPFileCreate, "_Z14ZIP_FileCreatePKc", (const char*)) {
    cntZipCreate++;
    return reinterpret_cast<void*>(0x5678);
}
EXT(void, ZIPAddStorage, "_Z14ZIP_AddStorageP7ZIPFile", (void*)) {
    cntZipAdd++;
}
EXT(uint32, OSTimeMS, "_Z9OS_TimeMSv", ()) { return stubTimeMS; }
EXT(double, OSTimeAccurate, "_Z15OS_TimeAccuratev", ()) {
    return stubTimeAccurate;
}
EXT(void, OSThreadSleep, "_Z14OS_ThreadSleepi", (int32 ms)) {
    CHECK(ms == 5000);
    cntSleep++;
}
EXT(void*, OSThreadLaunch,
    "_Z15OS_ThreadLaunchPFjPvES_jPKci16OSThreadPriority",
    (void* func, void*, uint32, const char* name, int32, int32)) {
    CHECK(!std::strcmp(name, "DownloadThread"));
    stubLaunchFunc = func;
    cntLaunch++;
    return nullptr;
}
EXT(void, RwTextureDestroy, "_Z16RwTextureDestroyP9RwTexture",
    (RwTexture*)) {
    cntDestroyTex++;
}
EXT(int32, LIBKeyboardState, "_Z17LIB_KeyboardState13OSKeyboardKey",
    (int32)) {
    return stubKeyboardState;
}
EXT(void, MenuDrawLoadScreen, "_Z19Menu_DrawLoadScreenbi",
    (bool a, int32 b)) {
    CHECK(!a && b == 30);
    cntDrawLoad++;
}
EXT(void, MenuRetryMission, "_Z17Menu_RetryMissionv", ()) {
    cntRetry++;
}

static void ResetDownload() {
    DownloadFileCount = 0;
    TotalDownloadSizeMB = TotalDownloadPayloadMB = 0;
    TotalSizeDownloadedMB = 0;
    needsAmazonDownload = false;
    CurrentDownloadingError = 0;
    sizeDownloadedMB = 0;
    currentDownloadFile = -1;
    for (int i = 0; i < 12; i++)
        AmazonDownloadFilenames[i].isDownloaded = false;
    stubDownloaded.clear();
    stubAmazon = false;
}

int main() {
    SetScreen(1920, 1080);
    stubLastDevice = 0;

    // SCSetCurrentLangauge / AllowNagScreen / trivial falses.
    SCSetCurrentLangauge("de");
    CHECK(lastCmd == "SetLocale" && lastArg == "de");
    CHECK(AllowNagScreen());
    stubAmazon = true;
    CHECK(!AllowNagScreen());
    CHECK(!UseHiDetailPlayer());
    CHECK(!PS3MenuActive());

    // SetupDataDownload: first two files already downloaded.
    ResetDownload();
    stubAmazon = true;
    stubDownloaded = "And1.obb;And1a.obb;";
    SetupDataDownload();
    CHECK(DownloadFileCount == 12);
    CHECK(AmazonDownloadFilenames[0].isDownloaded);
    CHECK(AmazonDownloadFilenames[1].isDownloaded);
    CHECK(!AmazonDownloadFilenames[2].isDownloaded);
    CHECK(TotalDownloadPayloadMB == 2529);
    CHECK(TotalSizeDownloadedMB == 74 + 95);
    CHECK(TotalDownloadSizeMB == 2529 - 169);
    CHECK(needsAmazonDownload);
    CHECK(NeedsAmazonDownload());
    // Quirk: re-setup with everything downloaded keeps the
    // stale needsAmazonDownload but size drops to 0.
    stubDownloaded =
        "And1.obb;And1a.obb;And1b.obb;And1c.obb;And1d.obb;"
        "And2.obb;And3.obb;And4.obb;And5.obb;And6.obb;And7.obb;"
        "And8.obb;";
    SetupDataDownload();
    CHECK(TotalDownloadSizeMB == 0);
    CHECK(needsAmazonDownload);
    CHECK(!NeedsAmazonDownload());
    stubAmazon = false;
    CHECK(!NeedsAmazonDownload());

    // GetDownloadFilename bounds (incl. lazy setup).
    ResetDownload();
    CHECK(!std::strcmp(GetDownloadFilename(0), "And1.obb"));
    CHECK(DownloadFileCount == 12);
    CHECK(!std::strcmp(GetDownloadFilename(11), "And8.obb"));
    CHECK(GetDownloadFilename(12) == nullptr);

    // IsFileDownloaded.
    stubFileOpenResult = 0;
    stubFileSize = static_cast<int32>(AmazonDownloadFilenames[3].size);
    CHECK(IsFileDownloaded(3));
    stubFileSize--;
    CHECK(!IsFileDownloaded(3));
    stubFileOpenResult = 1;
    CHECK(!IsFileDownloaded(3));
    stubFileOpenResult = 0;

    // AddAmazonFiles: suppressed while download needed, else
    // zips every file and optionally loads texture databases.
    ResetDownload();
    stubAmazon = true;
    cntZipCreate = cntZipAdd = cntTexLoad = 0;
    AddAmazonFiles(true);
    CHECK(cntZipCreate == 0 && cntTexLoad == 0);
    stubAmazon = false;
    AddAmazonFiles(false);
    CHECK(cntZipCreate == 12 && cntZipAdd == 12 && cntTexLoad == 0);
    AddAmazonFiles(true);
    CHECK(cntZipCreate == 24 && cntTexLoad == 7);

    // StartDownload busy-wait + thread launch.
    ResetDownload();
    SetupDataDownload();
    stubStateQueue[0] = 0;
    stubStateQueue[1] = 0;
    stubStateQueue[2] = 1;
    stubStateCount = 3;
    stubStateIndex = 0;
    cntLaunch = 0;
    StartDownload(2);
    CHECK(lastCmd == "Download" && lastArg == "And1b.obb");
    CHECK(cntLaunch == 1);
    CHECK(stubLaunchFunc ==
          reinterpret_cast<void*>(&DownloadThread));

    // DownloadThread: progress, then finished state 2.
    ResetDownload();
    SetupDataDownload();
    currentDownloadFile = 0;
    static uint8 fakeScreen[0x68];
    static void* stackData[1] = {fakeScreen};
    *reinterpret_cast<void**>(
        reinterpret_cast<char*>(&gMobileMenu) + 0x28) = stackData;
    *reinterpret_cast<void**>(
        reinterpret_cast<char*>(&gMobileMenu) + 0x30) = nullptr;
    *reinterpret_cast<int32*>(fakeScreen + 0x60) = -1;
    stubStateQueue[0] = 1;
    stubStateQueue[1] = 2;
    stubStateCount = 2;
    stubStateIndex = 0;
    stubBytes = 5 << 20;
    stubDownloaded = "And1.obb;";
    cntSleep = 0;
    CHECK(DownloadThread(nullptr) == 1);
    CHECK(sizeDownloadedMB == 5);
    // (0 + 5) * 100 / 2529 = 0
    CHECK(*reinterpret_cast<int32*>(fakeScreen + 0x60) == 0);
    CHECK(cntSleep == 1);
    CHECK(AmazonDownloadFilenames[0].isDownloaded);
    CHECK(TotalSizeDownloadedMB == 5);
    CHECK(currentDownloadFile == -1);
    // Error state: 4 stays 4, anything else becomes 3.
    stubStateQueue[0] = 4;
    stubStateCount = 1;
    stubStateIndex = 0;
    currentDownloadFile = 1;
    CHECK(DownloadThread(nullptr) == 1);
    CHECK(CurrentDownloadingError == 4);
    stubStateQueue[0] = 9;
    stubStateIndex = 0;
    currentDownloadFile = 1;
    DownloadThread(nullptr);
    CHECK(CurrentDownloadingError == 3);

    // ProcessDataDownload: error, busy, start, finish paths.
    ResetDownload();
    SetupDataDownload();
    CurrentDownloadingError = 3;
    CHECK(ProcessDataDownload());
    CurrentDownloadingError = 0;
    currentDownloadFile = 2;
    CHECK(ProcessDataDownload());
    currentDownloadFile = -1;
    AmazonDownloadFilenames[0].isDownloaded = true;
    stubStateQueue[0] = 1;
    stubStateCount = 1;
    stubStateIndex = 0;
    cntLaunch = 0;
    CHECK(ProcessDataDownload());
    CHECK(currentDownloadFile == 1);
    CHECK(cntLaunch == 1);
    // All downloaded: finish path.
    ResetDownload();
    stubDownloaded =
        "And1.obb;And1a.obb;And1b.obb;And1c.obb;And1d.obb;"
        "And2.obb;And3.obb;And4.obb;And5.obb;And6.obb;And7.obb;"
        "And8.obb;";
    SetupDataDownload();
    needsAmazonDownload = true;
    cntUpdateDownload = cntAudioInit = cntTexLoad = 0;
    CHECK(!ProcessDataDownload());
    CHECK(cntUpdateDownload == 1 && lastUpdatePercent == 100 &&
          lastUpdateFinished);
    CHECK(!needsAmazonDownload);
    CHECK(cntAudioInit == 1);
    CHECK(cntTexLoad == 7);

    // Coordinates.
    CVector2D screen = MenuToScreen(CVector2D(320.0f, 240.0f));
    CHECK_F(screen.x, 960.0f);
    CHECK_F(screen.y, 540.0f);
    CVector2D menu = ScreenToMenu(screen);
    CHECK_F(menu.x, 320.0f);
    CHECK_F(menu.y, 240.0f);
    CHECK(VectorInBox(CVector2D(5, 5), CVector2D(5, 5),
                      CVector2D(5, 5)));
    CHECK(!VectorInBox(CVector2D(4, 5), CVector2D(5, 5),
                       CVector2D(9, 9)));
    CHECK(!VectorInBox(CVector2D(5, 10), CVector2D(5, 5),
                       CVector2D(9, 9)));

    // Textures.
    stubTexture.refCount = 41;
    CHECK(GetTexture("x") == &stubTexture);
    CHECK(stubTexture.refCount == 42);
    RwTexture* tex = &stubTexture;
    cntDestroyTex = 0;
    DestroyTexture(tex);
    CHECK(tex == nullptr && cntDestroyTex == 1);
    DestroyTexture(tex);
    CHECK(cntDestroyTex == 1);

    // PointerClicked.
    std::memset(static_cast<void*>(&gMobileMenu), 0,
                sizeof(gMobileMenu));
    stubTimeMS = 1000;
    gMobileMenu.pointerPress[0] = 900;
    CHECK(PointerClicked());
    gMobileMenu.pointerPress[0] = 800;
    CHECK(!PointerClicked()); // exactly 200 is not < 200
    gMobileMenu.pointerPress[0] = 950;
    gMobileMenu.pointerState[0] = OSPointerState_1;
    CHECK(!PointerClicked());
    gMobileMenu.pointerState[0] = OSPointerState_0;

    // Select / direction pressed+held / scroll.
    std::memset(hidImpl, 0, sizeof(hidImpl));
    std::memset(hidReleased, 0, sizeof(hidReleased));
    std::memset(hidPressed, 0, sizeof(hidPressed));
    std::memset(hidNeg, 0, sizeof(hidNeg));
    std::memset(hidPos, 0, sizeof(hidPos));
    CHECK(!SelectPressed());
    hidImpl[64] = true;
    CHECK(!SelectPressed());
    hidReleased[64] = true;
    CHECK(SelectPressed());
    CHECK(!UpPressed());
    hidImpl[61] = true;
    hidReleased[61] = true;
    CHECK(UpPressed());
    hidReleased[61] = false;
    hidImpl[31] = true;
    hidNeg[31] = true;
    fLastAnalogTime = 0.0f;
    stubTimeAccurate = 100.0;
    CHECK(UpPressed());
    CHECK_F(fLastAnalogTime, 100.0f);
    stubTimeAccurate = 100.1;
    CHECK(!UpPressed()); // inside the 0.25s gate
    hidPos[31] = true;
    hidImpl[60] = true;
    hidReleased[60] = true;
    CHECK(DownPressed());
    hidImpl[62] = true;
    hidReleased[62] = true;
    CHECK(LeftPressed());
    hidImpl[63] = true;
    hidReleased[63] = true;
    CHECK(RightPressed());
    hidPressed[61] = true;
    CHECK(UpHeld());
    hidPressed[61] = false;
    CHECK(UpHeld()); // via axis negative
    hidNeg[31] = false;
    CHECK(!UpHeld());
    hidPressed[60] = true;
    CHECK(DownHeld());
    hidPressed[62] = true;
    CHECK(LeftHeld());
    hidPressed[63] = true;
    CHECK(RightHeld());
    hidNeg[29] = true;
    hidPos[29] = false;
    hidNeg[28] = false;
    hidPos[28] = true;
    CHECK(ScrollUpHeld());
    CHECK(!ScrollDownHeld());
    CHECK(!ScrollLeftHeld());
    CHECK(ScrollRightHeld());

    // BackPressed: pointer box, then keyboard paths.
    std::memset(static_cast<void*>(&gMobileMenu), 0,
                sizeof(gMobileMenu));
    gMobileMenu.pointerMode = true;
    gMobileMenu.pointerCoords[0] = CVector2D(700.0f, 450.0f);
    stubKeyboardState = 1;
    hidImpl[65] = false;
    CHECK(BackPressed());
    gMobileMenu.pointerCoords[0] = CVector2D(100.0f, 100.0f);
    CHECK(!BackPressed());
    stubKeyboardState = 0;
    CHECK(BackPressed()); // quirk: state 0 counts as back
    stubKeyboardState = 1;
    hidImpl[65] = true;
    hidReleased[65] = true;
    CHECK(BackPressed());
    hidReleased[65] = false;
    CHECK(!BackPressed());
    gMobileMenu.pointerMode = false;
    gMobileMenu.pointerCoords[0] = CVector2D(700.0f, 450.0f);
    CHECK(!BackPressed()); // box only in pointer mode

    // Play sounds: events 3/1/2/4, suppressed for Amazon.
    ResetDownload();
    cntReportEvent = 0;
    PlayNavSound();
    CHECK(cntReportEvent == 1 && lastReportEvent == 3);
    PlaySelectSound();
    CHECK(lastReportEvent == 1);
    PlayBackSound();
    CHECK(lastReportEvent == 2);
    PlayErrorSound();
    CHECK(lastReportEvent == 4);
    stubAmazon = true;
    SetupDataDownload();
    PlayNavSound();
    CHECK(cntReportEvent == 4);
    stubAmazon = false;

    // GetTitleSafeFontTop: (1080 - 20) * 480 / 1080.
    cntFontScale = 0;
    stubFontHeight = 20.0f;
    CHECK_F(GetTitleSafeFontTop(), 1060.0f * 480.0f / 1080.0f);
    CHECK(cntFontScale == 1);
    CHECK_F(stubFontScale, 1080.0f * 1.35f / 480.0f);

    // IsCloudSlot.
    stubUseCloudSaves = 1;
    CHECK(IsCloudSlot(6));
    CHECK(IsCloudSlot(7));
    CHECK(!IsCloudSlot(5));
    CHECK(!IsCloudSlot(8));
    stubUseCloudSaves = 0;
    CHECK(!IsCloudSlot(6));

    // Callbacks.
    cntDrawLoad = cntRetry = 0;
    Menu_RetryMissionWrapped(nullptr);
    CHECK(cntDrawLoad == 1 && cntRetry == 1);
    stubAllowMissionReplay = 5;
    Menu_DontRetryMission(nullptr);
    CHECK(stubAllowMissionReplay == 0);
    cntInitSignedOut = 0;
    Menu_LoadFailedOK(nullptr);
    CHECK(cntInitSignedOut == 1);
    Menu_SaveFailedOK(nullptr); // no-op, must not crash
    stubGerman = false;
    Menu_RateGame(nullptr);
    CHECK(lastRatePackage == "com.rockstargames.gtasa");
    stubGerman = true;
    Menu_RateGame(nullptr);
    CHECK(lastRatePackage == "com.rockstargames.gtasager");

    // SetVert.
    std::memset(stubMaVertices, 0, sizeof(stubMaVertices));
    CRGBA colour(10, 20, 30, 40);
    SetVert(3, 1.5f, 2.5f, 0.25f, 0.75f, colour);
    CHECK_F(stubMaVertices[3].x, 1.5f);
    CHECK_F(stubMaVertices[3].y, 2.5f);
    CHECK_F(stubMaVertices[3].z, 1.0f);
    CHECK_F(stubMaVertices[3].rhw, 1.0f);
    CHECK(stubMaVertices[3].r == 10 && stubMaVertices[3].g == 20 &&
          stubMaVertices[3].b == 30 && stubMaVertices[3].a == 40);
    CHECK_F(stubMaVertices[3].s, 0.25f);
    CHECK_F(stubMaVertices[3].t, 0.75f);

    // OnSelectKey.
    bInputDialogActive = false;
    OnSelectKey(nullptr, 0);
    CHECK(bInputDialogActive);

    if (failures == 0)
        std::printf("all MobileMenuFree tests passed\n");
    return failures ? 1 : 0;
}
