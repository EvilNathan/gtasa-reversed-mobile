// Host tests for RwErrorFree (baerr.cpp). No device, no game
// process. RwEngineInstance is defined by RwTexture.cpp
// (already reversed) in the full build, so this standalone
// test provides it weak at the front and points it at a fake
// RwGlobals block; the stored RwError slot is observed
// directly in that block. Nothing else is stubbed.
#undef NDEBUG
#include "../source/game/Renderer/RwErrorFree.h"

#include <cstdio>
#include <cstring>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stub: already reversed elsewhere -----------------------
__attribute__((weak)) void* RwEngineInstance = nullptr;

alignas(16) static unsigned char g_globals[0x288];
static RwError* Slot(int32 offset) {
    return reinterpret_cast<RwError*>(g_globals + offset);
}
static bool IsSentinel(const RwError& e) {
    return e.pluginID == 0 &&
           e.errorCode == static_cast<int32>(0x80000000u);
}

int main() {
    RwEngineInstance = g_globals;
    std::memset(g_globals, 0xA5, sizeof(g_globals));

    // ---- _rwErrorOpen: returns object, resets slot to sentinel --
    int dummy = 0;
    CHECK(_rwErrorOpen(&dummy, 0x40, 8) == &dummy);
    CHECK(IsSentinel(*Slot(0x40)));
    // Bytes outside the 8-byte slot are untouched.
    CHECK(g_globals[0x3F] == 0xA5 && g_globals[0x48] == 0xA5);
    // Null object is returned verbatim; size is ignored.
    CHECK(_rwErrorOpen(nullptr, 0x40, -12345) == nullptr);
    CHECK(IsSentinel(*Slot(0x40)));

    // ---- RwErrorSet positive code keeps pluginID, returns code --
    RwError err{7, 42};
    CHECK(RwErrorSet(&err) == &err);
    CHECK(Slot(0x40)->pluginID == 7 && Slot(0x40)->errorCode == 42);

    // ---- first error wins: second set is dropped ----------------
    RwError err2{9, 100};
    CHECK(RwErrorSet(&err2) == &err2);
    CHECK(Slot(0x40)->pluginID == 7 && Slot(0x40)->errorCode == 42);
    // Null code is safe (and returned) while the slot is taken:
    // the argument is only dereferenced when storing.
    CHECK(RwErrorSet(nullptr) == nullptr);
    CHECK(Slot(0x40)->pluginID == 7 && Slot(0x40)->errorCode == 42);

    // ---- RwErrorGet copies out, resets slot, returns code -------
    RwError out{-1, -1};
    CHECK(RwErrorGet(&out) == &out);
    CHECK(out.pluginID == 7 && out.errorCode == 42);
    CHECK(IsSentinel(*Slot(0x40)));
    // Getting the sentinel itself also works and re-resets.
    CHECK(RwErrorGet(&out) == &out);
    CHECK(IsSentinel(out));
    CHECK(IsSentinel(*Slot(0x40)));

    // ---- negative errorCode forces stored pluginID to 0 ---------
    RwError neg{5, static_cast<int32>(0x80000016u)};
    CHECK(RwErrorSet(&neg) == &neg);
    CHECK(Slot(0x40)->pluginID == 0 &&
          Slot(0x40)->errorCode == static_cast<int32>(0x80000016u));
    RwErrorGet(&out);
    CHECK(out.pluginID == 0 &&
          out.errorCode == static_cast<int32>(0x80000016u));

    // ---- sentinel check needs BOTH fields ------------------------
    // pluginID != 0 with sentinel code: no store.
    *Slot(0x40) = {3, static_cast<int32>(0x80000000u)};
    RwError e3{1, 2};
    RwErrorSet(&e3);
    CHECK(Slot(0x40)->pluginID == 3 &&
          Slot(0x40)->errorCode == static_cast<int32>(0x80000000u));
    // pluginID == 0 with a real code: no store either.
    *Slot(0x40) = {0, 77};
    RwErrorSet(&e3);
    CHECK(Slot(0x40)->pluginID == 0 && Slot(0x40)->errorCode == 77);
    RwErrorGet(&out);
    CHECK(out.pluginID == 0 && out.errorCode == 77);

    // ---- _rwerror: empty stub, returns code, slot untouched -----
    CHECK(_rwerror(0) == 0);
    CHECK(_rwerror(0x18, 123, "str", 4.5) == 0x18);
    CHECK(_rwerror(static_cast<int32>(0x80000016u)) ==
          static_cast<int32>(0x80000016u));
    CHECK(_rwerror(-1, nullptr) == -1);
    CHECK(IsSentinel(*Slot(0x40)));

    // ---- _rwErrorClose clears nothing ---------------------------
    RwError e4{11, 55};
    RwErrorSet(&e4);
    CHECK(_rwErrorClose(&dummy, 0x40, 8) == &dummy);
    CHECK(_rwErrorClose(nullptr, 0, 0) == nullptr);
    // Stored error survives close and is still gettable
    // (globalsOffset was not cleared either).
    RwErrorGet(&out);
    CHECK(out.pluginID == 11 && out.errorCode == 55);

    // ---- reopen at a new offset moves the slot ------------------
    *Slot(0x40) = {21, 22};
    CHECK(_rwErrorOpen(&dummy, 0x80, 8) == &dummy);
    CHECK(IsSentinel(*Slot(0x80)));
    CHECK(Slot(0x40)->pluginID == 21 && Slot(0x40)->errorCode == 22);
    RwError e5{31, 32};
    RwErrorSet(&e5);
    CHECK(Slot(0x80)->pluginID == 31 && Slot(0x80)->errorCode == 32);
    CHECK(Slot(0x40)->pluginID == 21 && Slot(0x40)->errorCode == 22);
    RwErrorGet(&out);
    CHECK(out.pluginID == 31 && out.errorCode == 32);

    if (failures == 0)
        std::printf("test_rw_error_free: all checks passed\n");
    return failures ? 1 : 0;
}
