// CTaskSimpleClimb — see TaskSimpleClimb.h. Bodies
// reimplemented from the arm64 disassembly at 0x5852A8
// (CreateTask), 0x645C20 (TestForClimb), 0x647BB8..0x64A9E8
// (the rest) and 0x64D874..0x64DB7C (Clone/GetTaskType/
// Serialize) of the locked target build. Reversed, NOT
// verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where the
// owning class is not reversed yet):
//   CEntity/CPed: +0x08 simple-transform position, +0x14
//     simple heading, +0x18 matrix* (right +0x00, up +0x10,
//     at +0x20, pos +0x30), +0x20 clump, +0x28 flags (uint64;
//     bit 0 = collision, 0x40004 tested), +0x32 model index
//     (int16), +0x48 scan code (uint16), +0x5A type byte
//     (& 7; 1 building, 2 vehicle, 3 ped, 4 object), +0x64
//     physical flags byte (bits 2 and 6 tested), +0x68
//     velocity, +0x180 entity* (vehicle being climbed),
//     +0x538 ped intelligence*, +0x540 player data* (+0x20
//     float zeroed on stand-up/vault anim), +0x584 ped flags
//     (uint64), +0x630 anim group (int32), +0x6AC health,
//     +0x6C4 heading, +0x6C8 desired heading, +0x738 vehicle
//     state (int32; 5 boat-like, 6 = abort checks), +0xB0
//     float (mass-like, invalid-climb force).
//   CAnimBlendAssociation: +0x28 hierarchy* (-> +0x18 total
//     time), +0x30 blend amount, +0x34 blend delta, +0x38
//     current time, +0x3C speed, +0x40 time step, +0x44 anim
//     id (int16), +0x46 flags (uint16; bit 0 playing).
//   CColPoint: pos +0x00, normal +0x10, piece +0x21,
//     surface +0x23. Model info: +0x30 col model*.
//   CEvent vtable slot 3 returns the event type; CPed vtable
//     slot 24 is called on stand-up/vault anim start (name
//     BELUM TERBUKTI).

#include "TaskSimpleClimb.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>

// C++ linkage (asm labels still name the original symbols) so
// returning CVector by value stays warning-free.
CVector ExtGetBoundCentre(const void* entity)
    asm("_ZNK7CEntity14GetBoundCentreEv");
CVector ExtMatrixTimesVector(const void* matrix,
                             const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");
CVector ExtGetSpeed(void* physical, CVector vec)
    asm("_ZN9CPhysical8GetSpeedE7CVector");

namespace {

// --- raw-offset accessors --------------------------------------
template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}
template <typename T>
const T& At(const void* p, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + offset);
}

const CVector& EntityPos(const void* entity) {
    const void* matrix = At<void* const>(entity, 0x18);
    return matrix ? At<CVector>(matrix, 0x30)
                  : At<CVector>(entity, 0x8);
}
CVector& EntityPosRef(void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    return matrix ? At<CVector>(matrix, 0x30)
                  : At<CVector>(entity, 0x8);
}
int32 EntType(const void* entity) {
    return At<uint8>(entity, 0x5A) & 7;
}
// Types 2/3/4 carry a matrix transform for the handhold.
bool HasTransform(const void* entity) {
    return static_cast<uint32>((EntType(entity) - 2) & 0xFF) <= 2;
}
float EntHeading(const void* entity) {
    const void* matrix = At<void* const>(entity, 0x18);
    if (!matrix)
        return At<float>(entity, 0x14);
    const CVector& up = At<CVector>(matrix, 0x10);
    return std::atan2(-up.x, up.y);
}

using AnimCallback = void (*)(CAnimBlendAssociation*, void*);

// --- externals (asm labels, original mangled names) ------------
extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtGetColModel(void* entity) asm("_ZN7CEntity11GetColModelEv");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtSetMoveState(void* ped, int32 state)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
void ExtSay(void* ped, uint16 id, uint32 a, float b, uint8 c,
            uint8 d, uint8 e)
    asm("_ZN4CPed3SayEtjfhhh");
void* ExtGetPadFromPlayer(void* ped)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
bool ExtPadGetJump(void* pad) asm("_ZN4CPad7GetJumpEv");
bool ExtPadGetAutoClimb(void* pad) asm("_ZN4CPad12GetAutoClimbEv");
bool ExtPadJumpJustDown(void* pad) asm("_ZN4CPad12JumpJustDownEv");
bool ExtPadGetAbortClimb(void* pad) asm("_ZN4CPad13GetAbortClimbEv");
void ExtDefaultAnimCB(CAnimBlendAssociation* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void ExtSetDeleteCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
float ExtGetFatAndMuscleModifier(int32 ability)
    asm("_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities");
bool ExtConditionSatisfied(uint32 id)
    asm("_ZN15CWidgetHelpText18ConditionSatisfiedEj");
void ExtAllocateMatrix(void* placeable)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
void ExtUpdateMatrix(const void* transform, void* matrix)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
void ExtMatrixAssign(void* self, const void* other)
    asm("_ZN7CMatrixaSERKS_");
void ExtMatrixSetTranslateOnly(void* matrix, float x, float y,
                               float z)
    asm("_ZN7CMatrix16SetTranslateOnlyEfff");
void ExtMatrixSetRotate(void* matrix, float x, float y, float z)
    asm("_ZN7CMatrix9SetRotateEfff");
void ExtMatrixDtor(void* self) asm("_ZN7CMatrixD1Ev");
void* ExtInvertMatrix(void* out, const void* matrix)
    asm("_Z6InvertRK7CMatrix");
int32 ExtProcessColModels(const void* matrixA, void* colModelA,
                          const void* matrixB, void* colModelB,
                          void* colPoints, void* colPoints2,
                          float* a, bool b)
    asm("_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModelS2_S4_P9CColPointS6_Pfb");
void ExtColSphereSet(void* sphere, float radius,
                     const CVector& centre, uint8 surface,
                     uint8 piece, uint8 lighting)
    asm("_ZN10CColSphere3SetEfRK7CVectorhhh");
void ExtSphereSet(void* sphere, float radius,
                  const CVector& centre)
    asm("_ZN7CSphere3SetEfRK7CVector");
void ExtBoxSet(void* box, const CVector& min, const CVector& max)
    asm("_ZN4CBox3SetERK7CVectorS2_");
void ExtAllocateData(void* model, int32 spheres, int32 boxes,
                     int32 linesDisks, int32 triVerts,
                     int32 triangles, bool useDisks)
    asm("_ZN9CColModel12AllocateDataEiiiiib");
void ExtRemoveCollisionVolumes(void* model)
    asm("_ZN9CColModel22RemoveCollisionVolumesEv");
void* ExtGetTaskSwim(const void* intelligence)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
void ExtApplyMoveForce(void* physical, CVector force)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
void ExtClearScanCodes() asm("_ZN6CWorld14ClearScanCodesEv");
bool ExtProcessVerticalLine(const CVector& pos, float z,
                            void* colPoint, void** entity, bool a,
                            bool b, bool c, bool d, bool e,
                            bool f, void* storedPoly)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly");
bool ExtCanClimb(void* surfaceInfos, uint32 surface)
    asm("_ZN14SurfaceInfos_c8CanClimbEj");
void ExtEventEditableResponseCtor(void* self)
    asm("_ZN22CEventEditableResponseC2Ev");
void ExtEventEditableResponseDtor(void* self)
    asm("_ZN22CEventEditableResponseD2Ev");
void* ExtGetEventGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void ExtEventGroupAdd(void* group, void* event, bool a)
    asm("_ZN11CEventGroup3AddER6CEventb");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
int32 ExtGetPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 ExtGetPoolVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 ExtGetPoolObjRef(void* object) asm("_Z14GettPoolObjRefP7CObject");
void* ExtPoolsGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
void* ExtPoolsGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
void* ExtPoolsGetObject(int32 ref) asm("_ZN6CPools9GetObjectEi");

extern uint8 useDataFence asm("UseDataFence");
extern float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern char worldSectors[] asm("_ZN6CWorld11ms_aSectorsE");
extern char worldRepeatSectors[]
    asm("_ZN6CWorld17ms_aRepeatSectorsE");
extern uint16 worldScanCode asm("_ZN6CWorld19ms_nCurrentScanCodeE");
extern char worldTempColPts[] asm("_ZN6CWorld13m_aTempColPtsE");
extern void** modelInfoPtrs asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern char surfaceInfos[] asm("g_surfaceInfos");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtEventSoundQuiet[] asm("_ZTV16CEventSoundQuiet")
    __attribute__((weak));
} // extern "C"

void EnsureMatrix(void* entity) {
    if (!At<void*>(entity, 0x18)) {
        ExtAllocateMatrix(entity);
        ExtUpdateMatrix(static_cast<char*>(entity) + 0x8,
                        At<void*>(entity, 0x18));
    }
}

// Handhold in world space + heading (TERAMATI in ProcessPed,
// GetCameraTargetPos, GetCameraStickModifier, TestForClimb).
void HandholdWorld(const CTaskSimpleClimb& task, CVector& pos,
                   float& heading) {
    pos = task.m_vecHandholdPos;
    heading = task.m_fHandholdHeading;
    void* ent = task.m_pClimbEnt;
    if (HasTransform(ent)) {
        EnsureMatrix(ent);
        pos = ExtMatrixTimesVector(At<void*>(ent, 0x18), pos);
        heading += EntHeading(ent);
    }
}

// pos offset to the at-edge point (TERAMATI in TestForClimb,
// TestForVault, TestForStandUp and inlined in ProcessPed).
CVector AtEdgePoint(const CVector& pos, float heading) {
    CVector out;
    out.x = std::fmaf(-CTaskSimpleClimb::ms_fAtEdgeOffsetHorz,
                      std::sin(heading), pos.x);
    out.y = std::fmaf(CTaskSimpleClimb::ms_fAtEdgeOffsetHorz,
                      std::cos(heading), pos.y);
    out.z = pos.z + CTaskSimpleClimb::ms_fAtEdgeOffsetVert;
    return out;
}

void ClearAnimCallback(CTaskSimpleClimb& task) {
    if (task.m_pAnim)
        ExtSetDeleteCallback(task.m_pAnim, ExtDefaultAnimCB,
                             nullptr);
}

template <typename Ret, typename... Args>
Ret VCall(const void* obj, std::size_t slot, Args... args) {
    using Fn = Ret (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(obj, 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj, args...);
}

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}
template <typename T>
T LoadValue() {
    if (useDataFence) {
        const uint8 use = useDataFence;
        uint16 fence;
        useDataFence = 0;
        ExtLoadData(&fence, 2);
        useDataFence = use;
    }
    T value;
    ExtLoadData(&value, static_cast<int32>(sizeof(T)));
    return value;
}

} // namespace

float CTaskSimpleClimb::ms_fMinForStretchGrab = 1.4f;
float CTaskSimpleClimb::ms_fHangingOffsetHorz = -0.4f;
float CTaskSimpleClimb::ms_fHangingOffsetVert = -1.1f;
float CTaskSimpleClimb::ms_fAtEdgeOffsetHorz = -0.4f;
float CTaskSimpleClimb::ms_fAtEdgeOffsetVert = 0.0f;
float CTaskSimpleClimb::ms_fStandUpOffsetHorz = 0.15f;
float CTaskSimpleClimb::ms_fStandUpOffsetVert = 1.0f;
float CTaskSimpleClimb::ms_fVaultOffsetHorz = 0.5f;
float CTaskSimpleClimb::ms_fVaultOffsetVert = 0.0f;
CColModel CTaskSimpleClimb::ms_ClimbColModel;
CColModel CTaskSimpleClimb::ms_StandupColModel;
CColModel CTaskSimpleClimb::ms_VaultColModel;
CColModel CTaskSimpleClimb::ms_FindEdgeColModel;

CTaskSimpleClimb::CTaskSimpleClimb(CEntity* climbEnt,
                                   const CVector& handholdPos,
                                   float handholdHeading,
                                   uint8 surfaceType,
                                   int8 heightForAnim,
                                   bool forceClimb)
    : m_bIsFinished(false),
      m_bChangeAnimation(false),
      m_bChangePosition(false),
      m_bForceClimb(forceClimb),
      m_bInvalidClimb(false),
      m_nHeightForAnim(heightForAnim),
      m_nHeightForPos(0),
      m_nSurfaceType(surfaceType),
      m_nFallAfterVault(-1),
      m_fHandholdHeading(handholdHeading),
      m_vecHandholdPos(handholdPos),
      m_pClimbEnt(climbEnt),
      m_nGetToPosCounter(0),
      m_pAnim(nullptr) {
    ExtConditionSatisfied(0x400); // result ignored (TERAMATI)
    if (m_pClimbEnt)
        ExtRegisterReference(m_pClimbEnt,
                             reinterpret_cast<void**>(&m_pClimbEnt));
}

CTaskSimpleClimb::~CTaskSimpleClimb() {
    if (m_pClimbEnt)
        ExtCleanUpOldReference(
            m_pClimbEnt, reinterpret_cast<void**>(&m_pClimbEnt));
    if (m_pAnim) {
        ExtSetDeleteCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
        m_pAnim = nullptr;
    }
}

void CTaskSimpleClimb::Shutdown() {
    ExtRemoveCollisionVolumes(&ms_ClimbColModel);
    ExtRemoveCollisionVolumes(&ms_StandupColModel);
    ExtRemoveCollisionVolumes(&ms_VaultColModel);
    ExtRemoveCollisionVolumes(&ms_FindEdgeColModel);
}

bool CTaskSimpleClimb::MakeAbortable(CPed* ped, int32 /*priority*/,
                                     const CEvent* event) {
    if (event && VCall<int32>(event, 3) <= 0x46 &&
        At<float>(ped, 0x6AC) > 0.0f)
        return false;
    if (m_pAnim) {
        At<float>(m_pAnim, 0x34) = -4.0f; // blendDelta, r5 A/B
        ExtSetDeleteCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
        m_pAnim = nullptr;
    }
    At<CVector>(ped, 0x68) = CVector(0.0f, 0.0f, -0.05f);
    m_bIsFinished = true;
    return true;
}

void CTaskSimpleClimb::StartSpeech(CPed* ped) const {
    if (!ExtIsPlayer(ped))
        return;
    if (m_nHeightForAnim == 3)
        ExtSay(ped, 0x163, 0, 1.0f, 0, 0, 0);
    else if (m_nHeightForAnim == 2)
        ExtSay(ped, 0x162, 0, 1.0f, 0, 0, 0);
}

CTask* CTaskSimpleClimb::Clone() const {
    return new CTaskSimpleClimb(m_pClimbEnt, m_vecHandholdPos,
                                m_fHandholdHeading, m_nSurfaceType,
                                m_nHeightForAnim, m_bForceClimb);
}

int32 CTaskSimpleClimb::GetTaskType() const { return 254; }

void CTaskSimpleClimb::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 202) {
        // Always taken with this class's GetTaskType (254):
        // quirk kept, the saves below are dead code here.
        ExtClassSerializeError(202, GetTaskType());
        return;
    }
    if (!m_pClimbEnt) {
        SaveValue<int32>(0);
    } else {
        const int32 type = EntType(m_pClimbEnt);
        SaveValue<int32>(type);
        if (type == 2)
            SaveValue<int32>(ExtGetPoolVehicleRef(m_pClimbEnt));
        else if (type == 4)
            SaveValue<int32>(ExtGetPoolObjRef(m_pClimbEnt));
        else if (type == 3)
            SaveValue<int32>(ExtGetPoolPedRef(m_pClimbEnt));
    }
    SaveValue<CVector>(m_vecHandholdPos);
    SaveValue<float>(m_fHandholdHeading);
    SaveValue<uint8>(m_nSurfaceType);
    SaveValue<int8>(m_nHeightForAnim);
    SaveValue<bool>(m_bForceClimb);
}

CTask* CTaskSimpleClimb::CreateTask() {
    const int32 type = LoadValue<int32>();
    void* ent = nullptr;
    if (type == 2 || type == 3 || type == 4) {
        const int32 ref = LoadValue<int32>();
        if (ref != -1) {
            if (type == 2)
                ent = ExtPoolsGetVehicle(ref);
            else if (type == 4)
                ent = ExtPoolsGetObject(ref);
            else
                ent = ExtPoolsGetPed(ref);
        }
    }
    const CVector pos = LoadValue<CVector>();
    const float heading = LoadValue<float>();
    const uint8 surface = LoadValue<uint8>();
    const int8 height = LoadValue<int8>();
    const bool force = LoadValue<bool>();
    return new CTaskSimpleClimb(static_cast<CEntity*>(ent), pos,
                                heading, surface, height, force);
}

void CTaskSimpleClimb::StartAnim(CPed* ped) {
    void* clump = At<void*>(ped, 0x20);
    bool changePos = true; // stages 3..6; 1/2 clear both flags
    switch (m_nHeightForAnim) {
    case 1:
        if (m_pAnim) {
            ClearAnimCallback(*this);
            m_pAnim = static_cast<CAnimBlendAssociation*>(
                ExtBlendAnimation(clump, 0, 0x81, 4.0f));
        } else {
            m_pAnim = static_cast<CAnimBlendAssociation*>(
                ExtBlendAnimation(clump, 0, 0x80, 8.0f));
        }
        m_nHeightForPos = 1;
        changePos = false;
        break;
    case 2:
        if (m_nHeightForPos == 0) {
            m_nHeightForAnim = 3;
            m_nHeightForPos = 3;
            m_pAnim = static_cast<CAnimBlendAssociation*>(
                ExtBlendAnimation(clump, 0, 0x83, 4.0f));
            At<uint16>(m_pAnim, 0x46) &=
                static_cast<uint16>(~1); // not playing yet
        } else {
            ClearAnimCallback(*this);
            m_pAnim = static_cast<CAnimBlendAssociation*>(
                ExtBlendAnimation(clump, 0, 0x82, 1000.0f));
            m_nHeightForPos = 2;
        }
        changePos = false;
        break;
    case 3:
        ClearAnimCallback(*this);
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(clump, 0, 0x83, 1000.0f));
        break;
    case 4:
    case 6: {
        ExtBlendAnimation(clump, At<int32>(ped, 0x630), 3, 1000.0f);
        ExtSetMoveState(ped, 1);
        VCall<void>(ped, 24);
        void* playerData = At<void*>(ped, 0x540);
        if (playerData)
            At<float>(playerData, 0x20) = 0.0f;
        ClearAnimCallback(*this);
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(clump, 0,
                              m_nHeightForAnim == 6 ? 0x86 : 0x84,
                              1000.0f));
        break;
    }
    case 5: {
        ClearAnimCallback(*this);
        const float delta =
            (m_pAnim && At<uint16>(m_pAnim, 0x44) == 0x83)
                ? 16.0f
                : 1000.0f;
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(clump, 0, 0x85, delta));
        break;
    }
    default:
        break; // keep current anim, still re-hook the callback
    }
    if (m_nHeightForAnim >= 1 && m_nHeightForAnim <= 6) {
        m_bChangeAnimation = false;
        m_bChangePosition = changePos;
    }
    if (!m_pAnim)
        return;
    ExtSetDeleteCallback(m_pAnim, DeleteAnimClimbCB, this);
    if (At<void*>(ped, 0x540) &&
        (At<uint8>(m_pAnim, 0x46) & 1)) {
        const int32 id = At<int16>(m_pAnim, 0x44) - 0x82;
        if (static_cast<uint32>(id) <= 3 && id != 2)
            At<float>(m_pAnim, 0x3C) =
                ExtGetFatAndMuscleModifier(1);
    }
}

CEntity* CTaskSimpleClimb::TestForClimb(CPed* ped, CVector& pos,
                                        float& heading,
                                        uint8& surface, bool force) {
    CEntity* ent = ScanToGrab(ped, pos, heading, surface, force,
                              false, false, nullptr);
    if (!ent)
        return nullptr;
    CVector local = pos;
    float head = heading;
    if (HasTransform(ent)) {
        EnsureMatrix(ent);
        local = ExtMatrixTimesVector(At<void*>(ent, 0x18), local);
        head += EntHeading(ent);
    }
    CVector tmp = AtEdgePoint(local, head);
    CVector outPos;
    float outHeading;
    uint8 outSurface;
    if (ScanToGrab(ped, outPos, outHeading, outSurface, false,
                   true, false, &tmp)) {
        heading = -9999.9f;
        return nullptr;
    }
    return ent;
}

bool CTaskSimpleClimb::TestForVault(CPed* ped, CVector& pos,
                                    float heading) {
    CVector tmp = AtEdgePoint(pos, heading);
    if (EntType(m_pClimbEnt) == 2)
        return false;
    CVector outPos;
    float outHeading;
    uint8 outSurface;
    return ScanToGrab(ped, outPos, outHeading, outSurface, false,
                      false, true, &tmp) == nullptr;
}

bool CTaskSimpleClimb::TestForStandUp(CPed* ped, CVector& pos,
                                      float heading) {
    CVector tmp = AtEdgePoint(pos, heading);
    CVector outPos;
    float outHeading;
    uint8 outSurface;
    return ScanToGrab(ped, outPos, outHeading, outSurface, false,
                      true, false, &tmp) == nullptr;
}

void CTaskSimpleClimb::DeleteAnimClimbCB(
    CAnimBlendAssociation* /*anim*/, void* data) {
    static_cast<CTaskSimpleClimb*>(data)->m_pAnim = nullptr;
}

void CTaskSimpleClimb::GetCameraTargetPos(CPed* ped, CVector& out) {
    out = EntityPos(ped);
    if (!m_pAnim)
        return;
    const int32 id = At<int16>(m_pAnim, 0x44);
    if (static_cast<uint32>(id - 0x79) > 0xD)
        return;
    const float ratio = At<float>(m_pAnim, 0x38) /
                        At<float>(At<void*>(m_pAnim, 0x28), 0x18);
    float horz, vert;
    // Lerp pairs are (from, to): value = ratio*from +
    // (1-ratio)*to (TERAMATI operand order).
    auto lerp = [ratio](float from, float to) {
        return std::fmaf(ratio, from, (1.0f - ratio) * to);
    };
    switch (id) {
    case 0x79:
    case 0x86:
        horz = ms_fVaultOffsetHorz;
        vert = ms_fVaultOffsetVert;
        break;
    case 0x82:
        horz = lerp(ms_fAtEdgeOffsetHorz, ms_fHangingOffsetHorz);
        vert = lerp(ms_fAtEdgeOffsetVert, ms_fHangingOffsetVert);
        break;
    case 0x83:
        horz = lerp(ms_fStandUpOffsetHorz, ms_fAtEdgeOffsetHorz);
        vert = lerp(ms_fStandUpOffsetVert, ms_fAtEdgeOffsetVert);
        break;
    case 0x84:
        horz = ms_fStandUpOffsetHorz;
        vert = ms_fStandUpOffsetVert;
        break;
    case 0x85:
        horz = lerp(ms_fVaultOffsetHorz, ms_fAtEdgeOffsetHorz);
        vert = lerp(ms_fVaultOffsetVert, ms_fAtEdgeOffsetVert);
        break;
    default:
        return;
    }
    CVector pos;
    float heading;
    HandholdWorld(*this, pos, heading);
    out = pos;
    out.x = std::fmaf(-horz, std::sin(heading), out.x);
    out.y = std::fmaf(horz, std::cos(heading), out.y);
    out.z = vert + out.z;
}

void CTaskSimpleClimb::GetCameraStickModifier(CPed* ped, float& a,
                                              float& b, float& c,
                                              float& d) {
    if (!m_pAnim)
        return;
    const uint16 id = At<uint16>(m_pAnim, 0x44);
    if (id == 0x81) {
        const float kPi = 3.1415927410125732f;
        float angle = EntHeading(ped) - 1.5707963705062866f;
        if (angle > b + kPi)
            angle -= 6.2831854820251465f;
        else if (angle < b - kPi)
            angle += 6.2831854820251465f;
        if (angle > b + 1.5707963705062866f + 0.2f) {
            d = 0.02f;
            return;
        }
        if (angle > b + 1.5707963705062866f && d < 0.0f) {
            d = 0.0f;
            return;
        }
        if (angle < b - 1.5707963705062866f - 0.2f) {
            d = -0.02f;
            return;
        }
        if (angle < b - 1.5707963705062866f && d > 0.0f)
            d = 0.0f;
        return;
    }
    if (id != 0x85)
        return;
    if (m_nFallAfterVault < 0) {
        CVector pos;
        float heading;
        HandholdWorld(*this, pos, heading);
        CVector tmp;
        tmp.x = std::fmaf(-ms_fVaultOffsetHorz, std::sin(heading),
                          pos.x);
        tmp.y = std::fmaf(ms_fVaultOffsetHorz, std::cos(heading),
                          pos.y);
        tmp.z = pos.z + ms_fVaultOffsetVert;
        alignas(8) char colPoint[0x2C] = {};
        void* hitEnt = nullptr;
        if (ExtProcessVerticalLine(tmp, tmp.z - 3.0f, colPoint,
                                   &hitEnt, true, true, false,
                                   true, false, false, nullptr)) {
            const float fall = std::fmax(
                tmp.z - At<float>(colPoint, 0x8) - 1.0f, 0.0f);
            m_nFallAfterVault =
                static_cast<int8>(static_cast<int32>(fall * 10.0f));
        } else {
            m_nFallAfterVault = 20;
        }
    }
    const float limit = m_nFallAfterVault > 8 ? -0.6f : -0.1f;
    if (a > limit)
        c = std::fmax((a - limit) * -0.05f, -0.05f);
}

bool CTaskSimpleClimb::ProcessPed(CPed* ped) {
    if (m_bIsFinished) {
        if (At<void*>(ped, 0x180) == m_pClimbEnt)
            At<void*>(ped, 0x180) = nullptr;
        return true;
    }
    CEntity* ent = m_pClimbEnt;
    bool abort = ent == nullptr;
    if (ent) {
        const int32 type = EntType(ent);
        if (type == 2) {
            if (At<int32>(ent, 0x738) == 6) {
                const CVector& vel = At<CVector>(ent, 0x68);
                float speed = vel.y * vel.y;
                speed = std::fmaf(vel.x, vel.x, speed);
                speed = std::fmaf(vel.z, vel.z, speed);
                abort = std::sqrt(speed) > 0.1f;
            }
        } else if (type == 4 &&
                   !(At<uint64>(ent, 0x28) & 0x40004) &&
                   !(At<uint8>(ent, 0x64) & 0x4)) {
            abort = true;
        }
    }
    if (abort) {
        MakeAbortable(ped, 1, nullptr);
        return true;
    }
    if (EntType(ent) == 2)
        At<void*>(ped, 0x180) = ent;

    if (!m_pAnim || m_bChangeAnimation) {
        StartAnim(ped);
        StartSpeech(ped); // inlined in the original
    }

    CVector local;
    float heading;
    HandholdWorld(*this, local, heading);

    bool changedPos = false;
    if (m_bChangePosition && m_pAnim &&
        At<float>(m_pAnim, 0x30) == 1.0f) {
        m_bChangePosition = false;
        m_nHeightForPos = m_nHeightForAnim;
        changedPos = true;
    }

    // Offset tables indexed by stage-1 (TERAMATI relocations
    // at 0x83A790/0x83A7C0). Stage > 6 read uninitialised
    // registers in the original; 0 is used here (BELUM
    // TERBUKTI, unreachable through StartAnim).
    static const float* const kHorz[6] = {
        &ms_fHangingOffsetHorz, &ms_fHangingOffsetHorz,
        &ms_fAtEdgeOffsetHorz,  &ms_fStandUpOffsetHorz,
        &ms_fAtEdgeOffsetHorz,  &ms_fVaultOffsetHorz};
    static const float* const kVert[6] = {
        &ms_fHangingOffsetVert, &ms_fHangingOffsetVert,
        &ms_fAtEdgeOffsetVert,  &ms_fStandUpOffsetVert,
        &ms_fAtEdgeOffsetVert,  &ms_fVaultOffsetVert};

    if (m_nHeightForPos >= 1) {
        const float horz = m_nHeightForPos <= 6
                               ? *kHorz[m_nHeightForPos - 1]
                               : 0.0f;
        const float vert = m_nHeightForPos <= 6
                               ? *kVert[m_nHeightForPos - 1]
                               : 0.0f;
        CVector target;
        target.x = std::fmaf(-horz, std::sin(heading), local.x);
        target.y = std::fmaf(horz, std::cos(heading), local.y);
        target.z = vert + local.z;
        const CVector pedPos = EntityPos(ped);

        CVector vel(0.0f, 0.0f, 0.0f);
        if (!(At<uint64>(ent, 0x28) & 0x40004) &&
            HasTransform(ent)) {
            const CVector entPos = EntityPos(ent);
            vel = ExtGetSpeed(ent, CVector(target.x - entPos.x,
                                           target.y - entPos.y,
                                           target.z - entPos.z));
        }

        if (changedPos) {
            EntityPosRef(ped) = target;
            At<CVector>(ped, 0x68) = vel;
        } else {
            At<uint64>(ped, 0x584) &= ~uint64(1);
            CVector diff(target.x - pedPos.x, target.y - pedPos.y,
                         target.z - pedPos.z);
            float distSq = diff.y * diff.y;
            distSq = std::fmaf(diff.x, diff.x, distSq);
            distSq = std::fmaf(diff.z, diff.z, distSq);
            if (distSq < 0.1f) {
                const float inv = 1.0f / timerTimeStep;
                At<CVector>(ped, 0x68) = CVector(
                    std::fmaf(diff.x, inv, vel.x),
                    std::fmaf(diff.y, inv, vel.y),
                    std::fmaf(diff.z, inv, vel.z));
                if (!m_pAnim ||
                    !(At<uint8>(m_pAnim, 0x46) & 1)) {
                    if (m_nHeightForAnim == 3) {
                        // TestForVault inlined; a clear way
                        // jumps straight to the vault stage.
                        CVector tmp = AtEdgePoint(local, heading);
                        bool clear;
                        if (EntType(ent) == 2) {
                            clear = false;
                        } else {
                            CVector outPos;
                            float outHeading;
                            uint8 outSurface;
                            clear =
                                ScanToGrab(ped, outPos, outHeading,
                                           outSurface, false,
                                           false, true,
                                           &tmp) == nullptr;
                        }
                        if (clear) {
                            m_nHeightForAnim = 5;
                            m_bChangeAnimation = true;
                        } else {
                            At<uint16>(m_pAnim, 0x46) |= 1;
                        }
                    }
                }
            } else {
                const float scale = 0.25f / timerTimeStep;
                CVector move(diff.x * scale, diff.y * scale,
                             diff.z * scale);
                float speed = move.y * move.y;
                speed = std::fmaf(move.x, move.x, speed);
                speed = std::fmaf(move.z, move.z, speed);
                speed = std::sqrt(speed);
                At<CVector>(ped, 0x68) = move;
                if (speed > 0.2f) {
                    const float cap = 0.2f / speed;
                    move = CVector(move.x * cap, move.y * cap,
                                   move.z * cap);
                    At<CVector>(ped, 0x68) = move;
                }
                At<CVector>(ped, 0x68) =
                    CVector(vel.x + move.x, vel.y + move.y,
                            vel.z + move.z);
                const bool animPlaying =
                    At<uint8>(m_pAnim, 0x46) & 1;
                if (!animPlaying ||
                    At<uint16>(m_pAnim, 0x44) == 0x81) {
                    m_nGetToPosCounter = static_cast<int16>(
                        m_nGetToPosCounter +
                        static_cast<int32>(timerTimeStep / 50.0f *
                                           1000.0f));
                    if (m_nGetToPosCounter > 1000 ||
                        (m_nGetToPosCounter >= 501 &&
                         At<uint16>(m_pAnim, 0x44) == 0x81)) {
                        m_bInvalidClimb = true;
                        MakeAbortable(ped, 1, nullptr);
                        void* matrix = At<void*>(ped, 0x18);
                        const CVector& up =
                            At<CVector>(matrix, 0x10);
                        const float force =
                            At<float>(ped, 0xB0) * -0.1f;
                        ExtApplyMoveForce(
                            ped, CVector(force * up.x, force * up.y,
                                         force * up.z));
                    }
                }
            }
            goto tail;
        }
    }

    if (changedPos &&
        ((m_nHeightForPos | 2) & 0xFF) == 6) {
        // Stand-up (4) / vault (6) completed.
        m_bIsFinished = true;
        uint64 flags = At<uint64>(ped, 0x584);
        At<uint64>(ped, 0x584) = flags & ~uint64(0x600);
        void* matrix = At<void*>(ped, 0x18);
        const CVector up = At<CVector>(matrix, 0x10);
        CVector vel;
        if (m_nHeightForPos == 6) {
            vel = CVector(up.x * 0.02f, up.y * 0.02f,
                          std::fmaf(up.z, 0.02f, -0.05f));
            flags = (flags & ~uint64(0x602)) | 2;
        } else {
            vel = CVector(up.x * 0.05f, up.y * 0.05f,
                          std::fmaf(up.z, 0.05f, -0.01f));
            flags = (flags & ~uint64(0x600)) | 3;
        }
        At<CVector>(ped, 0x68) = vel;
        At<uint64>(ped, 0x584) = flags;
        if (ExtIsPlayer(ped)) {
            // CEventSoundQuiet on the stack: editable-response
            // base, ped at +0x18, volume 50 at +0x20, time
            // -1 -> now at +0x24, position at +0x28.
            alignas(8) char event[0x34] = {};
            ExtEventEditableResponseCtor(event);
            At<void*>(event, 0) = vtEventSoundQuiet + 0x10;
            At<void*>(event, 0x18) = ped;
            At<float>(event, 0x20) = 50.0f;
            At<int32>(event, 0x24) = -1;
            ExtRegisterReference(ped,
                                 reinterpret_cast<void**>(
                                     event + 0x18));
            if (At<int32>(event, 0x24) == -1) {
                At<int32>(event, 0x24) = timerMs;
                At<CVector>(event, 0x28) = EntityPos(ped);
            }
            ExtEventGroupAdd(ExtGetEventGlobalGroup(), event,
                             false);
            At<void*>(event, 0) = vtEventSoundQuiet + 0x10;
            if (At<void*>(event, 0x18))
                ExtCleanUpOldReference(
                    At<void*>(event, 0x18),
                    reinterpret_cast<void**>(event + 0x18));
            ExtEventEditableResponseDtor(event);
        }
        if (m_pAnim)
            At<float>(m_pAnim, 0x34) = -8.0f;
        if (At<void*>(ped, 0x180) == ent)
            At<void*>(ped, 0x180) = nullptr;
        return true;
    }

tail:
    void* pad = ExtIsPlayer(ped) ? ExtGetPadFromPlayer(ped)
                                 : nullptr;
    if (m_pAnim && At<float>(m_pAnim, 0x30) == 1.0f) {
        const int16 id = At<int16>(m_pAnim, 0x44);
        const float cur = At<float>(m_pAnim, 0x38);
        const float total =
            At<float>(At<void*>(m_pAnim, 0x28), 0x18);
        auto advance = [this]() {
            m_bChangeAnimation = true;
            ++m_nHeightForAnim;
        };
        switch (id) {
        case 0x82:
        case 0x83:
            if (cur == total)
                advance();
            break;
        case 0x80:
            if (cur + At<float>(m_pAnim, 0x40) >= total) {
                if (m_bForceClimb ||
                    (pad && (ExtPadGetJump(pad) ||
                             ExtPadGetAutoClimb(pad))))
                    advance();
                StartAnim(ped);
            }
            break;
        case 0x81:
            if (m_bForceClimb ||
                (pad && (ExtPadGetJump(pad) ||
                         ExtPadGetAutoClimb(pad))))
                advance();
            break;
        case 0x85:
            if (cur + At<float>(m_pAnim, 0x40) >= total)
                advance();
            break;
        default: // 0x84 and anything else
            if (cur == total &&
                ((pad && ExtPadJumpJustDown(pad)) || m_bForceClimb))
                advance();
            break;
        }
    }
    if (pad && ExtPadGetAbortClimb(pad)) {
        MakeAbortable(ped, 1, nullptr);
    } else if ((m_nHeightForPos == 5 || m_nHeightForPos == 3) &&
               m_pAnim && (At<uint8>(m_pAnim, 0x46) & 1)) {
        // TestForStandUp inlined; finding an edge aborts.
        CVector tmp = AtEdgePoint(local, heading);
        CVector outPos;
        float outHeading;
        uint8 outSurface;
        if (ScanToGrab(ped, outPos, outHeading, outSurface, false,
                       true, false, &tmp))
            MakeAbortable(ped, 1, nullptr);
    } else if (m_nHeightForAnim == 3 && m_nHeightForPos <= 2 &&
               EntType(ent) != 2) {
        CVector tmp = AtEdgePoint(local, heading);
        CVector outPos;
        float outHeading;
        uint8 outSurface;
        if (!ScanToGrab(ped, outPos, outHeading, outSurface,
                        false, false, true, &tmp))
            m_nHeightForAnim = 5;
    }

    At<float>(ped, 0x6C8) = heading;
    At<float>(ped, 0x6C4) = heading;
    void* matrix = At<void*>(ped, 0x18);
    if (matrix) {
        const CVector saved = At<CVector>(matrix, 0x30);
        ExtMatrixSetRotate(matrix, 0.0f, 0.0f, heading);
        CVector& pos = At<CVector>(matrix, 0x30);
        pos = CVector(saved.x + pos.x, saved.y + pos.y,
                      saved.z + pos.z);
    } else {
        At<float>(ped, 0x14) = heading;
    }
    return false;
}

CEntity* CTaskSimpleClimb::ScanToGrab(CPed* ped, CVector& pos,
                                      float& heading,
                                      uint8& surface, bool force,
                                      bool standUp, bool vault,
                                      CVector* pedPosOverride) {
    if (!ms_ClimbColModel.m_pColData)
        CreateColModel();
    const CVector savedPos = EntityPos(ped);
    if (pedPosOverride)
        EntityPosRef(ped) = *pedPosOverride;

    pos = EntityPos(ped);
    void* pedMatrix = At<void*>(ped, 0x18);
    const CVector& up = At<CVector>(pedMatrix, 0x10);
    pos = CVector(std::fmaf(up.x, 10.0f, pos.x),
                  std::fmaf(up.y, 10.0f, pos.y),
                  std::fmaf(up.z, 10.0f, pos.z));
    // Sector range around the climb model's bound centre in
    // ped space (always the climb model, TERAMATI).
    const CVector centre = ExtMatrixTimesVector(
        pedMatrix, ms_ClimbColModel.m_sphereBound.m_vecCentre);
    const float radius = ms_ClimbColModel.m_sphereBound.m_fRadius;
    auto sectorOf = [](float v) {
        return static_cast<int32>(std::floor(v / 50.0f + 60.0f));
    };
    const int32 yMin = sectorOf(centre.y - radius);
    const int32 yMax = sectorOf(centre.y + radius);
    const int32 xMin = sectorOf(centre.x - radius);
    const int32 xMax = sectorOf(centre.x + radius);

    if (worldScanCode == 0xFFFF) {
        ExtClearScanCodes();
        worldScanCode = 1;
    } else {
        ++worldScanCode;
    }

    CEntity* result = nullptr;
    if (yMin <= yMax && xMin <= xMax) {
        for (int32 y = yMin; y <= yMax; ++y) {
            for (int32 x = xMin; x <= xMax; ++x) {
                auto clamp120 = [](int32 v) {
                    if (v < 0)
                        v = 0;
                    return v < 119 ? v : 119;
                };
                const int32 sector =
                    clamp120(x) + clamp120(y) * 120;
                const int32 repeat =
                    (x & 0xF) | ((y & 0xF) << 4);
                CEntity* r1 = ScanToGrabSectorList(
                    *reinterpret_cast<CPtrList*>(
                        worldSectors + sector * 16),
                    ped, pos, heading, surface, force, standUp,
                    vault);
                CEntity* r2 = ScanToGrabSectorList(
                    *reinterpret_cast<CPtrList*>(
                        worldRepeatSectors + repeat * 24 + 16),
                    ped, pos, heading, surface, force, standUp,
                    vault);
                if (!r2)
                    r2 = ScanToGrabSectorList(
                        *reinterpret_cast<CPtrList*>(
                            worldRepeatSectors + repeat * 24),
                        ped, pos, heading, surface, force,
                        standUp, vault);
                if (r1 == reinterpret_cast<CEntity*>(1) ||
                    r2 == reinterpret_cast<CEntity*>(1))
                    return nullptr; // ped pos NOT restored
                CEntity* ent = r2 ? r2 : r1;
                if (ent) {
                    if ((standUp || vault) && pedPosOverride) {
                        EntityPosRef(ped) = savedPos;
                        return nullptr;
                    }
                    result = ent;
                    if (standUp || vault)
                        return ent; // pos/heading as scanned
                }
            }
        }
    }
    if (pedPosOverride)
        EntityPosRef(ped) = savedPos;
    if (!result)
        return nullptr;
    if (HasTransform(result)) {
        EnsureMatrix(result);
        alignas(8) char inv[0x50];
        ExtInvertMatrix(inv, At<void*>(result, 0x18));
        pos = ExtMatrixTimesVector(inv, pos);
        ExtMatrixDtor(inv);
        heading -= EntHeading(result);
    }
    return result;
}

namespace {

// Accept/reject a collision point as a handhold. Returns
// 0 = continue, 1 = blocked sentinel, 2 = accepted (pos /
// heading / surface written). Shared by the two ProcessColModels
// passes in ScanToGrabSectorList (TERAMATI duplicated code).
int32 CheckColPoint(const char* colPt, CPed* ped, CVector& pos,
                    float& heading, uint8& surface, bool firstPass,
                    bool forceLowFat, bool forceAnyFat) {
    const CVector& normal = At<CVector>(colPt, 0x10);
    const uint8 piece = At<uint8>(colPt, 0x21);
    if (firstPass) {
        if (!ExtCanClimb(surfaceInfos, At<uint8>(colPt, 0x23)))
            goto pieceReject;
        if (piece == 0x10)
            return 0;
        if (piece == 4 || piece == 10)
            return 1;
        if (!forceLowFat) {
            if (piece <= 0x11 && ((1u << piece) & 0x200820u))
                goto pieceReject;
        } else if (!forceAnyFat) {
            if (piece <= 0x12 && ((1u << piece) & 0x41040u))
                return 0;
        }
    }
    if (normal.x <= 0.05f && normal.x >= -0.05f &&
        normal.y <= 0.05f && normal.y >= -0.05f) {
        pos = At<CVector>(colPt, 0);
        if (firstPass)
            heading = At<float>(ped, 0x6C4);
        surface = At<uint8>(colPt, 0x23);
        return 4; // flat accept (edge pass does not set result)
    }
    {
        CVector n = normal;
        const CVector& pt = At<CVector>(colPt, 0);
        const CVector pedPos = EntityPos(ped);
        float dot = n.x * (pt.x - pedPos.x) +
                    n.y * (pt.y - pedPos.y);
        if (dot < 0.0f)
            n = CVector(-n.x, -n.y, -n.z);
        void* matrix = At<void*>(ped, 0x18);
        const CVector& up = At<CVector>(matrix, 0x10);
        float upDot = n.y * up.y;
        upDot = std::fmaf(n.x, up.x, upDot);
        upDot = std::fmaf(n.z, up.z, upDot);
        if (upDot <= 0.3f)
            return firstPass ? 3 : 0; // 3: still run edge pass
        pos = pt;
        heading = std::atan2(-n.x, n.y);
        surface = At<uint8>(colPt, 0x23);
        return 2;
    }
pieceReject:
    if (piece <= 10 && ((1u << piece) & 0x41Fu))
        return 1;
    return 0;
}

} // namespace

CEntity* CTaskSimpleClimb::ScanToGrabSectorList(
    CPtrList& list, CPed* ped, CVector& pos, float& heading,
    uint8& surface, bool force, bool standUp, bool vault) {
    // static CMatrix matTestForEdge (0x50 bytes, attach ptr
    // zeroed by its ctor in the original).
    alignas(8) static char matTestForEdge[0x50] = {};

    void* swim = ExtGetTaskSwim(At<void*>(ped, 0x538));
    int32 fatMod = 0;
    if (At<void*>(ped, 0x540) &&
        ExtGetTaskSwim(At<void*>(ped, 0x538)))
        // Quirk: the swim task pointer itself is passed as
        // the ability enum (TERAMATI 0x64A358, w0 untouched).
        fatMod = static_cast<int32>(ExtGetFatAndMuscleModifier(
            static_cast<int32>(
                reinterpret_cast<uintptr_t>(swim))));

    CColModel* model = vault ? &ms_VaultColModel
                             : &ms_ClimbColModel;
    if (standUp)
        model = &ms_StandupColModel;
    void* pedMatrix = At<void*>(ped, 0x18);
    const CVector centre = ExtMatrixTimesVector(
        pedMatrix, model->m_sphereBound.m_vecCentre);
    const float radius = model->m_sphereBound.m_fRadius;

    const bool forceLowFat = fatMod < 1 && force;
    const bool forceAnyFat = fatMod < 1 || (fatMod == 1 && force);
    CEntity* result = nullptr;

    struct Node {
        void* ent;
        Node* next;
    };
    Node* node = At<Node*>(&list, 0);
    while (node) {
        void* ent = node->ent;
        node = node->next;
        if (At<uint16>(ent, 0x48) == worldScanCode)
            continue;
        At<uint16>(ent, 0x48) = worldScanCode;
        const uint64 flags = At<uint64>(ent, 0x28);
        if (!(flags & 1))
            continue;
        const int32 type = EntType(ent);
        bool candidate = type == 1;
        if (!candidate && type == 4) {
            const int32 score =
                ((flags & 0x40004) ? 1 : 0) +
                ((At<uint8>(ent, 0x64) & 4) >> 2);
            candidate = score == 1 && !(At<uint8>(ent, 0x64) & 0x40);
        }
        if (!candidate && type == 2) {
            if (standUp || vault) {
                candidate = true;
            } else if (swim && At<int32>(ent, 0x738) == 5) {
                candidate = true;
            } else if (At<int32>(ent, 0x738) == 6) {
                const CVector& vel = At<CVector>(ent, 0x68);
                float speed = vel.y * vel.y;
                speed = std::fmaf(vel.x, vel.x, speed);
                speed = std::fmaf(vel.z, vel.z, speed);
                candidate = std::sqrt(speed) < 0.1f;
            }
        }
        if (!candidate)
            continue;

        const CVector boundCentre = ExtGetBoundCentre(ent);
        const CVector diff(centre.x - boundCentre.x,
                           centre.y - boundCentre.y,
                           centre.z - boundCentre.z);
        float dist = diff.y * diff.y;
        dist = std::fmaf(diff.x, diff.x, dist);
        dist = std::fmaf(diff.z, diff.z, dist);
        dist = std::sqrt(dist);
        void* modelInfo =
            modelInfoPtrs[At<int16>(ent, 0x32)];
        void* entColModel = At<void*>(modelInfo, 0x30);
        if (dist >= radius + At<float>(entColModel, 0x24))
            continue;

        // Boat-like vehicles: hide their spheres for the test.
        int32 savedSpheres = -1;
        if (type == 2 && At<int32>(ent, 0x738) == 5) {
            void* data = At<void*>(ExtGetColModel(ent), 0x30);
            savedSpheres = At<uint16>(data, 0);
            void* data2 = At<void*>(ExtGetColModel(ent), 0x30);
            At<uint16>(data2, 0) = 0;
        }
        auto restoreSpheres = [&]() {
            if (savedSpheres >= 0 && type == 2) {
                void* data = At<void*>(ExtGetColModel(ent), 0x30);
                At<uint16>(data, 0) =
                    static_cast<uint16>(savedSpheres);
            }
        };

        EnsureMatrix(ent);
        const int32 hits = ExtProcessColModels(
            pedMatrix, model, At<void*>(ent, 0x18),
            ExtGetColModel(ent), worldTempColPts, nullptr, nullptr,
            false);
        if (hits < 1) {
            restoreSpheres();
            continue;
        }
        if (standUp || vault) {
            result = static_cast<CEntity*>(ent);
            restoreSpheres();
            continue;
        }
        const char* colPt = worldTempColPts;
        const uint8 piece = At<uint8>(colPt, 0x21);
        int32 verdict;
        if (static_cast<uint32>(piece - 2) < 3) {
            verdict = 0;
            if (piece <= 10 && ((1u << piece) & 0x41Fu))
                verdict = 1;
        } else {
            if (hits < 2) {
                restoreSpheres();
                return reinterpret_cast<CEntity*>(1);
            }
            const CVector& pt = At<CVector>(colPt, 0);
            bool check = pt.z > pos.z;
            if (!check) {
                const CVector& up = At<CVector>(pedMatrix, 0x10);
                float dot = (pt.y - pos.y) * up.y;
                dot = std::fmaf(pt.x - pos.x, up.x, dot);
                dot = std::fmaf(pt.z - pos.z, up.z, dot);
                check = dot < 0.0f;
            }
            verdict = check ? CheckColPoint(colPt, ped, pos,
                                            heading, surface, true,
                                            forceLowFat,
                                            forceAnyFat)
                            : (piece <= 10 &&
                                       ((1u << piece) & 0x41Fu)
                                   ? 1
                                   : 0);
        }
        if (verdict == 1) {
            restoreSpheres();
            return reinterpret_cast<CEntity*>(1);
        }
        if (verdict == 2 || verdict == 4)
            result = static_cast<CEntity*>(ent);
        if (verdict == 0) {
            restoreSpheres();
            continue;
        }
        // Edge pass: retest with the find-edge model at the
        // collision point (also after an accept, TERAMATI).
        ExtMatrixAssign(matTestForEdge, pedMatrix);
        const CVector& pt = At<CVector>(colPt, 0);
        ExtMatrixSetTranslateOnly(matTestForEdge, pt.x, pt.y,
                                  pt.z);
        EnsureMatrix(ent);
        const int32 edgeHits = ExtProcessColModels(
            matTestForEdge, &ms_FindEdgeColModel,
            At<void*>(ent, 0x18), ExtGetColModel(ent),
            worldTempColPts, nullptr, nullptr, false);
        if (edgeHits >= 1) {
            const int32 edgeVerdict = CheckColPoint(
                colPt, ped, pos, heading, surface, false,
                forceLowFat, forceAnyFat);
            if (edgeVerdict == 2)
                result = static_cast<CEntity*>(ent);
        }
        restoreSpheres();
    }
    return result;
}

namespace {

struct SphereDef {
    float y;
    float z;
};

// Sphere centres (x always 0), radius per model; surface and
// piece are the sphere index, lighting 0xFF (TERAMATI).
void BuildColModel(CColModel& model, float radius,
                   const SphereDef* spheres, int32 count,
                   float boundRadius, const CVector& boundCentre,
                   const CVector& boxMin, const CVector& boxMax) {
    ExtAllocateData(&model, count, 0, 0, 0, 0, false);
    char* array = At<char*>(model.m_pColData, 0x8);
    for (int32 i = 0; i < count; ++i)
        ExtColSphereSet(array + i * 0x14, radius,
                        CVector(0.0f, spheres[i].y, spheres[i].z),
                        static_cast<uint8>(i),
                        static_cast<uint8>(i), 0xFF);
    ExtSphereSet(&model.m_sphereBound, boundRadius, boundCentre);
    ExtBoxSet(&model.m_boxBound, boxMin, boxMax);
    model.m_level = 0;
}

} // namespace

bool CTaskSimpleClimb::CreateColModel() {
    static const SphereDef kClimb[] = {
        {-0.06f, 1.2f}, {-0.06f, 1.7f}, {-0.06f, 2.2f},
        {-0.06f, 2.5f}, {0.5f, 2.9f},   {0.5f, 2.4f},
        {0.5f, 1.9f},   {0.5f, 1.4f},   {0.5f, 0.9f},
        {0.5f, 0.4f},   {1.0f, 2.9f},   {1.0f, 2.4f},
        {1.0f, 1.9f},   {1.0f, 1.4f},   {1.0f, 0.9f},
        {1.0f, 0.4f},   {1.5f, 2.9f},   {1.5f, 2.4f},
        {1.5f, 1.9f},   {1.5f, 1.4f},   {1.5f, 0.9f},
        {1.5f, 0.4f}};
    BuildColModel(ms_ClimbColModel, 0.4f, kClimb, 22, 2.02f,
                  CVector(0.0f, 0.75f, 1.65f),
                  CVector(-0.4f, -0.46f, 0.0f),
                  CVector(0.4f, 1.9f, 3.3f));

    static const SphereDef kStandup[] = {
        {0.6f, 1.2f}, {0.6f, 1.3f}, {0.6f, 0.85f}, {0.3f, 0.65f},
        {0.0f, 2.9f}, {0.0f, 0.1f}, {0.0f, -0.3f}};
    BuildColModel(ms_StandupColModel, 0.35f, kStandup, 7, 1.5f,
                  CVector(0.0f, 0.3f, 0.7f),
                  CVector(-0.35f, -0.35f, -0.65f),
                  CVector(0.35f, 0.95f, 2.1f));

    static const SphereDef kVault[] = {
        {1.1f, -0.2f}, {1.1f, 0.2f},  {1.1f, 0.6f},
        {0.7f, 0.6f},  {0.35f, 0.6f}, {0.0f, 0.6f}};
    BuildColModel(ms_VaultColModel, 0.3f, kVault, 6, 1.15f,
                  CVector(0.0f, 0.5f, 0.1f),
                  CVector(-0.35f, -0.35f, -0.6f),
                  CVector(0.35f, 1.3f, 0.85f));

    static const SphereDef kFindEdge[] = {
        {-0.5f, 2.9f},  {-0.5f, 0.3f},  {-0.5f, 0.1f},
        {-0.5f, -0.1f}, {-0.3f, 2.9f},  {-0.3f, 0.3f},
        {-0.3f, 0.1f},  {-0.3f, -0.1f}, {-0.1f, 2.9f},
        {-0.1f, 0.3f},  {-0.1f, 0.1f},  {-0.1f, -0.1f},
        {0.1f, 2.9f},   {0.1f, 0.3f},   {0.1f, 0.1f},
        {0.1f, -0.1f}};
    // Bound sphere centre (0,-0.2,0.2) does not cover the
    // z=2.9 spheres: quirk kept (TERAMATI).
    BuildColModel(ms_FindEdgeColModel, 0.3f, kFindEdge, 16, 0.9f,
                  CVector(0.0f, -0.2f, 0.2f),
                  CVector(-0.3f, -0.8f, -0.4f),
                  CVector(0.3f, 0.4f, 0.8f));
    return true;
}
