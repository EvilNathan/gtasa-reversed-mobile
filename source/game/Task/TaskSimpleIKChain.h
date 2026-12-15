#pragma once

#include "../../core/Types.h"
#include "../Peds/IKChainManager.h" // IKChain_c, IKChainManager_c,
                                    // g_ikChainMan, RwV3d, bool8
#include "TaskAttack.h"             // CTaskSimple (canonical)

// CTaskSimpleIKChain — original in Task/TaskBasic.cpp (DWARF
// decl Task/TaskBasic.h:2638, size 0x70, public CTaskSimple
// base; members protected in DWARF, public here like the other
// reversed tasks). All 12 ledger symbols (10 distinct bodies;
// C1=C2, D1=D2 — the D1/D2 body at 0x5F70E4 is ICF-shared with
// CTaskSimpleIKLookAt/CTaskSimpleIKPointArm) reimplemented in
// TaskSimpleIKChain.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 264. CreateIKChain is a new virtual (vtable slot
// 11, bool8 return, DWARF). Quirks kept (all TERAMATI):
// - The ctor's name argument is never stored or read, and
//   m_slotID (0x20) is never written by the ctor (nor by
//   Clone); CreateIKChain hardcodes slot 3 and priority 3 and
//   passes an empty name to AddIKChain. m_blend/m_endTime/
//   m_targetBlend/m_targetTime are likewise left uninitialised
//   by the ctor; Clone copies them only when the source has a
//   live IK chain, so a fresh task's first ProcessPed forwards
//   the uninitialised m_blend to IKChain_c::SetBlend.
// - MakeAbortable at priority 2 returns true without changing
//   any state; any other priority BlendOut(250)s and returns
//   false. ped/event are ignored.
// - BlendOut is a no-op once m_isBlendingOut is set; it also
//   rewrites a m_time of -1 (infinite) to 0.
// - ProcessPed returns true (finished) when the entity
//   reference died before the chain was created, and when
//   m_time != -1 and now > m_endTime (signed compare; the
//   chain is removed and m_pIKChain nulled). The blend
//   interpolation divides by (m_targetTime - (now + stepMs))
//   with no zero guard.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - TaskSimpleIKManager.h carries a minimal stand-in
//   definition of this class (only BlendOut declared); it must
//   be replaced by this header at dedupe — including both in
//   one TU will collide.
// - IKChain.h (via IKChainManager.h) defines ListItem_c/List_c
//   (duplicates of Core/Interior.h, Objects/ProcObjects.h);
//   do not include those headers in the same TU.
// - CPed/CEvent are forward-declared only; CEntity is defined
//   in Core/Entity.h, included by the .cpp only.

class CTaskSimpleIKChain : public CTaskSimple {
public:
    int32 m_time;             // 0x10, -1 = infinite
    int32 m_blendTime;        // 0x14
    IKChain_c* m_pIKChain;    // 0x18
    int16 m_slotID;           // 0x20, never written (quirk)
    int16 m_pivotBoneTag;     // 0x22
    int16 m_effectorBoneTag;  // 0x24
    uint16 m_pad26;           // 0x26
    RwV3d m_effectorVec;      // 0x28
    uint32 m_pad34;           // 0x34
    CEntity* m_pEntity;       // 0x38
    int32 m_offsetBoneTag;    // 0x40
    RwV3d m_offsetPos;        // 0x44
    float m_speed;            // 0x50
    bool8 m_nonNullEntity;    // 0x54
    uint8 m_pad55[3];         // 0x55
    float m_blend;            // 0x58, uninitialised by ctor
    int32 m_endTime;          // 0x5C, uninitialised by ctor
    float m_targetBlend;      // 0x60, uninitialised by ctor
    int32 m_targetTime;       // 0x64, uninitialised by ctor
    int32 m_isBlendingOut;    // 0x68
    uint32 m_pad6C;           // 0x6C

    // name is unused (TERAMATI). effectorBoneTag/pivotBoneTag
    // are truncated to int16. A non-null entity is registered
    // (RegisterReference(&m_pEntity)) and m_nonNullEntity set.
    // 0x5F6FFC (C1/C2)
    CTaskSimpleIKChain(char* name, int32 effectorBoneTag,
                       RwV3d effectorVec, int32 pivotBoneTag,
                       CEntity* entity, int32 offsetBoneTag,
                       RwV3d offsetPos, float speed, int32 time,
                       int32 blendTime);
    // Removes the IK chain (if any) and cleans up the entity
    // reference (if any). 0x5F70E4 (D1/D2) / D0 0x5F7138
    ~CTaskSimpleIKChain() override;

    CTask* Clone() const override;      // 0x5F7194
    int32 GetTaskType() const override; // 0x5F9FF8, returns 264
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5F72B4
    bool ProcessPed(CPed* ped) override;              // 0x5F7398
    // Slot 11. Adds a chain via g_ikChainMan with hardcoded
    // name "", slot 3, priority 3 (TERAMATI); returns whether
    // a chain was created. 0x5F7314
    virtual bool8 CreateIKChain(CPed* ped);

    // No-op if already blending out; otherwise m_time -1 -> 0,
    // m_isBlendingOut = 1, m_endTime = now + time. 0x5F6FA0
    void BlendOut(int32 time);
    IKChain_c* GetIKChain(); // 0x5F7390
};
VALIDATE_SIZE(CTaskSimpleIKChain, 0x70);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleIKChain, m_time, 0x10);
VALIDATE_OFFSET(CTaskSimpleIKChain, m_blendTime, 0x14);
VALIDATE_OFFSET(CTaskSimpleIKChain, m_pIKChain, 0x18);
VALIDATE_OFFSET(CTaskSimpleIKChain, m_slotID, 0x20);
VALIDATE_OFFSET(CTaskSimpleIKChain, m_pivotBoneTag, 0x22);
VALIDATE_OFFSET(CTaskSimpleIKChain, m_effectorBoneTag, 0x24);
VALIDATE_OFFSET(CTaskSimpleIKChain, m_effectorVec, 0x28);
VALIDATE_OFFSET(CTaskSimpleIKChain, m_pEntity, 0x38);
VALIDATE_OFFSET(CTaskSimpleIKChain, m_offsetBoneTag, 0x40);
VALIDATE_OFFSET(CTaskSimpleIKChain, m_offsetPos, 0x44);
VALIDATE_OFFSET(CTaskSimpleIKChain, m_speed, 0x50);
VALIDATE_OFFSET(CTaskSimpleIKChain, m_nonNullEntity, 0x54);
VALIDATE_OFFSET(CTaskSimpleIKChain, m_blend, 0x58);
VALIDATE_OFFSET(CTaskSimpleIKChain, m_endTime, 0x5C);
VALIDATE_OFFSET(CTaskSimpleIKChain, m_targetBlend, 0x60);
VALIDATE_OFFSET(CTaskSimpleIKChain, m_targetTime, 0x64);
VALIDATE_OFFSET(CTaskSimpleIKChain, m_isBlendingOut, 0x68);
#pragma GCC diagnostic pop
