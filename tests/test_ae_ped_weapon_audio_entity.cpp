// Host tests for CAEPedWeaponAudioEntity (reversed, not
// verified). Weak stubs for symbols already reversed elsewhere
// come first; strong inert stubs for the not-yet-reversed base
// follow. No libc/libm/std::/new/delete or vtable/typeinfo
// stubs; the vptr is never asserted.
#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <new>

#include "../source/game/Audio/AEPedWeaponAudioEntity.h"

static int g_failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %d: %s\n", __LINE__, #cond);              \
            ++g_failures;                                               \
        }                                                               \
    } while (0)
template <typename T>
static T& Field(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 offset);
}

// --- Controllable stub state ---
struct Call {
    const char* what;
    int32 weapon;
    void* physical;
    int32 event;
};
static Call g_calls[64];
static int g_callCount = 0;
static void Record(const char* what, int32 weapon, void* physical,
                   int32 event) {
    g_calls[g_callCount++] = {what, weapon, physical, event};
}
static void* g_swim = nullptr;
static int g_swimCalls = 0;
static const void* g_swimArg = nullptr;
// Base Initialise/Terminate observe the entity mid-call so the
// store order around them can be checked.
static void* g_baseInitParent = nullptr;
static int32 g_baseInitFlag = -1;
static void* g_baseTermParent = nullptr;
static int32 g_baseTermFlag = -1;

// --- Weak stubs: symbols already reversed elsewhere ---
// CAEWeaponAudioEntity (Audio/AEWeaponAudioEntity.cpp)
__attribute__((weak)) void CAEWeaponAudioEntity::UpdateParameters(
    CAESound*, int16) {}
__attribute__((weak)) void CAEWeaponAudioEntity::Initialise() {
    Record("base-init", -1, this, -1);
    auto* self = static_cast<CAEPedWeaponAudioEntity*>(this);
    g_baseInitParent = self->m_pParentPed;
    g_baseInitFlag = self->m_bInitialised;
}
__attribute__((weak)) void CAEWeaponAudioEntity::Terminate() {
    Record("base-term", -1, this, -1);
    auto* self = static_cast<CAEPedWeaponAudioEntity*>(this);
    g_baseTermParent = self->m_pParentPed;
    g_baseTermFlag = self->m_bInitialised;
}
__attribute__((weak)) void CAEWeaponAudioEntity::WeaponFire(
    eWeaponType weapon, CPhysical* physical, int32 event) {
    Record("fire", weapon, physical, event);
}
__attribute__((weak)) void CAEWeaponAudioEntity::WeaponReload(
    eWeaponType weapon, CPhysical* physical, int32 event) {
    Record("reload", weapon, physical, event);
}
__attribute__((weak)) void
CAEWeaponAudioEntity::ReportChainsawEvent(CPhysical* physical,
                                          int32 event) {
    Record("chainsaw", -1, physical, event);
}
__attribute__((weak)) void CAEWeaponAudioEntity::ReportStealthKill(
    eWeaponType weapon, CPhysical* physical, int32 event) {
    Record("stealth", weapon, physical, event);
}
__attribute__((weak)) void
CAEWeaponAudioEntity::PlayFlameThrowerIdleGasLoop(
    CPhysical* physical) {
    Record("play-loop", -1, physical, -1);
}
__attribute__((weak)) void
CAEWeaponAudioEntity::StopFlameThrowerIdleGasLoop() {
    Record("stop-loop", -1, this, -1);
}
// CAESound (Audio/AESound.cpp)
__attribute__((weak)) CAESound::~CAESound() {}
// CPedIntelligence::GetTaskSwim (Peds/PedIntelligence.cpp)
__attribute__((weak)) void* StubGetTaskSwim(const void* self)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
__attribute__((weak)) void* StubGetTaskSwim(const void* self) {
    ++g_swimCalls;
    g_swimArg = self;
    return g_swim;
}

// --- Strong inert stubs: not-yet-reversed base ---
CAEAudioEntity::~CAEAudioEntity() {}
void CAEAudioEntity::UpdateParameters(CAESound*, int16) {}

// --- Fake ped storage (offsets TERAMATI, see .cpp) ---
alignas(16) static uint8 g_ped[0x900];
alignas(16) static uint8 g_intel[0x10];
static CAEPedWeaponAudioEntity g_entity;

static void ResetPed(int8 slot, int32 weaponType) {
    std::memset(g_ped, 0, sizeof(g_ped));
    Field<void*>(g_ped, 0x538) = g_intel; // m_pPedIntelligence
    Field<int8>(g_ped, 0x8DC) = slot;     // m_nCurrentWeapon
    Field<int32>(g_ped, slot * 32 + 0x730) = weaponType;
}
static void Reset() {
    g_callCount = 0;
    g_swim = nullptr;
    g_swimCalls = 0;
    g_swimArg = nullptr;
    g_entity.m_bInitialised = 1;
    g_entity.m_pParentPed =
        reinterpret_cast<CPed*>(static_cast<void*>(g_ped));
    ResetPed(2, 22); // slot 2, WEAPONTYPE_PISTOL
}
static bool LastIs(const char* what, int32 weapon, int32 event) {
    if (g_callCount == 0)
        return false;
    const Call& c = g_calls[g_callCount - 1];
    return std::strcmp(c.what, what) == 0 && c.weapon == weapon &&
           c.event == event;
}

int main() {
    // Layout (also VALIDATE_* in the header).
    CHECK(sizeof(CAEPedWeaponAudioEntity) == 0xC8);
    CHECK(Field<uint8>(&g_entity, 0xB8) == g_entity.m_bInitialised);

    // Inlined ctor: only ScratchSound.m_pPhysicalEntity (+0x20)
    // is zeroed over poisoned storage.
    {
        alignas(16) uint8 buf[sizeof(CAEPedWeaponAudioEntity)];
        std::memset(buf, 0xA5, sizeof(buf));
        auto* e = new (buf) CAEPedWeaponAudioEntity();
        CHECK(e->ScratchSound.m_pPhysicalEntity == nullptr);
        e->~CAEPedWeaponAudioEntity();
    }

    // AddAudioEvent dispatch (jump table 145..156).
    Reset();
    g_entity.AddAudioEvent(145);
    CHECK(g_callCount == 1 && LastIs("fire", 22, 145));
    CHECK(g_calls[0].physical == g_ped);
    g_entity.AddAudioEvent(150);
    CHECK(LastIs("fire", 22, 150));
    g_entity.AddAudioEvent(151);
    CHECK(LastIs("fire", 22, 151));
    g_entity.AddAudioEvent(146);
    CHECK(LastIs("reload", 22, 146));
    g_entity.AddAudioEvent(147);
    CHECK(LastIs("reload", 22, 147));
    g_entity.AddAudioEvent(153);
    CHECK(LastIs("chainsaw", -1, 153));
    g_entity.AddAudioEvent(154);
    CHECK(LastIs("chainsaw", -1, 154));
    g_entity.AddAudioEvent(155);
    CHECK(LastIs("chainsaw", -1, 155));
    g_entity.AddAudioEvent(156);
    CHECK(LastIs("stealth", 22, 156));
    CHECK(g_callCount == 9);

    // In-range no-ops and out-of-range events.
    Reset();
    for (int32 event : {148, 149, 152, 144, 157, 0, -1, 100000})
        g_entity.AddAudioEvent(event);
    CHECK(g_callCount == 0);

    // Guards: uninitialised, then null parent.
    Reset();
    g_entity.m_bInitialised = 0;
    g_entity.AddAudioEvent(145);
    CHECK(g_callCount == 0);
    Reset();
    g_entity.m_pParentPed = nullptr;
    g_entity.AddAudioEvent(145);
    CHECK(g_callCount == 0);

    // Weapon type follows the signed slot index (ldrsb): slot
    // -1 reads the int32 at ped+0x710.
    Reset();
    ResetPed(-1, 4); // WEAPONTYPE_KNIFE below the slot array
    g_entity.AddAudioEvent(145);
    CHECK(LastIs("fire", 4, 145));

    // Initialise: parent stored before base Initialise, flag
    // set after it; nullptr still sets the flag (quirk).
    Reset();
    g_entity.m_bInitialised = 0;
    g_entity.m_pParentPed = nullptr;
    g_entity.Initialise(
        reinterpret_cast<CEntity*>(static_cast<void*>(g_ped)));
    CHECK(g_callCount == 1 && LastIs("base-init", -1, -1));
    CHECK(g_baseInitParent == g_ped);
    CHECK(g_baseInitFlag == 0);
    CHECK(g_entity.m_pParentPed ==
          reinterpret_cast<CPed*>(static_cast<void*>(g_ped)));
    CHECK(g_entity.m_bInitialised == 1);
    Reset();
    g_entity.Initialise(nullptr);
    CHECK(g_entity.m_pParentPed == nullptr);
    CHECK(g_entity.m_bInitialised == 1);

    // Terminate: flag and parent cleared before base Terminate.
    Reset();
    g_entity.Terminate();
    CHECK(g_callCount == 1 && LastIs("base-term", -1, -1));
    CHECK(g_baseTermParent == nullptr);
    CHECK(g_baseTermFlag == 0);
    CHECK(g_entity.m_pParentPed == nullptr);
    CHECK(g_entity.m_bInitialised == 0);

    // Service: flamethrower (37), on foot, not swimming -> play.
    Reset();
    ResetPed(0, 37);
    g_entity.Service();
    CHECK(g_callCount == 1 && LastIs("play-loop", -1, -1));
    CHECK(g_calls[0].physical == g_ped);
    CHECK(g_swimCalls == 1 && g_swimArg == g_intel);

    // Service ignores m_bInitialised (quirk).
    Reset();
    ResetPed(0, 37);
    g_entity.m_bInitialised = 0;
    g_entity.Service();
    CHECK(LastIs("play-loop", -1, -1));

    // Other flag bits at ped+0x585 do not block; bit 0 does,
    // and in-vehicle short-circuits before GetTaskSwim.
    Reset();
    ResetPed(0, 37);
    Field<uint8>(g_ped, 0x585) = 0xFE;
    g_entity.Service();
    CHECK(LastIs("play-loop", -1, -1));
    Reset();
    ResetPed(0, 37);
    Field<uint8>(g_ped, 0x585) = 0x01;
    g_entity.Service();
    CHECK(LastIs("stop-loop", -1, -1));
    CHECK(g_swimCalls == 0);

    // Swimming -> stop; non-flamethrower -> stop; null -> stop.
    Reset();
    ResetPed(0, 37);
    g_swim = g_intel;
    g_entity.Service();
    CHECK(LastIs("stop-loop", -1, -1));
    Reset();
    ResetPed(0, 38); // WEAPONTYPE_MINIGUN
    g_entity.Service();
    CHECK(LastIs("stop-loop", -1, -1));
    CHECK(g_swimCalls == 1);
    Reset();
    g_entity.m_pParentPed = nullptr;
    g_entity.Service();
    CHECK(LastIs("stop-loop", -1, -1));
    CHECK(g_swimCalls == 0);

    if (g_failures == 0)
        std::printf("test_ae_ped_weapon_audio_entity: OK\n");
    return g_failures ? 1 : 0;
}
