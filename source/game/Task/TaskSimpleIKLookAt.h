#pragma once

#include "../../core/Types.h"
#include "TaskSimpleIKChain.h" // CTaskSimpleIKChain (canonical),
                               // IKChain_c, g_ikChainMan, RwV3d,
                               // bool8, CVector

// CTaskSimpleIKLookAt — original in Task/TaskBasic.cpp (DWARF
// decl Task/TaskBasic.h:2700, size 0x70, public
// CTaskSimpleIKChain base). All 11 ledger symbols (9 distinct
// bodies; C1=C2, D1=D2 — the D1/D2 body at 0x5F70E4 is
// ICF-shared with CTaskSimpleIKChain/CTaskSimpleIKPointArm)
// reimplemented in TaskSimpleIKLookAt.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 266. CreateIKChain overrides vtable slot 11;
// MakeAbortable/ProcessPed/BlendOut/GetIKChain are the
// inherited CTaskSimpleIKChain bodies (vtable relocations
// TERAMATI at 0x835590). The two own members reuse the base
// tail padding: m_useTorso (bool8, 0x6C) and m_priority
// (int8, 0x6D); 0x6E..0x6F is padding.
//
// Quirks kept (all TERAMATI):
// - idString is never stored or read (ctor and
//   UpdateLookAtInfo); UpdateLookAtInfo also ignores ped and
//   never writes m_priority (its priority argument is not
//   even loaded), so an existing task keeps its ctor
//   priority. m_useTorso/m_priority are truncated to
//   bool8/int8 on store.
// - The ctor hardcodes effector bone 5 and effector vector
//   (0, 0.05, 0) and zeroes m_blend (unlike the base ctor);
//   m_slotID, m_endTime, m_targetBlend and m_targetTime are
//   left uninitialised. Clone copies blend/end/target (and
//   the pivot tag) only when the source has a live IK chain;
//   otherwise the clone's m_blend is 0 and the rest stays
//   uninitialised. m_isBlendingOut resets to 0 in Clone.
// - UpdateLookAtInfo sets m_endTime = now + time even for
//   time == -1 (no infinite special case, unlike the base
//   ProcessPed creation path), m_targetBlend = 1,
//   m_targetTime = now + blendTime and clears
//   m_isBlendingOut, whether or not a chain exists.
// - CreateIKChain stores pivot bone 4, then AddIKChain with
//   hardcoded name "", slot 0 and the sign-extended int8
//   m_priority; on success it ClampLimits(5, 0, 1, 0, 1) on
//   the chain (y-axis limits locked to current, INFERENSI
//   from IKChain_c::ClampLimits semantics).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - TaskSimpleIKChain.h declares an explicit m_pad6C, so its
//   non-virtual size is 0x70 and m_useTorso/m_priority cannot
//   be declared as members here without pushing them to
//   0x70 (size 0x78). They are reached by raw offset in the
//   .cpp (overlay layout validated below); IKChainManager.cpp
//   already reads 0x6C/0x6D raw. Dedupe: drop m_pad6C from
//   TaskSimpleIKChain.h and declare the two members normally.
// - The base header declares no default ctor, so the ctor
//   below routes through the 10-argument base ctor with
//   pivot 4. The original inlines the base default ctor and
//   leaves m_pivotBoneTag uninitialised until CreateIKChain
//   stores 4 (the only reader, via AddIKChain's literal 4,
//   and Clone's chain-gated copy, where the pivot is already
//   4); every other field matches. Dedupe: declare the base
//   default ctor and restore the uninitialised pivot.
// - IKChainManager.cpp and tests/test_ik_chain_manager.cpp
//   reach the ctor/UpdateLookAtInfo/GetLookAtEntity/
//   GetLookAtOffset through asm labels; switch them to this
//   header at dedupe. tests/collision_stubs.cpp has weak
//   stubs of those four symbols that the real definitions
//   supersede. Do not include TaskManager.h or
//   TaskSimpleIKManager.h in the same TU as this header
//   (the latter carries a stand-in CTaskSimpleIKChain).

class CTaskSimpleIKLookAt : public CTaskSimpleIKChain {
public:
    // bool8 m_useTorso; // 0x6C, see conflict note above
    // int8 m_priority;  // 0x6D, see conflict note above

    // idString unused. 0x5F7560 (C1/C2)
    CTaskSimpleIKLookAt(char* idString, CEntity* pEntity,
                        int32 time, int32 offsetBoneTag,
                        RwV3d offsetPos, bool8 useTorso,
                        float speed, int32 blendTime,
                        int32 priority);
    // Inherited body: removes the IK chain (if any) and
    // cleans up the entity reference (if any).
    // 0x5F70E4 (D1/D2) / D0 0x5F7648
    ~CTaskSimpleIKLookAt() override;

    CTask* Clone() const override;      // 0x5F76A4
    int32 GetTaskType() const override; // 0x5FC9F4, returns 266
    // Slot 11. 0x5F77B0
    bool8 CreateIKChain(CPed* ped) override;

    // idString/ped/priority unused (quirk). Retargets the
    // entity reference and, if a chain exists, forwards
    // UpdateEntity/UpdateOffset/UpdateTarget(1) to it.
    // 0x5F7854
    void UpdateLookAtInfo(char* idString, CPed* ped,
                          CEntity* pEntity, int32 time,
                          int32 offsetBoneTag, RwV3d offsetPos,
                          bool8 useTorso, float speed,
                          int32 blendTime, int32 priority);
    CEntity* GetLookAtEntity(); // 0x5F7974, returns m_pEntity
    CVector GetLookAtOffset();  // 0x5F797C, returns m_offsetPos
};
VALIDATE_SIZE(CTaskSimpleIKLookAt, 0x70);

// Overlay of the own members in the base tail padding (see
// conflict note); validates the DWARF offsets.
struct CTaskSimpleIKLookAtTail {
    uint8 m_pad00[0x6C];
    bool8 m_useTorso; // 0x6C
    int8 m_priority;  // 0x6D
    uint8 m_pad6E[2]; // 0x6E
};
VALIDATE_SIZE(CTaskSimpleIKLookAtTail, 0x70);
VALIDATE_OFFSET(CTaskSimpleIKLookAtTail, m_useTorso, 0x6C);
VALIDATE_OFFSET(CTaskSimpleIKLookAtTail, m_priority, 0x6D);
