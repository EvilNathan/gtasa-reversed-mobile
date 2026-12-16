// Host tests for ES2Texture (reversed, not device-verified).
// Link with ES2Texture.cpp + RQTexture.cpp (the reversed base
// provides the RQTexture vtable/typeinfo and GetMipSize /
// GetTextureSize). Reversed RenderQueue::Process/Flush are
// stubbed weak ahead of their out-of-line definitions in
// RenderQueue.cpp, so the real ones win when the full gtarev
// library is linked; unreversed externals (GLES, OS mutexes,
// ES2ResourceContainer::PutResource, renderQueue, es2TexPool)
// are stubbed strong with call recording. No libc/libm/std::
// new/delete or vtable/typeinfo stubs, no vptr asserts.

#undef NDEBUG

#include "../source/game/Renderer/ES2Texture.h"

#include <cstdio>
#include <cstring>
#include <utility>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- weak stubs for reversed externals --------------------------
static int g_process, g_flush;
__attribute__((weak)) bool StubProcess(void*)
    asm("_ZN11RenderQueue7ProcessEv");
bool StubProcess(void*) {
    g_process++;
    return true;
}
__attribute__((weak)) void StubFlush(void*)
    asm("_ZN11RenderQueue5FlushEv");
void StubFlush(void*) { g_flush++; }

// Needed by RQTexture.cpp, unused by these tests.
__attribute__((weak)) uint8 RQCaps[16] asm("RQCaps");
__attribute__((weak)) uint8* StubDXT8888(const void*,
                                         RQTextureFormat, uint32,
                                         uint32)
    asm("_Z19ConvertDXTToRaw8888PKv15RQTextureFormatjj");
uint8* StubDXT8888(const void*, RQTextureFormat, uint32, uint32) {
    return nullptr;
}
__attribute__((weak)) uint8* StubDXT16(const void*, RQTextureFormat,
                                       uint32, uint32)
    asm("_Z17ConvertDXTToRaw16PKv15RQTextureFormatjj");
uint8* StubDXT16(const void*, RQTextureFormat, uint32, uint32) {
    return nullptr;
}

// ---- strong stubs for unreversed externals ----------------------
void* renderQueue asm("renderQueue");
alignas(16) char es2TexPool[64] asm("es2TexPool");

static int g_mutexObtain, g_mutexRelease;
void StubMutexObtain(void*) asm("_Z14OS_MutexObtainPv");
void StubMutexObtain(void*) { g_mutexObtain++; }
void StubMutexRelease(void*) asm("_Z15OS_MutexReleasePv");
void StubMutexRelease(void*) { g_mutexRelease++; }

static int g_putCalls;
static void* g_putPool;
static uint32 g_putTexID, g_putSize;
void StubPutResource(void* pool, uint32 texID, uint32 size)
    asm("_ZN20ES2ResourceContainer11PutResourceEjj");
void StubPutResource(void* pool, uint32 texID, uint32 size) {
    g_putCalls++;
    g_putPool = pool;
    g_putTexID = texID;
    g_putSize = size;
}

static std::vector<uint32> g_activeUnits;
static std::vector<std::pair<uint32, uint32>> g_binds;
static int g_deleteCalls;
static int32 g_deleteN;
static uint32 g_deleteID;
extern "C" {
void glActiveTexture(uint32 texture) {
    g_activeUnits.push_back(texture);
}
void glBindTexture(uint32 target, uint32 texture) {
    g_binds.emplace_back(target, texture);
}
void glDeleteTextures(int32 n, const uint32* textures) {
    g_deleteCalls++;
    g_deleteN = n;
    g_deleteID = textures[0];
}
}

static void ResetGL() {
    g_activeUnits.clear();
    g_binds.clear();
    g_deleteCalls = 0;
    g_deleteN = 0;
    g_deleteID = 0;
    g_putCalls = 0;
    g_putPool = nullptr;
    g_putTexID = g_putSize = 0;
}

// ---- fake RenderQueue --------------------------------------------
alignas(16) static char g_queue[0x1000];
alignas(16) static char g_queueData[0x1000];

template <typename T> static T& QField(int off) {
    return *reinterpret_cast<T*>(g_queue + off);
}

static void ResetQueue() {
    std::memset(g_queue, 0, sizeof(g_queue));
    std::memset(g_queueData, 0, sizeof(g_queueData));
    renderQueue = g_queue;
    QField<char*>(0x400) = g_queueData + sizeof(g_queueData);
    QField<char*>(0x418) = g_queueData;
    QField<char*>(0x420) = g_queueData;
    g_mutexObtain = g_mutexRelease = g_process = g_flush = 0;
}

static uint32 QueueU32(int off) {
    uint32 v;
    std::memcpy(&v, g_queueData + off, 4);
    return v;
}
static void* QueuePtr(int off) {
    void* v;
    std::memcpy(&v, g_queueData + off, sizeof(v));
    return v;
}
static int QueueBytes() {
    return (int)(QField<char*>(0x418) - g_queueData);
}

// texID (+0x30) / target (+0x28) by offset, as in the .cpp.
static uint32& TexID(ES2Texture& tex) {
    return *reinterpret_cast<uint32*>(
        reinterpret_cast<char*>(&tex) + 0x30);
}
static void*& Target(ES2Texture& tex) {
    return *reinterpret_cast<void**>(
        reinterpret_cast<char*>(&tex) + 0x28);
}

int main() {
    using namespace es2texture;

    // ---- static initial values (TERAMATI .data/.bss) -----------
    CHECK(curActiveTexture == 255);
    for (int i = 0; i < 8; i++)
        CHECK(boundTextures[i] == 0xFFFFFFFFu);
    for (int i = 0; i < 3; i++)
        CHECK(activeTextures[i] == 0);

    // ---- BindActiveTextures -------------------------------------
    ResetGL();
    activeTextures[0] = 10;
    activeTextures[1] = 0; // zero: previous binding untouched
    activeTextures[2] = 30;
    boundTextures[0] = 0xFFFFFFFFu;
    boundTextures[1] = 20;
    boundTextures[2] = 30; // already bound: skipped
    BindActiveTextures();
    CHECK(g_activeUnits.size() == 1 &&
          g_activeUnits[0] == 0x84C0);
    CHECK(g_binds.size() == 1 && g_binds[0].first == 0xDE1 &&
          g_binds[0].second == 10);
    CHECK(curActiveTexture == 0 && boundTextures[0] == 10);
    CHECK(boundTextures[1] == 20);

    ResetGL();
    BindActiveTextures(); // nothing changed: no GL calls
    CHECK(g_activeUnits.empty() && g_binds.empty());

    activeTextures[1] = 20;
    boundTextures[1] = 99;
    curActiveTexture = 1; // already current: bind only
    BindActiveTextures();
    CHECK(g_activeUnits.empty());
    CHECK(g_binds.size() == 1 && g_binds[0].second == 20);
    CHECK(boundTextures[1] == 20 && curActiveTexture == 1);

    ResetGL();
    activeTextures[2] = 31;
    BindActiveTextures();
    CHECK(g_activeUnits.size() == 1 &&
          g_activeUnits[0] == 0x84C2);
    CHECK(g_binds.size() == 1 && g_binds[0].second == 31);
    CHECK(curActiveTexture == 2 && boundTextures[2] == 31);

    // ---- Select --------------------------------------------------
    ES2Texture tex(TF_RGBA_8888, 4, 2, false);
    CHECK(TexID(tex) == 0);
    ResetQueue();
    tex.Select(2);
    CHECK(RQTexture::GetSelected(2) == &tex);
    CHECK(QueueU32(0) == 24 && QueuePtr(4) == &tex);
    CHECK(QueueU32(12) == 2);
    CHECK(QueueBytes() == 16);
    CHECK(QField<uint32>(0x428) == 24);
    CHECK(g_process == 1 && g_flush == 0);
    CHECK(g_mutexObtain == 0 && g_mutexRelease == 0);

    // ---- UploadMip, inline-copy path -----------------------------
    uint8 data[64];
    for (int i = 0; i < 64; i++)
        data[i] = (uint8)(0x40 + i);
    ResetQueue();
    tex.UploadMip(0, data); // 4x2 RGBA: size 32
    CHECK(QueueU32(0) == 22 && QueuePtr(4) == &tex);
    CHECK(QueueU32(12) == 0);  // mip
    CHECK(QueueU32(16) == 32); // size
    CHECK(QueueU32(20) == 32); // aligned size
    CHECK(std::memcmp(g_queueData + 24, data, 32) == 0);
    CHECK(QueueBytes() == 56);
    CHECK(QField<uint32>(0x428) == 22);
    CHECK(g_process == 1 && g_flush == 0);

    // Odd size: aligned-size rounds up to 4, cursor to 8.
    ES2Texture lum(TF_L_8, 5, 1, false);
    ResetQueue();
    lum.UploadMip(0, data); // size 5
    CHECK(QueueU32(16) == 5);
    CHECK(QueueU32(20) == 8);
    CHECK(std::memcmp(g_queueData + 24, data, 5) == 0);
    CHECK(QueueBytes() == 32);

    // Fits boundary: mainPointer + size + 0x47 == queueEnd
    // still copies (unsigned <=, TERAMATI).
    ResetQueue();
    QField<char*>(0x400) = g_queueData + 32 + 0x47;
    tex.UploadMip(0, data);
    CHECK(QueueU32(20) == 32);
    CHECK(std::memcmp(g_queueData + 24, data, 32) == 0);
    CHECK(QueueBytes() == 56);

    // ---- UploadMip, pointer path ---------------------------------
    ResetQueue();
    QField<char*>(0x400) = g_queueData + 32 + 0x46; // one short
    tex.UploadMip(0, data); // size 32, one byte short of fitting
    CHECK(QueueU32(0) == 22 && QueuePtr(4) == &tex);
    CHECK(QueueU32(12) == 0);
    CHECK(QueueU32(16) == 32);
    CHECK(QueueU32(20) == 0); // zero marker
    CHECK(QueuePtr(24) == data);
    CHECK(QueueBytes() == 32);
    CHECK(g_process == 1);
    CHECK(g_flush == 1); // committed + 0x400 past queueEnd

    // ---- mutex / multiThread flags -------------------------------
    ResetQueue();
    QField<uint8>(0x3E9) = 1; // useMutex
    QField<void*>(0x3F0) = (void*)0x1234;
    QField<uint8>(0x3E8) = 1; // multiThread: skip Process
    tex.Select(0);
    CHECK(g_mutexObtain == 1 && g_mutexRelease == 1);
    CHECK(g_process == 0 && g_flush == 0);
    CHECK(RQTexture::GetSelected(0) == &tex);

    // ---- destructor, plain texture: pooled -----------------------
    ResetGL();
    for (int i = 0; i < 8; i++)
        boundTextures[i] = 5;
    boundTextures[0] = boundTextures[2] = boundTextures[4] = 77;
    boundTextures[3] = 0;
    activeTextures[0] = 77;
    activeTextures[1] = 9;
    activeTextures[2] = 77;
    curActiveTexture = 2;
    {
        ES2Texture pooled(TF_RGBA_8888, 4, 2, false);
        TexID(pooled) = 77;
        Target(pooled) = nullptr;
    } // ~ES2Texture
    CHECK(g_activeUnits.size() == 3);
    CHECK(g_activeUnits[0] == 0x84C0 &&
          g_activeUnits[1] == 0x84C2 &&
          g_activeUnits[2] == 0x84C4);
    CHECK(g_binds.size() == 3);
    for (auto& b : g_binds)
        CHECK(b.first == 0xDE1 && b.second == 0);
    CHECK(boundTextures[0] == 0 && boundTextures[2] == 0 &&
          boundTextures[4] == 0);
    CHECK(boundTextures[1] == 5 && boundTextures[3] == 0);
    CHECK(activeTextures[0] == 0 && activeTextures[1] == 9 &&
          activeTextures[2] == 0);
    CHECK(curActiveTexture == 4);
    CHECK(g_deleteCalls == 0);
    CHECK(g_putCalls == 1 && g_putPool == es2TexPool &&
          g_putTexID == 77 && g_putSize == 32);

    // ---- destructor, render-target texture: deleted --------------
    ResetGL();
    for (int i = 0; i < 8; i++)
        boundTextures[i] = 0xFFFFFFFFu;
    activeTextures[0] = activeTextures[1] = activeTextures[2] = 0;
    {
        ES2Texture targetTex(TF_RGBA_8888, 4, 2, false);
        TexID(targetTex) = 88;
        Target(targetTex) = (void*)0x5678;
    }
    CHECK(g_activeUnits.empty() && g_binds.empty());
    CHECK(g_deleteCalls == 1 && g_deleteN == 1 &&
          g_deleteID == 88);
    CHECK(g_putCalls == 0);

    // ---- destructor, texID 0 quirk -------------------------------
    // Zero bound slots are skipped (not unbound), but the
    // texture is still pooled with texID 0.
    ResetGL();
    for (int i = 0; i < 8; i++)
        boundTextures[i] = 0;
    activeTextures[0] = activeTextures[1] = activeTextures[2] = 0;
    {
        ES2Texture zero(TF_RGB_565, 8, 8, false);
        TexID(zero) = 0;
        Target(zero) = nullptr;
    }
    CHECK(g_activeUnits.empty() && g_binds.empty());
    CHECK(g_deleteCalls == 0);
    CHECK(g_putCalls == 1 && g_putTexID == 0 &&
          g_putSize == 128);

    if (failures == 0)
        std::printf("test_es2_texture: all checks passed\n");
    return failures ? 1 : 0;
}
