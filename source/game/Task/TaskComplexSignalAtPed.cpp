#include "TaskComplexSignalAtPed.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped/entity field
// offsets: +0x08 position (when no matrix), +0x18 matrix ptr
// (position at matrix+0x30), +0x584 flag qword (bit8 gates
// the vehicle-speed check), +0x708 vehicle ptr (velocity
// floats at vehicle+0x68), +0x6C8 float written with the
// limited heading angle towards m_pPed (field name BELUM
// TERBUKTI). CAnimBlock stride 0x20, byte +0x10 == 1 means
// loaded (INFERENSI, same gate as the gang leader/follower).
// CWorld::Players stride 0x1D8, ped ptr +0x00.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float blend, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void ExtTurnToFaceCtor(void* self, void* entity, float a, float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");

void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtStopPlayingHandSignal(void* ped)
    asm("_ZN4CPed21StopPlayingHandSignalEv");
void ExtLookAt(void* self, const char* name, void* ped,
               void* entity, int32 a, int32 b, void* pos,
               uint8 c, float d, int32 e, int32 f, uint8 g)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");

int32 ExtGetAnimBlockIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
void ExtAddAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
void ExtRemoveAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
bool ExtStreamingIsVeryBusy() asm("_ZN10CStreaming10IsVeryBusyEv");
void ExtRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");

float ExtGetRadianAngleBetweenPoints(float x1, float y1, float x2,
                                     float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");

extern char ikChainMan[] asm("g_ikChainMan");
extern char worldPlayers[] asm("_ZN6CWorld7PlayersE");
extern uint8 playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern char animBlocks[] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE");
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtDoHandSignal[] asm("_ZTV23CTaskSimpleDoHandSignal")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

const CVector& EntityPos(const void* entity) {
    void* matrix = At<void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const CVector*>(base);
}

// Inlined ShouldLoadGangAnims gate (TERAMATI, same as the
// gang leader/follower): a fast player vehicle closes the
// gate without consulting streaming; NaN speed falls through
// to the streaming check (fcmp/b.gt).
bool ShouldLoadGangAnims() {
    void* focusPed =
        At<void*>(worldPlayers, playerInFocus * 0x1D8);
    void* vehicle = At<void*>(focusPed, 0x708);
    if (vehicle && (At<uint64>(focusPed, 0x584) & 0x100)) {
        const float* vel = reinterpret_cast<const float*>(
            static_cast<const uint8*>(vehicle) + 0x68);
        float speedSq = vel[1] * vel[1];
        speedSq = vel[0] * vel[0] + speedSq;
        speedSq = vel[2] * vel[2] + speedSq;
        if (speedSq > 0.04f)
            return false;
    }
    return !ExtStreamingIsVeryBusy();
}

} // namespace

CTaskComplexSignalAtPed::CTaskComplexSignalAtPed(
    CPed* ped, int32 /*initialPause*/, uint8 playAnimAtEnd)
    : m_pPed(ped), m_initialPause(0),
      m_playAnimAtEnd(playAnimAtEnd), m_animsReferenced(0) {
    // m_pad26 intentionally untouched (quirk). The int
    // argument is ignored by the original (quirk, TERAMATI).
    if (m_pPed)
        ExtRegisterReference(m_pPed,
                             reinterpret_cast<void**>(&m_pPed));
}

CTaskComplexSignalAtPed::~CTaskComplexSignalAtPed() {
    if (m_animsReferenced) {
        ExtRemoveAnimBlockRef(ExtGetAnimBlockIndex("gangs"));
        m_animsReferenced = 0;
    }
    if (m_pPed)
        ExtCleanUpOldReference(m_pPed,
                               reinterpret_cast<void**>(&m_pPed));
}

CTask* CTaskComplexSignalAtPed::Clone() const {
    // m_initialPause is passed but ignored by the ctor, so
    // the clone always starts at 0 (TERAMATI).
    return new CTaskComplexSignalAtPed(m_pPed, m_initialPause,
                                       m_playAnimAtEnd);
}

int32 CTaskComplexSignalAtPed::GetTaskType() const {
    return 1210; // 0x4BA (device A/B r2: orig=1210; was 1218)
}

CTask* CTaskComplexSignalAtPed::CreateNextSubTask(CPed*) {
    // No null check on m_pSubTask; the type is re-queried
    // for every branch (quirks, TERAMATI).
    if (m_pSubTask->GetTaskType() == 920) {
        int32 pause = m_initialPause;
        if (pause == -1) {
            // (rand() & 0xFFFF) * 2^-16 * 2000, truncated;
            // m_initialPause itself is not updated (TERAMATI).
            const float scaled =
                static_cast<float>(std::rand() & 0xFFFF) *
                1.52587890625e-05f * 2000.0f;
            pause = static_cast<int32>(scaled);
        }
        void* task = ExtTaskNew(0x28);
        ExtStandStillCtor(task, pause, false, false, 8.0f);
        return static_cast<CTask*>(task);
    }
    if (m_pSubTask->GetTaskType() == 203) {
        // Inline CTaskSimpleDoHandSignal (size 0x18): base
        // ctor, byte at 0x10 cleared, vtable swapped in.
        void* task = ExtTaskNew(0x18);
        ExtTaskSimpleCtor(task);
        At<uint8>(task, 0x10) = 0;
        At<void*>(task, 0) = vtDoHandSignal + 0x10;
        return static_cast<CTask*>(task);
    }
    if (m_pSubTask->GetTaskType() == 1214 && m_animsReferenced &&
        m_playAnimAtEnd) {
        void* task = ExtTaskNew(0x30);
        // 279 + trunc((rand() & 0xFFFF) * 2^-16 * 8), i.e.
        // anim 279..286 (fcvtzs with fbits 3, TERAMATI).
        const float scaled =
            static_cast<float>(std::rand() & 0xFFFF) *
            1.52587890625e-05f;
        const int32 anim =
            279 + static_cast<int32>(scaled * 8.0f);
        ExtRunAnimCtor(task, 52, anim, 4.0f, false);
        return static_cast<CTask*>(task);
    }
    return nullptr;
}

CTask* CTaskComplexSignalAtPed::CreateFirstSubTask(CPed* ped) {
    if (!m_pPed || !ShouldLoadGangAnims())
        return nullptr;
    ExtStopPlayingHandSignal(ped);
    ExtLookAt(ikChainMan, "TaskSignalAtPed", ped, m_pPed, 5000,
              5, nullptr, 1, 0.15f, 500, 3, 0);
    void* task = ExtTaskNew(0x38);
    ExtTurnToFaceCtor(task, m_pPed, headingChangeRateFrac,
                      headingTolerance);
    return static_cast<CTask*>(task);
}

CTask* CTaskComplexSignalAtPed::ControlSubTask(CPed* ped) {
    // m_animsReferenced is read before the gate checks
    // (TERAMATI, same inlined gate as the gang leader).
    const uint8 animsReferenced = m_animsReferenced;
    const bool shouldLoad = ShouldLoadGangAnims();

    if (!animsReferenced) {
        if (shouldLoad) {
            int32 block = ExtGetAnimBlockIndex("gangs");
            if (At<uint8>(animBlocks, block * 0x20 + 0x10) == 1) {
                ExtAddAnimBlockRef(block);
                m_animsReferenced = 1;
            } else {
                ExtRequestModel(block + 25575, 8);
            }
        }
    } else if (!shouldLoad) {
        ExtRemoveAnimBlockRef(ExtGetAnimBlockIndex("gangs"));
        m_animsReferenced = 0;
    }

    if (m_pPed) {
        // Heading from the raw XY difference (no Normalise,
        // unlike the gang join-respond task, TERAMATI).
        const CVector& targetPos = EntityPos(m_pPed);
        const CVector& pedPos = EntityPos(ped);
        At<float>(ped, 0x6C8) = ExtLimitRadianAngle(
            ExtGetRadianAngleBetweenPoints(
                targetPos.x - pedPos.x, targetPos.y - pedPos.y,
                0.0f, 0.0f));
    }
    return m_pSubTask;
}
