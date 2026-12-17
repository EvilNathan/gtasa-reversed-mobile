// CTaskSimpleJump — see TaskSimpleJump.h. Bodies reimplemented
// from the arm64 disassembly at 0x646B90..0x647668 and
// 0x64D610..0x64D73C (Clone/GetTaskType/Serialize) of the
// locked target build. Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where the
// owning class is not reversed yet):
//   CPed/CEntity: +0x08 simple-transform pos, +0x18 matrix*
//     (forward column at +0x10, right at +0x00, translation
//     at +0x30), +0x20 clump, +0x28 flag byte (bit 4 gates
//     HasPedHitHead), +0x32 model index (int16), +0x68
//     velocity xy, +0x538 intelligence* (event handler at
//     +0x68 inside it), +0x540 player-data ptr (non-null
//     gates the fat/muscle modifier), +0x584 flags (uint64;
//     bit 0 cleared and bit 9 set in Launch, bit 28 = blood
//     footprints pending), +0x5E0/+0x5E8 foot bone nodes
//     (bone id int32 at +0x18 in a node), +0x698 int32 (bit
//     3 set when StartLaunchAnim refuses), +0x6C4 heading,
//     +0x6C8 heading copy, +0x6D8 ground entity*,
//     +0x6EC CVector dotted with the forward on steep
//     slopes, +0x92C uint32 blood counter. Vtable slot 14
//     (bool arg, bool result) is called in HasPedHitHead
//     (name BELUM TERBUKTI).
//   CAnimBlendAssociation: +0x28 hierarchy ptr (total time
//     float at +0x18 inside it), +0x30 blend amount, +0x34
//     blend delta, +0x38 current time, +0x3C speed, +0x46
//     flags (uint16; bit 2 set on abort, bit 3 set on the
//     facing-wall anim).
//   CColModel (via CModelInfo::ms_modelInfoPtrs[model] ->
//     +0x30): +0x30 collision-data ptr; inside it +0x00
//     sphere count (int16), +0x08 sphere array (stride
//     0x14, centre at +0x00, radius at +0x0C).

#include "TaskSimpleJump.h"

CVector ExtMatrixMulVector(const void* matrix, const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");


#include <cmath>
#include <cstddef>
#include <cstdlib>

namespace {

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}
template <typename T>
const T& At(const void* p, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + offset);
}

using AnimCallback = void (*)(CAnimBlendAssociation*, void*);

// --- externals (asm labels, original mangled names) ------------
extern "C" {
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtTestForClimb(void* ped, CVector& pos, float& heading,
                      uint8& surface, bool a)
    asm("_ZN16CTaskSimpleClimb12TestForClimbEP4CPedR7CVectorRfRhb");
void ExtEventEditableResponseCtor(void* self)
    asm("_ZN22CEventEditableResponseC2Ev");
void ExtEventEditableResponseDtor(void* self)
    asm("_ZN22CEventEditableResponseD2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtGetEventGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void ExtEventGroupAdd(void* group, void* event, bool a)
    asm("_ZN11CEventGroup3AddER6CEventb");
int32 ExtGetCurrentEventType(const void* handler)
    asm("_ZNK13CEventHandler19GetCurrentEventTypeEv");
void* ExtTestSphereAgainstWorld(CVector pos, float radius,
                                void* entity, bool a, bool b,
                                bool c, bool d, bool e, bool f)
    asm("_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb");
void* ExtGetAssociation(void* clump, uint32 anim)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
float ExtGetFatAndMuscleModifier(int32 ability)
    asm("_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities");
void ExtApplyMoveForce(void* physical, CVector force)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
bool ExtBlood() asm("_ZN13CLocalisation5BloodEv");
void* ExtGetAnimHierarchyFromSkinClump(void* clump)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
int32 ExtRpHAnimIDGetIndex(void* hierarchy, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
void* ExtRpHAnimHierarchyGetMatrixArray(void* hierarchy)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
void ExtRwV3dTransformPoints(CVector* out, const CVector* in,
                             int32 count, const void* matrix)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
void ExtAddPermanentShadow(uint8 type, void* tex, CVector* pos,
                           float forwardX, float forwardY,
                           float sideX, float sideY,
                           int16 brightness, uint8 red,
                           uint8 green, uint8 blue, float depth,
                           uint32 duration, float scale)
    asm("_ZN8CShadows18AddPermanentShadowEhP9RwTextureP7CVectorffffshhhfjf");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
bool ExtIsSteepSlope(void* surfaceInfos, uint32 surface)
    asm("_ZN14SurfaceInfos_c12IsSteepSlopeEj");
bool ExtIsPlayerAllowedToGoInThisDirection(void* ped,
                                           CVector direction,
                                           float distance)
    asm("_ZN10CGameLogic34IsPlayerAllowedToGoInThisDirectionEP10CPlayerPed7CVectorf");
void ExtSetFinishCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtDefaultAnimCB(CAnimBlendAssociation* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern int32 currArea asm("_ZN5CGame8currAreaE");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern uint8 useDataFence asm("UseDataFence");
extern uint8 cheatsActive[] asm("_ZN6CCheat15m_aCheatsActiveE");
extern void** modelInfoPtrs
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern void* bloodPoolTex asm("gpBloodPoolTex");
extern char surfaceInfos[] asm("g_surfaceInfos");
extern void* eventSoundQuietVTable[]
    asm("_ZTV16CEventSoundQuiet");
} // extern "C"

template <typename Ret, typename... Args>
Ret VCall(const void* obj, std::size_t slot, Args... args) {
    using Fn = Ret (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(obj, 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj, args...);
}

// Position the way the original reads it inline: matrix
// translation when a matrix is allocated, else the simple
// transform at +0x08 (TERAMATI).
CVector& EntityPos(void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    return matrix ? At<CVector>(matrix, 0x30)
                  : At<CVector>(entity, 0x8);
}
const CVector& MatrixForward(const void* ped) {
    return At<CVector>(At<void*>(ped, 0x18), 0x10);
}

// CEventSoundQuiet on the stack, added to the global group
// (inlined in the original; field writes TERAMATI: vtable,
// source entity at +0x18 with a registered reference, volume
// 45.0f at +0x20, -1 at +0x24 which then triggers the
// time/position fill from the source — quirk kept as
// written).
void AddSoundQuietEvent(void* entity) {
    alignas(8) char event[0x38];
    ExtEventEditableResponseCtor(event);
    At<void*>(event, 0) = eventSoundQuietVTable + 2;
    At<void*>(event, 0x18) = entity;
    At<float>(event, 0x20) = 45.0f;
    At<int32>(event, 0x24) = -1;
    At<CVector>(event, 0x28) = CVector(0.0f, 0.0f, 0.0f);
    if (entity)
        ExtRegisterReference(
            entity, reinterpret_cast<void**>(event + 0x18));
    if (At<int32>(event, 0x24) == -1) {
        void* source = At<void*>(event, 0x18);
        At<uint32>(event, 0x24) = timerMs;
        At<CVector>(event, 0x28) = EntityPos(source);
    }
    ExtEventGroupAdd(ExtGetEventGlobalGroup(), event, false);
    void* source = At<void*>(event, 0x18);
    At<void*>(event, 0) = eventSoundQuietVTable + 2;
    if (source)
        ExtCleanUpOldReference(
            source, reinterpret_cast<void**>(event + 0x18));
    ExtEventEditableResponseDtor(event);
}

// One bloody footprint shadow at a foot bone (inlined twice
// in Launch; offsets TERAMATI). forward/right are the ped
// matrix columns, read once by the caller.
void AddFootprintShadow(void* ped, int32 boneNodeOffset,
                        const CVector& forward,
                        const CVector& right) {
    CVector pos(0.0f, 0.0f, 0.0f);
    void* hierarchy =
        ExtGetAnimHierarchyFromSkinClump(At<void*>(ped, 0x20));
    void* node = At<void*>(ped, boneNodeOffset);
    const int32 index =
        ExtRpHAnimIDGetIndex(hierarchy, At<int32>(node, 0x18));
    char* matrices = static_cast<char*>(
        ExtRpHAnimHierarchyGetMatrixArray(hierarchy));
    ExtRwV3dTransformPoints(&pos, &pos, 1,
                            matrices + index * 0x40);
    pos.x += forward.x * 0.2f;
    pos.y += forward.y * 0.2f;
    pos.z += forward.z * 0.2f + -0.1f;
    ExtAddPermanentShadow(1, bloodPoolTex, &pos, forward.x * 0.26f,
                          forward.y * 0.26f, right.x * 0.14f,
                          right.y * 0.14f, 255, 255, 0, 0, 4.0f,
                          3000, 1.0f);
}

} // namespace

// --- statics ----------------------------------------------------
const float CTaskSimpleJump::ms_fMinJumpSpeed = 0.1f;
const float CTaskSimpleJump::ms_fRunJumpSpeed = 0.17f;
const float CTaskSimpleJump::ms_fSprintJumpSpeed = 0.22f;
const float CTaskSimpleJump::ms_fPedJumpForce = 4.5f;
const float CTaskSimpleJump::ms_fPlayerPedJumpForce = 8.5f;

// --- ctor / dtor / clone ---------------------------------------
// 0x646B90. The four state bools at 0x30..0x33 are zeroed as
// one word; m_vecEdge/m_fEdgeHeading/m_nEdgeSurfaceType are
// left indeterminate (quirk, TERAMATI).
CTaskSimpleJump::CTaskSimpleJump(bool forceEdgeSearch)
    : m_pClimbEnt(nullptr), m_bIsFinished(false),
      m_bHasHitHead(false), m_bFacingWall(false),
      m_bHasPedJumped(false),
      m_bForceEdgeSearch(forceEdgeSearch),
      m_bUsePlayerLaunchForce(false), m_pAnim(nullptr) {}

// 0x646BD8. The anim callback is reset to the default (the
// anim itself is not blended out here, unlike MakeAbortable)
// and the climb entity reference is dropped (TERAMATI).
CTaskSimpleJump::~CTaskSimpleJump() {
    if (m_pAnim)
        ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
    if (m_pClimbEnt)
        ExtCleanUpOldReference(
            m_pClimbEnt,
            reinterpret_cast<void**>(&m_pClimbEnt));
}

// 0x64D610. Only the two ctor-adjacent bools carry over.
CTask* CTaskSimpleJump::Clone() const {
    CTaskSimpleJump* clone = new CTaskSimpleJump(m_bForceEdgeSearch);
    clone->m_bUsePlayerLaunchForce = m_bUsePlayerLaunchForce;
    return clone;
}

int32 CTaskSimpleJump::GetTaskType() const { return 210; }

// 0x64D680. Saves the type (via the vtable, TERAMATI) and
// m_bForceEdgeSearch as a single byte straight from the
// member.
void CTaskSimpleJump::Serialize() {
    const int32 type = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = type;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 210) {
        ExtClassSerializeError(210, GetTaskType());
        return;
    }
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(&m_bForceEdgeSearch, 1);
}

// 0x646C90.
bool CTaskSimpleJump::MakeAbortable(CPed* ped, int32 priority,
                                    const CEvent* event) {
    (void)ped;
    (void)event;
    if (m_pAnim) {
        At<uint16>(m_pAnim, 0x46) |= 0x4;
        At<float>(m_pAnim, 0x34) = -4.0f; // 0xC0800000 (device A/B r2)
    }
    return priority == 2;
}

// 0x646CBC.
bool CTaskSimpleJump::ProcessPed(CPed* ped) {
    if (!m_bIsFinished) {
        if (m_pAnim)
            return false;
        if (StartLaunchAnim(ped)) {
            m_bHasPedJumped = true;
            return m_bIsFinished;
        }
        m_bHasPedJumped = false;
        return true;
    }
    if ((ExtIsPlayer(ped) || m_bForceEdgeSearch) &&
        currArea == 0) {
        // The previous climb entity is overwritten without
        // dropping its reference (quirk, TERAMATI).
        m_pClimbEnt = static_cast<CEntity*>(ExtTestForClimb(
            ped, m_vecEdge, m_fEdgeHeading, m_nEdgeSurfaceType,
            true));
    }
    if (!m_pClimbEnt)
        HasPedHitHead(ped);
    if (m_bHasHitHead) {
        if (ExtIsPlayer(ped))
            AddSoundQuietEvent(ped);
        return true;
    }
    Launch(ped);
    return true;
}

// 0x646E74.
bool CTaskSimpleJump::HasPedHitHead(CPed* ped) {
    if (At<uint8>(ped, 0x28) & 0x10)
        return false;
    void* intelligence = At<void*>(ped, 0x538);
    if (ExtGetCurrentEventType(
            static_cast<char*>(intelligence) + 0x68) == 0x5D)
        return false;

    void* colModel =
        At<void*>(modelInfoPtrs[At<int16>(ped, 0x32)], 0x30);
    void* colData = At<void*>(colModel, 0x30);
    char* spheres = At<char*>(colData, 0x8);

    const CVector& forward = MatrixForward(ped);
    CVector pos = EntityPos(ped);
    pos.x += forward.x * 0.25f;
    pos.y += forward.y * 0.25f;
    // Sphere 2 centre z (offset 2*0x14 + 0x08, TERAMATI).
    pos.z += forward.z * 0.25f +
             (At<float>(spheres, 0x30) + 0.25f);
    m_bFacingWall = ExtTestSphereAgainstWorld(
                        pos, 0.25f, nullptr, true, true, false,
                        true, false, false) != nullptr;

    const CVector oldPos = EntityPos(ped);
    EntityPos(ped) = ExtMatrixMulVector(
        At<void*>(ped, 0x18), CVector(0.0f, 0.0f, 0.75f));

    const int16 sphereCount = At<int16>(colData, 0x0);
    for (int32 i = 0; i < sphereCount; ++i)
        At<float>(spheres, i * 0x14 + 0xC) = 0.3f;
    if (VCall<bool>(ped, 14, false))
        m_bHasHitHead = true;
    EntityPos(ped) = oldPos;
    for (int32 i = 0; i < sphereCount; ++i)
        At<float>(spheres, i * 0x14 + 0xC) = 0.35f;
    return m_bHasHitHead;
}

// 0x647078.
void CTaskSimpleJump::Launch(CPed* ped) {
    void* clump = At<void*>(ped, 0x20);
    float speed;
    if (void* anim = ExtGetAssociation(clump, 2)) {
        speed = 0.17f + 0.05f * At<float>(anim, 0x30);
    } else {
        speed = 0.1f;
        if (void* anim = ExtGetAssociation(clump, 1))
            speed += 0.07f * At<float>(anim, 0x30);
    }

    float force = (ExtIsPlayer(ped) || m_bUsePlayerLaunchForce)
                      ? 8.5f
                      : 4.5f;
    if (At<void*>(ped, 0x540)) {
        // The modifier is fetched twice, once per value
        // (TERAMATI).
        speed *= ExtGetFatAndMuscleModifier(2);
        force *= ExtGetFatAndMuscleModifier(2);
    }
    if (cheatsActive[0x44] && ExtIsPlayer(ped))
        force *= 10.0f;
    ExtApplyMoveForce(ped, CVector(0.0f, 0.0f, force));

    if (m_bFacingWall) {
        At<float>(ped, 0x68) = 0.0f;
        At<float>(ped, 0x6C) = 0.0f;
    } else {
        const float velX = At<float>(ped, 0x68);
        const float velY = At<float>(ped, 0x6C);
        void* ground = At<void*>(ped, 0x6D8);
        if ((velX * velX + velY * velY < speed * speed ||
             ground) &&
            !m_pClimbEnt) {
            const float heading = At<float>(ped, 0x6C4);
            At<float>(ped, 0x68) =
                -std::sin(heading) * speed +
                (ground ? At<float>(ground, 0x68) : 0.0f);
            At<float>(ped, 0x6C) =
                std::cos(heading) * speed +
                (ground ? At<float>(ground, 0x6C) : 0.0f);
        }
    }

    // Clear bit 0, set bit 9 (the original ANDs with ~0x201
    // then ORs 0x200, TERAMATI).
    uint64& flags = At<uint64>(ped, 0x584);
    flags = (flags & ~uint64(0x201)) | 0x200;

    if (!m_pClimbEnt) {
        if (m_bFacingWall) {
            void* anim =
                ExtBlendAnimation(clump, 0, 0x80, 8.0f);
            At<uint16>(anim, 0x46) |= 0x8;
        } else {
            ExtBlendAnimation(clump, 0, 0x76, 8.0f);
        }
    }
    if (!(At<uint8>(ped, 0x587) & 0x10))
        return;
    if (!ExtBlood())
        return;

    const CVector& forward = MatrixForward(ped);
    const CVector& right = At<CVector>(At<void*>(ped, 0x18), 0x0);
    AddFootprintShadow(ped, 0x5E0, forward, right);
    AddFootprintShadow(ped, 0x5E8, forward, right);

    uint32& bloodCounter = At<uint32>(ped, 0x92C);
    if (bloodCounter >= 0x29) {
        bloodCounter -= 0x28;
    } else {
        bloodCounter = 0;
        flags &= ~(uint64(1) << 28);
    }
}

// 0x64746C.
bool CTaskSimpleJump::StartLaunchAnim(CPed* ped) {
    void* clump = At<void*>(ped, 0x20);
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtGetAssociation(clump, 0x74));
    if (m_pAnim)
        return false;
    m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtGetAssociation(clump, 0x75));
    if (m_pAnim)
        return false;

    bool refused;
    if (ExtIsSteepSlope(surfaceInfos, At<uint8>(ped, 0xEA))) {
        const CVector& forward = MatrixForward(ped);
        const CVector& vec = At<CVector>(ped, 0x6EC);
        refused = forward.x * vec.x + forward.y * vec.y +
                      forward.z * vec.z <
                  0.0f;
    } else {
        refused = ExtIsPlayer(ped) &&
                  !ExtIsPlayerAllowedToGoInThisDirection(
                      ped, MatrixForward(ped), 5.0f);
    }
    if (refused) {
        At<int32>(ped, 0x698) |= 0x8;
        return false;
    }

    // Phase from whichever locomotion anim is blended in
    // enough; the exact fall-through between anims 2/1/0 is
    // TERAMATI (see header quirk notes).
    float phase = 0.0f;
    void* anim = ExtGetAssociation(clump, 2);
    if (!anim || At<float>(anim, 0x30) < 0.3f) {
        void* anim1 = ExtGetAssociation(clump, 1);
        if (anim1 && At<float>(anim1, 0x30) >= 0.3f) {
            anim = anim1;
        } else if (!anim1 || At<float>(anim1, 0x30) < 0.3f) {
            anim = ExtGetAssociation(clump, 0);
        }
    }
    if (anim && At<float>(anim, 0x30) > 0.3f) {
        phase = At<float>(anim, 0x38) /
                    At<float>(At<void*>(anim, 0x28), 0x18) +
                0.367f;
        if (phase > 1.0f)
            phase -= 1.0f;
    }

    m_pAnim = static_cast<CAnimBlendAssociation*>(
        ExtBlendAnimation(clump, 0, phase < 0.5f ? 0x74 : 0x75,
                          8.0f));
    if (At<void*>(ped, 0x540))
        At<float>(m_pAnim, 0x3C) = ExtGetFatAndMuscleModifier(2);
    ExtSetFinishCallback(m_pAnim, FinishAnimLaunchCB, this);
    At<float>(ped, 0x6C8) = At<float>(ped, 0x6C4);
    return true;
}

// 0x647658.
void CTaskSimpleJump::FinishAnimLaunchCB(
    CAnimBlendAssociation* anim, void* data) {
    (void)anim;
    CTaskSimpleJump* task = static_cast<CTaskSimpleJump*>(data);
    task->m_pAnim = nullptr;
    task->m_bIsFinished = true;
}
