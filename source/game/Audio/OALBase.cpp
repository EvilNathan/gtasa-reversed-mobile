// OALBase -- see OALBase.h. Reimplemented from the arm64
// disassembly of the locked target build (0x33A974,
// 0x33AA64, 0x33AA8C). Status: reversed, NOT yet verified
// on device. Quirks of the original are preserved and
// marked as such.

#include "OALBase.h"

// --- Externals (original names; not reversed here) ---
// trashMutex (void*, 0x8BE390) is a file-scope global of
// OALManagement.cpp, created outside these functions
// (BELUM TERBUKTI where); OS_MutexObtain 0x31B5A0 /
// OS_MutexRelease 0x31B5B4 belong to the OSWrapper layer.
extern void* trashMutex;
void OS_MutexObtain(void* mutex);
void OS_MutexRelease(void* mutex);

OSArray<OALBase*> OALBase::trashCan; // 0x8BE378
uint32 OALBase::livingCount;         // 0x8BE388

// 0x33A974 (weak in the original). Quirks: reaching zero
// does not delete the object -- it is deferred onto
// trashCan under trashMutex (drained elsewhere, TERAMATI:
// OALService 0x339C5C calls the deleting dtor through the
// vtable); the refCount decrement itself is outside the
// mutex; a refCount already 0 wraps to 0xFFFFFFFF and
// returns without ever reaching trashCan; no null check
// on this. trashCan.Add is the inlined OSArray growth
// (newCap = 4 * (numEntries + 1) / 3 + 3, malloc + memcpy
// + free, malloc result unchecked).
void OALBase::Release() {
    if (--refCount != 0)
        return;
    OS_MutexObtain(trashMutex);
    trashCan.Add(this);
    OS_MutexRelease(trashMutex);
}

// 0x33AA64 (D2; deleting D0 0x33AA8C additionally tail-
// calls operator delete, compiler-generated here). Quirk:
// livingCount is decremented unconditionally, underflowing
// if it was already 0.
OALBase::~OALBase() { --livingCount; }
