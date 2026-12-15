#include "TaskComplexGangJoinRespond.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped/entity field
// offsets: +0x08 position (when no matrix), +0x18 matrix ptr
// (position at matrix+0x30), +0x584 flag qword (bit8 gates
// the vehicle-speed check), +0x708 vehicle ptr (velocity
// floats at vehicle+0x68), +0x6C8 float written with the
// limited heading angle towards the player (field name
// BELUM TERBUKTI). CAnimBlock stride 0x20, byte +0x10 == 1
// means loaded (INFERENSI, same gate as gang leader).
// CWorld::Players stride 0x1D8, ped ptr +0x00.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float blend, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void ExtTurnToFaceCtor(void* self, void* entity, float a, float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
void* ExtFindPlayerPed(int32 index) asm("_Z13FindPlayerPedi");

int32 ExtGetAnimBlockIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
void ExtAddAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
void ExtRemoveAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
bool ExtStreamingIsVeryBusy() asm("_ZN10CStreaming10IsVeryBusyEv");
void ExtRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");

void ExtVectorNormalise(void* self) asm("_ZN7CVector9NormaliseEv");
float ExtGetRadianAngleBetweenPoints(float x1, float y1, float x2,
                                     float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");

void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern char worldPlayers[] asm("_ZN6CWorld7PlayersE");
extern uint8 playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern char animBlocks[] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE");
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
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

// Inlined SaveValue<T> (TERAMATI, same shape as
// TaskComplexFollowNodeRoute): fence, malloc copy, save, free.
template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}

} // namespace

CTaskComplexGangJoinRespond::CTaskComplexGangJoinRespond(
    uint8 response)
    : m_response(response), m_animsReferenced(0) {
    // m_attempts / m_pad1A intentionally untouched (quirk).
}

CTaskComplexGangJoinRespond::~CTaskComplexGangJoinRespond() {
    if (m_animsReferenced) {
        ExtRemoveAnimBlockRef(ExtGetAnimBlockIndex("gangs"));
        m_animsReferenced = 0;
    }
}

CTask* CTaskComplexGangJoinRespond::Clone() const {
    return new CTaskComplexGangJoinRespond(m_response);
}

int32 CTaskComplexGangJoinRespond::GetTaskType() const {
    return 1219;
}

bool CTaskComplexGangJoinRespond::MakeAbortable(CPed*, int32,
                                                const CEvent*) {
    return true;
}

CTask* CTaskComplexGangJoinRespond::CreateNextSubTask(CPed*) {
    // No null check on m_pSubTask (quirk, TERAMATI).
    if (m_pSubTask->GetTaskType() == 400)
        return nullptr;
    if (m_animsReferenced) {
        void* task = ExtTaskNew(0x30);
        // Exactly 1 selects 306; any other byte (incl. other
        // truthy values) selects 307 (quirk, TERAMATI).
        ExtRunAnimCtor(task, 52, m_response == 1 ? 306 : 307,
                       4.0f, false);
        return static_cast<CTask*>(task);
    }
    // Increment happens even on the giving-up call: old
    // values 0..9 create a stand-still, old > 9 ends the
    // task with m_attempts == old + 1 (TERAMATI).
    if (m_attempts++ > 9)
        return nullptr;
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, 250, false, false, 8.0f);
    return static_cast<CTask*>(task);
}

CTask* CTaskComplexGangJoinRespond::CreateFirstSubTask(CPed*) {
    m_attempts = 0;
    void* task = ExtTaskNew(0x38);
    ExtTurnToFaceCtor(task, ExtFindPlayerPed(0),
                      headingChangeRateFrac, headingTolerance);
    return static_cast<CTask*>(task);
}

CTask* CTaskComplexGangJoinRespond::ControlSubTask(CPed* ped) {
    // Face the player: heading from the normalised XY
    // difference (z forced to 0 before Normalise).
    void* player = ExtFindPlayerPed(-1);
    const CVector& playerPos = EntityPos(player);
    const CVector& pedPos = EntityPos(ped);
    CVector diff(playerPos.x - pedPos.x, playerPos.y - pedPos.y,
                 0.0f);
    ExtVectorNormalise(&diff);
    At<float>(ped, 0x6C8) = ExtLimitRadianAngle(
        ExtGetRadianAngleBetweenPoints(diff.x, diff.y, 0.0f,
                                       0.0f));

    // Inlined ShouldLoadGangAnims gate (TERAMATI, same as
    // gang leader): m_animsReferenced is read before the
    // vehicle/streaming checks.
    const uint8 animsReferenced = m_animsReferenced;
    void* focusPed =
        At<void*>(worldPlayers, playerInFocus * 0x1D8);
    void* vehicle = At<void*>(focusPed, 0x708);
    bool shouldLoad;
    if (vehicle && (At<uint64>(focusPed, 0x584) & 0x100)) {
        const float* vel = reinterpret_cast<const float*>(
            static_cast<const uint8*>(vehicle) + 0x68);
        float speedSq = vel[1] * vel[1];
        speedSq = vel[0] * vel[0] + speedSq;
        speedSq = vel[2] * vel[2] + speedSq;
        // NaN speedSq falls through to the streaming check,
        // matching the original fcmp/b.le (TERAMATI).
        shouldLoad =
            speedSq > 0.04f ? false : !ExtStreamingIsVeryBusy();
    } else {
        shouldLoad = !ExtStreamingIsVeryBusy();
    }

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
    return m_pSubTask;
}

void CTaskComplexGangJoinRespond::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 1219) {
        ExtClassSerializeError(1219, GetTaskType());
        return;
    }
    // The response byte is saved in place (no malloc copy),
    // unlike the task type above (TERAMATI).
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(&m_response, 1);
}
