// Host tests for OALBase. No device, no game process.
// No already-reversed external is used, so there are no weak
// stubs; the not-yet-reversed externals (trashMutex,
// OS_MutexObtain/OS_MutexRelease, weak-inert in
// collision_stubs.cpp) get strong recording stubs below. No
// libc/libm/std:: new/delete or vtable/typeinfo symbols are
// stubbed (the OALBase vtable comes from defining its
// virtual dtor in OALBase.cpp). The vptr is never asserted.
// Reversed, NOT verified.
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <vector>

#include "../source/game/Audio/OALBase.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// --- Stub state ---
struct MutexCall {
    bool obtain;
    void* mutex;
    uint32 trashEntries; // trashCan size seen at call time
};
static std::vector<MutexCall> g_mutexCalls;
static int g_mutexSentinel;
void* trashMutex = &g_mutexSentinel; // strong, overrides weak-inert

void OS_MutexObtain(void* mutex) {
    g_mutexCalls.push_back(
        {true, mutex, OALBase::trashCan.numEntries});
}
void OS_MutexRelease(void* mutex) {
    g_mutexCalls.push_back(
        {false, mutex, OALBase::trashCan.numEntries});
}

// Derived probe: Release must defer, delete through the
// base pointer must reach this dtor (the OALService drain).
struct Probe : OALBase {
    static int destroyed;
    ~Probe() override { ++destroyed; }
};
int Probe::destroyed = 0;

// Empty trashCan without destroying its contents (the test
// deletes them itself, like OALService would).
static void ClearTrash() { OALBase::trashCan.numEntries = 0; }

int main() {
    const uint32 living0 = OALBase::livingCount;
    CHECK(OALBase::trashCan.numEntries == 0);

    // Ctor/AddRef (inline): refCount 1, livingCount +1.
    // Release above zero: decrement only, no trash, no mutex.
    {
        Probe* p = new Probe;
        CHECK(p->refCount == 1);
        CHECK(OALBase::livingCount == living0 + 1);
        p->AddRef();
        CHECK(p->refCount == 2);
        p->Release();
        CHECK(p->refCount == 1);
        CHECK(OALBase::trashCan.numEntries == 0);
        CHECK(g_mutexCalls.empty());
        CHECK(Probe::destroyed == 0);

        // Release to zero: deferred onto trashCan under
        // trashMutex (obtain sees 0 entries, release sees 1:
        // the Add happens between them), NOT deleted.
        p->Release();
        CHECK(p->refCount == 0);
        CHECK(OALBase::trashCan.numEntries == 1);
        CHECK(OALBase::trashCan.dataPtr[0] == p);
        CHECK(g_mutexCalls.size() == 2);
        CHECK(g_mutexCalls[0].obtain &&
              g_mutexCalls[0].mutex == trashMutex &&
              g_mutexCalls[0].trashEntries == 0);
        CHECK(!g_mutexCalls[1].obtain &&
              g_mutexCalls[1].mutex == trashMutex &&
              g_mutexCalls[1].trashEntries == 1);
        CHECK(Probe::destroyed == 0);
        CHECK(OALBase::livingCount == living0 + 1);

        // Drain like OALService: delete through base pointer.
        ClearTrash();
        delete static_cast<OALBase*>(p);
        CHECK(Probe::destroyed == 1);
        CHECK(OALBase::livingCount == living0);
    }

    // Quirk: refCount already 0 wraps to 0xFFFFFFFF and
    // returns -- never trashed, mutex untouched.
    g_mutexCalls.clear();
    {
        Probe* p = new Probe;
        p->refCount = 0;
        p->Release();
        CHECK(p->refCount == 0xFFFFFFFFu);
        CHECK(OALBase::trashCan.numEntries == 0);
        CHECK(g_mutexCalls.empty());
        delete p;
        CHECK(OALBase::livingCount == living0);
    }

    // Stack dtor (D2 path): livingCount decremented.
    {
        Probe p;
        CHECK(OALBase::livingCount == living0 + 1);
    }
    CHECK(OALBase::livingCount == living0);

    // trashCan growth: 10 deferred objects keep order, each
    // Release brackets its Add with obtain/release.
    g_mutexCalls.clear();
    {
        Probe* probes[10];
        for (int i = 0; i < 10; ++i) {
            probes[i] = new Probe;
            probes[i]->Release();
        }
        CHECK(OALBase::trashCan.numEntries == 10);
        CHECK(OALBase::trashCan.numAlloced >= 10);
        for (int i = 0; i < 10; ++i)
            CHECK(OALBase::trashCan.dataPtr[i] == probes[i]);
        CHECK(g_mutexCalls.size() == 20);
        for (int i = 0; i < 10; ++i) {
            CHECK(g_mutexCalls[2 * i].obtain &&
                  g_mutexCalls[2 * i].trashEntries ==
                      static_cast<uint32>(i));
            CHECK(!g_mutexCalls[2 * i + 1].obtain &&
                  g_mutexCalls[2 * i + 1].trashEntries ==
                      static_cast<uint32>(i + 1));
        }
        CHECK(Probe::destroyed == 3); // still none of these
        ClearTrash();
        for (int i = 0; i < 10; ++i)
            delete static_cast<OALBase*>(probes[i]);
        CHECK(Probe::destroyed == 13);
        CHECK(OALBase::livingCount == living0);
    }

    assert(failures == 0);
    if (failures == 0)
        std::printf("test_oal_base: all checks passed\n");
    return failures ? 1 : 0;
}
