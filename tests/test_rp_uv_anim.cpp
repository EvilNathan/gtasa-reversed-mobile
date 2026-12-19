// Host tests for RpUvAnim (rpuvanim.cpp). No device, no game
// process. Externals already reversed in this repo (RtAnim.cpp,
// RpMatFx.cpp) are weak recording fakes so the real definitions
// win when linked; not-yet-reversed externals are strong fakes.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Animation/RpUvAnim.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK((a) > (b) - 0.001f && (a) < (b) + 0.001f)

template <typename T>
static T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

static std::vector<std::string> g_log;
static void Log(const std::string& s) { g_log.push_back(s); }
static int LogCount(const std::string& prefix) {
    int n = 0;
    for (auto& e : g_log)
        if (e.rfind(prefix, 0) == 0)
            n++;
    return n;
}

// ---- fake object layouts -----------------------------------------
struct RwStream {
    std::vector<uint8> in;
    size_t pos = 0;
    std::vector<uint8> out;
    bool failFind = false;
    int failReadOnCall = 0, readCalls = 0;
    int failWriteOnCall = 0, writeCalls = 0;
    bool failHeader = false;
};
struct RpMaterial {
    uint8 pad[0x28];
    RpUVAnimMaterialExtension ext;
};
struct RtDict {
    std::unordered_map<std::string, void*> entries;
};
enum RwOpCombineType : int32 {
    rwCOMBINEREPLACE = 0,
    rwCOMBINEPRECONCAT = 1,
    rwCOMBINEPOSTCONCAT = 2,
};

// ---- engine free-list function table ------------------------------
static int g_freeListAllocCalls = 0, g_freeListFreeCalls = 0;
static RwFreeList* g_lastAllocList = nullptr;
static void* g_lastFreedEntry = nullptr;
static bool g_failFreeListAlloc = false;
static void* FakeFreeListAlloc(RwFreeList* list) {
    g_freeListAllocCalls++;
    g_lastAllocList = list;
    if (g_failFreeListAlloc)
        return nullptr;
    void* p = std::malloc(0x44);
    std::memset(p, 0xAB, 0x44); // freelist garbage
    return p;
}
static void FakeFreeListFree(RwFreeList*, void* entry) {
    g_freeListFreeCalls++;
    g_lastFreedEntry = entry;
    std::free(entry);
}
static void* g_engineTable[0x278 / 8] = {};
extern "C" void* RwEngineInstance;
void* RwEngineInstance = g_engineTable;

// ---- weak fakes: already-reversed externals -----------------------
static bool g_failAnimCreate = false;
static std::unordered_map<void*, int32> g_animNumNodes;
__attribute__((weak)) RtAnimAnimation* RtAnimAnimationCreate(
    int32 typeID, int32 numFrames, int32 flags, float duration) {
    Log("animCreate:" + std::to_string(typeID) + ":" +
        std::to_string(numFrames) + ":" + std::to_string(flags));
    if (g_failAnimCreate)
        return nullptr;
    auto* anim = static_cast<RtAnimAnimation*>(
        std::calloc(1, sizeof(RtAnimAnimation)));
    anim->interpInfo = typeID == 0x1C1
                           ? &_rpUVAnimParamInterpolatorInfo
                           : &_rpUVAnimLinearInterpolatorInfo;
    anim->numFrames = numFrames;
    anim->duration = duration;
    anim->pFrames = std::malloc(numFrames * 0x28);
    std::memset(anim->pFrames, 0xCD, numFrames * 0x28);
    return anim;
}
__attribute__((weak)) RwBool
RtAnimAnimationDestroy(RtAnimAnimation* anim) {
    Log("animDestroy");
    std::free(anim->pFrames);
    std::free(anim);
    return 1;
}
__attribute__((weak)) int32
RtAnimAnimationGetNumNodes(const RtAnimAnimation* anim) {
    auto it = g_animNumNodes.find(const_cast<RtAnimAnimation*>(anim));
    return it == g_animNumNodes.end() ? 1 : it->second;
}
static bool g_failInterpCreate = false;
__attribute__((weak)) RtAnimInterpolator* RtAnimInterpolatorCreate(
    int32 numNodes, int32 maxInterpKeyFrameSize) {
    Log("interpCreate:" + std::to_string(numNodes) + ":" +
        std::to_string(maxInterpKeyFrameSize));
    if (g_failInterpCreate)
        return nullptr;
    auto* interp = static_cast<RtAnimInterpolator*>(std::calloc(
        1, 0x80 + numNodes * maxInterpKeyFrameSize));
    At<int32>(interp, 0x44) = maxInterpKeyFrameSize;
    At<int32>(interp, 0x4C) = numNodes;
    return interp;
}
__attribute__((weak)) RwBool
RtAnimInterpolatorDestroy(RtAnimInterpolator* interp) {
    Log("interpDestroy");
    std::free(interp);
    return 1;
}
static bool g_failSetCurrentAnim = false;
__attribute__((weak)) RwBool RtAnimInterpolatorSetCurrentAnim(
    RtAnimInterpolator* interp, RtAnimAnimation* anim) {
    Log("setCurrentAnim");
    if (g_failSetCurrentAnim)
        return 0;
    At<RtAnimAnimation*>(interp, 0) = anim;
    return 1;
}
__attribute__((weak)) RwBool RtAnimInterpolatorSetCurrentTime(
    RtAnimInterpolator* interp, float time) {
    Log("setTime:" + std::to_string(reinterpret_cast<uintptr_t>(interp) & 0xFFFF) +
        ":" + std::to_string(time));
    return 1;
}
__attribute__((weak)) RwBool RtAnimInterpolatorAddAnimTime(
    RtAnimInterpolator* interp, float time) {
    Log("addTime:" + std::to_string(reinterpret_cast<uintptr_t>(interp) & 0xFFFF) +
        ":" + std::to_string(time));
    return 1;
}
__attribute__((weak)) RwBool RtAnimInterpolatorSubAnimTime(
    RtAnimInterpolator* interp, float time) {
    Log("subTime:" + std::to_string(reinterpret_cast<uintptr_t>(interp) & 0xFFFF) +
        ":" + std::to_string(time));
    return 1;
}
__attribute__((weak)) RwBool RtAnimRegisterInterpolationScheme(
    RtAnimInterpolatorInfo* info) {
    Log("registerScheme:" + std::to_string(info->typeID));
    return 1;
}
__attribute__((weak)) void Set360UVAnimHack(bool enable) {
    Log(enable ? "hack:1" : "hack:0");
}
__attribute__((weak)) RtAnimAnimation*
RtAnimAnimationStreamRead(RwStream*) {
    return nullptr;
}
__attribute__((weak)) RwBool RtAnimAnimationStreamWrite(
    const RtAnimAnimation*, RwStream*) {
    return 1;
}
__attribute__((weak)) int32
RtAnimAnimationStreamGetSize(const RtAnimAnimation*) {
    return 0;
}
static RpMaterial* g_matFxMaterial = nullptr;
static RwMatrixTag *g_matFxBase = nullptr, *g_matFxDual = nullptr;
__attribute__((weak)) RpMaterial*
RpMatFXMaterialSetUVTransformMatrices(RpMaterial* material,
                                      RwMatrixTag* base,
                                      RwMatrixTag* dual) {
    g_matFxMaterial = material;
    g_matFxBase = base;
    g_matFxDual = dual;
    return material;
}

// ---- strong fakes: not-yet-reversed externals ---------------------
static void* (*g_openCB)(void*, int32, int32) = nullptr;
static void* (*g_closeCB)(void*, int32, int32) = nullptr;
static void* (*g_constructCB)(void*, int32, int32) = nullptr;
static void* (*g_destructCB)(void*, int32, int32) = nullptr;
static void* (*g_copyCB)(void*, const void*, int32, int32) = nullptr;
static RwStream* (*g_readCB)(RwStream*, int32, void*, int32,
                             int32) = nullptr;
static RwStream* (*g_writeCB)(RwStream*, int32, const void*, int32,
                              int32) = nullptr;
static int32 (*g_sizeCB)(const void*, int32, int32) = nullptr;
static int32 g_engineRegisterResult = 0;
static int32 g_materialRegisterResult = 0x28;
static RwBool g_streamRegisterResult = 1;
int32 RwEngineRegisterPlugin(int32 size, uint32 pluginID,
                             void* (*open)(void*, int32, int32),
                             void* (*close)(void*, int32, int32)) {
    Log("engineRegister:" + std::to_string(size) + ":" +
        std::to_string(pluginID));
    g_openCB = open;
    g_closeCB = close;
    return g_engineRegisterResult;
}
int32 RpMaterialRegisterPlugin(
    int32 size, uint32 pluginID,
    void* (*construct)(void*, int32, int32),
    void* (*destruct)(void*, int32, int32),
    void* (*copy)(void*, const void*, int32, int32)) {
    Log("materialRegister:" + std::to_string(size) + ":" +
        std::to_string(pluginID));
    g_constructCB = construct;
    g_destructCB = destruct;
    g_copyCB = copy;
    return g_materialRegisterResult;
}
RwBool RpMaterialRegisterPluginStream(
    uint32 pluginID,
    RwStream* (*read)(RwStream*, int32, void*, int32, int32),
    RwStream* (*write)(RwStream*, int32, const void*, int32, int32),
    int32 (*getSize)(const void*, int32, int32)) {
    Log("streamRegister:" + std::to_string(pluginID));
    g_readCB = read;
    g_writeCB = write;
    g_sizeCB = getSize;
    return g_streamRegisterResult;
}
static bool g_failFreeListCreate = false;
alignas(8) static uint8 g_freeListStorageSpace[0x38];
static RwFreeList* const g_freeListStorage =
    reinterpret_cast<RwFreeList*>(g_freeListStorageSpace);
RwFreeList* RwFreeListCreateAndPreallocateSpace(
    int32 entrySize, int32 entriesPerBlock, int32 alignment,
    int32 preallocBlocks, RwFreeList* storage) {
    Log("freeListCreate:" + std::to_string(entrySize) + ":" +
        std::to_string(entriesPerBlock) + ":" +
        std::to_string(alignment) + ":" +
        std::to_string(preallocBlocks) + ":" +
        (storage ? "storage" : "null"));
    return g_failFreeListCreate ? nullptr : g_freeListStorage;
}
RwBool RwFreeListDestroy(RwFreeList*) {
    Log("freeListDestroy");
    return 1;
}
void RtDictSchemaInit(RtDictSchema* schema) {
    Log(std::string("schemaInit:") + schema->name);
}
void RtDictSchemaDestruct(RtDictSchema*) { Log("schemaDestruct"); }
static RtDict* g_currentDict = nullptr;
RtDict* RtDictSchemaGetCurrentDict(RtDictSchema*) {
    return g_currentDict;
}
void* RtDictFindNamedEntry(RtDict* dict, const char* name) {
    auto it = dict->entries.find(name);
    return it == dict->entries.end() ? nullptr : it->second;
}
RwBool RwStreamFindChunk(RwStream* stream, uint32 type, uint32*,
                         uint32*) {
    Log("findChunk:" + std::to_string(type));
    return stream->failFind ? 0 : 1;
}
RwStream* RwStreamReadInt32(RwStream* stream, int32* data,
                            uint32 length) {
    if (++stream->readCalls == stream->failReadOnCall ||
        stream->pos + length > stream->in.size())
        return nullptr;
    std::memcpy(data, stream->in.data() + stream->pos, length);
    stream->pos += length;
    return stream;
}
RwStream* RwStreamRead(RwStream* stream, void* data, uint32 length) {
    if (++stream->readCalls == stream->failReadOnCall ||
        stream->pos + length > stream->in.size())
        return nullptr;
    std::memcpy(data, stream->in.data() + stream->pos, length);
    stream->pos += length;
    return stream;
}
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* data,
                             uint32 length) {
    if (++stream->writeCalls == stream->failWriteOnCall)
        return nullptr;
    const uint8* p = reinterpret_cast<const uint8*>(data);
    stream->out.insert(stream->out.end(), p, p + length);
    return stream;
}
RwStream* RwStreamWrite(RwStream* stream, const void* data,
                        uint32 length) {
    if (++stream->writeCalls == stream->failWriteOnCall)
        return nullptr;
    const uint8* p = static_cast<const uint8*>(data);
    stream->out.insert(stream->out.end(), p, p + length);
    return stream;
}
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type, int32 length,
                                             uint32 version,
                                             uint32 buildNum) {
    Log("chunkHeader:" + std::to_string(type) + ":" +
        std::to_string(length) + ":" + std::to_string(version) + ":" +
        std::to_string(buildNum));
    return stream->failHeader ? nullptr : stream;
}
static bool g_failMatrixCreate = false;
static int g_matrixCreateCalls = 0, g_matrixDestroyCalls = 0;
RwMatrixTag* RwMatrixCreate() {
    g_matrixCreateCalls++;
    if (g_failMatrixCreate)
        return nullptr;
    auto* m = static_cast<RwMatrixTag*>(std::malloc(sizeof(RwMatrixTag)));
    std::memset(m, 0x5A, sizeof(RwMatrixTag));
    return m;
}
RwBool RwMatrixDestroy(RwMatrixTag* m) {
    g_matrixDestroyCalls++;
    std::free(m);
    return 1;
}
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* m) {
    Log("matrixUpdate");
    return m;
}
RwMatrixTag* RwMatrixTranslate(RwMatrixTag* m, const RwV3d* v,
                               RwOpCombineType combine) {
    Log("translate:" + std::to_string(v->x) + ":" +
        std::to_string(static_cast<int32>(combine)));
    m->pos.x += v->x;
    m->pos.y += v->y;
    return m;
}
static float g_lastRotateAngle = 0;
RwMatrixTag* RwMatrixRotate(RwMatrixTag* m, const RwV3d* axis,
                            float angle, RwOpCombineType combine) {
    Log("rotate:" + std::to_string(axis->z) + ":" +
        std::to_string(static_cast<int32>(combine)));
    g_lastRotateAngle = angle;
    return m;
}
static RwMatrixTag g_lastTransform;
RwMatrixTag* RwMatrixTransform(RwMatrixTag* m,
                               const RwMatrixTag* transform,
                               RwOpCombineType combine) {
    Log("transform:" + std::to_string(static_cast<int32>(combine)));
    g_lastTransform = *transform;
    m->pos.x += transform->pos.x;
    m->pos.y += transform->pos.y;
    return m;
}
void RpUVAnimLinearKeyFrameApply(void*, void*) { Log("linearApply"); }
void RpUVAnimParamKeyFrameApply(void*, void*) { Log("paramApply"); }
void RpUVAnimLinearKeyFrameBlend(void*, void*, void*, float) {}
void RpUVAnimParamKeyFrameBlend(void*, void*, void*, float) {}
void RpUVAnimLinearKeyFrameInterpolate(void*, void*, void*, float,
                                       void*) {}
void RpUVAnimParamKeyFrameInterpolate(void*, void*, void*, float,
                                      void*) {}
void RpUVAnimLinearKeyFrameAdd(void*, void*, void*) {}
void RpUVAnimParamKeyFrameAdd(void*, void*, void*) {}
void RpUVAnimLinearKeyFrameMulRecip(void*, void*) {}
void RpUVAnimParamKeyFrameMulRecip(void*, void*) {}
void* RpUVAnimKeyFrameStreamRead(RwStream*, RtAnimAnimation*) {
    return nullptr;
}
void* RpUVAnimKeyFrameStreamWrite(const RtAnimAnimation*, RwStream*) {
    return nullptr;
}
int32 RpUVAnimKeyFrameStreamGetSize(const RtAnimAnimation*) {
    return 0;
}
static int g_keyFrameInitCalls = 0;
static RwMatrixTag g_keyFrameInitMatrix;
void RpUVAnimKeyFrameInit(const RtAnimAnimation*,
                          RpUVAnimKeyFrame* keyFrame,
                          RpUVAnimKeyFrame* prevFrame, float time,
                          const RwMatrixTag* matrix) {
    g_keyFrameInitCalls++;
    g_keyFrameInitMatrix = *matrix;
    keyFrame->prevFrame = prevFrame;
    keyFrame->time = time;
}

// ---- helpers -------------------------------------------------------
static RtAnimAnimation* MakeAnim(const char* name, int32 numNodes,
                                 const int32* map, int32 refCount = 1) {
    auto* anim = static_cast<RtAnimAnimation*>(
        std::calloc(1, sizeof(RtAnimAnimation)));
    anim->interpInfo = &_rpUVAnimLinearInterpolatorInfo;
    anim->pFrames = std::calloc(2, 0x28);
    auto* cd = static_cast<_rpUVAnimCustomData*>(
        std::calloc(1, sizeof(_rpUVAnimCustomData)));
    std::strncpy(cd->name, name, 31);
    for (int32 i = 0; i < numNodes && i < 8; i++)
        cd->nodeToUVChannelMap[i] = map[i];
    cd->refCount = refCount;
    anim->customData = cd;
    g_animNumNodes[anim] = numNodes;
    return anim;
}
static RtAnimInterpolator* MakeInterp(RtAnimAnimation* anim,
                                      int32 numNodes,
                                      int32 frameSize = 0x28) {
    auto* interp = static_cast<RtAnimInterpolator*>(
        std::calloc(1, 0x80 + numNodes * frameSize));
    At<RtAnimAnimation*>(interp, 0) = anim;
    At<int32>(interp, 0x44) = frameSize;
    At<int32>(interp, 0x4C) = numNodes;
    return interp;
}
static void Push32(RwStream& s, int32 v) {
    const uint8* p = reinterpret_cast<const uint8*>(&v);
    s.in.insert(s.in.end(), p, p + 4);
}
static void PushName(RwStream& s, const char* name) {
    char buf[32] = {};
    std::strncpy(buf, name, 31);
    s.in.insert(s.in.end(), buf, buf + 32);
}

int main() {
    g_engineTable[0x268 / 8] =
        reinterpret_cast<void*>(&FakeFreeListAlloc);
    g_engineTable[0x270 / 8] =
        reinterpret_cast<void*>(&FakeFreeListFree);

    // Globals (initial values TERAMATI from .data/relocations).
    CHECK(std::strcmp(_rpUVAnimDictSchema.name, "UVAnim") == 0);
    CHECK(_rpUVAnimDictSchema.dictChunkType == 0x2B);
    CHECK(_rpUVAnimDictSchema.entryChunkType == 0x1B);
    CHECK(_rpUVAnimDictSchema.compatibilityVersion == 0x36000);
    CHECK(_rpUVAnimDictSchema.streamReadCompatibilityCB == nullptr);
    CHECK(_rpUVAnimLinearInterpolatorInfo.typeID == 0x1C0);
    CHECK(_rpUVAnimParamInterpolatorInfo.typeID == 0x1C1);
    CHECK(_rpUVAnimLinearInterpolatorInfo.interpKeyFrameSize == 0x28);
    CHECK(_rpUVAnimLinearInterpolatorInfo.customDataSize == 0x44);
    CHECK_F(rpUVAnimPivot.x, -0.5f);
    CHECK_F(rpUVAnimInvPivot.y, 0.5f);

    // PluginAttach.
    CHECK(RpUVAnimPluginAttach() == 1);
    CHECK(RpUVAnimMaterialGlobals.engineOffset == 0x28);
    CHECK(LogCount("engineRegister:0:309") == 1);
    CHECK(LogCount("materialRegister:80:309") == 1);
    CHECK(LogCount("streamRegister:309") == 1);
    g_engineRegisterResult = -1;
    g_log.clear();
    CHECK(RpUVAnimPluginAttach() == 0);
    CHECK(LogCount("materialRegister") == 0);
    g_engineRegisterResult = 0;
    g_materialRegisterResult = -5;
    CHECK(RpUVAnimPluginAttach() == 0);
    g_materialRegisterResult = 0x28;
    g_streamRegisterResult = -1;
    CHECK(RpUVAnimPluginAttach() == 0);
    g_streamRegisterResult = 1;
    CHECK(RpUVAnimPluginAttach() == 1);

    // Open / Close.
    int32 sentinel;
    g_log.clear();
    CHECK(g_openCB(&sentinel, 0, 0) == &sentinel);
    CHECK(LogCount("freeListCreate:68:128:4:1:null") == 1);
    CHECK(LogCount("schemaInit:UVAnim") == 1);
    CHECK(LogCount("registerScheme:448") == 1);
    CHECK(LogCount("registerScheme:449") == 1);
    CHECK(rpUVAnimModule.numInstances == 1);
    RpUVAnimSetFreeListCreateParams(64, 3);
    CHECK(g_openCB(&sentinel, 0, 0) == &sentinel);
    CHECK(LogCount("freeListCreate:68:64:4:3:storage") == 1);
    CHECK(rpUVAnimModule.numInstances == 2);
    g_failFreeListCreate = true;
    CHECK(g_openCB(&sentinel, 0, 0) == nullptr);
    CHECK(rpUVAnimModule.numInstances == 3); // still incremented
    g_failFreeListCreate = false;
    RpUVAnimSetFreeListCreateParams(128, 1);
    CHECK(g_openCB(&sentinel, 0, 0) == &sentinel);
    g_log.clear();
    CHECK(g_closeCB(&sentinel, 0, 0) == &sentinel);
    CHECK(LogCount("schemaDestruct") == 1);
    CHECK(LogCount("freeListDestroy") == 1);
    CHECK(rpUVAnimModule.numInstances == 3);
    CHECK(g_closeCB(&sentinel, 0, 0) == &sentinel);
    CHECK(LogCount("freeListDestroy") == 1); // already null
    CHECK(rpUVAnimModule.numInstances == 2);
    // Reopen so the free list exists for the rest.
    CHECK(g_openCB(&sentinel, 0, 0) == &sentinel);

    // Constructor / Destructor / Copy.
    RpMaterial material;
    std::memset(&material, 0xFF, sizeof(material));
    CHECK(g_constructCB(&material, 0, 0) == &material);
    CHECK(material.ext.uv[0] == nullptr &&
          material.ext.interp[7] == nullptr);
    CHECK(RpMaterialUVAnimExists(&material) == 0);
    int32 map01[2] = {0, 1};
    RtAnimAnimation* animA = MakeAnim("animA", 2, map01, 2);
    material.ext.uv[0] = RwMatrixCreate();
    material.ext.uv[1] = RwMatrixCreate();
    material.ext.interp[0] = MakeInterp(animA, 2);
    material.ext.interp[3] = MakeInterp(animA, 2);
    RpMaterial copy;
    std::memset(&copy, 0, sizeof(copy));
    CHECK(g_copyCB(&copy, &material, 0, 0) == &copy);
    CHECK(copy.ext.uv[0] == material.ext.uv[0]);
    CHECK(static_cast<_rpUVAnimCustomData*>(animA->customData)
              ->refCount == 4); // +1 per present interp
    CHECK(RpMaterialUVAnimExists(&copy) == 1);
    g_log.clear();
    int destroysBefore = g_matrixDestroyCalls;
    CHECK(g_destructCB(&material, 0, 0) == &material);
    CHECK(g_matrixDestroyCalls == destroysBefore + 2);
    CHECK(material.ext.uv[0] == nullptr &&
          material.ext.uv[1] == nullptr);
    CHECK(LogCount("interpDestroy") == 2);
    CHECK(static_cast<_rpUVAnimCustomData*>(animA->customData)
              ->refCount == 2);
    // Copy's interps point at freed memory now; drop them.
    copy.ext.interp[0] = copy.ext.interp[3] = nullptr;
    copy.ext.uv[0] = copy.ext.uv[1] = nullptr;

    // AddRef / Destroy / GetName.
    CHECK(RpUVAnimAddRef(animA) == animA);
    CHECK(std::strcmp(RpUVAnimGetName(animA), "animA") == 0);
    CHECK(RpUVAnimDestroy(animA) == 1);
    CHECK(RpUVAnimDestroy(animA) == 1);
    g_log.clear();
    void* customA = animA->customData;
    CHECK(RpUVAnimDestroy(animA) == 1); // refCount 1 -> 0
    CHECK(g_lastFreedEntry == customA);
    CHECK(LogCount("animDestroy") == 1);

    // CustomData stream read/write/getSize.
    {
        RwStream s;
        PushName(s, "streamed");
        for (int32 i = 0; i < 8; i++)
            Push32(s, i % 2);
        _rpUVAnimCustomData* cd = _rpUVAnimCustomDataStreamRead(&s);
        CHECK(cd != nullptr);
        CHECK(std::strcmp(cd->name, "streamed") == 0);
        CHECK(cd->nodeToUVChannelMap[7] == 1);
        CHECK(cd->refCount == 1);
        CHECK(g_lastAllocList == g_freeListStorage);
        CHECK(_rpUVAnimCustomDataStreamGetSize(cd) == 0x40);
        RwStream out;
        CHECK(_rpUVAnimCustomDataStreamWrite(cd, &out) == cd);
        CHECK(out.out.size() == 0x40);
        CHECK(std::memcmp(out.out.data(), s.in.data(), 0x40) == 0);
        RwStream failFirst;
        failFirst.failWriteOnCall = 1;
        CHECK(_rpUVAnimCustomDataStreamWrite(cd, &failFirst) == cd);
        RwStream failSecond;
        failSecond.failWriteOnCall = 2;
        CHECK(_rpUVAnimCustomDataStreamWrite(cd, &failSecond) ==
              nullptr);
        std::free(cd);
        RwStream shortStream;
        PushName(shortStream, "x");
        CHECK(_rpUVAnimCustomDataStreamRead(&shortStream) ==
              nullptr);
        g_failFreeListAlloc = true;
        RwStream s2;
        PushName(s2, "y");
        CHECK(_rpUVAnimCustomDataStreamRead(&s2) == nullptr);
        g_failFreeListAlloc = false;
    }

    // RpUVAnimCreate.
    {
        uint32 nodeMap[3] = {0, 1, 1};
        RtAnimAnimation* anim = RpUVAnimCreate(
            "created", 3, 5, 2.5f, nodeMap, rpUVANIMLINEARKEYFRAMES);
        CHECK(anim != nullptr);
        CHECK(anim->numFrames == 5);
        CHECK_F(anim->duration, 2.5f);
        auto* cd = static_cast<_rpUVAnimCustomData*>(anim->customData);
        CHECK(std::strcmp(cd->name, "created") == 0);
        CHECK(cd->nodeToUVChannelMap[2] == 1);
        CHECK(cd->nodeToUVChannelMap[3] ==
              static_cast<int32>(0xABABABAB)); // untouched garbage
        CHECK(cd->refCount == 1);
        g_animNumNodes[anim] = 3;
        CHECK(RpUVAnimDestroy(anim) == 1);
        anim = RpUVAnimCreate("param", 1, 2, 1.0f, nodeMap,
                              rpUVANIMPARAMKEYFRAMES);
        CHECK(anim != nullptr);
        CHECK(At<RtAnimInterpolatorInfo*>(anim, 0)->typeID == 0x1C1);
        CHECK(RpUVAnimDestroy(anim) == 1);
        CHECK(RpUVAnimCreate("bad", 1, 2, 1.0f, nodeMap,
                             static_cast<RpUVAnimKeyFrameType>(7)) ==
              nullptr);
        char longName[64];
        std::memset(longName, 'n', 63);
        longName[63] = '\0';
        anim = RpUVAnimCreate(longName, 1, 2, 1.0f, nodeMap,
                              rpUVANIMLINEARKEYFRAMES);
        CHECK(anim != nullptr);
        CHECK(std::strlen(RpUVAnimGetName(anim)) == 31);
        CHECK(RpUVAnimDestroy(anim) == 1);
        g_failAnimCreate = true;
        CHECK(RpUVAnimCreate("x", 1, 2, 1.0f, nodeMap,
                             rpUVANIMLINEARKEYFRAMES) == nullptr);
        g_failAnimCreate = false;
        g_failFreeListAlloc = true;
        CHECK(RpUVAnimCreate("x", 1, 2, 1.0f, nodeMap,
                             rpUVANIMLINEARKEYFRAMES) == nullptr);
        g_failFreeListAlloc = false;
    }

    // RpMaterialSetUVAnim + accessors + time setters.
    {
        RpMaterial mat;
        std::memset(&mat, 0, sizeof(mat));
        RtAnimAnimation* anim = MakeAnim("setanim", 2, map01);
        g_log.clear();
        CHECK(RpMaterialSetUVAnim(&mat, anim, 2) == &mat);
        CHECK(mat.ext.interp[2] != nullptr);
        CHECK(At<RtAnimAnimation*>(mat.ext.interp[2], 0) == anim);
        CHECK(mat.ext.uv[0] != nullptr && mat.ext.uv[1] != nullptr);
        CHECK(static_cast<_rpUVAnimCustomData*>(anim->customData)
                  ->refCount == 2);
        // hack toggles around SetCurrentAnim
        int hackOn = -1, setAnim = -1, hackOff = -1;
        for (size_t i = 0; i < g_log.size(); i++) {
            if (g_log[i] == "hack:1") hackOn = (int)i;
            if (g_log[i] == "setCurrentAnim") setAnim = (int)i;
            if (g_log[i] == "hack:0") hackOff = (int)i;
        }
        CHECK(hackOn >= 0 && hackOn < setAnim && setAnim < hackOff);
        CHECK(RpMaterialUVAnimGetInterpolator(&mat, 2) ==
              mat.ext.interp[2]);
        RtAnimInterpolator* saved = mat.ext.interp[2];
        CHECK(RpMaterialUVAnimSetInterpolator(&mat, nullptr, 2) ==
              &mat);
        CHECK(RpMaterialUVAnimGetInterpolator(&mat, 2) == nullptr);
        CHECK(RpMaterialUVAnimExists(&mat) == 0);
        RpMaterialUVAnimSetInterpolator(&mat, saved, 2);
        g_log.clear();
        CHECK(RpMaterialUVAnimSetCurrentTime(&mat, 0.5f) == &mat);
        CHECK(RpMaterialUVAnimAddAnimTime(&mat, 0.25f) == &mat);
        CHECK(RpMaterialUVAnimSubAnimTime(&mat, 0.125f) == &mat);
        CHECK(LogCount("setTime:") == 1);
        CHECK(LogCount("addTime:") == 1);
        CHECK(LogCount("subTime:") == 1);
        // Channel-1-only anim: uv[0] destroyed, uv[1] kept.
        int32 map1[1] = {1};
        RtAnimAnimation* anim1 = MakeAnim("only1", 1, map1);
        RwMatrixTag* uv1 = mat.ext.uv[1];
        CHECK(RpMaterialSetUVAnim(&mat, anim1, 0) == &mat);
        // interp[2] still needs channel 0, so uv[0] survives.
        CHECK(mat.ext.uv[0] != nullptr);
        CHECK(mat.ext.uv[1] == uv1);
        // Interp create failure.
        g_failInterpCreate = true;
        CHECK(RpMaterialSetUVAnim(&mat, anim1, 5) == nullptr);
        CHECK(mat.ext.interp[5] == nullptr);
        g_failInterpCreate = false;
        // Matrix create failure: interp destroyed, slot retained.
        RpMaterial mat2;
        std::memset(&mat2, 0, sizeof(mat2));
        g_failMatrixCreate = true;
        g_log.clear();
        CHECK(RpMaterialSetUVAnim(&mat2, anim, 0) == nullptr);
        CHECK(mat2.ext.interp[0] != nullptr); // dangling, as original
        CHECK(LogCount("interpDestroy") == 1);
        CHECK(static_cast<_rpUVAnimCustomData*>(anim->customData)
                  ->refCount == 2); // no addref on failure
        g_failMatrixCreate = false;
        mat2.ext.interp[0] = nullptr;
        g_destructCB(&mat, 0, 0);
        CHECK(RpUVAnimDestroy(anim) == 1);
        CHECK(RpUVAnimDestroy(anim1) == 1);
    }

    // ApplyUpdate: linear, param, generic, skips.
    {
        RpMaterial mat;
        std::memset(&mat, 0, sizeof(mat));
        int32 map[3] = {0, 1, 7}; // node 2 channel out of range
        RtAnimAnimation* anim = MakeAnim("apply", 3, map);
        RtAnimInterpolator* interp = MakeInterp(anim, 3);
        At<void*>(interp, 0x60) =
            reinterpret_cast<void*>(&RpUVAnimLinearKeyFrameApply);
        float* frame0 = reinterpret_cast<float*>(
            reinterpret_cast<char*>(interp) + 0x80 + 0x10);
        frame0[0] = 2; frame0[1] = 3; frame0[2] = 4;
        frame0[3] = 5; frame0[4] = 6; frame0[5] = 7;
        float* frame1 = reinterpret_cast<float*>(
            reinterpret_cast<char*>(interp) + 0x80 + 0x28 + 0x10);
        frame1[0] = 1; frame1[1] = 0; frame1[2] = 0;
        frame1[3] = 1; frame1[4] = 10; frame1[5] = 20;
        mat.ext.interp[0] = interp;
        // Manual install must AddRef like RpMaterialSetUVAnim
        // does, else the destructor drops refCount 1 -> 0 and
        // frees the anim, and the Destroy below is a UAF
        // (batch27 asan-rest.md §1).
        RpUVAnimAddRef(anim);
        mat.ext.uv[0] = RwMatrixCreate();
        mat.ext.uv[0]->flags = 0x10;
        mat.ext.uv[0]->pos = {100, 100, 100};
        mat.ext.uv[1] = RwMatrixCreate();
        g_log.clear();
        CHECK(RpMaterialUVAnimApplyUpdate(&mat) == &mat);
        CHECK(LogCount("transform:1") == 2); // node 2 skipped
        CHECK(LogCount("matrixUpdate") == 2);
        CHECK(mat.ext.uv[0]->flags == (0x10 | 0x20003));
        CHECK_F(mat.ext.uv[0]->pos.x, 6);  // identity + transform
        CHECK_F(mat.ext.uv[0]->pos.y, 7);
        CHECK_F(mat.ext.uv[1]->pos.x, 10);
        CHECK_F(mat.ext.uv[1]->pos.y, 20);
        CHECK(g_matFxMaterial == &mat);
        CHECK(g_matFxBase == mat.ext.uv[0]);
        CHECK(g_matFxDual == mat.ext.uv[1]);
        // Param path.
        At<void*>(interp, 0x60) =
            reinterpret_cast<void*>(&RpUVAnimParamKeyFrameApply);
        At<int32>(interp, 0x4C) = 1;
        float* data = reinterpret_cast<float*>(
            reinterpret_cast<char*>(interp) + 0x80 + 0x0C);
        data[0] = 3.1415927410125732f; // theta
        data[1] = 2;  // s0
        data[2] = 3;  // s1
        data[3] = 4;  // skew
        data[4] = 5;  // x
        data[5] = 6;  // y
        g_log.clear();
        RpMaterialUVAnimApplyUpdate(&mat);
        CHECK_F(g_lastRotateAngle, 180.0f);
        CHECK(LogCount("translate:-0.500000:2") == 1);
        CHECK(LogCount("translate:0.500000:2") == 1);
        CHECK(LogCount("rotate:1.000000:2") == 1);
        CHECK_F(g_lastTransform.right.x, 2);
        CHECK_F(g_lastTransform.right.y, 4);
        CHECK_F(g_lastTransform.up.y, 3);
        CHECK_F(g_lastTransform.pos.x, 5 - 0.5f + 0.5f);
        CHECK_F(g_lastTransform.pos.y, 6 - 0.5f + 0.5f);
        // Generic apply CB.
        static int genericCalls = 0;
        At<void*>(interp, 0x60) = reinterpret_cast<void*>(
            +[](void* m, void*) {
                genericCalls++;
                static_cast<RwMatrixTag*>(m)->pos = {1, 2, 0};
            });
        g_log.clear();
        RpMaterialUVAnimApplyUpdate(&mat);
        CHECK(genericCalls == 1);
        CHECK(LogCount("matrixUpdate") == 0);
        // numNodes < 1 and null uv skips.
        At<int32>(interp, 0x4C) = 0;
        g_log.clear();
        RpMaterialUVAnimApplyUpdate(&mat);
        CHECK(LogCount("transform") == 0);
        At<int32>(interp, 0x4C) = 1;
        RwMatrixDestroy(mat.ext.uv[0]);
        mat.ext.uv[0] = nullptr;
        g_log.clear();
        RpMaterialUVAnimApplyUpdate(&mat);
        CHECK(LogCount("transform") == 0);
        CHECK(g_matFxBase == nullptr);
        g_destructCB(&mat, 0, 0);
        CHECK(RpUVAnimDestroy(anim) == 1);
    }

    // Stream write / size / read via captured callbacks.
    {
        RpMaterial mat;
        std::memset(&mat, 0, sizeof(mat));
        CHECK(g_sizeCB(&mat, 0, 0) == 0);
        RwStream out;
        g_log.clear();
        CHECK(g_writeCB(&out, 0, &mat, 0, 0) == &out);
        CHECK(LogCount("chunkHeader:1:4:221187:65535") == 1);
        CHECK(out.out.size() == 4);
        int32 map0[1] = {0};
        RtAnimAnimation* anim = MakeAnim("written", 1, map0);
        mat.ext.interp[1] = MakeInterp(anim, 1);
        mat.ext.interp[4] = MakeInterp(anim, 1);
        // Same manual-install accounting as ApplyUpdate above:
        // one AddRef per interp, else the destructor frees the
        // anim on the first interp and UAFs on the second.
        RpUVAnimAddRef(anim);
        RpUVAnimAddRef(anim);
        CHECK(g_sizeCB(&mat, 0, 0) == 0x10 + 0x40);
        RwStream out2;
        g_log.clear();
        CHECK(g_writeCB(&out2, 0, &mat, 0, 0) == &out2);
        CHECK(LogCount("chunkHeader:1:68:221187:65535") == 1);
        CHECK(out2.out.size() == 4 + 0x40);
        int32 mask;
        std::memcpy(&mask, out2.out.data(), 4);
        CHECK(mask == ((1 << 1) | (1 << 4)));
        CHECK(std::memcmp(out2.out.data() + 4, "written", 8) == 0);
        RwStream failHeader;
        failHeader.failHeader = true;
        CHECK(g_writeCB(&failHeader, 0, &mat, 0, 0) == nullptr);
        RwStream failMask;
        failMask.failWriteOnCall = 1;
        CHECK(g_writeCB(&failMask, 0, &mat, 0, 0) == nullptr);
        RwStream failName; // name write failure ignored
        failName.failWriteOnCall = 2;
        CHECK(g_writeCB(&failName, 0, &mat, 0, 0) == &failName);
        g_destructCB(&mat, 0, 0);
        CHECK(RpUVAnimDestroy(anim) == 1);

        // Read with dict hit.
        RtDict dict;
        int32 map00[2] = {0, 0};
        RtAnimAnimation* dictAnim = MakeAnim("dictanim", 2, map00);
        dict.entries["dictanim"] = dictAnim;
        g_currentDict = &dict;
        RpMaterial matR;
        std::memset(&matR, 0, sizeof(matR));
        matR.ext.uv[1] = RwMatrixCreate(); // unneeded: destroyed
        RwStream in;
        Push32(in, 1 << 3);
        PushName(in, "dictanim");
        g_log.clear();
        CHECK(g_readCB(&in, 0, &matR, 0, 0) == &in);
        CHECK(matR.ext.interp[3] != nullptr);
        CHECK(At<RtAnimAnimation*>(matR.ext.interp[3], 0) == dictAnim);
        CHECK(matR.ext.uv[0] != nullptr);
        CHECK(matR.ext.uv[1] == nullptr);
        CHECK(static_cast<_rpUVAnimCustomData*>(dictAnim->customData)
                  ->refCount == 2);
        g_destructCB(&matR, 0, 0);
        CHECK(RpUVAnimDestroy(dictAnim) == 1);

        // Read with dict miss -> dummy anim.
        RpMaterial matD;
        std::memset(&matD, 0, sizeof(matD));
        RwStream inD;
        Push32(inD, 1);
        PushName(inD, "missing");
        g_keyFrameInitCalls = 0;
        g_log.clear();
        CHECK(g_readCB(&inD, 0, &matD, 0, 0) == &inD);
        CHECK(LogCount("animCreate:448:2:0") == 1);
        CHECK(g_keyFrameInitCalls == 2);
        CHECK(g_keyFrameInitMatrix.flags == 0xFFFFFFFF);
        CHECK_F(g_keyFrameInitMatrix.right.x, 1);
        RtAnimAnimation* dummy =
            At<RtAnimAnimation*>(matD.ext.interp[0], 0);
        CHECK(std::strcmp(RpUVAnimGetName(dummy), "missing") == 0);
        auto* dummyCD =
            static_cast<_rpUVAnimCustomData*>(dummy->customData);
        CHECK(dummyCD->nodeToUVChannelMap[0] == 0);
        CHECK(dummyCD->nodeToUVChannelMap[1] ==
              static_cast<int32>(0xABABABAB)); // untouched
        auto* frames = static_cast<RpUVAnimKeyFrame*>(dummy->pFrames);
        CHECK(frames[0].prevFrame == nullptr);
        CHECK_F(frames[0].time, 0);
        CHECK(frames[1].prevFrame == &frames[0]);
        CHECK_F(frames[1].time, 1);
        CHECK(matD.ext.uv[0] != nullptr && matD.ext.uv[1] == nullptr);
        g_destructCB(&matD, 0, 0);

        // Read failures.
        g_currentDict = nullptr;
        RpMaterial matF;
        std::memset(&matF, 0, sizeof(matF));
        RwStream failFind;
        failFind.failFind = true;
        CHECK(g_readCB(&failFind, 0, &matF, 0, 0) == nullptr);
        RwStream empty;
        CHECK(g_readCB(&empty, 0, &matF, 0, 0) == nullptr);
        RwStream shortName;
        Push32(shortName, 1);
        CHECK(g_readCB(&shortName, 0, &matF, 0, 0) == nullptr);
        RwStream inOk;
        Push32(inOk, 1);
        PushName(inOk, "whatever");
        g_failInterpCreate = true;
        g_log.clear();
        CHECK(g_readCB(&inOk, 0, &matF, 0, 0) == nullptr);
        CHECK(LogCount("hack:0") == 1);
        g_failInterpCreate = false;
        RwStream inOk2;
        Push32(inOk2, 1);
        PushName(inOk2, "whatever2");
        g_failSetCurrentAnim = true;
        CHECK(g_readCB(&inOk2, 0, &matF, 0, 0) == nullptr);
        CHECK(matF.ext.interp[0] != nullptr); // slot retained
        g_failSetCurrentAnim = false;
        std::free(matF.ext.interp[0]);
        matF.ext.interp[0] = nullptr;
        // No channels: consistent matrices only.
        RwStream inNone;
        Push32(inNone, 0);
        CHECK(g_readCB(&inNone, 0, &matF, 0, 0) == &inNone);
    }

    std::printf(failures ? "FAILURES: %d\n" : "all ok\n", failures);
    return failures ? 1 : 0;
}
