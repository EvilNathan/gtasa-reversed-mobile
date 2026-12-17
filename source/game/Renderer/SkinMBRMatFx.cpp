// SkinMBRMatFx.cpp — see SkinMBRMatFx.h. Bodies from the
// arm64 disassembly of
// RWMBR/SDK/plugin/skin2/mbr/skinmbrmatfx.cpp in the locked
// target (0x25CA20..0x25CAE4). Status: reversed, NOT
// verified.

#include "SkinMBRMatFx.h"

#include <cstddef>

// Canonical declaration in RwClump.h:277 (0x2BC1E8).
int32 RpAtomicGetPluginOffset(uint32 pluginID);

// Layout pins (TERAMATI offsets; the struct VALIDATEs live
// in RpSkin.h / ClothesBuilder.h).
static_assert(offsetof(SkinGlobals, platform) == 0x38,
              "SkinGlobals.platform offset");
static_assert(offsetof(SkinGlobalPlatform, pipelines) == 0x00,
              "SkinGlobalPlatform.pipelines offset");
static_assert(sizeof(RpAtomic) == 0xA8, "RpAtomic size");

// --- skinmbrmatfx.cpp --------------------------------------

RwBool _rpSkinPipelinesCreate(uint32 /*flags*/) { // 0x25CA20
    // flags is never read (quirk). Previous pipelines are
    // overwritten without being destroyed.
    for (int32 i = 0; i < 4; i++)
        _rpSkinGlobals.platform.pipelines[i] = nullptr;
    _rpSkinGlobals.platform.pipelines[0] =
        _rpSkinOpenGLPipelineCreate(rpSKINTYPEGENERIC, nullptr);
    _rpSkinGlobals.platform.pipelines[1] =
        _rpSkinOpenGLPipelineCreate(
            rpSKINTYPEMATFX, _rpMatFXOpenGLAllInOneRenderCB);
    return 1; // even when either creation returned null
}

RpAtomic* _rpSkinPipelinesAttach(RpAtomic* atomic,
                                 RpSkinType type) { // 0x25CA78
    int32 index;
    if (type == rpSKINTYPEGENERIC) {
        index = 0;
    } else if (type == rpSKINTYPEMATFX) {
        index = 1; // no plugin/effects check (quirk)
    } else {
        // rpNASKINTYPE / rpSKINTYPETOON / garbage: MatFX
        // only with the MatFX atomic plugin (0x120) present
        // at offset >= 1 (signed; 0 also falls back) and
        // effects enabled on this atomic.
        index = (RpAtomicGetPluginOffset(0x120) >= 1 &&
                 RpMatFXAtomicQueryEffects(atomic) != 0)
                    ? 1
                    : 0;
    }
    // atomic->pipeline (+0xA0), written even when null.
    *reinterpret_cast<RxPipeline**>(
        reinterpret_cast<char*>(atomic) + 0xA0) =
        _rpSkinGlobals.platform.pipelines[index];
    return atomic;
}
