// CTaskComplexInAirAndLand — see TaskComplexInAirAndLand.h.
// Bodies reimplemented from the arm64 disassembly at
// 0x644CD0..0x645328, 0x64D008..0x64D150 and 0x585070
// (CreateTask) of the locked target build. Reversed, NOT
// verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where
// the owning class is not reversed yet):
//   CPed/CEntity: +0x18 matrix* (translation at +0x30, or
//     the position vector at +0x08 when no matrix),
//     +0x70 velocity z, +0x198 ped audio entity,
//     +0x540 player-data* (clothes desc at +0x08, float at
//     +0x20 compared against 1.5 — name BELUM TERBUKTI).
//   CAnimBlendAssociation: +0x34 blend delta, +0x44 anim id
//     (uint16), +0x46 flags (uint16; bit 2 set when the
//     falling-to-death anim is finished off).
// The InAir/Land/Climb subtasks are built through their
// reversed headers/ctors (their ctors were inlined in the
// original, byte-equal field writes TERAMATI); Fall/GetUp
// have no reversed header yet and are built inline like
// TaskComplexFallAndGetUp.cpp does.

#include "TaskComplexInAirAndLand.h"

#include <cstdlib>
#include <cstring>

#include "TaskSimpleClimb.h" // CTaskSimpleClimb (254, reversed)
#include "TaskSimpleLand.h"  // CTaskSimpleLand (242, reversed)
// TaskSimpleInAir.h carries its own CTaskTimer, identical to
// the one already pulled in via TaskComplexFollowNodeRoute.h;
// rename it for this include until dedupe (layout unchanged).
#define CTaskTimer CTaskTimerInAir
#include "TaskSimpleInAir.h" // CTaskSimpleInAir (241, reversed)
#undef CTaskTimer

namespace {

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

using AnimCallback = void (*)(CAnimBlendAssociation*, void*);

// --- externals (asm labels, original mangled names) ------------
extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void* ExtGetPadFromPlayer(void* ped)
    asm("_ZN10CPlayerPed16GetPadFromPlayerEv");
int16 ExtGetPedWalkLeftRight(void* pad)
    asm("_ZN4CPad19GetPedWalkLeftRightEv");
int16 ExtGetPedWalkUpDown(void* pad)
    asm("_ZN4CPad16GetPedWalkUpDownEv");
void ExtPedAudioEvent(void* audio, int32 event, float a, float b,
                      void* physical, uint8 c, int32 delay,
                      uint32 d)
    asm("_ZN17CAEPedAudioEntity13AddAudioEventEiffP9CPhysicalhij");
bool ExtGetIsWearingBalaclava(void* clothesDesc)
    asm("_ZN15CPedClothesDesc21GetIsWearingBalaclavaEv");
void ExtSetFinishCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtDefaultAnimCB(CAnimBlendAssociation* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void ExtEventEditableResponseCtor(void* self)
    asm("_ZN22CEventEditableResponseC2Ev");
void ExtEventEditableResponseDtor(void* self)
    asm("_ZN22CEventEditableResponseD2Ev");
void ExtEventGroupAdd(void* group, void* event, bool a)
    asm("_ZN11CEventGroup3AddER6CEventb");
void* ExtGetEventGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern uint8 useDataFence asm("UseDataFence");
extern char vtEventSoundQuiet[] asm("_ZTV16CEventSoundQuiet");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing the vtables.
extern char vtFall[] asm("_ZTV15CTaskSimpleFall")
    __attribute__((weak));
extern char vtGetUp[] asm("_ZTV16CTaskSimpleGetUp")
    __attribute__((weak));
} // extern "C"

using Self = CTaskComplexInAirAndLand;

float PedPosZ(const CPed* ped) {
    const void* matrix = At<const void*>(ped, 0x18);
    return matrix ? At<float>(matrix, 0x38)
                  : At<float>(ped, 0x10);
}

// Inline CTaskSimpleFall(26, 0, 700): byte +0x10 = 0 (bytes
// +0x11..0x13 untouched), animID +0x14, animGroup +0x18,
// ptr +0x20 = 0, downTime at both +0x28 and +0x2C (TERAMATI,
// same layout as TaskComplexFallAndGetUp's MakeFall).
CTask* MakeFall() {
    void* task = ExtTaskNew(0x30);
    ExtTaskSimpleCtor(task);
    At<uint8>(task, 0x10) = 0;
    At<int32>(task, 0x14) = 26;
    At<int32>(task, 0x18) = 0;
    At<void*>(task, 0x20) = nullptr;
    At<void*>(task, 0) = vtFall + 0x10;
    At<int32>(task, 0x28) = 700;
    At<int32>(task, 0x2C) = 700;
    return static_cast<CTask*>(task);
}

// Inline CTaskSimpleGetUp(): int16 +0x10 = 0, ptr +0x18 = 0
// (bytes +0x12..0x17 untouched, TERAMATI).
CTask* MakeGetUp() {
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    At<uint16>(task, 0x10) = 0;
    At<void*>(task, 0x18) = nullptr;
    At<void*>(task, 0) = vtGetUp + 0x10;
    return static_cast<CTask*>(task);
}

// CEventSoundQuiet on the stack, added to the global group
// (inlined in the original; field writes TERAMATI: vtable,
// source entity at +0x18 with a registered reference, radius
// float at +0x20, -1 words at +0x24/+0x28 and zeroes at
// +0x2C/+0x30, then time/position filled because the +0x24
// word is -1 — quirk kept as written).
void AddSoundQuietEvent(CPed* ped, float radius) {
    alignas(8) char event[0x38];
    ExtEventEditableResponseCtor(event);
    At<void*>(event, 0) = vtEventSoundQuiet + 0x10;
    At<void*>(event, 0x18) = ped;
    At<float>(event, 0x20) = radius;
    At<uint64>(event, 0x24) = ~uint64(0);
    At<uint64>(event, 0x2C) = 0;
    ExtRegisterReference(ped,
                         reinterpret_cast<void**>(event + 0x18));
    if (At<int32>(event, 0x24) == -1) {
        void* source = At<void*>(event, 0x18);
        At<uint32>(event, 0x24) = timerMs;
        const void* matrix = At<const void*>(source, 0x18);
        const float* pos =
            matrix ? &At<float>(matrix, 0x30)
                   : &At<float>(source, 0x08);
        std::memcpy(event + 0x28, pos, sizeof(float) * 3);
    }
    ExtEventGroupAdd(ExtGetEventGlobalGroup(), event, false);
    void* source = At<void*>(event, 0x18);
    At<void*>(event, 0) = vtEventSoundQuiet + 0x10;
    if (source)
        ExtCleanUpOldReference(
            source, reinterpret_cast<void**>(event + 0x18));
    ExtEventEditableResponseDtor(event);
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
// The flag bytes are saved straight from the member address,
// no malloc copy (TERAMATI).
void SaveByte(const uint8* value) {
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(const_cast<uint8*>(value), 1);
}
uint8 LoadByte() {
    if (useDataFence) {
        const uint8 use = useDataFence;
        uint16 fence;
        useDataFence = 0;
        ExtLoadData(&fence, 2);
        useDataFence = use;
    }
    uint8 value;
    ExtLoadData(&value, 1);
    return value;
}

} // namespace

Self::CTaskComplexInAirAndLand(bool isJumping,
                               bool isFallingToDeath)
    : m_bIsJumping(isJumping ? 1 : 0),
      m_bIsFallingToDeath(isFallingToDeath ? 1 : 0),
      m_bDisableClimb(0) {}

Self::~CTaskComplexInAirAndLand() {}

CTask* Self::Clone() const {
    // m_bDisableClimb is not carried over (quirk, TERAMATI).
    return new Self(m_bIsJumping != 0,
                    m_bIsFallingToDeath != 0);
}

int32 Self::GetTaskType() const { return 240; }

CTask* Self::CreateFirstSubTask(CPed* /*ped*/) {
    return new CTaskSimpleInAir(m_bIsJumping != 0,
                                m_bIsFallingToDeath != 0,
                                false);
}

CTask* Self::ControlSubTask(CPed* ped) {
    CTask* sub = m_pSubTask;
    if (!sub || m_bIsFallingToDeath ||
        sub->GetTaskType() != 241 || m_bDisableClimb)
        return sub;
    auto* inAir = static_cast<CTaskSimpleInAir*>(sub);
    if (!inAir->m_pClimbEnt)
        return sub;
    // Height 3 below the stretch-grab threshold, 0 above it
    // (quirk, TERAMATI — CTaskComplexJump passes 1 instead).
    const int8 heightForAnim =
        (inAir->m_vecEdge.z - PedPosZ(ped) <
         CTaskSimpleClimb::ms_fMinForStretchGrab + -0.3f)
            ? int8(3)
            : int8(0);
    return new CTaskSimpleClimb(inAir->m_pClimbEnt,
                                inAir->m_vecEdge,
                                inAir->m_fEdgeHeading,
                                inAir->m_nEdgeSurfaceType,
                                heightForAnim, false);
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // No null check on the subtask (quirk, TERAMATI).
    switch (m_pSubTask->GetTaskType()) {
    case 207: // Fall finished: get up
        return MakeGetUp();
    case 241: // InAir finished: land (or fall)
        break;
    default:
        return nullptr;
    }
    auto* inAir = static_cast<CTaskSimpleInAir*>(m_pSubTask);

    if (m_bIsFallingToDeath) {
        if (void* anim = inAir->m_pAnim) {
            At<uint16>(anim, 0x46) |= uint16(4);
            At<float>(anim, 0x34) = -8.0f;
            ExtSetFinishCallback(anim, ExtDefaultAnimCB,
                                 nullptr);
            inAir->m_pAnim = nullptr;
        }
        // Still moving down fast: play the land anim (26);
        // otherwise dont-play (-1) (TERAMATI thresholds).
        const float velZ = At<float>(ped, 0x70);
        return new CTaskSimpleLand(static_cast<AnimationId>(
            velZ >= -0.1f ? -1 : 26));
    }

    CTask* result;
    int32 audioEvent;
    float radius, radiusBalaclava;
    void* anim = inAir->m_pAnim;
    if (anim && At<uint16>(anim, 0x44) == 0x78) {
        // Fall anim was playing: a hard fall becomes a Fall
        // task, a soft one lands with anim 123 (TERAMATI).
        result = inAir->m_fFallVel < -0.4f
                     ? MakeFall()
                     : new CTaskSimpleLand(
                           static_cast<AnimationId>(123));
        audioEvent = 59;
        radius = 60.0f;
        radiusBalaclava = 75.0f;
    } else {
        int32 animId = 122;
        if (ExtIsPlayer(ped)) {
            void* pad = ExtGetPadFromPlayer(ped);
            if (anim && At<uint16>(anim, 0x44) == 9) {
                animId = 10;
            } else if (pad &&
                       At<float>(At<void*>(ped, 0x540), 0x20) >
                           1.5f &&
                       (ExtGetPedWalkLeftRight(pad) != 0 ||
                        ExtGetPedWalkUpDown(pad) != 0)) {
                // Player still pushing the stick: roll land.
                // The player-data deref has no null check
                // (quirk, TERAMATI).
                animId = 119;
            }
        }
        result = new CTaskSimpleLand(
            static_cast<AnimationId>(animId));
        audioEvent = 58;
        radius = 55.0f;
        radiusBalaclava = 70.0f;
    }

    ExtPedAudioEvent(static_cast<uint8*>(static_cast<void*>(ped)) +
                         0x198,
                     audioEvent, 0.0f, 1.0f, nullptr, 0, 0, 0);
    void* playerData = At<void*>(ped, 0x540);
    if (!playerData)
        return result;
    const bool balaclava =
        ExtGetIsWearingBalaclava(At<void*>(playerData, 0x08));
    AddSoundQuietEvent(ped,
                       balaclava ? radiusBalaclava : radius);
    return result;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 240) {
        ExtClassSerializeError(240, GetTaskType());
        return;
    }
    // m_bDisableClimb is not saved (quirk, TERAMATI).
    SaveByte(&m_bIsJumping);
    SaveByte(&m_bIsFallingToDeath);
}

CTask* Self::CreateTask() {
    const bool isJumping = LoadByte() != 0;
    const bool isFallingToDeath = LoadByte() != 0;
    return new Self(isJumping, isFallingToDeath);
}
