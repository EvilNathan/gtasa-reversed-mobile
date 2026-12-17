#include "Im3dPipe.h"

// Im3dPipe.cpp — see Im3dPipe.h. Addresses in comments are
// the locked target's; behaviour including quirks follows
// the disassembly exactly where observable. PLT targets
// resolved via the GOT relocations (TERAMATI):
// RxPipelineCreate 0x277E30, RxPipelineLock 0x278F50,
// RxNodeDefinitionGetOpenGLImmInstance 0x276B00,
// RxNodeDefinitionGetOpenGLSubmitNoLight 0x276B20,
// RxLockedPipeAddFragment 0x279510, RxLockedPipeUnlock
// 0x27871C, _rxPipelineDestroy 0x277EAC,
// RwIm3DSetTransformPipeline 0x276478,
// RwIm3DSetRenderPipeline 0x2764B0.

namespace {

// Shared create body (INFERENSI source shape; the two
// originals are instruction-identical up to the tail).
// Returns the unlocked pipeline, or nullptr on any failure
// with the out slot(s) untouched by the caller.
RxPipeline* CreatePlatformPipeline(
    RxNodeDefinition* (*getNodeDefinition)()) {
    RxPipeline* pipeline = RxPipelineCreate();
    if (!pipeline)
        return nullptr;
    pipeline->pluginId = 1; // 0x40, stored before locking
    RxPipeline* locked = RxPipelineLock(pipeline);
    if (!locked) {
        _rxPipelineDestroy(pipeline);
        return nullptr;
    }
    // Result ignored (TERAMATI); nullptr nodeIndex and a
    // nullptr terminator for the variadic fragment list.
    RxLockedPipeAddFragment(locked, nullptr,
                            getNodeDefinition(), nullptr);
    RxPipeline* unlocked = RxLockedPipeUnlock(locked);
    if (!unlocked)
        // Quirk: destroys nullptr (a no-op in P2Core.cpp)
        // and leaks the locked pipeline.
        _rxPipelineDestroy(nullptr);
    return unlocked;
}

// Set-render order in both create and destroy (TERAMATI):
// triList, triFan, triStrip, lineList, polyLine — never
// pointList.
void SetRenderPipelines(RxPipeline* pipeline) {
    RwIm3DSetRenderPipeline(pipeline, rwPRIMTYPETRILIST);
    RwIm3DSetRenderPipeline(pipeline, rwPRIMTYPETRIFAN);
    RwIm3DSetRenderPipeline(pipeline, rwPRIMTYPETRISTRIP);
    RwIm3DSetRenderPipeline(pipeline, rwPRIMTYPELINELIST);
    RwIm3DSetRenderPipeline(pipeline, rwPRIMTYPEPOLYLINE);
}

} // namespace

// 0x276908
RwBool _rwIm3DCreatePlatformTransformPipeline(
    RxPipeline** pipeline) {
    RxPipeline* created = CreatePlatformPipeline(
        RxNodeDefinitionGetOpenGLImmInstance);
    if (!created)
        return 0;
    *pipeline = created;
    // Also installs it as the current transform pipeline;
    // the return value is discarded.
    RwIm3DSetTransformPipeline(created);
    return 1;
}

// 0x276990
RwBool _rwIm3DCreatePlatformRenderPipelines(
    rwIm3DRenderPipelines* pipelines) {
    RxPipeline* created = CreatePlatformPipeline(
        RxNodeDefinitionGetOpenGLSubmitNoLight);
    if (!created)
        return 0;
    // One pipeline in all five slots; pointList untouched.
    pipelines->triList = created;
    pipelines->triFan = created;
    pipelines->triStrip = created;
    pipelines->lineList = created;
    pipelines->polyLine = created;
    SetRenderPipelines(created);
    return 1;
}

// 0x276A5C
void _rwIm3DDestroyPlatformTransformPipeline(
    RxPipeline** pipeline) {
    // First, unconditionally: restores the platform
    // pipeline as current (see header quirk).
    RwIm3DSetTransformPipeline(nullptr);
    if (*pipeline) {
        _rxPipelineDestroy(*pipeline);
        *pipeline = nullptr;
    }
}

// 0x276A90
void _rwIm3DDestroyPlatformRenderPipelines(
    rwIm3DRenderPipelines* pipelines) {
    SetRenderPipelines(nullptr);
    if (pipelines->triList) {
        _rxPipelineDestroy(pipelines->triList);
        // First five slots only; pointList keeps its value.
        pipelines->triList = nullptr;
        pipelines->triFan = nullptr;
        pipelines->triStrip = nullptr;
        pipelines->lineList = nullptr;
        pipelines->polyLine = nullptr;
    }
}
