#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexUseClosestFreeScriptedAttractor -- original in
// Task/TaskBasic.cpp (DWARF decl Task/TaskBasic.h:2950,
// size 0x20). All 12 ledger symbols reimplemented in
// TaskComplexUseClosestFreeScriptedAttractor.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 258. CreateFirstSubTask inline-constructs a
// 0x40 CTaskComplexUseEffect (m_iMoveState other than 6/7,
// stored move state forced to 4), CTaskComplexUseEffectRunning
// (6) or CTaskComplexUseEffectSprinting (7) subtask; the
// Run/Sprint subclasses of this class only differ by the
// m_iMoveState they write after this ctor (6/7, TERAMATI in
// their Clone bodies; their own ledger rows are separate).
//
// Quirks kept (TERAMATI): the ctor bool argument is ignored
// and m_iMoveState always starts at 4, so Clone() also
// resets it to 4. CreateNextSubTask always returns nullptr
// and ControlSubTask returns the current subtask unchanged.
// ComputeClosestFreeScriptedEffect builds and destroys a
// CMatrix (SetScale(1.0f)) it never reads, and only updates
// the best distance when the attractor manager reports an
// empty slot, so a closer full effect does not block a
// farther free one. CreateTask is declared in DWARF
// (TaskBasic.h:2973) but has no out-of-line symbol in the
// locked build, so it is declared only (BELUM TERBUKTI
// where it was inlined).
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical copy in TaskManager.h must not be
//   included in the same TU).
// - CEffectUserList has no header of its own yet; DWARF
//   layout below. C2dEffect/CPed are forward-declared only;
//   the .cpp reaches their fields by raw offset (effect
//   position +0x00, stride 0x40; ped matrix +0x18 with
//   position at +0x30, fallback position +0x08, model index
//   int16 +0x32, ped type +0x720) and the
//   CScripted2dEffects statics / other externals via asm
//   labels with the original mangled names. The inline-
//   constructed subtask vtables are weak extern references
//   to the original vtable symbols, so host tests link
//   without stubbing them.

class CPed;
class C2dEffect;

// CEffectUserList (DWARF Renderer/2DEffect.h:536, size
// 0x24). m_bUseList gates the user-type filter in
// ComputeClosestFreeScriptedEffect: a ped passes when its
// model index is in m_userTypes, or when some slot has
// m_userTypes[k] == -2 and m_userTypesByPedType[k] equals
// the ped type (TERAMATI).
class CEffectUserList {
public:
    int32 m_userTypes[4];          // 0x00
    int32 m_userTypesByPedType[4]; // 0x10
    bool m_bUseList;               // 0x20
    uint8 m_pad21[3];              // 0x21
};
VALIDATE_SIZE(CEffectUserList, 0x24);
VALIDATE_OFFSET(CEffectUserList, m_userTypes, 0x0);
VALIDATE_OFFSET(CEffectUserList, m_userTypesByPedType, 0x10);
VALIDATE_OFFSET(CEffectUserList, m_bUseList, 0x20);

class CTaskComplexUseClosestFreeScriptedAttractor
    : public CTaskComplex {
public:
    // The bool is ignored (quirk, TERAMATI); m_iMoveState
    // always starts at 4.
    explicit CTaskComplexUseClosestFreeScriptedAttractor(
        bool); // 0x5F80C8 (C1/C2)
    ~CTaskComplexUseClosestFreeScriptedAttractor()
        override; // 0x5F8100 / D0 0x5F8104

    CTask* Clone() const override;      // 0x5FCD38
    int32 GetTaskType() const override; // 0x5FCD7C, returns 258
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5F8128
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5F8130
    CTask* ControlSubTask(CPed* ped) override;     // 0x5F83E0
    void Serialize() override;                     // 0x5FCD84

    static CTask* CreateTask(); // DWARF only, see header note

    // Closest activated scripted effect with an empty
    // attractor slot passing the user-list filter, or
    // nullptr (0x5F8234).
    C2dEffect* ComputeClosestFreeScriptedEffect(
        const CPed& ped) const;

public: // protected in the original (DWARF)
    int32 m_iMoveState; // 0x18
    uint8 m_pad1C[4];   // 0x1C, untouched by the ctor
};
VALIDATE_SIZE(CTaskComplexUseClosestFreeScriptedAttractor, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexUseClosestFreeScriptedAttractor,
                m_iMoveState, 0x18);
#pragma GCC diagnostic pop
