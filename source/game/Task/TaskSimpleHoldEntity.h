#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector
#include "TaskAttack.h"     // CTask, CTaskSimple, CPed/... fwd

// CTaskSimpleHoldEntity — original in Task/TaskSecondary.cpp
// (DWARF decl Task/TaskSecondary.h:353, size 0x58). All 21
// ledger symbols reimplemented in TaskSimpleHoldEntity.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 307 (0x133). ProcessPed/SetPedPosition/
// StartAnim/FinishAnimHoldEntityCB also branch on the
// subclass types 308 (CTaskSimplePickUpEntity, INFERENSI)
// and 309 (CTaskSimplePutDownEntity, INFERENSI), reading
// subclass fields at +0x58 (float, both) and +0x5C (CVector,
// 308 only) by raw offset in the .cpp. Anim id 0xBF means
// "no group anim" (ctors 2/3, FinishCB dont-drop path);
// 0x13F is set when a PutDown task steals the entity from
// the secondary-4 Hold task in ProcessPed. Anim groups
// 0x51/0x52/0x53 are chosen by ChoosePutDownHeight.
//
// Quirks kept (TERAMATI): ctor 1 never writes m_fHeadingOffset
// or m_nAnimFlags, ctor 2 never writes m_fHeadingOffset (both
// indeterminate until ProcessPed/StartAnim writes them);
// Clone's non-hierarchy path likewise leaves them and forces
// m_bDontDropWhenAnimDone=false; PlayAnim only stores the
// ids; StartAnim's not-loaded-block path requests the model
// and returns with m_pAnim untouched; DropEntity's sound
// event time/position fill is gated on a field just set to
// 60.0f comparing equal to -1, so it never runs as written.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; CVector from
//   Core/Vector.h. CPed/CEntity/CEvent/CAnimBlock/
//   CAnimBlendHierarchy/CAnimBlendAssociation are
//   forward-declared only; the .cpp reaches their fields by
//   raw offset (each offset noted). Externals are reached via
//   asm labels with the original mangled names.
// - DWARF accessibility (protected members, private tail) is
//   flattened to public like the other Task headers.

class CAnimBlock;
class CAnimBlendHierarchy;

class CTaskSimpleHoldEntity : public CTaskSimple {
public:
    static int32 m_nPutDownTimer; // 0xC9F590, BSS

    CEntity* m_pHoldEntity;     // 0x10
    CVector m_vecAttachOffset;  // 0x18
    uint8 m_nBoneId;            // 0x24
    uint8 m_nOrientateFlags;    // 0x25
    uint8 m_pad26[2];           // 0x26
    float m_fHeadingOffset;     // 0x28, not written by ctor 1/2
    AnimationId m_nAnimId;      // 0x2C
    AssocGroupId m_nAnimGroup;  // 0x30
    int32 m_nAnimFlags;         // 0x34, not written by ctor 1
    CAnimBlock* m_pAnimBlock;   // 0x38
    CAnimBlendHierarchy* m_pAnimHierarchy; // 0x40
    bool m_bIsFinished;         // 0x48
    bool m_bIsFirstTime;        // 0x49
    bool m_bDontDropWhenAnimDone; // 0x4A
    uint8 m_pad4B[5];           // 0x4B
    CAnimBlendAssociation* m_pAnim; // 0x50

    // dontDropWhenAnimDone is the bool (DWARF unnamed here;
    // name INFERENSI from m_bDontDropWhenAnimDone).
    CTaskSimpleHoldEntity(CEntity* entity, const CVector* offset,
                          uint8 boneId, uint8 orientateFlags,
                          AnimationId animId, AssocGroupId animGroup,
                          bool dontDropWhenAnimDone); // 0x65E724
    // animName/blockName order TERAMATI (block resolved from
    // the second string, animation from the first).
    CTaskSimpleHoldEntity(CEntity* entity, const CVector* offset,
                          uint8 boneId, uint8 orientateFlags,
                          const char* animName,
                          const char* blockName,
                          int32 animFlags); // 0x65E7FC
    CTaskSimpleHoldEntity(CEntity* entity, const CVector* offset,
                          uint8 boneId, uint8 orientateFlags,
                          CAnimBlock* animBlock,
                          CAnimBlendHierarchy* animHierarchy,
                          int32 animFlags); // 0x65E8FC
    ~CTaskSimpleHoldEntity() override; // 0x661758 / D0 0x65E9DC

    CTask* Clone() const override;      // 0x661C10
    int32 GetTaskType() const override; // 0x661D7C, returns 307
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x65EA00
    bool ProcessPed(CPed* ped) override;    // 0x65EE4C
    bool SetPedPosition(CPed* ped) override; // 0x65F618

    void ReleaseEntity();                  // 0x65F484
    // throwEntity (name INFERENSI): true throws with random
    // velocity + sound event, false drops in place.
    void DropEntity(CPed* ped, bool throwEntity); // 0x65EA94
    void PlayAnim(AnimationId animId,
                  AssocGroupId animGroup); // 0x65F9F0, stores only
    static void FinishAnimHoldEntityCB(
        CAnimBlendAssociation* anim, void* data); // 0x65F940
    bool CanThrowEntity();           // 0x65F9C0
    void ChoosePutDownHeight(CPed* ped); // 0x65F32C
    void StartAnim(CPed* ped);       // 0x65F4B4

    // Declared in DWARF but with no out-of-line symbol in the
    // locked build (inlined in the original, INFERENSI);
    // declared only so the 21 ledger symbols stay exact.
    CEntity* GetEntityBeingHeld();
    bool GetIsAnimPlaying();
    bool GetIsFinished();
    uint8 GetBoneId();
};
VALIDATE_SIZE(CTaskSimpleHoldEntity, 0x58);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleHoldEntity, m_pHoldEntity, 0x10);
VALIDATE_OFFSET(CTaskSimpleHoldEntity, m_vecAttachOffset, 0x18);
VALIDATE_OFFSET(CTaskSimpleHoldEntity, m_nBoneId, 0x24);
VALIDATE_OFFSET(CTaskSimpleHoldEntity, m_nOrientateFlags, 0x25);
VALIDATE_OFFSET(CTaskSimpleHoldEntity, m_fHeadingOffset, 0x28);
VALIDATE_OFFSET(CTaskSimpleHoldEntity, m_nAnimId, 0x2C);
VALIDATE_OFFSET(CTaskSimpleHoldEntity, m_nAnimGroup, 0x30);
VALIDATE_OFFSET(CTaskSimpleHoldEntity, m_nAnimFlags, 0x34);
VALIDATE_OFFSET(CTaskSimpleHoldEntity, m_pAnimBlock, 0x38);
VALIDATE_OFFSET(CTaskSimpleHoldEntity, m_pAnimHierarchy, 0x40);
VALIDATE_OFFSET(CTaskSimpleHoldEntity, m_bIsFinished, 0x48);
VALIDATE_OFFSET(CTaskSimpleHoldEntity, m_bIsFirstTime, 0x49);
VALIDATE_OFFSET(CTaskSimpleHoldEntity, m_bDontDropWhenAnimDone, 0x4A);
VALIDATE_OFFSET(CTaskSimpleHoldEntity, m_pAnim, 0x50);
#pragma GCC diagnostic pop
