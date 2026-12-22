// MobileMenuFree — free functions of FrontEnd/MobileMenu.cpp.
// Reversed from the arm64 disassembly of the locked target;
// NOT verified on device.
//
// Quirks preserved (TERAMATI):
// - SetupDataDownload never clears needsAmazonDownload nor a
//   file's isDownloaded flag; it only ever sets them. It is
//   inlined at every call site in the locked build (count==0
//   guard at the callers), so NeedsAmazonDownload can return
//   true from a stale needsAmazonDownload after a re-setup.
// - GetDownloadFilename with a negative index indexes the
//   table backwards (only count > index is checked).
// - DownloadThread: the OS_TimeMS() result at entry is
//   discarded; sizeDownloadedMB rounds only negative byte
//   counts up ((bytes + 0xFFFFF) >> 20 when bytes < 0, plain
//   bytes >> 20 otherwise); progress is written to
//   screenStack[0] + 0x60 with no stack-empty check, but only
//   while pendingScreen is null; state 2 with IsDownloaded
//   false still ends the thread without marking the file.
// - StartDownload busy-waits while GetDownloadState == 0,
//   discarding OS_TimeMS() each pass, with no sleep.
// - ProcessDataDownload: on CurrentDownloadingError it queries
//   GetNetworkState, discards the result and returns true.
//   After StartDownload it re-reads currentDownloadFile, so a
//   thread that already finished (current == -1) falls into
//   the all-downloaded finish path.
// - GetTexture bumps refCount (+0x64) by hand and dereferences
//   the result with no null check.
// - BackPressed pointer box keeps the original's zero terms
//   (h - h*0, max(w*0, 12.5)); LIB_KeyboardState(0) == 0
//   counts as back pressed.
// - Analog direction presses share one fLastAnalogTime and
//   re-read OS_TimeAccurate() to stamp it; the 0.25s gate is
//   strict (>).
// - Play*Sound are suppressed while NeedsAmazonDownload().
// - GetTitleSafeFontTop adds h * -0.0f (rodata constant
//   TERAMATI) before subtracting the font height.
// - Menu_SaveFailedOK is an empty function; UseHiDetailPlayer
//   and PS3MenuActive always return false.
#include "MobileMenuFree.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace {

// ---- external functions (asm-labelled to original symbols) ----
extern "C" {
bool OSServiceAppCommand(const char* cmd, const char* arg)
    asm("_Z20OS_ServiceAppCommandPKcS0_");
int32 OSServiceAppCommandValue(const char* cmd, const char* arg)
    asm("_Z25OS_ServiceAppCommandValuePKcS0_");
void OSServiceRateApp(const char* package)
    asm("_Z17OS_ServiceRateAppPKc");
int32 OSFileOpen(int32 area, void** file, const char* name,
                 int32 access)
    asm("_Z11OS_FileOpen14OSFileDataAreaPPvPKc16OSFileAccessType");
int32 OSFileSize(void* file) asm("_Z11OS_FileSizePv");
void OSFileClose(void* file) asm("_Z12OS_FileClosePv");
void* ZIPFileCreate(const char* name) asm("_Z14ZIP_FileCreatePKc");
void ZIPAddStorage(void* zip) asm("_Z14ZIP_AddStorageP7ZIPFile");
void TextureDatabaseLoad(const char* name, bool a, int32 format)
    asm("_ZN22TextureDatabaseRuntime4LoadEPKcb21TextureDatabaseFormat");
RwTexture* TextureDatabaseGetTexture(const char* name)
    asm("_ZN22TextureDatabaseRuntime10GetTextureEPKc");
void RwTextureDestroy(RwTexture* tex)
    asm("_Z16RwTextureDestroyP9RwTexture");
uint32 OSTimeMS() asm("_Z9OS_TimeMSv");
double OSTimeAccurate() asm("_Z15OS_TimeAccuratev");
void OSThreadSleep(int32 ms) asm("_Z14OS_ThreadSleepi");
void* OSThreadLaunch(uint32 (*func)(void*), void* param,
                     uint32 stackSize, const char* name, int32 field,
                     int32 priority)
    asm("_Z15OS_ThreadLaunchPFjPvES_jPKci16OSThreadPriority");
// HIDMapping values (HID.h, TERAMATI): LOOK_X 28, LOOK_Y 29,
// PED_MOVE_X 30, PED_MOVE_Y 31, MENU_DOWN 60, MENU_UP 61,
// MENU_LEFT 62, MENU_RIGHT 63, MENU_ACCEPT 64, MENU_BACK 65.
bool CHIDImplements(int32 mapping)
    asm("_ZN4CHID10ImplementsE10HIDMapping");
bool CHIDIsReleased(int32 mapping)
    asm("_ZN4CHID10IsReleasedE10HIDMapping");
bool CHIDIsPressed(int32 mapping, float* value)
    asm("_ZN4CHID9IsPressedE10HIDMappingPf");
bool CHIDIsPressedNegative(int32 mapping)
    asm("_ZN4CHID17IsPressedNegativeE10HIDMapping");
bool CHIDIsPressedPositive(int32 mapping)
    asm("_ZN4CHID17IsPressedPositiveE10HIDMapping");
int32 LIBKeyboardState(int32 key)
    asm("_Z17LIB_KeyboardState13OSKeyboardKey");
void CAudioEngineReportFrontendAudioEvent(void* self, int32 event,
                                          float a, float b)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
void CAudioEngineInitialise(void* self)
    asm("_ZN12CAudioEngine10InitialiseEv");
void CFontSetScale(float scale) asm("_ZN5CFont8SetScaleEf");
float CFontGetHeight(bool a) asm("_ZN5CFont9GetHeightEb");
uint8 CLocalisationGermanGame()
    asm("_ZN13CLocalisation10GermanGameEv");
void MenuDrawLoadScreen(bool a, int32 b)
    asm("_Z19Menu_DrawLoadScreenbi");
void MenuRetryMission() asm("_Z17Menu_RetryMissionv");
} // extern "C"

} // namespace

// Globals owned elsewhere. RsGlobal: width at +8, height at
// +0xC (TERAMATI here and in MobileMenu.cpp).
extern uint8 rsGlobalRaw[] asm("RsGlobal");
extern RwOpenGLVertex maVertices[] asm("maVertices"); // 0x8BE868
extern uint8 audioEngineRaw[] asm("AudioEngine");
extern int32 lastDevice asm("lastDevice");             // 0x8BE850
extern uint8 useCloudSaves asm("UseCloudSaves");       // 0x85DDF8, init 1
extern int32 allowMissionReplay asm("AllowMissionReplay");

// File-statics of the original TU (asm labels, see header note).
int32 currentDownloadFile asm("_ZL19currentDownloadFile"); // 0x85DF20
float fLastAnalogTime asm("_ZL15fLastAnalogTime");         // 0x8BE858
bool bInputDialogActive asm("_ZL18bInputDialogActive");    // 0x8BE8D8

// Download globals (initial values TERAMATI from .data/.bss).
downloadFileSt AmazonDownloadFilenames[12] = {
    {const_cast<char*>("And1.obb"), 76764085, false, 0},
    {const_cast<char*>("And1a.obb"), 99239783, false, 0},
    {const_cast<char*>("And1b.obb"), 75994179, false, 0},
    {const_cast<char*>("And1c.obb"), 358311889, false, 0},
    {const_cast<char*>("And1d.obb"), 139343365, false, 0},
    {const_cast<char*>("And2.obb"), 431986390, false, 0},
    {const_cast<char*>("And3.obb"), 282472530, false, 0},
    {const_cast<char*>("And4.obb"), 12910728, false, 0},
    {const_cast<char*>("And5.obb"), 91029904, false, 0},
    {const_cast<char*>("And6.obb"), 283521186, false, 0},
    {const_cast<char*>("And7.obb"), 305115115, false, 0},
    {const_cast<char*>("And8.obb"), 490539079, false, 0},
};
int32 DownloadFileCount;
uint32 TotalDownloadSizeMB;
uint32 TotalDownloadPayloadMB;
uint32 TotalSizeDownloadedMB;
bool needsAmazonDownload;
int32 sizeDownloadedMB;
int32 CurrentDownloadingError;

namespace {

int32 ScreenWidth() {
    return *reinterpret_cast<int32*>(rsGlobalRaw + 8);
}
int32 ScreenHeight() {
    return *reinterpret_cast<int32*>(rsGlobalRaw + 0xC);
}

// MobileMenu protected members reached by offset (layout
// TERAMATI in MobileMenu.h): screenStack.dataPtr +0x28,
// pendingScreen +0x30.
void* PendingScreen() {
    return *reinterpret_cast<void**>(
        reinterpret_cast<char*>(&gMobileMenu) + 0x30);
}
int32* DownloadPercentSlot() {
    char* stackData = *reinterpret_cast<char**>(
        reinterpret_cast<char*>(&gMobileMenu) + 0x28);
    char* top = *reinterpret_cast<char**>(stackData);
    return reinterpret_cast<int32*>(top + 0x60);
}

bool AnalogRepeat() {
    if (OSTimeAccurate() - static_cast<double>(fLastAnalogTime) <=
        0.25)
        return false;
    fLastAnalogTime = static_cast<float>(OSTimeAccurate());
    return true;
}

bool DirectionPressed(int32 menuMapping, int32 axisMapping,
                      bool positive) {
    if (!CHIDImplements(menuMapping) &&
        !CHIDImplements(axisMapping))
        return false;
    if (CHIDIsReleased(menuMapping))
        return true;
    if (positive ? !CHIDIsPressedPositive(axisMapping)
                 : !CHIDIsPressedNegative(axisMapping))
        return false;
    return AnalogRepeat();
}

bool DirectionHeld(int32 menuMapping, int32 axisMapping,
                   bool positive) {
    if (!CHIDImplements(menuMapping) &&
        !CHIDImplements(axisMapping))
        return false;
    if (CHIDIsPressed(menuMapping, nullptr))
        return true;
    return positive ? CHIDIsPressedPositive(axisMapping)
                    : CHIDIsPressedNegative(axisMapping);
}

void PlaySound(int32 event) {
    if (!NeedsAmazonDownload())
        CAudioEngineReportFrontendAudioEvent(audioEngineRaw, event,
                                             0.0f, 1.0f);
}

} // namespace

void SCSetCurrentLangauge(const char* lang) {
    OSServiceAppCommand("SetLocale", lang);
}

void SetupDataDownload() {
    DownloadFileCount = 12;
    TotalDownloadSizeMB = 0;
    TotalDownloadPayloadMB = 0;
    TotalSizeDownloadedMB = 0;
    for (int32 i = 0; i < DownloadFileCount; i++) {
        char buf[64];
        std::sprintf(buf, "%s;%d", AmazonDownloadFilenames[i].name,
                     static_cast<int32>(
                         AmazonDownloadFilenames[i].size));
        if (OSServiceAppCommand("IsDownloaded", buf))
            AmazonDownloadFilenames[i].isDownloaded = true;
        uint32 sizeMB = (AmazonDownloadFilenames[i].size >> 20) + 1;
        TotalDownloadPayloadMB += sizeMB;
        if (AmazonDownloadFilenames[i].isDownloaded) {
            TotalSizeDownloadedMB += sizeMB;
        } else {
            needsAmazonDownload = true;
            TotalDownloadSizeMB += sizeMB;
        }
    }
}

bool NeedsAmazonDownload() {
    if (!OSServiceAppCommand("IsAmazonBuild", ""))
        return false;
    if (DownloadFileCount == 0)
        SetupDataDownload();
    return TotalDownloadSizeMB != 0 && needsAmazonDownload;
}

bool AllowNagScreen() {
    return !OSServiceAppCommand("IsAmazonBuild", "");
}

bool IsFileDownloaded(int32 index) {
    void* file = nullptr;
    if (OSFileOpen(0, &file, AmazonDownloadFilenames[index].name,
                   0) != 0)
        return false;
    int32 size = OSFileSize(file);
    OSFileClose(file);
    return size ==
           static_cast<int32>(AmazonDownloadFilenames[index].size);
}

char* GetDownloadFilename(int32 index) {
    if (DownloadFileCount == 0)
        SetupDataDownload();
    if (DownloadFileCount > index)
        return AmazonDownloadFilenames[index].name;
    return nullptr;
}

bool UseHiDetailPlayer() { return false; }

void AddAmazonFiles(bool loadTextures) {
    if (DownloadFileCount == 0)
        SetupDataDownload();
    if (NeedsAmazonDownload())
        return;
    for (int32 i = 0; i < DownloadFileCount; i++) {
        char* name = GetDownloadFilename(i);
        if (name) {
            void* zip = ZIPFileCreate(name);
            if (zip)
                ZIPAddStorage(zip);
        }
    }
    if (!loadTextures)
        return;
    TextureDatabaseLoad("mobile", false, 6);
    TextureDatabaseLoad("txd", false, 6);
    TextureDatabaseLoad("gta3", false, 6);
    TextureDatabaseLoad("gta_int", false, 6);
    TextureDatabaseLoad("cutscene", false, 6);
    TextureDatabaseLoad("player", false, 4);
    TextureDatabaseLoad("menu", false, 4);
}

uint32 DownloadThread(void*) {
    sizeDownloadedMB = 0;
    OSTimeMS(); // result discarded (TERAMATI)
    for (;;) {
        int32 state =
            OSServiceAppCommandValue("GetDownloadState", "");
        if (state == 1) {
            int32 bytes =
                OSServiceAppCommandValue("GetDownloadBytes", "");
            sizeDownloadedMB =
                (bytes < 0 ? bytes + 0xFFFFF : bytes) >> 20;
            if (!PendingScreen()) {
                // Unsigned divide, signed < 100 clamp
                // (TERAMATI udiv + csel lt).
                int32 percent = static_cast<int32>(
                    (TotalSizeDownloadedMB +
                     static_cast<uint32>(sizeDownloadedMB)) *
                        100u /
                    TotalDownloadPayloadMB);
                *DownloadPercentSlot() =
                    percent < 100 ? percent : 100;
            }
            OSThreadSleep(5000);
            continue;
        }
        if (state == 2) {
            char buf[64];
            std::sprintf(
                buf, "%s;%d",
                AmazonDownloadFilenames[currentDownloadFile].name,
                static_cast<int32>(
                    AmazonDownloadFilenames[currentDownloadFile]
                        .size));
            if (OSServiceAppCommand("IsDownloaded", buf)) {
                TotalSizeDownloadedMB +=
                    static_cast<uint32>(sizeDownloadedMB);
                AmazonDownloadFilenames[currentDownloadFile]
                    .isDownloaded = true;
            }
        } else {
            CurrentDownloadingError = state == 4 ? 4 : 3;
        }
        currentDownloadFile = -1;
        return 1;
    }
}

void StartDownload(int32 index) {
    // Buffer size INFERENSI from the 0xC0 frame (buf at sp+8).
    char buf[128];
    const char* name = AmazonDownloadFilenames[index].name;
    std::memcpy(buf, name, std::strlen(name) + 1);
    OSServiceAppCommand("Download", buf);
    OSTimeMS(); // discarded (TERAMATI)
    while (OSServiceAppCommandValue("GetDownloadState", "") == 0)
        OSTimeMS(); // discarded (TERAMATI)
    OSThreadLaunch(&DownloadThread, nullptr, 1, "DownloadThread",
                   0, 1);
}

bool ProcessDataDownload() {
    if (CurrentDownloadingError != 0) {
        OSServiceAppCommandValue("GetNetworkState", "");
        return true;
    }
    if (currentDownloadFile != -1)
        return true;
    for (int32 i = 0; i < DownloadFileCount; i++) {
        if (!AmazonDownloadFilenames[i].isDownloaded) {
            currentDownloadFile = i;
            StartDownload(i);
            if (currentDownloadFile != -1)
                return true;
            break;
        }
    }
    gMobileMenu.UpdateDownload(100, true);
    needsAmazonDownload = false;
    AddAmazonFiles(true);
    CAudioEngineInitialise(audioEngineRaw);
    return false;
}

CVector2D MenuToScreen(const CVector2D& pos) {
    float height = static_cast<float>(ScreenHeight());
    return CVector2D(
        std::fma(static_cast<float>(ScreenWidth()), 0.5f,
                 (pos.x + -320.0f) * height / 480.0f),
        pos.y * height / 480.0f);
}

CVector2D ScreenToMenu(const CVector2D& pos) {
    float height = static_cast<float>(ScreenHeight());
    return CVector2D(
        std::fma(pos.x, 480.0f,
                 static_cast<float>(ScreenWidth()) * -240.0f) /
                height +
            320.0f,
        pos.y * 480.0f / height);
}

bool VectorInBox(CVector2D pos, CVector2D min, CVector2D max) {
    // batch36 TERAMATI disasm orig 0x3531CC: fcmp
    // b.lt untuk min (NaN -> false), terakhir cset le
    // (NaN max.y -> true). Bentuk C++ polos terkompilasi
    // b.mi/cset ls di rev: NaN lolos cek min dan
    // gagal di terakhir, kebalikan orig. Tulis eksplisit.
    // batch65: cek max.x orig bentuk tolak pos.x > max.x
    // (b.gt; NaN max.x lolos, TERAMATI deduksi fail
    // hudui01 batch64 orig=1 rev=0 satu-satunya tuple
    // beda), BUKAN negasi pos.x <= max.x (menolak NaN).
    if (!(pos.y >= min.y) || !(pos.x >= min.x) ||
        pos.x > max.x)
        return false;
    return pos.y <= max.y || std::isnan(max.y);
}

RwTexture* GetTexture(const char* name) {
    RwTexture* tex = TextureDatabaseGetTexture(name);
    tex->refCount++;
    return tex;
}

void DestroyTexture(RwTexture*& tex) {
    if (tex) {
        RwTextureDestroy(tex);
        tex = nullptr;
    }
}

bool PointerClicked() {
    if (gMobileMenu.pointerState[lastDevice] != OSPointerState_0)
        return false;
    return OSTimeMS() - gMobileMenu.pointerPress[lastDevice] < 200;
}

bool PS3MenuActive() { return false; }

bool SelectPressed() {
    if (!CHIDImplements(64)) // HID_MAPPING_MENU_ACCEPT
        return false;
    return CHIDIsReleased(64);
}

bool BackPressed() {
    if (gMobileMenu.pointerMode &&
        gMobileMenu.pointerState[lastDevice] == OSPointerState_0) {
        float width = static_cast<float>(ScreenWidth());
        float height = static_cast<float>(ScreenHeight());
        CVector2D pointer = gMobileMenu.pointerCoords[lastDevice];
        float top = std::fmin(
            (height - height * 0.0f) * 480.0f / height + 10.0f,
            480.0f);
        if (pointer.y <= top && pointer.y >= top + -50.0f) {
            float left =
                std::fma(width - std::fmax(width * 0.0f, 12.5f),
                         480.0f, width * -240.0f) /
                    height +
                320.0f + 16.0f;
            if (pointer.x <= left && pointer.x >= left + -100.0f)
                return true;
        }
    }
    if (LIBKeyboardState(0) == 0)
        return true;
    if (!CHIDImplements(65)) // HID_MAPPING_MENU_BACK
        return false;
    return CHIDIsReleased(65);
}

bool UpPressed() { return DirectionPressed(61, 31, false); }
bool DownPressed() { return DirectionPressed(60, 31, true); }
bool LeftPressed() { return DirectionPressed(62, 30, false); }
bool RightPressed() { return DirectionPressed(63, 30, true); }

bool UpHeld() { return DirectionHeld(61, 31, false); }
bool DownHeld() { return DirectionHeld(60, 31, true); }
bool LeftHeld() { return DirectionHeld(62, 30, false); }
bool RightHeld() { return DirectionHeld(63, 30, true); }

bool ScrollUpHeld() { return CHIDIsPressedNegative(29); }
bool ScrollDownHeld() { return CHIDIsPressedPositive(29); }
bool ScrollLeftHeld() { return CHIDIsPressedNegative(28); }
bool ScrollRightHeld() { return CHIDIsPressedPositive(28); }

void PlayNavSound() { PlaySound(3); }
void PlaySelectSound() { PlaySound(1); }
void PlayBackSound() { PlaySound(2); }
void PlayErrorSound() { PlaySound(4); }

float GetTitleSafeFontTop() {
    float height = static_cast<float>(ScreenHeight());
    CFontSetScale(height * 1.35f / 480.0f);
    float y = std::fma(height, -0.0f, height);
    return (y - CFontGetHeight(false)) * 480.0f / height;
}

bool IsCloudSlot(int32 slot) {
    return useCloudSaves != 0 && (slot | 1) == 7;
}

void Menu_RetryMissionWrapped(void*) {
    MenuDrawLoadScreen(false, 30);
    MenuRetryMission();
}

void Menu_DontRetryMission(void*) { allowMissionReplay = 0; }

void Menu_LoadFailedOK(void*) { gMobileMenu.InitForSignedOut(); }

void Menu_SaveFailedOK(void*) {}

void Menu_RateGame(void*) {
    OSServiceRateApp(CLocalisationGermanGame()
                         ? "com.rockstargames.gtasager"
                         : "com.rockstargames.gtasa");
}

void SetVert(int32 index, float x, float y, float s, float t,
             const CRGBA& colour) {
    RwOpenGLVertex& vert = maVertices[index];
    vert.x = x;
    vert.y = y;
    vert.z = 1.0f;
    vert.rhw = 1.0f;
    vert.r = colour.r;
    vert.g = colour.g;
    vert.b = colour.b;
    vert.a = colour.a;
    vert.s = s;
    vert.t = t;
}

// File-static in the original (0x357C50); asm label keeps the
// _ZL mangling (see header note). Both arguments unused.
class SelectScreen;
void OnSelectKey(SelectScreen*, int32)
    asm("_ZL11OnSelectKeyP12SelectScreeni");
void OnSelectKey(SelectScreen*, int32) { bInputDialogActive = true; }
