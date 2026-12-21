#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"      // CVector
#include "../Maths/Quaternion.h" // CQuaternion
#include "ClumpModelInfo.h"      // CClumpModelInfo, RpClump/RpAtomic/
                                 // RwFrame/RwMatrixTag, assoc table

// CVehicleModelInfo — original in ModelInfo/VehicleModelInfo.cpp
// (DWARF decl VehicleModelInfo.h:270, size 0x6B0). Layout/vtable
// from DWARF + binary of the locked target; bodies in
// VehicleModelInfo.cpp from the arm64 disassembly at
// 0x45DD34..0x460B7C plus FileLoader_overlay 0x553C18/0x557D10/
// 0x5582F8 (74 unique ledger addresses for the class, plus the
// free functions of the same file). Status: reversed, NOT yet
// verified on device (see ledger).
//
// Vtable _ZTV17CVehicleModelInfo @ 0x82F3A0 (address point +0x10),
// TERAMATI relocations: slot0 = CBaseModelInfo::~D2 (the trivial
// CVehicleModelInfo D1 aliases it), slot1 = ~D0 0x460B2C (bare
// operator delete, no D1 body), 2-4 As*Ptr (base), 5 GetModelType
// 0x460B30 (returns 6), 6 GetTimeInfo (base), 7 Init 0x460B38,
// 8 Shutdown (CClumpModelInfo), 9 DeleteRwObject 0x45F218,
// 10 GetRwModelType (CClumpModelInfo), 11 CreateInstance()
// 0x45ECD0, 12 CreateInstance(RwMatrixTag*) (CClumpModelInfo),
// 13 SetAnimFile 0x45DFD4, 14 ConvertAnimFileIndex 0x45E034,
// 15 GetAnimFileIndex 0x460B74, 16 GetBoundingBox
// (CClumpModelInfo), 17 SetClump 0x45E07C. No new slots.
//
// m_animFileIndex at 0x6A8 hides CClumpModelInfo::m_animFileIndex
// (0x48); the ctor calls the CBaseModelInfo ctor directly and
// never touches the base field (TERAMATI 0x45DF50).

struct RpMaterial; // RenderWare, incomplete here
struct RpGeometry; // RenderWare, incomplete here
struct RwTexture;  // RenderWare, incomplete here
class CVehicle;    // Vehicles/Vehicle.h, incomplete here
enum RwOpCombineType : int32; // RenderWare bamatrix.h

// RwRGBA (RenderWare): 4 bytes, r/g/b/a order TERAMATI in
// LoadVehicleColours/SetEditableMaterialsCB stores.
struct RwRGBA {
    uint8 red;   // 0x00
    uint8 green; // 0x01
    uint8 blue;  // 0x02
    uint8 alpha; // 0x03
};
VALIDATE_SIZE(RwRGBA, 0x4);

// External dependencies, not yet reversed in this repo; declared
// only so this class links (addresses TERAMATI via PLT/GOT).
// RenderWare (C++ mangled in the original):
RpAtomic* RpAtomicClone(RpAtomic* atomic);       // 0x2B9B30-ish PLT
void RpAtomicDestroy(RpAtomic* atomic);
RpAtomic* RpAtomicSetFrame(RpAtomic* atomic, RwFrame* frame);
RpClump* RpClumpAddAtomic(RpClump* clump, RpAtomic* atomic);
RpClump* RpClumpRemoveAtomic(RpClump* clump, RpAtomic* atomic);
RwFrame* RwFrameCreate();
void RwFrameDestroy(RwFrame* frame);
RwFrame* RwFrameAddChild(RwFrame* parent, RwFrame* child);
RwFrame* RwFrameRemoveChild(RwFrame* child);
RwFrame* RwFrameForAllObjects(
    RwFrame* frame, RwObject* (*callback)(RwObject*, void*),
    void* data);
RwFrame* RwFrameUpdateObjects(RwFrame* frame);
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrixTag* matrix,
                          RwOpCombineType combineOp);
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
RwMatrixTag* RwMatrixCreate();
int32 RwMatrixDestroy(RwMatrixTag* matrix); // RwBool
RwMatrixTag* RwMatrixTransform(RwMatrixTag* matrix,
                               const RwMatrixTag* transform,
                               RwOpCombineType combineOp);
RwMatrixTag* RwMatrixRotate(RwMatrixTag* matrix, const RwV3d* axis,
                            float angle, RwOpCombineType combineOp);
RwV3d* RwV3dTransformPoints(RwV3d* out, const RwV3d* in,
                            int32 count, const RwMatrixTag* matrix);
RwTexture* RwTextureRead(const char* name, const char* maskName);
void RwTextureDestroy(RwTexture* texture);
typedef RwTexture* (*RwTextureFindCallBack)(const char* name);
RwTextureFindCallBack RwTextureGetFindCallBack();
void RwTextureSetFindCallBack(RwTextureFindCallBack callback);
RpMaterial* RpMaterialSetTexture(RpMaterial* material,
                                 RwTexture* texture);
RpGeometry* RpGeometryForAllMaterials(
    RpGeometry* geometry,
    RpMaterial* (*callback)(RpMaterial*, void*), void* data);
// MatFX plugin. Batch50 TERAMATI (nm both libs): these
// are C++-mangled in the original, not C symbols; the
// extern "C" declarations called BSS stubs from
// SetEnvMapCoeffCB (every vehicle PreRender crash lane).
int32 RpMatFXMaterialGetEffects(RpMaterial* material)
    asm("_Z25RpMatFXMaterialGetEffectsPK10RpMaterial");
RpMaterial* RpMatFXMaterialSetEffects(RpMaterial* material,
                                     int32 effects)
    asm("_Z25RpMatFXMaterialSetEffectsP10RpMaterial"
        "20RpMatFXMaterialFlags");
RpMaterial* RpMatFXMaterialSetEnvMapFrame(RpMaterial* material,
                                          RwFrame* frame)
    asm("_Z29RpMatFXMaterialSetEnvMapFrameP10RpMaterial"
        "P7RwFrame");
RpMaterial* RpMatFXMaterialSetEnvMapCoefficient(RpMaterial* material,
                                                float coeff)
    asm("_Z35RpMatFXMaterialSetEnvMapCoefficient"
        "P10RpMaterialf");
// Atomic/geometry helpers of the original (C++ mangled):
RpAtomic* GetFirstObject(RwFrame* frame);  // 0x6F5108
RpAtomic* GetSecondObject(RwFrame* frame);
RwFrame* GetFirstChild(RwFrame* frame);
extern RwTexture* gpWhiteTexture; // RenderWare global
extern void* RwEngineInstance;    // RenderWare global; +0x210 in
                                  // its vtable-ish table is the
                                  // texture-name compare (TERAMATI)

// VehicleType / VehicleUpgradePosn / VehiclePartPosn are global
// enums in the original (DWARF); values TERAMATI.
enum VehicleType {
    VEHICLE_TYPE_NONE = -1,
    VEHICLE_TYPE_CAR = 0,
    VEHICLE_TYPE_MONSTERTRUCK = 1,
    VEHICLE_TYPE_QUADBIKE = 2,
    VEHICLE_TYPE_HELI = 3,
    VEHICLE_TYPE_PLANE = 4,
    VEHICLE_TYPE_BOAT = 5,
    VEHICLE_TYPE_TRAIN = 6,
    VEHICLE_TYPE_NOT_USED = 7,
    VEHICLE_TYPE_FAKE_PLANE = 8,
    VEHICLE_TYPE_BIKE = 9,
    VEHICLE_TYPE_BMX = 10,
    VEHICLE_TYPE_TRAILER = 11,
};

enum VehicleUpgradePosn {
    VEHICLE_UPGRADE_BONNET = 0,
    VEHICLE_UPGRADE_BONNET_LEFT = 1,
    VEHICLE_UPGRADE_BONNET_RIGHT = 2,
    VEHICLE_UPGRADE_BONNET_DAMAGED = 3,
    VEHICLE_UPGRADE_BONNET_LEFT_DAMAGED = 4,
    VEHICLE_UPGRADE_BONNET_RIGHT_DAMAGED = 5,
    VEHICLE_UPGRADE_SPOILER = 6,
    VEHICLE_UPGRADE_SPOILER_DAMAGED = 7,
    VEHICLE_UPGRADE_WING_LEFT = 8,
    VEHICLE_UPGRADE_WING_RIGHT = 9,
    VEHICLE_UPGRADE_FRONTBULLBAR = 10,
    VEHICLE_UPGRADE_BACKBULLBAR = 11,
    VEHICLE_UPGRADE_FRONTLIGHTS = 12,
    VEHICLE_UPGRADE_FRONTLIGHTS_DAMAGED = 13,
    VEHICLE_UPGRADE_ROOF = 14,
    VEHICLE_UPGRADE_NITRO = 15,
    VEHICLE_UPGRADE_HYDRAULICS = 16,
    VEHICLE_UPGRADE_STEREO = 17,
    VEHICLE_UPGRADE_MAX = 18,
};

enum VehiclePartPosn {
    VEHICLE_PART_HEADLIGHTS = 0,
    VEHICLE_PART_TAILLIGHTS = 1,
    VEHICLE_PART_HEADLIGHTS2 = 2,
    VEHICLE_PART_TAILLIGHTS2 = 3,
    VEHICLE_PART_FRONTSEAT = 4,
    VEHICLE_PART_BACKSEAT = 5,
    VEHICLE_PART_EXHAUST = 6,
    VEHICLE_PART_ENGINE = 7,
    VEHICLE_PART_PETROLCAP = 8,
    VEHICLE_PART_HOOKUP = 9,
    VEHICLE_PART_PEDARM = 10,
    VEHICLE_PART_MISC_C = 11,
    VEHICLE_PART_MISC_D = 12,
    VEHICLE_PART_MISC_A = 13,
    VEHICLE_PART_MISC_B = 14,
    VEHICLE_PART_MAX_POSNS = 15,
    VEHICLE_PART_TRAIN_FRONT = 9,
    VEHICLE_PART_TRAIN_MID = 10,
    VEHICLE_PART_TRAIN_REAR = 11,
    VEHICLE_PART_TRAIN_MAX = 12,
    VEHICLE_PART_PLANE_AILERON = 9,
    VEHICLE_PART_PLANE_ELEVATOR = 10,
    VEHICLE_PART_PLANE_RUDDER = 11,
    VEHICLE_PART_PLANE_WINGTIP = 12,
    VEHICLE_PART_PLANE_MAX = 13,
    VEHICLE_PART_FAKE_PLANE_TAILLIGHT = 0,
    VEHICLE_PART_FAKE_PLANE_LEFTLIGHT = 1,
    VEHICLE_PART_FAKE_PLANE_RIGHTLIGHT = 2,
    VEHICLE_PART_BOAT_FRONTSEAT = 0,
    VEHICLE_PART_BOAT_MAX = 1,
    VEHICLE_PART_BIKE_BARGRIP = 10,
    VEHICLE_PART_BIKE_MISC_A = 11,
    VEHICLE_PART_BIKE_MISC_B = 12,
    VEHICLE_PART_BIKE_MAX = 13,
};

// Minimal CPool layout (DWARF pool.h:17, size 0x20) for
// CVehicleStructure::m_pInfoPool; same pattern as CColPool in
// ColStore.h. The pool type does not enter the static member's
// mangling, so a local struct is enough until CPool is reversed.
struct CVehicleStructurePool {
    void* m_aStorage;        // 0x00
    uint8* m_aFlags;         // 0x08
    int32 m_nSize;           // 0x10
    int32 m_nFreeIndex;      // 0x14
    bool m_bOwnsArrays;      // 0x18
    bool m_bDealWithNoMemory; // 0x19
};
VALIDATE_SIZE(CVehicleStructurePool, 0x20);
VALIDATE_OFFSET(CVehicleStructurePool, m_aFlags, 0x8);
VALIDATE_OFFSET(CVehicleStructurePool, m_nSize, 0x10);
VALIDATE_OFFSET(CVehicleStructurePool, m_nFreeIndex, 0x14);

class CVehicleModelInfo : public CClumpModelInfo {
public:
    // Nested types (DWARF). UpgradePosnDesc size 0x20.
    struct UpgradePosnDesc {
        CVector posn;       // 0x00
        CQuaternion quat;   // 0x0C
        int32 parentCompId; // 0x1C
    };

    // CVehicleStructure size 0x360. operator new/delete are
    // declared in DWARF but have no symbols (inlined pool
    // allocation, TERAMATI in SetClump/DeleteRwObject); the
    // inline definitions below reproduce that codegen's
    // semantics, including the null-storage crash when the pool
    // is full (quirk, kept).
    struct CVehicleStructure {
        CVector m_positions[15];          // 0x000
        UpgradePosnDesc m_upgrades[18];   // 0x0B4
        RpAtomic* m_pXtraAtomic[6];       // 0x2F8
        RpAtomic* m_pXtraAtomicLOD[6];    // 0x328
        int8 m_numXtraAtomics;            // 0x358
        uint32 m_nFlagDamageModelsAvailable; // 0x35C

        static CVehicleStructurePool* m_pInfoPool; // 0xB8D810

        CVehicleStructure();  // 0x45DD34
        ~CVehicleStructure(); // 0x45DDBC

        static void* operator new(std::size_t) throw() {
            CVehicleStructurePool* pool = m_pInfoPool;
            int32 index = pool->m_nFreeIndex + 1;
            if (index >= pool->m_nSize)
                index = 0;
            int32 start = index;
            while (true) {
                if (pool->m_aFlags[index] & 0x80)
                    break;
                ++index;
                if (index >= pool->m_nSize)
                    index = 0;
                if (index == start)
                    return nullptr; // pool full; caller memsets it
            }
            pool->m_aFlags[index] =
                static_cast<uint8>((pool->m_aFlags[index] + 1) & 0x7F);
            pool->m_nFreeIndex = index;
            return static_cast<char*>(pool->m_aStorage) +
                   index * 0x360;
        }
        static void* operator new(std::size_t, void* ptr) throw() {
            return ptr;
        }
        static void operator delete(void*, void*) throw() {}
        static void operator delete(void* ptr) {
            CVehicleStructurePool* pool = m_pInfoPool;
            int32 index = static_cast<int32>(
                (static_cast<char*>(ptr) -
                 static_cast<char*>(pool->m_aStorage)) /
                0x360);
            pool->m_aFlags[index] |= 0x80;
            if (index < pool->m_nFreeIndex)
                pool->m_nFreeIndex = index;
        }
    };

    // CLinkedUpgradeList size 0x7C. Ctor has no symbol (inlined);
    // m_number = 0 is INFERENSI from AddUpgradeLink usage.
    struct CLinkedUpgradeList {
        int16 m_model1[30]; // 0x00
        int16 m_model2[30]; // 0x3C
        int32 m_number;     // 0x78

        CLinkedUpgradeList() : m_number(0) {}
        // No bounds check (TERAMATI 0x45DE6C).
        void AddUpgradeLink(int16 model1, int16 model2);
        // Scans backwards; -1 when absent (TERAMATI 0x45DE90).
        int16 FindOtherUpgrade(int16 model) const;
    };

    // VehicleDesc size 8: one assoc array per vehicle type.
    struct VehicleDesc {
        RwObjectNameIdAssocation* pAssocArray; // 0x00
    };

    // Light indices (DWARF nested enum).
    enum {
        FRONT_LEFT = 0,
        FRONT_RIGHT = 1,
        REAR_LEFT = 2,
        REAR_RIGHT = 3,
    };

    RpMaterial* pCustomPlateMaterial;   // 0x50
    char tabCustomPlateText[9];         // 0x58
    uint8 nCarplateDesign;              // 0x61
    char m_gameName[8];                 // 0x62
    VehicleType m_vehicleType;          // 0x6C
    float m_wheelScale;                 // 0x70
    float m_wheelScaleRear;             // 0x74
    int16 m_wheelId;                    // 0x78
    int16 m_handlingId;                 // 0x7A
    int8 m_numDoors;                    // 0x7C
    int8 m_inList;                      // 0x7D
    int8 m_flags;                       // 0x7E (hides base m_flags)
    int8 m_wheelUpgradeClass;           // 0x7F
    int8 m_NumTimesUsed;                // 0x80
    int16 m_freq;                       // 0x82
    uint32 m_compRules;                 // 0x84
    float m_steerAngle;                 // 0x88
    CVehicleStructure* m_pStructure;    // 0x90
    RpMaterial* m_firstColour[49];      // 0x98
    RpMaterial* m_secondColour[33];     // 0x220
    RpMaterial* m_thirdColour[17];      // 0x328
    RpMaterial* m_fourthColour[17];     // 0x3B0
    RpMaterial* m_aDirtMaterials[64];   // 0x438
    uint8 m_possibleColours[4][8];      // 0x638
    uint8 m_numPossibleColours;         // 0x658
    uint8 m_lastColUsed;                // 0x659
    uint8 m_lastCol[4];                 // 0x65A
    int16 m_upgradeModels[18];          // 0x65E
    const char* m_remaps[4];            // 0x688
    unsigned long long m_animFileIndex; // 0x6A8 (hides base 0x48)

    // Statics (addresses TERAMATI via nm/GOT).
    static RwTexture* ms_pEnvironmentMaps[1];
    static VehicleDesc ms_vehicleDescs[12]; // 0x8614C0, .data.rel.ro
    static RwRGBA ms_vehicleColourTable[128]; // 0xB8D818
    static RwTexture* ms_pLightsTexture;      // 0xB8DA18
    static RwTexture* ms_pLightsOnTexture;    // 0xB8DA20
    static int16 ms_numWheelUpgrades[4];      // 0xB8DA28
    static int16 ms_upgradeWheels[4][15];     // 0xB8DA30
    static int8 ms_compsUsed[2];              // 0xB8DAA8
    static uint8 ms_currentCol[4];            // 0xB8DAAA
    static RwTexture* ms_pRemapTexture;       // 0xB8DAB0
    static CLinkedUpgradeList ms_linkedUpgrades; // 0xB8DAB8
    static int8 ms_compsToUse[2]; // 0x85FBA0, init {-2, -2}
    static bool ms_lightsOn[4];   // 0xB8DB40

    CVehicleModelInfo(); // 0x45DF50
    ~CVehicleModelInfo() override = default; // D0 0x460B2C (weak)

    uint8 GetModelType() override; // 0x460B30, returns 6
    void Init() override;          // 0x460B38
    void DeleteRwObject() override; // 0x45F218
    RwObject* CreateInstance() override; // 0x45ECD0
    void SetAnimFile(const char* name) override;    // 0x45DFD4
    void ConvertAnimFileIndex() override;           // 0x45E034
    unsigned long long GetAnimFileIndex() override; // 0x460B74
    void SetClump(RpClump* clump) override;         // 0x45E07C

    void SetAtomicRenderCallbacks(); // 0x45E2A8
    void SetRenderPipelines();       // 0x45E334
    void PreprocessHierarchy();      // 0x45E3B0
    void ReduceMaterialsInVehicle(); // 0x45E994
    void FindEditableMaterialList(); // 0x45EAEC
    void SetCarCustomPlate();        // 0x45EC44
    int32 ChooseComponent();         // 0x45EEDC
    int32 ChooseSecondComponent();   // 0x45EFFC
    void DisableEnvMap();            // 0x45F19C
    void SetEnvMapCoeff(float coeff); // 0x45F1B8
    void SetVehicleComponentFlags(RwFrame* frame,
                                  uint32 flags); // 0x45F9E8
    void GetWheelPosn(int32 index, CVector& posn,
                      bool arg); // 0x45FB68
    bool GetOriginalCompPosition(CVector& posn,
                                 int32 id); // 0x45FC40
    bool IsUpgradeAvailable(VehicleUpgradePosn posn); // 0x45FFF4
    void SetVehicleColour(uint8 col1, uint8 col2, uint8 col3,
                          uint8 col4); // 0x4604D4
    void ChooseVehicleColour(uint8& col1, uint8& col2, uint8& col3,
                             uint8& col4, int32 increment); // 0x460500
    int32 GetNumRemaps();              // 0x4606A8
    void AddRemap(const char* name);   // 0x4606D0
    void SetCustomCarPlateText(char* text); // 0x460904
    char* GetCustomCarPlateText();          // 0x46091C

    static void SetupCommonData();       // 0x553C18
    static void LoadVehicleColours();    // 0x557D10
    static void LoadVehicleUpgrades();   // 0x5582F8
    static void ShutdownLightTexture();  // 0x45DE24
    static RwTexture* FindTextureCB(const char* name); // 0x45DED0
    static void UseCommonVehicleTexDicationary();      // 0x45DF00
    static void StopUsingCommonVehicleTexDicationary(); // 0x45DF28
    static void DeleteVehicleColourTextures(); // 0x460758, empty
    static void LoadEnvironmentMaps();         // 0x46075C
    static void ShutdownEnvironmentMaps();     // 0x4607C0
    static void AddWheelUpgrade(int32 wheelClass,
                                int32 modelId); // 0x4606FC
    static int32 GetNumWheelUpgrades(int32 wheelClass); // 0x460730
    static int32 GetWheelUpgrade(int32 wheelClass,
                                 int32 index); // 0x460740
    static int32 GetMaximumNumberOfPassengersFromNumberOfDoors(
        int32 modelId); // 0x46092C
    static void SetupLightFlags(CVehicle* vehicle); // 0x460AFC
    static void SetEditableMaterials(RpClump* clump);   // 0x4603B0
    static void ResetEditableMaterials(RpClump* clump); // 0x4603EC

    // Callbacks (all static in the original).
    static RpAtomic* SetEnvironmentMapAtomicCB(RpAtomic* atomic,
                                               void* data); // 0x45F164
    static RpAtomic* SetEnvMapCoeffAtomicCB(RpAtomic* atomic,
                                            void* data); // 0x45F1E0
    static RwFrame* CollapseFramesCB(RwFrame* frame,
                                     void* data); // 0x45F2E4
    static RwObject* MoveObjectsCB(RwObject* object,
                                   void* data); // 0x45F334
    static RpAtomic* HideDamagedAtomicCB(RpAtomic* atomic,
                                         void* data); // 0x45F358
    static RpAtomic* HideAllComponentsAtomicCB(RpAtomic* atomic,
                                               void* data); // 0x45F3C4
    static RpMaterial* HasAlphaMaterialCB(RpMaterial* material,
                                          void* data); // 0x45F400
    static RpAtomic* SetAtomicRendererCB(RpAtomic* atomic,
                                         void* data); // 0x45F41C
    static RpAtomic* SetAtomicRendererCB_RealHeli(RpAtomic* atomic,
                                                  void* data); // 0x45F50C
    static RpAtomic* SetAtomicRendererCB_BigVehicle(RpAtomic* atomic,
                                                    void* data); // 0x45F63C
    static RpAtomic* SetAtomicRendererCB_Boat(RpAtomic* atomic,
                                              void* data); // 0x45F710
    static RpAtomic* SetAtomicRendererCB_Heli(RpAtomic* atomic,
                                              void* data); // 0x45F804
    static RpAtomic* SetAtomicRendererCB_Train(RpAtomic* atomic,
                                               void* data); // 0x45F884
    static RwObject* SetAtomicFlagCB(RwObject* object,
                                     void* data); // 0x45F958
    static RwObject* ClearAtomicFlagCB(RwObject* object,
                                       void* data); // 0x45F97C
    static RpMaterial* SetEditableMaterialsCB(RpMaterial* material,
                                              void* data); // 0x460010
    static RpAtomic* SetEditableMaterialsCB(RpAtomic* atomic,
                                            void* data); // 0x460350
    static RpMaterial* GetEditableMaterialListCB(RpMaterial* material,
                                                 void* data); // 0x460434
    static RpAtomic* GetEditableMaterialListCB(RpAtomic* atomic,
                                               void* data); // 0x46049C
    static RpMaterial* GetMatFXEffectMaterialCB(RpMaterial* material,
                                                void* data); // 0x460800
    static RpMaterial* SetEnvironmentMapCB(RpMaterial* material,
                                           void* data); // 0x46083C
    static RpMaterial* SetEnvMapCoeffCB(RpMaterial* material,
                                        void* data); // 0x4608B8
    static RpAtomic* SetRenderPipelinesCB(RpAtomic* atomic,
                                          void* data); // 0x460900, ret

    // Inline in the original (no symbols); bodies INFERENSI from
    // the DWARF declarations and field names unless noted.
    // BELUM TERBUKTI: SetBikeVars third argument, flag mask vs
    // bit semantics, AvoidSameVehicleColour, the no-arg
    // SetVehicleComponentFlags.
    void SetGameName(const char* name) {
        std::strncpy(m_gameName, name, sizeof(m_gameName));
    }
    const char* GetGameName() const { return m_gameName; }
    void SetVehicleClass(VehicleType type) { m_vehicleType = type; }
    VehicleType GetVehicleClass() const { return m_vehicleType; }
    void SetWheels(int32 wheelId, float wheelScale,
                   float wheelScaleRear) {
        m_wheelId = static_cast<int16>(wheelId);
        m_wheelScale = wheelScale;
        m_wheelScaleRear = wheelScaleRear;
    }
    float GetWheelScale(bool rear) const {
        return rear ? m_wheelScaleRear : m_wheelScale;
    }
    int32 GetWheelModelId() const { return m_wheelId; }
    void SetBikeVars(int32 handlingId, float steerAngle, float) {
        m_handlingId = static_cast<int16>(handlingId);
        m_steerAngle = steerAngle;
    }
    float GetSteerAngle() const { return m_steerAngle; }
    void SetNumberOfDoors(int32 doors) {
        m_numDoors = static_cast<int8>(doors);
    }
    int32 GetNumberOfDoors() const { return m_numDoors; }
    const CVector& GetPosnOnVehicle(VehiclePartPosn posn) const {
        return m_pStructure->m_positions[posn];
    }
    const CVector& GetFrontSeatPosn() const {
        return m_pStructure->m_positions[VEHICLE_PART_FRONTSEAT];
    }
    const CVector& GetBackSeatPosn() const {
        return m_pStructure->m_positions[VEHICLE_PART_BACKSEAT];
    }
    void SetHandlingId(int32 handlingId) {
        m_handlingId = static_cast<int16>(handlingId);
    }
    int32 GetHandlingId() const { return m_handlingId; }
    void SetVehicleList(int32 inList) {
        m_inList = static_cast<int8>(inList);
    }
    int32 GetVehicleList() const { return m_inList; }
    void SetVehicleFreq(int32 freq) {
        m_freq = static_cast<int16>(freq);
    }
    int32 GetVehicleFreq() const { return m_freq; }
    void SetFlags(int32 flags) {
        m_flags = static_cast<int8>(flags);
    }
    void SetFlag(int32 flag) {
        m_flags = static_cast<int8>(m_flags | flag);
    }
    void ClearFlag(int32 flag) {
        m_flags = static_cast<int8>(m_flags & ~flag);
    }
    int32 GetFlag(int32 flag) const { return m_flags & flag; }
    void SetComponentRulesMask(uint32 mask) { m_compRules = mask; }
    bool IsCompDamageModelAvailable(uint32 comp) const {
        return (m_pStructure->m_nFlagDamageModelsAvailable &
                (1u << comp)) != 0;
    }
    int32 GetNumPossibleColours() const {
        return m_numPossibleColours;
    }
    RpMaterial* GetDirtMaterial(uint32 index) const {
        return m_aDirtMaterials[index];
    }
    const char* GetRemapTxdIndex(int16 index) const {
        return m_remaps[index];
    }
    UpgradePosnDesc& GetUpgradeDescriptor(VehicleUpgradePosn posn) {
        return m_pStructure->m_upgrades[posn];
    }
    void SetVehicleUpgrade(VehicleUpgradePosn posn, int16 modelId) {
        m_upgradeModels[posn] = modelId;
    }
    int16 GetVehicleUpgrade(VehicleUpgradePosn posn) const {
        return m_upgradeModels[posn];
    }
    void SetWheelUpgradeClass(int32 wheelClass) {
        m_wheelUpgradeClass = static_cast<int8>(wheelClass);
    }
    int32 GetWheelUpgradeClass() const {
        return m_wheelUpgradeClass;
    }
    void SetCustomCarPlateDesign(uint8 design) {
        nCarplateDesign = design;
    }
    uint8 GetCustomCarPlateDesign() const {
        return nCarplateDesign;
    }
    uint8 CustomCarPlatingAvailable() const {
        return pCustomPlateMaterial != nullptr;
    }
    RpMaterial* GetCustomPlateMaterial() const {
        return pCustomPlateMaterial;
    }
    int32 GetNumTimesUsed() const { return m_NumTimesUsed; }
    void ResetNumTimesUsed() { m_NumTimesUsed = 0; }
    void IncreaseNumTimesUsed() { ++m_NumTimesUsed; }
    static const CLinkedUpgradeList& GetLinkedUpgradeList() {
        return ms_linkedUpgrades;
    }
    static void SetComponentsToUse(int8 comp1, int8 comp2) {
        ms_compsToUse[0] = comp1;
        ms_compsToUse[1] = comp2;
    }
    static void GetComponentsUsed(int8& comp1, int8& comp2) {
        comp1 = ms_compsUsed[0];
        comp2 = ms_compsUsed[1];
    }
    static RwRGBA& GetVehicleColour(int32 index) {
        return ms_vehicleColourTable[index];
    }
    static void SetRemapTexture(RwTexture* texture) {
        ms_pRemapTexture = texture;
    }
};

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(CVehicleModelInfo, 0x6B0);
VALIDATE_OFFSET(CVehicleModelInfo, pCustomPlateMaterial, 0x50);
VALIDATE_OFFSET(CVehicleModelInfo, tabCustomPlateText, 0x58);
VALIDATE_OFFSET(CVehicleModelInfo, nCarplateDesign, 0x61);
VALIDATE_OFFSET(CVehicleModelInfo, m_gameName, 0x62);
VALIDATE_OFFSET(CVehicleModelInfo, m_vehicleType, 0x6C);
VALIDATE_OFFSET(CVehicleModelInfo, m_wheelScale, 0x70);
VALIDATE_OFFSET(CVehicleModelInfo, m_wheelScaleRear, 0x74);
VALIDATE_OFFSET(CVehicleModelInfo, m_wheelId, 0x78);
VALIDATE_OFFSET(CVehicleModelInfo, m_handlingId, 0x7A);
VALIDATE_OFFSET(CVehicleModelInfo, m_numDoors, 0x7C);
VALIDATE_OFFSET(CVehicleModelInfo, m_inList, 0x7D);
VALIDATE_OFFSET(CVehicleModelInfo, m_flags, 0x7E);
VALIDATE_OFFSET(CVehicleModelInfo, m_wheelUpgradeClass, 0x7F);
VALIDATE_OFFSET(CVehicleModelInfo, m_NumTimesUsed, 0x80);
VALIDATE_OFFSET(CVehicleModelInfo, m_freq, 0x82);
VALIDATE_OFFSET(CVehicleModelInfo, m_compRules, 0x84);
VALIDATE_OFFSET(CVehicleModelInfo, m_steerAngle, 0x88);
VALIDATE_OFFSET(CVehicleModelInfo, m_pStructure, 0x90);
VALIDATE_OFFSET(CVehicleModelInfo, m_firstColour, 0x98);
VALIDATE_OFFSET(CVehicleModelInfo, m_secondColour, 0x220);
VALIDATE_OFFSET(CVehicleModelInfo, m_thirdColour, 0x328);
VALIDATE_OFFSET(CVehicleModelInfo, m_fourthColour, 0x3B0);
VALIDATE_OFFSET(CVehicleModelInfo, m_aDirtMaterials, 0x438);
VALIDATE_OFFSET(CVehicleModelInfo, m_possibleColours, 0x638);
VALIDATE_OFFSET(CVehicleModelInfo, m_numPossibleColours, 0x658);
VALIDATE_OFFSET(CVehicleModelInfo, m_lastColUsed, 0x659);
VALIDATE_OFFSET(CVehicleModelInfo, m_lastCol, 0x65A);
VALIDATE_OFFSET(CVehicleModelInfo, m_upgradeModels, 0x65E);
VALIDATE_OFFSET(CVehicleModelInfo, m_remaps, 0x688);
VALIDATE_OFFSET(CVehicleModelInfo, m_animFileIndex, 0x6A8);
VALIDATE_SIZE(CVehicleModelInfo::UpgradePosnDesc, 0x20);
VALIDATE_OFFSET(CVehicleModelInfo::UpgradePosnDesc, parentCompId, 0x1C);
VALIDATE_SIZE(CVehicleModelInfo::CVehicleStructure, 0x360);
VALIDATE_OFFSET(CVehicleModelInfo::CVehicleStructure, m_upgrades, 0xB4);
VALIDATE_OFFSET(CVehicleModelInfo::CVehicleStructure, m_pXtraAtomic, 0x2F8);
VALIDATE_OFFSET(CVehicleModelInfo::CVehicleStructure, m_pXtraAtomicLOD, 0x328);
VALIDATE_OFFSET(CVehicleModelInfo::CVehicleStructure, m_numXtraAtomics, 0x358);
VALIDATE_OFFSET(CVehicleModelInfo::CVehicleStructure,
                m_nFlagDamageModelsAvailable, 0x35C);
VALIDATE_SIZE(CVehicleModelInfo::CLinkedUpgradeList, 0x7C);
VALIDATE_OFFSET(CVehicleModelInfo::CLinkedUpgradeList, m_model2, 0x3C);
VALIDATE_OFFSET(CVehicleModelInfo::CLinkedUpgradeList, m_number, 0x78);
VALIDATE_SIZE(CVehicleModelInfo::VehicleDesc, 0x8);
#pragma GCC diagnostic pop

// Free functions of VehicleModelInfo.cpp (ledger, same file).
RwObject* GetOkAndDamagedAtomicCB(RwObject* object,
                                  void* data); // 0x45F9A0
bool IsValidCompRule(int32 rule);              // 0x45FC88
int32 GetListOfComponentsNotUsedByRules(uint32 rules, int32 numComps,
                                        int32* out); // 0x45FCE0
int32 CountCompsInRule(int32 comps);                 // 0x45FE80
int32 ChooseComponent(int32 rule, int32 comps);      // 0x45FEA4
RpMaterial* RemoveWindowAlphaCB(RpMaterial* material,
                                void* data); // 0x460300
