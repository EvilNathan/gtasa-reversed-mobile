#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexUseAttractor -- original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:1875, size 0x20). All 10
// ledger symbols reimplemented in
// TaskComplexUseAttractor.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 235. CreateFirstSubTask records an interesting
// event (type 3, ped) and switches on the attractor's
// virtual GetType() (slot 0): 0 CTaskSimpleUseAtm (inline
// CTaskSimpleRunAnim base), 1/9
// CTaskComplexSitDownThenIdleThenStandUp, 2
// CTaskComplexWaitForBus, 3/6 CTaskSimpleStandStill, 4
// CTaskComplexWaitForDryWeather, 5
// CTaskComplexUseScriptedBrain, 7
// CTaskComplexUseScriptedAttractor, 8 CTaskComplexSunbathe;
// anything else (unsigned > 9) broadcasts departure and
// returns nullptr. Every CreateFirstSubTask exit clears ped
// flag bit21 at +0x58C (bUseAttractorInstantly, name from
// Peds/Ped.h). CreateNextSubTask adjusts ped money carried
// (uint16 +0x932) for types 0/3, broadcasts departure and
// always returns nullptr. ControlSubTask aborts the subtask
// (priority 0) when the attractor entity is an object
// (entity info byte +0x5A & 7 == 4) with object flag bit10
// at +0x1A5 bit2 (bHasBeenShattered, name from
// Objects/Object.h) set, and returns m_pSubTask either way.
//
// Quirks kept (TERAMATI): the null check on each inline
// subtask allocation sits after fields were already written
// through it, so it can never fire; type 1/9 duration is
// 9999999 when the first rand() roll exceeds 40, otherwise a
// second roll gives 15000..59999, and GetType() is called a
// second time to derive sitOnStep; the sunbathe subtask is
// built with a null towel and its m_SunbatherType (+0x2C)
// and timer pad (+0x2A..0x2B) keep the allocation contents;
// the scripted-brain name is strcpy'd from the attractor's
// 64-byte script name (+0x90) into an 8-byte field; the
// scripted-brain store clear is inlined here (48 entries,
// stride 0x18) instead of calling
// CScriptedBrainTaskStore::Clear; CreateNextSubTask does
// not clear the instantly flag.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical copy in TaskManager.h must not be
//   included in the same TU); CTask/CTaskSimple from
//   TaskAttack.h via it.
// - CPed/CPedAttractor are forward-declared only; the .cpp
//   reaches their fields by raw offset (attractor entity
//   +0x10, script name +0x90; ped flags +0x58C, money
//   +0x932) and other externals via asm labels with the
//   original mangled names. The inline-constructed subtasks
//   get their vtable pointers from weak extern references
//   to the original vtable symbols, so host tests link
//   without stubbing them. PedAttractor.cpp already calls
//   this ctor through an asm label.

class CPed;
class CPedAttractor;

class CTaskComplexUseAttractor : public CTaskComplex {
public:
    explicit CTaskComplexUseAttractor(
        CPedAttractor* attractor); // 0x5F4338 (C1/C2)
    ~CTaskComplexUseAttractor() override; // 0x5F4370 / D0 0x5F4374

    CTask* Clone() const override;      // 0x5FBF98
    int32 GetTaskType() const override; // 0x5FBFE0, returns 235
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5F4398
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5F443C
    CTask* ControlSubTask(CPed* ped) override;     // 0x5F48E4

public: // protected in the original (INFERENSI)
    // Member name INFERENSI from the sibling
    // CTaskComplexUsePairedAttractor (same offset); the
    // DWARF slice for this class carries no member name.
    CPedAttractor* m_pPedAttractor; // 0x18
};
VALIDATE_SIZE(CTaskComplexUseAttractor, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexUseAttractor, m_pPedAttractor, 0x18);
#pragma GCC diagnostic pop
