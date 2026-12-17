// Host tests for SArrayTemplate (reversed, not
// device-verified): SArray<CTask const*>::~SArray and
// SArray<CVector>::~SArray. No external symbols to stub:
// only libc malloc/free for real. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include "../source/game/Core/SArrayTemplate.h"

#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <new>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// The destructors are called through their exact ledger
// symbols. Their field-zeroing stores are NOT checked
// after destruction: they are dead stores to a dying
// object, which the host compiler legitimately elides at
// -O2 (verified in the emitted code; the arm64 original
// keeps them, and the source order matches it). What is
// checked is the observable behaviour: the block is freed
// exactly once, elements/pointers are untouched, and a
// null dataPtr is safe.
extern "C" void DestroySArrayTask(const void*)
    asm("_ZN6SArrayIPK5CTaskED2Ev");
extern "C" void DestroySArrayVector(const void*)
    asm("_ZN6SArrayI7CVectorED2Ev");

// Probe element: proves the template body never destructs
// elements (free only), as in the target.
static int probeDtors;
struct Probe {
    ~Probe() { probeDtors++; }
};

int main() {
    // Layout (also VALIDATE_* in the header).
    CHECK(sizeof(SArray<CTask const*>) == 0x10);
    CHECK(offsetof(SArray<CTask const*>, numAlloced) == 0x0);
    CHECK(offsetof(SArray<CTask const*>, numEntries) == 0x4);
    CHECK(offsetof(SArray<CTask const*>, dataPtr) == 0x8);
    CHECK(sizeof(SArray<CVector>) == 0x10);
    CHECK(offsetof(SArray<CVector>, dataPtr) == 0x8);

    // Default state is all-zero (inlined ctor in original).
    {
        SArray<CVector> empty;
        CHECK(empty.numAlloced == 0 && empty.numEntries == 0 &&
              empty.dataPtr == nullptr);
    }

    // Non-null dataPtr: block freed exactly once (a second
    // free would abort), then placement-new revives the
    // object for scope exit.
    {
        SArray<CVector> arr;
        arr.numAlloced = 4;
        arr.numEntries = 3;
        arr.dataPtr = static_cast<CVector*>(
            std::malloc(4 * sizeof(CVector)));
        arr.dataPtr[0] = CVector(1.0f, 2.0f, 3.0f);
        DestroySArrayVector(&arr);
        new (&arr) SArray<CVector>(); // revive for scope exit
    }

    // Null dataPtr: no free attempted, destroys cleanly.
    {
        SArray<CTask const*> arr;
        arr.numAlloced = 7;
        arr.numEntries = 5;
        arr.dataPtr = nullptr;
        DestroySArrayTask(&arr);
        new (&arr) SArray<CTask const*>();
    }

    // Pointer elements are not deleted: the pointed-to
    // storage (here plain ints, never constructed as CTask)
    // is untouched and only the array block is freed.
    {
        int targets[2] = {11, 22};
        SArray<CTask const*> arr;
        arr.numAlloced = 2;
        arr.numEntries = 2;
        arr.dataPtr = static_cast<CTask const**>(
            std::malloc(2 * sizeof(CTask const*)));
        arr.dataPtr[0] =
            reinterpret_cast<CTask const*>(&targets[0]);
        arr.dataPtr[1] =
            reinterpret_cast<CTask const*>(&targets[1]);
        DestroySArrayTask(&arr);
        CHECK(targets[0] == 11 && targets[1] == 22);
        new (&arr) SArray<CTask const*>();
    }

    // Elements are never destructed (free only).
    {
        SArray<Probe> arr;
        arr.numAlloced = 2;
        arr.numEntries = 2;
        arr.dataPtr =
            static_cast<Probe*>(std::malloc(2 * sizeof(Probe)));
    } // scope exit: frees the block, destructs no element
    CHECK(probeDtors == 0);

    if (failures == 0) {
        std::printf("test_sarray_template: all checks passed\n");
    }
    return failures != 0;
}
