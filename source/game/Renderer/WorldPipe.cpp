// WorldPipe.cpp — RWMBR/SDK/world/pipe/p2/mbr/wrldpipe.cpp
// in the original. All 7 ledger symbols
// (0x2CDB44..0x2CDD3C) from the arm64 disassembly/DWARF of
// the locked target. Status: reversed, NOT yet verified on
// device. TERAMATI unless marked INFERENSI / BELUM TERBUKTI
// (see WorldPipe.h for layouts, quirks and conflicts).

#include "WorldPipe.h"

namespace {

// rwPipeGlobals block (canonical struct in P2Core.h).
rwPipeGlobals& PipeGlobals() {
    return *reinterpret_cast<rwPipeGlobals*>(
        static_cast<char*>(RwEngineInstance) +
        _rxPipelineGlobalsOffset);
}

// Shared creator body: the world-sector and atomic creators
// differ only in the node definition, the platform slot,
// the default-pipeline setter, and the atomic one's extra
// lights-open gate (kept in the caller, after the store —
// see the dangling-slot quirk in the header).
RxPipeline* CreatePlatformPipeline(
    RxNodeDefinition* (*getNodeDefinition)()) {
    RxPipeline* pipeline = RxPipelineCreate();
    if (!pipeline)
        return nullptr;
    pipeline->pluginId = 2;
    RxPipeline* lockedPipe = RxPipelineLock(pipeline);
    if (!lockedPipe ||
        !RxLockedPipeUnlock(RxLockedPipeAddFragment(
            lockedPipe, nullptr, getNodeDefinition(), nullptr))) {
        _rxPipelineDestroy(pipeline);
        return nullptr;
    }
    return pipeline;
}

} // namespace

// ---- externals (owning TUs reversed in flight unless noted;
// mangling TERAMATI) -----------------------------------------
// Default-pipeline setters: bapipew.cpp (RpPipeWorld.h, not
// includable here). Lights: opengllights.cpp
// (OpenGLLights.h). Node definitions:
// nodeOpenGLAtomicAllInOne.cpp /
// nodeOpenGLWorldSectorAllInOne.cpp, not yet reversed.
RxPipeline* RpWorldSetDefaultSectorPipeline(RxPipeline* pipeline);
RxPipeline* RpAtomicSetDefaultPipeline(RxPipeline* pipeline);
RwBool _rpOpenGLLightPluginAttach();
RwBool _rwOpenGLLightsOpen();
RwBool _rwOpenGLLightsClose();
RxNodeDefinition* RxNodeDefinitionGetOpenGLAtomicAllInOne();
RxNodeDefinition* RxNodeDefinitionGetOpenGLWorldSectorAllInOne();

// 0x2CDB44 — bare tail branch; the callee's RwBool is the
// result.
RwBool _rxWorldDevicePluginAttach() {
    return _rpOpenGLLightPluginAttach();
}

// 0x2CDB48 — no platform material pipeline on this device.
RwBool _rpCreatePlatformMaterialPipelines() { return 1; }

// 0x2CDB50
void _rpDestroyPlatformMaterialPipelines() {}

// 0x2CDB54 — AddFragment's result feeds Unlock unchecked;
// the stored/default pipeline is the Create pointer. An
// existing platform pipeline is overwritten, not destroyed.
RwBool _rpCreatePlatformWorldSectorPipelines() {
    RxPipeline* pipeline = CreatePlatformPipeline(
        RxNodeDefinitionGetOpenGLWorldSectorAllInOne);
    if (!pipeline)
        return 0;
    PipeGlobals().platformWorldSectorPipeline = pipeline;
    RpWorldSetDefaultSectorPipeline(pipeline);
    return 1;
}

// 0x2CDBEC — setter(nullptr) first (substitutes the platform
// pipeline into the current slot, quirk), then destroy +
// clear the platform slot when set.
void _rpDestroyPlatformWorldSectorPipelines() {
    RpWorldSetDefaultSectorPipeline(nullptr);
    if (PipeGlobals().platformWorldSectorPipeline) {
        _rxPipelineDestroy(
            PipeGlobals().platformWorldSectorPipeline);
        PipeGlobals().platformWorldSectorPipeline = nullptr;
    }
}

// 0x2CDC44 — platform store + default set happen BEFORE
// _rwOpenGLLightsOpen; on lights-open failure the pipeline
// is destroyed and both slots dangle (quirk).
RwBool _rpCreatePlatformAtomicPipelines() {
    RxPipeline* pipeline = CreatePlatformPipeline(
        RxNodeDefinitionGetOpenGLAtomicAllInOne);
    if (!pipeline)
        return 0;
    PipeGlobals().platformAtomicPipeline = pipeline;
    RpAtomicSetDefaultPipeline(pipeline);
    if (!_rwOpenGLLightsOpen()) {
        _rxPipelineDestroy(pipeline);
        return 0;
    }
    return 1;
}

// 0x2CDCE4 — setter(nullptr) first (quirk as above), then
// destroy + clear, and _rwOpenGLLightsClose last (tail
// call; its RwBool is discarded).
void _rpDestroyPlatformAtomicPipelines() {
    RpAtomicSetDefaultPipeline(nullptr);
    if (PipeGlobals().platformAtomicPipeline) {
        _rxPipelineDestroy(PipeGlobals().platformAtomicPipeline);
        PipeGlobals().platformAtomicPipeline = nullptr;
    }
    _rwOpenGLLightsClose();
}
