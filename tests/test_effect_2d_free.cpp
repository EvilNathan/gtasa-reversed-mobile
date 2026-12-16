// Host tests for Effect2dFree (Renderer/2dEffect.cpp free
// functions). Externals reversed in other TUs are stubbed
// weak ahead of their out-of-line definitions; wrapper-known
// / unreversed externals are stubbed strong. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.
// Reversed != verified: these pin the disassembly behaviour,
// not device behaviour. The two __cxx_global_array_dtor
// stubs are local symbols and cannot be called from here;
// they are pinned by nm on the object instead.
#undef NDEBUG
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Core/MemoryMgr.h"
#include "game/Renderer/Effect2dFree.h"
#include "game/Renderer/RwBinary.h" // RwTextureRead/Destroy decls
#include "game/Renderer/TxdStore.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

std::string g_log;
std::vector<unsigned long> g_mallocSizes;
std::vector<void*> g_freed;
int g_findTxdCalls = 0;
std::string g_findTxdName;
int32 g_setTxdSlot = -99;
const char* g_setTxdName = "unset";
std::vector<std::string> g_textureReads;
std::vector<void*> g_textureDestroys;
std::vector<void*> g_atomicDestroys;
std::vector<void*> g_frameDestroys;
int g_setFrameCalls = 0;
void* g_setFrameArg = reinterpret_cast<void*>(1);
uint32* g_mutateCountAt = nullptr;
} // namespace

int32 g2dEffectPluginOffset = 0x40;

// Fake stream (RwStream is incomplete in the headers).
struct RwStream {
    const uint8* data;
    std::size_t size;
    std::size_t pos;
};
struct RwFrame;
RwBool RpAtomicDestroy(RpAtomic* atomic);
RpAtomic* RpAtomicSetFrame(RpAtomic* atomic, RwFrame* frame);
RwBool RwFrameDestroy(RwFrame* frame);

// --- weak stubs (reversed externals) -------------------------
__attribute__((weak)) void* CMemoryMgr::Malloc(unsigned long size) {
    g_mallocSizes.push_back(size);
    return std::malloc(size);
}
__attribute__((weak)) void CMemoryMgr::Free(void* ptr) {
    g_freed.push_back(ptr);
    std::free(ptr);
}
__attribute__((weak)) int32 CTxdStore::FindTxdSlot(const char* name) {
    ++g_findTxdCalls;
    g_findTxdName = name;
    return 42;
}
__attribute__((weak)) void CTxdStore::PushCurrentTxd() {
    g_log += "push;";
}
__attribute__((weak)) void CTxdStore::PopCurrentTxd() {
    g_log += "pop;";
}
__attribute__((weak)) void
CTxdStore::SetCurrentTxd(int32 slot, const char* dbname) {
    g_log += "set;";
    g_setTxdSlot = slot;
    g_setTxdName = dbname;
}
__attribute__((weak)) RwTexture* RwTextureRead(const char* name,
                                               const char*) {
    g_textureReads.emplace_back(name);
    return reinterpret_cast<RwTexture*>(
        static_cast<uintptr_t>(0x1000 + g_textureReads.size()));
}
__attribute__((weak)) RwBool RwTextureDestroy(RwTexture* texture) {
    g_textureDestroys.push_back(texture);
    if (g_mutateCountAt)
        *g_mutateCountAt = 1; // pin count re-read quirk
    return 1;
}
__attribute__((weak)) RwBool RpAtomicDestroy(RpAtomic* atomic) {
    g_atomicDestroys.push_back(atomic);
    return 1;
}
__attribute__((weak)) RpAtomic*
RpAtomicSetFrame(RpAtomic* atomic, RwFrame* frame) {
    ++g_setFrameCalls;
    g_setFrameArg = frame;
    return atomic;
}

// --- strong stubs (wrapper-known / unreversed) ---------------
RwBool RwFrameDestroy(RwFrame* frame) {
    g_frameDestroys.push_back(frame);
    return 1;
}
uint32 RwStreamRead(RwStream* stream, void* data, uint32 length) {
    std::size_t avail = stream->size - stream->pos;
    if (length > avail)
        length = static_cast<uint32>(avail);
    std::memcpy(data, stream->data + stream->pos, length);
    stream->pos += length;
    return length;
}
RwStream* RwStreamReadInt32(RwStream* stream, int32* ints,
                            uint32 length) {
    RwStreamRead(stream, ints, length);
    return stream;
}
RwStream* RwStreamReadReal(RwStream* stream, float* reals,
                           uint32 length) {
    RwStreamRead(stream, reals, length * 4);
    return stream;
}
RwStream* RwStreamSkip(RwStream* stream, uint32 length) {
    stream->pos += length;
    return stream;
}

namespace {
alignas(16) char g_geo[256];
void*& Slot() {
    return *reinterpret_cast<void**>(g_geo + g2dEffectPluginOffset);
}

struct Builder {
    std::vector<uint8> bytes;
    template <typename T>
    void Pod(const T& v) {
        const uint8* p = reinterpret_cast<const uint8*>(&v);
        bytes.insert(bytes.end(), p, p + sizeof(T));
    }
    void U32(uint32 v) { Pod(v); }
    void Header(float x, float y, float z, uint32 type,
                uint32 size) {
        Pod(x);
        Pod(y);
        Pod(z);
        U32(type);
        U32(size);
    }
    RwStream Stream() {
        return {bytes.data(), bytes.size(), 0};
    }
};

C2dEffect* Effects(void* block) {
    return reinterpret_cast<C2dEffect*>(
        static_cast<char*>(block) + 4);
}
template <typename T>
T* AttrOf(C2dEffect& e) {
    return reinterpret_cast<T*>(e.attr);
}

void TestSwapAndTrivial() {
    LightAttrFileStructure light{};
    light.m_flags = 0x5A;
    light.m_lightDirZ = -3;
    SwapEndianness(&light);
    CHECK(light.m_flags == 0x5A && light.m_lightDirZ == -3);
    OldLightAttrFileStructure old{};
    old.m_extraFlags = 0xA5;
    SwapEndianness(&old);
    CHECK(old.m_extraFlags == 0xA5);
    ParticleAttrFileStructure particle{};
    std::strcpy(particle.m_name, "fire");
    SwapEndianness(&particle);
    CHECK(std::strcmp(particle.m_name, "fire") == 0);
    RoadsignAttrFileStructure road{};
    road.flags = 0x1234;
    SwapEndianness(&road);
    CHECK(road.flags == 0x1234);
    PedQueueAttrFileStructure ped{};
    ped.interest = -7;
    SwapEndianness(&ped);
    CHECK(ped.interest == -7);
    SwapEndianness<LightAttrFileStructure>(nullptr);

    Slot() = reinterpret_cast<void*>(0xDEAD);
    CHECK(RpGeometry2dEffectConstructor(g_geo, 8, 8) == g_geo);
    CHECK(Slot() == nullptr);
    Slot() = reinterpret_cast<void*>(0xDEAD);
    const char src[4] = {1, 2, 3, 4};
    CHECK(RpGeometry2dEffectCopy(g_geo, src, 8, 8) == g_geo);
    CHECK(Slot() == nullptr); // src not copied (quirk)
    RwStream stream{nullptr, 0, 0};
    CHECK(RpGeometry2dEffectStreamWrite(&stream, 0, g_geo, 8, 8) ==
          &stream);
    CHECK(RpGeometry2dEffectStreamGetSize(g_geo, 8, 8) == -1);
}

void TestStreamReadZero() {
    Builder b;
    b.U32(0);
    RwStream s = b.Stream();
    void* sentinel = reinterpret_cast<void*>(0xBEEF);
    Slot() = sentinel;
    const std::size_t mallocs = g_mallocSizes.size();
    CHECK(RpGeometry2dEffectStreamRead(&s, 0, g_geo, 8, 8) == &s);
    CHECK(Slot() == sentinel); // untouched (quirk)
    CHECK(g_mallocSizes.size() == mallocs);
    CHECK(g_findTxdCalls == 1); // resolved even for num == 0
    CHECK(g_findTxdName == "particle");
}

void TestStreamReadAll() {
    Builder b;
    const uint32 num = 13;
    b.U32(num);
    // 0: light, new 0x50.
    {
        LightAttrFileStructure f{};
        f.m_colour = {10, 20, 30, 40};
        f.m_lodDistance = 100.0f;
        f.m_size = 2.0f;
        f.m_coronaSize = 3.0f;
        f.m_shadowSize = 4.0f;
        f.m_flashiness = 1;
        f.m_reflectionType = 2;
        f.m_lensFlareType = 3;
        f.m_shadowAlpha = 4;
        f.m_flags = 0x11;
        std::strcpy(f.m_coronaTex, "corona");
        std::strcpy(f.m_shadowTex, "shadow");
        f.m_shadowDepth = 9;
        f.m_extraFlags = 0x22;
        f.m_lightDirX = -1;
        f.m_lightDirY = 2;
        f.m_lightDirZ = 7; // ignored, becomes 100 (quirk)
        b.Header(1, 2, 3, 0, sizeof(f));
        b.Pod(f);
    }
    // 1: light, old 0x4C.
    {
        OldLightAttrFileStructure f{};
        f.m_colour = {1, 2, 3, 4};
        f.m_flags = 0x33;
        std::strcpy(f.m_coronaTex, "oldcorona");
        std::strcpy(f.m_shadowTex, "oldshadow");
        f.m_extraFlags = 0x44;
        b.Header(4, 5, 6, 0, sizeof(f));
        b.Pod(f);
    }
    // 2: particle.
    {
        ParticleAttrFileStructure f{};
        std::strcpy(f.m_name, "fire_large");
        b.Header(0, 0, 0, 1, sizeof(f));
        b.Pod(f);
    }
    // 3: pedqueue (byte truncation pinned).
    {
        PedQueueAttrFileStructure f{};
        f.type = 0x102;
        f.dx = 1; f.dy = 2; f.dz = 3;
        f.dx2 = 4; f.dy2 = 5; f.dz2 = 6;
        f.dx3 = 7; f.dy3 = 8; f.dz3 = 9;
        std::memcpy(f.cScriptName, "SCRIPT12", 8);
        f.interest = 0x1FF;
        f.lookAt = 0x105;
        f.flags = -1;
        b.Header(0, 0, 0, 3, sizeof(f));
        b.Pod(f);
    }
    // 4: entryexit short 0x28 (open/shut preset).
    {
        CEntryExitAttr f{};
        f.prot = 1.5f;
        f.areacode = 7;
        f.flags = 8;
        std::memcpy(f.cTitle, "TITLE123", 8);
        f.openTime = 3;
        f.shutTime = 4;
        f.extraFlags = 5;
        b.Header(0, 0, 0, 6, 0x28);
        b.bytes.insert(b.bytes.end(),
                       reinterpret_cast<uint8*>(&f),
                       reinterpret_cast<uint8*>(&f) + 0x28);
    }
    // 5: entryexit full 0x2C.
    {
        CEntryExitAttr f{};
        f.spawnrot = 2.5f;
        f.openTime = 6;
        f.shutTime = 7;
        f.extraFlags = 8;
        b.Header(0, 0, 0, 6, sizeof(f));
        b.Pod(f);
    }
    // 6: roadsign.
    {
        RoadsignAttrFileStructure f{};
        f.width = 10;
        f.height = 20;
        f.rotZ = 0.5f;
        f.flags = 0x2A;
        for (int i = 0; i < 64; ++i)
            f.textTabPtr[i] = static_cast<char>(i + 1);
        b.Header(0, 0, 0, 7, sizeof(f));
        b.Pod(f);
    }
    // 7: trigger with wrong size -> skipped and dropped.
    b.Header(9, 9, 9, 8, 8);
    b.U32(0xAAAAAAAA);
    b.U32(0xBBBBBBBB);
    // 8: trigger (lands in the dropped slot).
    b.Header(0, 0, 0, 8, 4);
    b.U32(12345);
    // 9: coverpoint.
    {
        CCoverPointAttr f{};
        f.DirOfCoverX = 0.25f;
        f.DirOfCoverY = -0.5f;
        f.Usage = -2;
        b.Header(0, 0, 0, 9, sizeof(f));
        b.Pod(f);
    }
    // 10: escalator.
    {
        CEscalatorAttr f{};
        f.Coors1X = 1;
        f.Coors3Z = 9;
        f.bGoingUp = true;
        b.Header(0, 0, 0, 10, sizeof(f));
        b.Pod(f);
    }
    // 11: type 2 consumes no payload (quirk).
    b.Header(7, 8, 9, 2, 0x40);
    // 12: type byte 200 (>10) consumes no payload (quirk);
    // type word's high bytes are dropped.
    b.Header(10, 11, 12, 0x100 + 200, 0x40);

    RwStream s = b.Stream();
    Slot() = nullptr;
    g_log.clear();
    const std::size_t mallocs = g_mallocSizes.size();
    CHECK(RpGeometry2dEffectStreamRead(&s, 0, g_geo, 8, 8) == &s);
    CHECK(s.pos == s.size); // exactly consumed
    CHECK(g_findTxdCalls == 1); // static cached
    CHECK(g_mallocSizes.size() == mallocs + 2);
    CHECK(g_mallocSizes[mallocs] == 4 + num * sizeof(C2dEffect));
    CHECK(g_mallocSizes[mallocs + 1] == 0x40); // roadsign text
    void* block = Slot();
    CHECK(block != nullptr);
    CHECK(*static_cast<uint32*>(block) == num - 1); // one dropped
    C2dEffect* e = Effects(block);

    CHECK(e[0].m_posn.x == 1 && e[0].m_posn.z == 3);
    CHECK(e[0].m_type == 0);
    CLightAttr* light = AttrOf<CLightAttr>(e[0]);
    CHECK(light->m_colour.red == 10 && light->m_colour.alpha == 40);
    CHECK(light->m_lodDistance == 100.0f);
    CHECK(light->m_flags == (0x11 | (0x22 << 8)));
    CHECK(light->m_flashiness == 1 && light->m_shadowDepth == 9);
    CHECK(light->m_lightDirX == -1 && light->m_lightDirY == 2);
    CHECK(light->m_lightDirZ == 100); // quirk
    CHECK(light->m_pCoronaTex != nullptr);
    CHECK(light->m_pShadowTex != nullptr);
    CHECK(g_textureReads.size() == 4);
    CHECK(g_textureReads[0] == "corona");
    CHECK(g_textureReads[1] == "shadow");
    CHECK(g_textureReads[2] == "oldcorona");
    CHECK(g_textureReads[3] == "oldshadow");
    CHECK(g_log == "push;set;pop;push;set;pop;");
    CHECK(g_setTxdSlot == 42 && g_setTxdName == nullptr);

    CLightAttr* old = AttrOf<CLightAttr>(e[1]);
    CHECK(old->m_flags == (0x33 | (0x44 << 8)));
    CHECK(old->m_lightDirX == 0 && old->m_lightDirY == 0);
    CHECK(old->m_lightDirZ == 100);

    CHECK(e[2].m_type == 1);
    CHECK(std::strcmp(AttrOf<CParticleAttr>(e[2])->m_name,
                      "fire_large") == 0);

    CPedQueueAttr* ped = AttrOf<CPedQueueAttr>(e[3]);
    CHECK(ped->m_queueDir.x == 1 && ped->m_queueDir.z == 3);
    CHECK(ped->m_useDir.y == 5 && ped->m_forwardDir.z == 9);
    CHECK(ped->m_type == 2 && ped->m_interest == 0xFF);
    CHECK(ped->m_lookAt == 5 && ped->m_flags == 0xFF);
    CHECK(std::memcmp(ped->m_scriptName, "SCRIPT12", 8) == 0);

    CEntryExitAttr* ee = AttrOf<CEntryExitAttr>(e[4]);
    CHECK(ee->prot == 1.5f && ee->areacode == 7 && ee->flags == 8);
    CHECK(std::memcmp(ee->cTitle, "TITLE123", 8) == 0);
    CHECK(ee->openTime == 0 && ee->shutTime == 0x18); // preset
    CEntryExitAttr* ee2 = AttrOf<CEntryExitAttr>(e[5]);
    CHECK(ee2->spawnrot == 2.5f);
    CHECK(ee2->openTime == 6 && ee2->shutTime == 7);
    CHECK(ee2->extraFlags == 8);

    CRoadsignAttr* road = AttrOf<CRoadsignAttr>(e[6]);
    CHECK(road->width == 10 && road->height == 20);
    CHECK(road->flags == 0x2A);
    CHECK(road->m_rsAtomic == nullptr);
    CHECK(road->textTabPtr != nullptr);
    bool textOk = true;
    for (int i = 0; i < 64; ++i)
        textOk = textOk &&
                 road->textTabPtr[i] == static_cast<char>(i + 1);
    CHECK(textOk);

    CHECK(e[7].m_type == 8); // dropped slot reused
    CHECK(AttrOf<CTriggerPointAttr>(e[7])->Index == 12345);
    CCoverPointAttr* cover = AttrOf<CCoverPointAttr>(e[8]);
    CHECK(cover->DirOfCoverX == 0.25f && cover->Usage == -2);
    CEscalatorAttr* esc = AttrOf<CEscalatorAttr>(e[9]);
    CHECK(esc->Coors1X == 1 && esc->Coors3Z == 9 && esc->bGoingUp);
    CHECK(e[10].m_type == 2 && e[10].m_posn.x == 7);
    CHECK(e[11].m_type == 200 && e[11].m_posn.x == 10);

    // Destructor over the block just read: light textures and
    // roadsign text freed, block freed, slot not nulled.
    const std::size_t texBefore = g_textureDestroys.size();
    const std::size_t freedBefore = g_freed.size();
    char* roadText = road->textTabPtr;
    CHECK(RpGeometry2dEffectDestructor(g_geo, 8, 8) == g_geo);
    CHECK(g_textureDestroys.size() == texBefore + 4);
    CHECK(g_freed.size() == freedBefore + 2);
    CHECK(g_freed[freedBefore] == roadText);
    CHECK(g_freed[freedBefore + 1] == block);
    CHECK(Slot() == block); // dangling, not nulled (quirk)
}

void TestDestructor() {
    // Null slot: nothing freed.
    Slot() = nullptr;
    const std::size_t freedBefore = g_freed.size();
    CHECK(RpGeometry2dEffectDestructor(g_geo, 8, 8) == g_geo);
    CHECK(g_freed.size() == freedBefore);

    // Count 0 block: freed, no effects touched.
    void* block = std::malloc(4);
    *static_cast<uint32*>(block) = 0;
    Slot() = block;
    RpGeometry2dEffectDestructor(g_geo, 8, 8);
    CHECK(g_freed.size() == freedBefore + 1);
    CHECK(g_freed.back() == block);

    // Roadsign with atomic+frame, roadsign atomic w/o frame,
    // particle no-op.
    block = std::calloc(1, 4 + 3 * sizeof(C2dEffect));
    *static_cast<uint32*>(block) = 3;
    C2dEffect* e = Effects(block);
    e[0].m_type = 7;
    CRoadsignAttr* road = AttrOf<CRoadsignAttr>(e[0]);
    road->textTabPtr = static_cast<char*>(std::malloc(0x40));
    char* text = road->textTabPtr;
    alignas(16) static char atomicBuf[0xA8];
    alignas(16) static char frameBuf[0xC8];
    std::memset(atomicBuf, 0, sizeof(atomicBuf));
    *reinterpret_cast<void**>(atomicBuf + 8) = frameBuf;
    road->m_rsAtomic = reinterpret_cast<RpAtomic*>(atomicBuf);
    e[1].m_type = 7;
    CRoadsignAttr* road2 = AttrOf<CRoadsignAttr>(e[1]);
    alignas(16) static char atomicBuf2[0xA8];
    std::memset(atomicBuf2, 0, sizeof(atomicBuf2));
    road2->m_rsAtomic = reinterpret_cast<RpAtomic*>(atomicBuf2);
    e[2].m_type = 1;
    Slot() = block;
    const int setFrameBefore = g_setFrameCalls;
    RpGeometry2dEffectDestructor(g_geo, 8, 8);
    CHECK(g_freed.size() >= 2 && g_freed[g_freed.size() - 2] == text);
    CHECK(g_freed.back() == block);
    CHECK(g_setFrameCalls == setFrameBefore + 1);
    CHECK(g_setFrameArg == nullptr);
    CHECK(g_frameDestroys.size() == 1 &&
          g_frameDestroys[0] == frameBuf);
    CHECK(g_atomicDestroys.size() == 2);
    CHECK(g_atomicDestroys[0] == atomicBuf);
    CHECK(g_atomicDestroys[1] == atomicBuf2);
    CHECK(road->textTabPtr == nullptr);
    CHECK(road->m_rsAtomic == nullptr);
    CHECK(road2->m_rsAtomic == nullptr);

    // Count re-read quirk: destroying the first light's
    // texture shrinks count to 1, second effect untouched.
    block = std::calloc(1, 4 + 2 * sizeof(C2dEffect));
    *static_cast<uint32*>(block) = 2;
    e = Effects(block);
    e[0].m_type = 0;
    AttrOf<CLightAttr>(e[0])->m_pCoronaTex =
        reinterpret_cast<RwTexture*>(static_cast<uintptr_t>(0x777));
    e[1].m_type = 0;
    AttrOf<CLightAttr>(e[1])->m_pCoronaTex =
        reinterpret_cast<RwTexture*>(static_cast<uintptr_t>(0x888));
    Slot() = block;
    const std::size_t texBefore = g_textureDestroys.size();
    g_mutateCountAt = static_cast<uint32*>(block);
    RpGeometry2dEffectDestructor(g_geo, 8, 8);
    g_mutateCountAt = nullptr;
    CHECK(g_textureDestroys.size() == texBefore + 1);
    CHECK(AttrOf<CLightAttr>(e[1])->m_pCoronaTex ==
          reinterpret_cast<RwTexture*>(static_cast<uintptr_t>(0x888)));
}
} // namespace

int main() {
    TestSwapAndTrivial();
    TestStreamReadZero();
    TestStreamReadAll();
    TestDestructor();
    if (g_failures == 0)
        std::printf("test_effect_2d_free: all checks passed\n");
    return g_failures == 0 ? 0 : 1;
}
