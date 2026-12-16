#pragma once

#include "ES2ResourceContainer.h"

// ES2TextureContainer -- original
// RWMBR/SDK/rq/es2/RQES2Texture.cpp:110 (DWARF), size 0x20,
// public ES2ResourceContainer at +0x00, no own members
// (DWARF children are only the inheritance, the ctor and
// DeleteResource). The single ledger symbol,
// DeleteResource 0x266ADC (weak in the original, as is its
// vtable -- INFERENSI: defined in-class; the definition
// here is a strong TU definition, repo convention), is
// reimplemented in ES2TextureContainer.cpp from the arm64
// disassembly of the locked target (SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout is entirely the base's (ES2ResourceContainer.h,
// the canonical header, reused not duplicated): vptr +0x00,
// availableResources +0x08, maxUnusedSize +0x18, curSize
// +0x1C. The vtable (0x8221B0 in the original) has the one
// slot 0 = DeleteResource (relocation at 0x8221C0).
//
// The global instance is es2TexPool (0x89A1C0, constructed
// at RQES2Texture.cpp:123, DWARF). It is NOT defined here:
// ES2Texture.cpp still declares it as a bare char and
// tests/collision_stubs.cpp has a weak es2TexPool stub, so
// defining the real object is a coordinator dedupe step
// (switch ES2Texture.cpp to this header, drop the stub).
//
// CONFLICTS / DEDUPE for the coordinator:
// - ES2ResourceContainer.h notes the derived pool type was
//   external/BELUM TERBUKTI; this header is that type.
// - No collision_stubs.cpp stub exists for DeleteResource
//   or the vtable (checked); the weak glDeleteTextures stub
//   there loses to a real GLES link / the test stub.

class ES2TextureContainer : public ES2ResourceContainer {
public:
    // RQES2Texture.cpp:114, inline in the original (no
    // ledger symbol; the inlined instance in the
    // _GLOBAL__sub_I_RQES2Texture.cpp initializer passes
    // maxSize = 0, DWARF DW_AT_const_value 0). Quirk: as
    // constructed maxUnusedSize is 0, so PutResource's
    // threshold maxUnusedSize/4 == 0 deletes every id
    // immediately and nothing is ever pooled -- unless
    // maxUnusedSize is raised later by code outside this
    // class (BELUM TERBUKTI: no such write was traced).
    ES2TextureContainer() : ES2ResourceContainer(0) {}

protected:
    // 0x266ADC, RQES2Texture.cpp:118, virtual slot 0,
    // parameter GLuint in DWARF. glDeleteTextures(1, &id)
    // and nothing else: `this` is never read, id == 0 is
    // not checked, and the bound/active texture tracking
    // in ES2Texture is not touched (quirks preserved).
    void DeleteResource(uint32 id) override;

public:
    // Inherited-layout pin (members are protected, so the
    // offsetof checks live in this complete-class context;
    // never called, emits nothing). Same offsets as the
    // base: no own members follow curSize.
    static void ValidateLayout() {
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
        VALIDATE_OFFSET(ES2TextureContainer,
                        availableResources, 0x08);
        VALIDATE_OFFSET(ES2TextureContainer, maxUnusedSize,
                        0x18);
        VALIDATE_OFFSET(ES2TextureContainer, curSize, 0x1C);
#pragma GCC diagnostic pop
    }
};

VALIDATE_SIZE(ES2TextureContainer, 0x20);
