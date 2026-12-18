// RpUvAnim — see RpUvAnim.h. Reimplemented from the arm64
// disassembly of the locked target at 0x25E8A0..0x25FB28
// (RWMBR/SDK/plugin/uvanim/rpuvanim.cpp, 27 ledger symbols
// including the file-local UVAnimOpen/Close/Constructor/
// Destructor/Copy/Read/Write/Size,
// _rpUVAnimCreateConsistantMatrices and CreateDummyAnim).
// Status: reversed, NOT yet verified on device.
//
// Engine function pointers (TERAMATI offsets into the block
// pointed to by RwEngineInstance): +0x268 freeListAlloc,
// +0x270 freeListFree (names INFERENSI, cf. RpMatFx.cpp).

#include "RpUvAnim.h"

#include <cstdint>
#include <cstring>

enum RwOpCombineType : int32; // bamatrix.h, Renderer/RwFrame.h

// Not-yet-reversed RenderWare externals (TERAMATI calls;
// unmapped/wrapper-known in the ledger). RtAnim* and
// RpMatFXMaterialSetUVTransformMatrices are declared in
// RtAnim.h / below.
int32 RwEngineRegisterPlugin(int32 size, uint32 pluginID,
                             void* (*open)(void*, int32, int32),
                             void* (*close)(void*, int32, int32));
int32 RpMaterialRegisterPlugin(
    int32 size, uint32 pluginID,
    void* (*construct)(void*, int32, int32),
    void* (*destruct)(void*, int32, int32),
    void* (*copy)(void*, const void*, int32, int32));
RwBool RpMaterialRegisterPluginStream(
    uint32 pluginID,
    RwStream* (*read)(RwStream*, int32, void*, int32, int32),
    RwStream* (*write)(RwStream*, int32, const void*, int32, int32),
    int32 (*getSize)(const void*, int32, int32));
RwFreeList* RwFreeListCreateAndPreallocateSpace(int32 entrySize,
                                                int32 entriesPerBlock,
                                                int32 alignment,
                                                int32 preallocBlocks,
                                                RwFreeList* storage);
RwBool RwFreeListDestroy(RwFreeList* freeList);
void RtDictSchemaInit(RtDictSchema* schema);
void RtDictSchemaDestruct(RtDictSchema* schema);
RtDict* RtDictSchemaGetCurrentDict(RtDictSchema* schema);
void* RtDictFindNamedEntry(RtDict* dict, const char* name);
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version);
RwStream* RwStreamReadInt32(RwStream* stream, int32* data,
                            uint32 length);
RwStream* RwStreamRead(RwStream* stream, void* data, uint32 length);
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* data,
                             uint32 length);
RwStream* RwStreamWrite(RwStream* stream, const void* data,
                        uint32 length);
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type, int32 length,
                                             uint32 version,
                                             uint32 buildNum);
RwMatrixTag* RwMatrixCreate();
RwBool RwMatrixDestroy(RwMatrixTag* matrix);
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix);
RwMatrixTag* RwMatrixTranslate(RwMatrixTag* matrix,
                               const RwV3d* translation,
                               RwOpCombineType combineOp);
RwMatrixTag* RwMatrixRotate(RwMatrixTag* matrix, const RwV3d* axis,
                            float angle, RwOpCombineType combineOp);
RwMatrixTag* RwMatrixTransform(RwMatrixTag* matrix,
                               const RwMatrixTag* transform,
                               RwOpCombineType combineOp);
RpMaterial* RpMatFXMaterialSetUVTransformMatrices(
    RpMaterial* material, RwMatrixTag* baseTransform,
    RwMatrixTag* dualTransform);
void RpUVAnimLinearKeyFrameApply(void* matrix, void* keyFrame);
void RpUVAnimParamKeyFrameApply(void* matrix, void* keyFrame);
void RpUVAnimLinearKeyFrameBlend(void* out, void* in1, void* in2,
                                 float alpha);
void RpUVAnimParamKeyFrameBlend(void* out, void* in1, void* in2,
                                float alpha);
void RpUVAnimLinearKeyFrameInterpolate(void* out, void* in1,
                                       void* in2, float time,
                                       void* customData);
void RpUVAnimParamKeyFrameInterpolate(void* out, void* in1,
                                      void* in2, float time,
                                      void* customData);
void RpUVAnimLinearKeyFrameAdd(void* out, void* in1, void* in2);
void RpUVAnimParamKeyFrameAdd(void* out, void* in1, void* in2);
void RpUVAnimLinearKeyFrameMulRecip(void* out, void* in);
void RpUVAnimParamKeyFrameMulRecip(void* out, void* in);
void* RpUVAnimKeyFrameStreamRead(RwStream* stream,
                                 RtAnimAnimation* animation);
void* RpUVAnimKeyFrameStreamWrite(const RtAnimAnimation* animation,
                                  RwStream* stream);
int32 RpUVAnimKeyFrameStreamGetSize(const RtAnimAnimation* animation);
void RpUVAnimKeyFrameInit(const RtAnimAnimation* animation,
                          RpUVAnimKeyFrame* keyFrame,
                          RpUVAnimKeyFrame* prevFrame, float time,
                          const RwMatrixTag* matrix);

extern "C" void* RwEngineInstance; // 0x89A358

extern "C" {
RwModuleInfo rpUVAnimModule; // 0x896048
RpUVAnimMaterialGlobalVars RpUVAnimMaterialGlobals; // 0x896050
const RwV3d rpUVAnimPivot = {-0.5f, -0.5f, 0.0f};    // 0x710B08
const RwV3d rpUVAnimInvPivot = {0.5f, 0.5f, 0.0f};   // 0x710B14
// Initial values TERAMATI from .data + relocations at 0x8521F0.
RtDictSchema _rpUVAnimDictSchema = {
    "UVAnim",   // name
    0x2B,       // dictChunkType
    0x1B,       // entryChunkType
    0x36000,    // compatibilityVersion
    0,          // pad14
    nullptr,    // dictionaries
    nullptr,    // current
    reinterpret_cast<RtDictEntryAddRefCallBack>(&RpUVAnimAddRef),
    reinterpret_cast<RtDictEntryDestroyCallBack>(&RpUVAnimDestroy),
    reinterpret_cast<RtDictEntryGetNameCallBack>(&RpUVAnimGetName),
    reinterpret_cast<RtDictEntryStreamGetSizeCallBack>(
        &RtAnimAnimationStreamGetSize),
    reinterpret_cast<RtDictEntryStreamReadCallBack>(
        &RtAnimAnimationStreamRead),
    nullptr, // streamReadCompatibilityCB
    // Original table stores RtAnimAnimationStreamWrite
    // (RwBool(const RtAnimAnimation*, RwStream*)) in the
    // const void* (*)(const void*, RwStream*) slot; cast via
    // uintptr_t to keep the mismatch explicit, not hidden.
    reinterpret_cast<RtDictEntryStreamWriteCallBack>(
        reinterpret_cast<std::uintptr_t>(
            &RtAnimAnimationStreamWrite)),
};
// Initial values TERAMATI from .data + relocations at
// 0x852250 / 0x8522A8 (typeID, interp/anim keyframe sizes,
// callbacks, customDataSize 0x44).
RtAnimInterpolatorInfo _rpUVAnimLinearInterpolatorInfo = {
    0x1C0, 0x28, 0x28, 0,
    &RpUVAnimLinearKeyFrameApply,
    &RpUVAnimLinearKeyFrameBlend,
    &RpUVAnimLinearKeyFrameInterpolate,
    &RpUVAnimLinearKeyFrameAdd,
    &RpUVAnimLinearKeyFrameMulRecip,
    &RpUVAnimKeyFrameStreamRead,
    &RpUVAnimKeyFrameStreamWrite,
    &RpUVAnimKeyFrameStreamGetSize,
    0x44, 0,
};
RtAnimInterpolatorInfo _rpUVAnimParamInterpolatorInfo = {
    0x1C1, 0x28, 0x28, 0,
    &RpUVAnimParamKeyFrameApply,
    &RpUVAnimParamKeyFrameBlend,
    &RpUVAnimParamKeyFrameInterpolate,
    &RpUVAnimParamKeyFrameAdd,
    &RpUVAnimParamKeyFrameMulRecip,
    &RpUVAnimKeyFrameStreamRead,
    &RpUVAnimKeyFrameStreamWrite,
    &RpUVAnimKeyFrameStreamGetSize,
    0x44, 0,
};
} // extern "C"

static RwFreeList* _rpUVAnimCustomDataFreeList
    asm("_ZL27_rpUVAnimCustomDataFreeList"); // 0x896058
static int32 _rpUVAnimCustomDataFreeListBlockSize
    asm("_ZL36_rpUVAnimCustomDataFreeListBlockSize") = 128;
                                             // 0x852300
static int32 _rpUVAnimCustomDataFreeListPreallocBlocks
    asm("_ZL41_rpUVAnimCustomDataFreeListPreallocBlocks") = 1;
                                             // 0x852304

namespace {

template <typename T>
T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

_rpUVAnimCustomData* CustomData(RtAnimAnimation* animation) {
    return static_cast<_rpUVAnimCustomData*>(animation->customData);
}
const _rpUVAnimCustomData* CustomData(
    const RtAnimAnimation* animation) {
    return static_cast<const _rpUVAnimCustomData*>(
        animation->customData);
}

RpUVAnimMaterialExtension* Extension(void* material) {
    return reinterpret_cast<RpUVAnimMaterialExtension*>(
        static_cast<char*>(material) +
        RpUVAnimMaterialGlobals.engineOffset);
}
const RpUVAnimMaterialExtension* Extension(const void* material) {
    return reinterpret_cast<const RpUVAnimMaterialExtension*>(
        static_cast<const char*>(material) +
        RpUVAnimMaterialGlobals.engineOffset);
}

void* FreeListAlloc(RwFreeList* freeList) {
    using Fn = void* (*)(RwFreeList*);
    return At<Fn>(RwEngineInstance, 0x268)(freeList);
}
void FreeListFree(RwFreeList* freeList, void* entry) {
    using Fn = void (*)(RwFreeList*, void*);
    At<Fn>(RwEngineInstance, 0x270)(freeList, entry);
}

// The inlined refcount drop shared by RpUVAnimDestroy,
// UVAnimDestructor and UVAnimRead's failure path (TERAMATI).
void DestroyAnimation(RtAnimAnimation* animation) {
    if (--CustomData(animation)->refCount == 0) {
        FreeListFree(_rpUVAnimCustomDataFreeList,
                     animation->customData);
        RtAnimAnimationDestroy(animation);
    }
}

// The inlined identity init in RpMaterialUVAnimApplyUpdate:
// flags is ORed with 0x20003, pads are left untouched
// (TERAMATI quirk).
void SetIdentity(RwMatrixTag* matrix) {
    matrix->right = {1.0f, 0.0f, 0.0f};
    matrix->flags |= 0x20003;
    matrix->up = {0.0f, 1.0f, 0.0f};
    matrix->at = {0.0f, 0.0f, 1.0f};
    matrix->pos = {0.0f, 0.0f, 0.0f};
}

} // namespace

RtAnimAnimation* RpUVAnimAddRef(RtAnimAnimation* animation) {
    CustomData(animation)->refCount++;
    return animation;
}

RwBool RpUVAnimDestroy(RtAnimAnimation* animation) {
    DestroyAnimation(animation);
    return 1;
}

const char* RpUVAnimGetName(const RtAnimAnimation* animation) {
    return CustomData(animation)->name;
}

#define RPUVANIM_NOINLINE __attribute__((noinline, used))

static void* RPUVANIM_NOINLINE UVAnimOpen(void* object, int32, int32) {
    _rpUVAnimCustomDataFreeList =
        RwFreeListCreateAndPreallocateSpace(
            0x44, _rpUVAnimCustomDataFreeListBlockSize, 4,
            _rpUVAnimCustomDataFreeListPreallocBlocks,
            _rpUVAnimCustomDataFreeList);
    if (!_rpUVAnimCustomDataFreeList)
        object = nullptr;
    RtDictSchemaInit(&_rpUVAnimDictSchema);
    RtAnimRegisterInterpolationScheme(
        &_rpUVAnimLinearInterpolatorInfo);
    RtAnimRegisterInterpolationScheme(
        &_rpUVAnimParamInterpolatorInfo);
    rpUVAnimModule.numInstances++;
    return object;
}

static void* RPUVANIM_NOINLINE UVAnimClose(void* object, int32,
                                           int32) {
    rpUVAnimModule.numInstances--;
    RtDictSchemaDestruct(&_rpUVAnimDictSchema);
    if (_rpUVAnimCustomDataFreeList) {
        RwFreeListDestroy(_rpUVAnimCustomDataFreeList);
        _rpUVAnimCustomDataFreeList = nullptr;
    }
    return object;
}

static void* RPUVANIM_NOINLINE UVAnimConstructor(void* object, int32,
                                                 int32) {
    std::memset(Extension(object), 0, 0x50);
    return object;
}

static void* RPUVANIM_NOINLINE UVAnimDestructor(void* object, int32,
                                                int32) {
    RpUVAnimMaterialExtension* ext = Extension(object);
    if (ext->uv[0])
        RwMatrixDestroy(ext->uv[0]);
    ext->uv[0] = nullptr;
    if (ext->uv[1])
        RwMatrixDestroy(ext->uv[1]);
    ext->uv[1] = nullptr;
    for (int32 i = 0; i < 8; i++) {
        if (ext->interp[i]) {
            DestroyAnimation(At<RtAnimAnimation*>(ext->interp[i], 0));
            RtAnimInterpolatorDestroy(ext->interp[i]);
        }
    }
    return object;
}

static void* RPUVANIM_NOINLINE UVAnimCopy(void* dst, const void* src,
                                          int32, int32) {
    RpUVAnimMaterialExtension* dstExt = Extension(dst);
    std::memcpy(dstExt, Extension(src), 0x50);
    for (int32 i = 0; i < 8; i++)
        if (dstExt->interp[i])
            RpUVAnimAddRef(At<RtAnimAnimation*>(dstExt->interp[i], 0));
    return dst;
}

static RtAnimAnimation* RPUVANIM_NOINLINE
CreateDummyAnim(const char* name);

static RpUVAnimMaterialExtension* RPUVANIM_NOINLINE
_rpUVAnimCreateConsistantMatrices(RpUVAnimMaterialExtension* ext);

static RwStream* RPUVANIM_NOINLINE UVAnimRead(RwStream* stream, int32,
                                              void* object, int32,
                                              int32) {
    if (!RwStreamFindChunk(stream, 1, nullptr, nullptr))
        return nullptr;
    int32 channels;
    if (!RwStreamReadInt32(stream, &channels, 4))
        return nullptr;
    RpUVAnimMaterialExtension* ext = Extension(object);
    for (int32 i = 0; i < 8; i++) {
        if (!(channels & (1 << i)))
            continue;
        char name[32];
        if (!RwStreamRead(stream, name, 0x20))
            return nullptr;
        RtAnimAnimation* animation = nullptr;
        if (RtDict* dict =
                RtDictSchemaGetCurrentDict(&_rpUVAnimDictSchema)) {
            animation = static_cast<RtAnimAnimation*>(
                RtDictFindNamedEntry(dict, name));
            if (animation)
                RpUVAnimAddRef(animation);
        }
        if (!animation) {
            animation = CreateDummyAnim(name);
            if (!animation)
                return nullptr;
        }
        if (!stream)
            return nullptr;
        Set360UVAnimHack(true);
        ext->interp[i] = RtAnimInterpolatorCreate(
            RtAnimAnimationGetNumNodes(animation),
            At<RtAnimInterpolatorInfo*>(animation, 0)
                ->interpKeyFrameSize);
        if (!ext->interp[i] ||
            !RtAnimInterpolatorSetCurrentAnim(ext->interp[i],
                                              animation)) {
            Set360UVAnimHack(false);
            DestroyAnimation(animation);
            return nullptr;
        }
        Set360UVAnimHack(false);
    }
    return _rpUVAnimCreateConsistantMatrices(ext) ? stream : nullptr;
}

static RwStream* RPUVANIM_NOINLINE UVAnimWrite(RwStream* stream, int32,
                                               const void* object,
                                               int32, int32) {
    const RpUVAnimMaterialExtension* ext = Extension(object);
    int32 channels = 0;
    int32 size = 4;
    for (int32 i = 0; i < 8; i++)
        if (ext->interp[i]) {
            channels |= 1 << i;
            size += 0x20;
        }
    if (!_rwStreamWriteVersionedChunkHeader(stream, 1, size, 0x36003,
                                            0xFFFF) ||
        !RwStreamWriteInt32(stream, &channels, 4))
        return nullptr;
    for (int32 i = 0; i < 8; i++)
        if (ext->interp[i])
            RwStreamWrite(stream,
                          CustomData(At<RtAnimAnimation*>(
                                         ext->interp[i], 0))
                              ->name,
                          0x20); // result ignored (TERAMATI)
    return stream;
}

static int32 RPUVANIM_NOINLINE UVAnimSize(const void* object, int32,
                                          int32) {
    const RpUVAnimMaterialExtension* ext = Extension(object);
    int32 count = 0;
    for (int32 i = 0; i < 8; i++)
        if (ext->interp[i])
            count++;
    return count ? 0x10 + 0x20 * count : 0;
}

RwBool RpUVAnimPluginAttach() {
    if (RwEngineRegisterPlugin(0, 0x135, &UVAnimOpen, &UVAnimClose) <
        0)
        return 0;
    RpUVAnimMaterialGlobals.engineOffset = RpMaterialRegisterPlugin(
        0x50, 0x135, &UVAnimConstructor, &UVAnimDestructor,
        &UVAnimCopy);
    RwBool stream = RpMaterialRegisterPluginStream(
        0x135, &UVAnimRead, &UVAnimWrite, &UVAnimSize);
    return (RpUVAnimMaterialGlobals.engineOffset | stream) >= 0;
}

void RpUVAnimSetFreeListCreateParams(int32 blockSize,
                                     int32 preallocBlocks) {
    _rpUVAnimCustomDataFreeListBlockSize = blockSize;
    _rpUVAnimCustomDataFreeListPreallocBlocks = preallocBlocks;
}

_rpUVAnimCustomData* _rpUVAnimCustomDataStreamRead(RwStream* stream) {
    auto* customData = static_cast<_rpUVAnimCustomData*>(
        FreeListAlloc(_rpUVAnimCustomDataFreeList));
    if (!customData)
        return nullptr;
    if (!RwStreamRead(stream, customData->name, 0x20) ||
        !RwStreamReadInt32(stream, customData->nodeToUVChannelMap,
                           0x20))
        return nullptr; // entry leaked (TERAMATI)
    customData->refCount = 1;
    return customData;
}

const _rpUVAnimCustomData* _rpUVAnimCustomDataStreamWrite(
    const _rpUVAnimCustomData* customData, RwStream* stream) {
    if (!RwStreamWrite(stream, customData->name, 0x20))
        return customData; // failure not signalled (TERAMATI)
    return RwStreamWriteInt32(stream,
                              customData->nodeToUVChannelMap, 0x20)
               ? customData
               : nullptr;
}

int32 _rpUVAnimCustomDataStreamGetSize(const _rpUVAnimCustomData*) {
    return 0x40;
}

RtAnimAnimation* RpUVAnimCreate(const char* name, uint32 numNodes,
                                uint32 numFrames, float duration,
                                uint32* nodeToUVChannelMap,
                                RpUVAnimKeyFrameType type) {
    RtAnimInterpolatorInfo* info;
    if (type == rpUVANIMPARAMKEYFRAMES)
        info = &_rpUVAnimParamInterpolatorInfo;
    else if (type == rpUVANIMLINEARKEYFRAMES)
        info = &_rpUVAnimLinearInterpolatorInfo;
    else
        return nullptr;
    RtAnimAnimation* animation = RtAnimAnimationCreate(
        info->typeID, static_cast<int32>(numFrames), 0, duration);
    if (!animation)
        return nullptr;
    auto* customData = static_cast<_rpUVAnimCustomData*>(
        FreeListAlloc(_rpUVAnimCustomDataFreeList));
    if (!customData)
        return nullptr; // animation leaked (TERAMATI)
    std::strncpy(customData->name, name, 0x20);
    customData->name[0x1F] = '\0';
    std::memcpy(customData->nodeToUVChannelMap, nodeToUVChannelMap,
                numNodes * 4);
    customData->refCount = 1;
    animation->customData = customData;
    return animation;
}

RpMaterial* RpMaterialUVAnimApplyUpdate(RpMaterial* material) {
    RpUVAnimMaterialExtension* ext = Extension(material);
    if (ext->uv[0])
        SetIdentity(ext->uv[0]);
    if (ext->uv[1])
        SetIdentity(ext->uv[1]);
    for (int32 i = 0; i < 8; i++) {
        RtAnimInterpolator* interp = ext->interp[i];
        if (!interp)
            continue;
        int32 numNodes = At<int32>(interp, 0x4C);
        if (numNodes < 1)
            continue;
        auto applyCB = At<RtAnimKeyFrameApplyCallBack>(interp, 0x60);
        int32 interpKeyFrameSize = At<int32>(interp, 0x44);
        const int32* map =
            CustomData(At<RtAnimAnimation*>(interp, 0))
                ->nodeToUVChannelMap;
        char* keyFrame = reinterpret_cast<char*>(interp) + 0x80;
        for (int32 node = 0; node < numNodes; node++) {
            uint32 channel = static_cast<uint32>(map[node]);
            if (channel <= 1 && ext->uv[channel]) {
                // flags/pads uninitialized, as in the original.
                RwMatrixTag matrix;
                if (applyCB ==
                    reinterpret_cast<RtAnimKeyFrameApplyCallBack>(
                        &RpUVAnimLinearKeyFrameApply)) {
                    const float* uv =
                        reinterpret_cast<const float*>(keyFrame +
                                                       0x10);
                    matrix.right = {uv[0], uv[1], 0.0f};
                    matrix.up = {uv[2], uv[3], 0.0f};
                    matrix.at = {0.0f, 0.0f, 0.0f};
                    matrix.pos = {uv[4], uv[5], 0.0f};
                    RwMatrixUpdate(&matrix);
                } else if (applyCB ==
                           reinterpret_cast<
                               RtAnimKeyFrameApplyCallBack>(
                               &RpUVAnimParamKeyFrameApply)) {
                    const float* data =
                        reinterpret_cast<const float*>(keyFrame +
                                                       0x0C);
                    // theta, s0, s1, skew, x, y at data[0..5].
                    matrix.right = {data[1], data[3], 0.0f};
                    matrix.up = {0.0f, data[2], 0.0f};
                    matrix.at = {0.0f, 0.0f, 0.0f};
                    matrix.pos = {data[4], data[5], 0.0f};
                    RwMatrixUpdate(&matrix);
                    RwMatrixTranslate(
                        &matrix, &rpUVAnimPivot,
                        static_cast<RwOpCombineType>(2));
                    RwV3d axis = {0.0f, 0.0f, 1.0f};
                    RwMatrixRotate(&matrix, &axis,
                                   data[0] / 3.1415927410125732f *
                                       180.0f,
                                   static_cast<RwOpCombineType>(2));
                    RwMatrixTranslate(
                        &matrix, &rpUVAnimInvPivot,
                        static_cast<RwOpCombineType>(2));
                } else {
                    applyCB(&matrix, keyFrame);
                }
                RwMatrixTransform(ext->uv[channel], &matrix,
                                  static_cast<RwOpCombineType>(1));
            }
            keyFrame += interpKeyFrameSize;
        }
    }
    RpMatFXMaterialSetUVTransformMatrices(material, ext->uv[0],
                                          ext->uv[1]);
    return material;
}

RpMaterial* RpMaterialSetUVAnim(RpMaterial* material,
                                RtAnimAnimation* animation,
                                uint32 index) {
    RpUVAnimMaterialExtension* ext = Extension(material);
    ext->interp[index] = RtAnimInterpolatorCreate(
        RtAnimAnimationGetNumNodes(animation),
        At<RtAnimInterpolatorInfo*>(animation, 0)
            ->interpKeyFrameSize);
    if (!ext->interp[index])
        return nullptr;
    Set360UVAnimHack(true);
    RtAnimInterpolatorSetCurrentAnim(ext->interp[index], animation);
    Set360UVAnimHack(false);
    if (!_rpUVAnimCreateConsistantMatrices(ext)) {
        RtAnimInterpolatorDestroy(ext->interp[index]);
        return nullptr; // slot not cleared (TERAMATI)
    }
    RpUVAnimAddRef(animation);
    return material;
}

static RpUVAnimMaterialExtension* RPUVANIM_NOINLINE
_rpUVAnimCreateConsistantMatrices(RpUVAnimMaterialExtension* ext) {
    for (int32 channel = 0; channel < 2; channel++) {
        bool needed = false;
        uint32 i = 0, node = 0;
        while (i < 8) {
            RtAnimInterpolator* interp = ext->interp[i];
            if (!interp) {
                i++;
                continue;
            }
            const int32* map =
                CustomData(At<RtAnimAnimation*>(interp, 0))
                    ->nodeToUVChannelMap;
            if (map[node] == channel) {
                needed = true;
                break;
            }
            bool done = node + 1 >=
                        static_cast<uint32>(At<int32>(interp, 0x4C));
            node = done ? 0 : node + 1;
            i += done ? 1 : 0;
        }
        if (needed) {
            if (!ext->uv[channel]) {
                ext->uv[channel] = RwMatrixCreate();
                if (!ext->uv[channel])
                    return nullptr;
            }
        } else if (ext->uv[channel]) {
            RwMatrixDestroy(ext->uv[channel]);
            ext->uv[channel] = nullptr;
        }
    }
    return ext;
}

RtAnimInterpolator* RpMaterialUVAnimGetInterpolator(
    RpMaterial* material, uint32 index) {
    return Extension(material)->interp[index];
}

RpMaterial* RpMaterialUVAnimSetInterpolator(
    RpMaterial* material, RtAnimInterpolator* interpolator,
    uint32 index) {
    Extension(material)->interp[index] = interpolator;
    return material;
}

namespace {
RpMaterial* ForEachInterpolator(
    RpMaterial* material, float time,
    RwBool (*fn)(RtAnimInterpolator*, float)) {
    RpUVAnimMaterialExtension* ext = Extension(material);
    for (int32 i = 0; i < 8; i++)
        if (ext->interp[i])
            fn(ext->interp[i], time);
    return material;
}
} // namespace

RpMaterial* RpMaterialUVAnimSetCurrentTime(RpMaterial* material,
                                           float time) {
    return ForEachInterpolator(material, time,
                               &RtAnimInterpolatorSetCurrentTime);
}

RpMaterial* RpMaterialUVAnimAddAnimTime(RpMaterial* material,
                                        float deltaTime) {
    return ForEachInterpolator(material, deltaTime,
                               &RtAnimInterpolatorAddAnimTime);
}

RpMaterial* RpMaterialUVAnimSubAnimTime(RpMaterial* material,
                                        float deltaTime) {
    return ForEachInterpolator(material, deltaTime,
                               &RtAnimInterpolatorSubAnimTime);
}

RwBool RpMaterialUVAnimExists(const RpMaterial* material) {
    const RpUVAnimMaterialExtension* ext = Extension(material);
    for (int32 i = 0; i < 8; i++)
        if (ext->interp[i])
            return 1;
    return 0;
}

static RtAnimAnimation* RPUVANIM_NOINLINE
CreateDummyAnim(const char* name) {
    RtAnimAnimation* animation = RtAnimAnimationCreate(
        _rpUVAnimLinearInterpolatorInfo.typeID, 2, 0, 1.0f);
    if (!animation)
        return nullptr;
    auto* customData = static_cast<_rpUVAnimCustomData*>(
        FreeListAlloc(_rpUVAnimCustomDataFreeList));
    if (!customData)
        return nullptr; // animation leaked (TERAMATI)
    std::strncpy(customData->name, name, 0x20);
    customData->name[0x1F] = '\0';
    customData->nodeToUVChannelMap[0] = 0;
    customData->refCount = 1;
    animation->customData = customData;
    RwMatrixTag identity;
    identity.right = {1.0f, 0.0f, 0.0f};
    identity.flags = 0xFFFFFFFF; // -1 (TERAMATI quirk)
    identity.up = {0.0f, 1.0f, 0.0f};
    identity.at = {0.0f, 0.0f, 1.0f};
    identity.pos = {0.0f, 0.0f, 0.0f};
    auto* frames =
        static_cast<RpUVAnimKeyFrame*>(animation->pFrames);
    int32 animKeyFrameSize =
        At<RtAnimInterpolatorInfo*>(animation, 0)->animKeyFrameSize;
    RpUVAnimKeyFrameInit(animation, frames, nullptr, 0.0f,
                         &identity);
    RpUVAnimKeyFrameInit(
        animation,
        reinterpret_cast<RpUVAnimKeyFrame*>(
            reinterpret_cast<char*>(frames) + animKeyFrameSize),
        frames, 1.0f, &identity);
    return animation;
}
