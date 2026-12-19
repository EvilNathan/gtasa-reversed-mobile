// Script12Free — see Script12Free.h for scope/status. Bodies
// follow the arm64 disassembly of the locked target build
// (SHA-256 12527bfd...c6af11) case by case; addresses/line
// numbers in comments are the original entry points and DWARF
// script12.cpp lines. Status: reversed, NOT verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Canonical headers: RunningScript.h (CRunningScript layout +
// the three handler declarations), Vector.h (CVector),
// General.h (CGeneral). TheScripts.h cannot be included next
// to RunningScript.h (its placeholder CRunningScript), so
// CTheScripts statics/functions used here are declared
// minimally below with their original mangled names — same
// practice as Scripts/RunningScript.cpp; coordinator dedupe.
// Other external classes are likewise minimal declarations
// with exact signatures (mangling TERAMATI from PLT
// relocations); entity fields are reached by raw offset, the
// canonical Ped/Vehicle/Object offsets, noted where the
// meaning is known and left as offsets where it is not
// (BELUM TERBUKTI). Data globals use asm-labelled aliases
// with the original mangled names (GOT relocations TERAMATI).
#include "Script12Free.h"

#include <cmath>
#include <cstddef>
#include <cstring>
#include <new>

#include "General.h" // CGeneral::GetRadianAngleBetweenPoints

class CEntity;
class CObject;
class CVehicle;
class C2dEffect;
class CEntryExit;
class CPedGroup;
class FxSystem_c;
struct RwV3d {
    float x, y, z;
};
VALIDATE_SIZE(RwV3d, 0xC);
class CVector2D {
public:
    float x, y;
};
VALIDATE_SIZE(CVector2D, 0x8);
enum eDoors : int32;
enum eZoneType : int32;
enum eExplosionType : int32;

class CTask {
public:
    static void* operator new(std::size_t size);
    static void* operator new(std::size_t, void* p) { return p; }
    static void operator delete(void* p);
};
class CTaskComplexUseEffect : public CTask {
public:
    CTaskComplexUseEffect(C2dEffect* effect, CEntity* entity);
};
class CTaskSimple : public CTask {
public:
    CTaskSimple();
};
class CEvent {};
class CEventAttractor : public CEvent {
public:
    CEventAttractor(C2dEffect* effect, CEntity* entity, uint8 a);
    ~CEventAttractor();
};
class CEventGroup {
public:
    CEvent* Add(CEvent& event, bool a);
};

class CTheScripts {
public:
    static uint8 DbgFlag; // 0x7414F0
    static void DrawDebugAngledSquare(float, float, float, float,
                                      float, float, float, float);
    static void AddToListOfSpecialAnimGroupsAttachedToCharModels(
        int32 model, char* name);
    static int32 GetActualScriptThingIndex(int32 ref, uint8 type);
    static uint32 GetNewUniqueScriptThingIndex(int32 index,
                                               uint8 type);
    static void RemoveScriptEffectSystem(int32 ref);
    static void CleanUpThisObject(CObject* object);
};
class C3dMarkers {
public:
    static void ForceRender(uint8 a);
};
class CAnimManager {
public:
    static int32 GetAnimationBlockIndex(const char* name);
};
class CAttractorScanner {
public:
    static void GetClosestAttractorOfType(
        const CVector& pos, float radius, int32 a, int32 model,
        const char* name, bool b, const C2dEffect* effectInUse,
        C2dEffect*& outEffect, CEntity*& outEntity);
};
class CAutomobile {
public:
    void UpdateMovingCollision(float a);
    float GetMovingCollisionOffset();
    void SetDoorDamage(eDoors door, bool a);
};
class CClothes {
public:
    static int32 GetTextureDependency(int32 type);
};
class CConversations {
public:
    static void EnableConversation(CPed* ped, bool a);
    static bool IsPlayerInPositionForConversation(CPed* ped, bool a);
    static void RemoveConversationForPed(CPed* ped);
    static void SetUpConversationNode(char* a, char* b, char* c,
                                      int32 d, int32 e, int32 f);
};
class CCutsceneMgr {
public:
    static void AppendToNextCutscene(const char* a, const char* b);
    static bool IsCutsceneSkipButtonBeingPressed();
};
class CDamageManager {
public:
    static int32 GetCarNodeIndexFromDoor(eDoors door);
    void SetDoorStatus(eDoors door, uint32 status);
    uint32 GetDoorStatus(eDoors door) const;
};
class CEntryExitManager {
public:
    static void AddEntryExitToStack(CEntryExit* entryExit);
    static int32 FindNearestEntryExit(const CVector2D& pos,
                                      float radius, int32 a);
    static void SetEntryExitFlag(const char* name, uint32 flag,
                                 bool a);
    static void SetEntryExitFlagWithIndex(int32 index, uint32 flag,
                                          bool a);
};
class CMenuSystem {
public:
    static void ActivateOneItem(uint8 menu, uint8 column, uint8 item);
    static int8 CheckForAccept(uint8 menu);
    static int8 CheckForSelected(uint8 menu);
    static uint8 CreateNewMenu(uint8 a, char* title, float x, float y,
                               float width, uint8 columns, uint8 b,
                               uint8 c, uint8 d);
    static void InsertMenu(uint8 menu, uint8 column, char* title,
                           char* a, char* b, char* c, char* d,
                           char* e, char* f, char* g, char* h,
                           char* i, char* j, char* k, char* l);
    static void InsertOneMenuItemWithNumber(uint8 menu, uint8 column,
                                            uint8 item, char* text,
                                            int32 number1,
                                            int32 number2);
    static void SetActiveMenuItem(uint8 menu, int8 item);
    static void SetColumnOrientation(uint8 menu, uint8 column,
                                     uint8 orientation);
    static void SwitchOffMenu(uint8 menu);
};
class CMissionCleanup {
public:
    void AddEntityToList(int32 handle, uint8 type);
    void RemoveEntityFromList(int32 handle, uint8 type);
};
class CPed {
public:
    bool IsPlayer() const;
    void SetCharCreatedBy(uint8 createdBy);
    void DisablePedSpeech(int16 a);
    void EnablePedSpeech();
    uint32 GetPedTalking();
    int32 Say(uint16 a, uint32 b, float c, uint8 d, uint8 e, uint8 f);
};
class CPlayerPed : public CPed {
public:
    void MakePlayerGroupDisappear();
    void MakePlayerGroupReappear();
};
class CPedGroupMembership {
public:
    int32 CountMembersExcludingLeader() const;
    CPed* GetMember(int32 index) const;
    void RemoveNFollowers(int32 count);
};
class CPedGroups {
public:
    static CPedGroup* GetPedsGroup(const CPed* ped);
};
class CPedIntelligence {
public:
    C2dEffect* GetEffectInUse() const;
    void SetEffectInUse(C2dEffect* effect);
    class CTaskSimpleSwim* GetTaskSwim() const;
};
class CPlane {
public:
    void SetGearDown();
    void SetGearUp();
    static void SwitchAmbientPlanes(bool a);
};
class CPostEffects {
public:
    static void ScriptDarknessFilterSwitch(bool a, int32 b);
    static void ScriptHeatHazeFXSwitch(bool a);
    static void ScriptInfraredVisionSwitch(bool a);
    static void ScriptNightVisionSwitch(bool a);
};
class CRadar {
public:
    static void SetBlipEntryExit(int32 blip, CEntryExit* entryExit);
    static void SetCoordBlipAppearance(int32 blip, uint8 appearance);
};
class CShopping {
public:
    static void AddPriceModifier(uint32 item, int32 modifier);
    static bool HasPlayerBought(uint32 item);
    static void RemovePriceModifier(uint32 item);
    static void RestoreVehicleMods();
    static void StoreVehicleMods();
};
class CStreamedScripts {
public:
    int16 GetProperIndexFromIndexUsedByScript(int16 index);
    CRunningScript* StartNewStreamedScript(int32 index);
};
class CStreaming {
public:
    static void RemoveModel(int32 model);
    static void RequestModel(int32 model, int32 flags);
    static void SetMissionDoesntRequireModel(int32 model);
};
class CTheZones {
public:
    static int32 FindZoneByLabelAndReturnIndex(char* label,
                                               eZoneType type);
    static char* FindSmallestZoneForPosition(const CVector* pos,
                                             uint8 a);
    static void InitZonesPopulationSettings();
};
class CTimeCycle {
public:
    static void StartExtraColour(int32 colour, bool a);
    static void StopExtraColour(bool a);
};
class Fx_c {
public:
    // Padded to the canonical size (Fx/Fx.h VALIDATE_SIZE
    // 0xA8, TERAMATI); extern-only here, defined in
    // Fx.cpp (batch18 stub consistency).
    char m_pad0[0xA8];
    void AddBlood(CVector& pos, CVector& dir, int32 a, float b);
    void AddSparks(CVector& pos, CVector& dir, float speed, int32 a,
                   CVector b, uint8 c, float d, float e);
};
VALIDATE_SIZE(Fx_c, 0xA8);
CPed* FindPlayerPed(int32 player);
const CVector& FindPlayerCentreOfWorld(int32 player);

// ---- data globals (asm aliases, original mangled names) ----
extern int32 ScriptParams[] asm("ScriptParams"); // 0xA001AC
extern char ext_RsGlobal[] asm("RsGlobal");      // width +8, height +0xC
extern char ext_g_fx[] asm("g_fx");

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
extern PoolView* ext_entryExitPool
    asm("_ZN17CEntryExitManager17mp_poolEntryExitsE");

extern uint8 ext_bEnableCraneRaise
    asm("_ZN11CTheScripts17bEnableCraneRaiseE");
extern uint8 ext_bEnableCraneLower
    asm("_ZN11CTheScripts17bEnableCraneLowerE");
extern uint8 ext_bEnableCraneRelease
    asm("_ZN11CTheScripts19bEnableCraneReleaseE");
extern uint8 ext_bCanTriggerGangWar
    asm("_ZN9CGangWars32bCanTriggerGangWarWhenOnAMissionE");
extern uint8 ext_bTrainingMission asm("_ZN9CGangWars16bTrainingMissionE");
extern int32 ext_zoneInfoForTraining
    asm("_ZN9CGangWars19ZoneInfoForTrainingE");
extern float ext_territoryPercentage
    asm("_ZN9CGangWars31TerritoryUnderControlPercentageE");
extern char ext_navigationZoneArray[]
    asm("_ZN9CTheZones19NavigationZoneArrayE"); // stride 0x20
extern char ext_zoneInfoArray[] asm("_ZN9CTheZones13ZoneInfoArrayE");
extern uint8 ext_bPenaltyForDeath
    asm("_ZN10CGameLogic23bPenaltyForDeathAppliesE");
extern uint8 ext_bPenaltyForArrest
    asm("_ZN10CGameLogic24bPenaltyForArrestAppliesE");
extern CVector ext_hospitalCoors
    asm("_ZN8CRestart25ExtraHospitalRestartCoorsE");
extern float ext_hospitalHeading
    asm("_ZN8CRestart27ExtraHospitalRestartHeadingE");
extern float ext_hospitalRadius
    asm("_ZN8CRestart26ExtraHospitalRestartRadiusE");
extern CVector ext_policeCoors
    asm("_ZN8CRestart30ExtraPoliceStationRestartCoorsE");
extern float ext_policeHeading
    asm("_ZN8CRestart32ExtraPoliceStationRestartHeadingE");
extern float ext_policeRadius
    asm("_ZN8CRestart31ExtraPoliceStationRestartRadiusE");
extern int32 ext_numTagged asm("_ZN11CTagManager12ms_numTaggedE");
extern int32 ext_currentZoneType asm("_ZN9CPopCycle18m_nCurrentZoneTypeE");
extern CVector ext_cutsceneOffset
    asm("_ZN12CCutsceneMgr17ms_cutsceneOffsetE");
extern uint8 ext_entryExitDisabled
    asm("_ZN17CEntryExitManager12ms_bDisabledE");
extern int32 ext_entryExitStackPosn
    asm("_ZN17CEntryExitManager21ms_entryExitStackPosnE");
extern char ext_usedObjectArray[]
    asm("_ZN11CTheScripts15UsedObjectArrayE"); // stride 0x1C, model +0x18
extern void* ext_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern uint8 ext_dontCreateRandomGangMembers
    asm("_ZN11CPopulation30m_bDontCreateRandomGangMembersE");
extern int32 ext_totalMissionPeds
    asm("_ZN11CPopulation20ms_nTotalMissionPedsE");
extern char ext_missionCleanUp[]
    asm("_ZN11CTheScripts14MissionCleanUpE");
extern char ext_streamedScripts[]
    asm("_ZN11CTheScripts15StreamedScriptsE");
extern CRunningScript* ext_pActiveScripts
    asm("_ZN11CTheScripts14pActiveScriptsE");
extern CRunningScript* ext_pIdleScripts
    asm("_ZN11CTheScripts12pIdleScriptsE");
extern char ext_ms_aInfoForModel[]
    asm("_ZN10CStreaming16ms_aInfoForModelE"); // stride 0x14
extern char ext_players[] asm("_ZN6CWorld7PlayersE"); // stride 0x1D8
extern char ext_pedGroups[] asm("_ZN10CPedGroups9ms_groupsE"); // 0x4A0
extern uint8 ext_bShowUpdateStats asm("_ZN6CStats16bShowUpdateStatsE");

namespace {

int32& P(int32 i) { return ScriptParams[i]; }
float F(int32 i) {
    float f;
    std::memcpy(&f, &ScriptParams[i], 4);
    return f;
}
void SetF(int32 i, float f) { std::memcpy(&ScriptParams[i], &f, 4); }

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
CObject* ObjectAt(int32 handle) {
    return PoolAt<CObject>(ext_objectPool, handle, 0x220);
}
// Entry-exit pool element by raw index (stride 0x40); a
// negative flag byte means free -> nullptr.
CEntryExit* EntryExitAt(int32 index) {
    if (static_cast<int8>(ext_entryExitPool->flags[index]) < 0)
        return nullptr;
    return reinterpret_cast<CEntryExit*>(
        ext_entryExitPool->objects + index * 0x40);
}

// Model index from a script model parameter: negative means
// UsedObjectArray[-model].modelIndex (stride 0x1C, +0x18).
int32 UsedObjectModel(int32 model) {
    if (model >= 0)
        return model;
    return Field<int32>(ext_usedObjectArray,
                        static_cast<std::size_t>(-model) * 0x1C +
                            0x18);
}

// Read a text label; "DUMMY" (case-insensitive) becomes the
// empty string, anything else is copied. `out` needs 9+ bytes.
void ReadLabelDummy(CRunningScript* script, char* out) {
    char label[16];
    script->ReadTextLabelFromScript(label, 8);
    out[0] = '\0';
    if (strcasecmp(label, "DUMMY") != 0)
        std::strcpy(out, label);
}

// Virtual call through the vtable byte offset the original
// loads (TERAMATI per call site).
template <typename Fn, typename... Args>
auto VCall(void* obj, std::size_t vtableOff, Args... args) {
    void* vtable = Field<void*>(obj, 0);
    Fn fn = reinterpret_cast<Fn>(Field<void*>(vtable, vtableOff));
    return fn(obj, args...);
}

// Nearest-ped search shared by 2206/2277 (the two bodies are
// identical except 2206 checks the model-info byte +0x5E bit0
// and 2277 checks ped byte +0x58E bit7 — TERAMATI). Iterates
// the ped pool back to front; returns the handle or -1.
// Distance comparisons use b.ge to skip, so NaN distances
// pass both gates (quirk kept by spelling it with !(a >= b)
// only where the original does — see below: the original
// skips on dist >= radius and dist >= best, so NaN is kept).
int32 FindNearestPed(CRunningScript* script, bool modelCheck) {
    const CVector centre(F(0), F(1), F(2));
    const float radius = F(3);
    int32 best = -1;
    int32 bestDist = 9999;
    PoolView* pool = ext_pedPool;
    for (int32 i = pool->size - 1; i >= 0; i--) {
        if (static_cast<int8>(pool->flags[i]) < 0)
            continue;
        CPed* ped = reinterpret_cast<CPed*>(pool->objects +
                                            i * 0x9C8);
        if (!ped)
            continue;
        if (Field<uint8>(ped, 0x548) != 1)
            continue;
        if (Field<uint8>(ped, 0x29) & 0x08)
            continue;
        if (Field<uint8>(ped, 0x588) & 0x08)
            continue;
        if (script->IsPedDead(ped) & 0xFF)
            continue;
        if (modelCheck) {
            int16 model = Field<int16>(ped, 0x32);
            void* info = ext_modelInfoPtrs[model];
            if (!(Field<uint8>(info, 0x5E) & 1))
                continue;
        }
        if (CPedGroups::GetPedsGroup(ped))
            continue;
        if (!modelCheck && (Field<uint8>(ped, 0x58E) & 0x80))
            continue;
        const CVector& pos = PosRef(ped);
        const float dx = pos.x - centre.x;
        const float dy = pos.y - centre.y;
        const float dz = pos.z - centre.z;
        const float dist = std::sqrt(std::fmaf(
            dz, dz, std::fmaf(dx, dx, dy * dy)));
        if (dist >= radius)
            continue;
        if (dist >= static_cast<float>(bestDist))
            continue;
        best = pool->flags[i] | (i << 8);
        bestDist = static_cast<int32>(dist);
    }
    return best;
}

// 2206/2277 tail: register the found ped as a mission ped and
// store the handle (also when -1). SetCharCreatedBy is called
// on the checked lookup result even when it is nullptr
// (quirk kept; only reachable if the generation changed).
void StoreFoundPed(CRunningScript* script, int32 handle) {
    if (handle >= 0) {
        CPed* ped = GetPed(handle);
        ped->SetCharCreatedBy(2);
        ext_totalMissionPeds++;
        if (script->IsThisAMissionScript)
            reinterpret_cast<CMissionCleanup*>(ext_missionCleanUp)
                ->AddEntityToList(handle, 2);
    }
    P(0) = handle;
    script->StoreParameters(1);
}

} // namespace

// 0x404AF0, script12.cpp:210. Opcodes 2200..2299; the
// unimplemented ones (2201, 2202, 2205, 2209, 2218, 2222,
// 2224, 2252..2255, 2261) return 0 untouched.
int8 CRunningScript::ProcessCommands2200To2299(int32 commandId) {
    switch (commandId) {
    case 2200: // :350 crane controls enable
        CollectParameters(3);
        ext_bEnableCraneRaise = P(0) != 0;
        ext_bEnableCraneLower = P(1) != 0;
        ext_bEnableCraneRelease = P(2) != 0;
        return 0;
    case 2203: { // :440 conversation position check
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        UpdateCompareFlag(
            CConversations::IsPlayerInPositionForConversation(ped,
                                                              false) &
            1);
        return 0;
    }
    case 2204: { // :453 enable conversation
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        CConversations::EnableConversation(ped, P(1) != 0);
        return 0;
    }
    case 2206: // :488 find nearest ped (model-info variant)
        CollectParameters(4);
        StoreFoundPed(this, FindNearestPed(this, true));
        return 0;
    case 2207: { // :572 ped field +0x720 (unchecked pool)
        CollectParameters(1);
        P(0) = Field<int32>(PedAt(P(0)), 0x720);
        StoreParameters(1);
        return 0;
    }
    case 2208: { // :585 use closest attractor of type
        CollectParameters(6);
        const int32 pedHandle = P(0);
        const float radius = F(1);
        int32 model = P(2);
        const CVector paramPos(F(3), F(4), F(5));
        char label[16];
        ReadTextLabelFromScript(label, 8);
        CPed* ped = nullptr;
        CVector pos;
        C2dEffect* effectInUse = nullptr;
        if (pedHandle == -1) {
            pos = paramPos;
        } else {
            ped = GetPed(pedHandle);
            // Original dereferences ped for its position before
            // the null check below (quirk: invalid handle
            // crashes here, TERAMATI 0x4062E4).
            pos = PosRef(ped);
            if (ped)
                effectInUse =
                    Field<CPedIntelligence*>(ped, 0x538)
                        ->GetEffectInUse();
        }
        if (model == 0)
            model = -1;
        else
            model = UsedObjectModel(model);
        C2dEffect* outEffect = nullptr;
        CEntity* outEntity = nullptr;
        CAttractorScanner::GetClosestAttractorOfType(
            pos, radius, 5, model, label, true, effectInUse,
            outEffect, outEntity);
        if (!outEffect) {
            UpdateCompareFlag(0);
            return 0;
        }
        if (ScriptBrainType == -1) {
            void* mem = CTask::operator new(0x40);
            auto* task = new (mem)
                CTaskComplexUseEffect(outEffect, outEntity);
            GivePedScriptedTask(pedHandle, task, 0x8A0);
            UpdateCompareFlag(1);
            return 0;
        }
        RemoveScriptFromList(&ext_pActiveScripts);
        AddScriptToList(&ext_pIdleScripts);
        ShutdownThisScript();
        alignas(16) char eventBuf[0x40];
        auto* event = new (eventBuf)
            CEventAttractor(outEffect, outEntity, 1);
        Field<int16>(eventBuf, 0x0E) = 0xE9; // quirk overwrite
        CPedIntelligence* intel =
            Field<CPedIntelligence*>(ped, 0x538);
        Field<CEventGroup>(intel, 0xC8).Add(*event, true);
        intel->SetEffectInUse(outEffect);
        event->~CEventAttractor();
        return 1;
    }
    case 2210: { // :702 vehicle byte +0x4EA / int +0xBF0
        CollectParameters(3);
        CVehicle* vehicle = VehicleAt(P(0));
        uint8& byte = Field<uint8>(vehicle, 0x4EA);
        if (static_cast<uint32>(byte - 0x39) >= 3)
            byte = 0x3F;
        Field<int32>(vehicle, 0xBF0) = P(2);
        return 0;
    }
    case 2211: // :733 gang war trigger on mission
        CollectParameters(1);
        ext_bCanTriggerGangWar = P(0) != 0;
        return 0;
    case 2212: { // :750 update moving collision
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        reinterpret_cast<CAutomobile*>(vehicle)
            ->UpdateMovingCollision(F(1));
        return 0;
    }
    case 2213: // :773 vehicle flags qword +0x568 bit 44
    case 2290: // :1980 bit 46
    case 2291: { // :1990 bit 7 (unchecked pool)
        CollectParameters(2);
        CVehicle* vehicle = VehicleAt(P(0));
        uint64& flags = Field<uint64>(vehicle, 0x568);
        const uint64 bit = commandId == 2213   ? (1ull << 44)
                           : commandId == 2290 ? (1ull << 46)
                                               : (1ull << 7);
        flags = P(1) != 0 ? (flags | bit) : (flags & ~bit);
        return 0;
    }
    case 2214: { // :792 open car door (virtual calls)
        CollectParameters(3);
        CVehicle* vehicle = GetVehicle(P(0));
        const int32 door = P(1);
        const int32 node =
            CDamageManager::GetCarNodeIndexFromDoor(
                static_cast<eDoors>(door));
        // vtable +0x110(door): door-open query (INFERENSI);
        // vehicle may be nullptr and is dereferenced (quirk).
        using DoorQuery = bool (*)(void*, int32);
        if (VCall<DoorQuery>(vehicle, 0x110, door) & 1)
            return 0;
        if (!Field<void*>(vehicle, 0x800 + node * 8))
            return 0;
        // vtable +0xE0(nullptr, node, door, true, F(2)).
        using DoorOpen = void (*)(void*, void*, int32, int32, bool,
                                  float);
        VCall<DoorOpen>(vehicle, 0xE0, nullptr, node, door, true,
                        F(2));
        return 0;
    }
    case 2215: { // :822 car door open check (virtual call)
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        const int32 node =
            CDamageManager::GetCarNodeIndexFromDoor(
                static_cast<eDoors>(P(1)));
        using DoorCheck = bool (*)(void*, int32);
        UpdateCompareFlag(
            VCall<DoorCheck>(vehicle, 0x128, node) & 1);
        return 0;
    }
    case 2216: // :841 3d markers force render
        CollectParameters(1);
        C3dMarkers::ForceRender(P(0) != 0);
        return 0;
    case 2217: { // :859 request streamed script model
        CollectParameters(1);
        auto* streamed =
            reinterpret_cast<CStreamedScripts*>(ext_streamedScripts);
        const int16 index =
            streamed->GetProperIndexFromIndexUsedByScript(
                static_cast<int16>(P(0)));
        P(0) = index;
        CStreaming::RequestModel(index + 0x6676, 4);
        return 0;
    }
    case 2219: { // :881 streamed script loaded check
        CollectParameters(1);
        auto* streamed =
            reinterpret_cast<CStreamedScripts*>(ext_streamedScripts);
        const int16 index =
            streamed->GetProperIndexFromIndexUsedByScript(
                static_cast<int16>(P(0)));
        const uint8 state = Field<uint8>(
            ext_ms_aInfoForModel +
                static_cast<std::ptrdiff_t>(index) * 0x14,
            0x8148);
        P(0) = index;
        UpdateCompareFlag(state == 1);
        return 0;
    }
    case 2220: // :903 gang war training mission
        CollectParameters(1);
        ext_bTrainingMission = P(0) != 0;
        return 0;
    case 2221: { // :918 ped enter nearest entry exit
        CollectParameters(4);
        CPed* ped = GetPed(P(0));
        const CVector2D pos{F(1), F(2)};
        const int32 index = CEntryExitManager::FindNearestEntryExit(
            pos, F(3), -1);
        CEntryExit* entryExit = EntryExitAt(index);
        // Original dereferences entryExit (+0x38) even when
        // null (quirk kept).
        CEntryExit* linked = Field<CEntryExit*>(entryExit, 0x38);
        CEntryExit* other = linked ? linked : entryExit;
        if (linked)
            Field<CEntryExit*>(linked, 0x38) = entryExit;
        Field<uint8>(ped, 0x4B) = Field<uint8>(other, 0x32);
        Field<CEntryExit*>(ped, 0x970) =
            Field<uint8>(other, 0x32) == 0 ? nullptr : entryExit;
        if (ped->IsPlayer() & 1) {
            ext_entryExitStackPosn = 0;
            CEntryExitManager::AddEntryExitToStack(entryExit);
            const uint8 colour = Field<uint8>(other, 0x33);
            if (colour == 0)
                CTimeCycle::StopExtraColour(false);
            else
                CTimeCycle::StartExtraColour(colour - 1, false);
        }
        return 0;
    }
    case 2223: { // :1021 ped float +0x6B0 = (float)P(1) int
        CollectParameters(2);
        Field<float>(PedAt(P(0)), 0x6B0) =
            static_cast<float>(P(1));
        return 0;
    }
    case 2225: // :1065 night vision
        CollectParameters(1);
        CPostEffects::ScriptNightVisionSwitch(P(0) != 0);
        return 0;
    case 2226: // :1082 infrared vision
        CollectParameters(1);
        CPostEffects::ScriptInfraredVisionSwitch(P(0) != 0);
        return 0;
    case 2227: { // :1101 gang war training zone
        char label[16];
        ReadTextLabelFromScript(label, 8);
        const int32 index =
            CTheZones::FindZoneByLabelAndReturnIndex(
                label, static_cast<eZoneType>(2));
        ext_zoneInfoForTraining = Field<uint16>(
            ext_navigationZoneArray, index * 0x20 + 0x1C);
        return 0;
    }
    case 2228: // :1117 test variable bit (6 operand variants)
    case 2229:
    case 2230:
    case 2231:
    case 2232:
    case 2233:
        CollectParameters(2);
        UpdateCompareFlag((P(0) & (1 << P(1))) != 0);
        return 0;
    case 2234: // :1138 set variable bit (arg 2 variants)
    case 2235:
    case 2236: {
        int32* var = GetPointerToScriptVariable(2);
        CollectParameters(1);
        *var |= (1 << P(0));
        return 0;
    }
    case 2237: // :1153 set variable bit (arg 1 variants)
    case 2238:
    case 2239: {
        int32* var = GetPointerToScriptVariable(1);
        CollectParameters(1);
        *var |= (1 << P(0));
        return 0;
    }
    case 2240: // :1169 clear variable bit (arg 2)
    case 2241:
    case 2242: {
        int32* var = GetPointerToScriptVariable(2);
        CollectParameters(1);
        *var &= ~(1 << P(0));
        return 0;
    }
    case 2243: // :1185 clear variable bit (arg 1)
    case 2244:
    case 2245: {
        int32* var = GetPointerToScriptVariable(1);
        CollectParameters(1);
        *var &= ~(1 << P(0));
        return 0;
    }
    case 2246: { // :1197 ped qword +0x58C bits 27..28
        CollectParameters(2);
        uint64& flags = Field<uint64>(PedAt(P(0)), 0x58C);
        flags = (flags & ~(3ull << 27)) |
                (static_cast<uint64>(P(1) & 3) << 27);
        return 0;
    }
    case 2247: { // :1214 set char coordinates
        CollectParameters(4);
        CPed* ped = GetPed(P(0));
        SetCharCoordinates(ped, F(1), F(2), F(3), false, true);
        return 0;
    }
    case 2248: // :1233 add price modifier
        CollectParameters(2);
        CShopping::AddPriceModifier(
            static_cast<uint32>(P(0)), P(1));
        return 0;
    case 2249: // :1244 remove price modifier
        CollectParameters(1);
        CShopping::RemovePriceModifier(
            static_cast<uint32>(P(0)));
        return 0;
    case 2250: // :1256 init zones population settings
        CTheZones::InitZonesPopulationSettings();
        return 0;
    case 2251: { // :1263 vehicle flags + virtual call +0x158
        CollectParameters(4);
        CVehicle* vehicle = GetVehicle(P(0));
        // Null vehicle is dereferenced (quirk kept).
        Field<uint64>(vehicle, 0x568) |= 0x200000;
        using Fn = void (*)(void*, bool, bool, int32, bool);
        VCall<Fn>(vehicle, 0x158, P(1) == 0, P(2) == 0, 0,
                  P(3) != 0);
        return 0;
    }
    case 2256: // :1370 cutscene skip button check
        UpdateCompareFlag(
            CCutsceneMgr::IsCutsceneSkipButtonBeingPressed() & 1);
        return 0;
    case 2257: // :1386 cutscene offset
        P(0) = Field<int32>(&ext_cutsceneOffset, 0);
        P(1) = Field<int32>(&ext_cutsceneOffset, 4);
        P(2) = Field<int32>(&ext_cutsceneOffset, 8);
        StoreParameters(3);
        return 0;
    case 2258: // :1399 object int +0x1C0 (unchecked pool)
        CollectParameters(2);
        Field<int32>(ObjectAt(P(0)), 0x1C0) = P(1);
        return 0;
    case 2259: // :1413 current zone type
        P(0) = ext_currentZoneType;
        StoreParameters(1);
        return 0;
    case 2260: { // :1422 create menu
        char title[16];
        ReadLabelDummy(this, title);
        CollectParameters(7);
        const float scaleX =
            static_cast<float>(Field<int32>(ext_RsGlobal, 8)) /
            640.0f;
        const float scaleY =
            static_cast<float>(Field<int32>(ext_RsGlobal, 0xC)) /
            448.0f;
        const uint8 menu = CMenuSystem::CreateNewMenu(
            0, title, F(0) * scaleX, F(1) * scaleY, F(2) * scaleX,
            static_cast<uint8>(P(3)), static_cast<uint8>(P(4)),
            static_cast<uint8>(P(5)), static_cast<uint8>(P(6)));
        P(0) = menu;
        StoreParameters(1);
        return 0;
    }
    case 2262: // :1463 menu column orientation
        CollectParameters(3);
        CMenuSystem::SetColumnOrientation(
            static_cast<uint8>(P(0)), static_cast<uint8>(P(1)),
            static_cast<uint8>(P(2)));
        return 0;
    case 2263: // :1478 menu selected item
    case 2264: { // :1489 menu accept item
        CollectParameters(1);
        const int8 item =
            commandId == 2263
                ? CMenuSystem::CheckForSelected(
                      static_cast<uint8>(P(0)))
                : CMenuSystem::CheckForAccept(
                      static_cast<uint8>(P(0)));
        P(0) = item;
        StoreParameters(1);
        return 0;
    }
    case 2265: // :1501 activate menu item
        CollectParameters(3);
        CMenuSystem::ActivateOneItem(
            static_cast<uint8>(P(0)), static_cast<uint8>(P(1)),
            static_cast<uint8>(P(2)));
        return 0;
    case 2266: // :1513 switch off menu
        CollectParameters(1);
        CMenuSystem::SwitchOffMenu(static_cast<uint8>(P(0)));
        return 0;
    case 2267: { // :1523 insert menu (2 + 11 labels)
        CollectParameters(2);
        const int32 menu = P(0);
        const int32 column = P(1);
        char title[16], head[16];
        ReadLabelDummy(this, title);
        ReadLabelDummy(this, head);
        char items[11][10];
        for (auto& item : items)
            ReadLabelDummy(this, item);
        CMenuSystem::InsertMenu(
            static_cast<uint8>(menu), static_cast<uint8>(column),
            title, head, items[0], items[1], items[2], items[3],
            items[4], items[5], items[6], items[7], items[8],
            items[9], items[10]);
        return 0;
    }
    case 2268: { // :1573 set blip entry exit
        CollectParameters(4);
        const int32 blip = P(0);
        const CVector2D pos{F(1), F(2)};
        const int32 index = CEntryExitManager::FindNearestEntryExit(
            pos, F(3), 0);
        CRadar::SetBlipEntryExit(blip, EntryExitAt(index));
        return 0;
    }
    case 2269: // :1589 penalty for death
        CollectParameters(1);
        ext_bPenaltyForDeath = P(0) != 0;
        return 0;
    case 2270: // :1606 penalty for arrest
        CollectParameters(1);
        ext_bPenaltyForArrest = P(0) != 0;
        return 0;
    case 2271: // :1621 extra hospital restart
    case 2272: { // :1639 extra police station restart
        CollectParameters(5);
        const bool hospital = commandId == 2271;
        CVector& coors = hospital ? ext_hospitalCoors
                                  : ext_policeCoors;
        coors = CVector(F(0), F(1), F(2));
        (hospital ? ext_hospitalRadius : ext_policeRadius) = F(3);
        (hospital ? ext_hospitalHeading : ext_policeHeading) =
            F(4);
        return 0;
    }
    case 2273: // tag.h:39 number tagged
        P(0) = ext_numTagged;
        StoreParameters(1);
        return 0;
    case 2274: // territory under control percentage
        P(0) = static_cast<int32>(ext_territoryPercentage *
                                  100.0f);
        StoreParameters(1);
        return 0;
    case 2275: // :1672 object in angled area
    case 2276:
        ObjectInAngledAreaCheckCommand(commandId);
        return 0;
    case 2277: // gangwars.h:123 find nearest ped (byte variant)
        CollectParameters(4);
        StoreFoundPed(this, FindNearestPed(this, false));
        return 0;
    case 2278: { // plane gear up/down
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        if (P(1) != 0)
            reinterpret_cast<CPlane*>(vehicle)->SetGearUp();
        else
            reinterpret_cast<CPlane*>(vehicle)->SetGearDown();
        return 0;
    }
    case 2279: // :1678 entry exits disabled
        CollectParameters(1);
        ext_entryExitDisabled = P(0) != 0;
        return 0;
    case 2280: { // :1763 attach anim group to char model
        CollectParameters(1);
        const int32 model = UsedObjectModel(P(0));
        char label[16];
        ReadTextLabelFromScript(label, 8);
        void* info = ext_modelInfoPtrs[model];
        using GetAnimIndex = int32 (*)(void*);
        const int32 animIndex = VCall<GetAnimIndex>(info, 0x78);
        if (CAnimManager::GetAnimationBlockIndex(label) !=
            animIndex) {
            using SetAnim = void (*)(void*, char*);
            VCall<SetAnim>(info, 0x68, label);
            using Refresh = void (*)(void*);
            VCall<Refresh>(info, 0x70);
        }
        CTheScripts::AddToListOfSpecialAnimGroupsAttachedToCharModels(
            model, label);
        return 0;
    }
    case 2281: { // :1789 object flags +0x1A4 bit 13
        CollectParameters(2);
        uint32& flags = Field<uint32>(ObjectAt(P(0)), 0x1A4);
        flags = P(1) != 0 ? (flags | 0x2000) : (flags & ~0x2000u);
        return 0;
    }
    case 2282: // :1800 dont create random gang members
        CollectParameters(1);
        ext_dontCreateRandomGangMembers = P(0) == 0;
        return 0;
    case 2283: { // :1841 add sparks
        CollectParameters(7);
        CVector pos(F(0), F(1), F(2));
        CVector dir(F(3), F(4), F(5));
        const float mag = dir.NormaliseAndMag();
        reinterpret_cast<Fx_c*>(ext_g_fx)->AddSparks(pos, dir, mag, P(6),
                           CVector(0.0f, 0.0f, 0.0f), 1, 0.4f,
                           1.0f);
        return 0;
    }
    case 2284: { // :1863 vehicle model-info int8 +0x7D
        CollectParameters(1);
        CVehicle* vehicle = VehicleAt(P(0));
        const int16 model = Field<int16>(vehicle, 0x32);
        P(0) = Field<int8>(ext_modelInfoPtrs[model], 0x7D);
        StoreParameters(1);
        return 0;
    }
    case 2285: { // :1880 remove conversation for ped
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        if (ped)
            CConversations::RemoveConversationForPed(ped);
        return 0;
    }
    case 2286: // :1940 insert menu item with one number
    case 2287: { // insert menu item with two numbers
        CollectParameters(3);
        const int32 menu = P(0);
        const int32 column = P(1);
        const int32 item = P(2);
        char label[16];
        ReadTextLabelFromScript(label, 8);
        char text[16];
        std::strcpy(text, label);
        if (commandId == 2287) {
            CollectParameters(2);
            CMenuSystem::InsertOneMenuItemWithNumber(
                static_cast<uint8>(menu),
                static_cast<uint8>(column),
                static_cast<uint8>(item), text, P(0), P(1));
        } else {
            CollectParameters(1);
            CMenuSystem::InsertOneMenuItemWithNumber(
                static_cast<uint8>(menu),
                static_cast<uint8>(column),
                static_cast<uint8>(item), text, P(0), -1);
        }
        return 0;
    }
    case 2288: { // :1904 append to next cutscene
        char a[16], b[16];
        ReadTextLabelFromScript(a, 8);
        ReadTextLabelFromScript(b, 8);
        CCutsceneMgr::AppendToNextCutscene(a, b);
        return 0;
    }
    case 2289: { // :1921 smallest zone name into variable
        CollectParameters(3);
        const CVector pos(F(0), F(1), F(2));
        char* name =
            CTheZones::FindSmallestZoneForPosition(&pos, 1);
        int32* var = GetPointerToScriptVariable(2);
        std::strncpy(reinterpret_cast<char*>(var), name, 8);
        return 0;
    }
    case 2292: { // :2009 set player group members
        CollectParameters(1);
        const int32 wanted = P(0);
        CPed* player = FindPlayerPed(-1);
        Field<uint8>(Field<void*>(player, 0x540), 0x57) =
            static_cast<uint8>(wanted);
        player = FindPlayerPed(-1);
        void* intel = Field<void*>(player, 0x540);
        const int32 group = Field<int32>(intel, 0x4C);
        auto* membership = reinterpret_cast<CPedGroupMembership*>(
            ext_pedGroups + group * 0x4A0 + 0x10);
        const int32 count =
            membership->CountMembersExcludingLeader();
        player = FindPlayerPed(-1);
        const uint8 current =
            Field<uint8>(Field<void*>(player, 0x540), 0x57);
        const int32 remove = count - current;
        if (remove >= 1)
            membership->RemoveNFollowers(remove);
        return 0;
    }
    case 2293: // :2027 player group disappear
        reinterpret_cast<CPlayerPed*>(FindPlayerPed(-1))
            ->MakePlayerGroupDisappear();
        return 0;
    case 2294: // :2045 player group reappear
        reinterpret_cast<CPlayerPed*>(FindPlayerPed(-1))
            ->MakePlayerGroupReappear();
        return 0;
    case 2295: { // :2064 clothes texture dependency values
        CollectParameters(2);
        const int32 player = P(0);
        const int32 type = P(1);
        const int32 dependency =
            CClothes::GetTextureDependency(type);
        int32* values = Field<int32*>(
            ext_players + static_cast<std::size_t>(player) * 0x1D8,
            0x10);
        P(0) = values[type + 10];
        P(1) = values[dependency];
        StoreParameters(2);
        return 0;
    }
    case 2296: // :2071 show update stats
        CollectParameters(1);
        ext_bShowUpdateStats = P(0) != 0;
        return 0;
    case 2297: // :2078 variable text equal (arg 2)
    case 2298: { // :2102 variable text equal (arg 1)
        int32* var =
            GetPointerToScriptVariable(commandId == 2297 ? 2 : 1);
        char label[24];
        ReadTextLabelFromScript(label, 16);
        UpdateCompareFlag(
            std::strncmp(reinterpret_cast<char*>(var), label,
                         16) == 0);
        return 0;
    }
    case 2299: // :2119 coord blip appearance
        CollectParameters(2);
        CRadar::SetCoordBlipAppearance(
            P(0), static_cast<uint8>(P(1)));
        return 0;
    default:
        if (commandId < 2200 || commandId > 2299)
            return static_cast<int8>(0xFF);
        return 0;
    }
}

// ---- externals first used by the 2300 range ----
class CRGBA {
public:
    CRGBA(uint8 r, uint8 g, uint8 b, uint8 a);
    uint8 r, g, b, a;
};
VALIDATE_SIZE(CRGBA, 0x4);
class CHudColours {
public:
    CRGBA GetRGBA(uint8 colour);
};
class CWidgetHelpText {
public:
    int32 GetNumQueuedMessages();
};
class CDarkel {
public:
    static bool CheckDamagedWeaponType(int32 weapon, int32 type);
    static void FailKillFrenzy();
};
class CObject {
public:
    void LockDoor();
};
class CPad {
public:
    static CPad* GetPad(int32 index);
};
class CGangWars {
public:
    static void ClearSpecificZonesToTriggerGangWar();
    static void SetSpecificZoneToTriggerGangWar(int32 zone);
};
class CWeather {
public:
    static void SetWeatherToAppropriateTypeNow();
};
class CAudioZones {
public:
    static void SwitchAudioZone(char* name, bool a);
};
class CScriptsForBrains {
public:
    void AddNewScriptBrain(int16 script, int16 model, uint16 a,
                           int8 b, int8 c, float radius);
    bool IsObjectWithinBrainActivationRange(CObject* object,
                                            const CVector& pos);
};
class CPathFind {
public:
    void SwitchPedRoadsOffInArea(float x1, float x2, float y1,
                                 float y2, float z1, float z2,
                                 bool a, bool b);
    void SwitchRoadsOffInArea(float x1, float x2, float y1, float y2,
                              float z1, float z2, bool a, bool b,
                              bool c);
    void MarkRoadNodeAsDontWander(float x, float y, float z);
    void UnMarkAllRoadNodesAsDontWander();
};
class CCamera {
public:
    // Padded to the canonical size (Core/Camera.h VALIDATE_SIZE
    // 0xDB0, TERAMATI); extern-only here, defined in
    // Camera.cpp (batch18 stub consistency).
    char m_pad0[0xDB0];
    void AddShakeSimple(float a, int32 b, float c);
    void InitialiseScriptableComponents();
    void LerpFOV(float from, float to, float time, bool a);
    void SetCameraDirectlyInFrontForFollowPed_ForAPed_CamOnAString(
        CPed* ped);
    void VectorMoveLinear(CVector* from, CVector* to, float time,
                          bool a);
    void VectorTrackLinear(CVector* from, CVector* to, float time,
                           bool a);
};
VALIDATE_SIZE(CCamera, 0xDB0);
class CWaterLevel {
public:
    static bool GetWaterLevel(float x, float y, float z, float* out,
                              bool a, CVector* b);
    static bool GetWaterLevelNoWaves(float x, float y, float z,
                                     float* out, float* a, float* b);
    static void SyncWater();
};
class CExplosion {
public:
    static void AddExplosion(CEntity* a, CEntity* b,
                             eExplosionType type, CVector pos,
                             uint32 c, uint8 d, float radius,
                             uint8 e);
};
class CAudioEngine {
public:
    void AttachMissionAudioToObject(uint8 slot, CObject* object);
    void AttachMissionAudioToPed(uint8 slot, CPed* ped);
    int8 GetBeatTrackStatus();
    void PauseBeatTrack(uint8 a);
    void PlayPreloadedBeatTrack(uint8 a);
    void PreloadBeatTrack(int16 track);
    void ReportMissionAudioEvent(uint16 event, CObject* object);
    void ReportMissionAudioEvent(uint16 event, CVector& pos);
    void StopBeatTrack();
};
class CStats {
public:
    static int32 FindMaxNumberOfGroupMembers();
    static void IncrementStat(uint16 stat, float value);
    static void SetStatValue(uint16 stat, float value);
};
class CPickups {
public:
    static int32 GenerateNewOne(CVector pos, uint32 model,
                                uint8 type, uint32 a, uint32 b,
                                bool c, char* d);
    static void UpdateMoneyPerDay(int32 pickup, uint16 money);
};
class CGameLogic {
public:
    static void ClearSkip(bool a);
    static void ForceDeathRestart();
    static void ResetStuffUponResurrection();
    static void SetUpSkip(CVector pos, float heading, bool a,
                          CVehicle* vehicle, bool b);
};
class CDoor {
public:
    void Open(float ratio);
};
class CPhysical {
public:
    void AttachEntityToEntity(CEntity* entity, CVector offset,
                              CVector rotation);
};
class FxPrtMult_c {
public:
    FxPrtMult_c(float a, float b, float c, float d, float e,
                float f, float g);
    char _raw[0x1C];
};
VALIDATE_SIZE(FxPrtMult_c, 0x1C);
class FxSystem_c {
public:
    void AddParticle(RwV3d* pos, RwV3d* dir, float a,
                     FxPrtMult_c* mult, float b, float c, float d,
                     uint8 e);
};
class CPedAttractorManager {
public:
    CPed* GetPedUsingEffect(const C2dEffect* effect,
                            const CEntity* entity);
};
CPedAttractorManager* GetPedAttractorManager();
class CWorld {
public:
    static float FindGroundZForCoord(float x, float y);
    static int32 FindObjectsOfTypeInRange(
        uint32 model, const CVector& pos, float radius, bool a,
        int16* outCount, int16 maxCount, CEntity** out, bool b,
        bool c, bool d, bool e, bool f);
};
class CGarages {
public:
    static int16 FindGarageIndex(char* name);
};

extern CHudColours ext_HudColour asm("HudColour");
extern void* ext_widgets[] asm("_ZN15CTouchInterface10m_pWidgetsE");
extern char ext_TheCamera[] asm("TheCamera");
extern CPathFind ext_ThePaths asm("ThePaths");
extern CAudioEngine ext_AudioEngine asm("AudioEngine");
extern uint32 ext_timerMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern uint8 ext_bUseMessageFormatting
    asm("_ZN11CTheScripts21bUseMessageFormattingE");
extern uint16 ext_messageCentre asm("_ZN11CTheScripts13MessageCentreE");
extern uint16 ext_messageWidth asm("_ZN11CTheScripts12MessageWidthE");
extern char ext_scriptsForBrains[]
    asm("_ZN11CTheScripts16ScriptsForBrainsE");
extern char ext_searchLightArray[]
    asm("_ZN11CTheScripts22ScriptSearchLightArrayE"); // stride 0x98
extern char ext_introRectangles[]
    asm("_ZN11CTheScripts15IntroRectanglesE"); // stride 0x3C
extern uint16 ext_numIntroRectangles
    asm("_ZN11CTheScripts32NumberOfIntroRectanglesThisFrameE");
extern char ext_garages[] asm("_ZN8CGarages8aGaragesE"); // 0xF4
extern uint16 ext_MI_PICKUP_CAMERA asm("MI_PICKUP_CAMERA");
extern uint16 ext_MI_HORSESHOE asm("MI_HORSESHOE");
extern uint16 ext_MI_OYSTER asm("MI_OYSTER");

// 0x4065F0, script12.cpp:2176 (decl INFERENSI). Opcodes
// 2300..2399; unimplemented ones return 0 untouched. Every
// implemented case returns 0.
int8 CRunningScript::ProcessCommands2300To2399(int32 commandId) {
    switch (commandId) {
    case 2301: // :2229 heat haze
        CollectParameters(1);
        CPostEffects::ScriptHeatHazeFXSwitch(P(0) != 0);
        return 0;
    case 2302: { // help text queued check
        auto* widget =
            reinterpret_cast<CWidgetHelpText*>(ext_widgets[0xA2]);
        UpdateCompareFlag(
            widget && widget->GetNumQueuedMessages() > 0);
        return 0;
    }
    case 2303: { // damaged weapon type check
        CollectParameters(2);
        CObject* object = GetObject(P(0));
        if (!object) {
            UpdateCompareFlag(0);
            return 0;
        }
        const int32 weapon = Field<int8>(object, 0x1AC);
        if ((P(1) | 1) == 0x39)
            UpdateCompareFlag(
                CDarkel::CheckDamagedWeaponType(weapon, P(1)) & 1);
        else
            UpdateCompareFlag(P(1) == weapon);
        return 0;
    }
    case 2304: { // :2254 clear object damaged-by byte
        CollectParameters(1);
        CObject* object = GetObject(P(0));
        if (object)
            Field<uint8>(object, 0x1AC) = 0xFF;
        return 0;
    }
    case 2305: { // :2289 pad byte +0x132 = P(1) == 0
        CollectParameters(2);
        Field<uint8>(CPad::GetPad(P(0)), 0x132) = P(1) == 0;
        return 0;
    }
    case 2308: { // :2309 hud colour rgba
        CollectParameters(1);
        const CRGBA colour =
            ext_HudColour.GetRGBA(static_cast<uint8>(P(0)));
        P(0) = colour.r;
        P(1) = colour.g;
        P(2) = colour.b;
        P(3) = colour.a;
        StoreParameters(4);
        return 0;
    }
    case 2309: { // :2378 lock object door / reset
        CollectParameters(2);
        CObject* object = GetObject(P(0));
        if (P(1) != 0) {
            object->LockDoor();
        } else {
            // Null object is dereferenced (quirk kept).
            Field<int32>(object, 0x74) = 0;
            Field<void*>(object, 0x78) = nullptr;
            Field<uint32>(object, 0x64) &= ~0xCu;
            using Fn = void (*)(void*, bool);
            VCall<Fn>(object, 0x28, true);
        }
        return 0;
    }
    case 2310: // :2395 object int +0xB0 (unchecked pool)
    case 2312: // :2433 object int +0xB4
        CollectParameters(2);
        Field<int32>(ObjectAt(P(0)),
                     commandId == 2310 ? 0xB0 : 0xB4) = P(1);
        return 0;
    case 2311: // :2419 object int +0xB0 read
    case 2313: // :2450 object int +0xB4 read
        CollectParameters(1);
        P(0) = Field<int32>(ObjectAt(P(0)),
                            commandId == 2311 ? 0xB0 : 0xB4);
        StoreParameters(1);
        return 0;
    case 2316: { // :2464 gang war specific zone
        char label[16];
        ReadTextLabelFromScript(label, 8);
        const int16 zone =
            static_cast<int16>(CTheZones::FindZoneByLabelAndReturnIndex(
                label, static_cast<eZoneType>(2)));
        CGangWars::SetSpecificZoneToTriggerGangWar(zone);
        return 0;
    }
    case 2317: // :2517 clear gang war zones
        CGangWars::ClearSpecificZonesToTriggerGangWar();
        return 0;
    case 2318: // :2526 set active menu item
        CollectParameters(2);
        CMenuSystem::SetActiveMenuItem(
            static_cast<uint8>(P(0)), static_cast<int8>(P(1)));
        return 0;
    case 2319: // :2533 streamed model not required
    case 2320: { // :2550 remove streamed model
        CollectParameters(1);
        auto* streamed =
            reinterpret_cast<CStreamedScripts*>(ext_streamedScripts);
        const int16 index =
            streamed->GetProperIndexFromIndexUsedByScript(
                static_cast<int16>(P(0)));
        P(0) = index;
        if (commandId == 2319)
            CStreaming::SetMissionDoesntRequireModel(index + 0x6676);
        else
            CStreaming::RemoveModel(index + 0x6676);
        return 0;
    }
    case 2322: { // :2568 message formatting
        CollectParameters(3);
        ext_bUseMessageFormatting = P(0) != 0;
        ext_messageCentre = static_cast<uint16>(P(1));
        ext_messageWidth = static_cast<uint16>(P(2));
        return 0;
    }
    case 2323: { // start streamed script
        CollectParameters(1);
        auto* streamed =
            reinterpret_cast<CStreamedScripts*>(ext_streamedScripts);
        const int16 index =
            streamed->GetProperIndexFromIndexUsedByScript(
                static_cast<int16>(P(0)));
        P(0) = index;
        CRunningScript* script =
            reinterpret_cast<CRunningScript*>(
                streamed->StartNewStreamedScript(index));
        ReadParametersForNewlyStartedScript(script);
        return 0;
    }
    case 2324: // :2616 collect and discard
    case 2366: // :3299 collect and discard
        CollectParameters(2);
        return 0;
    case 2325: // :2635 weather appropriate type
        CWeather::SetWeatherToAppropriateTypeNow();
        return 0;
    case 2326: { // :2646 object flags +0x1A4 bit 18
        CollectParameters(2);
        uint32& flags = Field<uint32>(ObjectAt(P(0)), 0x1A4);
        flags = P(1) != 0 ? (flags | 0x40000)
                          : (flags & ~0x40000u);
        return 0;
    }
    case 2327: { // :2653 switch audio zone
        char label[16];
        ReadTextLabelFromScript(label, 8);
        CollectParameters(1);
        CAudioZones::SwitchAudioZone(label, P(0) != 0);
        return 0;
    }
    case 2328: { // :2671 vehicle flags bit 4 / bit 41
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        // Null vehicle is dereferenced (quirk kept).
        uint64& flags = Field<uint64>(vehicle, 0x568);
        if (flags & (1ull << 41))
            flags &= ~(1ull << 4);
        else
            flags = P(1) != 0 ? (flags | (1ull << 4))
                              : (flags & ~(1ull << 4));
        return 0;
    }
    case 2329: // :2681 vehicle flags bit 6 (unchecked)
    case 2391: { // vehicle flags bit 50 (unchecked)
        CollectParameters(2);
        uint64& flags = Field<uint64>(VehicleAt(P(0)), 0x568);
        const uint64 bit = 1ull << (commandId == 2329 ? 6 : 50);
        flags = P(1) != 0 ? (flags | bit) : (flags & ~bit);
        return 0;
    }
    case 2330: // :2690 skip one variable operand
        GetPointerToScriptVariable(2);
        return 0;
    case 2332: { // ped using closest attractor
        CollectParameters(5);
        const CVector pos(F(0), F(1), F(2));
        const float radius = F(3);
        int32 model = P(4);
        char label[16];
        ReadTextLabelFromScript(label, 8);
        model = model == 0 ? -1 : UsedObjectModel(model);
        C2dEffect* outEffect = nullptr;
        CEntity* outEntity = nullptr;
        CAttractorScanner::GetClosestAttractorOfType(
            pos, radius, 5, model, label, false, nullptr, outEffect,
            outEntity);
        P(0) = -1;
        if (outEffect) {
            CPed* ped = GetPedAttractorManager()->GetPedUsingEffect(
                outEffect, outEntity);
            if (ped) {
                const std::size_t index =
                    (reinterpret_cast<uint8*>(ped) -
                     ext_pedPool->objects) /
                    0x9C8;
                P(0) = ext_pedPool->flags[index] |
                       (static_cast<int32>(index) << 8);
            }
        }
        StoreParameters(1);
        return 0;
    }
    case 2333: // :2720 switch roads off in area
    case 2334: { // :2785 switch ped roads off in area
        CollectParameters(6);
        const float x1 = std::fmin(F(0), F(3));
        const float x2 = std::fmax(F(0), F(3));
        const float y1 = std::fmin(F(1), F(4));
        const float y2 = std::fmax(F(1), F(4));
        const float z1 = std::fmin(F(2), F(5));
        const float z2 = std::fmax(F(2), F(5));
        if (commandId == 2333)
            ext_ThePaths.SwitchRoadsOffInArea(x1, x2, y1, y2, z1,
                                              z2, false, true,
                                              true);
        else
            ext_ThePaths.SwitchPedRoadsOffInArea(x1, x2, y1, y2, z1,
                                                 z2, false, true);
        return 0;
    }
    case 2335: // :2822 vehicle int +0xC0C read (unchecked)
        CollectParameters(1);
        P(0) = Field<int32>(VehicleAt(P(0)), 0xC0C);
        StoreParameters(1);
        return 0;
    case 2336: // :2860 camera vector track linear
    case 2358: { // camera vector move linear
        CollectParameters(8);
        CVector from(F(0), F(1), F(2));
        CVector to(F(3), F(4), F(5));
        auto* camera = reinterpret_cast<CCamera*>(ext_TheCamera);
        if (commandId == 2336)
            camera->VectorTrackLinear(
                &to, &from, static_cast<float>(P(6)), P(7) != 0);
        else
            camera->VectorMoveLinear(
                &to, &from, static_cast<float>(P(6)), P(7) != 0);
        return 0;
    }
    case 2338: // :2886 camera lerp fov
        CollectParameters(4);
        reinterpret_cast<CCamera*>(ext_TheCamera)
            ->LerpFOV(F(0), F(1), static_cast<float>(P(2)),
                      P(3) != 0);
        return 0;
    case 2339: // :2942 switch ambient planes
        CollectParameters(1);
        CPlane::SwitchAmbientPlanes(P(0) != 0);
        return 0;
    case 2340: // :2961 darkness filter
        CollectParameters(2);
        CPostEffects::ScriptDarknessFilterSwitch(P(0) != 0, P(1));
        return 0;
    case 2341: // :2971 camera initialise scriptable
        reinterpret_cast<CCamera*>(ext_TheCamera)
            ->InitialiseScriptableComponents();
        return 0;
    case 2342: { // streamed script byte +0x08 read
        CollectParameters(1);
        auto* streamed =
            reinterpret_cast<CStreamedScripts*>(ext_streamedScripts);
        const int16 index =
            streamed->GetProperIndexFromIndexUsedByScript(
                static_cast<int16>(P(0)));
        P(0) = Field<uint8>(
            ext_streamedScripts +
                static_cast<std::ptrdiff_t>(index) * 0x28,
            0x08);
        StoreParameters(1);
        return 0;
    }
    case 2344: // :2992 add script brain (ped)
    case 2345: { // :3051 add script brain (object)
        const bool object = commandId == 2345;
        CollectParameters(object ? 5 : 3);
        auto* streamed =
            reinterpret_cast<CStreamedScripts*>(ext_streamedScripts);
        const int16 index =
            streamed->GetProperIndexFromIndexUsedByScript(
                static_cast<int16>(P(0)));
        P(0) = index;
        auto* brains = reinterpret_cast<CScriptsForBrains*>(
            ext_scriptsForBrains);
        if (object)
            brains->AddNewScriptBrain(
                index, static_cast<int16>(UsedObjectModel(P(1))),
                static_cast<uint16>(P(2)), 1,
                static_cast<int8>(P(4)), F(3));
        else
            brains->AddNewScriptBrain(
                index, static_cast<int16>(P(1)),
                static_cast<uint16>(P(2)), 0, -1, -1.0f);
        return 0;
    }
    case 2347: { // :3068 ped group member handle
        CollectParameters(2);
        const int32 group =
            CTheScripts::GetActualScriptThingIndex(P(0), 8);
        auto* membership = reinterpret_cast<CPedGroupMembership*>(
            ext_pedGroups + group * 0x4A0 + 0x10);
        CPed* member = membership->GetMember(P(1));
        if (!member) {
            P(0) = -1;
        } else {
            const std::size_t index =
                (reinterpret_cast<uint8*>(member) -
                 ext_pedPool->objects) /
                0x9C8;
            P(0) = ext_pedPool->flags[index] |
                   (static_cast<int32>(index) << 8);
        }
        StoreParameters(1);
        return 0;
    }
    case 2350: { // :3124 water level at xy
        CollectParameters(3);
        float level;
        const bool found =
            P(2) == 0
                ? CWaterLevel::GetWaterLevelNoWaves(F(0), F(1),
                                                    0.0f, &level,
                                                    nullptr,
                                                    nullptr)
                : CWaterLevel::GetWaterLevel(F(0), F(1), 0.0f,
                                             &level, true,
                                             nullptr);
        if (!(found & 1))
            level = -1000.0f;
        SetF(0, level);
        StoreParameters(1);
        return 0;
    }
    case 2351: // :3186 camera byte +0xD23
    case 2352: // :3212 camera byte +0xD22
    case 2353: // :3220 camera byte +0xD21
    case 2365: // :3271 camera byte +0xD24
        CollectParameters(1);
        Field<uint8>(ext_TheCamera,
                     commandId == 2351   ? 0xD23
                     : commandId == 2352 ? 0xD22
                     : commandId == 2353 ? 0xD21
                                         : 0xD24) = P(0) != 0;
        return 0;
    case 2355: // camera time +0xCF4 reached check
    case 2356: { // camera time +0xC94 reached check
        const float when = Field<float>(
            ext_TheCamera, commandId == 2355 ? 0xCF4 : 0xC94);
        UpdateCompareFlag(
            when >= static_cast<float>(ext_timerMs));
        return 0;
    }
    case 2359: { // intro rectangle with text
        CollectParameters(4);
        const float x1 = F(0), y1 = F(1), x2 = F(2), y2 = F(3);
        char label[16];
        ReadLabelDummy(this, label);
        CollectParameters(1);
        const int32 number = P(0);
        const float scaleX =
            static_cast<float>(Field<int32>(ext_RsGlobal, 8)) /
            640.0f;
        const float scaleY =
            static_cast<float>(Field<int32>(ext_RsGlobal, 0xC)) /
            448.0f;
        char* rect = ext_introRectangles +
                     ext_numIntroRectangles * 0x3C;
        Field<int32>(rect, 0x00) = 2;
        Field<int16>(rect, 0x06) = -1;
        Field<float>(rect, 0x08) = x1 * scaleX;
        Field<float>(rect, 0x0C) = y1 * scaleY;
        Field<float>(rect, 0x10) = x2 * scaleX;
        Field<float>(rect, 0x14) = y2 * scaleY;
        Field<int32>(rect, 0x18) = 0;
        const CRGBA colour(0, 0, 0, 0xBE);
        Field<uint8>(rect, 0x1C) = colour.r;
        Field<uint8>(rect, 0x1D) = colour.g;
        Field<uint8>(rect, 0x1E) = colour.b;
        Field<uint8>(rect, 0x1F) = colour.a;
        std::strcpy(rect + 0x20, label);
        Field<uint8>(rect, 0x2A) = 0;
        Field<int32>(rect, 0x34) = 1;
        Field<int32>(rect, 0x38) = number;
        ext_numIntroRectangles++;
        return 0;
    }
    case 2361: { // attach entity to entity
        CollectParameters(8);
        CVehicle* vehicle = GetVehicle(P(0));
        CObject* object = GetObject(P(1));
        const float pi = 3.1415927f;
        reinterpret_cast<CPhysical*>(vehicle)
            ->AttachEntityToEntity(
                reinterpret_cast<CEntity*>(object),
                CVector(F(2), F(3), F(4)),
                CVector(F(5) * pi / 180.0f, F(6) * pi / 180.0f,
                        F(7) * pi / 180.0f));
        return 0;
    }
    case 2362: { // garage byte +0x52 bit 7
        char label[16];
        ReadTextLabelFromScript(label, 8);
        CollectParameters(1);
        const int16 index = CGarages::FindGarageIndex(label);
        if (index >= 0) {
            uint8& byte = Field<uint8>(
                ext_garages + index * 0xF4, 0x52);
            byte = P(0) != 0 ? (byte | 0x80) : (byte & ~0x80);
        }
        return 0;
    }
    case 2363: // ped qword +0x58C bit 32 (unchecked)
    case 2374: { // ped qword +0x58C bit 34 (unchecked)
        CollectParameters(2);
        uint64& flags = Field<uint64>(PedAt(P(0)), 0x58C);
        const uint64 bit = 1ull << (commandId == 2363 ? 32 : 34);
        flags = P(1) != 0 ? (flags | bit) : (flags & ~bit);
        return 0;
    }
    case 2368: { // :3361 ped group byte +0x08
        CollectParameters(2);
        const int32 group =
            CTheScripts::GetActualScriptThingIndex(P(0), 8);
        if (static_cast<uint32>(group) <= 7)
            Field<uint8>(ext_pedGroups + group * 0x4A0, 0x08) =
                P(1) != 0;
        return 0;
    }
    case 2369: { // :3392 searchlight clip byte
        CollectParameters(2);
        const int32 index =
            CTheScripts::GetActualScriptThingIndex(P(0), 2);
        if (index >= 0)
            Field<uint8>(ext_searchLightArray + index * 0x98,
                         0x01) = P(1) != 0;
        return 0;
    }
    case 2370: // :3409 has player bought check
        CollectParameters(1);
        UpdateCompareFlag(CShopping::HasPlayerBought(
                              static_cast<uint32>(P(0))) &
                          1);
        return 0;
    case 2372: { // :3440 camera in front of ped
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        reinterpret_cast<CCamera*>(ext_TheCamera)
            ->SetCameraDirectlyInFrontForFollowPed_ForAPed_CamOnAString(
                ped);
        return 0;
    }
    case 2373: // :3449 player byte +0x18C read
        CollectParameters(1);
        P(0) = Field<uint8>(
            ext_players +
                static_cast<std::ptrdiff_t>(P(0)) * 0x1D8,
            0x18C);
        StoreParameters(1);
        return 0;
    case 2375: { // :3503 ped say
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        P(0) = static_cast<int16>(ped->Say(
            static_cast<uint16>(P(1)), 0, 1.0f, 0, 0, 0));
        StoreParameters(1);
        return 0;
    }
    case 2376: // :3531 add explosion
        CollectParameters(5);
        CExplosion::AddExplosion(
            nullptr, nullptr, static_cast<eExplosionType>(P(3)),
            CVector(F(0), F(1), F(2)), 0, 1, F(4), 0);
        return 0;
    case 2377: { // :3561 attach mission audio to ped
        CollectParameters(2);
        CPed* ped = GetPed(P(1));
        ext_AudioEngine.AttachMissionAudioToPed(
            static_cast<uint8>(P(0) + 0xFF), ped);
        return 0;
    }
    case 2378: // :3574 pickup money per day
        CollectParameters(2);
        CPickups::UpdateMoneyPerDay(
            P(0), static_cast<uint16>(P(1)));
        return 0;
    case 2379: { // :3591 ped entry-exit name into variable
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        int32* var = GetPointerToScriptVariable(2);
        // Null ped is dereferenced (quirk kept).
        const char* name = Field<const char*>(ped, 0x970);
        if (name)
            std::strcpy(reinterpret_cast<char*>(var), name);
        else
            reinterpret_cast<char*>(var)[0] = '\0';
        return 0;
    }
    case 2380: { // :3605 ped entry-exit rectangle/heading
        CollectParameters(1);
        const int32 handle = P(0);
        CPed* ped = PedAt(handle);
        char* entryExit = Field<char*>(ped, 0x970);
        if (entryExit) {
            char* linked = Field<char*>(entryExit, 0x38);
            if (linked) {
                const float pi = 3.1415927f;
                P(0) = Field<int32>(entryExit, 0x20);
                P(1) = Field<int32>(entryExit, 0x24);
                P(2) = Field<int32>(entryExit, 0x28);
                SetF(3, Field<float>(entryExit, 0x2C) * pi /
                            180.0f);
            } else {
                SetF(0, (Field<float>(entryExit, 0x08) +
                         Field<float>(entryExit, 0x10)) *
                            0.5f);
                SetF(1, (Field<float>(entryExit, 0x0C) +
                         Field<float>(entryExit, 0x14)) *
                            0.5f);
                P(2) = Field<int32>(entryExit, 0x18);
                // Quirk: P(3) keeps the ped pool index here
                // (TERAMATI w10 at 0x407EF4).
                P(3) = static_cast<int32>(
                    static_cast<uint32>(handle) >> 8);
            }
        }
        StoreParameters(4);
        return 0;
    }
    case 2381: { // :3625 ped talking check
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        UpdateCompareFlag(
            static_cast<uint8>(ped->GetPedTalking()));
        return 0;
    }
    case 2382: { // :3645 disable ped speech
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        ped->DisablePedSpeech(static_cast<int16>(P(1)));
        return 0;
    }
    case 2383: { // :3661 enable ped speech
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        ped->EnablePedSpeech();
        return 0;
    }
    case 2384: // :3671 set up skip
        CollectParameters(4);
        CGameLogic::SetUpSkip(CVector(F(0), F(1), F(2)), F(3),
                              false, nullptr, false);
        return 0;
    case 2385: // :3694 clear skip
        CGameLogic::ClearSkip(false);
        return 0;
    case 2386: // :3736 preload beat track
        CollectParameters(1);
        ext_AudioEngine.PreloadBeatTrack(
            static_cast<int16>(P(0)));
        return 0;
    case 2387: // :3753 beat track status
        P(0) = ext_AudioEngine.GetBeatTrackStatus();
        StoreParameters(1);
        return 0;
    case 2388: // :3769 play preloaded beat track
        ext_AudioEngine.PlayPreloadedBeatTrack(0);
        return 0;
    case 2389: // :3784 stop beat track
        ext_AudioEngine.StopBeatTrack();
        return 0;
    case 2390: // :3801 max group members
        P(0) = CStats::FindMaxNumberOfGroupMembers();
        StoreParameters(1);
        return 0;
    case 2392: // create camera pickup
    case 2393: // create horseshoe pickup
    case 2394: { // create oyster pickup
        CollectParameters(3);
        uint16 model;
        uint8 type;
        if (commandId == 2392) {
            CStats::IncrementStat(232, 1.0f);
            model = ext_MI_PICKUP_CAMERA;
            type = 20;
        } else if (commandId == 2393) {
            CStats::IncrementStat(242, 1.0f);
            model = ext_MI_HORSESHOE;
            type = 3;
        } else {
            CStats::IncrementStat(244, 1.0f);
            model = ext_MI_OYSTER;
            type = 3;
        }
        float z = F(2);
        if (!(z > -100.0f))
            z = CWorld::FindGroundZForCoord(F(0), F(1)) + 0.5f;
        P(0) = CPickups::GenerateNewOne(
            CVector(F(0), F(1), z), model, type, 0, 0, false,
            nullptr);
        StoreParameters(1);
        return 0;
    }
    case 2395: { // object qword +0x28 bits 2/18 clear check
        CollectParameters(1);
        const uint64 flags =
            Field<uint64>(ObjectAt(P(0)), 0x28);
        UpdateCompareFlag((flags & 0x40004) == 0);
        return 0;
    }
    case 2396: { // add fx particle
        CollectParameters(12);
        RwV3d pos{F(0), F(1), F(2)};
        RwV3d dir{F(3), F(4), F(5)};
        FxPrtMult_c mult(F(6), F(7), F(8), F(9), F(10), 1.0f,
                         F(11));
        auto* system =
            Field<FxSystem_c*>(ext_g_fx, 0x40);
        system->AddParticle(&pos, &dir, 0.0f, &mult, -1.0f,
                            1.2f, 0.6f, 0);
        return 0;
    }
    case 2397: { // ped qword +0x58C bit 35 check
        CollectParameters(1);
        const uint64 flags = Field<uint64>(PedAt(P(0)), 0x58C);
        UpdateCompareFlag((flags >> 35) & 1);
        return 0;
    }
    case 2398: { // vehicle door status/open
        CollectParameters(4);
        CVehicle* vehicle = GetVehicle(P(0));
        const int32 door = P(1);
        const int32 status = P(2);
        const int32 open = P(3);
        // Null vehicle is dereferenced (quirk kept).
        if (door > 5) {
            char* doorObj =
                reinterpret_cast<char*>(vehicle) + 0x928;
            if (open >= 0)
                reinterpret_cast<CDoor*>(doorObj)
                    ->Open(static_cast<float>(open));
            Field<uint8>(doorObj, 0x0B) =
                static_cast<uint8>(status);
        } else {
            if (open >= 0)
                reinterpret_cast<CDoor*>(
                    reinterpret_cast<char*>(vehicle) +
                    door * 0x18 + 0x770)
                    ->Open(static_cast<float>(open));
            reinterpret_cast<CDamageManager*>(
                reinterpret_cast<char*>(vehicle) + 0x758)
                ->SetDoorStatus(static_cast<eDoors>(door),
                                static_cast<uint32>(status));
            reinterpret_cast<CAutomobile*>(vehicle)
                ->SetDoorDamage(static_cast<eDoors>(door),
                                false);
        }
        return 0;
    }
    case 2399: { // vehicle door int field read
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        const int32 door = P(1);
        char* doorObj = reinterpret_cast<char*>(vehicle) +
                        (door < 6 ? door * 0x18 + 0x770 : 0x928);
        P(0) = Field<int32>(doorObj, 0x0C);
        StoreParameters(1);
        return 0;
    }
    default:
        if (commandId < 2300 || commandId > 2399)
            return static_cast<int8>(0xFF);
        return 0;
    }
}

// ---- externals first used by the 2400 range / IsVec ----
class CHeli {
public:
    static void SwitchPoliceHelis(bool a);
};
class CTaskManager {
public:
    CTask* GetTaskSecondary(int32 slot) const;
};
class CTaskComplexFacial {
public:
    void SetRequest(int32 a, int32 b, int32 c, int32 d);
    void StopAll();
};
class CVehicle {
public:
    bool CanBeDeleted() const;
    int32 GetReplacementUpgrade(int32 slot);
    int32 GetRemapIndex();
    int32 GetUpgrade(int32 slot);
    int32 GetVehicleAppearance() const;
    bool IsLawEnforcementVehicle() const;
    CPed* PickRandomPassenger();
};
class CFireManager {
public:
    void ClearAllScriptFireFlags();
    void ExtinguishPoint(CVector pos, float radius);
};
class CKeyGen {
public:
    static uint32 GetUppercaseKey(const char* text);
};
class CCheckpoints {
public:
    static void SetHeading(uint32 checkpoint, float heading);
};
class CDecisionMakerTypes {
public:
    CDecisionMakerTypes();
    int32 CopyDecisionMaker(int32 from, int32 to, uint8 mission);
};
class CScriptResourceManager {
public:
    void AddToResourceManager(int32 ref, uint32 type,
                              CRunningScript* script);
};
class CLoadedCarGroup {
public:
    int32 PickRandomCar(bool a, bool b);
};
class CVehicleRecording {
public:
    static void ChangeCarPlaybackToUseAI(CVehicle* vehicle);
};
class CTaskSimpleHoldEntity {
public:
    void DropEntity(CPed* ped, bool a);
};
class FxManager_c {
public:
    void DestroyFxSystem(FxSystem_c* system);
};
struct RpAtomic;
struct RpClump;
using RpAtomicCallBack = RpAtomic* (*)(RpAtomic*, void*);
RpClump* RpClumpForAllAtomics(RpClump* clump,
                              RpAtomicCallBack callback, void* data);
RpAtomic* ext_SetAtomicRendererCB(RpAtomic* atomic, void* data)
    asm("_ZN15CClumpModelInfo19SetAtomicRendererCBEP8RpAtomicPv");
RpAtomic* ext_RenderFadingClumpCB(RpAtomic* atomic)
    asm("_ZN18CVisibilityPlugins19RenderFadingClumpCBEP8RpAtomic");

extern char ext_handlingManager[] asm("mod_HandlingManager");
extern uint8 ext_onlyCreateRandomGangMembers
    asm("_ZN11CPopulation30m_bOnlyCreateRandomGangMembersE");
extern uint8 ext_dontCreateRandomCops
    asm("_ZN11CPopulation23m_bDontCreateRandomCopsE");
extern char ext_appropriateLoadedCars[]
    asm("_ZN11CPopulation23m_AppropriateLoadedCarsE");
extern uint8 ext_nightVision asm("_ZN12CPostEffects14m_bNightVisionE");
extern char ext_scriptEffectSystemArray[]
    asm("_ZN11CTheScripts23ScriptEffectSystemArrayE"); // stride 0x10
extern char ext_scriptCheckpointArray[]
    asm("_ZN11CTheScripts21ScriptCheckpointArrayE"); // stride 0x10
extern FxManager_c ext_g_fxMan asm("g_fxMan");
extern CFireManager ext_gFireManager asm("gFireManager");
extern float ext_gunShotSenseRange
    asm("_ZN13CEventGunShot29ms_fGunShotSenseRangeForRiot2E");
extern CDecisionMakerTypes* ext_pPedDecisionTypes
    asm("_ZN19CDecisionMakerTypes19m_pPedDecisionTypesE");
extern char ext_scriptResourceManager[]
    asm("_ZN11CTheScripts21ScriptResourceManagerE");
extern int32 ext_bDrawCrossHair asm("_ZN11CTheScripts14bDrawCrossHairE");
extern uint8 ext_radarShowBlipOnAllLevels
    asm("_ZN11CTheScripts24RadarShowBlipOnAllLevelsE");
extern uint8 ext_hideAllFrontEndMapBlips
    asm("_ZN11CTheScripts23HideAllFrontEndMapBlipsE");
extern uint8 ext_bMiniGameInProgress
    asm("_ZN11CTheScripts19bMiniGameInProgressE");
extern uint8 ext_bDisplayNonMiniGameHelpMessages
    asm("_ZN11CTheScripts31bDisplayNonMiniGameHelpMessagesE");
extern int32 ext_forceRandomCarModel
    asm("_ZN11CTheScripts19ForceRandomCarModelE");
extern uint8 ext_bAddNextMessageToPreviousBriefs
    asm("_ZN11CTheScripts31bAddNextMessageToPreviousBriefsE");
extern uint8 ext_bScriptDontDisplayVehicleName
    asm("_ZN4CHud29bScriptDontDisplayVehicleNameE");
extern uint8 ext_bScriptDontDisplayAreaName
    asm("_ZN4CHud26bScriptDontDisplayAreaNameE");
extern uint8 ext_playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern char ext_vtableSetCharIgnoreWeaponRangeFlag[]
    asm("_ZTV39CTaskSimpleSetCharIgnoreWeaponRangeFlag");

namespace {
// Set/clear one bit of the qword at base+off (bfi in the
// original).
void SetBit64(void* base, std::size_t off, int32 bit, bool value) {
    uint64& flags = Field<uint64>(base, off);
    const uint64 mask = 1ull << bit;
    flags = value ? (flags | mask) : (flags & ~mask);
}
// Handle of a pool element pointer (flags[index] | index<<8),
// as computed by the magic-division sequence in the original.
int32 PoolHandle(PoolView* pool, const void* element,
                 int32 stride) {
    const std::size_t index =
        (static_cast<const uint8*>(element) - pool->objects) /
        static_cast<std::size_t>(stride);
    return pool->flags[index] | (static_cast<int32>(index) << 8);
}
} // namespace

// 0x407F7C, script12.cpp:4070 (decl INFERENSI). Opcodes
// 2400..2499; unimplemented ones (2402, 2403, 2425, 2430,
// 2431, 2447, 2448, 2451, 2457, 2469, 2481) return 0
// untouched, and 2441 returns 0xFF like an out-of-range id
// (TERAMATI: it shares the range-check target 0x408A20).
int8 CRunningScript::ProcessCommands2400To2499(int32 commandId) {
    switch (commandId) {
    case 2400: // :4099 pad byte +0x133 = P(1) == 0
    case 2450: { // :5189 pad byte +0x131 = P(1) == 0
        CollectParameters(2);
        CPad* pad = CPad::GetPad(P(0));
        Field<uint8>(pad, commandId == 2400 ? 0x133 : 0x131) =
            P(1) == 0;
        return 0;
    }
    case 2401: // :4120 ped qword +0x58C bit 36 (unchecked)
    case 2434: // :4896 ped bit 39 = P(1) & 1
    case 2471: // :5567 ped bit 42
    case 2485: // :5818 ped bit 44
    case 2486: { // :5832 ped bit 43
        CollectParameters(2);
        const int32 bit = commandId == 2401   ? 36
                          : commandId == 2434 ? 39
                          : commandId == 2471 ? 42
                          : commandId == 2485 ? 44
                                              : 43;
        SetBit64(PedAt(P(0)), 0x58C, bit,
                 commandId == 2434 ? (P(1) & 1) != 0 : P(1) != 0);
        return 0;
    }
    case 2404: { // :4165 create menu (type 1)
        char title[16];
        ReadLabelDummy(this, title);
        CollectParameters(7);
        const float scaleX =
            static_cast<float>(Field<int32>(ext_RsGlobal, 8)) /
            640.0f;
        const float scaleY =
            static_cast<float>(Field<int32>(ext_RsGlobal, 0xC)) /
            448.0f;
        // Quirk kept: the third float is scaled by scaleY too
        // (TERAMATI fmul s2, s2, s3 at 0x408144).
        P(0) = CMenuSystem::CreateNewMenu(
            1, title, F(0) * scaleX, F(1) * scaleY, F(2) * scaleY,
            static_cast<uint8>(P(3)), static_cast<uint8>(P(4)),
            static_cast<uint8>(P(5)), static_cast<uint8>(P(6)));
        StoreParameters(1);
        return 0;
    }
    case 2405: { // :4200 ped swimming check (unchecked)
        CollectParameters(1);
        CPedIntelligence* intel =
            Field<CPedIntelligence*>(PedAt(P(0)), 0x538);
        UpdateCompareFlag(intel->GetTaskSwim() != nullptr);
        return 0;
    }
    case 2406: { // :4227 swim task int16 +0x12 read
        CollectParameters(1);
        CPedIntelligence* intel =
            Field<CPedIntelligence*>(PedAt(P(0)), 0x538);
        // Null swim task is dereferenced (quirk kept).
        P(0) = Field<int16>(intel->GetTaskSwim(), 0x12);
        StoreParameters(1);
        return 0;
    }
    case 2407: { // :4250 facial task request
        CollectParameters(2);
        CPedIntelligence* intel =
            Field<CPedIntelligence*>(PedAt(P(0)), 0x538);
        auto* taskMgr = reinterpret_cast<CTaskManager*>(
            reinterpret_cast<char*>(intel) + 0x8);
        reinterpret_cast<CTaskComplexFacial*>(
            taskMgr->GetTaskSecondary(3))
            ->SetRequest(7, P(1), -1, 0);
        return 0;
    }
    case 2408: { // :4264 facial task stop all
        CollectParameters(1);
        CPedIntelligence* intel =
            Field<CPedIntelligence*>(PedAt(P(0)), 0x538);
        auto* taskMgr = reinterpret_cast<CTaskManager*>(
            reinterpret_cast<char*>(intel) + 0x8);
        reinterpret_cast<CTaskComplexFacial*>(
            taskMgr->GetTaskSecondary(3))
            ->StopAll();
        return 0;
    }
    case 2409: { // :4277 vehicle flags bit 10 check (unchecked)
        CollectParameters(1);
        const uint32 flags = Field<uint32>(VehicleAt(P(0)), 0x568);
        UpdateCompareFlag((flags >> 10) & 1);
        return 0;
    }
    case 2410: // :4290 switch police helis
        CollectParameters(1);
        CHeli::SwitchPoliceHelis(P(0) != 0);
        return 0;
    case 2411: // :4302 store vehicle mods
        CShopping::StoreVehicleMods();
        return 0;
    case 2412: // :4309 restore vehicle mods
        CShopping::RestoreVehicleMods();
        return 0;
    case 2413: { // :4316 vehicle upgrade slot read
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        const uint32 slot = static_cast<uint32>(P(1));
        if (slot > 16) {
            P(0) = -1;
            StoreParameters(1);
            return 0;
        }
        // Slot map TERAMATI from the inner jump table at
        // 0x7420CC: plain GetUpgrade, GetUpgrade with a
        // fallback slot when the first reads -1, and
        // GetReplacementUpgrade; slot 11 stores the -1 the
        // range check left in w0 without any call.
        int32 result;
        switch (slot) {
        case 0: result = vehicle->GetUpgrade(0); break;
        case 1:
            result = vehicle->GetUpgrade(1);
            if (result == -1)
                result = vehicle->GetUpgrade(2);
            break;
        case 2: result = vehicle->GetUpgrade(6); break;
        case 3:
            result = vehicle->GetUpgrade(8);
            if (result == -1)
                result = vehicle->GetUpgrade(9);
            break;
        case 4: result = vehicle->GetUpgrade(10); break;
        case 5: result = vehicle->GetUpgrade(11); break;
        case 6: result = vehicle->GetUpgrade(12); break;
        case 7: result = vehicle->GetUpgrade(14); break;
        case 8: result = vehicle->GetUpgrade(15); break;
        case 9: result = vehicle->GetUpgrade(16); break;
        case 10: result = vehicle->GetUpgrade(17); break;
        case 11: result = -1; break;
        case 12: result = vehicle->GetReplacementUpgrade(2); break;
        case 13: result = vehicle->GetReplacementUpgrade(19); break;
        case 14: result = vehicle->GetReplacementUpgrade(12); break;
        case 15: result = vehicle->GetReplacementUpgrade(13); break;
        default: result = vehicle->GetReplacementUpgrade(20); break;
        }
        P(0) = result;
        StoreParameters(1);
        return 0;
    }
    case 2414: // :4421 handling flags bit 25 check (unchecked)
    case 2415: { // :4438 handling flags bit 26 check
        CollectParameters(1);
        const int16 model = Field<int16>(VehicleAt(P(0)), 0x32);
        void* info = ext_modelInfoPtrs[model];
        const uint8 handling = Field<uint8>(info, 0x7A);
        const uint32 flags = Field<uint32>(
            ext_handlingManager + handling * 0xE0, 0xE4);
        UpdateCompareFlag((flags >> (commandId == 2414 ? 25 : 26)) &
                          1);
        return 0;
    }
    case 2416: // :4455 force death restart
        CGameLogic::ForceDeathRestart();
        return 0;
    case 2417: // :4462 sync water
        CWaterLevel::SyncWater();
        return 0;
    case 2418: { // :4469 set char coordinates (checked ped)
        CollectParameters(4);
        CPed* ped = GetPed(P(0));
        SetCharCoordinates(ped, F(1), F(2), F(3), true, false);
        return 0;
    }
    case 2419: { // :4486 script thing index range check
        CollectParameters(1);
        const int32 index =
            CTheScripts::GetActualScriptThingIndex(P(0), 5);
        UpdateCompareFlag(static_cast<uint32>(index) < 0x3C);
        return 0;
    }
    case 2420: // :4501 reset stuff upon resurrection
        CGameLogic::ResetStuffUponResurrection();
        return 0;
    case 2421: { // :4509 law enforcement vehicle check
        CollectParameters(1);
        CVehicle* vehicle = GetVehicle(P(0));
        if (vehicle->IsLawEnforcementVehicle() & 0xFF) {
            UpdateCompareFlag(1);
            return 0;
        }
        // Null vehicle is dereferenced here (quirk kept).
        const int16 model = Field<int16>(vehicle, 0x32);
        UpdateCompareFlag(model == 0x197 || model == 0x220 ||
                          model == 0x1A0);
        return 0;
    }
    case 2422: { // :4540 destroy script effect system
        CollectParameters(1);
        const int32 ref = P(0);
        const int32 index =
            CTheScripts::GetActualScriptThingIndex(ref, 1);
        if (index >= 0) {
            void* system = Field<void*>(
                ext_scriptEffectSystemArray + index * 0x10, 0x8);
            if (system) {
                ext_g_fxMan.DestroyFxSystem(
                    static_cast<FxSystem_c*>(system));
                CTheScripts::RemoveScriptEffectSystem(ref);
                if (IsThisAMissionScript)
                    reinterpret_cast<CMissionCleanup*>(
                        ext_missionCleanUp)
                        ->RemoveEntityFromList(ref, 4);
            }
        }
        return 0;
    }
    case 2423: { // :4572 object in brain activation range check
        CollectParameters(1);
        CObject* object = GetObject(P(0));
        if (!object) {
            UpdateCompareFlag(0);
            return 0;
        }
        void* playerPed = Field<void*>(
            ext_players + ext_playerInFocus * 0x1D8, 0x00);
        if (!playerPed) {
            UpdateCompareFlag(0);
            return 0;
        }
        const CVector centre =
            FindPlayerCentreOfWorld(ext_playerInFocus);
        auto* brains = reinterpret_cast<CScriptsForBrains*>(
            ext_scriptsForBrains);
        UpdateCompareFlag(
            brains->IsObjectWithinBrainActivationRange(object,
                                                       centre) &
            0xFF);
        return 0;
    }
    case 2424: { // :4599 copy decision maker
        CollectParameters(1);
        const int32 from =
            P(0) == -1
                ? -1
                : CTheScripts::GetActualScriptThingIndex(P(0), 7);
        const int32 peek = CollectNextParameterWithoutIncreasingPC();
        int32 ref;
        if (CTheScripts::GetActualScriptThingIndex(peek, 7) != -1) {
            ref = peek;
        } else {
            if (!ext_pPedDecisionTypes) {
                void* mem = operator new(0xF1C0);
                ext_pPedDecisionTypes =
                    new (mem) CDecisionMakerTypes();
            }
            const int32 copied =
                ext_pPedDecisionTypes->CopyDecisionMaker(
                    from, 0, IsThisAMissionScript);
            ref = static_cast<int32>(
                CTheScripts::GetNewUniqueScriptThingIndex(copied,
                                                          7));
            P(0) = ref;
            if (IsThisAMissionScript) {
                reinterpret_cast<CMissionCleanup*>(ext_missionCleanUp)
                    ->AddEntityToList(ref, 9);
                ref = P(0);
            }
        }
        P(0) = ref;
        reinterpret_cast<CScriptResourceManager*>(
            ext_scriptResourceManager)
            ->AddToResourceManager(ref, 3, this);
        StoreParameters(1);
        return 0;
    }
    case 2426: { // :4688 report mission audio event at position
        CollectParameters(4);
        CVector pos(F(0), F(1), F(2));
        ext_AudioEngine.ReportMissionAudioEvent(
            static_cast<uint16>(P(3)), pos);
        return 0;
    }
    case 2427: { // :4776 report mission audio event for object
        CollectParameters(2);
        CObject* object = GetObject(P(0));
        ext_AudioEngine.ReportMissionAudioEvent(
            static_cast<uint16>(P(1)), object);
        return 0;
    }
    case 2428: { // :4792 attach mission audio to object
        CollectParameters(2);
        CObject* object = GetObject(P(1));
        ext_AudioEngine.AttachMissionAudioToObject(
            static_cast<uint8>(P(0) + 0xFF), object);
        return 0;
    }
    case 2429: { // :4808 model info byte +0x658 read (unchecked)
        CollectParameters(1);
        const int16 model = Field<int16>(VehicleAt(P(0)), 0x32);
        void* info = ext_modelInfoPtrs[model];
        P(0) = Field<uint8>(info, 0x658);
        StoreParameters(1);
        return 0;
    }
    case 2432: { // :4864 extinguish point
        CollectParameters(4);
        ext_gFireManager.ExtinguishPoint(CVector(F(0), F(1), F(2)),
                                         F(3));
        return 0;
    }
    case 2433: { // :4882 vehicle byte +0x771 bit 0 check
        CollectParameters(1);
        const uint8 byte = Field<uint8>(VehicleAt(P(0)), 0x771);
        UpdateCompareFlag(byte & 1);
        return 0;
    }
    case 2435: // :4910 only create random gang members
        CollectParameters(1);
        ext_onlyCreateRandomGangMembers = P(0) == 0;
        return 0;
    case 2436: { // :4926 object model read (unchecked)
        CollectParameters(1);
        P(0) = Field<int16>(ObjectAt(P(0)), 0x32);
        StoreParameters(1);
        return 0;
    }
    case 2437: { // :4950 nearest object of type into ped field
        CollectParameters(7);
        const float x = F(0), y = F(1);
        float z = F(2);
        const float radius = F(3);
        const int32 model = UsedObjectModel(P(4));
        const int32 keep = P(5);
        const int32 pedHandle = P(6);
        if (!(z > -100.0f))
            z = CWorld::FindGroundZForCoord(x, y);
        CVector pos(x, y, z);
        int16 count = 0;
        CEntity* entities[16];
        CWorld::FindObjectsOfTypeInRange(
            static_cast<uint32>(model), pos, radius, true, &count,
            16, entities, true, false, false, true, true);
        CEntity* best = nullptr;
        float bestDist = radius + radius;
        for (int32 i = 0; i < count; i++) {
            CEntity* entity = entities[i & 0xFFFF];
            const CVector& epos = PosRef(entity);
            const float dx = epos.x - x;
            const float dy = epos.y - y;
            const float dz = epos.z - z;
            const float dist = std::sqrt(std::fmaf(
                dz, dz, std::fmaf(dx, dx, dy * dy)));
            const bool closer = dist < bestDist;
            bestDist = std::fmin(dist, bestDist);
            if (closer)
                best = entity;
        }
        if (!best)
            return 0;
        CPed* ped = GetPed(pedHandle);
        // Null ped is dereferenced (quirk kept); P(5) != 0
        // clears the field instead of storing (TERAMATI csel).
        Field<void*>(ped, 0x180) = keep != 0 ? nullptr
                                             : static_cast<void*>(best);
        return 0;
    }
    case 2438: // :5020 clear all script fire flags
        ext_gFireManager.ClearAllScriptFireFlags();
        return 0;
    case 2439: { // :5027 vehicle ptr +0x558 handle read
        CollectParameters(1);
        void* other = Field<void*>(VehicleAt(P(0)), 0x558);
        if (!other || (Field<uint8>(other, 0x5A) & 7) != 2) {
            P(0) = -1;
        } else {
            P(0) = PoolHandle(ext_vehiclePool, other, 0xC68);
        }
        StoreParameters(1);
        return 0;
    }
    case 2440: { // :5050 vehicle remap index read
        CollectParameters(1);
        CVehicle* vehicle = GetVehicle(P(0));
        P(0) = vehicle->GetRemapIndex();
        StoreParameters(1);
        return 0;
    }
    case 2441: // shares the out-of-range target (TERAMATI)
        return static_cast<int8>(0xFF);
    case 2442: // :5067 gun shot sense range
        CollectParameters(1);
        ext_gunShotSenseRange = F(0);
        return 0;
    case 2443: // :5079 concatenate variables (limit 15)
    case 2444: { // concatenate variables (limit 7)
        int32* var1 = GetPointerToScriptVariable(2);
        int32* var2 = GetPointerToScriptVariable(2);
        const std::size_t len =
            std::strlen(reinterpret_cast<char*>(var1)) +
            std::strlen(reinterpret_cast<char*>(var2));
        const std::size_t limit = commandId == 2443 ? 15 : 7;
        if (len <= limit) {
            int32* out = GetPointerToScriptVariable(2);
            std::strcpy(reinterpret_cast<char*>(out),
                        reinterpret_cast<char*>(var1));
            std::strcat(reinterpret_cast<char*>(out),
                        reinterpret_cast<char*>(var2));
        }
        return 0;
    }
    case 2445: { // :5112 moving collision offset read
        CollectParameters(1);
        CVehicle* vehicle = GetVehicle(P(0));
        SetF(0, reinterpret_cast<CAutomobile*>(vehicle)
                    ->GetMovingCollisionOffset());
        StoreParameters(1);
        return 0;
    }
    case 2446: { // :5130 set entry exit flag by name
        char label[16];
        ReadTextLabelFromScript(label, 8);
        CollectParameters(2);
        CEntryExitManager::SetEntryExitFlag(
            label, static_cast<uint32>(P(0)), P(1) != 0);
        return 0;
    }
    case 2449: { // :5175 pause beat track
        CollectParameters(1);
        ext_AudioEngine.PauseBeatTrack(static_cast<uint8>(P(0)));
        return 0;
    }
    case 2452: { // :5232 mark road node as dont wander
        CollectParameters(3);
        ext_ThePaths.MarkRoadNodeAsDontWander(F(0), F(1), F(2));
        return 0;
    }
    case 2453: // :5246 unmark all road nodes
        ext_ThePaths.UnMarkAllRoadNodesAsDontWander();
        return 0;
    case 2454: { // :5252 checkpoint heading
        CollectParameters(2);
        const int32 index =
            CTheScripts::GetActualScriptThingIndex(P(0), 3);
        if (index >= 0) {
            void* checkpoint = Field<void*>(
                ext_scriptCheckpointArray + index * 0x10, 0x8);
            if (checkpoint)
                CCheckpoints::SetHeading(
                    Field<uint32>(checkpoint, 0x4), F(1));
        }
        return 0;
    }
    case 2455: // :5274 set stat value 228 from int parameter
        CollectParameters(1);
        CStats::SetStatValue(228, static_cast<float>(P(0)));
        return 0;
    case 2456: // :5285 increment stat 224 from int parameter
        CollectParameters(1);
        CStats::IncrementStat(224, static_cast<float>(P(0)));
        return 0;
    case 2458: { // :5320 vehicle bits +0x28.0 / +0x64.1 (unchecked)
        CollectParameters(2);
        CVehicle* vehicle = VehicleAt(P(0));
        SetBit64(vehicle, 0x28, 0, P(1) != 0);
        uint32& flags = Field<uint32>(vehicle, 0x64);
        flags = P(1) != 0 ? (flags | 0x2) : (flags & ~0x2u);
        return 0;
    }
    case 2459: { // :5345 change car playback to use AI
        CollectParameters(1);
        CVehicle* vehicle = GetVehicle(P(0));
        CVehicleRecording::ChangeCarPlaybackToUseAI(vehicle);
        return 0;
    }
    case 2460: { // :5362 camera add shake simple
        CollectParameters(3);
        reinterpret_cast<CCamera*>(ext_TheCamera)
            ->AddShakeSimple(F(1), P(0), F(2));
        return 0;
    }
    case 2461: // :5379 night vision check
        UpdateCompareFlag(ext_nightVision);
        return 0;
    case 2462: // :5388 dont create random cops
        CollectParameters(1);
        ext_dontCreateRandomCops = P(0) == 0;
        return 0;
    case 2463: { // :5406 ped bit 41 / ignore weapon range task
        CollectParameters(2);
        if (P(0) == -1) {
            void* mem = CTask::operator new(0x18);
            auto* task = new (mem) CTaskSimple();
            Field<void*>(task, 0) =
                ext_vtableSetCharIgnoreWeaponRangeFlag + 0x10;
            Field<uint8>(task, 0x10) = static_cast<uint8>(P(1));
            GivePedScriptedTask(-1, task, 0x99F);
        } else {
            SetBit64(PedAt(P(0)), 0x58C, 41, (P(1) & 1) != 0);
        }
        return 0;
    }
    case 2464: // :5435 script task pick up object
        ScriptTaskPickUpObject(0x9A0);
        return 0;
    case 2465: { // :5445 drop held entity
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        const int32 flag = P(1);
        // Null ped is dereferenced (quirk kept).
        CPedIntelligence* intel =
            Field<CPedIntelligence*>(ped, 0x538);
        auto* taskMgr = reinterpret_cast<CTaskManager*>(
            reinterpret_cast<char*>(intel) + 0x8);
        if (!taskMgr->GetTaskSecondary(0))
            return 0;
        CTask* task = taskMgr->GetTaskSecondary(0);
        using TypeFn = int32 (*)(void*);
        if (VCall<TypeFn>(task, 0x28) != 0x133)
            return 0;
        task = taskMgr->GetTaskSecondary(0);
        reinterpret_cast<CTaskSimpleHoldEntity*>(task)->DropEntity(
            ped, flag != 0);
        using Fn = void (*)(void*, CPed*, int32, void*);
        VCall<Fn>(task, 0x38, ped, 1, nullptr);
        return 0;
    }
    case 2466: { // :5477 clean up object / fading clump
        CollectParameters(1);
        const int32 handle = P(0);
        CObject* object = GetObject(handle);
        CTheScripts::CleanUpThisObject(object);
        if (object) {
            void* clump = Field<void*>(object, 0x20);
            if (clump)
                RpClumpForAllAtomics(
                    static_cast<RpClump*>(clump),
                    &ext_SetAtomicRendererCB,
                    reinterpret_cast<void*>(
                        &ext_RenderFadingClumpCB));
            Field<uint32>(object, 0x1A4) |= 0x400000;
        }
        if (IsThisAMissionScript)
            reinterpret_cast<CMissionCleanup*>(ext_missionCleanUp)
                ->RemoveEntityFromList(handle, 3);
        return 0;
    }
    case 2467: // :5511 draw cross hair (int32 store, TERAMATI)
        CollectParameters(1);
        ext_bDrawCrossHair = P(0) != 0;
        return 0;
    case 2468: { // :5531 set up conversation node (3 labels)
        char label1[16], label2[16], label3[16];
        ReadTextLabelFromScript(label1, 8);
        ReadTextLabelFromScript(label2, 8);
        ReadTextLabelFromScript(label3, 8);
        CollectParameters(3);
        CConversations::SetUpConversationNode(label1, label2,
                                              label3, P(0), P(1),
                                              P(2));
        return 0;
    }
    case 2470: // :5558 radar show blip on all levels
        CollectParameters(1);
        ext_radarShowBlipOnAllLevels = P(0) != 0;
        return 0;
    case 2472: { // :5583 ped byte +0x930 == 2 check
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        if (!ped || !(Field<uint8>(ped, 0x585) & 0x80)) {
            UpdateCompareFlag(0);
            return 0;
        }
        UpdateCompareFlag(Field<uint8>(ped, 0x930) == 2);
        return 0;
    }
    case 2473: { // :5612 uppercase key of label
        char label[16];
        ReadTextLabelFromScript(label, 15);
        P(0) = static_cast<int32>(CKeyGen::GetUppercaseKey(label));
        StoreParameters(1);
        return 0;
    }
    case 2474: { // :5624 set up conversation node (1 label)
        char label[16];
        ReadTextLabelFromScript(label, 8);
        CollectParameters(1);
        CConversations::SetUpConversationNode(label, nullptr,
                                              nullptr, P(0), 0, 0);
        return 0;
    }
    case 2475: { // :5633 random passenger say
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        CPed* passenger = vehicle->PickRandomPassenger();
        if (passenger)
            passenger->Say(static_cast<uint16>(P(1)), 0, 1.0f, 0,
                           0, 0);
        return 0;
    }
    case 2476: // :5653 hide all front end map blips
        CollectParameters(1);
        ext_hideAllFrontEndMapBlips = P(0) != 0;
        return 0;
    case 2477: { // :5662 camera int +0xB8 (4 ignored)
        CollectParameters(1);
        if (P(0) != 4)
            Field<int32>(ext_TheCamera, 0xB8) = P(0);
        return 0;
    }
    case 2478: { // :5677 ped ptr +0x708 int +0x734 == 6 check
        CollectParameters(1);
        CPed* ped = PedAt(P(0));
        if (!(Field<uint8>(ped, 0x585) & 1)) {
            UpdateCompareFlag(0);
            return 0;
        }
        void* other = Field<void*>(ped, 0x708);
        UpdateCompareFlag(Field<int32>(other, 0x734) == 6);
        return 0;
    }
    case 2479: { // :5702 set up skip (bool true)
        CollectParameters(4);
        CGameLogic::SetUpSkip(CVector(F(0), F(1), F(2)), F(3),
                              true, nullptr, false);
        return 0;
    }
    case 2480: { // :5719 vehicle flags bit 53 (unchecked)
        CollectParameters(2);
        SetBit64(VehicleAt(P(0)), 0x568, 53, P(1) != 0);
        return 0;
    }
    case 2482: { // :5743 pick random car model + type
        CollectParameters(1);
        const int32 model =
            reinterpret_cast<CLoadedCarGroup*>(
                ext_appropriateLoadedCars)
                ->PickRandomCar(false, P(0) != 0);
        P(0) = model;
        P(1) = model == -1
                   ? -1
                   : Field<int8>(ext_modelInfoPtrs[model], 0x7D);
        StoreParameters(2);
        return 0;
    }
    case 2483: { // :5778 vehicle int +0x684 read (unchecked)
        CollectParameters(1);
        P(0) = Field<int32>(VehicleAt(P(0)), 0x684);
        StoreParameters(1);
        return 0;
    }
    case 2484: { // :5795 set entry exit flag nearest
        CollectParameters(5);
        const CVector2D pos{F(0), F(1)};
        const int32 index =
            CEntryExitManager::FindNearestEntryExit(pos, F(2), -1);
        CEntryExitManager::SetEntryExitFlagWithIndex(
            index, static_cast<uint32>(P(3)), P(4) != 0);
        return 0;
    }
    case 2487: { // :5847 zone info flag bit 7
        char label[16];
        ReadTextLabelFromScript(label, 8);
        CollectParameters(1);
        const int16 zone = static_cast<int16>(
            CTheZones::FindZoneByLabelAndReturnIndex(
                label, static_cast<eZoneType>(2)));
        if (zone >= 0) {
            const uint16 infoIndex = Field<uint16>(
                ext_navigationZoneArray + zone * 0x20, 0x1C);
            char* info = ext_zoneInfoArray + infoIndex * 0x11;
            uint16 flags;
            std::memcpy(&flags, info + 0xF, 2);
            flags = static_cast<uint16>(
                (flags & ~0x80) | ((P(0) & 1) << 7));
            std::memcpy(info + 0xF, &flags, 2);
        }
        return 0;
    }
    case 2488: { // :5875 add blood
        CollectParameters(8);
        CVector pos(F(0), F(1), F(2));
        CVector dir(F(3), F(4), F(5));
        const float amount = Field<float>(PedAt(P(7)), 0x188);
        reinterpret_cast<Fx_c*>(ext_g_fx)->AddBlood(pos, dir, P(6), amount);
        return 0;
    }
    case 2489: // :5900 dont display vehicle name
        CollectParameters(1);
        ext_bScriptDontDisplayVehicleName = P(0) == 0;
        return 0;
    case 2490: // :5915 dont display area name
        CollectParameters(1);
        ext_bScriptDontDisplayAreaName = P(0) == 0;
        return 0;
    case 2491: { // :5930 vehicle door status check
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        // Null vehicle: damage manager at 0x758 (quirk kept).
        auto* damage = reinterpret_cast<CDamageManager*>(
            reinterpret_cast<char*>(vehicle) + 0x758);
        UpdateCompareFlag(
            damage->GetDoorStatus(static_cast<eDoors>(P(1))) != 0);
        return 0;
    }
    case 2492: { // :5950 set char coordinates (checked ped)
        CollectParameters(4);
        CPed* ped = GetPed(P(0));
        SetCharCoordinates(ped, F(1), F(2), F(3), false, false);
        return 0;
    }
    case 2493: { // :5967 mini game in progress
        CollectParameters(1);
        const uint8 on = P(0) != 0;
        Field<uint8>(this, 0x118) = on;
        ext_bMiniGameInProgress = on;
        ext_bDisplayNonMiniGameHelpMessages = P(0) == 0;
        return 0;
    }
    case 2494: // :5987 mini game in progress check
        UpdateCompareFlag(ext_bMiniGameInProgress);
        return 0;
    case 2495: // :5995 force random car model
        CollectParameters(1);
        ext_forceRandomCarModel = P(0);
        return 0;
    case 2496: { // :6010 find vehicle in angled area
        CollectParameters(6);
        const float x1 = F(0), y1 = F(1), x2 = F(2), y2 = F(3);
        const float depth = F(4);
        const int32 model = P(5);
        PoolView* pool = ext_vehiclePool;
        int32 handle = -1;
        for (int32 i = pool->size - 1; i >= 0; i--) {
            if (static_cast<int8>(pool->flags[i]) < 0)
                continue;
            CVehicle* vehicle = reinterpret_cast<CVehicle*>(
                pool->objects + i * 0xC68);
            if (!vehicle)
                continue;
            const int32 appearance =
                vehicle->GetVehicleAppearance();
            if (appearance != 1 &&
                vehicle->GetVehicleAppearance() != 2)
                continue;
            if (model >= 0 && model != Field<int16>(vehicle, 0x32))
                continue;
            if (!(vehicle->CanBeDeleted() & 0xFF))
                continue;
            CVector& pos = PosRef(vehicle);
            if (!IsVecIn2dAngledArea(pos, x1, y1, x2, y2, depth))
                continue;
            handle = pool->flags[i] | (i << 8);
            break;
        }
        P(0) = handle;
        StoreParameters(1);
        return 0;
    }
    case 2497: // :6054 add next message to previous briefs
        CollectParameters(1);
        ext_bAddNextMessageToPreviousBriefs =
            static_cast<uint8>(P(0));
        return 0;
    case 2498: // :6063 fail kill frenzy
        CDarkel::FailKillFrenzy();
        return 0;
    case 2499: { // :6070 law enforcement vehicle in box check
        CollectParameters(6);
        // Min/max by fcmp-gt selects in the original, so a NaN
        // corner stays in the second operand's slot (quirk
        // kept by spelling the selects out).
        const float minZ = F(5) > F(2) ? F(2) : F(5);
        const float maxZ = F(5) > F(2) ? F(5) : F(2);
        const float minY = F(4) > F(1) ? F(1) : F(4);
        const float maxY = F(4) > F(1) ? F(4) : F(1);
        const float minX = F(3) > F(0) ? F(0) : F(3);
        const float maxX = F(3) > F(0) ? F(3) : F(0);
        PoolView* pool = ext_vehiclePool;
        bool found = false;
        for (int32 i = 0; i < pool->size; i++) {
            if (static_cast<int8>(pool->flags[i]) < 0)
                continue;
            CVehicle* vehicle = reinterpret_cast<CVehicle*>(
                pool->objects + i * 0xC68);
            if (!vehicle)
                continue;
            if (!(vehicle->IsLawEnforcementVehicle() & 0xFF))
                continue;
            if (Field<uint16>(vehicle, 0x32) == 0x1AE)
                continue;
            const CVector& pos = PosRef(vehicle);
            if (pos.x < minX || pos.x > maxX)
                continue;
            if (pos.y < minY || pos.y > maxY)
                continue;
            found = found || (pos.z >= minZ && pos.z <= maxZ);
        }
        UpdateCompareFlag(found);
        return 0;
    }
    default:
        if (commandId < 2400 || commandId > 2499)
            return static_cast<int8>(0xFF);
        return 0;
    }
}

// 0x409DD8, script12.cpp:6126. See Script12Free.h.
// Sole definition (batch30 dedupe): the ScriptFree.cpp copy was
// removed. fmadd operand order TERAMATI in the original disasm:
// t1 = fmadd(vx, dx, vy*dy) at 0x409EB4-0x409EB8 (fmul vy*dy,
// then fmadd vx*dx + that), but t2 = fmadd(vy, ey, vx*ex) at
// 0x409F0C-0x409F10 (fmul vx*ex, then fmadd vy*ey + that) --
// the two projections round differently, neither old copy had
// both spellings right.
bool IsVecIn2dAngledArea(CVector& vec, float x1, float y1, float x2,
                         float y2, float depth) {
    float angle = CGeneral::GetRadianAngleBetweenPoints(x1, y1, x2,
                                                        y2) +
                  1.5707964f;
    while (angle < 0.0f)
        angle += 6.2831855f;
    while (angle > 6.2831855f)
        angle -= 6.2831855f;
    const float sinOff = sinf(angle) * depth;
    const float cosOff = cosf(angle) * depth;

    float dx = x2 - x1;
    float dy = y2 - y1;
    const float lenSq = std::fmaf(dx, dx, dy * dy);
    const float len = std::sqrt(lenSq);
    const float vx = vec.x - x1;
    const float vy = vec.y - y1;
    bool inside = false;
    if (lenSq > 0.0f) {
        const float inv = 1.0f / len;
        dx *= inv;
        dy *= inv;
    } else {
        dx = 1.0f; // dy left unchanged (quirk kept)
    }
    const float t1 = std::fmaf(vx, dx, vy * dy); // fmadd order, see above
    if (!(t1 < 0.0f || t1 > len)) {
        float ex = sinOff;
        float ey = -cosOff;
        const float eLenSq = std::fmaf(ex, ex, ey * ey);
        const float eLen = std::sqrt(eLenSq);
        if (eLenSq > 0.0f) {
            const float inv = 1.0f / eLen;
            ex *= inv;
            ey *= inv;
        } else {
            ex = 1.0f; // ey left unchanged (quirk kept)
        }
        const float t2 = std::fmaf(vy, ey, vx * ex);
        inside = t2 >= 0.0f && t2 <= eLen;
    }
    if (CTheScripts::DbgFlag)
        CTheScripts::DrawDebugAngledSquare(
            x1, y1, x2, y2, x2 + sinOff, y2 - cosOff, x1 + sinOff,
            y1 - cosOff);
    return inside;
}

// 0x409F74, script12.cpp after 6126. See Script12Free.h.
bool IsVecIn3dAngledArea(CVector& vec, float x1, float y1, float z1,
                         float x2, float y2, float z2, float depth) {
    if (vec.z < std::fmin(z1, z2) || vec.z > std::fmax(z1, z2))
        return false;
    return IsVecIn2dAngledArea(vec, x1, y1, x2, y2, depth);
}

// Anchor: pulls this TU into its host test despite weak
// ProcessCommands stubs in collision_stubs.cpp.
extern "C" { int wave_br_script12free_anchor = 1; }
