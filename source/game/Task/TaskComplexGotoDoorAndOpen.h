#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskComplexGotoDoorAndOpen — original in Task/TaskGoTo.cpp
// (DWARF decl Task/TaskGoTo.h:1820, size 0x48). All 13 ledger
// symbols reimplemented in TaskComplexGotoDoorAndOpen.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
// DWARF carries no member list, so member names are
// INFERENSI; offsets/types/sizes are TERAMATI.
//
// Task type 932 (0x3A4). Two forms: constructed with a door
// CObject* (flag bit0 set, reference registered), or with two
// points (approach point + through-door point, no door).
// CreateFirstSubTask starts a 1000 ms timer, posts a
// CEventAreaCodes to the global event group, and creates a
// CTaskSimpleGoToPoint (900, inline ctor, move state 4)
// towards the approach point (radius 0.35) or, doorless,
// straight to the through-door point (radius 0.5, bit1 set).
// CreateNextSubTask (subtask type 900, bit1 clear) queues a
// CTaskSimpleRunAnim secondary task (group 0, anim 153,
// blend 8.0) if slot 4 is free and sends the ped to the
// through-door point (radius 0.2, bit1 set). ControlSubTask
// aborts the subtask when the timer expires, or when the
// door reference was cleaned up (door null but bit0 set).
// For a player ped the pad halfword at +0x110 gains bit3 at
// CreateFirst, at the CreateNext finish and at a successful
// ControlSubTask abort (bit3 of m_nFlags also set, but only
// in CreateFirst — TERAMATI).
//
// Quirks kept (TERAMATI): the door ctor leaves both vectors
// untouched (here CVector's default member initialisers zero
// them — a deviation, they are overwritten by CreateFirst
// before any read); both ctors preserve the upper nibble of
// the fresh flags byte, and the point ctor also preserves
// bit2; Clone re-runs the matching ctor, so a door clone
// loses the computed points/timer/flags bits1-3 and a point
// clone keeps only the two points; CreateFirst sets the
// timer active/start/duration but never clears m_bIsStopped;
// the door matrix right/forward vectors are dereferenced
// with no null check (only the position has the +0x08
// fallback); MakeAbortable/CreateNextSubTask/ControlSubTask
// dereference m_pSubTask with no null check; the door dword
// at +0x64 has bits 3 then 2 cleared (two separate RMWs)
// when bit3 was set, and m_nFlags bit2 is set.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h; the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same
//   TU. CTask/CTaskSimple come from TaskAttack.h via it.
// - CPed/CObject/CEvent are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted)
//   and other externals via asm labels with the original
//   mangled names. The inline-constructed go-to-point
//   subtask gets its vtable pointers from weak extern
//   references to the original vtable symbols, so host tests
//   link without stubbing them.

class CPed;
class CObject;
class CEvent;

class CTaskComplexGotoDoorAndOpen : public CTaskComplex {
public:
    explicit CTaskComplexGotoDoorAndOpen(CObject* door);
    // 0x63CC1C (C1/C2)
    CTaskComplexGotoDoorAndOpen(const CVector& approachPos,
                                const CVector& throughPos);
    // 0x63CC84 (C1/C2)
    ~CTaskComplexGotoDoorAndOpen() override;
    // 0x63CD00 / D0 0x63CD40

    CTask* Clone() const override;      // 0x63CDA8
    int32 GetTaskType() const override; // 0x6403F8, 932
    // priority != 2 returns false; otherwise forwards to
    // m_pSubTask with no null check (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x63CD88
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x63D10C
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x63CE84
    CTask* ControlSubTask(CPed* ped) override;        // 0x63D248

public: // protected in the original (INFERENSI)
    CObject* m_pDoor;       // 0x18
    // Unions so the door ctor does not default-initialise
    // (zero) the vectors: r7 device A/B diff @0x20 showed the
    // original leaves both untouched in the door form.
    union {
        CVector m_vecApproach;  // 0x20, first go-to target
    };
    union {
        CVector m_vecThrough;   // 0x2C, through-door target
    };
    CTaskTimer m_timer;     // 0x38, 1000 ms
    uint8 m_bHasDoor : 1;        // 0x44 bit0
    uint8 m_bGoingThrough : 1;   // bit1
    uint8 m_bDoorFlag : 1;       // bit2, door +0x64 bit3 was set
    uint8 m_bPlayerPad : 1;      // bit3
    uint8 m_pad45[3];            // 0x45
};
VALIDATE_SIZE(CTaskComplexGotoDoorAndOpen, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexGotoDoorAndOpen, m_pDoor, 0x18);
VALIDATE_OFFSET(CTaskComplexGotoDoorAndOpen, m_vecApproach, 0x20);
VALIDATE_OFFSET(CTaskComplexGotoDoorAndOpen, m_vecThrough, 0x2C);
VALIDATE_OFFSET(CTaskComplexGotoDoorAndOpen, m_timer, 0x38);
VALIDATE_OFFSET(CTaskComplexGotoDoorAndOpen, m_pad45, 0x45);
#pragma GCC diagnostic pop
