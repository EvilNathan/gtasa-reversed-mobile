#include "L03GlobalCtors.h"

#include <cstring>

// Bodies from the arm64 disassembly; see header for labelling.
// Only offsets/values the original stores are written here —
// other bytes keep whatever static (.data/.bss) initialisation
// gave them, exactly as in the original.

// Externals for the array-dtor bodies below: real mangled
// globals/sinks/vtables (definitions in source/game).
extern "C" {
extern unsigned char _ZN14CTempColModels17ms_colModelCutObjE[];
extern unsigned char _ZN8CGarages8aGaragesE[];
extern unsigned char _ZN6CGlass11aGlassPanesE[];
extern unsigned char _ZN13CWaterCannons8aCannonsE[];
extern unsigned char _ZTV14CAEAudioEntity[];
extern unsigned char _ZTV25CAEWaterCannonAudioEntity[];
void _ZN9CColModelD1Ev(void*);
void _ZN8CAESoundD1Ev(void*);
void _ZN7CMatrixD1Ev(void*);
void _ZN25CAEWaterCannonAudioEntity9TerminateEv(void*);
} // extern "C"

namespace gtasa_lib_l03 {

Hooks g_hooks;
Globals g_globals;

namespace {

void Atexit(DtorId dtor, void* object) {
    if (g_hooks.cxaAtexit) g_hooks.cxaAtexit(dtor, object);
}
void Crgba(void* obj, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    if (g_hooks.crgbaCtor) g_hooks.crgbaCtor(obj, r, g, b, a);
}
void PutU8(void* base, std::size_t off, uint8_t v) {
    static_cast<uint8_t*>(base)[off] = v;
}
void PutU16(void* base, std::size_t off, uint16_t v) {
    std::memcpy(static_cast<uint8_t*>(base) + off, &v, 2);
}
void PutU32(void* base, std::size_t off, uint32_t v) {
    std::memcpy(static_cast<uint8_t*>(base) + off, &v, 4);
}
void PutU64(void* base, std::size_t off, uint64_t v) {
    std::memcpy(static_cast<uint8_t*>(base) + off, &v, 8);
}
void PutF32(void* base, std::size_t off, float v) {
    std::memcpy(static_cast<uint8_t*>(base) + off, &v, 4);
}
void PutFloat4(void* base, std::size_t off, float x, float y, float z, float w) {
    PutF32(base, off, x); PutF32(base, off + 4, y);
    PutF32(base, off + 8, z); PutF32(base, off + 12, w);
}
void PutVptr(void* base, std::size_t off, const void* vtable) {
    // Original stores vtable+0x10 (address point).
    const void* p = vtable ? static_cast<const uint8_t*>(vtable) + 0x10 : nullptr;
    std::memcpy(static_cast<uint8_t*>(base) + off, &p, sizeof(p));
}
// 7-element 0x14-stride descriptor array: byte 0 at each +0.
void InitDescArray(uint8_t* desc) {
    for (int i = 0; i < 7; i++) PutU8(desc, i * 0x14, 0);
}
// COLMISSIONMARKER/ARROW/TUBE/TORUS per-TU CRGBA copies.
void InitColMission(uint8_t (&cols)[4][4]) {
    Crgba(cols[0], 255, 0, 0, 255);
    Crgba(cols[1], 255, 255, 0, 255);
    Crgba(cols[2], 255, 0, 0, 100);
    Crgba(cols[3], 255, 0, 0, 255);
}
// 16-byte container (TDBArray/OSArray): zeroed, dtor registered.
void InitContainer16(uint8_t* obj, DtorId dtor) {
    PutU64(obj, 0, 0);
    PutU64(obj, 8, 0);
    Atexit(dtor, obj);
}

} // namespace

void Init_EmuImmRendering() {
    InitDescArray(g_globals.desc);
    PutFloat4(g_globals.globalColor, 0, 1.0f, 1.0f, 1.0f, 1.0f);
}

void Init_EmuLighting() {
    // 8 lights, stride 0x6C (TERAMATI pattern, unrolled).
    for (int i = 0; i < 8; i++) {
        uint8_t* light = g_globals.emulatorLights[i];
        PutU16(light, 0x00, 0);
        PutFloat4(light, 0x04, 0.0f, 0.0f, 0.0f, 1.0f);
        PutFloat4(light, 0x14, 1.0f, 1.0f, 1.0f, 1.0f);
        PutFloat4(light, 0x24, 0.0f, 0.0f, 0.0f, 1.0f);
        PutU64(light, 0x34, 0);
        PutFloat4(light, 0x3C, 1.0f, 0.0f, 0.0f, 0.0f);
        PutFloat4(light, 0x4C, -1.0f, 0.0f, 0.0f, 180.0f);
        PutFloat4(light, 0x5C, 1.0f, 0.0f, 0.0f, 1.0f);
    }
    PutFloat4(g_globals.ambientLightColor, 0, 0.2f, 0.2f, 0.2f, 1.0f);
    PutFloat4(g_globals.materialAmbient, 0, 0.2f, 0.2f, 0.2f, 1.0f);
    PutFloat4(g_globals.materialDiffuse, 0, 0.8f, 0.8f, 0.8f, 1.0f);
    PutFloat4(g_globals.materialSpecular, 0, 0.0f, 0.0f, 0.0f, 1.0f);
    PutFloat4(g_globals.materialEmissive, 0, 0.0f, 0.0f, 0.0f, 1.0f);
}

void Init_EmuMatrices() {
    // 4 stacks; each: 8 identity matrices (16 floats, stride
    // 0x44, byte 1 at +0x40) and u32 0 at +0x220.
    uint8_t* stacks[4] = {g_globals.modelViewStack, g_globals.viewStack,
                          g_globals.projectionStack, g_globals.textureStack};
    for (uint8_t* stack : stacks) {
        for (int m = 0; m < 8; m++) {
            uint8_t* mat = stack + m * 0x44;
            for (int i = 0; i < 16; i++)
                PutF32(mat, i * 4, (i % 5 == 0) ? 1.0f : 0.0f);
            PutU8(mat, 0x40, 1);
        }
        PutU32(stack, 0x220, 0);
    }
}

void Init_ImplArrays() {
    std::memset(g_globals.staticState, 0, 0xE0);
    Atexit(DtorId::ArrayState, g_globals.staticState);
}

void Init_RQES2Buffer() { InitDescArray(g_globals.activeDesc); }

void Init_RQES2Shader() {
    PutU8(g_globals.es2ShaderABindings, 0, 1);
    PutFloat4(g_globals.es2ShaderABindings, 4, 1.0f, 1.0f, 1.0f, 1.0f);
    InitContainer16(g_globals.pixelShaders, DtorId::TDBArrayRQCompiledShader);
    InitContainer16(g_globals.vertexShaders, DtorId::TDBArrayRQCompiledShader);
}

void Init_RQES2Texture() {
    PutU64(g_globals.es2TexPool, 0x10, 0);
    PutU64(g_globals.es2TexPool, 0x18, 0);
    PutVptr(g_globals.es2TexPool, 0, g_hooks.vtableES2TextureContainer);
    PutU64(g_globals.es2TexPool, 8, 0);
    Atexit(DtorId::ES2ResourceContainer, g_globals.es2TexPool);
    PutFloat4(g_globals.curClearColor, 0, -1.0f, -1.0f, -1.0f, -1.0f);
}

void Init_RQBuffer() { InitDescArray(g_globals.cachedDescription); }

void Init_BatexdbRuntime() {
    InitContainer16(g_globals.texDbRegistered, DtorId::TDBArrayTexDbRuntimePtr);
    InitContainer16(g_globals.texDbLoaded, DtorId::TDBArrayTexDbRuntimePtr);
    InitContainer16(g_globals.texDbDetailTextures, DtorId::TDBArrayRwTexturePtr);
}

void Init_AEMP3BankLoader() {
    InitContainer16(g_globals.bankInfo, DtorId::OSArrayBankData);
    InitContainer16(g_globals.loaderTasks, DtorId::OSArrayLoadTaskPtr);
    InitContainer16(g_globals.finishedTasks, DtorId::OSArrayLoadTaskPtr);
}

void Init_OALManagement() {
    InitContainer16(g_globals.oalTrashCan, DtorId::OSArrayOALBasePtr);
    InitContainer16(g_globals.oalActiveSources, DtorId::OSArrayOALSourcePtr);
}

void Init_MobileMenu() {
    uint8_t* menu = g_globals.gMobileMenu;
    PutU8(menu, 0x6D, 0);
    std::memset(menu + 0x20, 0, 0x20);
    PutF32(menu, 0x78, 1100.0f);
    PutF32(menu, 0x7C, 320.0f);
    PutF32(menu, 0x80, 224.0f);
    PutU8(menu, 0x8D, 0);
    PutU16(menu, 0x74, 0);
    if (g_hooks.mobileMenuInitGameVars)
        g_hooks.mobileMenuInitGameVars(menu);
    PutU8(menu, 0x8E, 1);
    Atexit(DtorId::MobileMenu, menu);
}

void Init_TouchInterface() {
    for (auto& pos : g_globals.widgetPosition) {
        pos[0] = 0.0f; pos[1] = 0.0f; pos[2] = 10.0f; pos[3] = 10.0f;
    }
    Atexit(DtorId::TouchInterfaceArray, nullptr);
    PutU64(g_globals.vecCachedPos, 0, 0);
    PutU64(g_globals.vecCachedDelta, 0, 0);
}

void Init_Widget() {
    // SWIPE_DISTANCE = (float)*(int32*)(RsGlobal+8) * 0.015f
    // (constant at .rodata 0x7338D4, TERAMATI).
    float swipe = static_cast<float>(g_globals.rsGlobalField8) * 0.015f;
    PutU64(g_globals.vecTouchAnchor, 0, 0);
    g_globals.swipeDistance = swipe;
}

void Init_WidgetButton() {
    if (g_hooks.sprite2dCtor)
        g_hooks.sprite2dCtor(g_globals.widgetButtonStaticSprite);
    Atexit(DtorId::CSprite2d, g_globals.widgetButtonStaticSprite);
}

void Init_WidgetListShop() {
    // 800 entries, stride 0x58. Original constructs a temporary
    // CRGBA(255,255,255,255) per entry and copies its 4 bytes to
    // +0x50..+0x53; reproduced via the hook on a temp object.
    for (auto& entry : g_globals.widgetListShopFileEntry) {
        uint8_t temp[4] = {0, 0, 0, 0};
        PutU8(entry, 0x00, 0);
        PutU8(entry, 0x20, 0);
        PutFloat4(entry, 0x40, 0.0f, 1.0f, 1.0f, 0.0f);
        Crgba(temp, 255, 255, 255, 255);
        PutU8(entry, 0x54, 0);
        PutU8(entry, 0x50, temp[0]);
        PutU8(entry, 0x51, temp[1]);
        PutU8(entry, 0x52, temp[2]);
        PutU8(entry, 0x53, temp[3]);
    }
    Atexit(DtorId::WidgetListShopArray, nullptr);
}

void Init_CustomBuildingDNPipeline() { InitColMission(g_globals.colMissionCustomBuildingDN); }
void Init_CustomCarEnvMapPipeline() { InitColMission(g_globals.colMissionCustomCarEnvMap); }

void Init_PC_GrassRenderer() {
    PutU32(g_globals.ppTriPlantBuffer, 0, 0);
    PutU32(g_globals.ppTriPlantBuffer, 0xD08, 0);
    std::memset(g_globals.ppTriPlantBuffer + 0xD10, 0, 0x20);
}

void Init_PC_PlantsMgr() {
    Crgba(g_globals.plantMgrAmbientColor, 255, 255, 255, 255);
    Atexit(DtorId::PlantsMgrArray1, nullptr);
    Atexit(DtorId::PlantsMgrArray2, nullptr);
}

void Init_MBlur() { Crgba(g_globals.drunkColor, 128, 128, 128, 255); }

void Init_TempColModels() {
    auto colModel = [](uint8_t* obj) {
        if (g_hooks.colModelCtor) g_hooks.colModelCtor(obj);
    };
    colModel(g_globals.colModelBBox);
    Atexit(DtorId::CColModel, g_globals.colModelBBox);
    for (auto& cut : g_globals.colModelCutObj) colModel(cut);
    Atexit(DtorId::TempColModelsCutObjArray, nullptr);
    uint8_t* singles[] = {g_globals.colModelPed1, g_globals.colModelPed2,
                          g_globals.colModelDoor1, g_globals.colModelBumper1,
                          g_globals.colModelPanel1, g_globals.colModelBonnet1,
                          g_globals.colModelBoot1, g_globals.colModelWheel1,
                          g_globals.colModelBodyPart1, g_globals.colModelBodyPart2,
                          g_globals.colModelWeapon};
    for (uint8_t* obj : singles) {
        colModel(obj);
        Atexit(DtorId::CColModel, obj);
    }
}

void Init_CarCtrl() { InitColMission(g_globals.colMissionCarCtrl); }
void Init_EntryExits() { InitColMission(g_globals.colMissionEntryExits); }

void Init_GameLogic() {
    for (auto& slot : g_globals.savedWeaponSlots) {
        PutU16(slot, 0x14, 0);
        PutU64(slot, 0x18, 0);
    }
    Atexit(DtorId::GameLogicArray, nullptr);
    // Area polygons copied from .rodata 0x740440.. (TERAMATI).
    static const float kSanFran[27] = {
        28.0f, -3000.0f, 0.0f, -30.0f, -1280.0f, 0.0f, -148.0f, -911.0f,
        0.0f, -487.0f, -372.0f, 0.0f, -1028.0f, -424.0f, 0.0f, -1145.0f,
        479.0f, 0.0f, -1461.0f, 1488.0f, 0.0f, -3000.0f, 1668.0f, 0.0f,
        -3000.0f, -3000.0f, 0.0f};
    static const float kLasVegas[30] = {
        3000.0f, 535.0f, 0.0f, 1759.0f, 576.0f, 0.0f, 989.0f, 693.0f,
        0.0f, -128.0f, 490.0f, 0.0f, -845.0f, 707.0f, 0.0f, -1477.0f,
        1677.0f, 0.0f, -2154.0f, 2497.0f, 0.0f, -2971.0f, 2180.0f, 0.0f,
        -3000.0f, 3000.0f, 0.0f, 3000.0f, 3000.0f, 0.0f};
    std::memcpy(g_globals.areaSanFran, kSanFran, sizeof(kSanFran));
    std::memcpy(g_globals.areaLasVegas, kLasVegas, sizeof(kLasVegas));
}

void Init_Garages() {
    // 50 garages, stride 0xF4; CAEDoorAudioEntity subobject at
    // +0x54 (vptr), qword 0 at +0x74, qword 0 at +0xE4, u32 0
    // at +0xEC (TERAMATI store widths).
    for (auto& garage : g_globals.aGarages) {
        PutU64(garage, 0x74, 0);
        PutVptr(garage, 0x54, g_hooks.vtableCAEDoorAudioEntity);
        PutU64(garage, 0xE4, 0);
        PutU32(garage, 0xEC, 0);
    }
    Atexit(DtorId::GaragesArray, nullptr);
}

void Init_PathFind() {
    PutU16(g_globals.emptyNodeAddress, 0, 0xFFFF);
    for (auto& node : g_globals.aNodesToBeCleared)
        PutU16(node, 0, 0xFFFF);
    for (auto& node : g_globals.nodeList)
        PutU16(node, 0, 0xFFFF);
    for (auto& node : g_globals.aExteriorNodeLinkedTo)
        PutU16(node, 0, 0xFFFF);
}

void Init_Phones() {
    // No stores at all: only the dtor registration (TERAMATI).
    Atexit(DtorId::CPhoneInfo, g_globals.gPhoneInfo);
}

void Init_Pickups() { InitColMission(g_globals.colMissionPickups); }

void Init_RoadBlocks() {
    for (auto& node : g_globals.roadBlockNodes)
        PutU16(node, 0, 0xFFFF);
}

void Init_Script() {
    InitColMission(g_globals.colMissionScript);
    PutU8(g_globals.missionCleanUp, 0x258, 0);
    for (int i = 0; i < 75; i++) {
        PutU8(g_globals.missionCleanUp, i * 8, 0);
        PutU32(g_globals.missionCleanUp, i * 8 + 4, 0);
    }
    if (g_hooks.scriptsForBrainsCtor)
        g_hooks.scriptsForBrainsCtor(g_globals.scriptsForBrains);
    Atexit(DtorId::ScriptArray1, nullptr);
    Atexit(DtorId::ScriptArray2, nullptr);
    for (auto& sprite : g_globals.scriptSprites) {
        if (g_hooks.sprite2dCtor) g_hooks.sprite2dCtor(sprite);
    }
    Atexit(DtorId::ScriptSpritesArray, nullptr);
}

void Init_Script11() { InitColMission(g_globals.colMissionScript11); }
void Init_Script12() { InitColMission(g_globals.colMissionScript12); }
void Init_Script13() { InitColMission(g_globals.colMissionScript13); }
void Init_Script4() { InitColMission(g_globals.colMissionScript4); }
void Init_Script6() { InitColMission(g_globals.colMissionScript6); }
void Init_Script7() { InitColMission(g_globals.colMissionScript7); }
void Init_Script8() { InitColMission(g_globals.colMissionScript8); }
void Init_Script9() { InitColMission(g_globals.colMissionScript9); }

void Init_SetPieces() {
    for (auto& piece : g_globals.aSetPieces) {
        PutU8(piece, 0x1C, 0);
        PutU32(piece, 0, 0);
    }
}

void Init_Shopping() {
    // Tail-call to CPedClothesDesc ctor; no atexit (TERAMATI).
    if (g_hooks.pedClothesDescCtor)
        g_hooks.pedClothesDescCtor(g_globals.gStoredClothesState);
}

void Init_Floater() {
    PutU64(g_globals.modBuoyancy, 0x50, 0);
    PutU32(g_globals.modBuoyancy, 0x58, 0);
    Atexit(DtorId::CBuoyancy, g_globals.modBuoyancy);
}

void Init_Glass() {
    for (auto& pane : g_globals.aGlassPanes) {
        PutU64(pane, 0x40, 0);
        PutU64(pane, 0x48, 0);
    }
    Atexit(DtorId::GlassArray, nullptr);
}

void Init_WaterCannon() {
    // CAEWaterCannonAudioEntity subobject at +0x330 per cannon.
    for (auto& cannon : g_globals.aCannons)
        PutVptr(cannon, 0x330, g_hooks.vtableCAEWaterCannonAudioEntity);
    for (auto& cannon : g_globals.aCannons) {
        PutU64(cannon, 0x350, 0);
        PutU8(cannon, 0x3C0, 0);
    }
    Atexit(DtorId::WaterCannonArray, nullptr);
}

void Init_Explosion() {
    PutU64(g_globals.explosionAudioEntity, 0x20, 0);
    PutVptr(g_globals.explosionAudioEntity, 0,
            g_hooks.vtableCAEExplosionAudioEntity);
    PutU8(g_globals.explosionAudioEntity, 0x90, 0);
    Atexit(DtorId::CAEAudioEntity, g_globals.explosionAudioEntity);
}


// __cxx_global_array_dtor 0x232E84 (TempColModels.cpp):
// CColModel::~CColModel on ms_colModelCutObj[19..0], stride
// 0x38, unrolled reverse (TERAMATI disasm ab39a4ce).
void GlobalArrayDtor_TempColModels() {
    for (int i = 19; i >= 0; --i)
        _ZN9CColModelD1Ev(_ZN14CTempColModels17ms_colModelCutObjE +
                          i * 0x38);
}

// __cxx_global_array_dtor 0x2333EC (garages.cpp): loop
// aGarages[49..0], stride 0xF4; audio subobject at
// element+0x54: store CAEAudioEntity vtable+0x10 at
// element+0x54, then CAESound::~CAESound(element+0x64)
// (TERAMATI disasm: arg awal base+0x2F18, vptr di
// arg-0x10; batch36, cocok Init garage +0x54).
void GlobalArrayDtor_Garages() {
    for (int i = 49; i >= 0; --i) {
        unsigned char* elem = _ZN8CGarages8aGaragesE + i * 0xF4;
        PutVptr(elem, 0x54, _ZTV14CAEAudioEntity);
        _ZN8CAESoundD1Ev(elem + 0x64);
    }
}

// __cxx_global_array_dtor 0x239240 (glass.cpp):
// CMatrix::~CMatrix on aGlassPanes[44..0] (matrix at +0),
// stride 0x78, unrolled reverse (TERAMATI).
void GlobalArrayDtor_Glass() {
    for (int i = 44; i >= 0; --i)
        _ZN7CMatrixD1Ev(_ZN6CGlass11aGlassPanesE + i * 0x78);
}

// __cxx_global_array_dtor 0x239BCC (watercannon.cpp):
// aCannons[2..0], stride 0x3F8, audio subobject +0x330; per
// cannon store CAEWaterCannonAudioEntity vtable+0x10 at
// sub+0, Terminate(sub), store CAEAudioEntity vtable+0x10 at
// sub+0, CAESound::~CAESound(sub+0x10) (TERAMATI; vtable
// pointers loaded once in the original, same values).
void GlobalArrayDtor_WaterCannon() {
    for (int i = 2; i >= 0; --i) {
        unsigned char* sub = _ZN13CWaterCannons8aCannonsE +
                             i * 0x3F8 + 0x330;
        PutVptr(sub, 0, _ZTV25CAEWaterCannonAudioEntity);
        _ZN25CAEWaterCannonAudioEntity9TerminateEv(sub);
        PutVptr(sub, 0, _ZTV14CAEAudioEntity);
        _ZN8CAESoundD1Ev(sub + 0x10);
    }
}

// Bare-ret __cxx_global_array_dtor bodies (batch16): compiler-
// generated array dtors whose element dtors are empty; each is
// a plain `ret`, size 4 (TERAMATI, wave30/batch15). Which array
// each belongs to is BELUM TERBUKTI; observable behaviour is
// empty. Asm-label TU suffixes (pattern PCPlantsMgrFree/
// Effect2dFree) give each ledger row its own callable rev
// symbol; `used` keeps the local symbols, as in the original.
// The __cxa_atexit registrations above still report the DtorId
// identity through Hooks (unchanged); these bodies exist so
// device A/B can pairAt each row qualified by address.
// 0x2329C4, FrontEnd/TouchInterface.cpp (DWARF TU).
__attribute__((used)) static void CxxGlobalArrayDtorTouchInterface()
    asm("__cxx_global_array_dtor.TouchInterface");
static void CxxGlobalArrayDtorTouchInterface() {}
// 0x232C34, FrontEnd/WidgetListShop.cpp (DWARF TU).
__attribute__((used)) static void CxxGlobalArrayDtorWidgetListShop()
    asm("__cxx_global_array_dtor.WidgetListShop");
static void CxxGlobalArrayDtorWidgetListShop() {}
// 0x2332A0, Control/gamelogic.cpp (DWARF TU).
__attribute__((used)) static void CxxGlobalArrayDtorGameLogic()
    asm("__cxx_global_array_dtor.GameLogic");
static void CxxGlobalArrayDtorGameLogic() {}

} // namespace gtasa_lib_l03
