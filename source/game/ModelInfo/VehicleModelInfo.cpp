#include "VehicleModelInfo.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <strings.h>

#include "../Core/MemoryMgr.h" // CMemoryMgr
#include "../Core/Timer.h"     // CTimer
#include "../Animation/AnimManager.h" // CAnimManager

// CVehicleModelInfo bodies from the arm64 disassembly of the
// locked target (0x45DD34..0x460B7C, SetupCommonData 0x553C18,
// LoadVehicleColours 0x557D10, LoadVehicleUpgrades 0x5582F8).
// Status: reversed, NOT yet verified on device.
//
// Externals not yet reversed in this repo are declared below with
// asm labels carrying the original mangled names, so they dedupe
// against the real classes when those land (CVisibilityPlugins
// extra methods, CCarFXRenderer, CCustomCarPlateMgr, CTxdStore
// extra methods, CFileMgr, CFileLoader, CLoadingScreen,
// TextureDatabaseRuntime, CWeather, CCheat, CModelInfo statics,
// FindPlayerVehicle, mod_HandlingManager, gLightSurfProps,
// AtomicDefaultRenderCallBack, _rpMaterialList*). Host tests stub
// them under the same asm names.

// ---- asm-labelled externals ----
void VPSetAtomicFlag(RpAtomic*, uint16)
    asm("_ZN18CVisibilityPlugins13SetAtomicFlagEP8RpAtomict");
void VPClearAtomicFlag(RpAtomic*, uint16)
    asm("_ZN18CVisibilityPlugins15ClearAtomicFlagEP8RpAtomict");
uint32 VPGetAtomicId(RpAtomic*)
    asm("_ZN18CVisibilityPlugins11GetAtomicIdEP8RpAtomic");
void VPClearClumpForAllAtomicsFlag(RpClump*, int32)
    asm("_ZN18CVisibilityPlugins27ClearClumpForAllAtomicsFlagEP7RpClumpi");
RpAtomic* VPRenderVehicleHiDetailCB(RpAtomic*)
    asm("_ZN18CVisibilityPlugins23RenderVehicleHiDetailCBEP8RpAtomic");
RpAtomic* VPRenderVehicleHiDetailAlphaCB(RpAtomic*)
    asm("_ZN18CVisibilityPlugins28RenderVehicleHiDetailAlphaCBEP8RpAtomic");
RpAtomic* VPRenderVehicleReallyLowDetailCB(RpAtomic*)
    asm("_ZN18CVisibilityPlugins30RenderVehicleReallyLowDetailCBEP8RpAtomic");
RpAtomic* VPRenderVehicleHiDetailCB_BigVehicle(RpAtomic*)
    asm("_ZN18CVisibilityPlugins34RenderVehicleHiDetailCB_BigVehicleEP8RpAtomic");
RpAtomic* VPRenderVehicleHiDetailAlphaCB_BigVehicle(RpAtomic*)
    asm("_ZN18CVisibilityPlugins39RenderVehicleHiDetailAlphaCB_BigVehicleEP8RpAtomic");
RpAtomic* VPRenderVehicleReallyLowDetailCB_BigVehicle(RpAtomic*)
    asm("_ZN18CVisibilityPlugins41RenderVehicleReallyLowDetailCB_BigVehicleEP8RpAtomic");
RpAtomic* VPRenderVehicleHiDetailCB_Boat(RpAtomic*)
    asm("_ZN18CVisibilityPlugins28RenderVehicleHiDetailCB_BoatEP8RpAtomic");
RpAtomic* VPRenderVehicleHiDetailAlphaCB_Boat(RpAtomic*)
    asm("_ZN18CVisibilityPlugins33RenderVehicleHiDetailAlphaCB_BoatEP8RpAtomic");
RpAtomic* VPRenderVehicleLoDetailCB_Boat(RpAtomic*)
    asm("_ZN18CVisibilityPlugins28RenderVehicleLoDetailCB_BoatEP8RpAtomic");
RpAtomic* VPRenderHeliRotorAlphaCB(RpAtomic*)
    asm("_ZN18CVisibilityPlugins22RenderHeliRotorAlphaCBEP8RpAtomic");
RpAtomic* VPRenderHeliTailRotorAlphaCB(RpAtomic*)
    asm("_ZN18CVisibilityPlugins26RenderHeliTailRotorAlphaCBEP8RpAtomic");
RpAtomic* VPRenderTrainHiDetailCB(RpAtomic*)
    asm("_ZN18CVisibilityPlugins21RenderTrainHiDetailCBEP8RpAtomic");
RpAtomic* VPRenderTrainHiDetailAlphaCB(RpAtomic*)
    asm("_ZN18CVisibilityPlugins26RenderTrainHiDetailAlphaCBEP8RpAtomic");
RpAtomic* VPRenderWheelAtomicCB(RpAtomic*)
    asm("_ZN18CVisibilityPlugins19RenderWheelAtomicCBEP8RpAtomic");
void CarFXCustomCarPipeClumpSetup(RpClump*)
    asm("_ZN14CCarFXRenderer23CustomCarPipeClumpSetupEP7RpClump");
void CarFXInitialiseDirtTexture()
    asm("_ZN14CCarFXRenderer21InitialiseDirtTextureEv");
void PlateGeneratePlateText(char*, int32)
    asm("_ZN18CCustomCarPlateMgr17GeneratePlateTextEPci");
RpMaterial* PlateSetupClump(RpClump*, char*, uint8)
    asm("_ZN18CCustomCarPlateMgr10SetupClumpEP7RpClumpPch");
void* TxdGetDatabase(const char*)
    asm("_ZN22TextureDatabaseRuntime11GetDatabaseEPKc");
void TxdRegister(void*) asm("_ZN22TextureDatabaseRuntime8RegisterEPS_");
RwTexture* TxdGetTexture(const char*)
    asm("_ZN22TextureDatabaseRuntime10GetTextureEPKc");
int32 TxdFindTxdSlot(const char*) asm("_ZN9CTxdStore11FindTxdSlotEPKc");
int32 TxdAddTxdSlot(const char*, const char*, bool)
    asm("_ZN9CTxdStore10AddTxdSlotEPKcS1_b");
void TxdLoadTxd(int32, const char*) asm("_ZN9CTxdStore7LoadTxdEiPKc");
void TxdAddRef(int32) asm("_ZN9CTxdStore6AddRefEi");
void TxdPushCurrentTxd() asm("_ZN9CTxdStore14PushCurrentTxdEv");
void TxdPopCurrentTxd() asm("_ZN9CTxdStore13PopCurrentTxdEv");
void TxdSetCurrentTxd(int32, const char*)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");
uint64 FileOpenFile(const char*, const char*)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
bool FileReadLine(uint64, char*, int32)
    asm("_ZN8CFileMgr8ReadLineEyPci");
void FileCloseFile(uint64) asm("_ZN8CFileMgr9CloseFileEy");
char* LoaderLoadLine(uint64) asm("_ZN11CFileLoader8LoadLineEy");
void LoadingNewChunkLoaded() asm("_ZN14CLoadingScreen14NewChunkLoadedEv");
extern uint16 WeatherOldWeatherType
    asm("_ZN8CWeather14OldWeatherTypeE");
extern uint16 WeatherNewWeatherType
    asm("_ZN8CWeather14NewWeatherTypeE");
extern uint8 CheatActive[111] asm("_ZN6CCheat15m_aCheatsActiveE");
extern CBaseModelInfo* ModelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
CBaseModelInfo* ModelInfoGetModelInfo(const char*, int32*)
    asm("_ZN10CModelInfo12GetModelInfoEPKcPi");
CBaseModelInfo* ModelInfoGetModelInfoRange(const char*, int32, int32)
    asm("_ZN10CModelInfo12GetModelInfoEPKcii");
CVehicle* FindPlayerVehicleExt(int32, bool)
    asm("_Z17FindPlayerVehicleib");
extern char HandlingManager[] asm("mod_HandlingManager");
extern uint8 LightSurfProps[] asm("gLightSurfProps");
RpAtomic* AtomicDefaultRenderCB(RpAtomic*)
    asm("_Z27AtomicDefaultRenderCallBackP8RpAtomic");
void RpMaterialListAppendMaterial(void*, RpMaterial*)
    asm("_Z29_rpMaterialListAppendMaterialP14RpMaterialListP10RpMaterial");
void RpMaterialListDeinitialize(void*)
    asm("_Z27_rpMaterialListDeinitializeP14RpMaterialList");

namespace {

// ---- raw RenderWare field access (offsets TERAMATI) ----
template <typename T>
T& Field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
RpGeometry* AtomicGeometry(RpAtomic* atomic) {
    return static_cast<RpGeometry*>(atomic->geometry); // +0x30
}
RwFrame* AtomicFrame(RpAtomic* atomic) {
    return Field<RwFrame*>(atomic, 0x8);
}
uint8& AtomicObjectFlags(RpAtomic* atomic) {
    return Field<uint8>(atomic, 0x2);
}
using RenderCallback = RpAtomic* (*)(RpAtomic*);
RenderCallback& AtomicRenderCallback(RpAtomic* atomic) {
    return Field<RenderCallback>(atomic, 0x70);
}
RwFrame* FrameParent(RwFrame* frame) {
    return Field<RwFrame*>(frame, 0x8);
}
RwTexture*& MaterialTexture(RpMaterial* material) {
    return Field<RwTexture*>(material, 0x0);
}
uint32& MaterialColor(RpMaterial* material) {
    return Field<uint32>(material, 0x8);
}
const char* TextureName(RwTexture* texture) {
    return Field<const char*>(texture, 0x20);
}

// File statics (addresses TERAMATI).
// asm label nama polos: adapter mengacu rev_gDefaultFindCB;
// tanpa label simbol anonymous-namespace ini
// (_ZN12_GLOBAL__N_114gDefaultFindCBE) tidak terjangkau
// nama itu. Asli lokal _ZL14gDefaultFindCB, 8 B .bss.
RwTextureFindCallBack gDefaultFindCB asm("gDefaultFindCB"); // 0xB8DB48
RwFrame* pMatFxIdentityFrame;         // 0xB8EB68
int32 maxNumMat1, maxNumMat2, maxNumMat3, maxNumMat4, maxNumDirt;

// Stored-material triples for Set/ResetEditableMaterials
// (gStoredMaterials @ 0xB8DB50, TERAMATI layout {ptr, size, value}).
struct StoredMaterial {
    void* ptr;
    uint64 size;
    uint64 value;
};
StoredMaterial gStoredMaterials[1024];

void StoreMaterial(StoredMaterial** cursor, void* ptr, uint64 size,
                   uint64 value) {
    (*cursor)->ptr = ptr;
    (*cursor)->size = size;
    (*cursor)->value = value;
    ++*cursor;
}

// Identity frame for env-map, created once (same block in
// SetClump 0x45E07C and SetRenderPipelines 0x45E334, TERAMATI).
void EnsureMatFxIdentityFrame() {
    if (pMatFxIdentityFrame)
        return;
    pMatFxIdentityFrame = RwFrameCreate();
    RwV3d axis = {1.0f, 0.0f, 0.0f};
    RwMatrixRotate(&pMatFxIdentityFrame->modelling, &axis, 60.0f,
                   static_cast<RwOpCombineType>(0));
    RwFrameUpdateObjects(pMatFxIdentityFrame);
    RwFrameGetLTM(pMatFxIdentityFrame);
}

// _dam/_ok tail shared by the SetAtomicRendererCB variants
// (TERAMATI; same logic as HideDamagedAtomicCB). The frame is
// loaded once and kept, but GetFrameNodeName is called again
// for the _ok probe on the non-_dam path (TERAMATI orig
// 0x45F390/0x45F6D8/0x45F920: frame in x20, second call
// before strstr(name, "_ok")).
void HideDamaged(RpAtomic* atomic) {
    RwFrame* frame = AtomicFrame(atomic);
    if (std::strstr(GetFrameNodeName(frame), "_dam")) {
        AtomicObjectFlags(atomic) = 0;
        VPSetAtomicFlag(atomic, 2);
    } else if (std::strstr(GetFrameNodeName(frame), "_ok")) {
        VPSetAtomicFlag(atomic, 1);
    }
}

bool HasAlpha(RpAtomic* atomic) {
    uint8 hasAlpha = 0;
    RpGeometryForAllMaterials(AtomicGeometry(atomic),
                              &CVehicleModelInfo::HasAlphaMaterialCB,
                              &hasAlpha);
    return hasAlpha != 0;
}

// Plain renderer-callback selection on an already-fetched
// frame name. TERAMATI orig SetAtomicRendererCB_RealHeli
// 0x45F50C inlines this logic reusing the name from its
// moving_rotor/moving_rotor2 probes (x20): no second
// GetFrameNodeName and no frame-lane reload on the
// fallthrough path. SetAtomicRendererCB fetches the name
// first, then shares this body.
__attribute__((always_inline)) inline RpAtomic*
SetAtomicRendererCBWithName(RpAtomic* atomic, const char* name) {
    RenderCallback callback;
    if (std::strstr(name, "_vlo"))
        callback = &VPRenderVehicleReallyLowDetailCB;
    else if (HasAlpha(atomic))
        callback = &VPRenderVehicleHiDetailAlphaCB;
    else if (std::strncmp(name, "windscreen", 10) == 0)
        callback = &VPRenderVehicleHiDetailAlphaCB;
    else
        callback = &VPRenderVehicleHiDetailCB;
    CVisibilityPlugins::SetAtomicRenderCallback(atomic, callback);
    HideDamaged(atomic);
    return atomic;
}

// Append every mesh material of a geometry to an RpMaterialList
// (TERAMATI in ReduceMaterialsInVehicle/UseReducedMaterialListCB:
// mesh = *(geometry+0x90), numMeshes uint16 at mesh+4, entries
// from mesh+0x28 stride 0x20, material at +0).
void AppendMeshMaterials(RpGeometry* geometry, void* materialList) {
    char* mesh = Field<char*>(geometry, 0x90);
    uint16 numMeshes = Field<uint16>(mesh, 0x4);
    for (uint16 i = 0; i < numMeshes; ++i) {
        RpMaterial* material =
            Field<RpMaterial*>(mesh + 0x28 + i * 0x20, 0x0);
        RpMaterialListAppendMaterial(materialList, material);
    }
}

// Custom plate setup shared by SetClump/SetCarCustomPlate
// (TERAMATI 0x45E07C tail / 0x45EC44).
void SetupCustomPlate(CVehicleModelInfo* info, RpClump* clump) {
    info->pCustomPlateMaterial = nullptr;
    info->tabCustomPlateText[0] = '\0';
    info->nCarplateDesign = 0xFF;
    char plateText[9] = "DEFAULT";
    PlateGeneratePlateText(plateText, 8);
    RpMaterial* material =
        PlateSetupClump(clump, plateText, info->nCarplateDesign);
    if (material)
        info->pCustomPlateMaterial = material;
}

// Clone one xtra component into a fresh clump (TERAMATI
// CreateInstance 0x45ECD0, twice).
void CloneXtraComponent(CVehicleModelInfo* info, RpClump* clump,
                        RwFrame* parentFrame, int32 comp) {
    RpAtomic* xtra = info->m_pStructure->m_pXtraAtomic[comp];
    if (!xtra)
        return;
    RpAtomic* clone = RpAtomicClone(xtra);
    RwFrame* frame = RwFrameCreate();
    RwFrameTransform(frame, &AtomicFrame(xtra)->modelling,
                     static_cast<RwOpCombineType>(0));
    RpAtomicSetFrame(clone, frame);
    RpClumpAddAtomic(clump, clone);
    RpAtomic* lod = info->m_pStructure->m_pXtraAtomicLOD[comp];
    if (lod) {
        RpAtomic* lodClone = RpAtomicClone(lod);
        RpAtomicSetFrame(lodClone, frame);
        RpClumpAddAtomic(clump, lodClone);
    }
    RwFrameAddChild(parentFrame, frame);
}

} // namespace

namespace {
// rand() scaled to [0,1) via the low 16 bits (TERAMATI: the
// original multiplies (rand() & 0xFFFF) by 1/65536, bits
// 0x37800000).
float RandFraction() {
    return static_cast<float>(std::rand() & 0xFFFF) *
           (1.0f / 65536.0f);
}
} // namespace

// ---- static storage ----
RwTexture* CVehicleModelInfo::ms_pEnvironmentMaps[1];
RwRGBA CVehicleModelInfo::ms_vehicleColourTable[128];
RwTexture* CVehicleModelInfo::ms_pLightsTexture;
RwTexture* CVehicleModelInfo::ms_pLightsOnTexture;
int16 CVehicleModelInfo::ms_numWheelUpgrades[4];
int16 CVehicleModelInfo::ms_upgradeWheels[4][15];
int8 CVehicleModelInfo::ms_compsUsed[2];
uint8 CVehicleModelInfo::ms_currentCol[4];
RwTexture* CVehicleModelInfo::ms_pRemapTexture;
CVehicleModelInfo::CLinkedUpgradeList
    CVehicleModelInfo::ms_linkedUpgrades;
int8 CVehicleModelInfo::ms_compsToUse[2] = {-2, -2};
bool CVehicleModelInfo::ms_lightsOn[4];
CVehicleStructurePool*
    CVehicleModelInfo::CVehicleStructure::m_pInfoPool;

// Assoc tables extracted from .data.rel.ro (ms_vehicleDescs
// 0x8614C0, one array per vehicle type, TERAMATI contents).
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wwrite-strings"
namespace {
using Assoc = RwObjectNameIdAssocation;
Assoc carAssoc[] = {
    {"chassis", 1, 0x0}, {"wheel_rf_dummy", 2, 0x10040},
    {"wheel_rm_dummy", 3, 0x44}, {"wheel_rb_dummy", 4, 0x44},
    {"wheel_lf_dummy", 5, 0x24}, {"wheel_lm_dummy", 6, 0x24},
    {"wheel_lb_dummy", 7, 0x24}, {"door_rf_dummy", 8, 0xd052},
    {"door_rr_dummy", 9, 0xb152}, {"door_lf_dummy", 10, 0xd032},
    {"door_lr_dummy", 11, 0xb132}, {"bump_front_dummy", 12, 0x82},
    {"bump_rear_dummy", 13, 0x102}, {"wing_rf_dummy", 14, 0x2},
    {"wing_lf_dummy", 15, 0x2}, {"bonnet_dummy", 16, 0x2},
    {"boot_dummy", 17, 0x8102}, {"windscreen_dummy", 18, 0xc82},
    {"exhaust_ok", 19, 0x102}, {"misc_a", 20, 0x0},
    {"misc_b", 21, 0x0}, {"misc_c", 22, 0x0}, {"misc_d", 23, 0x0},
    {"misc_e", 24, 0x0}, {"ped_frontseat", 4, 0x9},
    {"ped_backseat", 5, 0x9}, {"headlights", 0, 0x9},
    {"taillights", 1, 0x9}, {"headlights2", 2, 0x9},
    {"taillights2", 3, 0x9}, {"exhaust", 6, 0x9},
    {"engine", 7, 0x9}, {"petrolcap", 8, 0x9}, {"hookup", 9, 0x9},
    {"ped_arm", 10, 0x9}, {"miscpos_c", 11, 0x9},
    {"miscpos_d", 12, 0x9}, {"miscpos_a", 13, 0x9},
    {"miscpos_b", 14, 0x9}, {"extra1", 0, 0x601},
    {"extra2", 0, 0x601}, {"extra3", 0, 0x601},
    {"extra4", 0, 0x601}, {"extra5", 0, 0x601},
    {"extra6", 0, 0x601}, {"ug_bonnet", 0, 0x20001},
    {"ug_bonnet_left", 1, 0x20001}, {"ug_bonnet_right", 2, 0x20001},
    {"ug_bonnet_dam", 3, 0x20001},
    {"ug_bonnet_left_dam", 4, 0x20001},
    {"ug_bonnet_right_dam", 5, 0x20001}, {"ug_spoiler", 6, 0x20001},
    {"ug_spoiler_dam", 7, 0x20001}, {"ug_wing_left", 8, 0x20001},
    {"ug_wing_right", 9, 0x20001},
    {"ug_frontbullbar", 10, 0x20001},
    {"ug_backbullbar", 11, 0x20001}, {"ug_lights", 12, 0x20001},
    {"ug_lights_dam", 13, 0x20001}, {"ug_roof", 14, 0x20001},
    {"ug_nitro", 15, 0x20001}, {nullptr, 0, 0x0},
};
Assoc monsterAssoc[] = {
    {"chassis", 1, 0x0}, {"wheel_rf_dummy", 2, 0x10040},
    {"wheel_rm_dummy", 3, 0x44}, {"wheel_rb_dummy", 4, 0x44},
    {"wheel_lf_dummy", 5, 0x24}, {"wheel_lm_dummy", 6, 0x24},
    {"wheel_lb_dummy", 7, 0x24}, {"door_rf_dummy", 8, 0x5052},
    {"door_rr_dummy", 9, 0x3152}, {"door_lf_dummy", 10, 0x5032},
    {"door_lr_dummy", 11, 0x3132}, {"bump_front_dummy", 12, 0x82},
    {"bump_rear_dummy", 13, 0x102}, {"wing_rf_dummy", 14, 0x2},
    {"wing_lf_dummy", 15, 0x2}, {"bonnet_dummy", 16, 0x2},
    {"boot_dummy", 17, 0x102}, {"windscreen_dummy", 18, 0xc82},
    {"transmission_f", 19, 0x0}, {"transmission_r", 20, 0x0},
    {"loadbay", 21, 0x2}, {"misc_a", 22, 0x2},
    {"ped_frontseat", 4, 0x9}, {"ped_backseat", 5, 0x9},
    {"headlights", 0, 0x9}, {"taillights", 1, 0x9},
    {"headlights2", 2, 0x9}, {"taillights2", 3, 0x9},
    {"exhaust", 6, 0x9}, {"engine", 7, 0x9}, {"petrolcap", 8, 0x9},
    {"hookup", 9, 0x9}, {"ped_arm", 10, 0x9},
    {"miscpos_c", 11, 0x9}, {"miscpos_d", 12, 0x9},
    {"miscpos_a", 13, 0x9}, {"miscpos_b", 14, 0x9},
    {"extra1", 0, 0x601}, {"extra2", 0, 0x601},
    {"extra3", 0, 0x601}, {"extra4", 0, 0x601},
    {"extra5", 0, 0x601}, {"extra6", 0, 0x601}, {nullptr, 0, 0x0},
};
Assoc quadAssoc[] = {
    {"chassis", 1, 0x0}, {"wheel_rf_dummy", 2, 0x10040},
    {"wheel_rm_dummy", 3, 0x44}, {"wheel_rb_dummy", 4, 0x44},
    {"wheel_lf_dummy", 5, 0x24}, {"wheel_lm_dummy", 6, 0x24},
    {"wheel_lb_dummy", 7, 0x24}, {"door_rf_dummy", 8, 0x5052},
    {"door_rr_dummy", 9, 0x3152}, {"door_lf_dummy", 10, 0x5032},
    {"door_lr_dummy", 11, 0x3132}, {"body_front_dummy", 12, 0x82},
    {"body_rear_dummy", 13, 0x102}, {"suspension_rf", 14, 0x82},
    {"suspension_lf", 15, 0x82}, {"rear_axle", 16, 0x102},
    {"handlebars", 17, 0x82}, {"misc_a", 18, 0x2},
    {"misc_b", 19, 0x2}, {"ped_frontseat", 4, 0x9},
    {"ped_backseat", 5, 0x9}, {"headlights", 0, 0x9},
    {"taillights", 1, 0x9}, {"headlights2", 2, 0x9},
    {"taillights2", 3, 0x9}, {"exhaust", 6, 0x9},
    {"engine", 7, 0x9}, {"petrolcap", 8, 0x9}, {"hookup", 9, 0x9},
    {"ped_arm", 10, 0x9}, {"miscpos_c", 11, 0x9},
    {"miscpos_d", 12, 0x9}, {"miscpos_a", 13, 0x9},
    {"miscpos_b", 14, 0x9}, {"extra1", 0, 0x601},
    {"extra2", 0, 0x601}, {"extra3", 0, 0x601},
    {"extra4", 0, 0x601}, {"extra5", 0, 0x601},
    {"extra6", 0, 0x601}, {nullptr, 0, 0x0},
};
Assoc heliAssoc[] = {
    {"chassis", 1, 0x0}, {"wheel_rf_dummy", 2, 0x10040},
    {"wheel_rm_dummy", 3, 0x44}, {"wheel_rb_dummy", 4, 0x44},
    {"wheel_lf_dummy", 5, 0x24}, {"wheel_lm_dummy", 6, 0x24},
    {"wheel_lb_dummy", 7, 0x24}, {"door_rf_dummy", 8, 0x404052},
    {"door_rr_dummy", 9, 0x402152}, {"door_lf_dummy", 10, 0x404032},
    {"door_lr_dummy", 11, 0x402132}, {"static_rotor", 12, 0x40402},
    {"moving_rotor", 13, 0x40402}, {"static_rotor2", 14, 0x40042},
    {"moving_rotor2", 15, 0x40442}, {"rudder", 16, 0x102},
    {"elevators", 17, 0x102}, {"misc_a", 18, 0x2},
    {"misc_b", 19, 0x2}, {"misc_c", 20, 0x2}, {"misc_d", 21, 0x2},
    {"ped_frontseat", 4, 0x9}, {"ped_backseat", 5, 0x9},
    {"headlights", 0, 0x9}, {"taillights", 1, 0x9},
    {"headlights2", 2, 0x9}, {"taillights2", 3, 0x9},
    {"exhaust", 6, 0x9}, {"engine", 7, 0x9}, {"petrolcap", 8, 0x9},
    {"hookup", 9, 0x9}, {"ped_arm", 10, 0x9},
    {"miscpos_c", 11, 0x9}, {"miscpos_d", 12, 0x9},
    {"miscpos_a", 13, 0x9}, {"miscpos_b", 14, 0x9},
    {"extra1", 0, 0x601}, {"extra2", 0, 0x601},
    {"extra3", 0, 0x601}, {"extra4", 0, 0x601},
    {"extra5", 0, 0x601}, {"extra6", 0, 0x601}, {nullptr, 0, 0x0},
};
Assoc planeAssoc[] = {
    {"chassis", 1, 0x0}, {"wheel_rf_dummy", 2, 0x10040},
    {"wheel_rm_dummy", 3, 0x44}, {"wheel_rb_dummy", 4, 0x44},
    {"wheel_lf_dummy", 5, 0x24}, {"wheel_lm_dummy", 6, 0x24},
    {"wheel_lb_dummy", 7, 0x24}, {"door_rf_dummy", 8, 0x400412},
    {"door_rr_dummy", 9, 0x400412}, {"door_lf_dummy", 10, 0x400412},
    {"door_lr_dummy", 11, 0x400412}, {"static_prop", 12, 0x40482},
    {"moving_prop", 13, 0x40482}, {"static_prop2", 14, 0x40482},
    {"moving_prop2", 15, 0x40482}, {"rudder", 16, 0x102},
    {"elevator_l", 17, 0x102}, {"elevator_r", 18, 0x102},
    {"aileron_l", 19, 0x2}, {"aileron_r", 20, 0x2},
    {"gear_l", 21, 0x0}, {"gear_r", 22, 0x0}, {"misc_a", 23, 0x0},
    {"misc_b", 24, 0x0}, {"ped_frontseat", 4, 0x9},
    {"ped_backseat", 5, 0x9}, {"headlights", 0, 0x9},
    {"taillights", 1, 0x9}, {"headlights2", 2, 0x9},
    {"taillights2", 3, 0x9}, {"exhaust", 6, 0x9},
    {"engine", 7, 0x9}, {"petrolcap", 8, 0x9},
    {"aileron_pos", 9, 0x9}, {"elevator_pos", 10, 0x9},
    {"rudder_pos", 11, 0x9}, {"wingtip_pos", 12, 0x9},
    {"miscpos_a", 13, 0x9}, {"miscpos_b", 14, 0x9},
    {"extra1", 0, 0x601}, {"extra2", 0, 0x601},
    {"extra3", 0, 0x601}, {"extra4", 0, 0x601},
    {"extra5", 0, 0x601}, {"extra6", 0, 0x601}, {nullptr, 0, 0x0},
};
Assoc boatAssoc[] = {
    {"boat_moving_hi", 1, 0x0}, {"boat_rudder_hi", 3, 0x0},
    {"boat_flap_left", 4, 0x0}, {"boat_flap_right", 5, 0x0},
    {"boat_rearflap_left", 6, 0x0}, {"boat_rearflap_right", 7, 0x0},
    {"static_prop", 8, 0x40100}, {"moving_prop", 9, 0x40500},
    {"static_prop2", 10, 0x40100}, {"moving_prop2", 11, 0x40500},
    {"windscreen_hi_ok", 2, 0xc00}, {"ped_frontseat", 0, 0x9},
    {"extra1", 0, 0x601}, {"extra2", 0, 0x601},
    {"extra3", 0, 0x601}, {"extra4", 0, 0x601},
    {"extra5", 0, 0x601}, {"extra6", 0, 0x601}, {nullptr, 0, 0x0},
};
Assoc trainAssoc[] = {
    {"door_lf_dummy", 1, 0x22}, {"door_rf_dummy", 2, 0x42},
    {"wheel_rf1_dummy", 3, 0x10040}, {"wheel_rf2_dummy", 4, 0x44},
    {"wheel_rf3_dummy", 5, 0x44}, {"wheel_rb1_dummy", 6, 0x44},
    {"wheel_rb2_dummy", 7, 0x44}, {"wheel_rb3_dummy", 8, 0x44},
    {"wheel_lf1_dummy", 9, 0x24}, {"wheel_lf2_dummy", 10, 0x24},
    {"wheel_lf3_dummy", 11, 0x24}, {"wheel_lb1_dummy", 12, 0x24},
    {"wheel_lb2_dummy", 13, 0x24}, {"wheel_lb3_dummy", 14, 0x24},
    {"bogie_front", 15, 0x100000}, {"bogie_rear", 16, 0x200000},
    {"ped_frontseat", 4, 0x9}, {"ped_backseat", 5, 0x9},
    {"headlights", 0, 0x9}, {"taillights", 1, 0x9},
    {"headlights2", 2, 0x9}, {"taillights2", 3, 0x9},
    {"exhaust", 6, 0x9}, {"engine", 7, 0x9},
    {"ped_left_entry", 9, 0x19}, {"ped_mid_entry", 10, 0x19},
    {"ped_right_entry", 11, 0x19}, {nullptr, 0, 0x0},
};
Assoc notUsedAssoc[] = {
    {"chassis_dummy", 1, 0x2}, {"toprotor", 2, 0x400},
    {"backrotor", 3, 0x400}, {"tail", 4, 0x0},
    {"topknot", 5, 0x0}, {"skid_left", 6, 0x0},
    {"skid_right", 7, 0x0}, {nullptr, 0, 0x0},
};
Assoc fakePlaneAssoc[] = {
    {"wheel_front_dummy", 2, 0x0}, {"wheel_rear_dummy", 3, 0x0},
    {"propeller", 4, 0x480}, {"light_tailplane", 0, 0x9},
    {"light_left", 1, 0x9}, {"light_right", 2, 0x9},
    {nullptr, 0, 0x0},
};
Assoc bikeAssoc[] = {
    {"chassis_dummy", 1, 0x0}, {"forks_front", 2, 0x0},
    {"forks_rear", 3, 0x0}, {"wheel_front", 4, 0x0},
    {"wheel_rear", 5, 0x0}, {"mudguard", 6, 0x0},
    {"handlebars", 7, 0x0}, {"misc_a", 8, 0x0},
    {"misc_b", 9, 0x0}, {"ped_frontseat", 4, 0x9},
    {"ped_backseat", 5, 0x9}, {"headlights", 0, 0x9},
    {"taillights", 1, 0x9}, {"headlights2", 2, 0x9},
    {"taillights2", 3, 0x9}, {"exhaust", 6, 0x9},
    {"engine", 7, 0x9}, {"petrolcap", 8, 0x9}, {"hookup", 9, 0x9},
    {"bargrip", 10, 0x9}, {"miscpos_a", 11, 0x9},
    {"miscpos_b", 12, 0x9}, {"extra1", 0, 0x601},
    {"extra2", 0, 0x601}, {"extra3", 0, 0x601},
    {"extra4", 0, 0x601}, {"extra5", 0, 0x601},
    {"extra6", 0, 0x601}, {nullptr, 0, 0x0},
};
Assoc bmxAssoc[] = {
    {"chassis_dummy", 1, 0x0}, {"forks_front", 2, 0x0},
    {"forks_rear", 3, 0x0}, {"wheel_front", 4, 0x0},
    {"wheel_rear", 5, 0x0}, {"handlebars", 6, 0x0},
    {"chainset", 7, 0x0}, {"pedal_r", 8, 0x0},
    {"pedal_l", 9, 0x0}, {"ped_frontseat", 4, 0x9},
    {"ped_backseat", 5, 0x9}, {"headlights", 0, 0x9},
    {"taillights", 1, 0x9}, {"headlights2", 2, 0x9},
    {"taillights2", 3, 0x9}, {"exhaust", 6, 0x9},
    {"engine", 7, 0x9}, {"petrolcap", 8, 0x9}, {"hookup", 9, 0x9},
    {"bargrip", 10, 0x9}, {"miscpos_a", 11, 0x9},
    {"miscpos_b", 12, 0x9}, {"extra1", 0, 0x601},
    {"extra2", 0, 0x601}, {"extra3", 0, 0x601},
    {"extra4", 0, 0x601}, {"extra5", 0, 0x601},
    {"extra6", 0, 0x601}, {nullptr, 0, 0x0},
};
Assoc trailerAssoc[] = {
    {"chassis", 1, 0x0}, {"wheel_rf_dummy", 2, 0x10040},
    {"wheel_rm_dummy", 3, 0x44}, {"wheel_rb_dummy", 4, 0x44},
    {"wheel_lf_dummy", 5, 0x24}, {"wheel_lm_dummy", 6, 0x24},
    {"wheel_lb_dummy", 7, 0x24}, {"door_rf_dummy", 8, 0x5052},
    {"door_rr_dummy", 9, 0x3152}, {"door_lf_dummy", 10, 0x5032},
    {"door_lr_dummy", 11, 0x3132}, {"bump_front_dummy", 12, 0x82},
    {"bump_rear_dummy", 13, 0x102}, {"wing_rf_dummy", 14, 0x2},
    {"wing_lf_dummy", 15, 0x2}, {"bonnet_dummy", 16, 0x2},
    {"boot_dummy", 17, 0x102}, {"windscreen_dummy", 18, 0xc82},
    {"exhaust_ok", 19, 0x102}, {"misc_a", 20, 0x2},
    {"misc_b", 21, 0x2}, {"misc_c", 22, 0x2},
    {"ped_frontseat", 4, 0x9}, {"ped_backseat", 5, 0x9},
    {"headlights", 0, 0x9}, {"taillights", 1, 0x9},
    {"headlights2", 2, 0x9}, {"taillights2", 3, 0x9},
    {"exhaust", 6, 0x9}, {"engine", 7, 0x9}, {"petrolcap", 8, 0x9},
    {"hookup", 9, 0x9}, {"ped_arm", 10, 0x9},
    {"miscpos_c", 11, 0x9}, {"miscpos_d", 12, 0x9},
    {"miscpos_a", 13, 0x9}, {"miscpos_b", 14, 0x9},
    {"extra1", 0, 0x601}, {"extra2", 0, 0x601},
    {"extra3", 0, 0x601}, {"extra4", 0, 0x601},
    {"extra5", 0, 0x601}, {"extra6", 0, 0x601}, {nullptr, 0, 0x0},
};
} // namespace
#pragma GCC diagnostic pop

CVehicleModelInfo::VehicleDesc CVehicleModelInfo::ms_vehicleDescs[12] = {
    {carAssoc},     {monsterAssoc}, {quadAssoc},   {heliAssoc},
    {planeAssoc},   {boatAssoc},    {trainAssoc},  {notUsedAssoc},
    {fakePlaneAssoc}, {bikeAssoc},  {bmxAssoc},    {trailerAssoc},
};

// 0x45DD34: positions zeroed, upgrade parentCompId -1, xtra
// arrays + count zeroed (0x61 bytes from m_pXtraAtomic),
// damage flag 0. Upgrade posn/quat otherwise uninitialised.
CVehicleModelInfo::CVehicleStructure::CVehicleStructure() {
    std::memset(static_cast<void*>(m_positions), 0,
                sizeof(m_positions));
    for (auto& upgrade : m_upgrades)
        upgrade.parentCompId = -1;
    std::memset(m_pXtraAtomic, 0, 0x61);
    m_nFlagDamageModelsAvailable = 0;
}

// 0x45DDBC: destroy xtra (+LOD) atomics and their frames; no
// null check on the xtra atomic itself (quirk).
CVehicleModelInfo::CVehicleStructure::~CVehicleStructure() {
    for (int32 i = 0; i < m_numXtraAtomics; ++i) {
        RwFrame* frame = AtomicFrame(m_pXtraAtomic[i]);
        RpAtomicDestroy(m_pXtraAtomic[i]);
        if (m_pXtraAtomicLOD[i])
            RpAtomicDestroy(m_pXtraAtomicLOD[i]);
        RwFrameDestroy(frame);
    }
}

// 0x45DE24
void CVehicleModelInfo::ShutdownLightTexture() {
    if (ms_pLightsTexture) {
        RwTextureDestroy(ms_pLightsTexture);
        ms_pLightsTexture = nullptr;
    }
    if (ms_pLightsOnTexture) {
        RwTextureDestroy(ms_pLightsOnTexture);
        ms_pLightsOnTexture = nullptr;
    }
}

// 0x45DE6C: no bounds check (quirk).
void CVehicleModelInfo::CLinkedUpgradeList::AddUpgradeLink(
    int16 model1, int16 model2) {
    m_model1[m_number] = model1;
    m_model2[m_number] = model2;
    ++m_number;
}

// 0x45DE90: backwards scan, unsigned compare, -1 when absent.
int16 CVehicleModelInfo::CLinkedUpgradeList::FindOtherUpgrade(
    int16 model) const {
    for (int32 i = m_number - 1; i >= 0; --i) {
        if (static_cast<uint16>(m_model1[i]) ==
            static_cast<uint16>(model))
            return m_model2[i];
        if (static_cast<uint16>(m_model2[i]) ==
            static_cast<uint16>(model))
            return m_model1[i];
    }
    return -1;
}

// 0x45DED0
RwTexture* CVehicleModelInfo::FindTextureCB(const char* name) {
    TxdRegister(TxdGetDatabase("txd"));
    return TxdGetTexture(name);
}

// 0x45DF00
void CVehicleModelInfo::UseCommonVehicleTexDicationary() {
    gDefaultFindCB = RwTextureGetFindCallBack();
    RwTextureSetFindCallBack(&CVehicleModelInfo::FindTextureCB);
}

// 0x45DF28
void CVehicleModelInfo::StopUsingCommonVehicleTexDicationary() {
    RwTextureSetFindCallBack(gDefaultFindCB);
    gDefaultFindCB = nullptr;
}

// 0x45DF50: base ctor only (CClumpModelInfo ctor inlined away,
// its m_animFileIndex untouched); most members uninitialised.
CVehicleModelInfo::CVehicleModelInfo() {
    m_pStructure = nullptr;
    m_numPossibleColours = 0;
    m_flags = 0;
    m_animFileIndex = static_cast<unsigned long long>(-1);
    for (auto& upgrade : m_upgradeModels)
        upgrade = -1;
    for (auto& remap : m_remaps)
        remap = nullptr;
}

// 0x460B30
uint8 CVehicleModelInfo::GetModelType() { return 6; }

// 0x460B38: m_steerAngle bits 0x4479FF5C (999.99f approx);
// handlingId untouched (quirk).
void CVehicleModelInfo::Init() {
    CClumpModelInfo::Init();
    m_vehicleType = VEHICLE_TYPE_NONE;
    m_wheelId = -1;
    uint32 bits = 0x4479FF5C;
    std::memcpy(&m_steerAngle, &bits, sizeof(bits));
}

// 0x45DFD4: "null" clears to -1 (unlike CClumpModelInfo).
void CVehicleModelInfo::SetAnimFile(const char* name) {
    if (strcasecmp(name, "null") == 0) {
        m_animFileIndex = static_cast<unsigned long long>(-1);
        return;
    }
    char* copy = new char[std::strlen(name) + 1];
    std::strcpy(copy, name);
    m_animFileIndex = reinterpret_cast<unsigned long long>(copy);
}

// 0x45E034
void CVehicleModelInfo::ConvertAnimFileIndex() {
    const char* name =
        reinterpret_cast<const char*>(m_animFileIndex);
    int32 index = CAnimManager::GetAnimationBlockIndex(name);
    if (name)
        delete[] name;
    m_animFileIndex = static_cast<unsigned long long>(
        static_cast<long long>(index));
}

// 0x460B74
unsigned long long CVehicleModelInfo::GetAnimFileIndex() {
    return m_animFileIndex;
}

// 0x45E07C
void CVehicleModelInfo::SetClump(RpClump* clump) {
    m_pStructure = new CVehicleStructure();
    CClumpModelInfo::SetClump(clump);
    SetAtomicRenderCallbacks();
    SetFrameIds(ms_vehicleDescs[m_vehicleType].pAssocArray);
    CarFXCustomCarPipeClumpSetup(GetClump());
    EnsureMatFxIdentityFrame();
    PreprocessHierarchy();
    ReduceMaterialsInVehicle();
    FindEditableMaterialList();
    SetupCustomPlate(this, clump);
}

// 0x45E2A8
void CVehicleModelInfo::SetAtomicRenderCallbacks() {
    RpClump* clump = GetClump();
    switch (m_vehicleType) {
    case VEHICLE_TYPE_PLANE:
    case VEHICLE_TYPE_FAKE_PLANE:
        RpClumpForAllAtomics(clump, &SetAtomicRendererCB_BigVehicle,
                             nullptr);
        break;
    case VEHICLE_TYPE_BOAT:
        RpClumpForAllAtomics(clump, &SetAtomicRendererCB_Boat, clump);
        break;
    case VEHICLE_TYPE_TRAIN:
        RpClumpForAllAtomics(clump, &SetAtomicRendererCB_Train,
                             nullptr);
        break;
    case VEHICLE_TYPE_HELI:
        RpClumpForAllAtomics(clump, &SetAtomicRendererCB_RealHeli,
                             clump);
        break;
    default:
        RpClumpForAllAtomics(clump, &SetAtomicRendererCB, clump);
        break;
    }
}

// 0x45E334. TERAMATI disasm ab39a4ce: no
// RpClumpForAllAtomics call in this body (124 B ends after
// the identity-frame block); SetRenderPipelinesCB is a bare
// ret and is not invoked from here in this build.
void CVehicleModelInfo::SetRenderPipelines() {
    CarFXCustomCarPipeClumpSetup(GetClump());
    EnsureMatFxIdentityFrame();
}

// 0x460900: bare ret.
RpAtomic* CVehicleModelInfo::SetRenderPipelinesCB(RpAtomic* atomic,
                                                  void*) {
    return atomic;
}

// 0x45E3B0. Handling record: only the low byte of m_handlingId
// indexes mod_HandlingManager (stride 0xE0, +0xE0 base; quirk).
void CVehicleModelInfo::PreprocessHierarchy() {
    m_numDoors = 0;
    RpClump* clump = GetClump();
    RwObjectNameIdAssocation* assoc =
        ms_vehicleDescs[m_vehicleType].pAssocArray;
    if (!assoc[0].pName)
        return;
    uint8 handlingByte = static_cast<uint8>(m_handlingId);
    char* handling = HandlingManager + handlingByte * 0xE0 + 0xE0;
    RpAtomic* wheel = nullptr;    // flags 0x10000 (INFERENSI name)
    RpAtomic* wheelLOD = nullptr; // flags 0x100000 (INFERENSI)

    for (RwObjectNameIdAssocation* entry = assoc; entry->pName;
         ++entry) {
        if (entry->flags & 0x200208) {
            RwFrame* frame = nullptr;
            // FindFrameFromNameWithoutIdCB via children of root.
            struct Search {
                const char* name;
                RwFrame* found;
            } search{entry->pName, nullptr};
            RwFrameForAllChildren(
                clump->frame,
                [](RwFrame* child, void* data) -> RwFrame* {
                    auto* s = static_cast<Search*>(data);
                    const char* name = GetFrameNodeName(child);
                    if (name && std::strcmp(name, s->name) == 0) {
                        s->found = child;
                        return nullptr;
                    }
                    return child;
                },
                &search);
            frame = search.found;
            if (!frame)
                continue;
            if (entry->flags & 0x8) {
                CVector& pos =
                    m_pStructure->m_positions[entry->hierId];
                // RwV3d/CVector sama-sama 3x float (0xC);
                // bit_cast menghindari type-punned read
                // (std::bit_cast butuh C++20, proyek gnu++17).
                pos = __builtin_bit_cast(CVector,
                                         frame->modelling.pos);
                for (RwFrame* parent = FrameParent(frame); parent;
                     parent = FrameParent(parent)) {
                    RwV3dTransformPoints(
                        reinterpret_cast<RwV3d*>(&pos),
                        reinterpret_cast<RwV3d*>(&pos), 1,
                        &parent->modelling);
                }
                RwFrameDestroy(frame);
            } else if (entry->flags & 0x20000) {
                UpgradePosnDesc& upgrade =
                    m_pStructure->m_upgrades[entry->hierId];
                upgrade.posn = __builtin_bit_cast(
                    CVector, frame->modelling.pos);
                upgrade.quat.Set(frame->modelling);
                upgrade.parentCompId = static_cast<int32>(
                    CVisibilityPlugins::GetFrameHierarchyId(
                        FrameParent(frame)));
            } else {
                RpAtomic* first = GetFirstObject(frame);
                RpAtomic* second = GetSecondObject(frame);
                RpClumpRemoveAtomic(clump, first);
                int32 num = m_pStructure->m_numXtraAtomics;
                if (!(Field<uint8>(AtomicGeometry(first), 0x11) &
                      0x4)) {
                    SetVehicleComponentFlags(frame, entry->flags);
                    m_pStructure->m_pXtraAtomicLOD[num] = nullptr;
                    m_pStructure->m_pXtraAtomic[num] = first;
                } else {
                    RpClumpRemoveAtomic(clump, second);
                    SetVehicleComponentFlags(frame, entry->flags);
                    m_pStructure->m_pXtraAtomicLOD[num] = first;
                    m_pStructure->m_pXtraAtomic[num] = second;
                }
                m_pStructure->m_numXtraAtomics =
                    static_cast<int8>(num + 1);
                RwFrameRemoveChild(frame);
            }
        }
        if (entry->flags & 0x110000) {
            RwFrame* frame = GetFrameFromId(clump, entry->hierId);
            if (frame) {
                while (!GetFirstObject(frame)) {
                    RwFrame* child = GetFirstChild(frame);
                    if (!child)
                        break;
                    frame = child;
                }
                RpAtomic* atomic = GetFirstObject(frame);
                if (entry->flags & 0x10000)
                    wheel = atomic;
                if (entry->flags & 0x100000)
                    wheelLOD = atomic;
            }
        }
    }

    for (RwObjectNameIdAssocation* entry = assoc; entry->pName;
         ++entry) {
        if (entry->flags & 0x200208)
            continue;
        RwFrame* frame = GetFrameFromId(clump, entry->hierId);
        if (!frame)
            continue;
        if (entry->flags & 0x10)
            ++m_numDoors;
        if (entry->flags & 0x2) {
            RwFrameForAllChildren(frame, &CollapseFramesCB, frame);
            RwFrameUpdateObjects(frame);
            RpAtomic* okDamaged[2] = {nullptr, nullptr};
            RwFrameForAllObjects(frame, &GetOkAndDamagedAtomicCB,
                                 okDamaged);
            if (okDamaged[0] && okDamaged[1]) {
                RenderCallback callback =
                    AtomicRenderCallback(okDamaged[0]);
                AtomicRenderCallback(okDamaged[1]) =
                    callback ? callback : &AtomicDefaultRenderCB;
                m_pStructure->m_nFlagDamageModelsAvailable |=
                    1u << entry->hierId;
            }
            SetVehicleComponentFlags(frame, entry->flags);
        }
        if (entry->flags & 0x10004) {
            if (!wheel)
                continue;
            if (entry->flags & 0x10000) {
                RwFrameForAllChildren(frame, &CollapseFramesCB,
                                      frame);
                RwFrameUpdateObjects(frame);
                CVisibilityPlugins::SetAtomicRenderCallback(
                    wheel, &VPRenderWheelAtomicCB);
            } else {
                RpAtomic* clone = RpAtomicClone(wheel);
                RpAtomicSetFrame(clone, frame);
                RpClumpAddAtomic(clump, clone);
                CVisibilityPlugins::SetAtomicRenderCallback(
                    clone, &VPRenderWheelAtomicCB);
                if (entry->hierId == 2 || entry->hierId == 5)
                    continue;
                if (!(handling[3] & 0x20))
                    continue;
                RpAtomic* clone2 = RpAtomicClone(wheel);
                RwFrame* newFrame = RwFrameCreate();
                RwFrameAddChild(frame, newFrame);
                std::memset(static_cast<void*>(&newFrame->modelling), 0,
                            sizeof(newFrame->modelling));
                newFrame->modelling.right.x = 1.0f;
                newFrame->modelling.up.y = 1.0f;
                newFrame->modelling.at.z = 1.0f;
                newFrame->modelling.pos.x = -0.28749999f;
                newFrame->modelling.flags |= 3;
                RpAtomicSetFrame(clone2, newFrame);
                RpClumpAddAtomic(clump, clone2);
                CVisibilityPlugins::SetAtomicRenderCallback(
                    clone2, &VPRenderWheelAtomicCB);
            }
        } else if (wheelLOD && (entry->flags & 0x200000)) {
            RpAtomic* clone = RpAtomicClone(wheelLOD);
            RpAtomicSetFrame(clone, frame);
            RpClumpAddAtomic(clump, clone);
            CVisibilityPlugins::SetAtomicRenderCallback(
                clone, &VPRenderWheelAtomicCB);
        }
    }
}

// 0x460A84 (file-static in the original)
static RpAtomic* UseReducedMaterialListCB(RpAtomic* atomic,
                                          void* data) {
    if (!(VPGetAtomicId(atomic) & 0x2000))
        AppendMeshMaterials(AtomicGeometry(atomic), data);
    return atomic;
}

// 0x45E994. Timer reads are dead but kept (TERAMATI).
void CVehicleModelInfo::ReduceMaterialsInVehicle() {
    RpClump* clump = GetClump();
    CMemoryMgr::LockScratchPad();
    CMemoryMgr::InitScratchPad();
    struct MaterialList {
        void* materials;
        int32 numMaterials;
        int32 space;
    } list{CMemoryMgr::Malloc(0xA0), 0, 20};
    CTimer::GetCurrentTimeInCycles();
    RpClumpForAllAtomics(clump, &UseReducedMaterialListCB, &list);
    for (int32 i = 0; i < m_pStructure->m_numXtraAtomics; ++i) {
        RpAtomic* xtra = m_pStructure->m_pXtraAtomic[i];
        if (!(VPGetAtomicId(xtra) & 0x2000))
            AppendMeshMaterials(AtomicGeometry(xtra), &list);
        RpAtomic* lod = m_pStructure->m_pXtraAtomicLOD[i];
        if (lod && !(VPGetAtomicId(lod) & 0x2000))
            AppendMeshMaterials(AtomicGeometry(lod), &list);
    }
    CTimer::GetCurrentTimeInCycles();
    CTimer::GetCyclesPerMillisecond();
    RpMaterialListDeinitialize(&list);
    CMemoryMgr::ReleaseScratchPad();
    VPClearClumpForAllAtomicsFlag(clump, 0x2000);
}

namespace {
struct EditableListData {
    CVehicleModelInfo* info;
    int32 count[4];
    int32 dirtCount;
};
} // namespace

// 0x460434: dirt materials by texture name; the compare goes
// through RwEngineInstance+0x210 in the original (TERAMATI),
// strcmp semantics INFERENSI. No bounds check (quirk).
RpMaterial* CVehicleModelInfo::GetEditableMaterialListCB(
    RpMaterial* material, void* data) {
    auto* list = static_cast<EditableListData*>(data);
    RwTexture* texture = MaterialTexture(material);
    if (texture) {
        using Compare = int (*)(const char*, const char*);
        Compare compare = Field<Compare>(RwEngineInstance, 0x210);
        if (compare(TextureName(texture), "vehiclegrunge256") == 0)
            list->info->m_aDirtMaterials[list->dirtCount++] =
                material;
    }
    return material;
}

// 0x46049C
RpAtomic* CVehicleModelInfo::GetEditableMaterialListCB(
    RpAtomic* atomic, void* data) {
    RpGeometryForAllMaterials(AtomicGeometry(atomic),
                              &GetEditableMaterialListCB, data);
    return atomic;
}

// 0x45EAEC. Note: the material callback only fills dirt, so the
// colour counts stay 0 in this build (TERAMATI, kept as-is).
void CVehicleModelInfo::FindEditableMaterialList() {
    EditableListData data{this, {0, 0, 0, 0}, 0};
    RpClumpForAllAtomics(GetClump(), &GetEditableMaterialListCB,
                         &data);
    for (int32 i = 0; i < m_pStructure->m_numXtraAtomics; ++i) {
        RpGeometryForAllMaterials(
            AtomicGeometry(m_pStructure->m_pXtraAtomic[i]),
            &GetEditableMaterialListCB, &data);
        RpAtomic* lod = m_pStructure->m_pXtraAtomicLOD[i];
        if (lod)
            RpGeometryForAllMaterials(AtomicGeometry(lod),
                                      &GetEditableMaterialListCB,
                                      &data);
    }
    m_firstColour[data.count[0]] = nullptr;
    m_secondColour[data.count[1]] = nullptr;
    m_thirdColour[data.count[2]] = nullptr;
    m_fourthColour[data.count[3]] = nullptr;
    if (data.count[0] > maxNumMat1)
        maxNumMat1 = data.count[0];
    if (data.count[1] > maxNumMat2)
        maxNumMat2 = data.count[1];
    if (data.count[2] > maxNumMat3)
        maxNumMat3 = data.count[2];
    if (data.count[3] > maxNumMat4)
        maxNumMat4 = data.count[3];
    if (data.dirtCount > maxNumDirt)
        maxNumDirt = data.dirtCount;
    m_lastCol[0] = m_lastCol[1] = m_lastCol[2] = m_lastCol[3] = 0xFF;
}

// 0x45EC44
void CVehicleModelInfo::SetCarCustomPlate() {
    SetupCustomPlate(this, GetClump());
}

// 0x45ECD0. Null clump/structure unchecked (quirk).
RwObject* CVehicleModelInfo::CreateInstance() {
    RpClump* clump =
        reinterpret_cast<RpClump*>(CClumpModelInfo::CreateInstance());
    if (static_cast<uint8>(m_pStructure->m_numXtraAtomics) != 0) {
        RwFrame* parentFrame = clump->frame;
        if (m_vehicleType < VEHICLE_TYPE_BOAT ||
            (m_vehicleType >= VEHICLE_TYPE_BIKE &&
             m_vehicleType <= VEHICLE_TYPE_BMX)) {
            RwFrame* frame = GetFrameFromId(clump, 1);
            if (frame)
                parentFrame = frame;
        }
        int32 comp = ChooseComponent();
        if (comp != -1)
            CloneXtraComponent(this, clump, parentFrame, comp);
        ms_compsUsed[0] = static_cast<int8>(comp);
        int32 comp2 = ChooseSecondComponent();
        if (comp2 != -1)
            CloneXtraComponent(this, clump, parentFrame, comp2);
        ms_compsUsed[1] = static_cast<int8>(comp2);
    } else {
        ms_compsUsed[0] = -1;
        ms_compsUsed[1] = -1;
    }
    RpClumpForAllAtomics(clump, &SetEnvironmentMapAtomicCB, nullptr);
    return reinterpret_cast<RwObject*>(clump);
}

// 0x45FC88
bool IsValidCompRule(int32 rule) {
    if (rule != 2)
        return true;
    return WeatherOldWeatherType == 8 ||
           WeatherOldWeatherType == 16 ||
           WeatherNewWeatherType == 8 ||
           WeatherNewWeatherType == 16;
}

// 0x45FCE0
int32 GetListOfComponentsNotUsedByRules(uint32 rules, int32 numComps,
                                        int32* out) {
    int32 used[6] = {0, 1, 2, 3, 4, 5};
    int32 rule1 = (rules >> 12) & 0xF;
    if (rule1 == 4)
        return 0;
    if (rule1 != 0 && IsValidCompRule(rule1)) {
        for (int32 shift = 0; shift < 12; shift += 4) {
            int32 comp = (rules >> shift) & 0xF;
            if (comp != 0xF)
                used[comp] = 0xF;
        }
    }
    int32 rule2 = rules >> 28;
    if (rule2 != 0 && IsValidCompRule(rule2)) {
        for (int32 shift = 16; shift < 28; shift += 4) {
            int32 comp = (rules >> shift) & 0xF;
            if (comp != 0xF)
                used[comp] = 0xF;
        }
    }
    int32 count = 0;
    for (int32 i = 0; i < numComps; ++i) {
        if (used[i] != 0xF)
            out[count++] = i;
    }
    return count;
}

// 0x45FE80
int32 CountCompsInRule(int32 comps) {
    int32 count = 0;
    while (comps != 0) {
        if ((comps & 0xF) != 0xF)
            ++count;
        comps >>= 4;
    }
    return count;
}

// 0x45FEA4
int32 ChooseComponent(int32 rule, int32 comps) {
    switch (rule) {
    case 1:
    case 2: {
        int32 index = static_cast<int32>(RandFraction() *
                                         CountCompsInRule(comps));
        return (comps >> (index * 4)) & 0xF;
    }
    case 3: {
        int32 index = static_cast<int32>(
            RandFraction() * (CountCompsInRule(comps) + 1));
        if (index == 0)
            return -1;
        return (comps >> ((index - 1) * 4)) & 0xF;
    }
    case 4:
        return static_cast<int32>(RandFraction() * 5);
    default:
        return -1;
    }
}

// 0x45EEDC
int32 CVehicleModelInfo::ChooseComponent() {
    if (ms_compsToUse[0] != -2) {
        int8 comp = ms_compsToUse[0];
        ms_compsToUse[0] = -2;
        return comp;
    }
    int32 rule = (m_compRules >> 12) & 0xF;
    if (rule != 0 && IsValidCompRule(rule))
        return ::ChooseComponent(rule, m_compRules & 0xFFF);
    if (static_cast<int32>(RandFraction() * 3) > 1)
        return -1;
    int32 list[6];
    int32 count = GetListOfComponentsNotUsedByRules(
        m_compRules, m_pStructure->m_numXtraAtomics, list);
    if (count == 0)
        return -1;
    return list[static_cast<int32>(RandFraction() * count)];
}

// 0x45EFFC
int32 CVehicleModelInfo::ChooseSecondComponent() {
    if (ms_compsToUse[1] != -2) {
        int8 comp = ms_compsToUse[1];
        ms_compsToUse[1] = -2;
        return comp;
    }
    int32 rule = m_compRules >> 28;
    int32 firstRule = (m_compRules >> 12) & 0xF;
    if (rule != 0 && IsValidCompRule(rule))
        return ::ChooseComponent(rule, (m_compRules >> 16) & 0xFFF);
    if (firstRule == 0 || !IsValidCompRule(firstRule))
        return -1;
    if (static_cast<int32>(RandFraction() * 3) > 1)
        return -1;
    int32 list[6];
    int32 count = GetListOfComponentsNotUsedByRules(
        m_compRules, m_pStructure->m_numXtraAtomics, list);
    if (count == 0)
        return -1;
    return list[static_cast<int32>(RandFraction() * count)];
}

// 0x46083C
RpMaterial* CVehicleModelInfo::SetEnvironmentMapCB(
    RpMaterial* material, void* data) {
    if (reinterpret_cast<uintptr_t>(data) == 0xFFFF) {
        RpMatFXMaterialSetEffects(material, 0);
    } else if (RpMatFXMaterialGetEffects(material) == 2) {
        RpMatFXMaterialSetEnvMapFrame(material, pMatFxIdentityFrame);
        if (!MaterialTexture(material))
            RpMaterialSetTexture(material, gpWhiteTexture);
        RpMatFXMaterialSetEnvMapCoefficient(material, 0.25f);
    }
    return material;
}

// 0x45F164
RpAtomic* CVehicleModelInfo::SetEnvironmentMapAtomicCB(
    RpAtomic* atomic, void* data) {
    RpGeometryForAllMaterials(AtomicGeometry(atomic),
                              &SetEnvironmentMapCB, data);
    return atomic;
}

// 0x45F19C
void CVehicleModelInfo::DisableEnvMap() {
    if (GetClump())
        RpClumpForAllAtomics(
            GetClump(), &SetEnvironmentMapAtomicCB,
            reinterpret_cast<void*>(static_cast<uintptr_t>(0xFFFF)));
}

// 0x4608B8
RpMaterial* CVehicleModelInfo::SetEnvMapCoeffCB(RpMaterial* material,
                                                void* data) {
    if (RpMatFXMaterialGetEffects(material) == 2) {
        RpMatFXMaterialSetEnvMapCoefficient(
            material,
            static_cast<float>(
                static_cast<uint32>(
                    reinterpret_cast<uintptr_t>(data))) /
                1000.0f);
    }
    return material;
}

// 0x45F1E0
RpAtomic* CVehicleModelInfo::SetEnvMapCoeffAtomicCB(RpAtomic* atomic,
                                                    void* data) {
    RpGeometryForAllMaterials(AtomicGeometry(atomic),
                              &SetEnvMapCoeffCB, data);
    return atomic;
}

// 0x45F1B8: coefficient packed as floor(coeff*1000) (fcvtmu).
void CVehicleModelInfo::SetEnvMapCoeff(float coeff) {
    if (GetClump())
        RpClumpForAllAtomics(
            GetClump(), &SetEnvMapCoeffAtomicCB,
            reinterpret_cast<void*>(static_cast<uintptr_t>(
                static_cast<uint32>(std::floor(coeff * 1000.0f)))));
}

// 0x460800: GetEffects called twice when nonzero (TERAMATI).
RpMaterial* CVehicleModelInfo::GetMatFXEffectMaterialCB(
    RpMaterial* material, void* data) {
    if (RpMatFXMaterialGetEffects(material) != 0) {
        *static_cast<int32*>(data) =
            RpMatFXMaterialGetEffects(material);
        return nullptr;
    }
    return material;
}

// 0x45F218
void CVehicleModelInfo::DeleteRwObject() {
    if (m_pStructure) {
        delete m_pStructure;
        m_pStructure = nullptr;
    }
    CClumpModelInfo::DeleteRwObject();
}

// 0x45F2E4: returns the destroyed frame (quirk).
RwFrame* CVehicleModelInfo::CollapseFramesCB(RwFrame* frame,
                                             void* data) {
    RwFrameForAllChildren(frame, &CollapseFramesCB, data);
    RwFrameForAllObjects(frame, &MoveObjectsCB, data);
    RwFrameDestroy(frame);
    return frame;
}

// 0x45F334
RwObject* CVehicleModelInfo::MoveObjectsCB(RwObject* object,
                                           void* data) {
    RpAtomicSetFrame(reinterpret_cast<RpAtomic*>(object),
                     static_cast<RwFrame*>(data));
    return object;
}

// 0x45F358
RpAtomic* CVehicleModelInfo::HideDamagedAtomicCB(RpAtomic* atomic,
                                                 void*) {
    HideDamaged(atomic);
    return atomic;
}

// 0x45F3C4
RpAtomic* CVehicleModelInfo::HideAllComponentsAtomicCB(
    RpAtomic* atomic, void* data) {
    AtomicObjectFlags(atomic) =
        (VPGetAtomicId(atomic) &
         static_cast<uint32>(reinterpret_cast<uintptr_t>(data)))
            ? 0
            : 4;
    return atomic;
}

// 0x45F400
RpMaterial* CVehicleModelInfo::HasAlphaMaterialCB(
    RpMaterial* material, void* data) {
    if (Field<uint8>(material, 0xB) != 0xFF) {
        *static_cast<uint8*>(data) = 1;
        return nullptr;
    }
    return material;
}

// 0x45F41C
RpAtomic* CVehicleModelInfo::SetAtomicRendererCB(RpAtomic* atomic,
                                                 void*) {
    return SetAtomicRendererCBWithName(
        atomic, GetFrameNodeName(AtomicFrame(atomic)));
}

// 0x45F50C: fallthrough reuses the probed name (TERAMATI
// orig inlines the plain logic on x20, no refetch).
RpAtomic* CVehicleModelInfo::SetAtomicRendererCB_RealHeli(
    RpAtomic* atomic, void*) {
    const char* name = GetFrameNodeName(AtomicFrame(atomic));
    if (std::strcmp(name, "moving_rotor") == 0) {
        CVisibilityPlugins::SetAtomicRenderCallback(
            atomic, &VPRenderHeliRotorAlphaCB);
        HideDamaged(atomic);
        return atomic;
    }
    if (std::strcmp(name, "moving_rotor2") == 0) {
        CVisibilityPlugins::SetAtomicRenderCallback(
            atomic, &VPRenderHeliTailRotorAlphaCB);
        HideDamaged(atomic);
        return atomic;
    }
    return SetAtomicRendererCBWithName(atomic, name);
}

// 0x45F63C
RpAtomic* CVehicleModelInfo::SetAtomicRendererCB_BigVehicle(
    RpAtomic* atomic, void*) {
    const char* name = GetFrameNodeName(AtomicFrame(atomic));
    RenderCallback callback;
    if (std::strstr(name, "_vlo"))
        callback = &VPRenderVehicleReallyLowDetailCB_BigVehicle;
    else if (HasAlpha(atomic))
        callback = &VPRenderVehicleHiDetailAlphaCB_BigVehicle;
    else
        callback = &VPRenderVehicleHiDetailCB_BigVehicle;
    CVisibilityPlugins::SetAtomicRenderCallback(atomic, callback);
    HideDamaged(atomic);
    return atomic;
}

// 0x45F710: name fetched before the alpha probe, alpha
// byte read after the boat_hi/_vlo checks (TERAMATI).
RpAtomic* CVehicleModelInfo::SetAtomicRendererCB_Boat(
    RpAtomic* atomic, void*) {
    const char* name = GetFrameNodeName(AtomicFrame(atomic));
    bool alpha = HasAlpha(atomic);
    RenderCallback callback;
    if (std::strcmp(name, "boat_hi") == 0)
        callback = &VPRenderVehicleHiDetailCB_Boat;
    else if (std::strstr(name, "_vlo"))
        callback = &VPRenderVehicleLoDetailCB_Boat;
    else if (alpha)
        callback = &VPRenderVehicleHiDetailAlphaCB_Boat;
    else
        callback = &VPRenderVehicleHiDetailCB_Boat;
    CVisibilityPlugins::SetAtomicRenderCallback(atomic, callback);
    HideDamaged(atomic);
    return atomic;
}

// 0x45F804: no _dam/_ok tail in this variant (TERAMATI).
RpAtomic* CVehicleModelInfo::SetAtomicRendererCB_Heli(
    RpAtomic* atomic, void*) {
    const char* name = GetFrameNodeName(AtomicFrame(atomic));
    RenderCallback callback = nullptr;
    if (std::strncmp(name, "toprotor", 8) == 0)
        callback = &VPRenderHeliRotorAlphaCB;
    else if (std::strncmp(name, "rearrotor", 9) == 0)
        callback = &VPRenderHeliTailRotorAlphaCB;
    CVisibilityPlugins::SetAtomicRenderCallback(atomic, callback);
    return atomic;
}

// 0x45F884
RpAtomic* CVehicleModelInfo::SetAtomicRendererCB_Train(
    RpAtomic* atomic, void*) {
    const char* name = GetFrameNodeName(AtomicFrame(atomic));
    RenderCallback callback;
    if (std::strstr(name, "_vlo"))
        callback = &VPRenderVehicleReallyLowDetailCB_BigVehicle;
    else if (HasAlpha(atomic))
        callback = &VPRenderTrainHiDetailAlphaCB;
    else
        callback = &VPRenderTrainHiDetailCB;
    CVisibilityPlugins::SetAtomicRenderCallback(atomic, callback);
    HideDamaged(atomic);
    return atomic;
}

// 0x45F958
RwObject* CVehicleModelInfo::SetAtomicFlagCB(RwObject* object,
                                             void* data) {
    VPSetAtomicFlag(reinterpret_cast<RpAtomic*>(object),
                    static_cast<uint16>(
                        reinterpret_cast<uintptr_t>(data)));
    return object;
}

// 0x45F97C
RwObject* CVehicleModelInfo::ClearAtomicFlagCB(RwObject* object,
                                               void* data) {
    VPClearAtomicFlag(reinterpret_cast<RpAtomic*>(object),
                      static_cast<uint16>(
                          reinterpret_cast<uintptr_t>(data)));
    return object;
}

// 0x45F9A0
RwObject* GetOkAndDamagedAtomicCB(RwObject* object, void* data) {
    uint32 id = VPGetAtomicId(reinterpret_cast<RpAtomic*>(object));
    if (id & 1)
        static_cast<RwObject**>(data)[0] = object;
    else if (id & 2)
        static_cast<RwObject**>(data)[1] = object;
    return object;
}

// 0x45F9E8. Handling word from the low byte of m_handlingId.
void CVehicleModelInfo::SetVehicleComponentFlags(RwFrame* frame,
                                                 uint32 flags) {
    uint8 handlingByte = static_cast<uint8>(m_handlingId);
    uint32 handling = *reinterpret_cast<uint32*>(
        HandlingManager + handlingByte * 0xE0 + 0xE0);
    auto setFlag = [frame](uint16 flag) {
        RwFrameForAllObjects(
            frame, &CVehicleModelInfo::SetAtomicFlagCB,
            reinterpret_cast<void*>(static_cast<uintptr_t>(flag)));
    };
    if (flags & 0x1000)
        setFlag(0x80);
    if (flags & 0x400000)
        setFlag(0x400);
    if (flags & 0x40000)
        setFlag(0x2000);
    if (flags & 0x80) {
        setFlag(0x10);
    } else if ((flags & 0x100) &&
               (!(flags & 0x60) || (handling & 1))) {
        setFlag(0x20);
    } else if (flags & 0x20) {
        setFlag(0x4);
    } else if (flags & 0x40) {
        setFlag(0x8);
    }
    if ((flags & 0x8000) &&
        ((flags & 0x6000) || (handling & 0x80000000)))
        setFlag(0x8000);
    if (flags & 0x2000)
        setFlag(0x100);
    else if (flags & 0x4000)
        setFlag(0x200);
    if (flags & 0x400)
        setFlag(0x40);
}

// 0x45FB68. Null frame unchecked (quirk).
void CVehicleModelInfo::GetWheelPosn(int32 index, CVector& posn,
                                     bool arg) {
    static const int32 wheelIds[4] = {5, 7, 2, 4};
    RwFrame* frame = GetFrameFromId(GetClump(), wheelIds[index]);
    if (m_vehicleType == VEHICLE_TYPE_PLANE && !arg) {
        RwMatrixTag* matrix = RwMatrixCreate();
        *matrix = frame->modelling;
        for (RwFrame* parent = FrameParent(frame); parent;
             parent = FrameParent(parent))
            RwMatrixTransform(matrix, &parent->modelling,
                          static_cast<RwOpCombineType>(2));
        std::memcpy(static_cast<void*>(&posn), &matrix->pos,
                    sizeof(posn));
        RwMatrixDestroy(matrix);
    } else {
        std::memcpy(static_cast<void*>(&posn),
                    &frame->modelling.pos, sizeof(posn));
    }
}

// 0x45FC40
bool CVehicleModelInfo::GetOriginalCompPosition(CVector& posn,
                                                int32 id) {
    RwFrame* frame = GetFrameFromId(GetClump(), id);
    if (!frame)
        return false;
    posn = *reinterpret_cast<CVector*>(&frame->modelling.pos);
    return true;
}

// 0x45FFF4
bool CVehicleModelInfo::IsUpgradeAvailable(VehicleUpgradePosn posn) {
    return m_pStructure->m_upgrades[posn].parentCompId >= 0;
}

// 0x460300
RpMaterial* RemoveWindowAlphaCB(RpMaterial* material, void* data) {
    if (Field<uint8>(material, 0xB) != 0xFF) {
        auto** cursor = static_cast<StoredMaterial**>(data);
        StoreMaterial(cursor, &MaterialColor(material), 4,
                      MaterialColor(material));
        MaterialColor(material) = 0;
    }
    return material;
}

// 0x460010
RpMaterial* CVehicleModelInfo::SetEditableMaterialsCB(
    RpMaterial* material, void* data) {
    auto** cursor = static_cast<StoredMaterial**>(data);
    RwTexture* texture = MaterialTexture(material);
    uint32 color = MaterialColor(material);
    if (ms_pRemapTexture && texture &&
        std::strncmp(TextureName(texture), "remap", 5) == 0) {
        StoreMaterial(cursor, material, 8,
                      reinterpret_cast<uint64>(texture));
        MaterialTexture(material) = ms_pRemapTexture;
    }
    if (texture == ms_pLightsTexture) {
        int32 lightIndex;
        switch (color & 0xFFFFFF) {
        case 0x00AFFF: lightIndex = FRONT_LEFT; break;
        case 0xC8FF00: lightIndex = FRONT_RIGHT; break;
        case 0x00FFB9: lightIndex = REAR_LEFT; break;
        case 0x003CFF: lightIndex = REAR_RIGHT; break;
        default: lightIndex = -1; break;
        }
        StoreMaterial(cursor, &MaterialColor(material), 4, color);
        MaterialColor(material) |= 0xFFFFFF;
        if (lightIndex != -1 && ms_lightsOn[lightIndex]) {
            StoreMaterial(cursor, material, 8,
                          reinterpret_cast<uint64>(texture));
            StoreMaterial(cursor,
                          static_cast<char*>(
                              static_cast<void*>(material)) +
                              0x18,
                          8, Field<uint64>(material, 0x18));
            MaterialTexture(material) = ms_pLightsOnTexture;
            Field<uint64>(material, 0x18) =
                *reinterpret_cast<uint64*>(LightSurfProps);
            Field<uint32>(material, 0x20) =
                *reinterpret_cast<uint32*>(LightSurfProps + 8);
        }
    } else {
        int32 colourIndex;
        switch (color & 0xFFFFFF) {
        case 0x00FF3C: colourIndex = 0; break;
        case 0xAF00FF: colourIndex = 1; break;
        case 0xFFFF00: colourIndex = 2; break;
        case 0xFF00FF: colourIndex = 3; break;
        default: colourIndex = -1; break;
        }
        if (colourIndex != -1) {
            StoreMaterial(cursor, &MaterialColor(material), 4,
                          color);
            const RwRGBA& table =
                ms_vehicleColourTable[ms_currentCol[colourIndex]];
            MaterialColor(material) =
                (color & 0xFF000000) | table.red |
                (static_cast<uint32>(table.green) << 8) |
                (static_cast<uint32>(table.blue) << 16);
        }
    }
    return material;
}

// 0x460350
RpAtomic* CVehicleModelInfo::SetEditableMaterialsCB(RpAtomic* atomic,
                                                    void* data) {
    if (AtomicObjectFlags(atomic) & 4) {
        if (VPGetAtomicId(atomic) & 0x1000)
            RpGeometryForAllMaterials(AtomicGeometry(atomic),
                                      &RemoveWindowAlphaCB, data);
        RpGeometryForAllMaterials(AtomicGeometry(atomic),
                                  &SetEditableMaterialsCB, data);
    }
    return atomic;
}

// 0x4603B0
void CVehicleModelInfo::SetEditableMaterials(RpClump* clump) {
    StoredMaterial* cursor = gStoredMaterials;
    RpClumpForAllAtomics(clump, &SetEditableMaterialsCB, &cursor);
    cursor->ptr = nullptr;
}

// 0x4603EC: clump argument ignored (TERAMATI).
void CVehicleModelInfo::ResetEditableMaterials(RpClump*) {
    for (StoredMaterial* entry = gStoredMaterials; entry->ptr;
         ++entry) {
        if (entry->size == 8)
            *static_cast<uint64*>(entry->ptr) = entry->value;
        else
            *static_cast<uint32*>(entry->ptr) =
                static_cast<uint32>(entry->value);
    }
}

// 0x4604D4
void CVehicleModelInfo::SetVehicleColour(uint8 col1, uint8 col2,
                                         uint8 col3, uint8 col4) {
    ms_currentCol[0] = m_lastCol[0] = col1;
    ms_currentCol[1] = m_lastCol[1] = col2;
    ms_currentCol[2] = m_lastCol[2] = col3;
    ms_currentCol[3] = m_lastCol[3] = col4;
}

// 0x460500
void CVehicleModelInfo::ChooseVehicleColour(uint8& col1, uint8& col2,
                                            uint8& col3, uint8& col4,
                                            int32 increment) {
    if (m_numPossibleColours == 0 || CheatActive[0x28]) {
        col1 = col2 = col3 = col4 = 0;
        return;
    }
    if (CheatActive[0x27]) {
        col1 = col2 = col3 = col4 = 0x7E;
        return;
    }
    auto pick = [this, increment, &col1, &col2, &col3, &col4]() {
        m_lastColUsed = static_cast<uint8>(
            (m_lastColUsed + increment) % m_numPossibleColours);
        col1 = m_possibleColours[0][m_lastColUsed];
        col2 = m_possibleColours[1][m_lastColUsed];
        col3 = m_possibleColours[2][m_lastColUsed];
        col4 = m_possibleColours[3][m_lastColUsed];
    };
    pick();
    if (m_numPossibleColours >= 2) {
        CVehicle* vehicle = FindPlayerVehicleExt(-1, false);
        if (vehicle) {
            int16 modelId = Field<int16>(vehicle, 0x32);
            if (ModelInfoPtrs[modelId] ==
                static_cast<CBaseModelInfo*>(this) &&
                Field<uint8>(vehicle, 0x574) == col1 &&
                Field<uint8>(vehicle, 0x575) == col2 &&
                Field<uint8>(vehicle, 0x576) == col3 &&
                Field<uint8>(vehicle, 0x577) == col4)
                pick();
        }
    }
}

// 0x4606A8
int32 CVehicleModelInfo::GetNumRemaps() {
    int32 count = 0;
    while (count < 4 && m_remaps[count])
        ++count;
    return count;
}

// 0x4606D0: a fifth remap overwrites m_animFileIndex (quirk).
// noinline (batch65): SetupCommonData in the original calls
// AddRemap out-of-line (TERAMATI A/B batch64 log orig
// AddRemap[sink] x36); the rev compiler inlined it into
// SetupCommonData (same TU), so the call structure -- and
// the device-test entry-hook on AddRemap -- never fired
// on the rev side. Behaviour is unchanged.
__attribute__((noinline)) void
CVehicleModelInfo::AddRemap(const char* name) {
    int32 index = 0;
    while (index < 4 && m_remaps[index])
        ++index;
    reinterpret_cast<const char**>(m_remaps)[index] = name;
}

// 0x4606FC: no bounds check (quirk).
void CVehicleModelInfo::AddWheelUpgrade(int32 wheelClass,
                                        int32 modelId) {
    ms_upgradeWheels[wheelClass][ms_numWheelUpgrades[wheelClass]++] =
        static_cast<int16>(modelId);
}

// 0x460730
int32 CVehicleModelInfo::GetNumWheelUpgrades(int32 wheelClass) {
    return ms_numWheelUpgrades[wheelClass];
}

// 0x460740
int32 CVehicleModelInfo::GetWheelUpgrade(int32 wheelClass,
                                         int32 index) {
    return ms_upgradeWheels[wheelClass][index];
}

// 0x460758: empty body.
void CVehicleModelInfo::DeleteVehicleColourTextures() {}

// 0x46075C. ms_pEnvironmentMaps untouched in this build.
void CVehicleModelInfo::LoadEnvironmentMaps() {
    int32 slot = TxdFindTxdSlot("particle");
    TxdPushCurrentTxd();
    TxdSetCurrentTxd(slot, nullptr);
    if (!gpWhiteTexture) {
        gpWhiteTexture = RwTextureRead("white", nullptr);
        Field<uint8>(gpWhiteTexture, 0x60) = 2;
    }
    TxdPopCurrentTxd();
}

// 0x4607C0: gpWhiteTexture destroyed without null check (quirk).
void CVehicleModelInfo::ShutdownEnvironmentMaps() {
    RwTextureDestroy(gpWhiteTexture);
    gpWhiteTexture = nullptr;
    if (pMatFxIdentityFrame)
        RwFrameDestroy(pMatFxIdentityFrame);
    pMatFxIdentityFrame = nullptr;
}

// 0x460904
void CVehicleModelInfo::SetCustomCarPlateText(char* text) {
    if (text)
        std::strncpy(tabCustomPlateText, text, 8);
    else
        tabCustomPlateText[0] = '\0';
}

// 0x46091C
char* CVehicleModelInfo::GetCustomCarPlateText() {
    return tabCustomPlateText[0] ? tabCustomPlateText : nullptr;
}

// 0x46092C
int32 CVehicleModelInfo::GetMaximumNumberOfPassengersFromNumberOfDoors(
    int32 modelId) {
    auto* info =
        static_cast<CVehicleModelInfo*>(ModelInfoPtrs[modelId]);
    if (info->m_vehicleType == VEHICLE_TYPE_BOAT ||
        info->m_vehicleType == VEHICLE_TYPE_TRAILER)
        return 0;
    int32 doors;
    if (modelId == 425)
        doors = 1;
    else if (modelId == 407 || modelId == 508)
        doors = 2;
    else if (modelId == -1)
        doors = 3;
    else
        doors = static_cast<uint8>(info->m_numDoors);
    uint8 handlingByte = static_cast<uint8>(info->m_handlingId);
    char* handling = HandlingManager + handlingByte * 0xE0 + 0xE0;
    if (doors != 0) {
        if (handling[1] & 2) {
            int32 value = doors - 2;
            if (value < 0)
                value = doors - 1;
            return value / 2;
        }
        if (modelId == 431 || modelId == 437)
            return 8;
        return doors - 1;
    }
    uint32 typeMask = 1u << info->m_vehicleType;
    if ((typeMask & 0x604) || (handling[1] & 2)) {
        const CVector& pos =
            info->m_pStructure->m_positions[VEHICLE_PART_FRONTSEAT];
        if (pos.x != 0.0f)
            return 1;
        return (pos.y != 0.0f) || (pos.z != 0.0f) ? 1 : 0;
    }
    if (modelId == 441 || modelId == 564)
        return 0;
    return 1;
}

// 0x460AFC
void CVehicleModelInfo::SetupLightFlags(CVehicle* vehicle) {
    uint8 flags = Field<uint8>(vehicle, 0x720);
    ms_lightsOn[FRONT_RIGHT] = flags & 1;
    ms_lightsOn[FRONT_LEFT] = (flags >> 1) & 1;
    ms_lightsOn[REAR_RIGHT] = (flags >> 2) & 1;
    ms_lightsOn[REAR_LEFT] = (flags >> 3) & 1;
}

// 0x553C18. Pool: 50 structures; m_bDealWithNoMemory left
// uninitialised in the original (quirk, kept). Remap table
// extracted from .data.rel.ro 0x830FD0 (TERAMATI contents).
void CVehicleModelInfo::SetupCommonData() {
    LoadVehicleColours();
    LoadingNewChunkLoaded();
    LoadVehicleUpgrades();
    LoadingNewChunkLoaded();
    LoadEnvironmentMaps();
    LoadingNewChunkLoaded();
    int32 slot = TxdFindTxdSlot("vehicle");
    if (slot == -1)
        slot = TxdAddTxdSlot("vehicle", "txd", true);
    TxdLoadTxd(slot, "MODELS\\GENERIC\\VEHICLE.TXD");
    TxdAddRef(slot);
    TxdPushCurrentTxd();
    TxdSetCurrentTxd(slot, nullptr);
    ms_pLightsTexture = RwTextureRead("vehiclelights128", nullptr);
    ms_pLightsOnTexture =
        RwTextureRead("vehiclelightson128", nullptr);
    TxdPopCurrentTxd();
    LoadingNewChunkLoaded();

    // Default-initialised, not value-initialised
    // (batch66): the original leaves m_bDealWithNoMemory
    // and the tail padding uninitialised (A/B batch65
    // loaders setupcommon fabdiff F23+0x18 orig
    // c7b6a59483726101 = owns byte 1 + untouched arena
    // pattern, rev 1 = zeroed tail). All other fields
    // are assigned below before use.
    auto* pool = new CVehicleStructurePool;
    pool->m_aStorage = new uint8[50 * 0x360];
    pool->m_aFlags = new uint8[50];
    std::memset(pool->m_aFlags, 0x80, 50);
    pool->m_nSize = 50;
    pool->m_nFreeIndex = -1;
    pool->m_bOwnsArrays = true;
    CVehicleStructure::m_pInfoPool = pool;

    CarFXInitialiseDirtTexture();

    static const struct {
        const char* model;
        const char* remap;
    } remaps[] = {
        {"blade", "blade92body256a"}, {"blade", "blade92body256b"},
        {"blade", "blade92body256c"},
        {"broadway", "broadway92body256a"},
        {"broadway", "broadway92body256b"},
        {"camper", "camper1"},
        {"elegy", "elegy1body256"}, {"elegy", "elegy2body256"},
        {"elegy", "elegy3body256"},
        {"flash", "flash1body256"}, {"flash", "flash2body256"},
        {"flash", "flash3body256"},
        {"jester", "jester1body256"}, {"jester", "jester2body256"},
        {"jester", "jester3body256"},
        {"remingtn", "remington1body"},
        {"remingtn", "remington2body"},
        {"remingtn", "remington3body"},
        {"savanna", "savanna92body256a"},
        {"savanna", "savanna92body256b"},
        {"savanna", "savanna92body256c"},
        {"slamvan", "slamvan8bit2561"},
        {"slamvan", "slamvan8bit2562"},
        {"slamvan", "slamvan8bit2563"},
        {"stratum", "stratum1body256"},
        {"stratum", "stratum2body256"},
        {"stratum", "stratum3body256"},
        {"sultan", "sultan1body"}, {"sultan", "sultan2body256"},
        {"sultan", "sultan3body256"},
        {"tornado", "tornado92body256a"},
        {"tornado", "tornado92body256b"},
        {"tornado", "tornado92body256c"},
        {"uranus", "uranus1body256"}, {"uranus", "Uranus2body256"},
        {"uranus", "Uranus3body256"},
    };
    for (const auto& entry : remaps) {
        auto* info = static_cast<CVehicleModelInfo*>(
            ModelInfoGetModelInfoRange(entry.model, 400, 630));
        info->AddRemap(entry.remap);
    }
}

// 0x557D10: DATA\CARCOLS.DAT. Sections col/car/car4 ended by
// "end". Commas and CR become spaces before sscanf; the colour
// line then scans for '#' unchecked (quirk).
void CVehicleModelInfo::LoadVehicleColours() {
    uint64 file = FileOpenFile("DATA\\CARCOLS.DAT", "r");
    char line[1024];
    int32 state = 0; // 0 none, 1 col, 2 car, 3 car4
    int32 colourIndex = 0;
    while (FileReadLine(file, line, 1024)) {
        int32 start = 0;
        while (line[start] != '\n' &&
               static_cast<uint8>(line[start] - 1) < 0x20)
            ++start;
        for (char* p = line + start;; ++p) {
            if (*p == ',' || *p == '\r')
                *p = ' ';
            else if (*p == '\0' || *p == '\n') {
                *p = '\0';
                break;
            }
        }
        const char* text = line + start;
        if (text[0] == '\0' || text[0] == '#')
            continue;
        if (state != 0) {
            if (text[0] == 'e' && text[1] == 'n' && text[2] == 'd') {
                state = 0;
                continue;
            }
            if (state == 1) {
                int32 r, g, b;
                std::sscanf(line, "%d %d %d", &r, &g, &b);
                RwRGBA& colour = ms_vehicleColourTable[colourIndex];
                colour.red = static_cast<uint8>(r);
                colour.green = static_cast<uint8>(g);
                colour.blue = static_cast<uint8>(b);
                colour.alpha = 0xFF;
                const char* p = text;
                while (*p != '#')
                    ++p;
                ++colourIndex;
                continue;
            }
            char name[64];
            int32 values[32];
            int32 count;
            // Hardening vs the original (which trusts CARCOLS.DAT):
            // bounded %63s into name[64], unknown model names are
            // skipped instead of dereferencing a null info, and the
            // colour count is clamped to m_possibleColours[4][8].
            // Identical results for well-formed data; this also
            // silences the -Wstringop-overflow at the store below.
            if (state == 3) {
                count = std::sscanf(
                    line,
                    "%63s %d %d %d %d %d %d %d %d %d %d %d %d %d %d "
                    "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d "
                    "%d %d %d",
                    name, &values[0], &values[1], &values[2],
                    &values[3], &values[4], &values[5], &values[6],
                    &values[7], &values[8], &values[9], &values[10],
                    &values[11], &values[12], &values[13],
                    &values[14], &values[15], &values[16],
                    &values[17], &values[18], &values[19],
                    &values[20], &values[21], &values[22],
                    &values[23], &values[24], &values[25],
                    &values[26], &values[27], &values[28],
                    &values[29], &values[30], &values[31]);
            } else {
                count = std::sscanf(
                    line,
                    "%63s %d %d %d %d %d %d %d %d %d %d %d %d %d %d "
                    "%d %d",
                    name, &values[0], &values[1], &values[2],
                    &values[3], &values[4], &values[5], &values[6],
                    &values[7], &values[8], &values[9], &values[10],
                    &values[11], &values[12], &values[13],
                    &values[14], &values[15]);
            }
            auto* info = static_cast<CVehicleModelInfo*>(
                ModelInfoGetModelInfo(name, nullptr));
            if (!info || count < 1)
                continue;
            int32 perColour = state == 3 ? 4 : 2;
            int32 numColours = (count - 1) / perColour;
            if (numColours > 8)
                numColours = 8;
            info->m_numPossibleColours =
                static_cast<uint8>(numColours);
            for (int32 i = 0; i < numColours; ++i) {
                for (int32 c = 0; c < 4; ++c)
                    info->m_possibleColours[c][i] =
                        c < perColour
                            ? static_cast<uint8>(
                                  values[i * perColour + c])
                            : 0;
            }
            continue;
        }
        if (text[0] == 'c' && text[1] == 'o' && text[2] == 'l')
            state = 1;
        else if (text[0] == 'c' && text[1] == 'a' && text[2] == 'r')
            state = text[3] == '4' ? 3 : 2;
    }
    FileCloseFile(file);
}

// 0x5582F8: DATA\CARMODS.DAT. Sections link/mods/wheel ended by
// "end"; strtok delimiters " \t," (static whitespace @0x757908).
// The model id variable is not reset between tokens (quirk);
// mods lines get "hydralics" + "stereo" appended (TERAMATI).
void CVehicleModelInfo::LoadVehicleUpgrades() {
    static const char whitespace[] = " \t,";
    uint64 file = FileOpenFile("DATA\\CARMODS.DAT", "r");
    std::memset(ms_numWheelUpgrades, 0, sizeof(ms_numWheelUpgrades));
    int32 state = 0; // 0 none, 1 link, 2 mods, 3 wheel
    char* line;
    while ((line = LoaderLoadLine(file)) != nullptr) {
        if (line[0] == '\0' || line[0] == '#')
            continue;
        if (state == 0) {
            if (std::strncmp("link", line, 4) == 0)
                state = 1;
            else if (std::strncmp("mods", line, 4) == 0)
                state = 2;
            else if (std::strncmp("wheel", line, 5) == 0)
                state = 3;
            continue;
        }
        if (std::strncmp("end", line, 3) == 0) {
            state = 0;
            continue;
        }
        if (state == 1) {
            char* token = std::strtok(line, whitespace);
            if (!token)
                continue;
            int32 id1 = -1, id2 = -1;
            auto* model = static_cast<CAtomicModelInfo*>(
                ModelInfoGetModelInfo(token, &id1));
            model->SetupVehicleUpgradeFlags(token);
            token = std::strtok(nullptr, whitespace);
            model = static_cast<CAtomicModelInfo*>(
                ModelInfoGetModelInfo(token, &id2));
            model->SetupVehicleUpgradeFlags(token);
            ms_linkedUpgrades.AddUpgradeLink(
                static_cast<int16>(id1), static_cast<int16>(id2));
        } else if (state == 2) {
            char* token = std::strtok(line, whitespace);
            if (!token)
                continue;
            int32 id = -1;
            auto* vehicle = static_cast<CVehicleModelInfo*>(
                ModelInfoGetModelInfo(token, &id));
            int32 index = 0;
            while ((token = std::strtok(nullptr, whitespace)) !=
                   nullptr) {
                auto* upgrade = static_cast<CAtomicModelInfo*>(
                    ModelInfoGetModelInfo(token, &id));
                upgrade->SetupVehicleUpgradeFlags(token);
                vehicle->m_upgradeModels[index++] =
                    static_cast<int16>(id);
            }
            auto* hydraulics = static_cast<CAtomicModelInfo*>(
                ModelInfoGetModelInfo("hydralics", &id));
            hydraulics->SetupVehicleUpgradeFlags("hydralics");
            vehicle->m_upgradeModels[index] =
                static_cast<int16>(id);
            auto* stereo = static_cast<CAtomicModelInfo*>(
                ModelInfoGetModelInfo("stereo", &id));
            stereo->SetupVehicleUpgradeFlags("stereo");
            vehicle->m_upgradeModels[index + 1] =
                static_cast<int16>(id);
        } else if (state == 3) {
            int32 wheelClass = -1;
            int32 id = -1;
            std::sscanf(line, "%d", &wheelClass);
            std::strtok(line, whitespace);
            char* token;
            while ((token = std::strtok(nullptr, whitespace)) !=
                   nullptr) {
                auto* wheel = static_cast<CAtomicModelInfo*>(
                    ModelInfoGetModelInfo(token, &id));
                wheel->SetupVehicleUpgradeFlags(token);
                AddWheelUpgrade(wheelClass, id);
            }
        }
    }
    FileCloseFile(file);
}
