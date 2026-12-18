// Script7Free — see Script7Free.h for scope/status. Bodies
// follow the arm64 disassembly of the locked target build
// (SHA-256 12527bfd...c6af11) case by case; addresses/line
// numbers in comments are the original entry points and DWARF
// script7.cpp lines. Status: reversed, NOT verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Canonical headers: RunningScript.h (CRunningScript layout +
// the two handler declarations), Vector.h (CVector). Other
// external classes are minimal declarations with exact
// signatures (mangling TERAMATI from PLT relocations); entity
// fields are reached by raw offset, noted where the meaning
// is known and left as offsets where it is not (BELUM
// TERBUKTI). Data globals use asm-labelled aliases with the
// original mangled names (GOT relocations TERAMATI).
#include "Script7Free.h"

#include <cmath>
#include <cstddef>
#include <cstring>
#include <new>

class CEntity;
class CObject;
class CPed;
class CVehicle;
class CMatrix;
class CTask;
enum eWeaponType : int32;
enum ePedType : int32;
enum eBlipType : int32;
enum eBlipDisplay : int32;
enum eExplosionType : int32;

class CVector2D {
public:
    float x, y;
};
VALIDATE_SIZE(CVector2D, 0x8);
VALIDATE_OFFSET(CVector2D, x, 0x0);
VALIDATE_OFFSET(CVector2D, y, 0x4);

// pathfind.h CNodeAddress: 4 bytes, passed/returned by value
// in one register; only the first int16 is preset to -1 by
// the default ctor inlined at the 1200 handler entry
// (pathfind.h:124, TERAMATI). Member names INFERENSI.
struct CNodeAddress {
    int16 area;
    int16 node;
};
VALIDATE_SIZE(CNodeAddress, 0x4);
VALIDATE_OFFSET(CNodeAddress, area, 0x0);
VALIDATE_OFFSET(CNodeAddress, node, 0x2);

CVector Multiply3x3(const CMatrix& mat, const CVector& vec);
CVector operator*(const CMatrix& mat, const CVector& vec);

class CTask {
public:
    static void* operator new(std::size_t size);
};
class CTaskSimpleDuckToggle {
public:
    explicit CTaskSimpleDuckToggle(int32 arg);
};
class CTaskComplexUseSwatRope {
public:
    explicit CTaskComplexUseSwatRope(int32 rope);
};
class CTaskSimpleStandStill {
public:
    CTaskSimpleStandStill(int32 time, bool a, bool b, float c);
};
class CTaskManager {
public:
    void SetTask(CTask* task, int32 slot, bool arg);
};
class CWeapon {
public:
    CWeapon(eWeaponType type, int32 ammo);
    bool FireInstantHit(CEntity* shooter, CVector* from,
                        CVector* to, CEntity* target,
                        CVector* a, CVector* b, bool c, bool d);
    void AddGunshell(CEntity* entity, const CVector& pos,
                     const CVector2D& dir, float size);
};
class CPed {
public:
    void SetCharCreatedBy(uint8 createdBy);
    void AttachPedToEntity(CEntity* entity, CVector offset,
                           uint16 heading, float angle,
                           eWeaponType weapon);
    void GiveWeapon(eWeaponType weapon, uint32 ammo, bool arg);
    void ClearWeapon(eWeaponType weapon);
    void SetAmmo(eWeaponType weapon, uint32 ammo);
    void SetCurrentWeapon(eWeaponType weapon);
};
class CVehicle {
public:
    int32 GetVehicleAppearance() const;
    bool CanBeDeleted() const;
    bool IsLawEnforcementVehicle() const;
};
class CAutomobile {
public:
    void SetHeliOrientation(float angle);
    void ClearHeliOrientation();
    void TellPlaneToGoToCoors(float x, float y, float z,
                              float a, float b);
    void PopBoot();
    void CloseAllDoors();
};
class CPhysical {
public:
    void SkipPhysics();
    bool GetHasCollidedWith(CEntity* entity);
};
class CPlaceable {
public:
    bool IsWithinArea(float x1, float y1, float x2,
                      float y2) const;
};
class CPlayerInfo {
public:
    void BlowUpRCBuggy(bool arg);
};
class CWorld {
public:
    static float FindGroundZForCoord(float x, float y);
};
class CPathFind {
public:
    void FindNodePairClosestToCoors(CVector pos, uint8 type,
                                    CNodeAddress* outA,
                                    CNodeAddress* outB,
                                    float* outDist, float a,
                                    float b, bool c, bool d,
                                    bool e);
    CVector FindNodeCoorsForScript(CNodeAddress node,
                                   bool* outOk);
    CNodeAddress FindNthNodeClosestToCoors(
        CVector pos, uint8 type, float radius, bool a, bool b,
        int32 nth, bool c, bool d, CNodeAddress* out);
};
class CRadar {
public:
    static int32 GetActualBlipArrayIndex(int32 index);
    static int32 SetShortRangeCoordBlip(eBlipType type,
                                        CVector pos,
                                        uint32 arg,
                                        eBlipDisplay display,
                                        char* name);
    static void SetBlipSprite(int32 blip, int32 sprite);
};
class CPickups {
public:
    static int32 ModelForWeapon(eWeaponType weapon);
    static int32 GetActualPickupIndex(int32 index);
    static int32 GenerateNewOne(CVector pos, uint32 model,
                                uint8 type, uint32 a, uint32 b,
                                bool c, char* text);
};
class CPopulation {
public:
    static CPed* AddPed(ePedType type, uint32 model,
                        const CVector& pos, bool arg);
    static CPed* AddPedInCar(CVehicle* vehicle, bool driver,
                             int32 a, int32 b, bool c, bool d);
};
class CStreaming {
public:
    static void RemoveBuildingsNotInArea(int32 area);
    static void RequestModel(int32 model, int32 flags);
    static void SetMissionDoesntRequireModel(int32 model);
};
class CAnimManager {
public:
    static int32 GetAnimationBlockIndex(const char* name);
    static void* GetAnimationBlock(const char* name);
};
class CScriptResourceManager {
public:
    void AddToResourceManager(int32 index, uint32 type,
                              CRunningScript* script);
    bool RemoveFromResourceManager(int32 index, uint32 type,
                                   CRunningScript* script);
};
class CRoadBlocks {
public:
    static void RegisterScriptRoadBlock(CVector a, CVector b,
                                        bool arg);
    static void ClearScriptRoadBlocks();
};
class CColStore {
public:
    static void RequestCollision(const CVector& pos, int32 area);
};
class CTimeCycle {
public:
    static void StartExtraColour(int32 colour, bool arg);
    static void StopExtraColour(bool arg);
};
class CSetPieces {
public:
    static void AddOne(uint8 type, CVector2D a, CVector2D b,
                       CVector2D c, CVector2D d, CVector2D e,
                       CVector2D f);
};
class COnscreenTimer {
public:
    void AddCounter(uint32 var, uint16 index, char* text,
                    uint16 arg);
};
class CAEPedSpeechAudioEntity {
public:
    static void SetCJMood(int16 mood, uint32 arg, int16 a,
                          int16 b, int16 c);
};
class CCoronas {
public:
    static void RegisterCorona(
        unsigned long long id, CEntity* entity, uint8 r, uint8 g,
        uint8 b,
        uint8 a, const CVector& pos, float size, float range,
        uint8 c, uint8 d, uint8 e, uint8 f, uint8 g2,
        float h, bool i, float j, bool k, float l, bool m,
        bool n);
};
class CRopes {
public:
    static int32 CreateRopeForSwatPed(const CVector& pos);
};
class CTheScripts {
public:
    static void ClearSpaceForMissionEntity(const CVector& pos,
                                           CEntity* entity);
};
class CMissionCleanup {
public:
    void AddEntityToList(int32 handle, uint8 type);
};
class CPedScriptedTaskRecord {
public:
    static int32 GetVacantSlot();
};
class CPedScriptedTaskRecordData {
public:
    void Set(CPed* ped, int32 type, const CTask* task);
};
class CText {
public:
    char* Get(const char* key);
    void LoadMissionText(char* name);
};
class CHud {
public:
    static void SetHelpMessage(const char* key,
                               uint16* text, bool a, bool b,
                               bool c, uint32 d);
};
class CMessages {
public:
    static void AddToPreviousBriefArray(const char* key,
                                        uint16* text, int32 a,
                                        int32 b, int32 c,
                                        int32 d, int32 e,
                                        int32 f, uint16* g);
};
class CKeyGen {
public:
    static uint32 GetUppercaseKey(const char* text);
};
class CAudioEngine {
public:
    int8 GetCurrentRadioStationID();
    void ReportWeaponEvent(int32 event, eWeaponType weapon,
                           CPhysical* physical);
};
class CMBlur {
public:
    static void ClearDrunkBlur();
};
class CExplosion {
public:
    static void AddExplosion(CEntity* a, CEntity* b,
                             eExplosionType type, CVector pos,
                             uint32 c, uint8 d, float e,
                             uint8 f);
};

// ---- data globals (asm aliases, original mangled names) ----
extern int32 ScriptParams[] asm("ScriptParams");
extern char ext_thePaths[] asm("ThePaths");
extern char ext_theText[] asm("TheText");
extern char ext_audioEngine[] asm("AudioEngine");
extern uint16 ext_miPickupProperty asm("MI_PICKUP_PROPERTY");
extern uint16 ext_miPickupPropertyForSale
    asm("MI_PICKUP_PROPERTY_FORSALE");

struct PoolView {
    uint8* objects; // +0x00
    uint8* flags;   // +0x08 generation bytes, sign = free
    int32 size;     // +0x10
};
VALIDATE_OFFSET(PoolView, objects, 0x00);
VALIDATE_OFFSET(PoolView, flags, 0x08);
VALIDATE_OFFSET(PoolView, size, 0x10);
extern PoolView* ext_pedPool asm("_ZN6CPools11ms_pPedPoolE");
extern PoolView* ext_vehiclePool
    asm("_ZN6CPools15ms_pVehiclePoolE");
extern PoolView* ext_objectPool asm("_ZN6CPools14ms_pObjectPoolE");

extern char ext_players[] asm("_ZN6CWorld7PlayersE"); // stride 0x1D8
extern uint8 ext_playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern int32 ext_currArea asm("_ZN5CGame8currAreaE");
extern uint8 ext_bDisableRemoteDetonationOnContact
    asm("_ZN8CVehicle33bDisableRemoteDetonationOnContactE");
extern char ext_scriptResourceManager[]
    asm("_ZN11CTheScripts21ScriptResourceManagerE");
extern char ext_missionCleanUp[]
    asm("_ZN11CTheScripts14MissionCleanUpE");
extern uint8 ext_bDisplayNonMiniGameHelpMessages
    asm("_ZN11CTheScripts31bDisplayNonMiniGameHelpMessagesE");
extern uint8 ext_bMiniGameInProgress
    asm("_ZN11CTheScripts19bMiniGameInProgressE");
extern uint8 ext_bAddNextMessageToPreviousBriefs
    asm("_ZN11CTheScripts31bAddNextMessageToPreviousBriefsE");
extern int32 ext_msNumTotalMissionPeds
    asm("_ZN11CPopulation20ms_nTotalMissionPedsE");
extern uint8 ext_msCompsToUse[]
    asm("_ZN17CVehicleModelInfo13ms_compsToUseE");
extern int32 ext_maximumWantedLevel
    asm("_ZN7CWanted18MaximumWantedLevelE");
extern char ext_onscnTimer[] asm("_ZN12CUserDisplay10OnscnTimerE");
extern char ext_msScriptedTasks[]
    asm("_ZN22CPedScriptedTaskRecord16ms_scriptedTasksE"); // stride 0x28
extern uint8 ext_msWasCutsceneSkipped
    asm("_ZN12CCutsceneMgr21ms_wasCutsceneSkippedE");
extern uint32 ext_timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float ext_msTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern CVector ext_vecHunterGunPos
    asm("_ZN11CAutomobile15vecHunterGunPosE");
extern void (*ext_cheatFunctions[])()
    asm("_ZN6CCheat17m_aCheatFunctionsE");
extern uint8 ext_cheatsActive[] asm("_ZN6CCheat15m_aCheatsActiveE");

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

// Checked pool lookup exactly as inlined in the original
// (pool.h:357): negative handle or generation mismatch ->
// nullptr (no bounds check on the index — quirk kept).
template <typename T>
T* PoolGet(PoolView* pool, int32 handle, int32 stride) {
    if (handle < 0)
        return nullptr;
    uint32 index = static_cast<uint32>(handle) >> 8;
    if (pool->flags[index] != (handle & 0xFF))
        return nullptr;
    return reinterpret_cast<T*>(pool->objects + index * stride);
}
// Unchecked pool lookup as inlined in the original
// (pool.h:359): index only, handle sign ignored.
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
// Handle for a pool element pointer (pool.h:386): index from
// the byte distance / stride (magic-number division in the
// original, plain division here — same result for in-pool
// pointers, BELUM TERBUKTI for wild ones), generation byte in
// the low 8 bits.
int32 PoolHandle(PoolView* pool, const void* element,
                 int32 stride) {
    std::ptrdiff_t index =
        (static_cast<const uint8*>(element) - pool->objects) /
        stride;
    return pool->flags[index] |
           (static_cast<int32>(index) << 8);
}
// CWorld::Players[index] (stride 0x1D8).
char* PlayerInfo(int32 index) {
    return ext_players +
           static_cast<std::ptrdiff_t>(index) * 0x1D8;
}
// Position reference: matrix translation (+0x30) when m_pMat
// (+0x18) exists, else transform translation (+0x08).
CVector& PosRef(void* entity) {
    void* mat = Field<void*>(entity, 0x18);
    return mat ? Field<CVector>(mat, 0x30)
               : Field<CVector>(entity, 0x08);
}
// Bit set/clear in a flag word at base+off, as the original's
// and/orr/csel sequences.
void SetBit64(void* base, std::size_t off, uint64 bit, bool on) {
    uint64& word = Field<uint64>(base, off);
    word = on ? (word | bit) : (word & ~bit);
}
void SetBit32(void* base, std::size_t off, uint32 bit, bool on) {
    uint32& word = Field<uint32>(base, off);
    word = on ? (word | bit) : (word & ~bit);
}
// Ground-Z fixup shared by the coord cases: z <= -100.0f
// (fcmp/b.gt, so NaN also takes this branch) is replaced by
// the ground height, optionally + 0.5f.
float GroundZ(float x, float y, float z, bool addHalf) {
    if (z > -100.0f)
        return z;
    float ground = CWorld::FindGroundZForCoord(x, y);
    return addHalf ? ground + 0.5f : ground;
}
// Shared tail of the mission-ped cases (1283/1376/1377):
// clear bit31 of the ped flag qword at +0x584, count the
// mission ped, store its handle in P(0), and register it for
// mission cleanup when this is a mission script.
void FinishMissionPed(CRunningScript* script, CPed* ped) {
    SetBit64(ped, 0x584, 0x80000000ull, false);
    ext_msNumTotalMissionPeds++;
    P(0) = PoolHandle(ext_pedPool, ped, 0x9C8);
    script->StoreParameters(1);
    if (script->IsThisAMissionScript)
        reinterpret_cast<CMissionCleanup*>(ext_missionCleanUp)
            ->AddEntityToList(P(0), 2);
}

} // namespace

// 0x41CCD0, script7.cpp:43, switch at line 254. No-case
// opcodes returning 0 untouched: 1212, 1214, 1215, 1223,
// 1269, 1287, 1291, 1299. Returning 0xFF untouched: 1218,
// 1219, 1222, 1225-1229, 1231, 1236, 1244, 1246, 1256, 1260,
// 1266, 1267, 1270, 1275, 1277, 1279, 1282, 1284, 1285, 1292,
// 1293, 1296, 1297 (and anything outside 1200..1299).
int8 CRunningScript::ProcessCommands1200To1299(int32 commandId) {
    // CNodeAddress locals preset at entry (pathfind.h:124):
    // only the first int16 is set to -1, the second half is
    // left uninitialized in the original (quirk kept).
    CNodeAddress nodeA;
    CNodeAddress nodeB;
    nodeA.area = -1;
    nodeB.area = -1;

    switch (commandId) {
    case 1200: // L259: var(2) > collected
    case 1201: { // L270: var(1) > collected
        int32* var = GetPointerToScriptVariable(
            commandId == 1200 ? 2 : 1);
        CollectParameters(1);
        UpdateCompareFlag(*var > P(0));
        break;
    }
    case 1202: // L281: collected > var(2)
    case 1203: { // L292: collected > var(1)
        CollectParameters(1);
        int32* var = GetPointerToScriptVariable(
            commandId == 1202 ? 2 : 1);
        UpdateCompareFlag(P(0) > *var);
        break;
    }
    case 1204: // L303: var(2) >= collected
    case 1205: { // L314: var(1) >= collected
        int32* var = GetPointerToScriptVariable(
            commandId == 1204 ? 2 : 1);
        CollectParameters(1);
        UpdateCompareFlag(*var >= P(0));
        break;
    }
    case 1206: // L325: collected >= var(2)
    case 1207: { // L336: collected >= var(1)
        CollectParameters(1);
        int32* var = GetPointerToScriptVariable(
            commandId == 1206 ? 2 : 1);
        UpdateCompareFlag(P(0) >= *var);
        break;
    }
    case 1208: { // L347
        CollectParameters(2);
        // Unchecked ped; weapon slot P(1), stride 0x20 from
        // ped+0x710: type at +0x00, ammo at +0x0C (INFERENSI
        // names, offsets TERAMATI).
        uint8* slot = reinterpret_cast<uint8*>(PedAt(P(0))) +
                      0x710 + static_cast<std::ptrdiff_t>(P(1)) * 0x20;
        P(0) = Field<int32>(slot, 0x00);
        P(1) = Field<int32>(slot, 0x0C);
        P(2) = CPickups::ModelForWeapon(
            static_cast<eWeaponType>(P(0)));
        StoreParameters(3);
        break;
    }
    case 1209: { // L374
        CollectParameters(5);
        float dist;
        reinterpret_cast<CPathFind*>(ext_thePaths)
            ->FindNodePairClosestToCoors(
                CVector(F(0), F(1), F(2)), 0, &nodeA, &nodeB,
                &dist, F(3), F(4), true, true, false);
        bool ok = false;
        if (nodeA.area != -1) {
            CVector a = reinterpret_cast<CPathFind*>(ext_thePaths)
                            ->FindNodeCoorsForScript(nodeA,
                                                     nullptr);
            SetF(0, a.x);
            SetF(1, a.y);
            SetF(2, a.z);
            CVector b = reinterpret_cast<CPathFind*>(ext_thePaths)
                            ->FindNodeCoorsForScript(nodeB, &ok);
            if (ok) {
                SetF(3, b.x);
                SetF(4, b.y);
                SetF(5, b.z);
                SetF(6, dist);
                StoreParameters(7);
                UpdateCompareFlag(1);
                break;
            }
        }
        // Failure tails: P(0)..P(5) zeroed; P(6) is the
        // distance on the second-node failure but 0 when the
        // first node was invalid (TERAMATI).
        bool firstBad = nodeA.area == -1;
        P(0) = P(1) = P(2) = P(3) = P(4) = P(5) = 0;
        if (firstBad)
            P(6) = 0;
        else
            SetF(6, dist);
        StoreParameters(7);
        UpdateCompareFlag(0);
        break;
    }
    case 1210: { // L455
        CollectParameters(2);
        CVehicle* vehicle = VehicleAt(P(0)); // unchecked
        float scale = F(1) / 60.0f;
        // Matrix second column (mat+0x10..0x18, mat pointer
        // dereferenced unchecked) scaled into the velocity
        // at vehicle+0x68.
        void* mat = Field<void*>(vehicle, 0x18);
        Field<float>(vehicle, 0x68) =
            scale * Field<float>(mat, 0x10);
        Field<float>(vehicle, 0x6C) =
            scale * Field<float>(mat, 0x14);
        Field<float>(vehicle, 0x70) =
            scale * Field<float>(mat, 0x18);
        void* modelInfo = Field<void*>(vehicle, 0x4A8);
        if (!(Field<uint8>(modelInfo, 0xCF) & 0x2))
            break;
        if (Field<int32>(vehicle, 0x734) != 0)
            break;
        Field<float>(vehicle, 0xA68) = 0.22f; // 0x3E6147AE
        break;
    }
    case 1211: // L484
        CollectParameters(1);
        ext_currArea = P(0);
        CStreaming::RemoveBuildingsNotInArea(P(0));
        break;
    case 1213: { // L534: vehicle flag bit27 by P(1)
        CollectParameters(2);
        SetBit64(VehicleAt(P(0)), 0x568, 0x8000000ull,
                 P(1) != 0);
        break;
    }
    case 1216: // L593
        CollectParameters(7);
        CRoadBlocks::RegisterScriptRoadBlock(
            CVector(F(0), F(1), F(2)),
            CVector(F(3), F(4), F(5)), P(6) != 0);
        break;
    case 1217: // L615
        CRoadBlocks::ClearScriptRoadBlocks();
        break;
    case 1220: { // L698
        CollectParameters(4);
        CPed* ped = GetPed(P(0)); // may be nullptr, deref'd
        CVector offset(F(1), F(2), F(3));
        CVector rotated = Multiply3x3(
            *Field<CMatrix*>(ped, 0x18), offset);
        CVector& pos = PosRef(ped);
        SetF(0, pos.x + rotated.x);
        SetF(1, pos.y + rotated.y);
        SetF(2, pos.z + rotated.z);
        StoreParameters(3);
        break;
    }
    case 1221: { // L727
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        bool result = false;
        if (ped && (Field<uint64>(ped, 0x584) &
                    (1ull << 50))) {
            SetBit64(ped, 0x584, 1ull << 50, false);
            result = true;
        }
        UpdateCompareFlag(result);
        break;
    }
    case 1224: { // L793
        CollectParameters(1);
        CPed* ped = PedAt(P(0)); // unchecked
        bool result = false;
        if (Field<uint8>(ped, 0x585) & 0x1) {
            CVehicle* vehicle = Field<CVehicle*>(ped, 0x708);
            // Appearance queried twice (quirk kept): 5 or 3.
            if (vehicle->GetVehicleAppearance() == 5 ||
                vehicle->GetVehicleAppearance() == 3)
                result = true;
        }
        UpdateCompareFlag(result);
        break;
    }
    case 1230: { // L966
        CollectParameters(4);
        float z = GroundZ(F(0), F(1), F(2), false);
        // Both results discarded in the original (quirk):
        // the blip's uint argument is the constant 5.
        CRadar::GetActualBlipArrayIndex(
            CollectNextParameterWithoutIncreasingPC());
        int32 blip = CRadar::SetShortRangeCoordBlip(
            static_cast<eBlipType>(4), CVector(F(0), F(1), z),
            5, static_cast<eBlipDisplay>(3), ScriptName);
        CRadar::SetBlipSprite(blip, P(3));
        P(0) = blip;
        StoreParameters(1);
        break;
    }
    case 1232: { // L1019
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0)); // may be nullptr
        float angle = (F(1) + 90.0f) * 3.1415927f / 180.0f;
        while (angle < 0.0f)
            angle += 6.2831855f;
        while (angle > 6.2831855f)
            angle -= 6.2831855f;
        reinterpret_cast<CAutomobile*>(vehicle)
            ->SetHeliOrientation(angle);
        break;
    }
    case 1233: // L1057
        CollectParameters(1);
        reinterpret_cast<CAutomobile*>(GetVehicle(P(0)))
            ->ClearHeliOrientation();
        break;
    case 1234: // L1076
        CollectParameters(6);
        reinterpret_cast<CAutomobile*>(GetVehicle(P(0)))
            ->TellPlaneToGoToCoors(F(1), F(2), F(3), F(4),
                                   F(5));
        break;
    case 1235: { // L1104
        CollectParameters(4);
        float z = GroundZ(F(0), F(1), F(2), false);
        CNodeAddress node =
            reinterpret_cast<CPathFind*>(ext_thePaths)
                ->FindNthNodeClosestToCoors(
                    CVector(F(0), F(1), z), 0, 999999.875f,
                    false, true, P(3) - 1, false, false,
                    nullptr);
        bool ok;
        CVector coors =
            reinterpret_cast<CPathFind*>(ext_thePaths)
                ->FindNodeCoorsForScript(node, &ok);
        if (ok) {
            SetF(0, coors.x);
            SetF(1, coors.y);
        } else {
            P(0) = P(1) = 0;
        }
        SetF(2, z); // original z, not coors.z (TERAMATI)
        StoreParameters(3);
        UpdateCompareFlag(ok);
        break;
    }
    case 1237: { // L1195
        CollectParameters(9);
        float z = GroundZ(F(0), F(1), F(2), false);
        CVector pos(F(0), F(1), z);
        // Id is (uint64)(this + PCPointer) in the original
        // (pointer arithmetic quirk, TERAMATI).
        uint64 id = static_cast<uint64>(
            reinterpret_cast<uintptr_t>(this) +
            reinterpret_cast<uintptr_t>(PCPointer));
        CCoronas::RegisterCorona(
            id, nullptr, static_cast<uint8>(P(6)),
            static_cast<uint8>(P(7)),
            static_cast<uint8>(P(8)), 255, pos, F(3), 150.0f,
            static_cast<uint8>(P(4)),
            static_cast<uint8>(P(5)), 1, 0, 0, 0.0f, false,
            0.2f, false, 15.0f, false, false);
        break;
    }
    case 1238: // L1222
        CollectParameters(1);
        ext_bDisableRemoteDetonationOnContact = P(0) == 0;
        break;
    case 1239: // L1240: ped flag bit13 by P(1)
        CollectParameters(2);
        SetBit32(PedAt(P(0)), 0x64, 0x2000, P(1) != 0);
        break;
    case 1240: // L1263: ped flag bit52 by P(1)
        CollectParameters(2);
        SetBit64(PedAt(P(0)), 0x584, 1ull << 52, P(1) != 0);
        break;
    case 1241: // L1286: object flag bit28 by P(1)
        CollectParameters(2);
        SetBit32(ObjectAt(P(0)), 0x64, 0x10000000, P(1) != 0);
        break;
    case 1242: // L1309
        CollectParameters(1);
        UpdateCompareFlag(
            Field<uint8>(ObjectAt(P(0)), 0xE9) != 0);
        break;
    case 1243: // L1336
        reinterpret_cast<CPlayerInfo*>(
            PlayerInfo(ext_playerInFocus))
            ->BlowUpRCBuggy(false);
        break;
    case 1245: // L1359
        CollectParameters(1);
        P(0) = static_cast<int32>(
            Field<float>(PedAt(P(0)), 0x6B4)); // fcvtzs
        StoreParameters(1);
        break;
    case 1247: // L1403: vehicle flag bit28 by P(1)
        CollectParameters(2);
        SetBit64(VehicleAt(P(0)), 0x568, 0x10000000ull,
                 P(1) != 0);
        break;
    case 1248: // L1430
        CollectParameters(2);
        Field<uint8>(VehicleAt(P(0)), 0x50D) =
            static_cast<uint8>(P(1));
        break;
    case 1249: // L1448
        CollectParameters(1);
        reinterpret_cast<CAutomobile*>(GetVehicle(P(0)))
            ->PopBoot();
        break;
    case 1250: // L1465: collects and does nothing else
        CollectParameters(2);
        break;
    case 1251: // L1492
        CollectParameters(3);
        CAEPedSpeechAudioEntity::SetCJMood(
            static_cast<int16>(P(1)),
            static_cast<uint32>(P(2)), -1, -1, -1);
        break;
    case 1252: // L1515
        CollectParameters(2);
        CColStore::RequestCollision(CVector(F(0), F(1), 0.0f),
                                    ext_currArea);
        break;
    case 1253: // L1528
    case 1254:
        LocateObjectCommand(commandId);
        break;
    case 1255: { // L1534
        CollectParameters(1);
        CObject* object = GetObject(P(0));
        bool result = false;
        if (object)
            result = (Field<uint32>(object, 0x64) >> 8) & 1;
        UpdateCompareFlag(result);
        break;
    }
    case 1257: // L1560
    case 1258:
        ObjectInAreaCheckCommand(commandId);
        break;
    case 1259: { // L1566
        CollectParameters(2);
        void* mem = CTask::operator new(0x18);
        CTask* task = reinterpret_cast<CTask*>(
            new (mem) CTaskSimpleDuckToggle(P(1)));
        GivePedScriptedTask(P(0), task, 1259);
        break;
    }
    case 1261: { // L1580
        char label[16];
        ReadTextLabelFromScript(label, 16);
        int32 index = CAnimManager::GetAnimationBlockIndex(label);
        CStreaming::RequestModel(index + 25575, 4);
        reinterpret_cast<CScriptResourceManager*>(
            ext_scriptResourceManager)
            ->AddToResourceManager(index, 1, this);
        break;
    }
    case 1262: { // L1594
        char label[16];
        ReadTextLabelFromScript(label, 16);
        void* block = CAnimManager::GetAnimationBlock(label);
        // Dereferenced unchecked (quirk kept).
        UpdateCompareFlag(Field<uint8>(block, 0x10));
        break;
    }
    case 1263: { // L1614
        char label[16];
        ReadTextLabelFromScript(label, 16);
        int32 index = CAnimManager::GetAnimationBlockIndex(label);
        if (index == -1)
            break;
        bool removed =
            reinterpret_cast<CScriptResourceManager*>(
                ext_scriptResourceManager)
                ->RemoveFromResourceManager(index, 1, this);
        if (removed)
            CStreaming::SetMissionDoesntRequireModel(index +
                                                    25575);
        break;
    }
    case 1264: // L1632: ped flag bit18
        CollectParameters(1);
        UpdateCompareFlag(
            (Field<uint32>(PedAt(P(0)), 0x28) >> 18) & 1);
        break;
    case 1265: // L1654: vehicle flag bit18
        CollectParameters(1);
        UpdateCompareFlag(
            (Field<uint32>(VehicleAt(P(0)), 0x28) >> 18) & 1);
        break;
    case 1268: { // L1676
        CollectParameters(8);
        CPed* ped = GetPed(P(0));       // may be nullptr
        CObject* object = GetObject(P(1));
        ped->AttachPedToEntity(
            reinterpret_cast<CEntity*>(object),
            CVector(F(2), F(3), F(4)),
            static_cast<uint16>(P(5)),
            F(6) * 3.1415927f / 180.0f,
            static_cast<eWeaponType>(P(7)));
        break;
    }
    case 1271: { // L1718
        uint16 index = GetIndexOfGlobalVariable();
        CollectParameters(2);
        char label[8];
        ReadTextLabelFromScript(label, 8);
        // Return value discarded in the original (quirk).
        reinterpret_cast<CText*>(ext_theText)->Get(label);
        reinterpret_cast<COnscreenTimer*>(ext_onscnTimer)
            ->AddCounter(static_cast<uint32>(P(0)), index,
                         label,
                         static_cast<uint16>(P(1) - 1));
        break;
    }
    case 1272: // L1738
        CollectParameters(13);
        CSetPieces::AddOne(
            static_cast<uint8>(P(0)),
            CVector2D{F(1), F(2)}, CVector2D{F(3), F(4)},
            CVector2D{F(5), F(6)}, CVector2D{F(7), F(8)},
            CVector2D{F(9), F(10)}, CVector2D{F(11), F(12)});
        break;
    case 1273: // L1776
        CollectParameters(2);
        CTimeCycle::StartExtraColour(P(0) - 1, P(1) != 0);
        break;
    case 1274: // L1797
        CollectParameters(1);
        CTimeCycle::StopExtraColour(P(0) != 0);
        break;
    case 1276: { // L1833
        CollectParameters(1);
        char* player = PlayerInfo(P(0));
        // 24 bytes at player+0x154..0x16B move to
        // P(0)..P(5), are stored, then zeroed.
        std::memcpy(ScriptParams, player + 0x154, 24);
        StoreParameters(6);
        std::memset(player + 0x154, 0, 24);
        break;
    }
    case 1278: { // L1879
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0)); // may be nullptr
        int32 value = P(1);
        if (Field<int32>(vehicle, 0x734) == 9) {
            if (value == 2)
                value = 0;
            else if (value == 3)
                value = 1;
            P(1) = value;
        }
        // Virtual call through vtable+0x168 (vehicle, value,
        // true); the slot's identity is BELUM TERBUKTI.
        using Fn = void (*)(void*, int32, bool);
        void* vtable = Field<void*>(vehicle, 0);
        reinterpret_cast<Fn>(Field<void*>(vtable, 0x168))(
            vehicle, value, true);
        break;
    }
    case 1280: { // L1944
        CollectParameters(2);
        char* player = PlayerInfo(P(0));
        void* clothes = Field<void*>(player, 0x10);
        uint32 key = Field<uint32>(
            static_cast<uint8*>(clothes) +
                static_cast<std::ptrdiff_t>(P(1)) * 4,
            0x28);
        char label[16];
        ReadTextLabelFromScript(label, 16);
        UpdateCompareFlag(key ==
                          CKeyGen::GetUppercaseKey(label));
        break;
    }
    case 1281: // L1975
        CollectParameters(2);
        Field<uint8>(PlayerInfo(P(0)), 0x18F) = P(1) != 0;
        break;
    case 1283: { // L2026
        CollectParameters(5);
        CVector pos(F(2), F(3), F(4));
        int32 rope = CRopes::CreateRopeForSwatPed(pos);
        CPed* ped = CPopulation::AddPed(
            static_cast<ePedType>(P(0)),
            static_cast<uint32>(P(1)), pos, true);
        void* mem = CTask::operator new(0x30);
        CTask* task = reinterpret_cast<CTask*>(
            new (mem) CTaskComplexUseSwatRope(rope));
        void* intel = Field<void*>(ped, 0x538);
        reinterpret_cast<CTaskManager*>(
            static_cast<uint8*>(intel) + 8)
            ->SetTask(task, 3, false);
        int32 slot = CPedScriptedTaskRecord::GetVacantSlot();
        reinterpret_cast<CPedScriptedTaskRecordData*>(
            ext_msScriptedTasks +
            static_cast<std::ptrdiff_t>(slot) * 0x28)
            ->Set(ped, 1283, task);
        ped->SetCharCreatedBy(2);
        SetBit64(ped, 0x584, 0x80000000ull, false);
        void* mem2 = CTask::operator new(0x28);
        CTask* stand = reinterpret_cast<CTask*>(
            new (mem2) CTaskSimpleStandStill(999999, true,
                                             false, 8.0f));
        reinterpret_cast<CTaskManager*>(
            static_cast<uint8*>(intel) + 8)
            ->SetTask(stand, 4, false);
        CTheScripts::ClearSpaceForMissionEntity(PosRef(ped),
                                                reinterpret_cast<CEntity*>(ped));
        if (IsThisAMissionScript)
            SetBit64(ped, 0x28, 0x40000ull, true);
        ext_msNumTotalMissionPeds++;
        P(0) = PoolHandle(ext_pedPool, ped, 0x9C8);
        StoreParameters(1);
        if (IsThisAMissionScript)
            reinterpret_cast<CMissionCleanup*>(
                ext_missionCleanUp)
                ->AddEntityToList(P(0), 2);
        break;
    }
    case 1286: // L2139: P(0) collected but unused (quirk)
        CollectParameters(3);
        ext_msCompsToUse[0] = static_cast<uint8>(P(1));
        ext_msCompsToUse[1] = static_cast<uint8>(P(2));
        break;
    case 1288: // L2176
        CollectParameters(1);
        reinterpret_cast<CAutomobile*>(GetVehicle(P(0)))
            ->CloseAllDoors();
        break;
    case 1289: { // L2194
        CollectParameters(4);
        float dx = F(0) - F(2);
        float dy = F(1) - F(3);
        SetF(0, std::sqrt(dx * dx + dy * dy));
        StoreParameters(1);
        break;
    }
    case 1290: { // L2222
        CollectParameters(6);
        float dx = F(0) - F(3);
        float dy = F(1) - F(4);
        float dz = F(2) - F(5);
        SetF(0, std::sqrt(dx * dx + dy * dy + dz * dz));
        StoreParameters(1);
        break;
    }
    case 1294: { // L2299
        CollectParameters(2);
        CObject* object = GetObject(P(0));
        CVehicle* vehicle = GetVehicle(P(1));
        Field<CVehicle*>(object, 0x180) = vehicle;
        break;
    }
    case 1295: // L2319
        P(0) = ext_maximumWantedLevel;
        StoreParameters(1);
        break;
    case 1298: { // L2329
        char label[8];
        ReadTextLabelFromScript(label, 8);
        uint16* text = reinterpret_cast<uint16*>(
            reinterpret_cast<CText*>(ext_theText)->Get(label));
        bool show = ext_bDisplayNonMiniGameHelpMessages ||
                    bIsThisAMiniGameScript ||
                    !ext_bMiniGameInProgress;
        if (show) {
            CHud::SetHelpMessage(label, text, false, true,
                                 false, 0);
            if (ext_bAddNextMessageToPreviousBriefs)
                CMessages::AddToPreviousBriefArray(
                    label, text, -1, -1, -1, -1, -1, -1,
                    nullptr);
        }
        // Always set at the end, even when the help message
        // was skipped (quirk kept).
        ext_bAddNextMessageToPreviousBriefs = 1;
        break;
    }
    case 1212:
    case 1214:
    case 1215:
    case 1223:
    case 1269:
    case 1287:
    case 1291:
    case 1299:
        break; // return 0 untouched
    default:
        return static_cast<int8>(0xFF);
    }
    return 0;
}

// 0x41E2C4, script7.cpp:2364, switch at line 2590. Dispatch
// covers only 1301..1397. No-case opcodes returning 0
// untouched: 1301, 1313-1317, 1344, 1349, 1352, 1355, 1357,
// 1361, 1362, 1366, 1367, 1371, 1385. Returning 0xFF
// untouched: 1302, 1311, 1312, 1319-1323, 1325-1341, 1346-
// 1348, 1350, 1353, 1363, 1364, 1368-1370, 1372, 1378, 1383,
// 1387, 1391, 1393, 1395 (and anything outside 1301..1397,
// including 1300).
int8 CRunningScript::ProcessCommands1300To1399(int32 commandId) {
    switch (commandId) {
    case 1303: // L2652
    case 1304: { // L2694
        CollectParameters(commandId == 1303 ? 3 : 4);
        float z = GroundZ(F(0), F(1), F(2), true);
        char label[8];
        ReadTextLabelFromScript(label, 8);
        // Both results discarded in the original (quirk).
        reinterpret_cast<CText*>(ext_theText)->Get(label);
        CPickups::GetActualPickupIndex(
            CollectNextParameterWithoutIncreasingPC());
        P(0) = CPickups::GenerateNewOne(
            CVector(F(0), F(1), z),
            commandId == 1303 ? ext_miPickupProperty
                               : ext_miPickupPropertyForSale,
            commandId == 1303 ? 0x11 : 0x12,
            commandId == 1303 ? 0 : static_cast<uint32>(P(3)),
            0, false, label);
        StoreParameters(1);
        break;
    }
    case 1305: { // L2737
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0)); // deref'd anyway
        if (P(1) == 0) {
            SetBit32(vehicle, 0x64, 0x200C, false);
        } else {
            SetBit32(vehicle, 0x64, 0x200C, true);
            reinterpret_cast<CPhysical*>(vehicle)
                ->SkipPhysics();
            // 24 bytes at vehicle+0x68..0x7F zeroed.
            std::memset(static_cast<uint8*>(
                            static_cast<void*>(vehicle)) +
                            0x68,
                        0, 24);
        }
        break;
    }
    case 1306: { // L2770
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        CPed* other = GetPed(P(1));
        bool result = false;
        if (ped && other) {
            void* target = Field<void*>(ped, 0x940);
            if (target) {
                result = target == other;
                if (Field<uint8>(other, 0x585) & 0x1)
                    result = result ||
                             target ==
                                 Field<void*>(other, 0x708);
            }
        }
        UpdateCompareFlag(result);
        break;
    }
    case 1307: { // L2819
        CollectParameters(2);
        CPed* ped = GetPed(P(0));
        CVehicle* vehicle = GetVehicle(P(1));
        bool result = false;
        if (ped && vehicle) {
            void* target = Field<void*>(ped, 0x940);
            result = target && target == vehicle;
        }
        UpdateCompareFlag(result);
        break;
    }
    case 1308: { // L2856
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        CPed* ped = P(1) == -1 ? nullptr : GetPed(P(1));
        bool result = false;
        if (vehicle) {
            void* occupant = Field<void*>(vehicle, 0x698);
            if (occupant) {
                if (P(1) == -1) {
                    result = (Field<uint8>(occupant, 0x5A) &
                              0x7) == 3;
                } else {
                    result = occupant == ped;
                    // ped dereferenced even when the checked
                    // lookup returned nullptr (quirk kept),
                    // but only on this path.
                    if (Field<uint8>(ped, 0x585) & 0x1)
                        result = result ||
                                 occupant ==
                                     Field<void*>(ped, 0x708);
                }
            }
        }
        UpdateCompareFlag(result);
        break;
    }
    case 1309: { // L2917
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0));
        CVehicle* other = GetVehicle(P(1));
        bool result = false;
        if (vehicle) {
            void* occupant = Field<void*>(vehicle, 0x698);
            if (occupant) {
                if (P(1) == -1)
                    result = (Field<uint8>(occupant, 0x5A) &
                              0x7) == 2;
                else
                    result = occupant == other;
            }
        }
        UpdateCompareFlag(result);
        break;
    }
    case 1310: // L2970
        P(0) = static_cast<int8>(
                   reinterpret_cast<CAudioEngine*>(
                       ext_audioEngine)
                       ->GetCurrentRadioStationID()) -
               1;
        StoreParameters(1);
        break;
    case 1318: // L3149: ped flag bit55 by P(1)
        CollectParameters(2);
        SetBit64(PedAt(P(0)), 0x584, 1ull << 55, P(1) != 0);
        break;
    case 1324: // L3254
        CollectParameters(2);
        Field<uint8>(PlayerInfo(P(0)), 0x5C) =
            static_cast<uint8>(P(1));
        Field<uint8>(PlayerInfo(P(0)), 0x5D) = 0;
        if ((P(1) & 0xFF) == 0)
            CMBlur::ClearDrunkBlur();
        break;
    case 1342: { // L3523
        CollectParameters(5);
        int32 result = -1;
        // Vehicle pool walked backwards (pool.h:349/352):
        // free slots (generation byte sign set) skipped.
        for (int32 i = ext_vehiclePool->size - 1; i >= 0;
             i--) {
            if (static_cast<int8>(ext_vehiclePool->flags[i]) <
                0)
                continue;
            CVehicle* vehicle = reinterpret_cast<CVehicle*>(
                ext_vehiclePool->objects +
                static_cast<std::size_t>(i) * 0xC68);
            // Appearance queried twice (quirk kept): 1 or 2.
            if (vehicle->GetVehicleAppearance() != 1 &&
                vehicle->GetVehicleAppearance() != 2)
                continue;
            int32 model = Field<int16>(vehicle, 0x32);
            if (P(4) != model && P(4) >= 0)
                continue;
            if (!vehicle->CanBeDeleted())
                continue;
            if (!reinterpret_cast<CPlaceable*>(vehicle)
                     ->IsWithinArea(F(0), F(1), F(2), F(3)))
                continue;
            SetBit64(vehicle, 0x568, 0x20000ull, true);
            result = PoolHandle(ext_vehiclePool, vehicle,
                                0xC68);
            break;
        }
        P(0) = result;
        StoreParameters(1);
        break;
    }
    case 1343: // L3588: vehicle flag bit31, INVERTED sense:
               // P(1) != 0 clears, P(1) == 0 sets (csel
               // operands swapped vs the other flag cases,
               // TERAMATI quirk).
        CollectParameters(2);
        SetBit64(VehicleAt(P(0)), 0x568, 0x80000000ull,
                 P(1) == 0);
        break;
    case 1345: { // L3636
        CollectParameters(1);
        CVehicle* vehicle = GetVehicle(P(0)); // deref'd anyway
        if (ext_timerMs >
            Field<uint32>(vehicle, 0x65C) + 0x96) {
            CWeapon weapon(static_cast<eWeaponType>(0x26),
                           0x1388);
            CVector pos = *Field<CMatrix*>(vehicle, 0x18) *
                          ext_vecHunterGunPos;
            pos.x += ext_msTimeStep *
                     Field<float>(vehicle, 0x68);
            pos.y += ext_msTimeStep *
                     Field<float>(vehicle, 0x6C);
            pos.z += ext_msTimeStep *
                     Field<float>(vehicle, 0x70);
            weapon.FireInstantHit(
                reinterpret_cast<CEntity*>(vehicle), &pos,
                &pos, nullptr, nullptr, nullptr, false, true);
            weapon.AddGunshell(
                reinterpret_cast<CEntity*>(vehicle), pos,
                CVector2D{0.0f, 0.1f}, 0.025f);
            reinterpret_cast<CAudioEngine*>(ext_audioEngine)
                ->ReportWeaponEvent(
                    0x95, static_cast<eWeaponType>(0x26),
                    reinterpret_cast<CPhysical*>(vehicle));
            Field<uint32>(vehicle, 0x65C) = ext_timerMs;
        }
        break;
    }
    case 1351: { // L3758
        CollectParameters(2);
        CPed* ped = GetPed(P(0)); // deref'd anyway
        CVehicle* vehicle = GetVehicle(P(1));
        void* self = ped;
        if (Field<uint8>(ped, 0x585) & 0x1)
            self = Field<void*>(ped, 0x708);
        bool result = reinterpret_cast<CPhysical*>(self)
                          ->GetHasCollidedWith(
                              reinterpret_cast<CEntity*>(
                                  vehicle)) &
                      1;
        UpdateCompareFlag(result);
        break;
    }
    case 1354: // L3866: ped flag bit58 by P(1)
        CollectParameters(2);
        SetBit64(PedAt(P(0)), 0x584, 1ull << 58, P(1) != 0);
        break;
    case 1356: { // L3910
        char label[8];
        ReadTextLabelFromScript(label, 8);
        reinterpret_cast<CText*>(ext_theText)
            ->LoadMissionText(label);
        break;
    }
    case 1358: { // L3933
        CollectParameters(1);
        CPed* ped = GetPed(P(0));
        if (ped)
            Field<void*>(ped, 0x940) = nullptr;
        break;
    }
    case 1359: { // L3955
        CollectParameters(1);
        CVehicle* vehicle = GetVehicle(P(0));
        if (vehicle)
            Field<void*>(vehicle, 0x698) = nullptr;
        break;
    }
    case 1360: // L3977: object flags 0x2004, INVERTED sense
               // like 1343 (P(1) == 0 sets, else clears).
        CollectParameters(2);
        SetBit32(ObjectAt(P(0)), 0x64, 0x2004, P(1) == 0);
        break;
    case 1365: // L4042
        CollectParameters(2);
        GetPed(P(0))->ClearWeapon(
            static_cast<eWeaponType>(P(1)));
        break;
    case 1373: // L4208
        CollectParameters(2);
        Field<uint8>(PlayerInfo(P(0)), 0x18A) = P(1) != 0;
        break;
    case 1374: { // L4232
        CollectParameters(2);
        char* player = PlayerInfo(P(0));
        uint8 sum = static_cast<uint8>(
            Field<uint8>(player, 0x18B) + P(1));
        Field<uint8>(player, 0x18B) = sum;
        Field<float>(Field<void*>(player, 0), 0x6AC) =
            static_cast<float>(sum);
        break;
    }
    case 1375: { // L4250
        CollectParameters(2);
        char* player = PlayerInfo(P(0));
        uint8 sum = static_cast<uint8>(
            Field<uint8>(player, 0x18C) + P(1));
        Field<uint8>(player, 0x18C) = sum;
        Field<float>(Field<void*>(player, 0), 0x6B4) =
            static_cast<float>(sum);
        break;
    }
    case 1376: { // L4268
        CollectParameters(1);
        CPed* ped = CPopulation::AddPedInCar(
            GetVehicle(P(0)), true, -1, 0, false, false);
        ped->SetCharCreatedBy(2);
        void* intel = Field<void*>(ped, 0x538);
        reinterpret_cast<CTaskManager*>(
            static_cast<uint8*>(intel) + 8)
            ->SetTask(nullptr, 3, false);
        FinishMissionPed(this, ped);
        break;
    }
    case 1377: { // L4321
        CollectParameters(2);
        CPed* ped = CPopulation::AddPedInCar(
            GetVehicle(P(0)), false, -1, P(1), false, false);
        ped->SetCharCreatedBy(2);
        FinishMissionPed(this, ped);
        break;
    }
    case 1379: { // L4430
        CollectParameters(2);
        char* player = PlayerInfo(P(0));
        CPed* ped = Field<CPed*>(player, 0);
        if (!(Field<uint8>(ped, 0x585) & 0x1))
            break;
        int32 weaponType = Field<int32>(ped, 0x7B0);
        if (weaponType == 0) {
            ped->GiveWeapon(static_cast<eWeaponType>(0x1C),
                            static_cast<uint32>(P(1)), true);
            if (Field<int32>(ped, 0x8D0) == 0x37) {
                int8 slot = Field<int8>(ped, 0x8DC);
                Field<int32>(ped, 0x8D0) = Field<int32>(
                    static_cast<uint8*>(
                        static_cast<void*>(ped)) +
                        static_cast<std::ptrdiff_t>(slot) * 0x20,
                    0x730);
            }
            ped->SetCurrentWeapon(
                static_cast<eWeaponType>(0x1C));
        } else if (Field<int32>(ped, 0x7BC) < P(1)) {
            ped->SetAmmo(static_cast<eWeaponType>(weaponType),
                         static_cast<uint32>(P(1)));
        }
        break;
    }
    case 1380: { // L4469
        CollectParameters(1);
        CVehicle* vehicle = VehicleAt(P(0)); // unchecked
        uint8 value = Field<uint8>(vehicle, 0x4EA);
        if (static_cast<uint8>(value - 0x39) >= 2)
            Field<uint8>(vehicle, 0x4EA) = 0x3A;
        break;
    }
    case 1381: // L4496
        CollectParameters(4);
        CExplosion::AddExplosion(
            nullptr, nullptr,
            static_cast<eExplosionType>(P(3)),
            CVector(F(0), F(1), F(2)), 0, 0, -1.0f, 0);
        break;
    case 1382: // L4512
        CollectParameters(2);
        Field<uint8>(ObjectAt(P(0)), 0x4B) =
            static_cast<uint8>(P(1));
        break;
    case 1384: // L4552: ped flag bit60 by P(1)
        CollectParameters(2);
        SetBit64(PedAt(P(0)), 0x584, 1ull << 60, P(1) != 0);
        break;
    case 1386: // L4593
        UpdateCompareFlag(ext_msWasCutsceneSkipped);
        break;
    case 1388: { // L4623
        CollectParameters(1);
        CPed* ped = PedAt(P(0)); // unchecked
        bool result = false;
        if (Field<uint8>(ped, 0x585) & 0x1) {
            CVehicle* vehicle = Field<CVehicle*>(ped, 0x708);
            if (vehicle && vehicle->IsLawEnforcementVehicle())
                result = Field<uint16>(vehicle, 0x32) != 0x1AE;
        }
        UpdateCompareFlag(result);
        break;
    }
    case 1389: // L4650
        CollectParameters(1);
        UpdateCompareFlag(GetPed(P(0)) != nullptr);
        break;
    case 1390: // L4670
        CollectParameters(1);
        UpdateCompareFlag(GetVehicle(P(0)) != nullptr);
        break;
    case 1392: { // L4730
        CollectParameters(4);
        float z = GroundZ(F(0), F(1), F(2), false);
        // Both results discarded in the original (quirk):
        // the blip's uint argument is the constant 2.
        CRadar::GetActualBlipArrayIndex(
            CollectNextParameterWithoutIncreasingPC());
        int32 blip = CRadar::SetShortRangeCoordBlip(
            static_cast<eBlipType>(5), CVector(F(0), F(1), z),
            2, static_cast<eBlipDisplay>(3), ScriptName);
        CRadar::SetBlipSprite(blip, P(3));
        P(0) = blip;
        StoreParameters(1);
        break;
    }
    case 1394: // L4793
        CollectParameters(1);
        if (P(0) == 0) {
            ext_cheatsActive[0x63] = 0;
        } else if (ext_cheatFunctions[0x63]) {
            ext_cheatFunctions[0x63]();
        } else {
            ext_cheatsActive[0x63] =
                ext_cheatsActive[0x63] == 0;
        }
        break;
    case 1396: { // L4850
        CollectParameters(2);
        CVehicle* vehicle = GetVehicle(P(0)); // deref'd anyway
        if (P(1) == 0) {
            SetBit32(vehicle, 0x64, 0x2004, false);
            Field<uint8>(vehicle, 0xE8) = 0;
        } else {
            SetBit32(vehicle, 0x64, 0x2004, true);
        }
        break;
    }
    case 1397: // L4885: ped flag bit13 by P(1), as 1239
        CollectParameters(2);
        SetBit32(PedAt(P(0)), 0x64, 0x2000, P(1) != 0);
        break;
    case 1301:
    case 1313:
    case 1314:
    case 1315:
    case 1316:
    case 1317:
    case 1344:
    case 1349:
    case 1352:
    case 1355:
    case 1357:
    case 1361:
    case 1362:
    case 1366:
    case 1367:
    case 1371:
    case 1385:
        break; // return 0 untouched
    default:
        return static_cast<int8>(0xFF);
    }
    return 0;
}

// Anchor: pulls this TU into its host test despite weak
// ProcessCommands stubs in collision_stubs.cpp.
extern "C" { int wave_br_script7free_anchor = 1; }
