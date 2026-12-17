// Host test for L44_os_base + L45_oswrapper (reversed, not
// device-verified). All externals from L44LibStringUtils.h are
// stubbed here; __cxa_atexit is stubbed to record registrations
// instead of running them.

#include "../source/library/os_base/L44LibStringUtils.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

using namespace gtasa_lib_l44;

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

// ---- __cxa_atexit stub ----------------------------------------------
struct AtexitReg {
    void (*func)(void*);
    void* arg;
    void* dso;
};
static std::vector<AtexitReg> g_atexit;
extern "C" int __cxa_atexit(void (*func)(void*), void* arg, void* dso) {
    g_atexit.push_back({func, arg, dso});
    return 0;
}
extern "C" void* __dso_handle;

// ---- stub objects + dtors --------------------------------------------
namespace gtasa_lib_l44 {
AndTouchPointStorage Points[2];
OSArrayStorage queries;
OSArrayStorage storageFiles;
OSArrayStorage assetsFiles;
ButtonContainer3Storage pointers[4];
ButtonContainer100Storage keys;
ButtonContainer16Storage gamepads[4];

static std::vector<std::string> g_dtor_calls;
void OSArrayLeaderboardQuery_dtor(void*) {
    g_dtor_calls.push_back("queries");
}
void OSArrayZIPFile_dtor(void*) { g_dtor_calls.push_back("storage"); }
void ButtonContainer100_dtor(void*) { g_dtor_calls.push_back("keys"); }
void OSArrayCharPtr_dtor(void*) { g_dtor_calls.push_back("assets"); }
void GlobalArrayDtor_pointers() { g_dtor_calls.push_back("pointers"); }
} // namespace gtasa_lib_l44

static std::uint32_t Read32(const void* base, std::size_t off) {
    std::uint32_t v;
    std::memcpy(&v, static_cast<const char*>(base) + off, 4);
    return v;
}
static bool RangeIs(const void* base, std::size_t off, std::size_t len,
                    unsigned char byte) {
    const unsigned char* p =
        static_cast<const unsigned char*>(base) + off;
    for (std::size_t i = 0; i < len; ++i)
        if (p[i] != byte)
            return false;
    return true;
}

static void CheckConvert(const unsigned short* src, int maxLen,
                         int wantRet, const unsigned char* want,
                         std::size_t wantLen) {
    unsigned char dst[64];
    std::memset(dst, 0xAA, sizeof(dst));
    int ret = OS_ConvertUTF16toUTF8(
        const_cast<unsigned short*>(src), dst, maxLen);
    CHECK(ret == wantRet);
    CHECK(std::memcmp(dst, want, wantLen) == 0);
    CHECK(dst[wantLen] == 0);
    // Nothing past the terminating NUL is written.
    CHECK(dst[wantLen + 1] == 0xAA);
}

int main() {
    // ---- L44: OS_ConvertUTF16toUTF8 ----
    {
        const unsigned short src[] = {'H', 'i', 0};
        const unsigned char want[] = {'H', 'i'};
        CheckConvert(src, 16, 1, want, 2);
        // Exact fit: offsets 1 and 2 are both < 3, NUL at 2.
        CheckConvert(src, 3, 1, want, 2);
        // Truncation: 'i' would land at offset 2 >= 2.
        const unsigned char wantTrunc[] = {'H'};
        CheckConvert(src, 2, 0, wantTrunc, 1);
        CheckConvert(src, 1, 0, wantTrunc, 0);
        CheckConvert(src, 0, 0, wantTrunc, 0);
        CheckConvert(src, -5, 0, wantTrunc, 0);
    }
    {
        // Boundaries: 0x7F (1B), 0x80/0x7FF (2B), 0x800 (3B).
        const unsigned short src[] = {0x7F, 0x80, 0x7FF, 0x800, 0};
        const unsigned char want[] = {0x7F, 0xC2, 0x80, 0xDF, 0xBF,
                                      0xE0, 0xA0, 0x80};
        CheckConvert(src, 64, 1, want, sizeof(want));
        // Truncating inside the 3-byte char copies no partial bytes:
        // after 5 bytes, next char needs offset 8 >= 8.
        CheckConvert(src, 8, 0, want, 5);
        CheckConvert(src, 9, 1, want, sizeof(want));
    }
    {
        // 2-byte and 3-byte examples.
        const unsigned short src[] = {0x00E9, 0x20AC, 0};
        const unsigned char want[] = {0xC3, 0xA9, 0xE2, 0x82, 0xAC};
        CheckConvert(src, 64, 1, want, sizeof(want));
    }
    {
        // Surrogate pair is NOT combined (CESU-8 quirk).
        const unsigned short src[] = {0xD83D, 0xDE00, 0};
        const unsigned char want[] = {0xED, 0xA0, 0xBD,
                                      0xED, 0xB8, 0x80};
        CheckConvert(src, 64, 1, want, sizeof(want));
    }
    {
        // Empty and null src: dst[0]=0, return 1, even maxLen<=0.
        const unsigned short empty[] = {0};
        const unsigned char want[] = {0};
        CheckConvert(empty, 0, 1, want, 0);
        unsigned char dst[4] = {0xAA, 0xAA, 0xAA, 0xAA};
        CHECK(OS_ConvertUTF16toUTF8(nullptr, dst, 0) == 1);
        CHECK(dst[0] == 0 && dst[1] == 0xAA);
    }

    // ---- L45: _GLOBAL__sub_I_OSWrapperInt.cpp ----
    std::memset(Points, 0xAA, sizeof(Points));
    std::memset(&queries, 0xAA, sizeof(queries));
    std::memset(&storageFiles, 0xAA, sizeof(storageFiles));
    std::memset(&assetsFiles, 0xAA, sizeof(assetsFiles));
    std::memset(pointers, 0xAA, sizeof(pointers));
    std::memset(&keys, 0xAA, sizeof(keys));
    std::memset(gamepads, 0xAA, sizeof(gamepads));
    g_atexit.clear();
    GlobalSubI_OSWrapperInt_cpp();

    for (int i = 0; i < 2; ++i) {
        const std::int32_t want[7] = {-1, -1, 1, 0, 0, 0, 0};
        CHECK(std::memcmp(Points[i].field, want, sizeof(want)) == 0);
    }
    CHECK(RangeIs(&queries, 0, sizeof(queries), 0));
    CHECK(RangeIs(&storageFiles, 0, sizeof(storageFiles), 0));
    CHECK(RangeIs(&assetsFiles, 0, sizeof(assetsFiles), 0));

    for (int i = 0; i < 4; ++i) {
        const char* e = pointers[i].bytes;
        CHECK(RangeIs(e, 0x0C, 8, 0));
        CHECK(RangeIs(e, 0x18, 8, 0));
        CHECK(Read32(e, 0x20) == 0);
        CHECK(RangeIs(e, 0x28, 16, 0)); // OSArray member
        CHECK(Read32(e, 0x38) == 0x3E800000u);
        CHECK(RangeIs(e, 0x3C, 3, 0)); // short@3C + byte@3E
        CHECK(RangeIs(e, 0x40, 24, 0));
        CHECK(RangeIs(e, 0x70, 8, 0));
        // Untouched ranges stay poisoned.
        CHECK(RangeIs(e, 0x00, 12, 0xAA));
        CHECK(RangeIs(e, 0x14, 4, 0xAA));
        CHECK(RangeIs(e, 0x24, 4, 0xAA));
        CHECK(RangeIs(e, 0x3F, 1, 0xAA));
        CHECK(RangeIs(e, 0x58, 24, 0xAA));
    }
    {
        const char* k = keys.bytes;
        CHECK(RangeIs(k, 0x190, 8, 0));
        CHECK(RangeIs(k, 0x19C, 24, 0)); // 0x19C..0x1B3
        CHECK(Read32(k, 0x1B4) == 0);
        CHECK(Read32(k, 0x1B8) == 0x3F000000u);
        CHECK(RangeIs(k, 0x1BC, 0x384, 0)); // memset region
        CHECK(RangeIs(k, 0x860, 8, 0));
        CHECK(RangeIs(k, 0x000, 16, 0xAA));
        CHECK(RangeIs(k, 0x198, 4, 0xAA));
        CHECK(RangeIs(k, 0x540, 16, 0xAA));
        CHECK(RangeIs(k, 0x85C, 4, 0xAA));
    }
    for (int i = 0; i < 4; ++i) {
        const char* e = gamepads[i].bytes;
        CHECK(RangeIs(e, 0x40, 8, 0));
        CHECK(RangeIs(e, 0x4C, 0x18, 0)); // 0x4C..0x63
        CHECK(RangeIs(e, 0x6C, 0x10, 0)); // 0x6C..0x7B
        CHECK(Read32(e, 0x64) == 0);
        CHECK(Read32(e, 0x68) == 0x3E800000u);
        CHECK(RangeIs(e, 0x80, 0x80, 0)); // memset region
        CHECK(RangeIs(e, 0x180, 8, 0));
        CHECK(RangeIs(e, 0x00, 16, 0xAA));
        CHECK(RangeIs(e, 0x48, 4, 0xAA));
        CHECK(RangeIs(e, 0x7C, 4, 0xAA));
        CHECK(RangeIs(e, 0x100, 16, 0xAA));
    }
    // 6 atexit registrations, in original order.
    CHECK(g_atexit.size() == 6);
    if (g_atexit.size() == 6) {
        CHECK(g_atexit[0].func == &OSArrayLeaderboardQuery_dtor);
        CHECK(g_atexit[0].arg == &queries);
        CHECK(g_atexit[1].func == &OSArrayZIPFile_dtor);
        CHECK(g_atexit[1].arg == &storageFiles);
        CHECK(g_atexit[2].func ==
              reinterpret_cast<void (*)(void*)>(
                  &GlobalArrayDtor_pointers));
        CHECK(g_atexit[2].arg == nullptr);
        CHECK(g_atexit[3].func == &ButtonContainer100_dtor);
        CHECK(g_atexit[3].arg == &keys);
        CHECK(g_atexit[4].func ==
              reinterpret_cast<void (*)(void*)>(
                  &GlobalArrayDtor_OSWrapperInt));
        CHECK(g_atexit[4].arg == nullptr);
        CHECK(g_atexit[5].func == &OSArrayCharPtr_dtor);
        CHECK(g_atexit[5].arg == &assetsFiles);
        for (const AtexitReg& r : g_atexit)
            CHECK(r.dso == __dso_handle);
    }

    // ---- L45: __cxx_global_array_dtor.42 (gamepads[3..0]) ----
    std::memset(gamepads, 0xAA, sizeof(gamepads));
    for (int i = 0; i < 4; ++i) {
        char* e = gamepads[i].bytes;
        std::uint32_t a = 111, b = 222;
        std::memcpy(e + 0x58, &a, 4);
        std::memcpy(e + 0x5C, &b, 4);
        // Elements 0 and 2 get a real allocation (must be freed);
        // 1 and 3 stay null (free skipped).
        void* p = (i % 2 == 0) ? std::malloc(32) : nullptr;
        std::memcpy(e + 0x60, &p, sizeof(p));
    }
    GlobalArrayDtor_OSWrapperInt();
    for (int i = 0; i < 4; ++i) {
        const char* e = gamepads[i].bytes;
        CHECK(Read32(e, 0x58) == 0);
        CHECK(Read32(e, 0x5C) == 0);
        void* p;
        std::memcpy(&p, e + 0x60, sizeof(p));
        CHECK(p == nullptr);
        // Nothing else is touched.
        CHECK(RangeIs(e, 0x00, 16, 0xAA));
        CHECK(RangeIs(e, 0x68, 16, 0xAA));
    }
    // Idempotent on already-destroyed (null) elements.
    GlobalArrayDtor_OSWrapperInt();
    for (int i = 0; i < 4; ++i)
        CHECK(Read32(gamepads[i].bytes, 0x58) == 0);

    if (failures == 0)
        std::printf("PASS test_lib_l44_os_base (3/3 functions)\n");
    else
        std::printf("FAILURES: %d\n", failures);
    return failures ? 1 : 0;
}
