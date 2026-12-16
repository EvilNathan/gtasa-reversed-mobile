#include "TaskComplexStareAtPed.h"

#include <cstddef>
#include <cstdlib>
#include <new>

// See header. All offsets/addresses/constants TERAMATI from
// the arm64 disassembly of the locked build unless marked
// otherwise. Field offsets reached by raw pointer:
// - CPedGroup membership +0x10 (GetLeader this).
// - CEntity matrix ptr +0x18, position at matrix+0x30, else
//   inline position +0x08.
// - CPed intelligence ptr +0x538, its task manager +0x08;
//   vehicle ptr +0x708; flag qword +0x584 (bit 8).
// - CVehicle velocity floats +0x68/+0x6C/+0x70 (name
//   INFERENSI; only the squared magnitude is read).
// - CWorld::Players stride 0x1D8, ped ptr +0x00.
// - CAnimManager::ms_aAnimBlocks stride 0x20, byte +0x10 == 1
//   means loaded (INFERENSI, same gate as GangLeader).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
bool ExtIsEntityPointerValid(void* entity)
    asm("_Z20IsEntityPointerValidP7CEntity");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
int32 ExtGetAnimBlockIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
void ExtAddAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
void ExtRemoveAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
bool ExtStreamingIsVeryBusy() asm("_ZN10CStreaming10IsVeryBusyEv");
void ExtRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtTurnToFaceCtor(void* self, void* entity, float a, float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float blend, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void* ExtGetLeader(const void* membership)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
void* ExtGetTaskSecondary(const void* taskManager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void ExtSetTaskSecondary(void* taskManager, void* task, int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
void ExtDoGangAbuseSpeech(void* ped, void* other)
    asm("_ZN22CTaskComplexGangLeader17DoGangAbuseSpeechEP4CPedS1_");
void* ExtIkGetLookAtEntity(void* ik, void* ped)
    asm("_ZN16IKChainManager_c15GetLookAtEntityEP4CPed");
void ExtIkLookAt(void* ik, const char* name, void* ped, void* entity,
                 int32 duration, int32 priority, void* offset,
                 uint16 flag, float blend, int32 a, int32 b,
                 uint8 c)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
uint8 ExtIkIsLooking(void* ik, void* ped)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
void ExtIkAbortLookAt(void* ik, void* ped, int32 time)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");

extern int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern char worldPlayers[] asm("_ZN6CWorld7PlayersE");
extern uint8 playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern char animBlocks[] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
extern char ikChainMan[] asm("g_ikChainMan");
extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE");
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
} // extern "C"

template <typename T>
T Load(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// (rand() & 0xFFFF) * 2^-16, TERAMATI float constant
// 1.52587890625e-05 at 0x71354C.
float RandUnit() {
    return static_cast<float>(std::rand() & 0xFFFF) *
           1.52587890625e-05f;
}

// 500 + trunc(RandUnit() * 1000), TERAMATI in both
// CreateFirstSubTask and CreateNextSubTask.
CTask* MakeStandStill() {
    const int32 duration =
        static_cast<int32>(RandUnit() * 1000.0f) + 500;
    void* mem = ExtTaskNew(0x28);
    ExtStandStillCtor(mem, duration, false, false, 8.0f);
    return static_cast<CTask*>(mem);
}

void LookAtTarget(CPed* ped, CPed* target) {
    // 9999999 / 5 / nullptr / 1 / 0.15f / 500 / 3 / 0 TERAMATI
    // (identical at both call sites).
    ExtIkLookAt(ikChainMan, "TaskStareAtPed", ped, target, 9999999,
                5, nullptr, 1, 0.15f, 500, 3, 0);
}

const float* EntityPos(const void* entity) {
    const char* matrix = Load<const char*>(entity, 0x18);
    if (matrix)
        return reinterpret_cast<const float*>(matrix + 0x30);
    return reinterpret_cast<const float*>(
        static_cast<const char*>(entity) + 0x08);
}

} // namespace

CTaskComplexStareAtPed::CTaskComplexStareAtPed(CPedGroup* pedGroup,
                                               CPed* ped,
                                               int32 timeout)
    : m_pPedGroup(pedGroup), m_timeout(timeout) {
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    if (ExtIsEntityPointerValid(ped)) {
        m_pPed = ped;
        ExtRegisterReference(ped,
                             reinterpret_cast<void**>(&m_pPed));
    } else {
        m_pPed = nullptr;
    }
    m_lookInitialised = 0;
    m_animsReferenced = 0;
}

CTaskComplexStareAtPed::~CTaskComplexStareAtPed() {
    if (m_pPed)
        ExtCleanUpOldReference(m_pPed,
                               reinterpret_cast<void**>(&m_pPed));
    if (m_animsReferenced) {
        ExtRemoveAnimBlockRef(ExtGetAnimBlockIndex("gangs"));
        m_animsReferenced = 0;
    }
    // No IK look-at abort here (quirk, TERAMATI).
}

CTask* CTaskComplexStareAtPed::Clone() const {
    int32 timeout = m_timeout;
    if (m_timer.m_bIsActive)
        timeout = m_timer.m_iStartTime + m_timer.m_iDuration -
                  timeInMilliseconds;
    void* mem = ExtTaskNew(0x40);
    return ::new (mem)
        CTaskComplexStareAtPed(m_pPedGroup, m_pPed, timeout);
}

int32 CTaskComplexStareAtPed::GetTaskType() const { return 257; }

CTask* CTaskComplexStareAtPed::CreateNextSubTask(CPed* /*ped*/) {
    if (m_pSubTask->GetTaskType() == 920)
        return MakeStandStill();
    void* mem = ExtTaskNew(0x38);
    ExtTurnToFaceCtor(mem, m_pPed, headingChangeRateFrac,
                      headingTolerance);
    return static_cast<CTask*>(mem);
}

CTask* CTaskComplexStareAtPed::CreateFirstSubTask(CPed* /*ped*/) {
    m_timer.m_bIsActive = 1;
    m_timer.m_iStartTime = timeInMilliseconds;
    m_timer.m_iDuration = m_timeout;
    // m_bIsStopped deliberately not cleared (quirk, TERAMATI).
    return MakeStandStill();
}

CTask* CTaskComplexStareAtPed::ControlSubTask(CPed* ped) {
    // Inlined CTaskTimer out-of-time check (TERAMATI): a
    // stopped timer restarts from now and clears its flag;
    // the deadline comparison is unsigned.
    bool timerOut = false;
    if (m_timer.m_bIsActive) {
        if (m_timer.m_bIsStopped) {
            m_timer.m_bIsStopped = 0;
            m_timer.m_iStartTime = timeInMilliseconds;
        }
        timerOut = static_cast<uint32>(m_timer.m_iStartTime +
                                       m_timer.m_iDuration) <=
                   static_cast<uint32>(timeInMilliseconds);
    }

    // Keep the "gangs" anim block referenced unless the
    // player is driving fast (velocity^2 > 0.04, TERAMATI
    // constant) or streaming is very busy.
    void* playerPed = Load<void*>(worldPlayers, playerInFocus * 0x1D8);
    void* vehicle = Load<void*>(playerPed, 0x708);
    bool loadAnims;
    if (vehicle && (Load<uint64>(playerPed, 0x584) & 0x100) &&
        Load<float>(vehicle, 0x68) * Load<float>(vehicle, 0x68) +
                Load<float>(vehicle, 0x6C) *
                    Load<float>(vehicle, 0x6C) +
                Load<float>(vehicle, 0x70) *
                    Load<float>(vehicle, 0x70) >
            0.04f) {
        loadAnims = false;
    } else {
        loadAnims = !ExtStreamingIsVeryBusy();
    }
    if (m_animsReferenced) {
        if (!loadAnims) {
            ExtRemoveAnimBlockRef(ExtGetAnimBlockIndex("gangs"));
            m_animsReferenced = 0;
        }
    } else if (loadAnims) {
        const int32 block = ExtGetAnimBlockIndex("gangs");
        if (static_cast<uint8>(animBlocks[block * 0x20 + 0x10]) ==
            1) {
            ExtAddAnimBlockRef(block);
            m_animsReferenced = 1;
        } else {
            ExtRequestModel(block + 25575, 8);
        }
    }

    if (!timerOut && m_pPed) {
        ExtDoGangAbuseSpeech(ped, m_pPed);
        if (m_lookInitialised) {
            if (ExtIkGetLookAtEntity(ikChainMan, ped) != m_pPed)
                LookAtTarget(ped, m_pPed);
            if (!m_animsReferenced || !m_pPed || !m_pPedGroup)
                goto abortLook;
        } else {
            LookAtTarget(ped, m_pPed);
            m_lookInitialised = 1;
            if (!m_animsReferenced || !m_pPed || !m_pPedGroup)
                goto abortLook;
        }

        // Ambient gang anim gate (TERAMATI): leader exists
        // (checked on the first GetLeader result, position
        // taken from a second call), leader within 8.0 of the
        // target, secondary slot 4 free, 1-in-100 rand roll.
        const char* membership =
            reinterpret_cast<const char*>(m_pPedGroup) + 0x10;
        if (!ExtGetLeader(membership))
            goto abortLook;
        const float* targetPos = EntityPos(m_pPed);
        const float* leaderPos =
            EntityPos(ExtGetLeader(membership));
        const float dx = targetPos[0] - leaderPos[0];
        const float dy = targetPos[1] - leaderPos[1];
        const float dz = targetPos[2] - leaderPos[2];
        if (dx * dx + dy * dy + dz * dz > 64.0f)
            goto abortLook;

        char* taskManager =
            Load<char*>(ped, 0x538) + 0x08;
        if (ExtGetTaskSecondary(taskManager, 4))
            return m_pSubTask;
        if (static_cast<int32>(RandUnit() * 100.0f) != 50)
            return m_pSubTask;
        void* mem = ExtTaskNew(0x30);
        // fcvtzs with 3 fraction bits == trunc(unit * 8).
        const int32 anim =
            279 + static_cast<int32>(RandUnit() * 8.0f);
        ExtRunAnimCtor(mem, 52, anim, 4.0f, false);
        ExtSetTaskSecondary(taskManager, mem, 4);
        return m_pSubTask;
    }

abortLook:
    if (ExtIkIsLooking(ikChainMan, ped))
        ExtIkAbortLookAt(ikChainMan, ped, 500);
    return nullptr;
}
