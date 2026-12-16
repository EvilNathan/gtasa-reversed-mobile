#pragma once

#include "../../core/Types.h"
#include "TaskSimpleIKChain.h" // CTaskSimpleIKChain (canonical),
                               // IKChain_c, g_ikChainMan, RwV3d,
                               // bool8

// CTaskSimpleIKPointArm — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:2733, size 0x70, public
// CTaskSimpleIKChain base). All 10 ledger symbols (8 distinct
// bodies; C1=C2, D1=D2 — the D1/D2 body at 0x5F70E4 is
// ICF-shared with CTaskSimpleIKChain/CTaskSimpleIKLookAt)
// reimplemented in TaskSimpleIKPointArm.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 272. CreateIKChain overrides vtable slot 11;
// MakeAbortable/ProcessPed/BlendOut/GetIKChain are the
// inherited CTaskSimpleIKChain bodies (vtable relocations
// TERAMATI at 0x835600). The one own member reuses the base
// tail padding: m_armId (int32, 0x6C).
//
// Quirks kept (all TERAMATI):
// - idString is never stored or read (ctor and
//   UpdatePointArmInfo). The ctor hardcodes m_time = 999999
//   (not -1), effector bone 0x18 when armId == 0 else 0x22,
//   effector vector (0.05, 0, 0), and zeroes m_blend
//   (unlike the base ctor); m_slotID, m_pivotBoneTag,
//   m_endTime, m_targetBlend and m_targetTime are left
//   uninitialised. Clone resets m_time to 999999 and copies
//   blend/end/target only when the source has a live IK
//   chain (the pivot tag is NOT copied, unlike LookAt);
//   otherwise the clone's m_blend is 0 and the rest stays
//   uninitialised. m_isBlendingOut resets to 0 in Clone.
// - UpdatePointArmInfo never writes m_armId or m_time; it
//   sets m_endTime = now + 999999, m_targetBlend = 1,
//   m_targetTime = now + blendTime and clears
//   m_isBlendingOut, whether or not a chain exists.
// - CreateIKChain stores pivot bone 4, then AddIKChain with
//   hardcoded name "", slot 1 when m_armId == 0 else 2, and
//   priority 3. No ClampLimits call (unlike LookAt).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - TaskSimpleIKChain.h declares an explicit m_pad6C, so its
//   non-virtual size is 0x70 and m_armId cannot be declared
//   as a member here without pushing it to 0x70 (size 0x78).
//   It is reached by raw offset in the .cpp (overlay layout
//   validated below). Dedupe: drop m_pad6C from
//   TaskSimpleIKChain.h and declare the member normally.
// - The base header declares no default ctor, so the ctor
//   below routes through the 10-argument base ctor with
//   pivot 4. The original inlines the base default ctor and
//   leaves m_pivotBoneTag uninitialised until CreateIKChain
//   stores 4 (its only reader passes the literal 4 to
//   AddIKChain, and Clone never copies it); every other
//   field matches. Dedupe: declare the base default ctor
//   and restore the uninitialised pivot.
// - IKChainManager.cpp reaches the ctor/UpdatePointArmInfo
//   through asm labels; switch it to this header at dedupe.
//   tests/collision_stubs.cpp has weak stubs of those two
//   symbols that the real definitions supersede. Do not
//   include TaskManager.h or TaskSimpleIKManager.h in the
//   same TU as this header (the latter carries a stand-in
//   CTaskSimpleIKChain).

class CTaskSimpleIKPointArm : public CTaskSimpleIKChain {
public:
    // int32 m_armId; // 0x6C, see conflict note above

    // idString unused. 0x5F7988 (C1/C2)
    CTaskSimpleIKPointArm(char* idString, int32 armId,
                          CEntity* pEntity,
                          int32 offsetBoneTag, RwV3d offsetPos,
                          float speed, int32 blendTime);
    // Inherited body: removes the IK chain (if any) and
    // cleans up the entity reference (if any).
    // 0x5F70E4 (D1/D2) / D0 0x5F7A74
    ~CTaskSimpleIKPointArm() override;

    CTask* Clone() const override;      // 0x5F7AD0
    int32 GetTaskType() const override; // 0x5FC9FC, returns 272
    // Slot 11. 0x5F7BE4
    bool8 CreateIKChain(CPed* ped) override;

    // idString unused; m_armId/m_time untouched (quirk).
    // Retargets the entity reference and, if a chain exists,
    // forwards UpdateEntity/UpdateOffset/UpdateTarget(1)
    // to it. 0x5F7C74
    void UpdatePointArmInfo(char* idString, CEntity* pEntity,
                            int32 offsetBoneTag,
                            RwV3d offsetPos, float speed,
                            int32 blendTime);
    CEntity* GetPointAtEntity(); // 0x5F7D84, returns m_pEntity
};
VALIDATE_SIZE(CTaskSimpleIKPointArm, 0x70);

// Overlay of the own member in the base tail padding (see
// conflict note); validates the DWARF offset.
struct CTaskSimpleIKPointArmTail {
    uint8 m_pad00[0x6C];
    int32 m_armId; // 0x6C
};
VALIDATE_SIZE(CTaskSimpleIKPointArmTail, 0x70);
VALIDATE_OFFSET(CTaskSimpleIKPointArmTail, m_armId, 0x6C);
