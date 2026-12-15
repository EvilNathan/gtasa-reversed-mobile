// Host test for CEventHitByWaterCannon (reversed, not verified).
#include "../source/game/Events/EventHitByWaterCannon.h"

#undef NDEBUG
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            std::abort();                                               \
        }                                                               \
    } while (0)

// CEvent, CPed::IsAlive and CTaskManager::GetActiveTask are
// already reversed elsewhere (Events/Event.cpp, Peds/Ped.cpp,
// Task/TaskManager.cpp): weak definitions here so this test
// links standalone, real ones win when linked together. No
// libc/libm/std::/global new/delete/vtable/typeinfo stubs for
// CEventHitByWaterCannon itself.
static int eventNewCalls = 0, eventDeleteCalls = 0;
static uintptr_t stubAlive = 1;
static int isAliveCalls = 0;
static const void* lastAliveThis = nullptr;
static void* stubActiveTask = nullptr;
static int getActiveCalls = 0;
static const void* lastTaskManagerThis = nullptr;

__attribute__((weak)) void* stub_IsAlive(void* self)
    asm("_ZNK4CPed7IsAliveEv");
__attribute__((weak)) void* stub_IsAlive(void* self) {
    ++isAliveCalls;
    lastAliveThis = self;
    return reinterpret_cast<void*>(stubAlive);
}
__attribute__((weak)) void* stub_GetActiveTask(const void* self)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
__attribute__((weak)) void* stub_GetActiveTask(const void* self) {
    ++getActiveCalls;
    lastTaskManagerThis = self;
    return stubActiveTask;
}

__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(
    std::size_t size) noexcept {
    ++eventNewCalls;
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
    ++eventDeleteCalls;
    std::free(ptr);
}
__attribute__((weak)) int32 CEvent::GetEventType() const { return -1; }
__attribute__((weak)) int32 CEvent::GetEventPriority() const {
    return 0;
}
__attribute__((weak)) int32 CEvent::GetLifeTime() const { return 0; }
__attribute__((weak)) CEvent* CEvent::Clone() const { return nullptr; }
__attribute__((weak)) bool CEvent::AffectsPed(CPed*) const {
    return true;
}
__attribute__((weak)) bool CEvent::AffectsPedGroup(CPedGroup*) const {
    return true;
}
__attribute__((weak)) bool CEvent::IsCriminalEvent() const {
    return false;
}
__attribute__((weak)) void CEvent::ReportCriminalEvent(CPed*) const {}
__attribute__((weak)) bool CEvent::HasEditableResponse() const {
    return false;
}
__attribute__((weak)) CEntity* CEvent::GetSourceEntity() const {
    return nullptr;
}
__attribute__((weak)) bool CEvent::TakesPriorityOver(
    const CEvent& other) const {
    return GetEventPriority() >= other.GetEventPriority();
}
__attribute__((weak)) float CEvent::GetLocalSoundLevel() const {
    return 0.0f;
}
__attribute__((weak)) bool CEvent::DoInformVehicleOccupants(
    CPed*) const {
    return false;
}
__attribute__((weak)) bool CEvent::IsValid(CPed*) const {
    return m_bIsPersistent || m_iAccumulatedTime <= GetLifeTime();
}
__attribute__((weak)) bool CEvent::CanBeInterruptedBySameEvent() const {
    return false;
}

namespace {

// Fake CPed / CPedIntelligence / task storage at the offsets
// the implementation reads: ped+0x538 intelligence (task
// manager at intelligence+0x08), task vtable slot 5 (+0x28)
// GetTaskType.
alignas(8) char pedStorage[0x600];
alignas(8) char intelStorage[0x100];
alignas(8) char taskStorage[0x40];
void* fakeVtable[8];
int32 stubTaskType = 0;
int getTaskTypeCalls = 0;
const void* lastTaskThis = nullptr;

int32 fakeGetTaskType(const void* self) {
    ++getTaskTypeCalls;
    lastTaskThis = self;
    return stubTaskType;
}

template <typename T>
T& at(char* base, int offset) {
    return *reinterpret_cast<T*>(base + offset);
}

CPed* fakePed() {
    std::memset(pedStorage, 0, sizeof(pedStorage));
    std::memset(intelStorage, 0, sizeof(intelStorage));
    std::memset(taskStorage, 0, sizeof(taskStorage));
    std::memset(fakeVtable, 0, sizeof(fakeVtable));
    fakeVtable[5] = reinterpret_cast<void*>(&fakeGetTaskType);
    at<void*>(taskStorage, 0) = fakeVtable;
    at<char*>(pedStorage, 0x538) = intelStorage;
    return reinterpret_cast<CPed*>(pedStorage);
}

bool vecEq(const CVector& v, float x, float y, float z) {
    return v.x == x && v.y == y && v.z == z;
}

} // namespace

int main() {
    CPed* ped = fakePed();
    CEventHitByWaterCannon e(CVector(1.0f, 2.0f, 3.0f),
                             CVector(-4.0f, 5.5f, -6.25f));

    // Ctor: pos -> m_vPos, vel -> m_vVel, base reset.
    CHECK(vecEq(e.m_vPos, 1.0f, 2.0f, 3.0f));
    CHECK(vecEq(e.m_vVel, -4.0f, 5.5f, -6.25f));
    CHECK(e.m_iAccumulatedTime == 0);
    CHECK(!e.m_bIsPersistent);
    CHECK(reinterpret_cast<char*>(&e.m_vPos) -
              reinterpret_cast<char*>(&e) ==
          0x10);
    CHECK(reinterpret_cast<char*>(&e.m_vVel) -
              reinterpret_cast<char*>(&e) ==
          0x1C);

    // Inline virtuals + inherited behaviour.
    CHECK(e.GetEventType() == 64);
    CHECK(e.GetEventPriority() == 64);
    CHECK(e.GetLifeTime() == 0);
    CHECK(e.GetLocalSoundLevel() == 55.0f);
    CHECK(!e.HasEditableResponse());
    CHECK(!e.IsCriminalEvent());
    CHECK(e.GetSourceEntity() == nullptr);
    CHECK(!e.CanBeInterruptedBySameEvent());

    // AffectsPed: not alive -> false, task manager never asked.
    // Only bit 0 of IsAlive's result counts.
    stubAlive = 0;
    stubActiveTask = taskStorage;
    stubTaskType = 100;
    int before = getActiveCalls;
    CHECK(!e.AffectsPed(ped));
    CHECK(lastAliveThis == pedStorage);
    CHECK(getActiveCalls == before);
    stubAlive = 2; // bit 0 clear
    CHECK(!e.AffectsPed(ped));
    CHECK(getActiveCalls == before);
    stubAlive = 3; // bit 0 set
    CHECK(e.AffectsPed(ped));
    CHECK(getActiveCalls == before + 1);
    // Receiver is intelligence+0x08 (the task manager).
    CHECK(lastTaskManagerThis == intelStorage + 0x08);
    CHECK(lastTaskThis == taskStorage);

    // No active task -> true, GetTaskType never called.
    stubAlive = 1;
    stubActiveTask = nullptr;
    before = getTaskTypeCalls;
    CHECK(e.AffectsPed(ped));
    CHECK(getTaskTypeCalls == before);

    // Active task type 208 (fall-and-get-up) -> false; every
    // other type, including neighbours and negatives, -> true.
    stubActiveTask = taskStorage;
    stubTaskType = 208;
    CHECK(!e.AffectsPed(ped));
    stubTaskType = 207;
    CHECK(e.AffectsPed(ped));
    stubTaskType = 209;
    CHECK(e.AffectsPed(ped));
    stubTaskType = 0;
    CHECK(e.AffectsPed(ped));
    stubTaskType = -208;
    CHECK(e.AffectsPed(ped));

    // Clone carries pos/vel but resets accumulated time and
    // persistence (quirk); delete goes through CEvent::operator
    // delete exactly once.
    e.m_iAccumulatedTime = 999;
    e.m_bIsPersistent = true;
    const int newsBefore = eventNewCalls;
    CEvent* cloneBase = e.Clone();
    CHECK(cloneBase != nullptr);
    CHECK(eventNewCalls == newsBefore + 1);
    auto* clone = static_cast<CEventHitByWaterCannon*>(cloneBase);
    CHECK(vecEq(clone->m_vPos, 1.0f, 2.0f, 3.0f));
    CHECK(vecEq(clone->m_vVel, -4.0f, 5.5f, -6.25f));
    CHECK(clone->m_iAccumulatedTime == 0);
    CHECK(!clone->m_bIsPersistent);
    CHECK(clone->GetEventType() == 64);
    const int deletesBefore = eventDeleteCalls;
    delete cloneBase;
    CHECK(eventDeleteCalls == deletesBefore + 1);

    std::printf("test_event_hit_by_water_cannon OK\n");
    return 0;
}
