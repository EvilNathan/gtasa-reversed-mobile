// Host tests for the Core/FileLoader.cpp free functions
// (FileLoaderFree, reversed, not device-verified). Weak
// out-of-line stubs first for the already-reversed RenderWare
// externals; there is no not-yet-reversed base external here.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs:
// strlen/strncpy/strcpy/malloc/free are the real ones.

#undef NDEBUG
#include "../source/game/Core/FileLoaderFree.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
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

struct RwFrame; // incomplete here, pointer only

// File-static in the original; asm-labelled definition in
// FileLoaderFree.cpp (see header note).
extern RpAtomic* ClumpAtomicCloneAndAttach(RpAtomic* atomic,
                                           void* data)
    asm("_ZL25ClumpAtomicCloneAndAttachP8RpAtomicPv");

// ---- controllable stub state / call log ----
static std::vector<std::string> log_;
alignas(16) static char fakeAtomic[0xA8];
alignas(16) static char fakeClone[0xA8];
alignas(16) static char fakeFrame[0xC8];
alignas(16) static char fakeChild[0xC8];
alignas(16) static char fakeClump[0x60];

static void Log(const char* name, const void* a,
                const void* b = nullptr) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "%s(%p,%p)", name, a, b);
    log_.emplace_back(buf);
}

// ---- weak stubs: reversed externals (baclump.cpp) ----
__attribute__((weak)) RpAtomic* stubRpAtomicClone(RpAtomic* atomic)
    asm("_Z13RpAtomicCloneP8RpAtomic");
__attribute__((weak)) RpAtomic* stubRpAtomicClone(RpAtomic* atomic) {
    Log("RpAtomicClone", atomic);
    return reinterpret_cast<RpAtomic*>(fakeClone);
}
__attribute__((weak)) RpAtomic* stubRpAtomicSetFrame(
    RpAtomic* atomic, RwFrame* frame)
    asm("_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame");
__attribute__((weak)) RpAtomic* stubRpAtomicSetFrame(
    RpAtomic* atomic, RwFrame* frame) {
    Log("RpAtomicSetFrame", atomic, frame);
    return atomic;
}
__attribute__((weak)) RpClump* stubRpClumpAddAtomic(RpClump* clump,
                                                     RpAtomic* atomic)
    asm("_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic");
__attribute__((weak)) RpClump* stubRpClumpAddAtomic(RpClump* clump,
                                                     RpAtomic* atomic) {
    Log("RpClumpAddAtomic", clump, atomic);
    return clump;
}

static void CheckName(const char* name, const char* wantOut,
                      bool wantDamaged) {
    char out[64];
    std::memset(out, 0x7F, sizeof(out));
    bool damaged = !wantDamaged;
    GetNameAndDamage(name, out, damaged);
    if (damaged != wantDamaged || std::strcmp(out, wantOut) != 0)
        std::printf("name case: in=[%s] out=[%s] want=[%s] "
                    "damaged=%d want=%d\n",
                    name, out, wantOut, damaged, wantDamaged);
    CHECK(damaged == wantDamaged);
    CHECK(std::strcmp(out, wantOut) == 0);
}

int main() {
    // GetNameAndDamage: "_dam" strip (case-sensitive).
    CheckName("building_dam", "building", true);
    CheckName("_dam", "", true);
    CheckName("a_dam_dam", "a_dam", true);
    CheckName("building_DAM", "building_DAM", false);
    CheckName("building_damx", "building_damx", false);
    CheckName("building_da", "building_da", false);
    // "_l0"/"_L0" strip, damaged=false.
    CheckName("building_l0", "building", false);
    CheckName("building_L0", "building", false);
    {
        // "_l0" alone is 3 chars: the original reads name[-1]
        // first (no length check, quirk). Guard char 'x' makes
        // that read defined here and not '_'.
        char guarded[] = "x_l0";
        char out[64];
        bool damaged = true;
        GetNameAndDamage(guarded + 1, out, damaged);
        CHECK(!damaged);
        CHECK(std::strcmp(out, "") == 0);
    }
    CheckName("__l0", "_", false);
    // (c | 0x20) == 'l' matches exactly 'L'/'l', not e.g. ','.
    CheckName("building_,0", "building_,0", false);
    CheckName("building_l1", "building_l1", false);
    CheckName("building_10", "building_10", false);
    // Plain copy.
    CheckName("building", "building", false);
    CheckName("abcd", "abcd", false);

    // ClumpAtomicCloneAndAttach: clone, set frame to
    // atomic->frame's child (+0xC0), add clone to clump,
    // return the original atomic.
    std::memset(fakeAtomic, 0, sizeof(fakeAtomic));
    std::memset(fakeFrame, 0, sizeof(fakeFrame));
    *reinterpret_cast<char**>(fakeAtomic + 0x8) = fakeFrame;
    *reinterpret_cast<char**>(fakeFrame + 0xC0) = fakeChild;
    RpAtomic* ret = ClumpAtomicCloneAndAttach(
        reinterpret_cast<RpAtomic*>(fakeAtomic), fakeClump);
    CHECK(ret == reinterpret_cast<RpAtomic*>(fakeAtomic));
    std::vector<std::string> want;
    {
        char buf[128];
        std::snprintf(buf, sizeof(buf), "RpAtomicClone(%p,%p)",
                      static_cast<void*>(fakeAtomic),
                      static_cast<void*>(nullptr));
        want.emplace_back(buf);
        std::snprintf(buf, sizeof(buf),
                      "RpAtomicSetFrame(%p,%p)",
                      static_cast<void*>(fakeClone),
                      static_cast<void*>(fakeChild));
        want.emplace_back(buf);
        std::snprintf(buf, sizeof(buf), "RpClumpAddAtomic(%p,%p)",
                      static_cast<void*>(fakeClump),
                      static_cast<void*>(fakeClone));
        want.emplace_back(buf);
    }
    if (log_ != want) {
        std::printf("log mismatch:\n got:");
        for (auto& s : log_)
            std::printf(" %s", s.c_str());
        std::printf("\n want:");
        for (auto& s : want)
            std::printf(" %s", s.c_str());
        std::printf("\n");
        failures++;
    }

    // SwapEndianness instantiations + SwapModelEndianness:
    // empty in this build, buffers untouched, nullptr fine.
    alignas(16) unsigned char buf[0x38];
    std::memset(buf, 0xA5, sizeof(buf));
    SwapEndianness(reinterpret_cast<CColSphere*>(buf));
    SwapEndianness(reinterpret_cast<CColBox*>(buf));
    SwapEndianness(reinterpret_cast<CColLine*>(buf));
    SwapEndianness(reinterpret_cast<CColTriangle*>(buf));
    SwapEndianness(reinterpret_cast<CSerializedColTriangle*>(buf));
    SwapEndianness(
        reinterpret_cast<CSerializedColTrianglePlane*>(buf));
    SwapEndianness<CColModelSection>(nullptr);
    SwapModelEndianness(*reinterpret_cast<CColModel*>(buf));
    for (unsigned char c : buf)
        CHECK(c == 0xA5);

    // TranslationCollisionVectorFixup: scale 1/128, exact in
    // binary floating point for these values.
    CompressedVector in[5] = {{128, -256, 64},
                              {0, 1, -1},
                              {32767, -32768, 8192},
                              {-128, 256, -64},
                              {16, -16, 8}};
    CompressedVector inCopy[5];
    std::memcpy(inCopy, in, sizeof(in));
    CollisionVector* out = TranslationCollisionVectorFixup(in, 5);
    CHECK(out != nullptr);
    CHECK(out[0].x == 1.0f && out[0].y == -2.0f &&
          out[0].z == 0.5f);
    CHECK(out[1].x == 0.0f && out[1].y == 0.0078125f &&
          out[1].z == -0.0078125f);
    CHECK(out[2].x == 32767.0f / 128.0f &&
          out[2].y == -256.0f && out[2].z == 64.0f);
    CHECK(out[4].x == 0.125f && out[4].y == -0.125f &&
          out[4].z == 0.0625f);
    CHECK(std::memcmp(in, inCopy, sizeof(in)) == 0);
    std::free(out);

    // NormalCollisionVectorFixup: scale 1/4096.
    out = NormalCollisionVectorFixup(in, 5);
    CHECK(out != nullptr);
    CHECK(out[0].x == 0.03125f && out[0].y == -0.0625f &&
          out[0].z == 0.015625f);
    CHECK(out[1].y == 0.000244140625f);
    CHECK(out[2].y == -8.0f && out[2].z == 2.0f);
    std::free(out);

    // Count < 1: malloc still called, loop skipped, result
    // returned untouched (malloc(0) result is implementation
    // defined; just free it). Negative count requests a huge
    // block, which host glibc refuses with nullptr.
    out = TranslationCollisionVectorFixup(in, 0);
    std::free(out);
    out = NormalCollisionVectorFixup(in, -1);
    CHECK(out == nullptr);
    std::free(out);

    if (failures == 0)
        std::printf("test_file_loader_free: all checks passed\n");
    return failures ? 1 : 0;
}
