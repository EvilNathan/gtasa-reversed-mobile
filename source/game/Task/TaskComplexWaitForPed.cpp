#include "TaskComplexWaitForPed.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped/entity field
// offsets: +0x08 position (when no matrix), +0x18 matrix ptr
// (position at matrix+0x30), +0x538 intelligence ptr (event
// group at +0xC8), +0x6C8 desired-heading float (name
// INFERENSI). The walk-alongside task's offset vector is at
// +0x24 (m_Offset in TaskComplexWalkAlongsidePed.h). The
// dead-ped event is 0x28 bytes with the response task type
// int16 at +0x0E (m_iTaskType in EventEditableResponse.h).

namespace {

struct Vec3 {
    float x, y, z;
};

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
uint8 ExtIsAlive(const void* ped) asm("_ZNK4CPed7IsAliveEv");
void* ExtFindTaskByType(const void* intelligence, int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
void ExtEventDeadPedCtor(void* self, void* deadPed, bool drowned,
                         int32 timeOfDeath)
    asm("_ZN13CEventDeadPedC1EP4CPedbi");
void ExtEventDeadPedDtor(void* self)
    asm("_ZN13CEventDeadPedD1Ev");
void ExtEventGroupAdd(void* group, const void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
// CVector operator*(CMatrix const&, CVector const&): the
// 12-byte HFA return rides in s0..s2, as in the original.
Vec3 ExtMatrixVec(const void* matrix, const Vec3* vec)
    asm("_ZmlRK7CMatrixRK7CVector");
float ExtGetRadianAngleBetweenPoints(float x1, float y1, float x2,
                                     float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");

extern int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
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

// Position via matrix+0x30, or entity+0x08 when no matrix.
Vec3 EntityPos(const void* entity) {
    const void* matrix = At<const void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : static_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const Vec3*>(base);
}

} // namespace

CTaskComplexWaitForPed::CTaskComplexWaitForPed(CPed* ped,
                                               float radius,
                                               int32 time,
                                               uint8 facePed)
    : m_pPed(ped), m_fRadius(radius), m_iTime(time),
      m_bFacePed(facePed) {
    // Timer zeroed (0x2C..0x35); m_iCounter and padding are
    // left untouched (quirk, TERAMATI).
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    // Unconditional, even for a null partner (quirk).
    ExtRegisterReference(m_pPed,
                         reinterpret_cast<void**>(&m_pPed));
}

CTaskComplexWaitForPed::~CTaskComplexWaitForPed() {
    if (m_pPed) {
        ExtCleanUpOldReference(
            m_pPed, reinterpret_cast<void**>(&m_pPed));
    }
}

CTask* CTaskComplexWaitForPed::Clone() const {
    // Through the ctor: timer resets, counter is not copied
    // (quirk, TERAMATI).
    return new CTaskComplexWaitForPed(m_pPed, m_fRadius, m_iTime,
                                      m_bFacePed);
}

int32 CTaskComplexWaitForPed::GetTaskType() const {
    return 1213;
}

bool CTaskComplexWaitForPed::MakeAbortable(CPed*, int32,
                                           const CEvent*) {
    return true;
}

CTask* CTaskComplexWaitForPed::CreateNextSubTask(CPed*) {
    return nullptr;
}

CTask* CTaskComplexWaitForPed::CreateFirstSubTask(CPed*) {
    if (!m_pPed) {
        return nullptr;
    }
    m_timer.m_bIsActive = 1;
    m_iCounter = 0;
    m_timer.m_iStartTime = timerMs;
    m_timer.m_iDuration = m_iTime;
    // m_timer.m_bIsStopped is not cleared here (quirk).
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, 999999, false, false, 8.0f);
    return static_cast<CTask*>(task);
}

CTask* CTaskComplexWaitForPed::ControlSubTask(CPed* ped) {
    if (!m_pPed) {
        return nullptr;
    }
    if (!(ExtIsAlive(m_pPed) & 1)) {
        alignas(8) uint8 event[0x28];
        ExtEventDeadPedCtor(event, m_pPed, false, timerMs);
        At<int16>(event, 0xE) = 600;
        void* intelligence = At<void*>(ped, 0x538);
        ExtEventGroupAdd(static_cast<uint8*>(intelligence) + 0xC8,
                         event, false);
        ExtEventDeadPedDtor(event);
        return nullptr;
    }
    if (m_timer.m_bIsActive) {
        if (m_timer.m_bIsStopped) {
            m_timer.m_bIsStopped = 0;
            m_timer.m_iStartTime = timerMs;
        }
        // Unsigned comparison (b.ls, TERAMATI).
        if (static_cast<uint32>(m_timer.m_iStartTime +
                                m_timer.m_iDuration) <=
            static_cast<uint32>(timerMs)) {
            return nullptr;
        }
    }

    void* partnerIntel = At<void*>(m_pPed, 0x538);
    void* walkTask = ExtFindTaskByType(partnerIntel, 1208);
    Vec3 target;
    if (walkTask) {
        // ped matrix dereferenced unchecked (quirk).
        Vec3 offset = At<Vec3>(walkTask, 0x24);
        target = ExtMatrixVec(At<const void*>(ped, 0x18), &offset);
    } else {
        target = EntityPos(ped);
    }
    Vec3 partnerPos = EntityPos(m_pPed);
    float dx = target.x - partnerPos.x;
    float dy = target.y - partnerPos.y;
    float dz = target.z - partnerPos.z;
    float dist2 = dy * dy + dx * dx + dz * dz;
    // NaN distance also ends the task (b.ge not taken).
    if (!(dist2 >= m_fRadius * m_fRadius)) {
        return nullptr;
    }

    if (m_bFacePed && m_iCounter == 0) {
        Vec3 pedPos = EntityPos(ped);
        float angle = ExtGetRadianAngleBetweenPoints(
            partnerPos.x - pedPos.x, partnerPos.y - pedPos.y,
            0.0f, 0.0f);
        At<float>(ped, 0x6C8) = ExtLimitRadianAngle(angle);
    }
    // Wraps >9 to 1, never back to 0 (quirk, TERAMATI).
    m_iCounter = m_iCounter > 9 ? 1 : m_iCounter + 1;
    return m_pSubTask;
}
