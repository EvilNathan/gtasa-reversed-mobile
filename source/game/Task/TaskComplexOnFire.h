#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexOnFire — original in Task/TaskBasic.cpp (DWARF
// decl Task/TaskBasic.h:2458, size 0x18, no members of its
// own). All 13 ledger symbols reimplemented in
// TaskComplexOnFire.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 250 (0xFA). CreateFirstSubTask and
// CreateSubTask(911) build a CTaskComplexSmartFleeEntity
// fleeing FindPlayerPed(-1) (scream=false, safeDistance=
// 1000.0f, fleeTime=100000, then the SmartFlee ms_*
// entity-pos defaults); CreateSubTask(217) builds an inline
// CTaskComplexDie (meansOfDeath=0, animGroup=0, animID=15,
// blendDelta=4.0f, animSpeed=0.0f, all flags false,
// fallToDeathDir=0); any other type returns nullptr.
// ControlSubTask extinguishes the ped's fire when the ped is
// in water (CPhysicalFlags bit8, name INFERENSI from
// Core/Physical.h), and while the subtask is the 911 flee it
// says sample 346 (when CLocalisation::PedsOnFire), applies
// fire damage (see ComputeFireDamage) and, if that killed
// the ped and the subtask aborts, registers the kill
// (weapon 18, inflictor = fire+0x18) and returns the 217
// die task. With no fire it instead makes the flee subtask
// abortable (priority 1) and ends (nullptr) iff that
// succeeded.
//
// Quirks kept (TERAMATI): CreateNextSubTask calls the
// subtask's GetTaskType() (no null check), discards the
// result and always returns nullptr; CreateFirstSubTask
// ignores its ped argument; ControlSubTask dereferences
// m_pSubTask and (on the kill path) m_pFire unchecked, and
// returns the original m_pSubTask pointer on every
// non-terminal path; Serialize calls GetTaskType() up to
// three times; the inline die task preserves the upper 5
// bits of the fresh allocation's 0x2C byte.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical copy in TaskManager.h must not be
//   included in the same TU).
// - Events/EventHandler.cpp reaches the ctor through an
//   asm-label extern; point it at this header.
//   tests/collision_stubs.cpp carries a weak inert stub of
//   the ctor that this definition supersedes.
// - CPed/CPedDamageResponse are forward-declared only; the
//   .cpp reaches ped fields by raw offset (each offset
//   noted) and other externals via asm labels with the
//   original mangled names. The inline die subtask gets its
//   vtable pointer from a weak extern reference to the
//   original vtable symbol, so host tests link without
//   stubbing it.

class CPed;
class CPedDamageResponse;

class CTaskComplexOnFire : public CTaskComplex {
public:
    CTaskComplexOnFire(); // 0x5F63C8 (C1/C2)
    ~CTaskComplexOnFire() override; // 0x5F63F8 / D0 0x5F63FC

    CTask* Clone() const override;      // 0x5FC800
    int32 GetTaskType() const override; // 0x5FC83C, returns 250
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5F6420
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5F6508
    CTask* ControlSubTask(CPed* ped) override;     // 0x5F6570
    void Serialize() override;                     // 0x5FC844

    // Static in the original (no this, TERAMATI). No-op when
    // the ped is not damaged by flames (CPhysicalFlags
    // bit19); otherwise runs CPedDamageResponseCalculator
    // with inflictor = m_pFire ? *(fire+0x18) : nullptr,
    // damage = FireDamageMultiplier (ped+0x908) * 500.0f *
    // CTimer::ms_fTimeStep / 1000.0f, weapon 37, piece 3.
    // The response is NOT zeroed here (caller does that).
    static void ComputeFireDamage(CPed* ped,
                                  CPedDamageResponse& response);
    // 0x5F6740

public: // protected in the original (INFERENSI)
    CTask* CreateSubTask(int32 type) const; // 0x5F6444
};
VALIDATE_SIZE(CTaskComplexOnFire, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexOnFire, m_pParent, 0x8);
VALIDATE_OFFSET(CTaskComplexOnFire, m_pSubTask, 0x10);
#pragma GCC diagnostic pop
