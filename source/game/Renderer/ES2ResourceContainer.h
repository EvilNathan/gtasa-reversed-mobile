#pragma once

#include "../../core/Types.h"
#include "../Audio/OALSource.h" // canonical OSArray<T> (LIBArray.h)

// ES2ResourceContainer -- original
// RWMBR/SDK/rq/es2/RQES2Texture.cpp:20 (DWARF), size 0x20.
// All 5 ledger ES2ResourceContainer symbols are reimplemented
// in ES2ResourceContainer.cpp from the arm64 disassembly of
// the locked target (SHA-256 12527bfd...): GetResource
// 0x265074, PutResource 0x26515C, Cleanup 0x265300, ctor
// 0x265368, dtor 0x266998 (weak in the original, artificial
// in DWARF; D1 shares D2 here). Status: reversed, NOT yet
// verified on device (verified only by Farhan after a
// real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// A size-bucketed pool of freed GL resources (texture ids in
// the es2TexPool instance at 0x89A1C0, used by ES2Texture):
// PutResource pools an id unless it is too big to be worth
// keeping, GetResource hands a pooled id back for reuse.
// DeleteResource (pure virtual, vtable slot 0, DWARF
// protected) is the derived class's real GL delete; the
// derived pool type itself is not a ledger class here and
// stays BELUM TERBUKTI / external.
//
// Layout TERAMATI (DWARF): vptr +0x00, availableResources
// OSArray<ES2Resource> +0x08 (numAlloced +0x08, numEntries
// +0x0C, dataPtr +0x10), maxUnusedSize int +0x18, curSize
// int +0x1C. OSArray is reused from Audio/OALSource.h (its
// canonical owner; growth 4*(n+1)/3+3 malloc+memcpy+free and
// the storage-only dtor match this TU's inlined forms
// exactly) instead of being redefined here.
//
// CONFLICTS / DEDUPE for the coordinator:
// - ES2Texture.cpp declares PutResource through an asm label
//   on a free function and es2TexPool as a bare char; both
//   can switch to this header (the mangled name is the same).
// - tests/collision_stubs.cpp has a weak PutResource stub
//   that would collide/duplicate once this TU is linked into
//   the full test library.
// - HUD/HID.h and HUD/MobileMenu.h define their own minimal
//   OSArray<T>; do not include this header together with
//   those until they reuse the OALSource.h definition.

// ES2Resource (RQES2Texture.cpp:15, DWARF, size 0x08).
struct ES2Resource {
    uint32 resourceSize; // 0x00
    uint32 id;           // 0x04, GLuint
};
VALIDATE_SIZE(ES2Resource, 0x08);
VALIDATE_OFFSET(ES2Resource, resourceSize, 0x00);
VALIDATE_OFFSET(ES2Resource, id, 0x04);

class ES2ResourceContainer {
protected:
    OSArray<ES2Resource> availableResources; // 0x08
    int32 maxUnusedSize;                     // 0x18
    int32 curSize;                           // 0x1C

    // Pure virtual, vtable slot 0 (DWARF). Called with the
    // pooled id whenever an entry is really destroyed:
    // oversize PutResource, random eviction, Cleanup.
    virtual void DeleteResource(uint32 id) = 0;

public:
    // 0x265368. The parameter is unsigned int (DWARF/mangling
    // j) but stored into the signed maxUnusedSize.
    explicit ES2ResourceContainer(uint32 maxUnusedSize);
    // 0x266998, non-virtual (DWARF artificial). Frees the
    // array storage only: pooled ids are NOT DeleteResource'd
    // (quirk, they leak) and curSize/maxUnusedSize are left
    // as-is.
    ~ES2ResourceContainer();

    // 0x265074. Returns a pooled id whose resourceSize is
    // exactly `size`, else the first entry with
    // size < resourceSize <= 3*size/2, else 0. The entry is
    // swap-removed and curSize reduced by the entry's size.
    uint32 GetResource(uint32 size);
    // 0x26515C. Pools (id, size) unless size >=
    // maxUnusedSize/4, in which case DeleteResource(id) runs
    // immediately. While curSize + size would exceed
    // maxUnusedSize, a uniformly random pooled entry
    // (rand() % numEntries) is evicted via DeleteResource.
    void PutResource(uint32 id, uint32 size);
    // 0x265300. DeleteResource's every pooled id in array
    // order, then empties the array (capacity/data retained).
    void Cleanup();

    // Layout pin (members are protected, so the offsetof
    // checks live in this complete-class context; never
    // called, emits nothing).
    static void ValidateLayout() {
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
        VALIDATE_OFFSET(ES2ResourceContainer,
                        availableResources, 0x08);
        VALIDATE_OFFSET(ES2ResourceContainer, maxUnusedSize,
                        0x18);
        VALIDATE_OFFSET(ES2ResourceContainer, curSize, 0x1C);
#pragma GCC diagnostic pop
    }
};

VALIDATE_SIZE(ES2ResourceContainer, 0x20);
