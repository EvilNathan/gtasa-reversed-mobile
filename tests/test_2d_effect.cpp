// Host tests for C2dEffect (Renderer/2dEffect.cpp). All
// externals are not yet reversed, so their stubs here are
// strong (original mangled names); no libc/libm/std::/global
// new/delete or vtable/typeinfo stubs, no vptr asserted.
// Reversed != verified: these pin the disassembly behaviour,
// not device behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "game/Renderer/2dEffect.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)

using E = C2dEffect;

int32 g_registerResult = 0;
int32 g_streamResult = 0;
int g_registerCalls = 0;
int g_streamCalls = 0;
int32 g_registerSize = 0;
uint32 g_registerId = 0;
uint32 g_streamId = 0;
const void* g_ctor = nullptr;
const void* g_dtor = nullptr;
const void* g_copy = nullptr;
const void* g_read = nullptr;
const void* g_write = nullptr;
const void* g_getSize = nullptr;
int32 g_offsetAtStream = 0;
bool g_streamMutates = false;
int32 g_streamMutation = 0;
} // namespace

int32 g2dEffectPluginOffset = -12345;

// --- strong stubs (not yet reversed) --------------------------
void* StubCtor(void* p, int32, int32)
    asm("_ZL29RpGeometry2dEffectConstructorPvii");
void* StubCtor(void* p, int32, int32) { return p; }
void* StubDtor(void* p, int32, int32)
    asm("_ZL28RpGeometry2dEffectDestructorPvii");
void* StubDtor(void* p, int32, int32) { return p; }
void* StubCopy(void* p, const void*, int32, int32)
    asm("_ZL22RpGeometry2dEffectCopyPvPKvii");
void* StubCopy(void* p, const void*, int32, int32) { return p; }
struct RwStream;
RwStream* StubRead(RwStream* s, int32, void*, int32, int32)
    asm("_ZL28RpGeometry2dEffectStreamReadP8RwStreamiPvii");
RwStream* StubRead(RwStream* s, int32, void*, int32, int32) {
    return s;
}
RwStream* StubWrite(RwStream* s, int32, const void*, int32, int32)
    asm("_ZL29RpGeometry2dEffectStreamWriteP8RwStreamiPKvii");
RwStream* StubWrite(RwStream* s, int32, const void*, int32, int32) {
    return s;
}
int32 StubGetSize(const void*, int32, int32)
    asm("_ZL31RpGeometry2dEffectStreamGetSizePKvii");
int32 StubGetSize(const void*, int32, int32) { return 0; }

using PluginCtor = void* (*)(void*, int32, int32);
using PluginCopy = void* (*)(void*, const void*, int32, int32);
int32 StubRegisterPlugin(int32 size, uint32 id, PluginCtor ctor,
                         PluginCtor dtor, PluginCopy copy)
    asm("_Z24RpGeometryRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE");
int32 StubRegisterPlugin(int32 size, uint32 id, PluginCtor ctor,
                         PluginCtor dtor, PluginCopy copy) {
    ++g_registerCalls;
    g_registerSize = size;
    g_registerId = id;
    g_ctor = reinterpret_cast<const void*>(ctor);
    g_dtor = reinterpret_cast<const void*>(dtor);
    g_copy = reinterpret_cast<const void*>(copy);
    return g_registerResult;
}
using StreamRead = RwStream* (*)(RwStream*, int32, void*, int32,
                                 int32);
using StreamWrite = RwStream* (*)(RwStream*, int32, const void*,
                                  int32, int32);
using StreamGetSize = int32 (*)(const void*, int32, int32);
int32 StubRegisterStream(uint32 id, StreamRead read,
                         StreamWrite write, StreamGetSize getSize)
    asm("_Z30RpGeometryRegisterPluginStreamjPFP8RwStreamS0_iPviiEPFS0_S0_iPKviiEPFiS5_iiE");
int32 StubRegisterStream(uint32 id, StreamRead read,
                         StreamWrite write, StreamGetSize getSize) {
    ++g_streamCalls;
    g_streamId = id;
    g_read = reinterpret_cast<const void*>(read);
    g_write = reinterpret_cast<const void*>(write);
    g_getSize = reinterpret_cast<const void*>(getSize);
    g_offsetAtStream = g2dEffectPluginOffset;
    if (g_streamMutates)
        g2dEffectPluginOffset = g_streamMutation;
    return g_streamResult;
}

namespace {
CRoadsignAttrFlags Flags(uint16 raw) {
    CRoadsignAttrFlags f;
    std::memcpy(&f, &raw, sizeof(f));
    return f;
}

void TestRoadsign() {
    // Exhaustive per-field mappings (TERAMATI), including the
    // code-0 wrap to maximum and ignored padding bits 6-15.
    const uint16 lines[4] = {4, 1, 2, 3};
    const uint16 letters[4] = {16, 2, 4, 8};
    const uint16 pads[2] = {0, 0xFFC0};
    for (uint16 pad : pads) {
        for (uint16 i = 0; i < 4; ++i) {
            CHECK(E::Roadsign_GetNumLinesFromFlags(
                      Flags(pad | i)) == lines[i]);
            CHECK(E::Roadsign_GetNumLettersFromFlags(
                      Flags(pad | (i << 2))) == letters[i]);
            CHECK(E::Roadsign_GetPaletteIDFromFlags(
                      Flags(pad | (i << 4))) == i);
        }
        // Fields do not bleed into each other.
        const CRoadsignAttrFlags all =
            Flags(pad | 3 | (2 << 2) | (1 << 4));
        CHECK(E::Roadsign_GetNumLinesFromFlags(all) == 3);
        CHECK(E::Roadsign_GetNumLettersFromFlags(all) == 4);
        CHECK(E::Roadsign_GetPaletteIDFromFlags(all) == 1);
    }
    // Bitfield layout: bits 0-1 / 2-3 / 4-5 (DWARF).
    CRoadsignAttrFlags f{};
    f.nNumLines = 2;
    f.nNumLetters = 3;
    f.nPaletteID = 1;
    uint16 raw = 0;
    std::memcpy(&raw, &f, sizeof(raw));
    CHECK(raw == (2 | (3 << 2) | (1 << 4)));
}

void TestPluginAttach() {
    // Success: stream return value is ignored (quirk).
    g_registerResult = 0x48;
    g_streamResult = -5;
    g_streamMutates = false;
    CHECK(E::PluginAttach() == true);
    CHECK(g_registerCalls == 1 && g_streamCalls == 1);
    CHECK(g_registerSize == 8);
    CHECK(g_registerId == 0x253F2F8u);
    CHECK(g_streamId == 0x253F2F8u);
    CHECK(g_ctor == reinterpret_cast<const void*>(&StubCtor));
    CHECK(g_dtor == reinterpret_cast<const void*>(&StubDtor));
    CHECK(g_copy == reinterpret_cast<const void*>(&StubCopy));
    CHECK(g_read == reinterpret_cast<const void*>(&StubRead));
    CHECK(g_write == reinterpret_cast<const void*>(&StubWrite));
    CHECK(g_getSize ==
          reinterpret_cast<const void*>(&StubGetSize));
    // Offset stored before the stream call (TERAMATI order).
    CHECK(g_offsetAtStream == 0x48);
    CHECK(g2dEffectPluginOffset == 0x48);

    // Plugin registration fails: stream still registered
    // (quirk), result false even though stream returns 0.
    g_registerResult = -1;
    g_streamResult = 0;
    CHECK(E::PluginAttach() == false);
    CHECK(g_registerCalls == 2 && g_streamCalls == 2);
    CHECK(g_offsetAtStream == -1);
    CHECK(g2dEffectPluginOffset == -1);

    // Result re-reads the global after the stream call
    // (quirk): a mutation during stream registration wins
    // over the register return value, both ways.
    g_registerResult = -1;
    g_streamMutates = true;
    g_streamMutation = 7;
    CHECK(E::PluginAttach() == true);
    g_registerResult = 9;
    g_streamMutation = -1;
    CHECK(E::PluginAttach() == false);
    CHECK(g_registerCalls == 4 && g_streamCalls == 4);
}
} // namespace

int main() {
    TestRoadsign();
    TestPluginAttach();
    if (g_failures == 0)
        std::printf("test_2d_effect: all checks passed\n");
    return g_failures == 0 ? 0 : 1;
}
