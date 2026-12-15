#pragma once

#include "../../core/Types.h"
#include "../Maths/Quaternion.h" // RwV3d
#include "TaskAttack.h"          // CTask/CTaskSimple (canonical)

// CTaskSimpleTriggerLookAt — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:2766, size 0x40, public
// CTaskSimple base). All 11 ledger symbols (9 distinct bodies;
// C1=C2, D1=D2) reimplemented in TaskSimpleTriggerLookAt.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// One-shot task: ProcessPed forwards everything to
// g_ikChainMan.LookAt("TaskTriggerLookAt", ...) and always
// returns true (finished), except it skips the call when the
// entity reference died (m_nonNullEntity set but m_pEntity
// now null). Task type 269 (0x10D).
//
// Quirks kept (TERAMATI):
// - Clone: when m_offsetBoneTag >= 0 and m_pEntity is null,
//   the clone gets m_time=100 and m_offsetBoneTag=-1 instead
//   of the stored values; a negative m_offsetBoneTag clones
//   verbatim even with a null entity.
// - The ctor's last argument is int32 but m_priority is
//   int8 (truncated); ProcessPed/CreateTask sign-extend it
//   back. m_useTorso/m_nonNullEntity are bool8 (uint8 here;
//   bool8 itself is defined in Peds/IKChain.h, not included
//   to keep this header light — same size/ABI/mangling).
// - Serialize writes m_nonNullEntity and CreateTask reads it
//   back, but the value is discarded: the ctor recomputes it
//   from the entity pointer.
// - Serialize only saves a ped-pool reference when the entity
//   type byte (+0x5A & 7) is 3 (ped); any other entity (or
//   null) serializes as -1 and comes back null.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Task.cpp only forward-declares this class's CreateTask
//   through an asm-label external; replace with this header
//   at dedupe.
// - CPed/CEntity/CEvent stay forward-declared (via
//   TaskAttack.h); the .cpp reaches the entity type byte by
//   raw offset and all externals through asm labels.

class CTaskSimpleTriggerLookAt : public CTaskSimple {
public:
    CEntity* m_pEntity;       // 0x10
    int32 m_time;             // 0x18
    int32 m_offsetBoneTag;    // 0x1C
    RwV3d m_offsetPos;        // 0x20
    uint8 m_useTorso;         // 0x2C (DWARF bool8)
    uint8 m_pad2D[3];         // 0x2D
    float m_speed;            // 0x30
    int32 m_blendTime;        // 0x34
    uint8 m_nonNullEntity;    // 0x38 (DWARF bool8)
    int8 m_priority;          // 0x39
    uint8 m_pad3A[6];         // 0x3A

    // Registers the entity reference (if non-null) and sets
    // m_nonNullEntity accordingly. priority is truncated to
    // int8. 0x5F7D8C (C1/C2)
    CTaskSimpleTriggerLookAt(CEntity* entity, int32 time,
                             int32 offsetBoneTag,
                             RwV3d offsetPos, uint8 useTorso,
                             float speed, int32 blendTime,
                             int32 priority);
    // Cleans up the entity reference (if any).
    // 0x5F7E4C (D1/D2) / D0 0x5F7E8C
    ~CTaskSimpleTriggerLookAt() override;

    CTask* Clone() const override;      // 0x5F7ED4
    int32 GetTaskType() const override; // 0x5FCA04, returns 269
    // Always returns true, ignores everything. 0x5F7FA4
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
    // Forwards to g_ikChainMan.LookAt with force=0 unless
    // the entity reference died; always returns true.
    // 0x5F7FAC
    bool ProcessPed(CPed* ped) override;
    void Serialize() override; // 0x5FCA0C

    // Reads back what Serialize wrote (minus the task type,
    // consumed by the caller). 0x585594
    static CTask* CreateTask();
};
VALIDATE_SIZE(CTaskSimpleTriggerLookAt, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleTriggerLookAt, m_pEntity, 0x10);
VALIDATE_OFFSET(CTaskSimpleTriggerLookAt, m_time, 0x18);
VALIDATE_OFFSET(CTaskSimpleTriggerLookAt, m_offsetBoneTag, 0x1C);
VALIDATE_OFFSET(CTaskSimpleTriggerLookAt, m_offsetPos, 0x20);
VALIDATE_OFFSET(CTaskSimpleTriggerLookAt, m_useTorso, 0x2C);
VALIDATE_OFFSET(CTaskSimpleTriggerLookAt, m_speed, 0x30);
VALIDATE_OFFSET(CTaskSimpleTriggerLookAt, m_blendTime, 0x34);
VALIDATE_OFFSET(CTaskSimpleTriggerLookAt, m_nonNullEntity, 0x38);
VALIDATE_OFFSET(CTaskSimpleTriggerLookAt, m_priority, 0x39);
#pragma GCC diagnostic pop
