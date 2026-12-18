// Host tests for CTaskSimple
// (source/game/Task/TaskSimple.cpp, canonical class
// definition in Task/TaskAttack.h via Task/TaskSimple.h).
// Pins the behaviour read from the locked arm64 disassembly:
// ctor nulls m_pParent, GetSubTask is always nullptr,
// IsSimpleTask is always true, SetPedPosition is always
// false and writes nothing, the destructor leaves
// m_pParent untouched. No vptr value is asserted. The class
// is abstract (Clone/GetTaskType/MakeAbortable/ProcessPed
// pure, D0 brk #1 trap in the original), so the tests
// construct a concrete TestSimple subclass; the D0 trap
// itself is A/B-tested on device, not exercised here.
//
// Stubs: already-reversed CTask base symbols are weak
// (attribute in front, out-of-line) inert replicas, so the
// real Task.cpp bodies win when linked. Only the base
// typeinfo storage is
// provided strong, like the other task tests. No libc/
// libm/std:: or global new/delete stubs, and no stub for
// CTaskSimple's own vtable/typeinfo. Reversed != verified:
// these tests pin the disassembly, not device behaviour.
#undef NDEBUG
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "game/Task/TaskSimple.h"

namespace {

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("CHECK failed %s:%d: %s\n", __FILE__,           \
                        __LINE__, #cond);                               \
            std::abort();                                               \
        }                                                               \
    } while (0)

template <typename T>
__attribute__((noinline)) T Get(const volatile void* p, int offset) {
    T value;
    std::memcpy(&value,
                const_cast<const char*>(
                    static_cast<const volatile char*>(p)) +
                    offset,
                sizeof(T));
    return value;
}

// Concrete subclass: CTaskSimple is abstract in the
// original (pure Clone/GetTaskType/MakeAbortable/ProcessPed).
class TestSimple : public CTaskSimple {
public:
    CTask* Clone() const override { return nullptr; }
    int32 GetTaskType() const override { return 0; }
    bool MakeAbortable(CPed*, int32, const CEvent*) override {
        return false;
    }
    bool ProcessPed(CPed*) override { return false; }
};

alignas(8) char g_storage[sizeof(TestSimple)] = {};

CTaskSimple* Construct() {
    std::memset(g_storage, 0xAB, sizeof(g_storage));
    return ::new (g_storage) TestSimple();
}

} // namespace

// --- base typeinfo storage (strong) -----------------------------
extern "C" {
char taskTypeInfo[32] asm("_ZTI5CTask");
} // extern "C"

// --- weak stubs (CTask base, already reversed in Task.cpp) ------
// Inert replicas of the reversed bodies, only so this test
// links standalone; the real bodies live in Task.cpp.
extern "C" {
__attribute__((weak)) void StubTaskCtor(void* self)
    asm("_ZN5CTaskC2Ev");
__attribute__((weak)) void StubTaskCtor(void* self) {
    CTask* parent = nullptr;
    std::memcpy(static_cast<char*>(self) + 0x8, &parent,
                sizeof(parent)); // m_pParent
}
__attribute__((weak)) void StubTaskDtor(void*)
    asm("_ZN5CTaskD2Ev");
__attribute__((weak)) void StubTaskDtor(void*) {}
__attribute__((weak)) void StubTaskStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubTaskStopTimer(void*, const void*) {}
__attribute__((weak)) void StubTaskSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubTaskSerialize(void*) {}
__attribute__((weak)) void StubTaskDelete(void*)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void*) {}
} // extern "C"

int main() {
    // Layout pin (also static_asserted in TaskSimple.h).
    CHECK(sizeof(CTaskSimple) == 0x10);

    // Constructor: m_pParent starts null even over 0xAB
    // fill (locked C2 stores xzr at +0x08).
    CTaskSimple* task = Construct();
    CHECK(task->m_pParent == nullptr);
    CHECK(Get<CTask*>(g_storage, 0x8) == nullptr);

    // GetSubTask / IsSimpleTask, direct and through the
    // CTask vtable slots (3 and 4).
    CHECK(task->GetSubTask() == nullptr);
    CHECK(task->IsSimpleTask());
    CTask* base = task;
    CHECK(base->GetSubTask() == nullptr);
    CHECK(base->IsSimpleTask());

    // Quirk: GetSubTask ignores m_pParent entirely.
    int sentinelStorage = 0;
    CTask* sentinel =
        reinterpret_cast<CTask*>(&sentinelStorage);
    task->m_pParent = sentinel;
    CHECK(task->GetSubTask() == nullptr);
    CHECK(base->GetSubTask() == nullptr);
    CHECK(task->IsSimpleTask());

    // SetPedPosition (slot 10): always false, null ped
    // accepted, and the object bytes past the vptr are
    // untouched.
    int pedStorage = 0;
    CPed* ped = reinterpret_cast<CPed*>(&pedStorage);
    CHECK(!task->SetPedPosition(ped));
    CHECK(!task->SetPedPosition(nullptr));
    CHECK(task->m_pParent == sentinel);
    CHECK(Get<CTask*>(g_storage, 0x8) == sentinel);

    // Destructor: m_pParent is left as-is (locked D1/D2 is
    // a bare ret).
    task->~CTaskSimple();
    CHECK(Get<CTask*>(g_storage, 0x8) == sentinel);

    // Destructor with a null parent likewise writes
    // nothing past the vptr.
    task = Construct();
    CHECK(task->m_pParent == nullptr);
    task->~CTaskSimple();
    CHECK(Get<CTask*>(g_storage, 0x8) == nullptr);

    std::printf("test_task_simple: OK\n");
    return 0;
}
