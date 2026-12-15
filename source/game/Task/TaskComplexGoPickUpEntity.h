#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via TaskAttack.h: CTask)

// CTaskComplexGoPickUpEntity — original in Task/TaskSecondary.cpp
// (DWARF decl Task/TaskSecondary.h:501, size 0x48). All 12
// ledger symbols reimplemented in
// TaskComplexGoPickUpEntity.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI. DWARF carries no member DIEs for
// this class in the locked build, so member names are
// INFERENSI from use; offsets/types are TERAMATI.
//
// GetTaskType returns 310 (0x136). CreateFirstSubTask orients
// the entity, computes m_vecOffset/m_vecTarget from its col
// model bounds and returns a go-to-point-and-stand-still task
// (type 903); CreateNextSubTask then creates achieve-heading
// (902), the inline pick-up task (308) and finally installs a
// hold task (307) as secondary task 4. ControlSubTask loads
// the anim block, aborts the go-to task on player input /
// MAX_GOTO_TIME and the pick-up task after MAX_PICKUP_TIME.
//
// Quirks kept (TERAMATI): both vectors start at the sentinel
// (-999, 0, 0); the inline hold/pick-up construction leaves
// heading offset (+0x28) and anim flags (+0x34) unwritten;
// the dot-product mix in CreateFirstSubTask (see .cpp) is
// reproduced literally; timer compares are unsigned.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer/CPointRoute come from
//   TaskComplexFollowNodeRoute.h (which also pulls
//   Core/PathFind.h); do not include TaskManager.h in the
//   same TU. CEntity/CPed are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted)
//   and other externals via asm labels with the original
//   mangled names. The inline-constructed hold/pick-up tasks
//   get vtable pointers from weak extern references to the
//   original vtable symbols.

class CEntity;
class CPed;

class CTaskComplexGoPickUpEntity : public CTaskComplex {
public:
    static int32 MAX_GOTO_TIME;   // 0x88CEC4, 5000
    static int32 MAX_PICKUP_TIME; // 0x88CEC8, 8000

    CEntity* m_pEntity;      // 0x18
    CVector m_vecOffset;     // 0x20, attach offset for hold/pick-up
    CVector m_vecTarget;     // 0x2C, local pick-up target offset
    int32 m_nStartTime;      // 0x38, CTimer ms at (re)start
    AssocGroupId m_nAnimGroup; // 0x3C
    bool m_bAnimBlockRef;    // 0x40, AddAnimBlockRef done
    uint8 m_pad41[7];        // 0x41

    CTaskComplexGoPickUpEntity(CEntity* entity,
                               AssocGroupId animGroup); // 0x65FEC0
    ~CTaskComplexGoPickUpEntity() override; // 0x65FF30 / D0 0x65FFA8

    CTask* Clone() const override;      // 0x661D84
    int32 GetTaskType() const override; // 0x661E04, returns 310
    void Serialize() override;          // 0x661E0C
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x66039C
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x660028
    CTask* ControlSubTask(CPed* ped) override;     // 0x660670

    static CTask* CreateTask(); // 0x585B24
};
VALIDATE_SIZE(CTaskComplexGoPickUpEntity, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexGoPickUpEntity, m_pEntity, 0x18);
VALIDATE_OFFSET(CTaskComplexGoPickUpEntity, m_vecOffset, 0x20);
VALIDATE_OFFSET(CTaskComplexGoPickUpEntity, m_vecTarget, 0x2C);
VALIDATE_OFFSET(CTaskComplexGoPickUpEntity, m_nStartTime, 0x38);
VALIDATE_OFFSET(CTaskComplexGoPickUpEntity, m_nAnimGroup, 0x3C);
VALIDATE_OFFSET(CTaskComplexGoPickUpEntity, m_bAnimBlockRef, 0x40);
#pragma GCC diagnostic pop
