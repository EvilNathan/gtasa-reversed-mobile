// Host tests for the Network/NetMessages.cpp free functions
// (NetMessagesFree, reversed, not device-verified). Weak
// out-of-line stubs for the already-reversed external callees
// (CAutomobile::SetPanelDamage / SetBumperDamage, ledger
// reversed); storage defined here for CBArray (plain symbol,
// contents not reversed). No libc/libm/std::/new/delete/
// vtable/typeinfo stubs. The car is a raw zeroed buffer at
// the TERAMATI layout (Damage.m_Panels at +0x76C); no ctor
// runs. FindCBFunction with id >= 45 is deliberately not
// exercised: the original has no bounds check (quirk), so
// calling it that way here would be an out-of-bounds read.

#undef NDEBUG
#include "../source/game/Core/NetMessagesFree.h"

#include <cstdint>
#include <cstdio>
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

// ---- external storage (data symbol, defined here) ----
CAnimBlendAssocationCallback g_cbArray[45] asm("CBArray");

// ---- controllable stub state / call log ----
struct Call {
    const char* name;
    int32 panel;
    bool flag;
    uint32 panelsAtCall; // m_Panels seen by the callee
};
static std::vector<Call> calls;
alignas(16) static char fakeCar[0xBC8];
static bool mutateOnFirstCall = false;

static uint32& PanelsWord() {
    return *reinterpret_cast<uint32*>(fakeCar + 0x76C);
}
static CAutomobile* Car() {
    return reinterpret_cast<CAutomobile*>(fakeCar);
}
static void ResetCar(uint32 panels) {
    std::memset(fakeCar, 0, sizeof(fakeCar));
    PanelsWord() = panels;
    calls.clear();
    mutateOnFirstCall = false;
}
static void Record(const char* name, void* self, int32 panel,
                   bool flag) {
    CHECK(self == fakeCar);
    calls.push_back({name, panel, flag, PanelsWord()});
    if (mutateOnFirstCall && calls.size() == 1) {
        // Simulate a callee rewriting m_Panels: make panel 1
        // already match the target (0x20) and set the high
        // nibble. The remaining panels must observe this.
        PanelsWord() |= 0xF0000020u;
    }
}
static bool CallsEq(std::vector<Call> want) {
    if (calls.size() != want.size())
        goto mismatch;
    for (size_t i = 0; i < calls.size(); i++) {
        if (std::strcmp(calls[i].name, want[i].name) != 0 ||
            calls[i].panel != want[i].panel ||
            calls[i].flag != want[i].flag ||
            calls[i].panelsAtCall != want[i].panelsAtCall)
            goto mismatch;
    }
    return true;
mismatch:
    std::printf("call log mismatch:\n got:");
    for (auto& c : calls)
        std::printf(" %s(%d,%d,0x%08X)", c.name, c.panel,
                    c.flag, c.panelsAtCall);
    std::printf("\n want:");
    for (auto& c : want)
        std::printf(" %s(%d,%d,0x%08X)", c.name, c.panel,
                    c.flag, c.panelsAtCall);
    std::printf("\n");
    return false;
}

// ---- weak stubs: reversed externals ----
__attribute__((weak)) void stubSetPanelDamage(void* self,
                                              int32 panel,
                                              bool flag)
    asm("_ZN11CAutomobile14SetPanelDamageE7ePanelsb");
__attribute__((weak)) void stubSetPanelDamage(void* self,
                                              int32 panel,
                                              bool flag) {
    Record("SetPanelDamage", self, panel, flag);
}
__attribute__((weak)) void stubSetBumperDamage(void* self,
                                               int32 panel,
                                               bool flag)
    asm("_ZN11CAutomobile15SetBumperDamageE7ePanelsb");
__attribute__((weak)) void stubSetBumperDamage(void* self,
                                               int32 panel,
                                               bool flag) {
    Record("SetBumperDamage", self, panel, flag);
}

static void DummyA(CAnimBlendAssociation*, void*) {}
static void DummyB(CAnimBlendAssociation*, void*) {}
static void DummyC(CAnimBlendAssociation*, void*) {}
static void DummyUnknown(CAnimBlendAssociation*, void*) {}

int main() {
    // ---- FindCBFunctionID / FindCBFunction ----
    for (auto& cb : g_cbArray)
        cb = nullptr;
    g_cbArray[0] = DummyA;
    g_cbArray[1] = DummyB;
    g_cbArray[44] = DummyC;

    CHECK(FindCBFunction(0) == DummyA);
    CHECK(FindCBFunction(1) == DummyB);
    CHECK(FindCBFunction(2) == nullptr);
    CHECK(FindCBFunction(44) == DummyC); // last entry

    CHECK(FindCBFunctionID(DummyB) == 1);
    CHECK(FindCBFunctionID(DummyC) == 44); // last entry scanned
    CHECK(FindCBFunctionID(nullptr) == 2); // first null slot
    // Quirk: match at index 0 and not-found both return 0.
    CHECK(FindCBFunctionID(DummyA) == 0);
    CHECK(FindCBFunctionID(DummyUnknown) == 0);

    // Round-trip for the unambiguous entries.
    CHECK(FindCBFunction(FindCBFunctionID(DummyB)) == DummyB);
    CHECK(FindCBFunction(FindCBFunctionID(DummyC)) == DummyC);

    // ---- ApplyPanelDamageToCar: every panel changes ----
    // Target nibbles panel0..6 = 7,6,5,4,3,2,1. Rear panels
    // 2 and 3 update silently; each notification must already
    // see its own (and all earlier) nibbles written.
    ResetCar(0);
    ApplyPanelDamageToCar(0x01234567u, Car(), true);
    CHECK(PanelsWord() == 0x01234567u);
    CHECK(CallsEq({
        {"SetPanelDamage", 0, true, 0x00000007u},
        {"SetPanelDamage", 1, true, 0x00000067u},
        {"SetPanelDamage", 4, true, 0x00034567u},
        {"SetBumperDamage", 5, true, 0x00234567u},
        {"SetBumperDamage", 6, true, 0x01234567u},
    }));

    // ---- No change: no calls, word untouched. High bits of
    // the target are ignored and the car's high nibble is
    // preserved. ----
    ResetCar(0xA1234567u);
    ApplyPanelDamageToCar(0xF1234567u, Car(), true);
    CHECK(PanelsWord() == 0xA1234567u);
    CHECK(CallsEq({}));

    // ---- Only rear panels 2 and 3 change: silent update,
    // flag value irrelevant (no call to forward it to). ----
    ResetCar(0x00000000u);
    ApplyPanelDamageToCar(0x00005400u, Car(), false);
    CHECK(PanelsWord() == 0x00005400u);
    CHECK(CallsEq({}));

    // ---- Single windscreen change, flag=false forwarded,
    // other nibbles preserved. ----
    ResetCar(0x01234567u);
    ApplyPanelDamageToCar(0x01294567u, Car(), false);
    CHECK(PanelsWord() == 0x01294567u);
    CHECK(CallsEq({
        {"SetPanelDamage", 4, false, 0x01294567u},
    }));

    // ---- Reload after call: the panel-0 callee rewrites
    // m_Panels (panel 1 now already matches, high nibble
    // set); panel 1 must be skipped and the high nibble
    // preserved through the panel-4 write. ----
    ResetCar(0);
    mutateOnFirstCall = true;
    ApplyPanelDamageToCar(0x00030021u, Car(), true);
    CHECK(PanelsWord() == 0xF0030021u);
    CHECK(CallsEq({
        {"SetPanelDamage", 0, true, 0x00000001u},
        {"SetPanelDamage", 4, true, 0xF0030021u},
    }));

    if (failures == 0)
        std::printf("test_net_messages_free: all checks passed\n");
    return failures ? 1 : 0;
}
