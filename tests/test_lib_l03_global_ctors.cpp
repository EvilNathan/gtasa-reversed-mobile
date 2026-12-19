// Host test for L03 global constructors. External ctors are
// stubbed here only (record + minimal byte writes).
#include "../source/library/global_ctors/L03GlobalCtors.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

using namespace gtasa_lib_l03;

static int g_fail = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); g_fail++; } } while (0)

static int g_crgbaCalls = 0, g_colCalls = 0, g_spriteCalls = 0;
static int g_clothesCalls = 0, g_brainsCalls = 0, g_menuCalls = 0;
static std::vector<std::pair<DtorId, void*>> g_atexit;
static uint8_t g_lastCrgb[4];

// Stubs for the batch4 array-dtor bodies: storage + sinks
// recording (label, offset from array base).
static std::vector<std::string> g_dtorLog;
extern "C" {
alignas(8) unsigned char _ZN14CTempColModels17ms_colModelCutObjE[20 * 0x38];
alignas(8) unsigned char _ZN8CGarages8aGaragesE[50 * 0xF4];
alignas(8) unsigned char _ZN6CGlass11aGlassPanesE[45 * 0x78];
alignas(8) unsigned char _ZN13CWaterCannons8aCannonsE[3 * 0x3F8];
alignas(8) unsigned char _ZTV14CAEAudioEntity[64];
alignas(8) unsigned char _ZTV25CAEWaterCannonAudioEntity[64];
static void logDtor(const char* n, const unsigned char* base, void* o) {
    g_dtorLog.push_back(std::string(n) + "@" +
        std::to_string((long long)(static_cast<unsigned char*>(o) - base)));
}
void _ZN9CColModelD1Ev(void* o) {
    logDtor("CColModelD1", _ZN14CTempColModels17ms_colModelCutObjE, o);
}
void _ZN8CAESoundD1Ev(void* o) {
    // garages (elem+0x10) vs watercannon (sub+0x10): log both
    // bases; checks below use the matching one.
    logDtor("CAESoundD1G", _ZN8CGarages8aGaragesE, o);
    logDtor("CAESoundD1W", _ZN13CWaterCannons8aCannonsE, o);
}
void _ZN7CMatrixD1Ev(void* o) {
    logDtor("CMatrixD1", _ZN6CGlass11aGlassPanesE, o);
}
void _ZN25CAEWaterCannonAudioEntity9TerminateEv(void* o) {
    // vptr must already be the watercannon vtable+0x10 here.
    const void* v;
    std::memcpy(&v, o, sizeof(v));
    logDtor(v == _ZTV25CAEWaterCannonAudioEntity + 0x10
                ? "TerminateW"
                : "TerminateBAD",
            _ZN13CWaterCannons8aCannonsE, o);
}
} // extern "C"

int main() {
    // Poison storage so zero-writes are observable.
    std::memset(&g_globals, 0xAA, sizeof(g_globals));
    g_globals.rsGlobalField8 = 1000;
    static const uint8_t kVtable[0x20] = {};
    g_hooks.crgbaCtor = [](void* obj, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
        g_crgbaCalls++;
        uint8_t* p = static_cast<uint8_t*>(obj);
        p[0] = r; p[1] = g; p[2] = b; p[3] = a;
        std::memcpy(g_lastCrgb, p, 4);
    };
    g_hooks.colModelCtor = [](void*) { g_colCalls++; };
    g_hooks.sprite2dCtor = [](void*) { g_spriteCalls++; };
    g_hooks.pedClothesDescCtor = [](void*) { g_clothesCalls++; };
    g_hooks.scriptsForBrainsCtor = [](void*) { g_brainsCalls++; };
    g_hooks.mobileMenuInitGameVars = [](void*) { g_menuCalls++; };
    g_hooks.cxaAtexit = [](DtorId d, void* o) { g_atexit.emplace_back(d, o); };
    g_hooks.vtableES2TextureContainer = kVtable;
    g_hooks.vtableCAEDoorAudioEntity = kVtable;
    g_hooks.vtableCAEWaterCannonAudioEntity = kVtable;
    g_hooks.vtableCAEExplosionAudioEntity = kVtable;

    Init_EmuImmRendering();
    CHECK(g_globals.desc[0] == 0 && g_globals.desc[0x78] == 0);
    CHECK(g_globals.desc[1] == 0xAA); // untouched byte
    CHECK(g_globals.globalColor[0] == 1.0f && g_globals.globalColor[3] == 1.0f);

    Init_EmuLighting();
    float f;
    std::memcpy(&f, g_globals.emulatorLights[7] + 0x58, 4);
    CHECK(f == 180.0f);
    CHECK(g_globals.ambientLightColor[0] == 0.2f);
    CHECK(g_globals.materialDiffuse[0] == 0.8f);
    CHECK(g_globals.materialSpecular[3] == 1.0f);

    Init_EmuMatrices();
    std::memcpy(&f, g_globals.textureStack + 7 * 0x44 + 0x3C, 4);
    CHECK(f == 1.0f);
    CHECK(g_globals.modelViewStack[0x40] == 1);
    uint32_t top;
    std::memcpy(&top, g_globals.projectionStack + 0x220, 4);
    CHECK(top == 0);

    Init_ImplArrays(); Init_RQES2Buffer(); Init_RQES2Shader();
    Init_RQES2Texture(); Init_RQBuffer();
    CHECK(g_globals.staticState[0xDF] == 0);
    CHECK(g_globals.es2ShaderABindings[0] == 1);
    CHECK(g_globals.curClearColor[0] == -1.0f);
    const void* vptr;
    std::memcpy(&vptr, g_globals.es2TexPool, sizeof(vptr));
    CHECK(vptr == kVtable + 0x10);

    Init_BatexdbRuntime(); Init_AEMP3BankLoader(); Init_OALManagement();
    Init_MobileMenu();
    CHECK(g_menuCalls == 1);
    std::memcpy(&f, g_globals.gMobileMenu + 0x78, 4);
    CHECK(f == 1100.0f);
    CHECK(g_globals.gMobileMenu[0x8E] == 1);

    Init_TouchInterface();
    CHECK(g_globals.widgetPosition[137][2] == 10.0f);
    CHECK(g_globals.vecCachedPos[0] == 0 && g_globals.vecCachedPos[8] == 0xAA);

    Init_Widget();
    CHECK(g_globals.swipeDistance == 1000.0f * 0.015f);
    Init_WidgetButton();
    Init_WidgetListShop();
    CHECK(g_globals.widgetListShopFileEntry[799][0x50] == 255);
    CHECK(g_globals.widgetListShopFileEntry[0][0x54] == 0);

    Init_CustomBuildingDNPipeline(); Init_CustomCarEnvMapPipeline();
    CHECK(g_globals.colMissionCustomBuildingDN[2][3] == 100); // tube alpha
    Init_PC_GrassRenderer();
    CHECK(g_globals.ppTriPlantBuffer[0xD2F] == 0);
    Init_PC_PlantsMgr(); Init_MBlur();
    CHECK(g_globals.drunkColor[0] == 128 && g_globals.drunkColor[3] == 255);

    Init_TempColModels();
    CHECK(g_colCalls == 32);
    Init_CarCtrl(); Init_EntryExits();
    Init_GameLogic();
    CHECK(g_globals.areaSanFran[0] == 28.0f && g_globals.areaSanFran[26] == 0.0f);
    CHECK(g_globals.areaLasVegas[28] == 3000.0f && g_globals.areaLasVegas[29] == 0.0f);
    Init_Garages();
    std::memcpy(&vptr, g_globals.aGarages[49] + 0x54, sizeof(vptr));
    CHECK(vptr == kVtable + 0x10);
    Init_PathFind();
    uint16_t h;
    std::memcpy(&h, g_globals.aNodesToBeCleared[4999], 2);
    CHECK(h == 0xFFFF);
    std::memcpy(&h, g_globals.nodeList[31], 2);
    CHECK(h == 0xFFFF);
    Init_Phones(); Init_Pickups(); Init_RoadBlocks();
    std::memcpy(&h, g_globals.roadBlockNodes[324], 2);
    CHECK(h == 0xFFFF);

    Init_Script();
    CHECK(g_brainsCalls == 1);
    CHECK(g_spriteCalls == 1 + 128);
    CHECK(g_globals.missionCleanUp[0x258] == 0);
    Init_Script11(); Init_Script12(); Init_Script13(); Init_Script4();
    Init_Script6(); Init_Script7(); Init_Script8(); Init_Script9();
    // CRGBA: 14 COLMISSION TUs x4 + plants + mblur + 800 shop temps
    CHECK(g_crgbaCalls == 14 * 4 + 2 + 800);
    CHECK(g_globals.colMissionScript9[1][1] == 255);

    Init_SetPieces();
    CHECK(g_globals.aSetPieces[209][0x1C] == 0);
    Init_Shopping();
    CHECK(g_clothesCalls == 1);
    Init_Floater(); Init_Glass(); Init_WaterCannon(); Init_Explosion();
    CHECK(g_globals.aGlassPanes[44][0x48] == 0);
    std::memcpy(&vptr, g_globals.aCannons[2] + 0x330, sizeof(vptr));
    CHECK(vptr == kVtable + 0x10);
    CHECK(g_globals.explosionAudioEntity[0x90] == 0);

    // __cxa_atexit registrations: count from disassembly.
    // ImplArrays1 RQES2Shader2 RQES2Texture1 batexdb3 AEMP3 3 OAL2
    // MobileMenu1 Touch1 WidgetButton1 Shop1 Plants2 TempCol
    // (1+1+11) GameLogic1 Garages1 Phones1 Script3 Floater1
    // Glass1 WaterCannon1 Explosion1 = 41
    CHECK(g_atexit.size() == 41u);
    int nullObj = 0;
    for (auto& e : g_atexit) if (!e.second) nullObj++;
    CHECK(nullObj == 12); // array-dtor wrappers (x1 = xzr)


    // Batch4 array dtors (disasm ab39a4ce): reverse order,
    // exact offsets, vptr stores.
    g_dtorLog.clear();
    GlobalArrayDtor_TempColModels();
    CHECK(g_dtorLog.size() == 20u);
    CHECK(g_dtorLog.front() == "CColModelD1@" + std::to_string(19 * 0x38));
    CHECK(g_dtorLog.back() == "CColModelD1@0");
    g_dtorLog.clear();
    GlobalArrayDtor_Garages();
    CHECK(g_dtorLog.size() == 100u); // 2 log lines per call
    CHECK(g_dtorLog.front() ==
          "CAESoundD1G@" + std::to_string(49 * 0xF4 + 0x64));
    std::memcpy(&vptr, _ZN8CGarages8aGaragesE + 0x54, sizeof(vptr));
    CHECK(vptr == _ZTV14CAEAudioEntity + 0x10);
    std::memcpy(&vptr, _ZN8CGarages8aGaragesE + 49 * 0xF4 + 0x54, sizeof(vptr));
    CHECK(vptr == _ZTV14CAEAudioEntity + 0x10);
    g_dtorLog.clear();
    GlobalArrayDtor_Glass();
    CHECK(g_dtorLog.size() == 45u);
    CHECK(g_dtorLog.front() == "CMatrixD1@" + std::to_string(44 * 0x78));
    CHECK(g_dtorLog.back() == "CMatrixD1@0");
    g_dtorLog.clear();
    GlobalArrayDtor_WaterCannon();
    // per cannon: TerminateW, CAESoundD1G, CAESoundD1W
    CHECK(g_dtorLog.size() == 9u);
    CHECK(g_dtorLog[0] ==
          "TerminateW@" + std::to_string(2 * 0x3F8 + 0x330));
    CHECK(g_dtorLog[2] ==
          "CAESoundD1W@" + std::to_string(2 * 0x3F8 + 0x340));
    CHECK(g_dtorLog[6] == "TerminateW@" + std::to_string(0x330));
    std::memcpy(&vptr, _ZN13CWaterCannons8aCannonsE + 0x330, sizeof(vptr));
    CHECK(vptr == _ZTV14CAEAudioEntity + 0x10); // final store

    if (g_fail == 0) std::printf("test_lib_l03_global_ctors: ALL PASS\n");
    return g_fail ? 1 : 0;
}
