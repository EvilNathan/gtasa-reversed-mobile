// Host tests for CAccident/CAccidentManager
// (source/game/Core/AccidentManager.cpp). The only external,
// CEntity::RegisterReference (already reversed), is a weak
// recording stub with the attribute in front of the definition.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs; there is
// no base class. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG // asserts carry side effects; suite builds Release
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <new>

#include "game/Core/AccidentManager.h"

namespace {

int g_registerCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;

struct RawPed {
    alignas(8) char b[0x600];
    RawPed() { std::memset(b, 0, sizeof(b)); }
    CPed* Get() { return reinterpret_cast<CPed*>(b); }
    template <typename T>
    void Put(int offset, T value) {
        std::memcpy(b + offset, &value, sizeof(T));
    }
    void SetPos(float x, float y, float z) { // transform +0x08
        Put(0x8, x);
        Put(0xC, y);
        Put(0x10, z);
    }
    void SetInWater(bool on) {
        Put<uint32>(0x64, on ? (1u << 8) : 0u);
    }
    void SetPedFlags(uint32 flags) { Put<uint32>(0x584, flags); }
};

constexpr uint32 kRemoveHead = 1u << 15;
constexpr uint32 kAllowMedics = 1u << 31;

void TestCtorAndIsFree() {
    alignas(CAccidentManager) char buf[sizeof(CAccidentManager)];
    std::memset(buf, 0xAA, sizeof(buf));
    auto* manager = new (buf) CAccidentManager();
    for (auto& accident : manager->m_accidents) {
        assert(accident.m_pInjuredPed == nullptr);
        assert(!accident.m_bBeingDealtWith);
        assert(!accident.m_bHealed);
        // Padding bytes are never written (quirk, TERAMATI).
        for (uint8 pad : accident.m_pad0A)
            assert(pad == 0xAA);
        assert(!accident.IsFree()); // null ped is not free
    }
    assert(manager->ComputeNoOfFreeAccidents() == 0);

    RawPed ped;
    auto& slot = manager->m_accidents[0];
    slot.m_pInjuredPed = ped.Get();
    assert(slot.IsFree());
    slot.m_bBeingDealtWith = true;
    assert(!slot.IsFree());
    slot.m_bBeingDealtWith = false;
    slot.m_bHealed = true;
    assert(!slot.IsFree());
    slot.m_bHealed = false;
    ped.SetInWater(true);
    assert(!slot.IsFree());
    ped.SetInWater(false);
    assert(slot.IsFree());
    assert(manager->ComputeNoOfFreeAccidents() == 1);
    manager->~CAccidentManager();
}

void TestNearest() {
    CAccidentManager manager;
    RawPed near, far, tied;
    near.SetPos(3.0f, 4.0f, 0.0f);  // dist2 25
    far.SetPos(10.0f, 0.0f, 0.0f);  // dist2 100
    tied.SetPos(0.0f, 5.0f, 0.0f);  // dist2 25, later slot
    manager.m_accidents[2].m_pInjuredPed = far.Get();
    manager.m_accidents[5].m_pInjuredPed = near.Get();
    manager.m_accidents[9].m_pInjuredPed = tied.Get();
    const CVector origin(0.0f, 0.0f, 0.0f);
    // Tie keeps the earlier slot.
    assert(manager.GetNearestFreeAccident(origin, false) ==
           &manager.m_accidents[5]);
    assert(manager.ComputeNoOfFreeAccidents() == 3);

    // Except-this-one skips the nearest; the tied slot wins.
    assert(manager.GetNearestFreeAccidentExceptThisOne(
               origin, &manager.m_accidents[5], false) ==
           &manager.m_accidents[9]);
    // A null except-pointer skips nothing.
    assert(manager.GetNearestFreeAccidentExceptThisOne(
               origin, nullptr, false) ==
           &manager.m_accidents[5]);

    // bRemoveHead filter only applies when the bool is true.
    near.SetPedFlags(kRemoveHead);
    assert(manager.GetNearestFreeAccident(origin, false) ==
           &manager.m_accidents[5]);
    assert(manager.GetNearestFreeAccident(origin, true) ==
           &manager.m_accidents[9]);
    near.SetPedFlags(0);

    // Dealt-with / healed / in-water slots are not free.
    manager.m_accidents[5].m_bBeingDealtWith = true;
    manager.m_accidents[9].m_bHealed = true;
    far.SetInWater(true);
    assert(manager.GetNearestFreeAccident(origin, false) ==
           nullptr);
    assert(manager.ComputeNoOfFreeAccidents() == 0);
    manager.m_accidents[5].m_bBeingDealtWith = false;
    manager.m_accidents[9].m_bHealed = false;
    far.SetInWater(false);

    // Matrix position (matrix+0x30) beats the transform.
    alignas(8) char matrix[0x40];
    std::memset(matrix, 0, sizeof(matrix));
    float mx = 1.0f, my = 0.0f, mz = 0.0f; // dist2 1
    std::memcpy(matrix + 0x30, &mx, 4);
    std::memcpy(matrix + 0x34, &my, 4);
    std::memcpy(matrix + 0x38, &mz, 4);
    far.Put<const char*>(0x18, matrix);
    assert(manager.GetNearestFreeAccident(origin, false) ==
           &manager.m_accidents[2]);
    far.Put<const char*>(0x18, nullptr);

    // NaN query distance never beats FLT_MAX.
    const CVector nanPos(NAN, 0.0f, 0.0f);
    assert(manager.GetNearestFreeAccident(nanPos, false) ==
           nullptr);
}

void TestReport() {
    CAccidentManager manager;
    RawPed ped, other;
    ped.SetPedFlags(kAllowMedics);
    other.SetPedFlags(kAllowMedics);

    // CharCreatedBy == 2 is ignored even with the flag set.
    ped.Put<uint8>(0x548, 2);
    manager.ReportAccident(ped.Get());
    assert(manager.m_accidents[0].m_pInjuredPed == nullptr);
    assert(g_registerCalls == 0);
    ped.Put<uint8>(0x548, 1);

    // Without bAllowMedicsToReviveMe it is ignored too.
    ped.SetPedFlags(0);
    manager.ReportAccident(ped.Get());
    assert(manager.m_accidents[0].m_pInjuredPed == nullptr);
    assert(g_registerCalls == 0);
    ped.SetPedFlags(kAllowMedics);

    // First empty slot, bools cleared, reference registered
    // against the slot's ped pointer.
    manager.m_accidents[0].m_bBeingDealtWith = true;
    manager.m_accidents[0].m_bHealed = true;
    manager.ReportAccident(ped.Get());
    assert(manager.m_accidents[0].m_pInjuredPed == ped.Get());
    assert(!manager.m_accidents[0].m_bBeingDealtWith);
    assert(!manager.m_accidents[0].m_bHealed);
    assert(g_registerCalls == 1);
    assert(g_registerEntity == ped.Get());
    assert(g_registerRef == reinterpret_cast<void**>(
                                &manager.m_accidents[0]
                                     .m_pInjuredPed));

    // Duplicate report is ignored.
    manager.ReportAccident(ped.Get());
    assert(manager.m_accidents[1].m_pInjuredPed == nullptr);
    assert(g_registerCalls == 1);

    // Duplicate in a later slot blocks reporting even though an
    // earlier slot is empty.
    manager.m_accidents[0].m_pInjuredPed = nullptr;
    manager.m_accidents[7].m_pInjuredPed = other.Get();
    manager.ReportAccident(other.Get());
    assert(manager.m_accidents[0].m_pInjuredPed == nullptr);
    assert(g_registerCalls == 1);

    // A fresh ped takes the first empty slot.
    manager.ReportAccident(ped.Get());
    assert(manager.m_accidents[0].m_pInjuredPed == ped.Get());
    assert(g_registerCalls == 2);

    // Full manager: no-op, no registration.
    RawPed filler, extra;
    filler.SetPedFlags(kAllowMedics);
    extra.SetPedFlags(kAllowMedics);
    for (auto& accident : manager.m_accidents)
        if (!accident.m_pInjuredPed)
            accident.m_pInjuredPed = filler.Get();
    manager.ReportAccident(extra.Get());
    assert(g_registerCalls == 2);
    for (auto& accident : manager.m_accidents)
        assert(accident.m_pInjuredPed != extra.Get());
}

void TestSingleton() {
    CAccidentManager* first = GetAccidentManager();
    assert(first != nullptr);
    assert(GetAccidentManager() == first);
    assert(first->ComputeNoOfFreeAccidents() == 0);
    for (auto& accident : first->m_accidents)
        assert(accident.m_pInjuredPed == nullptr);
}

} // namespace

// --- weak stub (already reversed) -------------------------------
__attribute__((weak)) void StubRegisterReference(void* entity,
                                                 void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegisterReference(void* entity,
                                                 void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}

int main() {
    TestCtorAndIsFree();
    TestNearest();
    TestReport();
    TestSingleton();
    std::printf("test_accident_manager: OK\n");
    return 0;
}
