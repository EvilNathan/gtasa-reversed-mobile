#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector (m_vecTargetPos)
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex
                                        // (via TaskAttack.h: CTask)

// CTaskComplexDestroyCarMelee — original in
// Task/TaskAttack.cpp (DWARF decl Task/TaskAttack.h:1096,
// size 0x48). All 13 ledger symbols (11 unique addresses:
// ctor C1/C2 and dtor D1/D2 share bodies) reimplemented in
// TaskComplexDestroyCarMelee.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1004. Subtask types created here: 202 pause
// (inline ctor, after a stack stand-still is processed),
// 903 go to point and stand still (real ctor), 907 seek
// entity (inline ctor), 1019 fighting control (inline
// ctor), 1302 (nullptr). CreateNextSubTask also reacts to
// 202/903/907/1019; ControlSubTask to 903/907/1019;
// anything else ends the task (CreateNext) or is kept
// unchanged (Control).
//
// Quirks kept (TERAMATI): m_fAttackAngle is NOT
// initialised by the ctor (bytes 0x38..0x3B stay allocation
// garbage; Clone does not copy it either, only the target
// survives); CreateFirstSubTask computes the weapon info
// (skill hardcoded 1) and discards it; MakeAbortable with
// a priority other than 1/2 sets m_bAbortAtLeisure and
// fails, and at priority 1 refuses (without setting it)
// for event types 1 (vehicle moving towards the ped, see
// .cpp) and 56 naming the target vehicle — the event type
// is queried twice on the type-1 path; the arrive-range
// distance test is <= in CreateFirst, < in CreateNext
// (903) and >= (keep subtask) in Control (903/907), so
// exact equality fights in one and waits in another;
// CreateNext for 202/1019 with ped flag +0x586 bit5 clear
// seeks unconditionally (no distance test), while with
// the bit set it pauses until 3001 ms elapsed since
// m_pauseTimer and then ends; ControlSubTask dereferences
// the target vehicle (health +0x634) with no null check
// and switches subtasks with no MakeAbortable check;
// m_pauseTimer is reset to -1 by CreateSubTask types
// 903/907/1019/1302 but left untouched by 202 (which
// stamps it when it was -1) and by unknown types.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h;
//   the identical copy in TaskManager.h must not be
//   included in the same TU.
// - TaskComplexDestroyCar.cpp builds this class inline
//   field by field with a weak extern reference to its
//   vtable; replace that with this header/ctor at dedupe.
// - CPed/CVehicle/CEvent are forward-declared only; the
//   .cpp reaches their fields by raw offset (each offset
//   noted) and other externals via asm labels with the
//   original mangled names. The inline-built subtasks
//   (202/907/1019) get their vtable pointers from weak
//   extern references to the original vtable symbols, so
//   host tests link without stubbing them.

class CPed;
class CVehicle;
class CEvent;

class CTaskComplexDestroyCarMelee : public CTaskComplex {
public:
    // Registers a reference on targetVehicle when
    // non-null. m_nLastAttackTime starts at 0 (unlike the
    // kill-ped melee task), m_pauseTimer at -1, and
    // m_fAttackAngle is left uninitialised (quirk).
    CTaskComplexDestroyCarMelee(CVehicle* targetVehicle);
    // 0x5EA1C8 (C1/C2)
    ~CTaskComplexDestroyCarMelee() override;
    // 0x5EA22C / D0 0x5EA26C

    // Only the target survives the clone (TERAMATI).
    CTask* Clone() const override;      // 0x5EF224
    int32 GetTaskType() const override; // 0x5EF290, 1004
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
    // 0x5EA2B4
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5EA87C
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5EA460
    CTask* ControlSubTask(CPed* ped) override;     // 0x5EAC1C

    // m_vecTargetPos = vehicle position; attack and
    // arrive range = collision bounding radius (model
    // info col model +0x24, INFERENSI) + 0.35f; attack
    // angle = atan2f(-(pedY - targetY), pedX - targetX).
    // No null check on the vehicle (TERAMATI).
    void CalculateSearchPositionAndRanges(CPed* ped);
    // 0x5EA5C4

    // Declared in DWARF (TaskAttack.h:1120) but no ledger
    // symbol: always inlined in the original; body
    // INFERENSI from the name/field.
    CVehicle* GetVehicle() { return m_pTargetVehicle; }

public: // protected in the original (DWARF)
    bool m_bAbortAtLeisure;      // 0x18
    bool m_bNewTarget;           // 0x19
    uint8 m_pad1A[6];            // 0x1A
    CVehicle* m_pTargetVehicle;  // 0x20
    CVector m_vecTargetPos;      // 0x28
    float m_fAttackRange;        // 0x34
    float m_fAttackAngle;        // 0x38, uninitialised by ctor
    float m_fArriveRange;        // 0x3C
    uint32 m_nLastAttackTime;    // 0x40
    int32 m_pauseTimer;          // 0x44

protected:
    CTask* CreateSubTask(int32 type, CPed* ped); // 0x5EA664
};
VALIDATE_SIZE(CTaskComplexDestroyCarMelee, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexDestroyCarMelee,
                m_bAbortAtLeisure, 0x18);
VALIDATE_OFFSET(CTaskComplexDestroyCarMelee, m_bNewTarget,
                0x19);
VALIDATE_OFFSET(CTaskComplexDestroyCarMelee,
                m_pTargetVehicle, 0x20);
VALIDATE_OFFSET(CTaskComplexDestroyCarMelee, m_vecTargetPos,
                0x28);
VALIDATE_OFFSET(CTaskComplexDestroyCarMelee, m_fAttackRange,
                0x34);
VALIDATE_OFFSET(CTaskComplexDestroyCarMelee, m_fAttackAngle,
                0x38);
VALIDATE_OFFSET(CTaskComplexDestroyCarMelee, m_fArriveRange,
                0x3C);
VALIDATE_OFFSET(CTaskComplexDestroyCarMelee,
                m_nLastAttackTime, 0x40);
VALIDATE_OFFSET(CTaskComplexDestroyCarMelee, m_pauseTimer,
                0x44);
#pragma GCC diagnostic pop
