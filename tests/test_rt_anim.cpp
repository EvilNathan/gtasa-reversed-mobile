// Host tests for RtAnim (rtanim.cpp). No device, no game
// process. Every external this TU calls is still unmapped /
// wrapper-known in the ledger, so all fakes below are strong
// recording fakes with the original mangled names; there is no
// already-reversed external to weak-stub. memcpy is libc.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Animation/RtAnim.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK((a) > (b) - 0.001f && (a) < (b) + 0.001f)

// ---- offset accessors (layout in RtAnim.h) -----------------------
template <typename T>
static T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static float& CurTime(RtAnimInterpolator* i) {
    return At<float>(i, 0x08);
}
static void*& NextFrame(RtAnimInterpolator* i) {
    return At<void*>(i, 0x10);
}
static int32& NumNodes(RtAnimInterpolator* i) {
    return At<int32>(i, 0x4C);
}
static char* FrameAt(RtAnimInterpolator* i, int32 index) {
    return reinterpret_cast<char*>(i) + 0x80 +
           At<int32>(i, 0x44) * index;
}
static int32& FrameValue(void* frame) {
    return At<int32>(frame, 0x10);
}

// ---- engine alloc/free fake ---------------------------------------
static int64 g_lastAllocSize = -1;
static int g_allocCount = 0, g_freeCount = 0;
static void* FakeAlloc(int64 size) {
    g_lastAllocSize = size;
    g_allocCount++;
    return std::malloc(static_cast<size_t>(size));
}
static RwBool FakeFree(void* ptr) {
    g_freeCount++;
    std::free(ptr);
    return 7; // distinct: InterpolatorDestroy must pass it through
}
static void* g_engineTable[0x258 / 8] = {};
extern "C" void* RwEngineInstance;
void* RwEngineInstance = g_engineTable;

// ---- RenderWare external fakes (strong, not yet reversed) ---------
enum RwStreamType : int32;
enum RwStreamAccessType : int32;
struct RwStream {
    std::vector<int32> words;
    size_t pos = 0;
};
static std::vector<std::string> g_log;
static void Log(const std::string& s) { g_log.push_back(s); }
static int LogCount(const std::string& prefix) {
    int n = 0;
    for (auto& e : g_log)
        if (e.rfind(prefix, 0) == 0)
            n++;
    return n;
}

static void* (*g_pluginOpen)(void*, int32, int32) = nullptr;
static void* (*g_pluginClose)(void*, int32, int32) = nullptr;
static int32 g_registerResult = 5;
int32 RwEngineRegisterPlugin(int32 size, uint32 pluginID,
                             void* (*open)(void*, int32, int32),
                             void* (*close)(void*, int32, int32)) {
    Log("register:" + std::to_string(size) + ":" +
        std::to_string(pluginID));
    g_pluginOpen = open;
    g_pluginClose = close;
    return g_registerResult;
}
static bool g_failFreeList = false;
RwFreeList* RwFreeListCreateAndPreallocateSpace(int32 entrySize,
                                                int32 entriesPerBlock,
                                                int32 alignment,
                                                int32 preallocBlocks,
                                                RwFreeList* storage) {
    Log("freeListCreate:" + std::to_string(entrySize) + ":" +
        std::to_string(entriesPerBlock) + ":" +
        std::to_string(alignment) + ":" +
        std::to_string(preallocBlocks));
    return g_failFreeList ? nullptr : storage;
}
RwBool RwFreeListDestroy(RwFreeList*) {
    Log("freeListDestroy");
    return 1;
}
static bool g_failOpen = false, g_findChunk = true;
static std::vector<int32> g_openWords;
RwStream* RwStreamOpen(RwStreamType type, RwStreamAccessType access,
                       const void* data) {
    Log("open:" + std::to_string(static_cast<int32>(type)) + ":" +
        std::to_string(static_cast<int32>(access)) + ":" +
        static_cast<const char*>(data));
    if (g_failOpen)
        return nullptr;
    auto* stream = new RwStream();
    stream->words = g_openWords;
    return stream;
}
RwBool RwStreamClose(RwStream* stream, void*) {
    Log("close");
    delete stream;
    return 1;
}
RwBool RwStreamFindChunk(RwStream*, uint32 type, uint32*, uint32*) {
    Log("findChunk:" + std::to_string(type));
    return g_findChunk ? 1 : 0;
}
RwStream* RwStreamReadInt32(RwStream* stream, int32* data, uint32) {
    if (stream->pos >= stream->words.size())
        return nullptr;
    *data = stream->words[stream->pos++];
    return stream;
}
RwStream* RwStreamReadReal(RwStream* stream, float* data, uint32) {
    int32 bits;
    if (!RwStreamReadInt32(stream, &bits, 4))
        return nullptr;
    std::memcpy(data, &bits, 4);
    return stream;
}
static bool g_failWrite = false;
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* data,
                             uint32) {
    if (g_failWrite)
        return nullptr;
    stream->words.push_back(*data);
    return stream;
}
RwStream* RwStreamWriteReal(RwStream* stream, const float* data,
                            uint32) {
    int32 bits;
    std::memcpy(&bits, data, 4);
    return RwStreamWriteInt32(stream, &bits, 4);
}
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type, int32 length,
                                             uint32 version,
                                             uint32 buildNum) {
    Log("header:" + std::to_string(type) + ":" +
        std::to_string(length) + ":" + std::to_string(version) + ":" +
        std::to_string(buildNum));
    return stream;
}

// ---- keyframe callback fakes --------------------------------------
static std::vector<void*> g_interpOut, g_blendOut, g_addOut,
    g_mulRecipIn;
static std::vector<float> g_interpTimes;
static void ApplyCB(void*, void*) { Log("apply"); }
static void BlendCB(void* out, void* a, void* b, float alpha) {
    g_blendOut.push_back(out);
    FrameValue(out) = FrameValue(a) + FrameValue(b) +
                      static_cast<int32>(alpha);
}
static void InterpolateCB(void* out, void* prev, void* next,
                          float time, void*) {
    g_interpOut.push_back(out);
    g_interpTimes.push_back(time);
    At<void*>(out, 0) = prev;
    At<void*>(out, 8) = next;
}
static void AddCB(void* out, void* a, void* b) {
    g_addOut.push_back(out);
    FrameValue(out) = FrameValue(a) + FrameValue(b);
}
static void MulRecipCB(void* frame, void*) {
    g_mulRecipIn.push_back(frame);
}
static void* StreamReadCB(RwStream*, RtAnimAnimation* animation) {
    Log("streamReadCB:" + std::to_string(animation->numFrames));
    return nullptr; // result must be ignored by StreamRead
}
static void* StreamWriteCB(const RtAnimAnimation*, RwStream*) {
    Log("streamWriteCB");
    return nullptr;
}
static int32 StreamGetSizeCB(const RtAnimAnimation*) { return 0x40; }

static RtAnimInterpolatorInfo MakeInfo(int32 typeID,
                                       int32 customDataSize = 8) {
    RtAnimInterpolatorInfo info{};
    info.typeID = typeID;
    info.interpKeyFrameSize = 0x20;
    info.animKeyFrameSize = 0x18;
    info.keyFrameApplyCB = ApplyCB;
    info.keyFrameBlendCB = BlendCB;
    info.keyFrameInterpolateCB = InterpolateCB;
    info.keyFrameAddCB = AddCB;
    info.keyFrameMulRecipCB = MulRecipCB;
    info.keyFrameStreamReadCB = StreamReadCB;
    info.keyFrameStreamWriteCB = StreamWriteCB;
    info.keyFrameStreamGetSizeCB = StreamGetSizeCB;
    info.customDataSize = customDataSize;
    return info;
}
static void ResetRegistry() {
    RtAnimInterpolatorInfoBlockNumEntries = 0;
    RunUVAnim = 0;
    g_log.clear();
    g_interpOut.clear();
    g_interpTimes.clear();
    g_blendOut.clear();
    g_addOut.clear();
    g_mulRecipIn.clear();
}
static char* AnimFrame(RtAnimAnimation* a, int32 i) {
    return static_cast<char*>(a->pFrames) + 0x18 * i;
}
static void SetAnimFrame(RtAnimAnimation* a, int32 i, void* prev,
                         float time) {
    At<void*>(AnimFrame(a, i), 0) = prev;
    At<float>(AnimFrame(a, i), 8) = time;
}

static int g_animCBCount = 0, g_loopCBCount = 0;
static RtAnimInterpolator* AnimCBFn(RtAnimInterpolator*, void* data) {
    g_animCBCount++;
    CHECK(data == reinterpret_cast<void*>(0x1234));
    return nullptr; // unregister
}
static RtAnimInterpolator* LoopCBFn(RtAnimInterpolator*, void*) {
    g_loopCBCount++;
    return reinterpret_cast<RtAnimInterpolator*>(1); // stay
}

int main() {
    g_engineTable[0x248 / 8] = reinterpret_cast<void*>(FakeAlloc);
    g_engineTable[0x250 / 8] = reinterpret_cast<void*>(FakeFree);

    // Registry: register / dup / get / full.
    ResetRegistry();
    auto info = MakeInfo(0x1111);
    CHECK(RtAnimRegisterInterpolationScheme(&info) == 1);
    CHECK(RtAnimRegisterInterpolationScheme(&info) == 0); // dup
    CHECK(RtAnimGetInterpolatorInfo(0x1111) ==
          &RtAnimInterpolatorInfoBlock[0]);
    CHECK(RtAnimGetInterpolatorInfo(0x2222) == nullptr);
    for (int32 i = 1; i < 16; i++) {
        auto extra = MakeInfo(0x1000 + i);
        CHECK(RtAnimRegisterInterpolationScheme(&extra) == 1);
    }
    auto overflow = MakeInfo(0x9999);
    CHECK(RtAnimRegisterInterpolationScheme(&overflow) == 0);
    CHECK(RtAnimInterpolatorInfoBlockNumEntries == 16);

    // AnimationCreate / Destroy.
    ResetRegistry();
    CHECK(RtAnimAnimationCreate(0x1111, 4, 0, 1.0f) == nullptr);
    RtAnimRegisterInterpolationScheme(&info);
    RtAnimAnimation* anim =
        RtAnimAnimationCreate(0x1111, 4, 3, 2.0f);
    CHECK(anim != nullptr);
    CHECK(g_lastAllocSize == 0x28 + 0x18 * 4 + 8);
    CHECK(anim->numFrames == 4 && anim->flags == 3);
    CHECK_F(anim->duration, 2.0f);
    CHECK(anim->pFrames ==
          reinterpret_cast<char*>(anim) + 0x28);
    CHECK(anim->customData ==
          static_cast<char*>(anim->pFrames) + 0x18 * 4);
    int frees = g_freeCount;
    CHECK(RtAnimAnimationDestroy(anim) == 1);
    CHECK(g_freeCount == frees + 1);
    auto noCustom = MakeInfo(0x2222, 0);
    RtAnimRegisterInterpolationScheme(&noCustom);
    anim = RtAnimAnimationCreate(0x2222, 2, 0, 1.0f);
    CHECK(anim->customData == nullptr);
    RtAnimAnimationDestroy(anim);

    // Stream write/read round trip + failures.
    anim = RtAnimAnimationCreate(0x1111, 6, 5, 2.0f);
    CHECK(RtAnimAnimationStreamGetSize(anim) == 0x54);
    RwStream stream;
    CHECK(RtAnimAnimationStreamWrite(anim, &stream) == 1);
    CHECK(LogCount("header:27:84:") == 1);
    CHECK(stream.words.size() == 5);
    CHECK(stream.words[0] == 0x100 && stream.words[1] == 0x1111 &&
          stream.words[2] == 6 && stream.words[3] == 5);
    RtAnimAnimation* read = RtAnimAnimationStreamRead(&stream);
    CHECK(read != nullptr && read->numFrames == 6 &&
          read->flags == 5);
    CHECK_F(read->duration, 2.0f);
    CHECK(LogCount("streamReadCB:6") == 1);
    RtAnimAnimationDestroy(read);
    RwStream badVersion{{0x99}, 0};
    CHECK(RtAnimAnimationStreamRead(&badVersion) == nullptr);
    RwStream badType{{0x100, 0x7777}, 0};
    CHECK(RtAnimAnimationStreamRead(&badType) == nullptr);
    RwStream truncated{{0x100, 0x1111, 6}, 0};
    CHECK(RtAnimAnimationStreamRead(&truncated) == nullptr);
    g_failWrite = true;
    RwStream failStream;
    CHECK(RtAnimAnimationStreamWrite(anim, &failStream) == 0);
    g_failWrite = false;

    // File read/write wrappers.
    g_openWords = stream.words;
    read = RtAnimAnimationRead("test.anm");
    CHECK(read != nullptr && read->numFrames == 6);
    CHECK(LogCount("open:2:1:test.anm") == 1);
    CHECK(LogCount("findChunk:27") == 1);
    RtAnimAnimationDestroy(read);
    g_findChunk = false;
    CHECK(RtAnimAnimationRead("test.anm") == nullptr);
    g_findChunk = true;
    CHECK(RtAnimAnimationWrite(anim, "out.anm") == 1);
    CHECK(LogCount("open:2:2:out.anm") == 1);
    g_failOpen = true;
    CHECK(RtAnimAnimationRead("x") == nullptr);
    CHECK(RtAnimAnimationWrite(anim, "x") == 0);
    g_failOpen = false;
    RtAnimAnimationDestroy(anim);

    // GetNumNodes.
    anim = RtAnimAnimationCreate(0x1111, 6, 0, 2.0f);
    SetAnimFrame(anim, 0, AnimFrame(anim, 0), 0.0f);
    CHECK(RtAnimAnimationGetNumNodes(anim) == 0);
    SetAnimFrame(anim, 0, AnimFrame(anim, 2), 0.0f);
    SetAnimFrame(anim, 1, AnimFrame(anim, 1), 0.0f);
    SetAnimFrame(anim, 2, AnimFrame(anim, 0), 1.0f);
    CHECK(RtAnimAnimationGetNumNodes(anim) == 2);

    // InterpolatorCreate fields / Destroy passthrough.
    RtAnimInterpolator* interp = RtAnimInterpolatorCreate(2, 0x20);
    CHECK(g_lastAllocSize == 2 * 0x20 + 0x80);
    CHECK(At<void*>(interp, 0x00) == nullptr);
    CHECK_F(CurTime(interp), 0.0f);
    CHECK_F(At<float>(interp, 0x28), -1.0f);
    CHECK(At<int32>(interp, 0x40) == 0x20 &&
          At<int32>(interp, 0x44) == 0x20 &&
          At<int32>(interp, 0x48) == -1 && NumNodes(interp) == 2);
    CHECK(At<int32>(interp, 0x50) == 0 &&
          At<void*>(interp, 0x58) == interp);

    // SetCurrentAnim, non-UV then UV.
    SetAnimFrame(anim, 0, AnimFrame(anim, 0), 0.0f);
    SetAnimFrame(anim, 1, AnimFrame(anim, 1), 0.0f);
    SetAnimFrame(anim, 2, AnimFrame(anim, 0), 1.0f);
    SetAnimFrame(anim, 3, AnimFrame(anim, 1), 1.0f);
    SetAnimFrame(anim, 4, AnimFrame(anim, 2), 2.0f);
    SetAnimFrame(anim, 5, AnimFrame(anim, 3), 2.0f);
    g_interpOut.clear();
    CHECK(RtAnimInterpolatorSetCurrentAnim(interp, anim) == 1);
    CHECK(g_interpOut.size() == 2);
    CHECK(At<void*>(FrameAt(interp, 0), 0) == AnimFrame(anim, 0));
    CHECK(At<void*>(FrameAt(interp, 0), 8) == AnimFrame(anim, 2));
    CHECK(NextFrame(interp) == AnimFrame(anim, 4));
    CHECK(At<int32>(interp, 0x44) == 0x20 &&
          At<int32>(interp, 0x48) == 0x18);
    Set360UVAnimHack(true);
    CHECK(RunUVAnim == 1);
    RtAnimInterpolatorSetCurrentAnim(interp, anim);
    CHECK(At<void*>(FrameAt(interp, 1), 0) == AnimFrame(anim, 1));
    CHECK(At<void*>(FrameAt(interp, 1), 8) == AnimFrame(anim, 3));

    // AddAnimTime UV advance + interpolate; SubAnimTime rewind.
    g_interpOut.clear();
    CHECK(RtAnimInterpolatorAddAnimTime(interp, 1.2f) == 1);
    CHECK_F(CurTime(interp), 1.2f);
    CHECK(At<void*>(FrameAt(interp, 0), 0) == AnimFrame(anim, 2));
    CHECK(At<void*>(FrameAt(interp, 0), 8) == AnimFrame(anim, 4));
    CHECK(At<void*>(FrameAt(interp, 1), 0) == AnimFrame(anim, 3));
    CHECK(NextFrame(interp) == AnimFrame(anim, 6));
    CHECK(g_interpOut.size() == 2);
    CHECK(RtAnimInterpolatorSubAnimTime(interp, 0.5f) == 1);
    CHECK_F(CurTime(interp), 0.7f);
    CHECK(At<void*>(FrameAt(interp, 0), 0) == AnimFrame(anim, 0));
    CHECK(At<void*>(FrameAt(interp, 0), 8) == AnimFrame(anim, 2));
    CHECK(NextFrame(interp) == nullptr);
    // Non-UV AddAnimTime does not interpolate (quirk), but a
    // null pNextFrame re-runs SetCurrentAnim.
    Set360UVAnimHack(false);
    g_interpOut.clear();
    RtAnimInterpolatorAddAnimTime(interp, 0.1f);
    CHECK(g_interpOut.size() == 2); // from SetCurrentAnim only
    g_interpOut.clear();
    RtAnimInterpolatorAddAnimTime(interp, 0.1f);
    CHECK(g_interpOut.empty());
    CHECK(RtAnimInterpolatorAddAnimTime(interp, 0.0f) == 1);
    CHECK_F(CurTime(interp), 0.9f);

    // Callbacks: crossing, unregister-on-null, wrap loop CB.
    g_animCBCount = g_loopCBCount = 0;
    RtAnimInterpolatorSetAnimCallBack(
        interp, AnimCBFn, 1.0f, reinterpret_cast<void*>(0x1234));
    RtAnimInterpolatorSetAnimLoopCallBack(interp, LoopCBFn, nullptr);
    RtAnimInterpolatorAddAnimTime(interp, 0.2f); // 0.9 -> 1.1
    CHECK(g_animCBCount == 1);
    CHECK(At<void*>(interp, 0x18) == nullptr); // unregistered
    RtAnimInterpolatorAddAnimTime(interp, 1.5f); // wraps to 0.6
    CHECK_F(CurTime(interp), 0.6f);
    CHECK(g_loopCBCount == 1);
    RtAnimInterpolatorSetCurrentTime(interp, 0.2f);
    CHECK_F(CurTime(interp), 0.2f);
    RtAnimInterpolatorSubAnimTime(interp, 0.5f); // wraps to 1.7
    CHECK_F(CurTime(interp), 1.7f);
    CHECK(g_loopCBCount == 2);

    // Copy.
    RtAnimInterpolator* copy = RtAnimInterpolatorCreate(2, 0x20);
    At<int32>(copy, 0x44) = 0x20;
    FrameValue(FrameAt(interp, 0)) = 42;
    CHECK(RtAnimInterpolatorCopy(copy, interp) == 1);
    CHECK(FrameValue(FrameAt(copy, 0)) == 42);
    CHECK(RtAnimInterpolatorDestroy(copy) == 7);

    // SetKeyFrameCallBacks.
    RtAnimInterpolator* bare = RtAnimInterpolatorCreate(1, 0x20);
    CHECK(RtAnimInterpolatorSetKeyFrameCallBacks(bare, 0x7777) == 0);
    CHECK(RtAnimInterpolatorSetKeyFrameCallBacks(bare, 0x1111) == 1);
    CHECK(At<void*>(bare, 0x68) ==
          reinterpret_cast<void*>(BlendCB));
    RtAnimInterpolatorDestroy(bare);

    // MakeDelta walks each node's frame chain.
    SetAnimFrame(anim, 0, AnimFrame(anim, 0), 0.0f);
    SetAnimFrame(anim, 1, AnimFrame(anim, 1), 0.0f);
    SetAnimFrame(anim, 2, AnimFrame(anim, 0), 2.0f);
    SetAnimFrame(anim, 3, AnimFrame(anim, 1), 2.0f);
    g_mulRecipIn.clear();
    frees = g_freeCount;
    CHECK(RtAnimAnimationMakeDelta(anim, 2, 0.0f) == 1);
    CHECK(g_mulRecipIn.size() == 4);
    CHECK(g_mulRecipIn[0] == AnimFrame(anim, 0) &&
          g_mulRecipIn[1] == AnimFrame(anim, 2) &&
          g_mulRecipIn[2] == AnimFrame(anim, 1) &&
          g_mulRecipIn[3] == AnimFrame(anim, 3));
    CHECK(g_freeCount == frees + 1); // temp interpolator freed
    RtAnimInterpolatorDestroy(interp);
    RtAnimAnimationDestroy(anim);

    // Blend / AddTogether.
    RtAnimInterpolator* dst = RtAnimInterpolatorCreate(2, 0x20);
    RtAnimInterpolator* src1 = RtAnimInterpolatorCreate(2, 0x20);
    RtAnimInterpolator* src2 = RtAnimInterpolatorCreate(2, 0x20);
    for (auto* i : {dst, src1, src2})
        RtAnimInterpolatorSetKeyFrameCallBacks(i, 0x1111);
    FrameValue(FrameAt(src1, 0)) = 10;
    FrameValue(FrameAt(src2, 0)) = 20;
    FrameValue(FrameAt(src1, 1)) = 1;
    FrameValue(FrameAt(src2, 1)) = 2;
    CHECK(RtAnimInterpolatorBlend(dst, src1, src2, 3.0f) == 1);
    CHECK(FrameValue(FrameAt(dst, 0)) == 33);
    CHECK(FrameValue(FrameAt(dst, 1)) == 6);
    CHECK(RtAnimInterpolatorAddTogether(dst, src1, src2) == 1);
    CHECK(FrameValue(FrameAt(dst, 0)) == 30);

    // Sub-interpolators.
    RtAnimInterpolator* parent = RtAnimInterpolatorCreate(4, 0x20);
    RtAnimInterpolator* sub =
        RtAnimInterpolatorCreateSubInterpolator(parent, 1, 2, -1);
    CHECK(At<int32>(sub, 0x50) == 1 &&
          At<int32>(sub, 0x54) == 1 &&
          At<void*>(sub, 0x58) == parent &&
          At<int32>(sub, 0x40) == 0x20 && NumNodes(sub) == 2);
    RtAnimInterpolatorSetKeyFrameCallBacks(sub, 0x1111);
    RtAnimInterpolator* whole = RtAnimInterpolatorCreate(4, 0x20);
    RtAnimInterpolatorSetKeyFrameCallBacks(whole, 0x1111);
    for (int32 i = 0; i < 4; i++) {
        FrameValue(FrameAt(src1, i < 2 ? i : 1)) = 0;
        FrameValue(FrameAt(whole, i)) = 100 + i;
    }
    RtAnimInterpolator* big1 = RtAnimInterpolatorCreate(4, 0x20);
    RtAnimInterpolator* big2 = RtAnimInterpolatorCreate(4, 0x20);
    for (int32 i = 0; i < 4; i++) {
        FrameValue(FrameAt(big1, i)) = i;
        FrameValue(FrameAt(big2, i)) = 10 * i;
    }
    // dst sub (offset 1): src indices shifted by offset diff.
    CHECK(RtAnimInterpolatorBlendSubInterpolator(sub, big1, big2,
                                                 0.0f) == 1);
    CHECK(FrameValue(FrameAt(sub, 0)) == 1 + 10);
    CHECK(FrameValue(FrameAt(sub, 1)) == 2 + 20);
    // dst whole, src1 sub: copy around the blended range.
    RtAnimInterpolator* subSrc =
        RtAnimInterpolatorCreateSubInterpolator(parent, 1, 2, 0x20);
    FrameValue(FrameAt(subSrc, 0)) = 5;
    FrameValue(FrameAt(subSrc, 1)) = 6;
    CHECK(RtAnimInterpolatorBlendSubInterpolator(whole, subSrc, big2,
                                                 0.0f) == 1);
    CHECK(FrameValue(FrameAt(whole, 0)) == 0);   // copied big2[0]
    CHECK(FrameValue(FrameAt(whole, 1)) == 5 + 10);
    CHECK(FrameValue(FrameAt(whole, 2)) == 6 + 20);
    CHECK(FrameValue(FrameAt(whole, 3)) == 30);  // copied big2[3]
    // AddSub: dst whole, src2 sub offset 1.
    RtAnimInterpolatorSetKeyFrameCallBacks(whole, 0x1111);
    for (int32 i = 0; i < 4; i++)
        FrameValue(FrameAt(whole, i)) = -1;
    NumNodes(whole) = 2;
    CHECK(RtAnimInterpolatorAddSubInterpolator(whole, big1, subSrc) ==
          1);
    CHECK(FrameValue(FrameAt(whole, 1)) == 1 + 5);
    CHECK(FrameValue(FrameAt(whole, 2)) == 2 + 6);
    for (auto* i : {dst, src1, src2, parent, sub, whole, big1, big2,
                    subSrc})
        RtAnimInterpolatorDestroy(i);

    // Initialize / AnimOpen / AnimClose via captured callbacks.
    ResetRegistry();
    auto regInfo = MakeInfo(0x3333);
    RtAnimRegisterInterpolationScheme(&regInfo);
    CHECK(RtAnimInitialize() == 1);
    CHECK(LogCount("register:0:439") == 1);
    int32 object = 0;
    CHECK(g_pluginOpen(&object, 0, 0) == &object);
    CHECK(LogCount("freeListCreate:40:128:4:1") == 1);
    CHECK(RtAnimAnimationFreeList ==
          &RtAnimAnimationFreeListSpace);
    RtAnimAnimationFreeListCreateParams(64, 2);
    CHECK(g_pluginOpen(&object, 0, 0) == &object);
    CHECK(LogCount("freeListCreate:40:64:4:2") == 1);
    g_failFreeList = true;
    CHECK(g_pluginOpen(&object, 0, 0) == nullptr);
    g_failFreeList = false;
    RtAnimAnimationFreeList =
        reinterpret_cast<RwFreeList*>(&object);
    CHECK(g_pluginClose(&object, 0, 0) == &object);
    CHECK(RtAnimInterpolatorInfoBlockNumEntries == 0);
    CHECK(RtAnimAnimationFreeList == nullptr);
    CHECK(LogCount("freeListDestroy") == 1);
    g_pluginClose(&object, 0, 0);
    CHECK(LogCount("freeListDestroy") == 1); // no double destroy
    g_registerResult = -1;
    CHECK(RtAnimInitialize() == 0);
    g_registerResult = 5;

    if (failures == 0)
        std::printf("test_rt_anim: all checks passed\n");
    return failures ? 1 : 0;
}
