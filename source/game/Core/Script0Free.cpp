// Script0Free — see Script0Free.h for scope/status. Bodies
// follow the arm64 disassembly of the locked target build
// (SHA-256 12527bfd...c6af11) case by case; addresses in
// comments are the original entry points. Status: reversed,
// NOT verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Canonical headers: RunningScript.h (CRunningScript layout +
// the three handler declarations), Vector.h (CVector).
// CTheScripts statics/functions used here are declared
// minimally below with their original mangled names — same
// practice as Scripts/RunningScript.cpp; coordinator dedupe.
// Other external classes are likewise minimal declarations
// with exact signatures (mangling TERAMATI from PLT
// relocations); entity fields are reached by raw offset.
// Data globals use asm-labelled aliases or static-member
// declarations with the original mangled names (GOT
// relocations TERAMATI).
#include "Script0Free.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <new>

class CEntity;
class CObject;
class CPed;
class CVehicle;
enum eCopType : int32;
enum ePedType : int32;
enum eSaveTypes : int32;
enum eWeaponType : int32;

class CCarCtrl {
public:
    static CVehicle* CreateCarForScript(int32 model, CVector pos,
                                        uint8 mission);
    static bool JoinCarWithRoadSystemGotoCoors(CVehicle* vehicle,
                                               const CVector& pos,
                                               bool a, bool b);
    static void JoinCarWithRoadSystem(CVehicle* vehicle);
    static void SetCoordsOfScriptCar(CVehicle* vehicle, float x,
                                     float y, float z, uint8 a,
                                     uint8 b);
    static void RemoveFromInterestingVehicleList(CVehicle* vehicle);
};
class CCamera {
public:
    // Padded to the canonical size (Core/Camera.h VALIDATE_SIZE
    // 0xDB0, TERAMATI); extern-only here, defined in
    // Camera.cpp (batch18 stub consistency).
    char m_pad0[0xDB0];
    bool IsSphereVisible(const CVector& pos, float radius);
};
VALIDATE_SIZE(CCamera, 0xDB0);
class CClock {
public:
    static uint8 ms_nGameClockHours;   // GOT _ZN6CClock18...
    static uint8 ms_nGameClockMinutes; // GOT _ZN6CClock20...
    static void SetGameClock(uint8 hours, uint8 minutes,
                             uint8 seconds);
    static int32 GetGameClockMinutesUntil(uint8 hours,
                                          uint8 minutes);
};
class CEntity {
public:
    void UpdateRwFrame();
    void SetupBigBuilding();
    float GetDistanceFromCentreOfMassToBaseOfModel();
};
struct RwMatrixTag;
class CMatrix {
public:
    void SetRotate(float x, float y, float z);
    void UpdateRwMatrix(RwMatrixTag* rwMatrix) const;
};
class CMessages {
public:
    static void AddBigMessage(uint16* text, uint32 time,
                              uint16 style);
    static void AddMessage(const char* label, uint16* text,
                           uint32 time, uint16 style, bool brief);
    static void AddMessageJumpQ(const char* label, uint16* text,
                                uint32 time, uint16 style,
                                bool brief);
    static void ClearMessages(uint8 a);
};
class CMissionCleanup {
public:
    void Process();
};
class CModelInfo {
public:
    static void* ms_modelInfoPtrs[]; // GOT _ZN10CModelInfo16...
};
class MobileSettings {
public:
    static char settings[]; // _ZN14MobileSettings8settingsE
};
class CObject {
public:
    static CObject* Create(int32 model, bool a);
};
class CPad {
public:
    static CPad* GetPad(int32 pad);
    bool GetHorn(bool a);
};
class CPed {
public:
    static void* operator new(std::size_t size);
    static void* operator new(std::size_t, void* p) { return p; }
    void SetCharCreatedBy(uint8 createdBy);
    void GrantAmmo(eWeaponType weapon, uint32 ammo);
};
class CCopPed : public CPed {
public:
    explicit CCopPed(eCopType type);
};
class CEmergencyPed : public CPed {
public:
    CEmergencyPed(uint32 type, uint32 model);
};
class CCivilianPed : public CPed {
public:
    CCivilianPed(ePedType type, uint32 model);
};
class CPhysical {
public:
    void AddToMovingList();
};
class CPlaceable {
public:
    bool IsWithinArea(float x1, float y1, float x2, float y2) const;
    bool IsWithinArea(float x1, float y1, float z1, float x2,
                      float y2, float z2) const;
};
class CPlayerPed : public CPed {
public:
    static void SetupPlayerPed(int32 player);
    static void DeactivatePlayerPed(int32 player);
    static void ReactivatePlayerPed(int32 player);
    void SetWantedLevel(int32 level);
    void SetWantedLevelNoDrop(int32 level);
};
class CPopulation {
public:
    static int32 ms_nTotalMissionPeds; // GOT _ZN11CPopulation20...
};
class CSimpleTransform {
public:
    void UpdateRwMatrix(RwMatrixTag* rwMatrix) const;
};
class CStreaming {
public:
    static char ms_aInfoForModel[]; // stride 0x14, state +0x10
    static void RequestModel(int32 model, int32 flags);
    static void RequestSpecialModel(int32 slot, const char* name,
                                    int32 flags);
    static void LoadAllRequestedModels(bool a);
};
class CTask {
public:
    static void* operator new(std::size_t size);
    static void* operator new(std::size_t, void* p) { return p; }
};
class CTaskManager {
public:
    void SetTask(CTask* task, int32 slot, bool a);
};
class CTaskSimplePlayerOnFoot : public CTask {
public:
    CTaskSimplePlayerOnFoot();
};
class CTaskSimpleStandStill : public CTask {
public:
    CTaskSimpleStandStill(int32 time, bool a, bool b, float c);
};
class CTaskUtilityLineUpPedWithCar;
class CTaskSimpleCarSetPedInAsDriver {
public:
    CTaskSimpleCarSetPedInAsDriver(
        CVehicle* vehicle, CTaskUtilityLineUpPedWithCar* lineUp);
    ~CTaskSimpleCarSetPedInAsDriver();
    bool ProcessPed(CPed* ped);

private:
    // Stack object at sp+0x8 in the original, field written at
    // +0x30: size 0x40 (INFERENSI, same as the passenger
    // variant in Script2Free).
    char _raw[0x40];
};
VALIDATE_SIZE(CTaskSimpleCarSetPedInAsDriver, 0x40);
class CText {
public:
    uint16* Get(const char* key);
};
class CTheScripts {
public:
    static CRunningScript* pActiveScripts; // GOT _ZN11CTheScripts14...
    static CRunningScript* pIdleScripts;   // GOT _ZN11CTheScripts12...
    static uint8* ScriptSpace;             // GOT _ZN11CTheScripts11...
    static char UsedObjectArray[]; // stride 0x1C, model +0x18
    static uint8 bAlreadyRunningAMissionScript;
    static uint8 bAddNextMessageToPreviousBriefs;
    static int32 StoreVehicleIndex;
    static uint8 StoreVehicleWasRandom;
    static void ClearSpaceForMissionEntity(const CVector& pos,
                                           CEntity* entity);
    static void RemoveThisPed(CPed* ped);
    static void HighlightImportantArea(unsigned long long key,
                                       float x1, float y1, float x2,
                                       float y2, float z);
};
class CTimer {
public:
    static uint32 m_snTimeInMilliseconds; // GOT _ZN6CTimer22...
    static float ms_fTimeStep;            // GOT _ZN6CTimer12...
};
class CVehicle {
public:
    void SetVehicleCreatedBy(int32 createdBy, bool a);
};
class CWorld {
public:
    static char Players[]; // stride 0x1D8, ped pointer at +0x00
    static uint8 PlayerInFocus;
    static void Add(CEntity* entity);
    static void Remove(CEntity* entity);
    static void RemoveReferencesToDeletedObject(CEntity* entity);
    static float FindGroundZForCoord(float x, float y);
};

void CamShakeNoPos(CCamera* camera, float strength);
void SaveGameForPause(eSaveTypes type, char* name);
class CWanted;
CWanted* FindPlayerWanted(int32 player);

// ---- data globals (asm aliases, original mangled names) ----
extern int32 ScriptParams[] asm("ScriptParams");
extern CText ext_TheText asm("TheText");
extern CCamera ext_TheCamera asm("TheCamera");
extern int32 ext_AllowMissionReplay asm("AllowMissionReplay");
extern int32 ext_missionReplaySetting asm("missionReplaySetting");
extern uint8 ext_DoMissionCleanup asm("DoMissionCleanup");
extern int32 ext_IsOddJob asm("IsOddJob");
extern int32 ext_SaveGameStateType asm("SaveGameStateType");

struct PoolView {
    uint8* objects; // +0x00
    uint8* flags;   // +0x08 generation bytes, sign = free
    int32 size;     // +0x10
    int32 _pad14;
};
VALIDATE_OFFSET(PoolView, objects, 0x00);
VALIDATE_OFFSET(PoolView, flags, 0x08);
VALIDATE_OFFSET(PoolView, size, 0x10);
extern PoolView* ext_pedPool asm("_ZN6CPools11ms_pPedPoolE");
extern PoolView* ext_vehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
extern PoolView* ext_objectPool asm("_ZN6CPools14ms_pObjectPoolE");

// Mission-cleanup list view: 75 entries {type, handle}, count
// byte at +0x258 (TERAMATI at every inlined walk).
struct MissionCleanupView {
    struct Entry {
        uint8 type; // +0x00
        uint8 _pad[3];
        int32 handle; // +0x04
    };
    Entry entries[75];
    uint8 count; // +0x258
};
VALIDATE_OFFSET(MissionCleanupView, count, 0x258);
extern MissionCleanupView ext_MissionCleanUp
    asm("_ZN11CTheScripts14MissionCleanUpE");

namespace {

int32& P(int32 i) { return ScriptParams[i]; }
float F(int32 i) {
    float f;
    std::memcpy(&f, &ScriptParams[i], 4);
    return f;
}

template <typename T>
T& Field(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& Field(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

// Position reference: matrix translation (+0x30) when m_pMat
// (+0x18) exists, else transform translation (+0x08). No null
// check, as in the original.
CVector& PosRef(void* entity) {
    void* mat = Field<void*>(entity, 0x18);
    return mat ? Field<CVector>(mat, 0x30)
               : Field<CVector>(entity, 0x08);
}

// Checked pool lookup exactly as inlined in the original:
// negative handle or generation mismatch -> nullptr (no bounds
// check on the index — quirk kept).
template <typename T>
T* PoolGet(PoolView* pool, int32 handle, int32 stride) {
    if (handle < 0)
        return nullptr;
    uint32 index = static_cast<uint32>(handle) >> 8;
    if (pool->flags[index] != (handle & 0xFF))
        return nullptr;
    return reinterpret_cast<T*>(pool->objects + index * stride);
}
// Unchecked pool lookup as inlined in the original: index only.
template <typename T>
T* PoolAt(PoolView* pool, int32 handle, int32 stride) {
    uint32 index = static_cast<uint32>(handle) >> 8;
    return reinterpret_cast<T*>(pool->objects +
                                static_cast<std::size_t>(index) *
                                    stride);
}
CPed* GetPed(int32 handle) {
    return PoolGet<CPed>(ext_pedPool, handle, 0x9C8);
}
CVehicle* GetVehicle(int32 handle) {
    return PoolGet<CVehicle>(ext_vehiclePool, handle, 0xC68);
}
CObject* GetObject(int32 handle) {
    return PoolGet<CObject>(ext_objectPool, handle, 0x220);
}
CPed* PedAt(int32 handle) {
    return PoolAt<CPed>(ext_pedPool, handle, 0x9C8);
}
CVehicle* VehicleAt(int32 handle) {
    return PoolAt<CVehicle>(ext_vehiclePool, handle, 0xC68);
}
// Handle for a pool element: generation byte | index << 8.
int32 PoolHandle(PoolView* pool, const void* element, int32 stride) {
    int32 index = static_cast<int32>(
        (static_cast<const uint8*>(element) - pool->objects) / stride);
    return pool->flags[index] | (index << 8);
}
// Ground-Z fixup shared by the coordinate cases: only when
// z <= -100.0f (NaN z is kept — fcmp/b.gt quirk).
float GroundZ(float x, float y, float z) {
    if (z > -100.0f)
        return z;
    return CWorld::FindGroundZForCoord(x, y);
}
// Ped sub-entity at +0x708 when the +0x585 bit0 flag is set
// and the pointer is non-null, else the ped itself.
void* PedSubEntity(void* ped) {
    if (Field<uint8>(ped, 0x585) & 1) {
        void* sub = Field<void*>(ped, 0x708);
        if (sub)
            return sub;
    }
    return ped;
}
// Sub-entity pointer or nullptr (217/219 shape: no fallback).
void* PedSubOrNull(void* ped) {
    if (Field<uint8>(ped, 0x585) & 1)
        return Field<void*>(ped, 0x708);
    return nullptr;
}
// Set position and zero rotation (154/263 shape): matrix path
// saves the position, SetRotate(0,0,0), then adds the saved
// position back onto the matrix translation; transform path
// stores the position and zeroes the heading float at +0x14.
void SetPosRotateZero(void* entity, const CVector& pos) {
    void* mat = Field<void*>(entity, 0x18);
    if (mat) {
        Field<CVector>(mat, 0x30) = pos;
        CVector saved = Field<CVector>(mat, 0x30);
        reinterpret_cast<CMatrix*>(mat)->SetRotate(0.0f, 0.0f, 0.0f);
        CVector& trans = Field<CVector>(mat, 0x30);
        trans.x = saved.x + trans.x;
        trans.y = saved.y + trans.y;
        trans.z = saved.z + trans.z;
    } else {
        Field<CVector>(entity, 0x08) = pos;
        Field<float>(entity, 0x14) = 0.0f;
    }
}
// RwMatrix sync (263): when m_pRwObject (+0x20) exists, push
// the matrix (or the simple transform at +0x08) into its
// RwMatrix at +0x28.
void SyncRwMatrix(void* entity) {
    void* rwObject = Field<void*>(entity, 0x20);
    if (!rwObject)
        return;
    auto* rwMatrix = reinterpret_cast<RwMatrixTag*>(
        static_cast<uint8*>(Field<void*>(rwObject, 0x08)) + 0x20);
    void* mat = Field<void*>(entity, 0x18);
    if (mat)
        reinterpret_cast<CMatrix*>(mat)->UpdateRwMatrix(rwMatrix);
    else
        reinterpret_cast<CSimpleTransform*>(
            static_cast<uint8*>(entity) + 0x08)
            ->UpdateRwMatrix(rwMatrix);
}
// Virtual call through vtable slot 1 (166/264 delete shape).
void CallVSlot1(void* entity) {
    using Fn = void (*)(void*);
    Fn fn = Field<Fn>(Field<void*>(entity, 0), 0x08);
    fn(entity);
}
// Inlined mission-cleanup add (154/263/297 shape): first
// empty entry wins; silently does nothing when full.
void CleanupAdd(int32 handle, uint8 type) {
    for (auto& entry : ext_MissionCleanUp.entries) {
        if (entry.type == 0) {
            entry.handle = handle;
            entry.type = type;
            ext_MissionCleanUp.count++;
            return;
        }
    }
}
// Inlined mission-cleanup remove (155/166/217/264 shape):
// every matching entry is cleared; a still-valid entity with
// flag bit 18 set has it cleared and is re-added to the
// moving list when bit 2 is clear.
void CleanupRemove(PoolView* pool, int32 stride, int32 handle,
                   uint8 type) {
    for (auto& entry : ext_MissionCleanUp.entries) {
        if (entry.type != type || entry.handle != handle)
            continue;
        void* entity = PoolGet<void>(pool, handle, stride);
        if (entity) {
            uint64& flags = Field<uint64>(entity, 0x28);
            if (flags & 0x40000) {
                flags &= ~static_cast<uint64>(0x40000);
                if (!(flags & 0x4))
                    reinterpret_cast<CPhysical*>(entity)
                        ->AddToMovingList();
            }
        }
        entry.handle = 0;
        entry.type = 0;
        ext_MissionCleanUp.count--;
    }
}
// Unlink a script from a list head (78/79/215 shape).
void UnlinkScript(CRunningScript* script,
                  CRunningScript** head) {
    if (script->pPrevious)
        script->pPrevious->pNext = script->pNext;
    else
        *head = script->pNext;
    if (script->pNext)
        script->pNext->pPrevious = script->pPrevious;
}
// Insert a script at a list head (78/79/215 shape).
void LinkScriptHead(CRunningScript* script,
                    CRunningScript** head) {
    script->pNext = *head;
    script->pPrevious = nullptr;
    if (*head)
        (*head)->pPrevious = script;
    *head = script;
}
// Start the idle-list head script at ScriptSpace + offset
// (79/215 shape; no null check on the idle head — quirk
// kept). Field writes exactly as in the original, including
// the memset ranges and the AndOrState word 0x01000000
// (AndOrState=0, NotForLatestExpression=0,
// DeatharrestCheckEnabled=1).
CRunningScript* StartIdleScript(int32 offset) {
    CRunningScript* script = CTheScripts::pIdleScripts;
    UnlinkScript(script, &CTheScripts::pIdleScripts);
    uint8* pc = CTheScripts::ScriptSpace + offset;
    std::strcpy(script->ScriptName, "noname");
    script->ScriptName[6] = '\0';
    script->ActivateTime = 0;
    std::memset(&script->BaseAddressOfThisScript, 0, 0x52);
    std::memset(script->Locals, 0, 0xA8);
    Field<uint32>(script, 0x114) = 0;
    script->bIsThisAMiniGameScript = 0;
    script->ScriptBrainType = -1;
    script->DoneDeatharrest = 0;
    script->EndOfScriptedCutscenePC = 0;
    script->ThisMustBeTheOnlyMissionRunning = 0;
    script->PCPointer = pc;
    Field<uint32>(script, 0x120) = 0x01000000;
    LinkScriptHead(script, &CTheScripts::pActiveScripts);
    script->bActive = 1;
    return script;
}
// Create a ped by type/model (154/297 shape): ped type 6 is
// a cop whose special models 280..287 are remapped; types
// 18/19 are emergency peds, the rest civilian. Allocation
// sizes 0x9C8 (cop) / 0x988 (others) via CPed::operator new.
CPed* CreatePedByType(int32 pedType, int32 model) {
    if (pedType == 6) {
        switch (model) {
        case 280:
        case 281:
        case 282:
        case 284:
            model = 0;
            break;
        case 283:
            model = 7;
            break;
        case 285:
            model = 2;
            break;
        case 286:
            model = 4;
            break;
        case 287:
            model = 5;
            break;
        default:
            break;
        }
        void* mem = CPed::operator new(0x9C8);
        return new (mem) CCopPed(static_cast<eCopType>(model));
    }
    void* mem = CPed::operator new(0x988);
    if ((pedType | 1) == 19)
        return new (mem) CEmergencyPed(
            static_cast<uint32>(pedType),
            static_cast<uint32>(model));
    return new (mem) CCivilianPed(static_cast<ePedType>(pedType),
                                  static_cast<uint32>(model));
}
// Vehicle flag bit 4 follows flag bit 41 inverted
// (167/168/175 shape).
void VehicleFlagBit4(void* vehicle) {
    uint64& flags = Field<uint64>(vehicle, 0x568);
    if (flags & (static_cast<uint64>(1) << 41))
        flags &= ~static_cast<uint64>(0x10);
    else
        flags |= 0x10;
}
// Byte at +0x500: incremented when > 1, else set to 1
// (167/168 shape, csinc).
void BumpByte500(void* vehicle) {
    uint8& b = Field<uint8>(vehicle, 0x500);
    b = b > 1 ? static_cast<uint8>(b + 1) : 1;
}
// Help text "~z~..." is suppressed when the mobile setting
// int at +0x3D0 is 0 (187/188 shape).
bool IsHelpTextSuppressed(const uint16* text) {
    return text && text[0] == '~' && text[1] == 'z' &&
           text[2] == '~' &&
           Field<int32>(MobileSettings::settings, 0x3D0) == 0;
}
// Mission-replay arming shared by 186/187: only for scripts
// not named "desert5", and only when replay is off but the
// setting allows it.
void ArmMissionReplay(CRunningScript* script) {
    if (std::strcmp(script->ScriptName, "desert5") == 0)
        return;
    if (ext_AllowMissionReplay == 0 &&
        ext_missionReplaySetting != 0)
        ext_AllowMissionReplay = 2;
}

} // namespace

// 0x3F44C8, script.cpp:4864. Opcodes 0..99; 0 is a no-op,
// 61..65/71..76/84..87 and out-of-range ids return 0xFF.
int8 CRunningScript::ProcessCommands0To99(int32 commandId) {
    switch (commandId) {
    case 0: // no-op
        return 0;
    case 1: { // wait
        CollectParameters(1);
        if (P(0) == 1234)
            return 0;
        ActivateTime = CTimer::m_snTimeInMilliseconds +
                       static_cast<uint32>(P(0));
        return 1;
    }
    case 2: // goto
        CollectParameters(1);
        goto gotoTail;
    case 3: // shake camera: strength = P(0) * 0.001f
        CollectParameters(1);
        CamShakeNoPos(&ext_TheCamera,
                      static_cast<float>(P(0)) * 0.001f);
        return 0;
    case 4:
    case 5:
    case 6:
    case 7: { // var = parameter (int/float/var collapse)
        int32* var = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *var = P(0);
        return 0;
    }
    case 8:
    case 10: { // var += int parameter
        int32* var = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *var += P(0);
        return 0;
    }
    case 9:
    case 11: { // var += float parameter
        int32* var = GetPointerToScriptVariable(0);
        CollectParameters(1);
        float result = F(0) + Field<float>(var, 0);
        std::memcpy(var, &result, 4);
        return 0;
    }
    case 12:
    case 14: { // var -= int parameter
        int32* var = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *var -= P(0);
        return 0;
    }
    case 13:
    case 15: { // var -= float parameter
        int32* var = GetPointerToScriptVariable(0);
        CollectParameters(1);
        float result = Field<float>(var, 0) - F(0);
        std::memcpy(var, &result, 4);
        return 0;
    }
    case 16:
    case 18: { // var *= int parameter
        int32* var = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *var *= P(0);
        return 0;
    }
    case 17:
    case 19: { // var *= float parameter
        int32* var = GetPointerToScriptVariable(0);
        CollectParameters(1);
        float result = F(0) * Field<float>(var, 0);
        std::memcpy(var, &result, 4);
        return 0;
    }
    case 20:
    case 22: { // var /= int parameter (sdiv, no zero guard)
        int32* var = GetPointerToScriptVariable(0);
        CollectParameters(1);
        *var /= P(0);
        return 0;
    }
    case 21:
    case 23: { // var /= float parameter
        int32* var = GetPointerToScriptVariable(0);
        CollectParameters(1);
        float result = Field<float>(var, 0) / F(0);
        std::memcpy(var, &result, 4);
        return 0;
    }
    case 24:
    case 25: { // var > int parameter
        int32* var = GetPointerToScriptVariable(0);
        CollectParameters(1);
        UpdateCompareFlag(*var > P(0) ? 1 : 0);
        return 0;
    }
    case 26:
    case 27: { // int parameter > var (collect first)
        CollectParameters(1);
        int32* var = GetPointerToScriptVariable(0);
        UpdateCompareFlag(P(0) > *var ? 1 : 0);
        return 0;
    }
    case 28:
    case 29:
    case 30:
    case 31: { // var > var
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*var > *var2 ? 1 : 0);
        return 0;
    }
    case 32:
    case 33: { // var > float parameter
        int32* var = GetPointerToScriptVariable(0);
        CollectParameters(1);
        UpdateCompareFlag(Field<float>(var, 0) > F(0) ? 1 : 0);
        return 0;
    }
    case 34:
    case 35: { // float parameter > var (collect first)
        CollectParameters(1);
        int32* var = GetPointerToScriptVariable(0);
        UpdateCompareFlag(F(0) > Field<float>(var, 0) ? 1 : 0);
        return 0;
    }
    case 36:
    case 37:
    case 38:
    case 39: { // var > var (float)
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        UpdateCompareFlag(Field<float>(var, 0) >
                                  Field<float>(var2, 0)
                              ? 1
                              : 0);
        return 0;
    }
    case 40:
    case 41: { // var >= int parameter
        int32* var = GetPointerToScriptVariable(0);
        CollectParameters(1);
        UpdateCompareFlag(*var >= P(0) ? 1 : 0);
        return 0;
    }
    case 42:
    case 43: { // int parameter >= var (collect first)
        CollectParameters(1);
        int32* var = GetPointerToScriptVariable(0);
        UpdateCompareFlag(P(0) >= *var ? 1 : 0);
        return 0;
    }
    case 44:
    case 45:
    case 46:
    case 47: { // var >= var
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*var >= *var2 ? 1 : 0);
        return 0;
    }
    case 48:
    case 49: { // var >= float parameter
        int32* var = GetPointerToScriptVariable(0);
        CollectParameters(1);
        UpdateCompareFlag(Field<float>(var, 0) >= F(0) ? 1 : 0);
        return 0;
    }
    case 50:
    case 51: { // float parameter >= var (collect first)
        CollectParameters(1);
        int32* var = GetPointerToScriptVariable(0);
        UpdateCompareFlag(F(0) >= Field<float>(var, 0) ? 1 : 0);
        return 0;
    }
    case 52:
    case 53:
    case 54:
    case 55: { // var >= var (float)
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        UpdateCompareFlag(Field<float>(var, 0) >=
                                  Field<float>(var2, 0)
                              ? 1
                              : 0);
        return 0;
    }
    case 56:
    case 57: { // var == int parameter
        int32* var = GetPointerToScriptVariable(0);
        CollectParameters(1);
        UpdateCompareFlag(*var == P(0) ? 1 : 0);
        return 0;
    }
    case 58:
    case 59:
    case 60: { // var == var
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        UpdateCompareFlag(*var == *var2 ? 1 : 0);
        return 0;
    }
    case 66:
    case 67: { // var == float parameter
        int32* var = GetPointerToScriptVariable(0);
        CollectParameters(1);
        UpdateCompareFlag(Field<float>(var, 0) == F(0) ? 1 : 0);
        return 0;
    }
    case 68:
    case 69:
    case 70: { // var == var (float)
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        UpdateCompareFlag(Field<float>(var, 0) ==
                                  Field<float>(var2, 0)
                              ? 1
                              : 0);
        return 0;
    }
    case 77: // goto if compare flag clear
        CollectParameters(1);
        if (CmpFlag)
            return 0;
        goto gotoTail;
    case 78: { // end script
        if (ThisMustBeTheOnlyMissionRunning)
            CTheScripts::bAlreadyRunningAMissionScript = 0;
        UnlinkScript(this, &CTheScripts::pActiveScripts);
        LinkScriptHead(this, &CTheScripts::pIdleScripts);
        ShutdownThisScript();
        if (!ThisMustBeTheOnlyMissionRunning)
            return 1;
        if (std::strcmp(ScriptName, "catalin") == 0)
            return 1;
        void* player = CWorld::Players +
                       CWorld::PlayerInFocus * 0x1D8;
        void* ped = Field<void*>(player, 0);
        if (Field<int32>(ped, 0x54C) != 0x37 &&
            Field<uint8>(player, 0x118) == 0 && !DoneDeatharrest &&
            ext_AllowMissionReplay == 0 &&
            ext_missionReplaySetting != 0)
            SaveGameForPause(static_cast<eSaveTypes>(2), nullptr);
        if (ext_DoMissionCleanup) {
            ext_DoMissionCleanup = 0;
            reinterpret_cast<CMissionCleanup*>(
                &ext_MissionCleanUp)
                ->Process();
        }
        ext_IsOddJob = 0;
        return 1;
    }
    case 79: { // start thread
        CollectParameters(1);
        CRunningScript* script = StartIdleScript(P(0));
        ReadParametersForNewlyStartedScript(script);
        return 0;
    }
    case 80: // gosub
        CollectParameters(1);
        PCStack[StackDepth++] = PCPointer;
        goto gotoTail;
    case 81: // return from gosub
        PCPointer = PCStack[--StackDepth];
        return 0;
    case 82: // collect and discard 6 parameters
        CollectParameters(6);
        return 0;
    case 83: { // create player
        CollectParameters(4);
        int32 playerIndex = P(0);
        if (Field<uint8>(CStreaming::ms_aInfoForModel, 0x10) != 1) {
            CStreaming::RequestSpecialModel(0, "player", 26);
            CStreaming::LoadAllRequestedModels(true);
        }
        CPlayerPed::SetupPlayerPed(playerIndex);
        void* player = CWorld::Players + playerIndex * 0x1D8;
        CPed* ped = Field<CPed*>(player, 0);
        ped->SetCharCreatedBy(2);
        CPlayerPed::DeactivatePlayerPed(playerIndex);
        float z = GroundZ(F(1), F(2), F(3)) +
                  reinterpret_cast<CEntity*>(ped)
                      ->GetDistanceFromCentreOfMassToBaseOfModel();
        PosRef(ped) = CVector(F(1), F(2), z);
        CTheScripts::ClearSpaceForMissionEntity(
            CVector(F(1), F(2), z),
            reinterpret_cast<CEntity*>(ped));
        CPlayerPed::ReactivatePlayerPed(playerIndex);
        P(0) = playerIndex;
        StoreParameters(1);
        void* taskManager = Field<void*>(ped, 0x538);
        void* mem = CTask::operator new(0x48);
        CTask* task = new (mem) CTaskSimplePlayerOnFoot();
        reinterpret_cast<CTaskManager*>(
            static_cast<uint8*>(taskManager) + 8)
            ->SetTask(task, 4, false);
        return 0;
    }
    case 88:
    case 90:
    case 92:
    case 94: { // var += var (int)
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        *var += *var2;
        return 0;
    }
    case 89:
    case 91:
    case 93:
    case 95: { // var += var (float)
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        float result = Field<float>(var2, 0) +
                       Field<float>(var, 0);
        std::memcpy(var, &result, 4);
        return 0;
    }
    case 96:
    case 98: { // var -= var (int)
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        *var -= *var2;
        return 0;
    }
    case 97:
    case 99: { // var -= var (float)
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        float result = Field<float>(var, 0) -
                       Field<float>(var2, 0);
        std::memcpy(var, &result, 4);
        return 0;
    }
    default:
        return static_cast<int8>(0xFF);
    }
gotoTail:
    // Negative offset is relative to this script's base,
    // positive into the shared script space.
    PCPointer = P(0) < 0 ? BaseAddressOfThisScript - P(0)
                         : CTheScripts::ScriptSpace + P(0);
    return 0;
}

// 0x3F4E8C, script.cpp:6186. Opcodes 100..196 (197..199 out
// of range); 195/196 are no-ops, unimplemented ones and
// out-of-range ids return 0xFF.
int8 CRunningScript::ProcessCommands100To199(int32 commandId) {
    switch (commandId) {
    case 100:
    case 102: { // var -= var (int)
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        *var -= *var2;
        return 0;
    }
    case 101:
    case 103: { // var -= var (float)
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        float result = Field<float>(var, 0) -
                       Field<float>(var2, 0);
        std::memcpy(var, &result, 4);
        return 0;
    }
    case 104:
    case 106:
    case 108:
    case 110: { // var *= var (int)
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        *var *= *var2;
        return 0;
    }
    case 105:
    case 107:
    case 109:
    case 111: { // var *= var (float)
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        float result = Field<float>(var2, 0) *
                       Field<float>(var, 0);
        std::memcpy(var, &result, 4);
        return 0;
    }
    case 112:
    case 116:
    case 118: { // var /= var (sdiv, no zero guard)
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        *var /= *var2;
        return 0;
    }
    case 113:
    case 115:
    case 117:
    case 119: { // var /= var (float)
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        float result = Field<float>(var, 0) /
                       Field<float>(var2, 0);
        std::memcpy(var, &result, 4);
        return 0;
    }
    case 114: { // var /= var, guarded against zero divisor
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        if (*var2 != 0)
            *var /= *var2;
        return 0;
    }
    case 120:
    case 121: { // var += float parameter * time step
        int32* var = GetPointerToScriptVariable(0);
        CollectParameters(1);
        float result = F(0) * CTimer::ms_fTimeStep +
                       Field<float>(var, 0);
        std::memcpy(var, &result, 4);
        return 0;
    }
    case 122:
    case 123:
    case 124:
    case 125: { // var += var * time step (float)
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        float result = Field<float>(var2, 0) *
                           CTimer::ms_fTimeStep +
                       Field<float>(var, 0);
        std::memcpy(var, &result, 4);
        return 0;
    }
    case 126:
    case 127: { // var -= float parameter * time step
        int32* var = GetPointerToScriptVariable(0);
        CollectParameters(1);
        float result = Field<float>(var, 0) -
                       F(0) * CTimer::ms_fTimeStep;
        std::memcpy(var, &result, 4);
        return 0;
    }
    case 128:
    case 129:
    case 130:
    case 131: { // var -= var * time step (float)
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        float result = Field<float>(var, 0) -
                       Field<float>(var2, 0) *
                           CTimer::ms_fTimeStep;
        std::memcpy(var, &result, 4);
        return 0;
    }
    case 132:
    case 133:
    case 134:
    case 135:
    case 136:
    case 137:
    case 138:
    case 139: { // var = var
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        *var = *var2;
        return 0;
    }
    case 140:
    case 142:
    case 144:
    case 146: { // var = (int) var (float)
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        *var = static_cast<int32>(Field<float>(var2, 0));
        return 0;
    }
    case 141:
    case 143:
    case 145:
    case 147: { // var = (float) var (int)
        int32* var = GetPointerToScriptVariable(0);
        int32* var2 = GetPointerToScriptVariable(0);
        float result = static_cast<float>(*var2);
        std::memcpy(var, &result, 4);
        return 0;
    }
    case 148:
    case 149: { // var = abs(var) (int; INT_MIN kept)
        int32* var = GetPointerToScriptVariable(0);
        if (*var < 0)
            *var = -*var;
        return 0;
    }
    case 150:
    case 151: { // var = fabs(var)
        int32* var = GetPointerToScriptVariable(0);
        float result = Field<float>(var, 0);
        if (result < 0.0f)
            result = -result;
        // fabs also clears the sign of -0.0/NaN.
        uint32 bits;
        std::memcpy(&bits, &result, 4);
        bits &= 0x7FFFFFFF;
        std::memcpy(var, &bits, 4);
        return 0;
    }
    case 152: { // var = rand() * 2^-16 (4 rand calls, last used)
        int32* var = GetPointerToScriptVariable(0);
        std::rand();
        std::rand();
        std::rand();
        float result = static_cast<float>(std::rand()) *
                       1.52587890625e-05f;
        std::memcpy(var, &result, 4);
        return 0;
    }
    case 153: { // var = rand()
        int32* var = GetPointerToScriptVariable(0);
        *var = std::rand();
        return 0;
    }
    case 154: { // create char
        CollectParameters(5);
        CPed* ped = CreatePedByType(P(0), P(1));
        void* taskManager = Field<void*>(ped, 0x538);
        void* mem = CTask::operator new(0x28);
        CTask* task = new (mem) CTaskSimpleStandStill(
            999999, true, false, 8.0f);
        reinterpret_cast<CTaskManager*>(
            static_cast<uint8*>(taskManager) + 8)
            ->SetTask(task, 4, false);
        ped->SetCharCreatedBy(2);
        Field<uint64>(ped, 0x584) &=
            ~static_cast<uint64>(0x80000000);
        float z = GroundZ(F(2), F(3), F(4)) + 1.0f;
        CVector pos(F(2), F(3), z);
        SetPosRotateZero(ped, pos);
        CTheScripts::ClearSpaceForMissionEntity(
            pos, reinterpret_cast<CEntity*>(ped));
        if (IsThisAMissionScript)
            Field<uint64>(ped, 0x28) |= 0x40000;
        CWorld::Add(reinterpret_cast<CEntity*>(ped));
        CPopulation::ms_nTotalMissionPeds++;
        P(0) = PoolHandle(ext_pedPool, ped, 0x9C8);
        StoreParameters(1);
        if (IsThisAMissionScript)
            CleanupAdd(P(0), 2);
        return 0;
    }
    case 155: { // delete char
        CollectParameters(1);
        CTheScripts::RemoveThisPed(GetPed(P(0)));
        if (IsThisAMissionScript)
            CleanupRemove(ext_pedPool, 0x9C8, P(0), 2);
        return 0;
    }
    case 160: { // get char coordinates (unchecked)
        CollectParameters(1);
        CPed* ped = PedAt(P(0));
        CVector pos = PosRef(PedSubEntity(ped));
        std::memcpy(&P(0), &pos, 12);
        StoreParameters(3);
        return 0;
    }
    case 161: // set char coordinates
        CollectParameters(4);
        SetCharCoordinates(GetPed(P(0)), F(1), F(2), F(3), true,
                           true);
        return 0;
    case 163: { // char in area (2D) + optional highlight
        CollectParameters(6);
        CPed* ped = PedAt(P(0));
        bool inside = reinterpret_cast<CPlaceable*>(
                          PedSubEntity(ped))
                          ->IsWithinArea(F(1), F(2), F(3), F(4));
        UpdateCompareFlag(inside ? 1 : 0);
        if (P(5) != 0)
            CTheScripts::HighlightImportantArea(
                reinterpret_cast<uintptr_t>(PCPointer) +
                    static_cast<uint32>(
                        reinterpret_cast<uintptr_t>(this)),
                F(1), F(2), F(3), F(4), -100.0f);
        return 0;
    }
    case 164: { // char in area (3D) + optional highlight
        CollectParameters(8);
        CPed* ped = PedAt(P(0));
        bool inside = reinterpret_cast<CPlaceable*>(
                          PedSubEntity(ped))
                          ->IsWithinArea(F(1), F(2), F(3), F(4),
                                         F(5), F(6));
        UpdateCompareFlag(inside ? 1 : 0);
        if (P(7) != 0)
            CTheScripts::HighlightImportantArea(
                reinterpret_cast<uintptr_t>(PCPointer) +
                    static_cast<uint32>(
                        reinterpret_cast<uintptr_t>(this)),
                F(1), F(2), F(4), F(5), (F(3) + F(6)) * 0.5f);
        return 0;
    }
    case 165: { // create car
        CollectParameters(4);
        if (ext_SaveGameStateType == 5 &&
            Field<uint8>(CStreaming::ms_aInfoForModel +
                             P(0) * 0x14,
                         0x10) != 1) {
            CStreaming::RequestModel(P(0), 8);
            CStreaming::LoadAllRequestedModels(false);
        }
        CVehicle* vehicle = CCarCtrl::CreateCarForScript(
            P(0), CVector(F(1), F(2), F(3)), IsThisAMissionScript);
        P(0) = PoolHandle(ext_vehiclePool, vehicle, 0xC68);
        StoreParameters(1);
        return 0;
    }
    case 166: { // delete car
        CollectParameters(1);
        CVehicle* vehicle = GetVehicle(P(0));
        if (vehicle) {
            CWorld::Remove(
                reinterpret_cast<CEntity*>(vehicle));
            CWorld::RemoveReferencesToDeletedObject(
                reinterpret_cast<CEntity*>(vehicle));
            CallVSlot1(vehicle);
        }
        if (IsThisAMissionScript)
            CleanupRemove(ext_vehiclePool, 0xC68, P(0), 1);
        return 0;
    }
    case 167: { // car goto coordinates
        CollectParameters(4);
        CVehicle* vehicle = GetVehicle(P(0));
        float z = GroundZ(F(1), F(2), F(3)) +
                  reinterpret_cast<CEntity*>(vehicle)
                      ->GetDistanceFromCentreOfMassToBaseOfModel();
        bool joined =
            CCarCtrl::JoinCarWithRoadSystemGotoCoors(
                vehicle, CVector(F(1), F(2), z), false, false);
        uint8& byte4EA = Field<uint8>(vehicle, 0x4EA);
        if (static_cast<uint8>(byte4EA - 57) >= 2)
            byte4EA = joined ? 9 : 8;
        uint8& byte5A = Field<uint8>(vehicle, 0x5A);
        byte5A = static_cast<uint8>(0x18 | (byte5A & 7));
        VehicleFlagBit4(vehicle);
        BumpByte500(vehicle);
        Field<uint32>(vehicle, 0x4DC) =
            CTimer::m_snTimeInMilliseconds;
        return 0;
    }
    case 168: { // car join road system (wander)
        CollectParameters(1);
        CVehicle* vehicle = GetVehicle(P(0));
        CCarCtrl::JoinCarWithRoadSystem(vehicle);
        uint8& byte4EA = Field<uint8>(vehicle, 0x4EA);
        if (static_cast<uint8>(byte4EA - 57) >= 2)
            byte4EA = 1;
        VehicleFlagBit4(vehicle);
        BumpByte500(vehicle);
        Field<uint32>(vehicle, 0x4DC) =
            CTimer::m_snTimeInMilliseconds;
        return 0;
    }
    case 169: { // clear vehicle byte +0x4EA unless 57/58
        CollectParameters(1);
        CVehicle* vehicle = VehicleAt(P(0));
        uint8& byte4EA = Field<uint8>(vehicle, 0x4EA);
        if (static_cast<uint8>(byte4EA - 57) >= 2)
            byte4EA = 0;
        return 0;
    }
    case 170: { // get car coordinates
        CollectParameters(1);
        CVehicle* vehicle = GetVehicle(P(0));
        CVector pos = PosRef(vehicle);
        std::memcpy(&P(0), &pos, 12);
        StoreParameters(3);
        return 0;
    }
    case 171: // set car coordinates
        CollectParameters(4);
        CCarCtrl::SetCoordsOfScriptCar(GetVehicle(P(0)), F(1),
                                       F(2), F(3), 0, 1);
        return 0;
    case 173: { // set car speed byte +0x500 (unchecked)
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        int32 speed = static_cast<int32>(F(1));
        Field<uint8>(vehicle, 0x500) =
            static_cast<uint8>(speed);
        void* info = Field<void*>(vehicle, 0x4A8);
        float limit = Field<float>(info, 0x88) * 60.0f;
        float capped = limit < static_cast<float>(
                                   static_cast<uint32>(speed))
                           ? limit
                           : static_cast<float>(
                                 static_cast<uint32>(speed));
        // fminnm: NaN operand yields the other operand.
        if (limit != limit)
            capped = static_cast<float>(
                static_cast<uint32>(speed));
        Field<uint8>(vehicle, 0x500) =
            static_cast<uint8>(static_cast<int32>(capped));
        return 0;
    }
    case 174: { // vehicle byte +0x4E9 = parameter (unchecked)
        CollectParameters(2);
        Field<uint8>(VehicleAt(P(0)), 0x4E9) =
            static_cast<uint8>(P(1));
        return 0;
    }
    case 175: { // vehicle byte +0x4EA = parameter unless 57/58
        CollectParameters(2);
        CVehicle* vehicle = VehicleAt(P(0));
        uint8& byte4EA = Field<uint8>(vehicle, 0x4EA);
        if (static_cast<uint8>(byte4EA - 57) >= 2)
            byte4EA = static_cast<uint8>(P(1));
        Field<uint32>(vehicle, 0x4DC) =
            CTimer::m_snTimeInMilliseconds;
        VehicleFlagBit4(vehicle);
        return 0;
    }
    case 176: { // car in area (2D) + optional highlight
        CollectParameters(6);
        bool inside = reinterpret_cast<CPlaceable*>(
                          GetVehicle(P(0)))
                          ->IsWithinArea(F(1), F(2), F(3), F(4));
        UpdateCompareFlag(inside ? 1 : 0);
        if (P(5) != 0)
            CTheScripts::HighlightImportantArea(
                reinterpret_cast<uintptr_t>(PCPointer) +
                    static_cast<uint32>(
                        reinterpret_cast<uintptr_t>(this)),
                F(1), F(2), F(3), F(4), -100.0f);
        return 0;
    }
    case 177: { // car in area (3D) + optional highlight
        CollectParameters(8);
        bool inside = reinterpret_cast<CPlaceable*>(
                          GetVehicle(P(0)))
                          ->IsWithinArea(F(1), F(2), F(3), F(4),
                                         F(5), F(6));
        UpdateCompareFlag(inside ? 1 : 0);
        if (P(7) != 0)
            CTheScripts::HighlightImportantArea(
                reinterpret_cast<uintptr_t>(PCPointer) +
                    static_cast<uint32>(
                        reinterpret_cast<uintptr_t>(this)),
                F(1), F(2), F(4), F(5), (F(3) + F(6)) * 0.5f);
        return 0;
    }
    case 186: { // print big message
        char label[16];
        ReadTextLabelFromScript(label, 8);
        uint16* text = ext_TheText.Get(label);
        if (std::strcmp(label, "M_FAIL") == 0)
            ArmMissionReplay(this);
        else if (std::strcmp(ScriptName, "mtbiker") == 0 &&
                 std::strcmp(label, "RACES_8") == 0)
            ext_AllowMissionReplay = 2;
        CollectParameters(2);
        CMessages::AddBigMessage(
            text, static_cast<uint32>(P(0)),
            static_cast<uint16>(P(1) - 1));
        return 0;
    }
    case 187: { // print message
        char label[16];
        ReadTextLabelFromScript(label, 8);
        uint16* text = ext_TheText.Get(label);
        CollectParameters(2);
        if (std::strcmp(label, "DES9_42") == 0)
            ArmMissionReplay(this);
        if (std::strcmp(label, "WUZ1_DA") == 0 ||
            std::strcmp(label, "GAR2_10") == 0)
            Field<uint8>(CPad::GetPad(0), 0x124) = 1;
        if (!IsHelpTextSuppressed(text))
            CMessages::AddMessage(
                label, text, static_cast<uint32>(P(0)),
                static_cast<uint16>(P(1)),
                CTheScripts::bAddNextMessageToPreviousBriefs != 0);
        CTheScripts::bAddNextMessageToPreviousBriefs = 1;
        return 0;
    }
    case 188: { // print message jump queue
        char label[16];
        ReadTextLabelFromScript(label, 8);
        uint16* text = ext_TheText.Get(label);
        CollectParameters(2);
        if (!IsHelpTextSuppressed(text))
            CMessages::AddMessageJumpQ(
                label, text, static_cast<uint32>(P(0)),
                static_cast<uint16>(P(1)),
                CTheScripts::bAddNextMessageToPreviousBriefs != 0);
        CTheScripts::bAddNextMessageToPreviousBriefs = 1;
        return 0;
    }
    case 190: // clear messages
        CMessages::ClearMessages(0);
        return 0;
    case 191: // get game clock
        P(0) = CClock::ms_nGameClockHours;
        P(1) = CClock::ms_nGameClockMinutes;
        StoreParameters(2);
        return 0;
    case 192: // set game clock
        CollectParameters(2);
        CClock::SetGameClock(static_cast<uint8>(P(0)),
                             static_cast<uint8>(P(1)), 0);
        return 0;
    case 193: // game clock minutes until
        CollectParameters(2);
        P(0) = CClock::GetGameClockMinutesUntil(
            static_cast<uint8>(P(0)), static_cast<uint8>(P(1)));
        StoreParameters(1);
        return 0;
    case 194: { // is sphere visible
        CollectParameters(4);
        float z = GroundZ(F(0), F(1), F(2));
        bool visible = ext_TheCamera.IsSphereVisible(
            CVector(F(0), F(1), z), F(3));
        UpdateCompareFlag(visible ? 1 : 0);
        return 0;
    }
    case 195:
    case 196: // no-ops
        return 0;
    default:
        return static_cast<int8>(0xFF);
    }
}

// 0x3F62F8, script.cpp:7821. Opcodes 214..297 (200..213 and
// 298/299 out of range); 268 is a no-op, unimplemented ones
// and out-of-range ids return 0xFF.
int8 CRunningScript::ProcessCommands200To299(int32 commandId) {
    switch (commandId) {
    case 214: { // and/or state
        CollectParameters(1);
        AndOrState = static_cast<uint16>(P(0));
        uint32 state = static_cast<uint16>(P(0));
        if (state == 0) {
            CmpFlag = 0;
        } else if (state <= 8) {
            CmpFlag = 1;
            AndOrState = static_cast<uint16>(P(0) + 1);
        } else if (static_cast<uint16>(P(0) - 21) <= 7) {
            CmpFlag = 0;
            AndOrState = static_cast<uint16>(P(0) + 1);
        }
        return 0;
    }
    case 215: // start new script (no parameter read-back)
        CollectParameters(1);
        StartIdleScript(P(0));
        return 0;
    case 216: // mission cleanup, mission scripts only
        if (IsThisAMissionScript)
            reinterpret_cast<CMissionCleanup*>(
                &ext_MissionCleanUp)
                ->Process();
        return 0;
    case 217: { // store car (ped's vehicle sub-entity)
        CollectParameters(1);
        CPed* ped = PedAt(P(0));
        void* vehicle = PedSubOrNull(ped);
        int32 handle = PoolHandle(ext_vehiclePool, vehicle, 0xC68);
        if (handle != CTheScripts::StoreVehicleIndex) {
            if (!IsThisAMissionScript) {
                handle = CTheScripts::StoreVehicleIndex;
            } else {
                CVehicle* old = GetVehicle(
                    CTheScripts::StoreVehicleIndex);
                if (old) {
                    CCarCtrl::RemoveFromInterestingVehicleList(
                        old);
                    if (Field<uint8>(old, 0x610) == 2 &&
                        CTheScripts::StoreVehicleWasRandom) {
                        old->SetVehicleCreatedBy(1, false);
                        Field<uint64>(old, 0x568) &=
                            ~static_cast<uint64>(0x8);
                        CleanupRemove(
                            ext_vehiclePool, 0xC68,
                            CTheScripts::StoreVehicleIndex, 1);
                    }
                }
                CTheScripts::StoreVehicleIndex = handle;
                uint8 createdBy = Field<uint8>(vehicle, 0x610);
                if (createdBy == 1 || createdBy == 3) {
                    reinterpret_cast<CVehicle*>(vehicle)
                        ->SetVehicleCreatedBy(2, false);
                    CTheScripts::StoreVehicleWasRandom = 1;
                    CleanupAdd(
                        CTheScripts::StoreVehicleIndex, 1);
                } else if (createdBy == 2 || createdBy == 4) {
                    CTheScripts::StoreVehicleWasRandom = 0;
                }
            }
        }
        P(0) = handle;
        StoreParameters(1);
        return 0;
    }
    case 219: { // char in car: sub-entity == vehicle
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        CVehicle* vehicle = P(1) < 0 ? nullptr : GetVehicle(P(1));
        void* sub = PedSubOrNull(ped);
        UpdateCompareFlag(sub && sub == vehicle ? 1 : 0);
        return 0;
    }
    case 221: { // char model compare (sub-entity, unchecked)
        CollectParameters(2);
        CPed* ped = PedAt(P(0));
        void* sub = PedSubOrNull(ped);
        UpdateCompareFlag(sub && Field<int16>(sub, 0x32) == P(1)
                              ? 1
                              : 0);
        return 0;
    }
    case 223: { // char has vehicle sub-entity (unchecked)
        CollectParameters(1);
        CPed* ped = PedAt(P(0));
        UpdateCompareFlag(PedSubOrNull(ped) ? 1 : 0);
        return 0;
    }
    case 225: { // pad button pressed
        CollectParameters(2);
        int16 state = GetPadState(static_cast<uint16>(P(0)),
                                  static_cast<uint16>(P(1)));
        UpdateCompareFlag(
            state != 0 &&
                    Field<uint8>(CPad::GetPad(0), 0x113) == 0
                ? 1
                : 0);
        return 0;
    }
    case 226: // get pad state
        CollectParameters(2);
        P(0) = GetPadState(static_cast<uint16>(P(0)),
                           static_cast<uint16>(P(1)));
        StoreParameters(1);
        return 0;
    case 236:
    case 237:
    case 238:
    case 239:
    case 240:
    case 241:
    case 254:
    case 255:
    case 256:
    case 257:
    case 258:
    case 259: // locate char
        LocateCharCommand(commandId);
        return 0;
    case 242:
    case 243:
    case 244:
    case 260:
    case 261:
    case 262: // locate char char
        LocateCharCharCommand(commandId);
        return 0;
    case 263: { // create object
        CollectParameters(4);
        int32 model = P(0);
        if (model < 0)
            model = Field<int32>(CTheScripts::UsedObjectArray +
                                     (-model) * 0x1C,
                                 0x18);
        void* modelInfo = CModelInfo::ms_modelInfoPtrs[model];
        Field<uint8>(modelInfo, 0x26) = 0xFF;
        CObject* object = CObject::Create(model, false);
        Field<uint8>(object, 0x1A0) =
            bIsThisAStreamedScript
                ? 6
                : (ScriptBrainType == -1 ? 2 : 6);
        float z = GroundZ(F(1), F(2), F(3)) +
                  reinterpret_cast<CEntity*>(object)
                      ->GetDistanceFromCentreOfMassToBaseOfModel();
        CVector pos(F(1), F(2), z);
        SetPosRotateZero(object, pos);
        SyncRwMatrix(object);
        reinterpret_cast<CEntity*>(object)->UpdateRwFrame();
        using Fn = void* (*)(void*);
        Fn fn = Field<Fn>(Field<void*>(modelInfo, 0), 0x20);
        if (fn(modelInfo))
            reinterpret_cast<CEntity*>(object)
                ->SetupBigBuilding();
        CTheScripts::ClearSpaceForMissionEntity(
            pos, reinterpret_cast<CEntity*>(object));
        CWorld::Add(reinterpret_cast<CEntity*>(object));
        P(0) = PoolHandle(ext_objectPool, object, 0x220);
        StoreParameters(1);
        if (IsThisAMissionScript)
            CleanupAdd(P(0), 3);
        return 0;
    }
    case 264: { // delete object
        CollectParameters(1);
        CObject* object = GetObject(P(0));
        if (object) {
            CWorld::Remove(reinterpret_cast<CEntity*>(object));
            CWorld::RemoveReferencesToDeletedObject(
                reinterpret_cast<CEntity*>(object));
            CallVSlot1(object);
        }
        if (IsThisAMissionScript)
            CleanupRemove(ext_objectPool, 0x220, P(0), 3);
        return 0;
    }
    case 265: // add to player money field +0xF0
        CollectParameters(2);
        Field<int32>(CWorld::Players + P(0) * 0x1D8, 0xF0) +=
            P(1);
        return 0;
    case 266: // player money field > parameter
        CollectParameters(2);
        UpdateCompareFlag(
            Field<int32>(CWorld::Players + P(0) * 0x1D8, 0xF0) >
                    P(1)
                ? 1
                : 0);
        return 0;
    case 267: // get player money field
        CollectParameters(1);
        P(0) = Field<int32>(CWorld::Players + P(0) * 0x1D8,
                            0xF0);
        StoreParameters(1);
        return 0;
    case 268: // no-op
        return 0;
    case 269: // set player wanted level
        CollectParameters(2);
        Field<CPlayerPed*>(CWorld::Players + P(0) * 0x1D8, 0)
            ->SetWantedLevel(P(1));
        return 0;
    case 270: // set player wanted level, no drop
        CollectParameters(2);
        Field<CPlayerPed*>(CWorld::Players + P(0) * 0x1D8, 0)
            ->SetWantedLevelNoDrop(P(1));
        return 0;
    case 271: { // wanted level > parameter
        CollectParameters(2);
        CWanted* wanted = FindPlayerWanted(P(0));
        UpdateCompareFlag(Field<int32>(wanted, 0x2C) > P(1) ? 1
                                                            : 0);
        return 0;
    }
    case 272: // clear player wanted level
        CollectParameters(1);
        Field<CPlayerPed*>(CWorld::Players + P(0) * 0x1D8, 0)
            ->SetWantedLevel(0);
        return 0;
    case 273: // death/arrest check enabled = (parameter == 1)
        CollectParameters(1);
        DeatharrestCheckEnabled = P(0) == 1 ? 1 : 0;
        return 0;
    case 274: // done death/arrest flag
        UpdateCompareFlag(DoneDeatharrest ? 1 : 0);
        return 0;
    case 276: // grant ammo
        CollectParameters(3);
        GetPed(P(0))->GrantAmmo(
            static_cast<eWeaponType>(P(1)),
            static_cast<uint32>(P(2)));
        return 0;
    case 279: // player byte +0x118 == 1
        CollectParameters(1);
        UpdateCompareFlag(
            Field<uint8>(CWorld::Players + P(0) * 0x1D8, 0x118) ==
                    1
                ? 1
                : 0);
        return 0;
    case 280: { // ped state +0x54C in {0x36,0x37,0x38};
                // invalid handle sets the flag (quirk)
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        uint8 result = 1;
        if (ped) {
            int32 state = Field<int32>(ped, 0x54C);
            result = ((state & ~1) == 0x36 || state == 0x38)
                         ? 1
                         : 0;
        }
        UpdateCompareFlag(result);
        return 0;
    }
    case 281: { // vehicle byte +0x5A / flag bit 30;
                // invalid handle sets the flag (quirk)
        CollectParameters(1);
        CVehicle* vehicle = GetVehicle(P(0));
        uint8 result = 1;
        if (vehicle &&
            (Field<uint8>(vehicle, 0x5A) & 0xF8) != 0x28)
            result = static_cast<uint8>(
                (Field<uint32>(vehicle, 0x568) >> 30) & 1);
        UpdateCompareFlag(result);
        return 0;
    }
    case 290: { // player horn
        CollectParameters(1);
        void* ped = Field<void*>(CWorld::Players + P(0) * 0x1D8,
                                 0);
        if (Field<int32>(ped, 0x54C) != 0x32) {
            UpdateCompareFlag(0);
            return 0;
        }
        UpdateCompareFlag(CPad::GetPad(P(0))->GetHorn(true) ? 1
                                                            : 0);
        return 0;
    }
    case 297: { // create char in car (as driver)
        CollectParameters(3);
        CVehicle* vehicle = GetVehicle(P(0));
        CPed* ped = CreatePedByType(P(1), P(2));
        ped->SetCharCreatedBy(2);
        Field<uint64>(ped, 0x584) &=
            ~static_cast<uint64>(0x80000000);
        {
            CTaskSimpleCarSetPedInAsDriver task(vehicle, nullptr);
            Field<uint8>(&task, 0x30) = 1;
            task.ProcessPed(ped);
        }
        CWorld::Add(reinterpret_cast<CEntity*>(ped));
        CPopulation::ms_nTotalMissionPeds++;
        P(0) = PoolHandle(ext_pedPool, ped, 0x9C8);
        StoreParameters(1);
        if (IsThisAMissionScript)
            CleanupAdd(P(0), 2);
        return 0;
    }
    default:
        return static_cast<int8>(0xFF);
    }
}
