#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskComplexStareAtPed — original in Task/TaskGangs.cpp
// (DWARF decl Task/TaskGangs.h:426, size 0x40). All 10 ledger
// symbols (8 unique addresses; C1/C2 and D1/D2 share) are
// reimplemented in TaskComplexStareAtPed.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 257 (0x101). A gang member stares at m_pPed for
// m_timeout ms: CreateFirstSubTask arms m_timer and stands
// still for a random 500..1499 ms; CreateNextSubTask then
// alternates stand-still (when the finished subtask type is
// 920) with turn-to-face-entity. ControlSubTask keeps the
// "gangs" anim block referenced while the player is slow /
// streaming is not busy, drives the IK look-at, and very
// rarely (rand roll == 50 of 0..99) plays a gang ambient anim
// (group 52, anim 279..286) as secondary task slot 4.
//
// Quirks kept (TERAMATI):
// - The destructor releases the anim block and the ped
//   reference but never aborts the IK look-at.
// - ControlSubTask returns nullptr (ending the subtask) and
//   aborts the look-at whenever the anim block is not
//   referenced, the group/leader is missing, or the leader is
//   more than 8.0 from m_pPed — including right after the
//   first LookAt call when anims failed to load.
// - CreateFirstSubTask sets m_timer.m_bIsActive but does not
//   clear m_bIsStopped; a stopped timer is restarted (start =
//   now, stopped cleared) inside ControlSubTask's out-of-time
//   check instead.
// - GetLeader is called twice in the ambient-anim gate; the
//   first result is only null-checked, the second one's
//   position is used.
// - Clone passes the remaining time (start + duration - now)
//   as the new timeout when the timer is active, even if that
//   is already negative.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU).
// - CPed/CPedGroup are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.

class CPed;
class CPedGroup;

class CTaskComplexStareAtPed : public CTaskComplex {
public:
    // m_pPed is only stored (and reference-registered) when
    // IsEntityPointerValid(ped) passes, else nullptr
    // (TERAMATI). Timer/flag padding bytes are left as
    // whatever the allocation contained (quirk, TERAMATI).
    CTaskComplexStareAtPed(CPedGroup* pedGroup, CPed* ped,
                           int32 timeout); // 0x62D83C
    ~CTaskComplexStareAtPed() override;    // 0x62D8B8 / D0 0x62D914

    CTask* Clone() const override;       // 0x62D978
    int32 GetTaskType() const override;  // 0x63124C, returns 257
    // ped argument is never read (TERAMATI); m_pSubTask is
    // dereferenced unconditionally (quirk, TERAMATI).
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x62DA24
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x62DAD8
    CTask* ControlSubTask(CPed* ped) override;     // 0x62DB5C

public: // protected in the original (DWARF)
    CPedGroup* m_pPedGroup;   // 0x18
    CPed* m_pPed;             // 0x20
    int32 m_timeout;          // 0x28
    CTaskTimer m_timer;       // 0x2C
    uint8 m_lookInitialised;  // 0x38 (bool8)
    uint8 m_animsReferenced;  // 0x39 (bool8)
    uint8 m_pad3A[6];         // 0x3A
};
VALIDATE_SIZE(CTaskComplexStareAtPed, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexStareAtPed, m_pPedGroup, 0x18);
VALIDATE_OFFSET(CTaskComplexStareAtPed, m_pPed, 0x20);
VALIDATE_OFFSET(CTaskComplexStareAtPed, m_timeout, 0x28);
VALIDATE_OFFSET(CTaskComplexStareAtPed, m_timer, 0x2C);
VALIDATE_OFFSET(CTaskComplexStareAtPed, m_lookInitialised, 0x38);
VALIDATE_OFFSET(CTaskComplexStareAtPed, m_animsReferenced, 0x39);
#pragma GCC diagnostic pop
