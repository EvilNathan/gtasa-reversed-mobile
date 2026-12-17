#pragma once

#include <cstddef>
#include <cstdint>

// Library/CRT chunk L03_global_ctors: 45 _GLOBAL__sub_I_* global
// constructors (0x231AAC..0x239D90) from libGTASA.so
// (SHA-256 ab39a4ce...073355). Status: reversed, NOT verified.
//
// TERAMATI: every store, call, argument and __cxa_atexit
// registration below was read from the arm64 disassembly; GOT
// slots were resolved through .rela.dyn/.rela.plt (PLT targets:
// CRGBA::CRGBA(uchar,uchar,uchar,uchar), CColModel::CColModel(),
// CSprite2d::CSprite2d(), CPedClothesDesc::CPedClothesDesc(),
// CScriptsForBrains::CScriptsForBrains(),
// MobileMenu::InitGameVars(), memset, __cxa_atexit) and object
// names/sizes from the symbol table. Float constants were read
// from .rodata at the exact load addresses.
// INFERENSI: field meanings (e.g. matrix-stack byte +0x40,
// RsGlobal+8 as a screen dimension) are not named in DWARF for
// these TUs; storage is therefore modelled as byte/float arrays
// of the exact symbol size and only observed offsets are written.
// BELUM TERBUKTI: contents of the external constructors and of
// the __cxx_global_array_dtor wrappers registered with
// __cxa_atexit (several wrappers are a bare `ret`, size 4:
// TouchInterface 0x2329C4, WidgetListShop 0x232C34, PC_PlantsMgr
// 0x232E00/0x232E04, gamelogic 0x2332A0, script 0x233650/0x233654).
//
// shortcut: external ctors/vtables/atexit are bound through the
// Hooks table instead of linking the game classes, upgrade when
// integrating with source/game (bind Hooks to the real symbols).

namespace gtasa_lib_l03 {

// Destructor identity passed to __cxa_atexit (first argument in
// the original; object pointer is the second, __dso_handle third).
enum class DtorId : int {
    ArrayState,                  // _ZN10ArrayStateD2Ev
    TDBArrayRQCompiledShader,    // _ZN8TDBArrayI16RQCompiledShaderED2Ev
    ES2ResourceContainer,        // _ZN20ES2ResourceContainerD2Ev
    TDBArrayTexDbRuntimePtr,     // _ZN8TDBArrayIP22TextureDatabaseRuntimeED2Ev
    TDBArrayRwTexturePtr,        // _ZN8TDBArrayIP9RwTextureED2Ev
    OSArrayBankData,             // _ZN7OSArrayI8BankDataED2Ev
    OSArrayLoadTaskPtr,          // _ZN7OSArrayIP8LoadTaskED2Ev
    OSArrayOALBasePtr,           // _ZN7OSArrayIP7OALBaseED2Ev
    OSArrayOALSourcePtr,         // _ZN7OSArrayIP9OALSourceED2Ev
    MobileMenu,                  // _ZN10MobileMenuD2Ev
    TouchInterfaceArray,         // __cxx_global_array_dtor 0x2329C4
    CSprite2d,                   // _ZN9CSprite2dD1Ev
    WidgetListShopArray,         // __cxx_global_array_dtor 0x232C34
    PlantsMgrArray1,             // __cxx_global_array_dtor 0x232E00
    PlantsMgrArray2,             // __cxx_global_array_dtor.3 0x232E04
    CColModel,                   // _ZN9CColModelD1Ev
    TempColModelsCutObjArray,    // __cxx_global_array_dtor 0x232E84
    GameLogicArray,              // __cxx_global_array_dtor 0x2332A0
    GaragesArray,                // __cxx_global_array_dtor 0x2333EC
    CPhoneInfo,                  // _ZN10CPhoneInfoD2Ev
    ScriptArray1,                // __cxx_global_array_dtor 0x233650
    ScriptArray2,                // __cxx_global_array_dtor.10 0x233654
    ScriptSpritesArray,          // __cxx_global_array_dtor.12 0x233658
    CBuoyancy,                   // _ZN9cBuoyancyD2Ev
    GlassArray,                  // __cxx_global_array_dtor 0x239240
    WaterCannonArray,            // __cxx_global_array_dtor 0x239BCC
    CAEAudioEntity,              // _ZN14CAEAudioEntityD2Ev
};

struct Hooks {
    // External constructors (this-pointer first). Null = unbound,
    // call skipped (see shortcut note above).
    void (*crgbaCtor)(void* obj, uint8_t r, uint8_t g, uint8_t b, uint8_t a) = nullptr;
    void (*colModelCtor)(void* obj) = nullptr;
    void (*sprite2dCtor)(void* obj) = nullptr;
    void (*pedClothesDescCtor)(void* obj) = nullptr;
    void (*scriptsForBrainsCtor)(void* obj) = nullptr;
    void (*mobileMenuInitGameVars)(void* obj) = nullptr;
    // __cxa_atexit(dtor, object, __dso_handle); object is nullptr
    // for __cxx_global_array_dtor wrappers (TERAMATI: x1 = xzr).
    void (*cxaAtexit)(DtorId dtor, void* object) = nullptr;
    // Vtable bases; originals store vtable+0x10.
    const void* vtableES2TextureContainer = nullptr;    // _ZTV19ES2TextureContainer
    const void* vtableCAEDoorAudioEntity = nullptr;     // _ZTV18CAEDoorAudioEntity
    const void* vtableCAEWaterCannonAudioEntity = nullptr; // _ZTV25...
    const void* vtableCAEExplosionAudioEntity = nullptr;   // _ZTV23...
};
extern Hooks g_hooks;

// Storage for every global these 45 constructors touch, sized
// exactly as in the symbol table. Per-TU static CRGBA copies
// (COLMISSIONMARKER/ARROW/TUBE/TORUS, _ZL*) get one slot per TU.
struct Globals {
    // EmuImmRendering / RQES2Buffer / RQBuffer: 7 x 0x14 desc array
    uint8_t desc[0x8C];              // 0x890260
    float globalColor[4];            // GlobalColor 0x8902EC
    uint8_t activeDesc[0x8C];        // 0x8960A4
    uint8_t cachedDescription[0x8C]; // 0x89A258
    // EmuLighting
    uint8_t emulatorLights[8][0x6C]; // EmulatorLights 0x890300
    float ambientLightColor[4];
    float materialAmbient[4];
    float materialDiffuse[4];
    float materialSpecular[4];
    float materialEmissive[4];
    // EmuMatrices: 8 matrices (0x44) + u32 at +0x220 per stack
    uint8_t modelViewStack[0x224];
    uint8_t viewStack[0x224];
    uint8_t projectionStack[0x224];
    uint8_t textureStack[0x224];
    // ImplArrays / RQES2Shader / RQES2Texture
    uint8_t staticState[0xE0];
    uint8_t es2ShaderABindings[0x14]; // ES2Shader::aBindings
    uint8_t pixelShaders[0x10];
    uint8_t vertexShaders[0x10];
    uint8_t es2TexPool[0x20];
    float curClearColor[4];           // _ZL13curClearColor
    // batexdb_runtime / AEMP3BankLoader / OALManagement
    uint8_t texDbRegistered[0x10];    // TextureDatabaseRuntime::registered
    uint8_t texDbLoaded[0x10];        // ::loaded
    uint8_t texDbDetailTextures[0x10];// ::detailTextures
    uint8_t bankInfo[0x10];
    uint8_t loaderTasks[0x10];
    uint8_t finishedTasks[0x10];
    uint8_t oalTrashCan[0x10];        // OALBase::trashCan
    uint8_t oalActiveSources[0x10];   // OALSource::activeSources
    // MobileMenu / TouchInterface / Widget / WidgetButton / WidgetListShop
    uint8_t gMobileMenu[0xD0];
    float widgetPosition[138][4];     // CTouchInterface::m_WidgetPosition 0x8A0
    uint8_t vecCachedPos[0x20];       // CTouchInterface::m_vecCachedPos
    uint8_t vecCachedDelta[0x20];     // CTouchInterface::m_vecCachedDelta
    uint8_t vecTouchAnchor[0x20];     // CWidget::m_vecTouchAnchor
    float swipeDistance;              // CWidget::SWIPE_DISTANCE
    int32_t rsGlobalField8;           // input: *(int32*)(RsGlobal+8)
    uint8_t widgetButtonStaticSprite[8]; // CWidgetButton::m_StaticSprite
    uint8_t widgetListShopFileEntry[800][0x58]; // CWidgetListShop::m_FileEntry
    // Per-TU COLMISSION* CRGBA copies: [marker, arrow, tube, torus]
    uint8_t colMissionCustomBuildingDN[4][4];
    uint8_t colMissionCustomCarEnvMap[4][4];
    uint8_t colMissionCarCtrl[4][4];
    uint8_t colMissionEntryExits[4][4];
    uint8_t colMissionPickups[4][4];
    uint8_t colMissionScript[4][4];
    uint8_t colMissionScript11[4][4];
    uint8_t colMissionScript12[4][4];
    uint8_t colMissionScript13[4][4];
    uint8_t colMissionScript4[4][4];
    uint8_t colMissionScript6[4][4];
    uint8_t colMissionScript7[4][4];
    uint8_t colMissionScript8[4][4];
    uint8_t colMissionScript9[4][4];
    // PC_GrassRenderer / PC_PlantsMgr / mblur
    uint8_t ppTriPlantBuffer[0xD30];  // _ZL16PPTriPlantBuffer
    uint8_t plantMgrAmbientColor[4];  // CPlantMgr::m_AmbientColor
    uint8_t drunkColor[4];            // _ZL10drunkColor
    // TempColModels (CColModel = 0x38)
    uint8_t colModelBBox[0x38];
    uint8_t colModelCutObj[20][0x38];
    uint8_t colModelPed1[0x38];
    uint8_t colModelPed2[0x38];
    uint8_t colModelDoor1[0x38];
    uint8_t colModelBumper1[0x38];
    uint8_t colModelPanel1[0x38];
    uint8_t colModelBonnet1[0x38];
    uint8_t colModelBoot1[0x38];
    uint8_t colModelWheel1[0x38];
    uint8_t colModelBodyPart1[0x38];
    uint8_t colModelBodyPart2[0x38];
    uint8_t colModelWeapon[0x38];
    // gamelogic / garages / pathfind / phones / roadblocks
    uint8_t savedWeaponSlots[13][0x20]; // CGameLogic::SavedWeaponSlots
    float areaSanFran[27];              // _ZL11AreaSanFran 0x6C
    float areaLasVegas[30];             // _ZL12AreaLasVegas 0x78
    uint8_t aGarages[50][0xF4];         // CGarages::aGarages
    uint8_t emptyNodeAddress[4];
    uint8_t aNodesToBeCleared[5000][4]; // _ZL17aNodesToBeCleared 0x4E20
    uint8_t nodeList[32][4];
    uint8_t aExteriorNodeLinkedTo[8][4];
    uint8_t gPhoneInfo[0xFA8];
    uint8_t roadBlockNodes[325][4];     // CRoadBlocks::RoadBlockNodes 0x514
    // script / setpieces / shopping / Floater / glass / watercannon / Explosion
    uint8_t missionCleanUp[0x25C];      // CTheScripts::MissionCleanUp
    uint8_t scriptsForBrains[0x578];    // CTheScripts::ScriptsForBrains
    uint8_t scriptSprites[128][8];      // CTheScripts::ScriptSprites
    uint8_t aSetPieces[210][0x20];      // CSetPieces::aSetPieces
    uint8_t gStoredClothesState[0x78];  // _ZL19gStoredClothesState
    uint8_t modBuoyancy[0xE0];          // mod_Buoyancy
    uint8_t aGlassPanes[45][0x78];      // CGlass::aGlassPanes
    uint8_t aCannons[3][0x3F8];         // CWaterCannons::aCannons
    uint8_t explosionAudioEntity[0x98]; // CExplosion::m_ExplosionAudioEntity
};
extern Globals g_globals;

// The 45 global constructors, in assignment order.
void Init_EmuImmRendering();        // _GLOBAL__sub_I_EmuImmRendering.cpp 0x231AAC
void Init_EmuLighting();            // _GLOBAL__sub_I_EmuLighting.cpp 0x231AE4
void Init_EmuMatrices();            // _GLOBAL__sub_I_EmuMatrices.cpp 0x231CBC
void Init_ImplArrays();             // _GLOBAL__sub_I_ImplArrays.cpp 0x232288
void Init_RQES2Buffer();            // _GLOBAL__sub_I_RQES2Buffer.cpp 0x2322CC
void Init_RQES2Shader();            // _GLOBAL__sub_I_RQES2Shader.cpp 0x2322F4
void Init_RQES2Texture();           // _GLOBAL__sub_I_RQES2Texture.cpp 0x232360
void Init_RQBuffer();               // _GLOBAL__sub_I_RQBuffer.cpp 0x2323AC
void Init_BatexdbRuntime();         // _GLOBAL__sub_I_batexdb_runtime.cpp 0x2323D4
void Init_AEMP3BankLoader();        // _GLOBAL__sub_I_AEMP3BankLoader.cpp 0x232850
void Init_OALManagement();          // _GLOBAL__sub_I_OALManagement.cpp 0x2328C0
void Init_MobileMenu();             // _GLOBAL__sub_I_MobileMenu.cpp 0x232954
void Init_TouchInterface();         // _GLOBAL__sub_I_TouchInterface.cpp 0x2329C8
void Init_Widget();                 // _GLOBAL__sub_I_Widget.cpp 0x232BC0
void Init_WidgetButton();           // _GLOBAL__sub_I_WidgetButton.cpp 0x232BF8
void Init_WidgetListShop();         // _GLOBAL__sub_I_WidgetListShop.cpp 0x232C38
void Init_CustomBuildingDNPipeline(); // _GLOBAL__sub_I_CustomBuildingDNPipeline.cpp 0x232CE8
void Init_CustomCarEnvMapPipeline();  // _GLOBAL__sub_I_CustomCarEnvMapPipeline.cpp 0x232D64
void Init_PC_GrassRenderer();       // _GLOBAL__sub_I_PC_GrassRenderer.cpp 0x232DE0
void Init_PC_PlantsMgr();           // _GLOBAL__sub_I_PC_PlantsMgr.cpp 0x232E08
void Init_MBlur();                  // _GLOBAL__sub_I_mblur.cpp 0x232E68
void Init_TempColModels();          // _GLOBAL__sub_I_TempColModels.cpp 0x232F40
void Init_CarCtrl();                // _GLOBAL__sub_I_carctrl.cpp 0x2331A8
void Init_EntryExits();             // _GLOBAL__sub_I_entryexits.cpp 0x233224
void Init_GameLogic();              // _GLOBAL__sub_I_gamelogic.cpp 0x2332A4
void Init_Garages();                // _GLOBAL__sub_I_garages.cpp 0x233444
void Init_PathFind();               // _GLOBAL__sub_I_pathfind.cpp 0x23349C
void Init_Phones();                 // _GLOBAL__sub_I_phones.cpp 0x233584
void Init_Pickups();                // _GLOBAL__sub_I_pickups.cpp 0x2335A0
void Init_RoadBlocks();             // _GLOBAL__sub_I_roadblocks.cpp 0x23361C
void Init_Script();                 // _GLOBAL__sub_I_script.cpp 0x233690
void Init_Script11();               // _GLOBAL__sub_I_script11.cpp 0x2337B0
void Init_Script12();               // _GLOBAL__sub_I_script12.cpp 0x23382C
void Init_Script13();               // _GLOBAL__sub_I_script13.cpp 0x2338A8
void Init_Script4();                // _GLOBAL__sub_I_script4.cpp 0x233924
void Init_Script6();                // _GLOBAL__sub_I_script6.cpp 0x2339A0
void Init_Script7();                // _GLOBAL__sub_I_script7.cpp 0x233A1C
void Init_Script8();                // _GLOBAL__sub_I_script8.cpp 0x233A98
void Init_Script9();                // _GLOBAL__sub_I_script9.cpp 0x233B14
void Init_SetPieces();              // _GLOBAL__sub_I_setpieces.cpp 0x233B90
void Init_Shopping();               // _GLOBAL__sub_I_shopping.cpp 0x233BB0
void Init_Floater();                // _GLOBAL__sub_I_Floater.cpp 0x237E50
void Init_Glass();                  // _GLOBAL__sub_I_glass.cpp 0x2393EC
void Init_WaterCannon();            // _GLOBAL__sub_I_watercannon.cpp 0x239C50
void Init_Explosion();              // _GLOBAL__sub_I_Explosion.cpp 0x239D90

} // namespace gtasa_lib_l03
