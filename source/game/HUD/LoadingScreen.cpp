// CLoadingScreen — FrontEnd/loadingscreen.cpp, reimplemented
// from the arm64 disassembly at 0x51FF50..0x520EC4 of the
// locked libGTASA.so (SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device. Quirks of the original are kept
// and noted; claims TERAMATI unless marked otherwise.

#include "LoadingScreen.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// ---- statics (initial values TERAMATI: .data read / BSS) ----
volatile bool CLoadingScreen::m_bActive;
volatile bool CLoadingScreen::m_bWantToPause;
volatile bool CLoadingScreen::m_bPaused;
volatile bool CLoadingScreen::m_bForceShutdown;
CSprite2d CLoadingScreen::m_aSplashes[2];
int32 CLoadingScreen::m_currDisplayedSplash = -1;
bool CLoadingScreen::m_bFading;
bool CLoadingScreen::m_bLegalScreen;
bool CLoadingScreen::m_bFadeInNextSplashFromBlack;
bool CLoadingScreen::m_bFadeOutCurrSplashToBlack;
uint8 CLoadingScreen::m_FadeAlpha;
float CLoadingScreen::m_StartFadeTime;
float CLoadingScreen::m_ClockTimeOnPause;
float CLoadingScreen::m_PauseTime;
float CLoadingScreen::m_PercentLoaded;
float CLoadingScreen::m_TimeStartedLoading;
float CLoadingScreen::m_TimeBarAppeared;
GxtChar CLoadingScreen::m_LoadingGxtMsg1[80];
GxtChar CLoadingScreen::m_LoadingGxtMsg2[80];
char CLoadingScreen::m_PopUpMessage[10];
volatile bool CLoadingScreen::m_bSignalDelete;
bool CLoadingScreen::m_bReadyToDelete;
int CLoadingScreen::m_numChunksLoaded = -1;
int CLoadingScreen::m_nChunksToLoad = 140;
int CLoadingScreen::m_chunkBarAppeared = -1;
float CLoadingScreen::m_timeSinceLastScreen;

// ---- externals not (yet) included as headers ----------------
namespace ext {
// RsGlobal: maximumWidth at +8, maximumHeight at +12 (TERAMATI).
struct RsGlobalRaw {
    uint8 pad[0x8];
    int32 maximumWidth;
    int32 maximumHeight;
};
extern RsGlobalRaw RsGlobal asm("RsGlobal");
// Scene: RwCamera* at +8 (TERAMATI).
extern char SceneRaw[] asm("Scene");
extern char HudColourRaw[] asm("HudColour");
extern char AudioEngineRaw[] asm("AudioEngine");

inline void* SceneCamera() {
    return reinterpret_cast<void**>(SceneRaw)[1];
}

uint32 RsTimer() asm("_Z7RsTimerv");
void DefinedState2d() asm("_Z14DefinedState2dv");
int32 RwRenderStateSet(int32, void*)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void* RwCameraBeginUpdate(void*) asm("_Z19RwCameraBeginUpdateP8RwCamera");
void RwCameraEndUpdate(void*) asm("_Z17RwCameraEndUpdateP8RwCamera");
void RsCameraShowRaster(void*) asm("_Z18RsCameraShowRasterP8RwCamera");
void EmuDropAltRenderTarget() asm("_Z23emu_DropAltRenderTargetv");
void EmuGammaSet(uint8) asm("_Z12emu_GammaSeth");
void FileMgrSetDir(const char*) asm("_ZN8CFileMgr6SetDirEPKc");
int32 TxdAddSlot(const char*, const char*, bool)
    asm("_ZN9CTxdStore10AddTxdSlotEPKcS1_b");
bool TxdLoad(int32, const char*) asm("_ZN9CTxdStore7LoadTxdEiPKc");
void TxdAddRef(int32) asm("_ZN9CTxdStore6AddRefEi");
void TxdPushCurrent() asm("_ZN9CTxdStore14PushCurrentTxdEv");
void TxdPopCurrent() asm("_ZN9CTxdStore13PopCurrentTxdEv");
void TxdSetCurrent(int32, const char*)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");
int32 TxdFindSlot(const char*) asm("_ZN9CTxdStore11FindTxdSlotEPKc");
void TxdRemove(int32) asm("_ZN9CTxdStore9RemoveTxdEi");
void TxdRemoveSlot(int32) asm("_ZN9CTxdStore13RemoveTxdSlotEi");
void* TexDbGetDatabase(const char*)
    asm("_ZN22TextureDatabaseRuntime11GetDatabaseEPKc");
void TexDbRegister(void*) asm("_ZN22TextureDatabaseRuntime8RegisterEPS_");
void TexDbUnregister(void*)
    asm("_ZN22TextureDatabaseRuntime10UnregisterEPS_");
CRGBA HudColoursGetRGBA(void*, uint8) asm("_ZN11CHudColours7GetRGBAEh");
void DrawTitleSafeArea() asm("_ZN7CWidget17DrawTitleSafeAreaEv");
void AsciiToGxtChar(const char*, uint16*) asm("_Z14AsciiToGxtCharPKcPt");
void ServiceLoadingTune(void*, float)
    asm("_ZN12CAudioEngine18ServiceLoadingTuneEf");
} // namespace ext

// Shared tail of Shutdown/DoPCScreenChange (inlined in both,
// TERAMATI): delete both splash textures if present, drop the
// "loadscs" TXD slot.
static void DeleteSplashesAndTxd() {
    if (CLoadingScreen::m_aSplashes[0].mpTexture)
        CLoadingScreen::m_aSplashes[0].Delete();
    if (CLoadingScreen::m_aSplashes[1].mpTexture)
        CLoadingScreen::m_aSplashes[1].Delete();
    int32 slot = ext::TxdFindSlot("loadscs");
    if (slot != -1) {
        ext::TxdRemove(slot);
        ext::TxdRemoveSlot(slot);
    }
}

void CLoadingScreen::Init(bool /*bLegalScreen*/, bool dont_reload) {
    if (m_bActive)
        return;
    if (!dont_reload)
        LoadSplashes(0, 0);
    m_currDisplayedSplash = -1;
    m_timeSinceLastScreen = (float)ext::RsTimer() / 1000.0f;
    m_bActive = true;
}

void CLoadingScreen::LoadSplashes(bool8 use_splash_id, uint8 id) {
    ext::FileMgrSetDir("MODELS\\TXD\\");
    int32 txdId = ext::TxdAddSlot("loadscs", "txd", false);
    ext::TxdLoad(txdId, "loadscs.txd");
    ext::TxdAddRef(txdId);
    ext::TxdPushCurrent();
    ext::TxdSetCurrent(txdId, nullptr);

    uint8 choices[7] = {0, 1, 2, 3, 4, 5, 6};
    uint8 splashOrder[7];
    char texName[20];
    int32 sizeOfChoicesArray = 7;
    void* menuDB = ext::TexDbGetDatabase("menu");
    ext::TexDbRegister(menuDB);

    for (int32 i = 0; i < 7; i++) {
        int32 choice = 0;
        if (i != 0) {
            choice = (int32)((float)(std::rand() & 0xffff) *
                             (1.0f / 65536.0f) *
                             (float)sizeOfChoicesArray);
        }
        splashOrder[i] = choices[choice];
        sizeOfChoicesArray--;
        for (int32 j = choice; j < sizeOfChoicesArray; j++)
            choices[j] = choices[j + 1];
    }
    // Quirk: rewrites splashOrder[6] with the leftover choices[0]
    // (same value the loop just stored there).
    splashOrder[6] = choices[0];

    if (!use_splash_id) {
        m_aSplashes[0].SetTexture(nullptr);
        std::sprintf(texName, "mobilesc%d", splashOrder[1]);
        m_aSplashes[1].SetTexture(texName);
    } else {
        // Quirk: texName is written but never used; no texture
        // is loaded on this path.
        std::strcpy(texName, id == 1 ? "nvidia" : "aex");
    }

    ext::TxdPopCurrent();
    ext::TexDbUnregister(menuDB);
    ext::FileMgrSetDir("");
}

float CLoadingScreen::GetClockTime(bool ignorePause) {
    float t = (float)ext::RsTimer() / 1000.0f;
    return ignorePause ? t : t - m_PauseTime;
}

void CLoadingScreen::Shutdown(bool) {
    m_bActive = false;
    DeleteSplashesAndTxd();
}

void CLoadingScreen::Pause() {
    // Empty in the locked build (single ret, TERAMATI).
}

void CLoadingScreen::Continue() {
    if (!m_bActive)
        return;
    m_bWantToPause = false;
    if (!m_bPaused)
        return;
    m_bPaused = false;
    m_PauseTime += (float)ext::RsTimer() / 1000.0f - m_ClockTimeOnPause;
}

void CLoadingScreen::NewChunkLoaded() {
    if (!m_bActive)
        return;
    // Quirk: percentage uses the count before incrementing.
    m_PercentLoaded =
        (float)m_numChunksLoaded * 99.999f / (float)m_nChunksToLoad;
    m_chunkBarAppeared = 1;
    m_numChunksLoaded++;
    DisplayPCScreen();
}

void CLoadingScreen::DisplayPCScreen() {
    if (!ext::RwCameraBeginUpdate(ext::SceneCamera()))
        return;
    ext::DefinedState2d();
    ext::RwRenderStateSet(12, reinterpret_cast<void*>(1));
    ext::EmuDropAltRenderTarget();
    RenderSplash();
    if (m_currDisplayedSplash >= 1 &&
        !(m_currDisplayedSplash == 1 && m_bFading))
        RenderLoadingBar();
    ext::RwCameraEndUpdate(ext::SceneCamera());
    ext::RsCameraShowRaster(ext::SceneCamera());
}

void CLoadingScreen::RenderSplash() {
    CSprite2d::InitPerFrame();
    CRect ScreenRect;
    ScreenRect.left = 0.0f;
    ScreenRect.top = (float)ext::RsGlobal.maximumHeight;
    ScreenRect.right = (float)ext::RsGlobal.maximumWidth;
    ScreenRect.bottom = 0.0f;

    if (m_currDisplayedSplash == 0 || !m_aSplashes[1].mpTexture) {
        LoadSplashes(0, 0);
        m_currDisplayedSplash = 1;
    }

    CRGBA ScreenColorBlack(0, 0, 0, 255);
    CSprite2d::DrawRect(ScreenRect, ScreenColorBlack);

    // Quirk: screenNum indexes m_aSplashes unchecked; values
    // outside [0, 1] read/write past the array in the original
    // too (dense BSS there, so it does not crash on device).
    int screenNum = m_currDisplayedSplash;
    float aspect = (float)ext::RsGlobal.maximumWidth /
                   (float)ext::RsGlobal.maximumHeight;
    if (screenNum != 0 && aspect >= 4.0f / 3.0f &&
        aspect <= 17.0f / 9.0f) {
        // Crop table in .rodata (TERAMATI): index is the splash
        // number parsed back out of the texture name.
        static const float cropTable[6] = {0.0f, 0.0f, 0.0f,
                                           0.5f, 0.5f, 1.0f};
        int32 splashId = -1;
        std::sscanf(m_aSplashes[screenNum].mpTexture->name,
                    "mobilesc%d", &splashId);
        float cropPercent = (uint32)splashId <= 5
                                ? cropTable[splashId]
                                : 0.5f;
        float width = std::fabs(ScreenRect.right - ScreenRect.left);
        float height = std::fabs(ScreenRect.top - ScreenRect.bottom);
        float f = std::fmaf(width * -3.0f, 0.25f, height);
        ScreenRect.bottom = cropPercent * f;
        ScreenRect.top = std::fmaf(cropPercent - 1.0f, f, height);
    } else {
        float half = std::fabs(ScreenRect.top - ScreenRect.bottom);
        half = (half + half) / 3.0f;
        float cx = (float)ext::RsGlobal.maximumWidth * 0.5f;
        ScreenRect.left = cx - half;
        ScreenRect.right = cx + half;
    }

    CRGBA ScreenColor(255, 255, 255, 255);
    ext::RwRenderStateSet(2, reinterpret_cast<void*>(3));
    ext::EmuGammaSet(0);
    if (!m_bReadyToDelete)
        m_aSplashes[m_currDisplayedSplash].Draw(ScreenRect, ScreenColor);
}

void CLoadingScreen::DoPCTitleFadeIn() {
    m_bFadeInNextSplashFromBlack = true;
    m_currDisplayedSplash = 0;
    m_bFading = true;
    for (uint32 i = 0; i < 50; i++) {
        m_FadeAlpha = (uint8)(int32)((float)i * 5.0f);
        DisplayPCScreen();
    }
    m_FadeAlpha = 255;
    DisplayPCScreen();
    m_bFading = false;
}

void CLoadingScreen::DoPCTitleFadeOut() {
    m_bFadeInNextSplashFromBlack = true;
    m_currDisplayedSplash = 0;
    m_bFading = true;
    for (uint32 i = 200; i != 0; i--) {
        m_FadeAlpha = 255;
        DisplayPCScreen();
    }
    for (uint32 i = 50; i != 0; i--) {
        m_FadeAlpha = (uint8)(int32)((float)i * 5.0f);
        DisplayPCScreen();
    }
    // Quirk: m_bFading stays set, m_FadeAlpha ends at 5.
    m_bFadeInNextSplashFromBlack = true;
}

void CLoadingScreen::SetChunksToLoad(int num, bool AddTo) {
    m_nChunksToLoad = AddTo ? num : num + 140;
}

void CLoadingScreen::DoPCScreenChange(Bool bLastOne, Bool change) {
    m_bFading = true;
    m_bActive = true;
    m_PercentLoaded = 0.0f;
    if (bLastOne) {
        m_nChunksToLoad = 140;
        m_bFadeOutCurrSplashToBlack = true;
    } else {
        m_numChunksLoaded = -1;
        m_nChunksToLoad = 140;
        if (change && m_currDisplayedSplash <= 0)
            m_currDisplayedSplash++;
    }
    m_FadeAlpha = 255;
    DisplayPCScreen();
    m_bFading = false;
    m_bFadeInNextSplashFromBlack = false;
    if (bLastOne) {
        m_bActive = false;
        DeleteSplashesAndTxd();
    }
}

void CLoadingScreen::RenderLoadingBar() {
    // Quirk: GetRGBA(5) is called once per component.
    uint8 barR = ext::HudColoursGetRGBA(ext::HudColourRaw, 5).r;
    uint8 barG = ext::HudColoursGetRGBA(ext::HudColourRaw, 5).g;
    uint8 barB = ext::HudColoursGetRGBA(ext::HudColourRaw, 5).b;
    CRGBA BarColor(barR, barG, barB, 255);

    float screenWidth = (float)ext::RsGlobal.maximumWidth;
    float screenHeight = (float)ext::RsGlobal.maximumHeight;
    ext::DrawTitleSafeArea();

    if (m_PercentLoaded > 100.0f || m_bLegalScreen ||
        m_PercentLoaded < 0.0f)
        return;

    float scaleY = screenHeight / 448.0f;
    float barYPos = std::fmaf(scaleY, -14.0f, screenHeight);
    float barHeightF = scaleY * 10.0f;
    int32 barHeight = (int32)barHeightF;
    float barXPos = barHeightF;
    int32 barWidth = (int32)std::fmaf(screenWidth / 640.0f, 640.0f,
                                      barHeightF * -2.0f);
    CSprite2d::DrawBarChart(barXPos, barYPos, (uint16)barWidth,
                            (uint8)barHeight, m_PercentLoaded, 0, 0, 1,
                            BarColor, CRGBA(0, 0, 0, 0));

    if (m_TimeBarAppeared == 0.0f)
        m_TimeBarAppeared = GetClockTime(false);
}

void CLoadingScreen::DisplayNextSplash() {
    if (m_currDisplayedSplash == 1 || m_bFading)
        return;
    m_FadeAlpha = 255;
    if (ext::RwCameraBeginUpdate(ext::SceneCamera())) {
        ext::DefinedState2d();
        RenderSplash();
        RenderLoadingBar();
        ext::RwCameraEndUpdate(ext::SceneCamera());
        ext::RsCameraShowRaster(ext::SceneCamera());
    }
    m_currDisplayedSplash++;
}

void CLoadingScreen::DisplayMessage(const char* pMsg) {
    std::strcpy(m_PopUpMessage, pMsg);
}

void CLoadingScreen::SetLoadingBarMsg(const char* pMsg,
                                      const char* pMsg2) {
    if (pMsg)
        ext::AsciiToGxtChar(pMsg, m_LoadingGxtMsg1);
    else
        m_LoadingGxtMsg1[0] = 0;
    if (pMsg2)
        ext::AsciiToGxtChar(pMsg2, m_LoadingGxtMsg2);
    else
        m_LoadingGxtMsg2[0] = 0;
}

void CLoadingScreen::Update() {
    if (m_TimeBarAppeared > 0.0f) {
        float clockTime = GetClockTime(false);
        m_PercentLoaded = std::fmin(
            (clockTime - m_TimeBarAppeared) * 100.0f /
                (36.0f - (m_TimeBarAppeared - m_TimeStartedLoading)),
            100.0f);
    }

    if (!m_bReadyToDelete) {
        if (m_bLegalScreen &&
            GetClockTime(false) - m_TimeStartedLoading > 5.5f)
            DisplayNextSplash();
        if (m_bSignalDelete && !m_bFading &&
            m_PercentLoaded >= 100.0f) {
            m_bReadyToDelete = true;
            m_bFadeOutCurrSplashToBlack = true;
            m_bFading = true;
            m_FadeAlpha = 0;
            m_StartFadeTime = GetClockTime(false);
        }
    }

    if (m_bFading) {
        float fadeTime = GetClockTime(false) - m_StartFadeTime;
        float fadeDuration =
            (m_currDisplayedSplash >= 0 &&
             (m_bLegalScreen || m_bFadeInNextSplashFromBlack))
                ? 0.6f
                : 2.0f;
        if (fadeTime > fadeDuration) {
            m_bFading = false;
            m_FadeAlpha = 255;
            if (m_bLegalScreen && m_bFadeOutCurrSplashToBlack) {
                m_bFadeOutCurrSplashToBlack = false;
                m_bLegalScreen = false;
                m_bFadeInNextSplashFromBlack = true;
                DisplayNextSplash();
            } else {
                m_bFadeOutCurrSplashToBlack = false;
                m_bFadeInNextSplashFromBlack = false;
            }
        } else {
            m_FadeAlpha =
                (uint8)(int32)(fadeTime / fadeDuration * 255.0f);
        }
    } else {
        m_FadeAlpha = 255;
    }

    if (m_bLegalScreen)
        return;
    float fLoadingTuneFadeVolume;
    if (m_bFadeInNextSplashFromBlack)
        fLoadingTuneFadeVolume = (float)m_FadeAlpha / 255.0f;
    else if (m_bFadeOutCurrSplashToBlack)
        fLoadingTuneFadeVolume = (255.0f - (float)m_FadeAlpha) / 255.0f;
    else
        // Deliberate deviation: the original divides 1.0f by a
        // stale register here (usually the fade duration or
        // 100.0f, path-dependent — BELUM TERBUKTI what the source
        // intended); 1.0f is the only sane reading.
        fLoadingTuneFadeVolume = 1.0f;
    ext::ServiceLoadingTune(ext::AudioEngineRaw,
                            fLoadingTuneFadeVolume);
}

void CLoadingScreen::StartFading() {
    m_bFading = true;
    m_FadeAlpha = 0;
    m_StartFadeTime = GetClockTime(false);
}
