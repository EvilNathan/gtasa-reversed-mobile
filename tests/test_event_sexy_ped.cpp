// Host test for CEventSexyPed (reversed, not verified).
#include "../source/game/Events/EventSexyPed.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Every external used by EventSexyPed.cpp is already reversed
// elsewhere (CEntity reference bookkeeping, CPed::IsAlive,
// IKChainManager_c look-at, CTaskManager::FindActiveTaskByType,
// g_ikChainMan, CEvent, CEventEditableResponse), so all stubs
// here are weak (attribute in front of the out-of-line
// definition) and the real definitions win when linked
// together; no not-yet-reversed externals, so no strong stubs.
// No libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for CEventSexyPed itself: base vtables
// come from defining the base member functions below.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

struct State {
    int registerRef = 0, cleanUpRef = 0;
    void* lastRegisterSlot = nullptr;
    int isAliveCalls = 0;
    int isLookingRaw = 0; // returned masked to low byte by stub
    void* lookAtEntity = nullptr;
    int isLookingCalls = 0, getLookAtCalls = 0;
    int eventNewCalls = 0, eventDeleteCalls = 0;
    // FindActiveTaskByType call log: task-manager ptr + type.
    const void* findTm[16];
    int findType[16];
    int findCalls = 0;
};
static State S;

// Fake ped layout used by the stubs: intelligence block ptr at
// +0x538 (task manager = block+0x08), raw IsAlive result at
// +0x600. Task lookup is keyed by task-manager pointer.
struct TaskSet {
    const void* tm;
    void* byType[3]; // 1202, 1215, 1203
};
static TaskSet g_taskSets[8];
static int g_taskSetCount = 0;

static void* asBool(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(v));
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void*,
                                                          void* slot) {
    ++S.registerRef;
    S.lastRegisterSlot = slot;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*) {
    ++S.cleanUpRef;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(const void* ped) {
    ++S.isAliveCalls;
    return asBool(at<int>(const_cast<void*>(ped), 0x600));
}
extern "C" __attribute__((weak)) char g_ikChainMan_stub[64]
    asm("g_ikChainMan");
__attribute__((weak)) char g_ikChainMan_stub[64] = {};
extern "C" __attribute__((weak)) int stub_is_looking(void*, void*)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
extern "C" __attribute__((weak)) int stub_is_looking(void*, void*) {
    ++S.isLookingCalls;
    return S.isLookingRaw; // caller masks to the low byte
}
extern "C" __attribute__((weak)) void* stub_get_look_at(void*, void*)
    asm("_ZN16IKChainManager_c15GetLookAtEntityEP4CPed");
extern "C" __attribute__((weak)) void* stub_get_look_at(void*, void*) {
    ++S.getLookAtCalls;
    return S.lookAtEntity;
}
extern "C" __attribute__((weak)) void* stub_find_task(const void*, int)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
extern "C" __attribute__((weak)) void* stub_find_task(const void* tm,
                                                       int type) {
    if (S.findCalls < 16) {
        S.findTm[S.findCalls] = tm;
        S.findType[S.findCalls] = type;
    }
    ++S.findCalls;
    for (int i = 0; i < g_taskSetCount; ++i) {
        if (g_taskSets[i].tm != tm)
            continue;
        if (type == 1202)
            return g_taskSets[i].byType[0];
        if (type == 1215)
            return g_taskSets[i].byType[1];
        if (type == 1203)
            return g_taskSets[i].byType[2];
    }
    return nullptr;
}

// CEvent is reversed in Events/Event.cpp: weak definitions here
// so this test links standalone, real ones win when linked
// together.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(std::size_t size) noexcept {
    ++S.eventNewCalls;
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
    ++S.eventDeleteCalls;
    std::free(ptr);
}
__attribute__((weak)) int32 CEvent::GetEventType() const { return -1; }
__attribute__((weak)) int32 CEvent::GetEventPriority() const { return 0; }
__attribute__((weak)) int32 CEvent::GetLifeTime() const { return 0; }
__attribute__((weak)) CEvent* CEvent::Clone() const { return nullptr; }
__attribute__((weak)) bool CEvent::AffectsPed(CPed*) const { return true; }
__attribute__((weak)) bool CEvent::AffectsPedGroup(CPedGroup*) const {
    return true;
}
__attribute__((weak)) bool CEvent::IsCriminalEvent() const { return false; }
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
__attribute__((weak)) bool CEvent::DoInformVehicleOccupants(CPed*) const {
    return false;
}
__attribute__((weak)) bool CEvent::IsValid(CPed*) const {
    return m_bIsPersistent || m_iAccumulatedTime <= GetLifeTime();
}
__attribute__((weak)) bool CEvent::CanBeInterruptedBySameEvent() const {
    return false;
}

// CEventEditableResponse is reversed in
// Events/EventEditableResponse.cpp: weak definitions here so
// this test links standalone.
__attribute__((weak)) CEventEditableResponse::CEventEditableResponse()
    : m_bWitnessedFirstHand(true), m_iTaskType(200),
      m_iFacialTaskType(-1) {}
__attribute__((weak)) CEventEditableResponse::~CEventEditableResponse() =
    default;
__attribute__((weak)) CEvent* CEventEditableResponse::Clone() const {
    return CloneEditable();
}
__attribute__((weak)) bool
CEventEditableResponse::HasEditableResponse() const {
    return true;
}
__attribute__((weak)) CEvent*
CEventEditableResponse::CloneEditable() const {
    return nullptr;
}

// ---- fake objects -------------------------------------------------
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}
// Ped with intelligence block; aliveRaw is the raw IsAlive value.
static char* fakePed(int aliveRaw) {
    char* p = fakeObj();
    char* intelligence = fakeObj(0x100);
    at<void*>(p, 0x538) = intelligence;
    at<int>(p, 0x600) = aliveRaw;
    TaskSet& set = g_taskSets[g_taskSetCount++];
    set.tm = intelligence + 0x08;
    set.byType[0] = set.byType[1] = set.byType[2] = nullptr;
    return p;
}
static TaskSet& tasksOf(char* ped) {
    const void* tm = at<char*>(ped, 0x538) + 0x08;
    for (int i = 0; i < g_taskSetCount; ++i)
        if (g_taskSets[i].tm == tm)
            return g_taskSets[i];
    return g_taskSets[0]; // unreachable in these tests
}
// Fake task: vtable slot 5 (GetTaskType) reads the type at +0x10.
static int fakeGetTaskType(void* task) { return at<int>(task, 0x10); }
static void* fakeTask(int type) {
    static void* vtable[9] = {};
    vtable[5] = reinterpret_cast<void*>(&fakeGetTaskType);
    char* t = fakeObj(0x40);
    at<void*>(t, 0) = vtable;
    at<int>(t, 0x10) = type;
    return t;
}

int main() {
    char* ped = fakePed(1);
    char* sexy = fakePed(1);
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);
    CPed* sexyPtr = reinterpret_cast<CPed*>(sexy);

    // ---- ctor / dtor / accessors ----
    {
        CEventSexyPed ev(sexyPtr);
        CHECK(S.registerRef == 1);
        CHECK(S.lastRegisterSlot == &ev.m_pSexyPed);
        CHECK(ev.m_pSexyPed == sexyPtr);
        CHECK(ev.GetSexyPed() == sexyPtr);
        CHECK(ev.GetSourceEntity() ==
              reinterpret_cast<CEntity*>(sexy));
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
              ev.m_iFacialTaskType == -1);
        CHECK(ev.GetEventType() == 20);
        CHECK(ev.GetEventPriority() == 4);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(ev.HasEditableResponse()); // inherited slot
    }
    CHECK(S.cleanUpRef == 1);
    {
        CEventSexyPed ev(nullptr);
        CHECK(S.registerRef == 1); // no register for null
        CHECK(ev.GetSourceEntity() == nullptr);
    }
    CHECK(S.cleanUpRef == 1); // no cleanup for null

    // ---- CloneEditable resets editable fields (quirk) ----
    {
        CEventSexyPed ev(sexyPtr);
        ev.m_iTaskType = 7;
        ev.m_iFacialTaskType = 8;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iAccumulatedTime = 99;
        const int refsBefore = S.registerRef;
        CEvent* clone = ev.CloneEditable();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.registerRef == refsBefore + 1);
        CEventSexyPed* c = static_cast<CEventSexyPed*>(clone);
        CHECK(c->GetEventType() == 20);
        CHECK(c->m_pSexyPed == sexyPtr);
        CHECK(c->m_iTaskType == 200 && c->m_iFacialTaskType == -1);
        CHECK(c->m_bWitnessedFirstHand &&
              c->m_iAccumulatedTime == 0);
        const int cleanBefore = S.cleanUpRef;
        delete clone; // D0 -> CEvent::operator delete
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.eventDeleteCalls == 1);
    }

    // ---- AffectsPed: alive gates ----
    {
        CEventSexyPed ev(sexyPtr);
        at<int>(ped, 0x600) = 0;
        int aliveBefore = S.isAliveCalls;
        CHECK(!ev.AffectsPed(pedPtr)); // ped dead
        CHECK(S.isAliveCalls == aliveBefore + 1); // sexy not asked
        at<int>(ped, 0x600) = 2; // bit 0 clear: dead (quirk)
        CHECK(!ev.AffectsPed(pedPtr));
        at<int>(ped, 0x600) = 3; // bit 0 set: alive (quirk)
        at<int>(sexy, 0x600) = 0;
        CHECK(!ev.AffectsPed(pedPtr)); // sexy dead
        at<int>(sexy, 0x600) = 2;
        CHECK(!ev.AffectsPed(pedPtr));
        at<int>(ped, 0x600) = 1;
        at<int>(sexy, 0x600) = 1;
    }
    {
        // Null sexy ped affects a live ped (quirk), and the
        // look-at / task gates are never reached.
        CEventSexyPed ev(nullptr);
        const int lookingBefore = S.isLookingCalls;
        const int findBefore = S.findCalls;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.isLookingCalls == lookingBefore);
        CHECK(S.findCalls == findBefore);
    }

    // ---- AffectsPed: already looking at the sexy ped ----
    {
        CEventSexyPed ev(sexyPtr);
        S.isLookingRaw = 1;
        S.lookAtEntity = sexy;
        CHECK(!ev.AffectsPed(pedPtr));
        S.lookAtEntity = ped; // looking elsewhere: proceeds
        CHECK(ev.AffectsPed(pedPtr)); // no tasks yet -> true
        S.isLookingRaw = 0x100; // low byte clear: not looking
        S.lookAtEntity = sexy;
        const int lookAtBefore = S.getLookAtCalls;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.getLookAtCalls == lookAtBefore);
        S.isLookingRaw = 0x101; // low byte set: looking
        CHECK(!ev.AffectsPed(pedPtr));
        S.isLookingRaw = 0;
        S.lookAtEntity = nullptr;
    }

    // ---- AffectsPed: partner-task gates ----
    {
        CEventSexyPed ev(sexyPtr);
        // Neither side has a partner task: still affects.
        S.findCalls = 0;
        CHECK(ev.AffectsPed(pedPtr));
        // Search order 1202, 1215, 1203 on ped's task manager
        // first; sexy side not searched when ped has none.
        CHECK(S.findCalls == 3);
        CHECK(S.findType[0] == 1202 && S.findType[1] == 1215 &&
              S.findType[2] == 1203);
        CHECK(S.findTm[0] == at<char*>(ped, 0x538) + 0x08);

        // Ped has one, sexy has none: still affects.
        tasksOf(ped).byType[1] = fakeTask(1215);
        S.findCalls = 0;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.findCalls == 2 + 3); // 1202 miss, 1215 hit, then sexy
        CHECK(S.findTm[2] == at<char*>(sexy, 0x538) + 0x08);

        // Both have tasks of equal type: does not affect.
        tasksOf(sexy).byType[1] = fakeTask(1215);
        CHECK(!ev.AffectsPed(pedPtr));

        // Differing types: affects. (1202 found first on ped
        // side even though a 1215 also exists.)
        tasksOf(ped).byType[0] = fakeTask(1202);
        S.findCalls = 0;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.findCalls == 1 + 2); // ped 1202 hit; sexy 1202
                                     // miss, 1215 hit

        // 1203 is the last resort on both sides.
        tasksOf(ped).byType[0] = nullptr;
        tasksOf(ped).byType[1] = nullptr;
        tasksOf(ped).byType[2] = fakeTask(1203);
        tasksOf(sexy).byType[1] = nullptr;
        tasksOf(sexy).byType[2] = fakeTask(1203);
        CHECK(!ev.AffectsPed(pedPtr)); // equal 1203
        at<int>(tasksOf(sexy).byType[2], 0x10) = 999;
        CHECK(ev.AffectsPed(pedPtr)); // GetTaskType differs
    }

    if (failures == 0)
        std::printf("test_event_sexy_ped: OK\n");
    return failures ? 1 : 0;
}
