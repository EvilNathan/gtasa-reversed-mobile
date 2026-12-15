// Host test for CEventAreaCodes (reversed, not verified).
#include "../source/game/Events/EventAreaCodes.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Every external used by EventAreaCodes.cpp is already
// reversed elsewhere (CEntity reference bookkeeping,
// CTaskManager::FindActiveTaskByType,
// CPedIntelligence::FindTaskByType, CPed::IsAlive,
// CEventHandler::IsTemporaryEvent, CEvent), so all stubs here
// are weak (attribute in front of the out-of-line definition)
// and the real definitions win when linked together; no
// not-yet-reversed externals, so no strong stubs. No
// libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for CEventAreaCodes itself: the base
// vtable comes from defining the base member functions below.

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
    int eventNewCalls = 0, eventDeleteCalls = 0;
    int temporaryRaw = 0; // IsTemporaryEvent raw result
    int isAliveCalls = 0;
    const void* aliveOrder[8] = {};
    // FindActiveTaskByType log + results keyed by task manager.
    const void* findTm[16] = {};
    int findType[16] = {};
    int findCalls = 0;
    const void* taskTm = nullptr;
    void* task1000 = nullptr;
    void* task1101 = nullptr;
    // FindTaskByType (intelligence) log + result.
    const void* intelArg = nullptr;
    int intelType = 0;
    int intelCalls = 0;
    const void* intelMatch = nullptr;
    void* intelResult = nullptr;
};
static State S;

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
extern "C" __attribute__((weak)) void* stub_find_active(const void*, int)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
extern "C" __attribute__((weak)) void* stub_find_active(const void* tm,
                                                        int type) {
    if (S.findCalls < 16) {
        S.findTm[S.findCalls] = tm;
        S.findType[S.findCalls] = type;
    }
    ++S.findCalls;
    if (tm != S.taskTm)
        return nullptr;
    if (type == 1000)
        return S.task1000;
    if (type == 1101)
        return S.task1101;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_find_task(const void*, int)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
extern "C" __attribute__((weak)) void* stub_find_task(const void* intel,
                                                      int type) {
    S.intelArg = intel;
    S.intelType = type;
    ++S.intelCalls;
    return intel == S.intelMatch ? S.intelResult : nullptr;
}
extern "C" __attribute__((weak)) void* stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(const void* ped) {
    if (S.isAliveCalls < 8)
        S.aliveOrder[S.isAliveCalls] = ped;
    ++S.isAliveCalls;
    return asBool(at<int>(const_cast<void*>(ped), 0x600));
}
extern "C" __attribute__((weak)) void* stub_is_temporary(const void*)
    asm("_ZN13CEventHandler16IsTemporaryEventERK6CEvent");
extern "C" __attribute__((weak)) void* stub_is_temporary(const void*) {
    return asBool(S.temporaryRaw);
}

// CEvent is reversed in Events/Event.cpp: weak definitions
// here so this test links standalone, real ones win when
// linked together.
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

// ---- fake objects -------------------------------------------------
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}
// Ped: intelligence block at +0x538, raw IsAlive at +0x600,
// area pointer at +0x6F8 (code byte at area+0x4B; -1 = none).
static char* fakePed(int aliveRaw, int areaCode) {
    char* p = fakeObj();
    at<void*>(p, 0x538) = fakeObj(0x100);
    at<int>(p, 0x600) = aliveRaw;
    if (areaCode >= 0) {
        char* area = fakeObj(0x80);
        at<unsigned char>(area, 0x4B) =
            static_cast<unsigned char>(areaCode);
        at<void*>(p, 0x6F8) = area;
    }
    return p;
}
static void setAreaCode(char* ped, int areaCode) {
    if (areaCode < 0) {
        at<void*>(ped, 0x6F8) = nullptr;
        return;
    }
    if (!at<void*>(ped, 0x6F8))
        at<void*>(ped, 0x6F8) = fakeObj(0x80);
    at<unsigned char>(at<void*>(ped, 0x6F8), 0x4B) =
        static_cast<unsigned char>(areaCode);
}
// Fake kill/arrest task: target pointer at +0x20.
static void* fakeTask(void* target) {
    char* t = fakeObj(0x40);
    at<void*>(t, 0x20) = target;
    return t;
}

// Other event with a chosen priority for TakesPriorityOver.
struct OtherEvent : CEventAreaCodes {
    int32 prio;
    explicit OtherEvent(int32 p) : CEventAreaCodes(nullptr), prio(p) {}
    int32 GetEventPriority() const override { return prio; }
};

int main() {
    char* ped = fakePed(1, 5);
    char* target = fakePed(1, 9);
    char* other = fakePed(1, 9);
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);
    CPed* targetPtr = reinterpret_cast<CPed*>(target);
    S.taskTm = at<char*>(ped, 0x538) + 0x08;
    S.intelMatch = at<void*>(target, 0x538);

    // ---- ctor / dtor / accessors ----
    {
        CEventAreaCodes ev(targetPtr);
        CHECK(S.registerRef == 1);
        CHECK(S.lastRegisterSlot == &ev.m_pTargetPed);
        CHECK(ev.m_pTargetPed == targetPtr);
        CHECK(ev.GetTargetPed() == targetPtr);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.GetEventType() == 67);
        CHECK(ev.GetEventPriority() == 55);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(ev.GetSourceEntity() == nullptr); // inherited slot
        CHECK(!ev.HasEditableResponse());        // inherited slot
    }
    CHECK(S.cleanUpRef == 1);
    {
        CEventAreaCodes ev(nullptr);
        CHECK(S.registerRef == 1); // no register for null
        CHECK(ev.GetTargetPed() == nullptr);
    }
    CHECK(S.cleanUpRef == 1); // no cleanup for null

    // ---- Clone resets base fields (quirk) ----
    {
        CEventAreaCodes ev(targetPtr);
        ev.m_iAccumulatedTime = 99;
        ev.m_bIsPersistent = true;
        const int refsBefore = S.registerRef;
        CEvent* clone = ev.Clone();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.registerRef == refsBefore + 1);
        CEventAreaCodes* c = static_cast<CEventAreaCodes*>(clone);
        CHECK(c->GetEventType() == 67 && c->GetEventPriority() == 55);
        CHECK(c->m_pTargetPed == targetPtr);
        CHECK(c->m_iAccumulatedTime == 0 && !c->m_bIsPersistent);
        const int cleanBefore = S.cleanUpRef;
        delete clone; // D0 -> CEvent::operator delete
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.eventDeleteCalls == 1);
    }

    // ---- TakesPriorityOver ----
    {
        CEventAreaCodes ev(targetPtr);
        OtherEvent lower(54), equal(55), higher(56);
        S.temporaryRaw = 0;
        CHECK(ev.TakesPriorityOver(lower));
        CHECK(ev.TakesPriorityOver(equal)); // equal wins
        CHECK(!ev.TakesPriorityOver(higher));
        S.temporaryRaw = 1; // temporary other: always true
        CHECK(ev.TakesPriorityOver(higher));
        S.temporaryRaw = 2; // bit 0 clear: not temporary (quirk)
        CHECK(!ev.TakesPriorityOver(higher));
        S.temporaryRaw = 3; // bit 0 set (quirk)
        CHECK(ev.TakesPriorityOver(higher));
        S.temporaryRaw = 0;
    }

    // ---- AffectsPed: null target, task gates ----
    {
        CEventAreaCodes ev(nullptr);
        S.findCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.findCalls == 0);
    }
    {
        CEventAreaCodes ev(targetPtr);
        // No 1000 task: false, 1101 never tried (quirk), even
        // though a matching 1101 task exists.
        S.task1000 = nullptr;
        S.task1101 = fakeTask(target);
        S.findCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.findCalls == 1 && S.findType[0] == 1000);
        CHECK(S.findTm[0] == S.taskTm);

        // 1000 target wrong, no 1101: false.
        S.task1000 = fakeTask(other);
        S.task1101 = nullptr;
        S.findCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.findCalls == 2 && S.findType[1] == 1101);

        // 1000 target wrong, 1101 target also wrong: false.
        S.task1101 = fakeTask(other);
        CHECK(!ev.AffectsPed(pedPtr));

        // 1000 target wrong, 1101 target right: proceeds.
        S.task1101 = fakeTask(target);
        S.intelResult = nullptr;
        CHECK(ev.AffectsPed(pedPtr)); // codes 5 vs 9, both alive

        // 1000 target right: 1101 not tried.
        S.task1000 = fakeTask(target);
        S.task1101 = fakeTask(other);
        S.findCalls = 0;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.findCalls == 1);
    }

    // ---- AffectsPed: 932 task on target short-circuits ----
    {
        CEventAreaCodes ev(targetPtr);
        S.task1000 = fakeTask(target);
        S.intelResult = fakeTask(nullptr);
        S.intelCalls = 0;
        setAreaCode(ped, 9); // equal codes would block below
        at<int>(target, 0x600) = 0; // dead would block below
        const int aliveBefore = S.isAliveCalls;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.intelCalls == 1 && S.intelType == 932);
        CHECK(S.intelArg == at<void*>(target, 0x538));
        CHECK(S.isAliveCalls == aliveBefore);
        S.intelResult = nullptr;
        setAreaCode(ped, 5);
        at<int>(target, 0x600) = 1;
    }

    // ---- AffectsPed: area-code and alive gates ----
    {
        CEventAreaCodes ev(targetPtr);
        S.task1000 = fakeTask(target);

        setAreaCode(ped, 9); // equal to target: false
        CHECK(!ev.AffectsPed(pedPtr));
        setAreaCode(ped, 5);
        CHECK(ev.AffectsPed(pedPtr));

        // Target checked alive first, then ped; bit 0 only.
        at<int>(target, 0x600) = 0;
        S.isAliveCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.isAliveCalls == 1 && S.aliveOrder[0] == target);
        at<int>(target, 0x600) = 2; // bit 0 clear: dead (quirk)
        CHECK(!ev.AffectsPed(pedPtr));
        at<int>(target, 0x600) = 3; // bit 0 set: alive (quirk)
        at<int>(ped, 0x600) = 0;
        S.isAliveCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.isAliveCalls == 2 && S.aliveOrder[1] == ped);
        at<int>(ped, 0x600) = 1;
        at<int>(target, 0x600) = 1;

        // Area code 13 on either side blocks (after alive).
        setAreaCode(ped, 13);
        CHECK(!ev.AffectsPed(pedPtr));
        setAreaCode(ped, 5);
        setAreaCode(target, 13);
        CHECK(!ev.AffectsPed(pedPtr));
        setAreaCode(target, 9);

        // Missing area pointer skips the equal-code check and
        // the code-13 check on that side.
        setAreaCode(ped, -1);
        setAreaCode(target, -1);
        CHECK(ev.AffectsPed(pedPtr));
        setAreaCode(target, 9);
        CHECK(ev.AffectsPed(pedPtr));
        setAreaCode(ped, 9); // equal again once both present
        CHECK(!ev.AffectsPed(pedPtr));
        setAreaCode(ped, 5);
    }

    if (failures == 0)
        std::printf("test_event_area_codes: OK\n");
    return failures ? 1 : 0;
}
