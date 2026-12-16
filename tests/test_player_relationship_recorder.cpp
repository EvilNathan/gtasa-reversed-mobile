// Host tests for CPlayerRelationshipRecorder
// (source/game/Task/PlayerRelationshipRecorder.cpp).
// Recording fakes for every external; the stub for the
// already-reversed GetActiveTask is weak (attribute in front
// of the out-of-line definition), the unmapped
// CTaskCategories stubs are strong and live only here. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstring>

#include "game/Task/PlayerRelationshipRecorder.h"

namespace {

// Fake state.
void* g_activeTask = nullptr;
const void* g_taskManagerSeen = nullptr;
int g_getActiveCalls = 0;
int g_killCalls = 0, g_followCalls = 0;
// Second bool out-parameter per IsKillPedTask call (it is
// called up to twice); the first bool is always set true by
// the fakes to prove the caller ignores it.
bool g_killSecond[2] = {false, false};
bool g_followSecond = false;
bool g_boolsSeenZeroed = true;

void ResetFakes() {
    g_activeTask = nullptr;
    g_taskManagerSeen = nullptr;
    g_getActiveCalls = g_killCalls = g_followCalls = 0;
    g_killSecond[0] = g_killSecond[1] = false;
    g_followSecond = false;
    g_boolsSeenZeroed = true;
}

// Raw recorder fixture: records at i*0x10, ped +0x00, type
// +0x08 (layout pinned by VALIDATE_* in the header).
struct Raw {
    alignas(16) unsigned char b[0x100];
    Raw() { std::memset(b, 0, sizeof(b)); }
    CPlayerRelationshipRecorder* Rec() {
        return reinterpret_cast<CPlayerRelationshipRecorder*>(b);
    }
    void Set(int i, const void* ped, unsigned type) {
        std::memcpy(b + i * 0x10, &ped, sizeof(ped));
        b[i * 0x10 + 0x8] = static_cast<unsigned char>(type);
    }
    const void* PedAt(int i) const {
        const void* ped;
        std::memcpy(&ped, b + i * 0x10, sizeof(ped));
        return ped;
    }
    unsigned TypeAt(int i) const { return b[i * 0x10 + 0x8]; }
};

// Distinct ped stand-ins; only the Record ped is dereferenced
// (m_pPedIntelligence at +0x538).
alignas(16) unsigned char g_pedRaw[0x600];
alignas(16) unsigned char g_intelligence[0x100];
int g_otherA, g_otherB, g_taskObj;
const CPed* Ped() { return reinterpret_cast<const CPed*>(g_pedRaw); }
const CPed* OtherA() {
    return reinterpret_cast<const CPed*>(&g_otherA);
}
const CPed* OtherB() {
    return reinterpret_cast<const CPed*>(&g_otherB);
}

void ArmPed() {
    std::memset(g_pedRaw, 0, sizeof(g_pedRaw));
    std::memset(g_intelligence, 0, sizeof(g_intelligence));
    void* intelligence = g_intelligence;
    std::memcpy(g_pedRaw + 0x538, &intelligence, sizeof(intelligence));
    g_activeTask = &g_taskObj;
}

} // namespace

// --- weak stub: already reversed elsewhere -------------------
__attribute__((weak)) void* StubGetActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
__attribute__((weak)) void* StubGetActiveTask(
    const void* taskManager) {
    ++g_getActiveCalls;
    g_taskManagerSeen = taskManager;
    return g_activeTask;
}

// --- strong stubs: not yet reversed --------------------------
void StubIsKillPedTask(const void* task, bool& first, bool& second)
    asm("_ZN15CTaskCategories13IsKillPedTaskEPK5CTaskRbS3_");
void StubIsKillPedTask(const void* task, bool& first, bool& second) {
    assert(task == &g_taskObj);
    if (first || second)
        g_boolsSeenZeroed = false;
    first = true; // ignored by the caller, TERAMATI
    second = g_killCalls < 2 ? g_killSecond[g_killCalls] : false;
    ++g_killCalls;
}
void StubIsFollowPedTask(const void* task, bool& first, bool& second)
    asm("_ZN15CTaskCategories15IsFollowPedTaskEPK5CTaskRbS3_");
void StubIsFollowPedTask(const void* task, bool& first, bool& second) {
    assert(task == &g_taskObj);
    if (first || second)
        g_boolsSeenZeroed = false;
    first = true;
    second = g_followSecond;
    ++g_followCalls;
}

// Private ctor/AddRelationship, reached by asm label to pin
// them directly without widening the header's access.
void CallCtor(void* self)
    asm("_ZN27CPlayerRelationshipRecorderC1Ev");
void CallAdd(void* self, const CPed* ped, int type)
    asm("_ZN27CPlayerRelationshipRecorder15AddRelationshipEPK4CPedi");

int main() {
    // Singleton: lazy, stable, starts flushed.
    ResetFakes();
    CPlayerRelationshipRecorder* singleton =
        GetPlayerRelationshipRecorder();
    assert(singleton);
    assert(GetPlayerRelationshipRecorder() == singleton);
    assert(singleton->GetRelationshipWithPlayer(OtherA()) == 0);
    singleton->Flush();

    // Ctor/Flush/dtor zero ped+type only; padding untouched.
    {
        Raw raw;
        std::memset(raw.b, 0xAA, sizeof(raw.b));
        CallCtor(raw.b);
        for (int i = 0; i < 16; ++i) {
            assert(raw.PedAt(i) == nullptr);
            assert(raw.TypeAt(i) == 0);
            assert(raw.b[i * 0x10 + 0x9] == 0xAA);
            assert(raw.b[i * 0x10 + 0xF] == 0xAA);
        }
        raw.Set(3, OtherA(), 9);
        raw.Set(15, OtherB(), 7);
        raw.Rec()->Flush();
        assert(raw.PedAt(3) == nullptr && raw.TypeAt(3) == 0);
        assert(raw.PedAt(15) == nullptr && raw.TypeAt(15) == 0);
        raw.Set(0, OtherA(), 5);
        raw.Rec()->~CPlayerRelationshipRecorder();
        assert(raw.PedAt(0) == nullptr && raw.TypeAt(0) == 0);
    }

    // Get: first match wins, absent is 0, nullptr matches the
    // first empty slot and returns its stale type.
    {
        Raw raw;
        raw.Set(0, OtherA(), 4);
        raw.Set(2, OtherB(), 6);
        raw.Set(5, OtherB(), 8);
        raw.Set(1, nullptr, 42);
        assert(raw.Rec()->GetRelationshipWithPlayer(OtherB()) == 6);
        assert(raw.Rec()->GetRelationshipWithPlayer(Ped()) == 0);
        assert(raw.Rec()->GetRelationshipWithPlayer(nullptr) == 42);
    }

    // Clear: first match only; absent is a no-op; nullptr
    // clears the first empty slot's stale type.
    {
        Raw raw;
        raw.Set(2, OtherB(), 6);
        raw.Set(5, OtherB(), 8);
        raw.Rec()->ClearRelationshipWithPlayer(OtherB());
        assert(raw.PedAt(2) == nullptr && raw.TypeAt(2) == 0);
        assert(raw.PedAt(5) == OtherB() && raw.TypeAt(5) == 8);
        raw.Rec()->ClearRelationshipWithPlayer(Ped());
        assert(raw.PedAt(5) == OtherB() && raw.TypeAt(5) == 8);
        raw.Set(0, nullptr, 42);
        raw.Set(1, nullptr, 43);
        raw.Rec()->ClearRelationshipWithPlayer(nullptr);
        assert(raw.TypeAt(0) == 0 && raw.TypeAt(1) == 43);
    }

    // AddRelationship quirk: empty slot 0 = no write at all;
    // occupied slot 0 = overwritten (type truncated to uint8),
    // other slots untouched.
    {
        Raw raw;
        CallAdd(raw.b, OtherA(), 3);
        assert(raw.PedAt(0) == nullptr && raw.TypeAt(0) == 0);
        raw.Set(0, OtherA(), 4);
        raw.Set(1, OtherB(), 6);
        CallAdd(raw.b, Ped(), 0x103);
        assert(raw.PedAt(0) == Ped() && raw.TypeAt(0) == 3);
        assert(raw.PedAt(1) == OtherB() && raw.TypeAt(1) == 6);
        CallAdd(raw.b, OtherB(), -1);
        assert(raw.PedAt(0) == OtherB() && raw.TypeAt(0) == 255);
    }

    // Record: no active task -> existing record cleared, no
    // category checks, GetActiveTask on intelligence+8.
    {
        Raw raw;
        ResetFakes();
        ArmPed();
        g_activeTask = nullptr;
        raw.Set(0, OtherA(), 4);
        raw.Set(3, Ped(), 9);
        raw.Rec()->RecordRelationshipWithPlayer(Ped());
        assert(raw.PedAt(3) == nullptr && raw.TypeAt(3) == 0);
        assert(raw.PedAt(0) == OtherA() && raw.TypeAt(0) == 4);
        assert(g_getActiveCalls == 1);
        assert(g_taskManagerSeen == g_intelligence + 0x8);
        assert(g_killCalls == 0 && g_followCalls == 0);
    }

    // Record: first kill hit -> type 3 over slot 0, no
    // further checks.
    {
        Raw raw;
        ResetFakes();
        ArmPed();
        g_killSecond[0] = true;
        raw.Set(0, OtherA(), 4);
        raw.Rec()->RecordRelationshipWithPlayer(Ped());
        assert(raw.PedAt(0) == Ped() && raw.TypeAt(0) == 3);
        assert(g_killCalls == 1 && g_followCalls == 0);
        assert(g_boolsSeenZeroed);
    }

    // Record: kill miss, follow hit -> type 3.
    {
        Raw raw;
        ResetFakes();
        ArmPed();
        g_followSecond = true;
        raw.Set(0, OtherA(), 4);
        raw.Rec()->RecordRelationshipWithPlayer(Ped());
        assert(raw.PedAt(0) == Ped() && raw.TypeAt(0) == 3);
        assert(g_killCalls == 1 && g_followCalls == 1);
        assert(g_boolsSeenZeroed);
    }

    // Record: only the second kill check hits -> type 7.
    {
        Raw raw;
        ResetFakes();
        ArmPed();
        g_killSecond[1] = true;
        raw.Set(0, OtherA(), 4);
        raw.Rec()->RecordRelationshipWithPlayer(Ped());
        assert(raw.PedAt(0) == Ped() && raw.TypeAt(0) == 7);
        assert(g_killCalls == 2 && g_followCalls == 1);
        assert(g_boolsSeenZeroed);
    }

    // Record: all miss (first bools true but ignored) ->
    // slot 0 unchanged, kill asked twice, follow once.
    {
        Raw raw;
        ResetFakes();
        ArmPed();
        raw.Set(0, OtherA(), 4);
        raw.Rec()->RecordRelationshipWithPlayer(Ped());
        assert(raw.PedAt(0) == OtherA() && raw.TypeAt(0) == 4);
        assert(g_killCalls == 2 && g_followCalls == 1);
        assert(g_boolsSeenZeroed);
    }

    // Record quirk: slot 0 empty + kill hit -> Add writes
    // nothing, the relationship is lost.
    {
        Raw raw;
        ResetFakes();
        ArmPed();
        g_killSecond[0] = true;
        raw.Rec()->RecordRelationshipWithPlayer(Ped());
        assert(raw.PedAt(0) == nullptr && raw.TypeAt(0) == 0);
        assert(raw.Rec()->GetRelationshipWithPlayer(Ped()) == 0);
    }

    // Record quirk: ped in slot 0 is cleared first, so the
    // Add that follows finds slot 0 empty and writes nothing.
    {
        Raw raw;
        ResetFakes();
        ArmPed();
        g_killSecond[0] = true;
        raw.Set(0, Ped(), 9);
        raw.Rec()->RecordRelationshipWithPlayer(Ped());
        assert(raw.PedAt(0) == nullptr && raw.TypeAt(0) == 0);
    }

    // Record: ped in a later slot, slot 0 occupied by
    // another -> cleared there, written over slot 0.
    {
        Raw raw;
        ResetFakes();
        ArmPed();
        g_killSecond[0] = true;
        raw.Set(0, OtherA(), 4);
        raw.Set(3, Ped(), 9);
        raw.Rec()->RecordRelationshipWithPlayer(Ped());
        assert(raw.PedAt(3) == nullptr && raw.TypeAt(3) == 0);
        assert(raw.PedAt(0) == Ped() && raw.TypeAt(0) == 3);
    }

    std::printf("test_player_relationship_recorder OK\n");
    return 0;
}
