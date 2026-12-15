#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexGoToAttractor -- original in Task/TaskGoTo.cpp
// (DWARF decl Task/TaskGoTo.h:1406, size 0x40). All 11 ledger
// symbols reimplemented in TaskComplexGoToAttractor.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 915. CreateFirstSubTask builds either a
// CTaskComplexSequence of [CTaskComplexGoToPointAndStandStill
// (903, inline-constructed), CTaskSimpleSlideToCoord (inline-
// constructed)] or, when ped flag qword +0x58C bit21 (byte
// +0x58E bit5; name BELUM TERBUKTI) is set, teleports the ped
// to m_vAttractPos and returns a CTaskSimpleStandStill.
// CreateNextSubTask broadcasts the arrival to the ped
// attractor manager and always returns nullptr.
//
// Quirks kept (TERAMATI): m_iSlot and m_fAttractTime are
// stored and cloned but never read by any function of this
// class (the stand-still time is a literal 0, not
// m_fAttractTime); attractor GetType() == 4 forces move
// state 6 instead of m_iMoveState, and GetType() is called
// even on the teleport path where its result is unused;
// FindZCoorForPed mutates m_vAttractPos in place; the 903
// subtask's inlined SetTarget compares against the
// uninitialised allocation (radius 0.5 / slow-down 2.0 are
// only written when target or slow-down differ, and the
// new-target bit keeps its allocation contents when they do
// not); MakeAbortable dereferences m_pSubTask unchecked;
// the BroadcastArrival result is ignored; CreateNextSubTask
// clears the ped flag bit only when the ped is not the head
// of the attractor queue.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical copy in TaskManager.h must not be
//   included in the same TU); CTask/CTaskSimple from
//   TaskAttack.h via it.
// - CPed/CPedAttractor are forward-declared only; the .cpp
//   reaches ped fields by raw offset and other externals via
//   asm labels with the original mangled names (the complete
//   CPedAttractor is in Peds/PedAttractor.h, not included to
//   avoid its include web). The inline-constructed subtasks
//   get their vtable pointers from weak extern references to
//   the original vtable symbols, so host tests link without
//   stubbing them.

class CPed;
class CPedAttractor;

class CTaskComplexGoToAttractor : public CTaskComplex {
public:
    // Parameter names INFERENSI from the member destinations
    // (TERAMATI stores); DWARF leaves them unnamed.
    CTaskComplexGoToAttractor(CPedAttractor* attractor,
                              const CVector& attractPos,
                              float attractHeading,
                              float attractTime, int32 slot,
                              int32 moveState); // 0x63B164 (C1/C2)
    ~CTaskComplexGoToAttractor() override; // 0x63B1E0 / D0 0x63B1E4

    CTask* Clone() const override;      // 0x63FCDC
    int32 GetTaskType() const override; // 0x63FD54, returns 915
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x63B208
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x63B218
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x63B274
    CTask* ControlSubTask(CPed* ped) override;     // 0x63B454

    // Declared in the original header (DWARF TaskGoTo.h:1430)
    // but only ever inlined -- no ledger symbol, so the body
    // is inline here too (INFERENSI from the name/field).
    const CVector& GetAttractPos() const { return m_vAttractPos; }

public: // protected in the original (DWARF)
    CPedAttractor* m_pAttractor; // 0x18
    CVector m_vAttractPos;       // 0x20
    float m_fAttractHeading;     // 0x2C
    float m_fAttractTime;        // 0x30
    int32 m_iSlot;               // 0x34
    int32 m_iMoveState;          // 0x38
    uint8 m_pad3C[4];            // 0x3C
};
VALIDATE_SIZE(CTaskComplexGoToAttractor, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexGoToAttractor, m_pAttractor, 0x18);
VALIDATE_OFFSET(CTaskComplexGoToAttractor, m_vAttractPos, 0x20);
VALIDATE_OFFSET(CTaskComplexGoToAttractor, m_fAttractHeading,
                0x2C);
VALIDATE_OFFSET(CTaskComplexGoToAttractor, m_fAttractTime, 0x30);
VALIDATE_OFFSET(CTaskComplexGoToAttractor, m_iSlot, 0x34);
VALIDATE_OFFSET(CTaskComplexGoToAttractor, m_iMoveState, 0x38);
#pragma GCC diagnostic pop
