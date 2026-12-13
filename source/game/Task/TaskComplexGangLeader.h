#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskComplexGangLeader — original in Task/TaskGangs.cpp
// (DWARF decl Task/TaskGangs.h:36, size 0x48). All 19 ledger
// symbols reimplemented in TaskComplexGangLeader.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1201. ScanForStuff is a new virtual (slot 13).
// Subtask types handled: 203 stand still, 426 turn to face
// entity, 912 wander (gang). The "gangs" anim block is
// referenced while the player is far/slow (ShouldLoadGangAnims)
// and released otherwise and in the destructor.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU).
// - CPed/CEntity/CPedGroup are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted) and
//   other externals via asm labels with the original mangled
//   names. Inline-constructed objects (CTaskComplexPassObject,
//   CEventPassObject, CEventLeanOnVehicle,
//   CEventCreatePartnerTask) get their vtable pointers from
//   weak extern references to the original vtable symbols, so
//   host tests link without stubbing them.

class CPed;
class CEntity;
class CPedGroup;

class CTaskComplexGangLeader : public CTaskComplex {
public:
    // Timer padding bytes are left as whatever the allocation
    // contained (quirk, TERAMATI: only start/duration/active/
    // stopped are written).
    CTaskComplexGangLeader(CPedGroup* pedGroup); // 0x6285B4
    ~CTaskComplexGangLeader() override;          // 0x628604 / D0 0x628650

    CTask* Clone() const override;      // 0x6310D0
    int32 GetTaskType() const override; // 0x631130, returns 1201
    // priority/event are forwarded to the subtask untouched;
    // on success (or no subtask) ped flag bit22 at +0x58C is
    // cleared (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x6286A4
    // ped argument is never read (TERAMATI).
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x6286F8
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x6288B0, virtual tail-call
    CTask* ControlSubTask(CPed* ped) override;     // 0x6288BC
    virtual void ScanForStuff(CPed* ped);          // 0x62935C, slot 13

    static bool ShouldLoadGangAnims(); // 0x62919C (bool8 in DWARF)
    // Closest group ped within 4.0, nullptr when none/too far
    // or when ped is the player (TERAMATI).
    static CPed* TryToPassObject(CPed* ped,
                                 CPedGroup* group); // 0x629220
    static AnimationId
    GetRandomGangAmbientAnim(CPed* ped, CEntity* entity); // 0x629280
    // 301 for ped models 103/105, else 299 (TERAMATI).
    static AnimationId GetDrinkAnim(CPed* ped); // 0x6298B8
    // 302 for ped models 103/105, else 300 (TERAMATI).
    static AnimationId GetSmokeAnim(CPed* ped); // 0x6298DC
    static void DoGangAbuseSpeech(CPed* ped, CPed* other);  // 0x629900
    static void DoGangAttackSpeech(CPed* ped, CPed* other); // 0x629A00

public: // protected in the original (DWARF)
    CPedGroup* m_pPedGroup;    // 0x18
    CTaskTimer m_wanderTimer;  // 0x20
    CTaskTimer m_scanTimer;    // 0x2C
    CTaskTimer m_exhaleTimer;  // 0x38
    uint8 m_animsReferenced;   // 0x44 (bool8)
    uint8 m_pad45[3];          // 0x45
};
VALIDATE_SIZE(CTaskComplexGangLeader, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexGangLeader, m_pPedGroup, 0x18);
VALIDATE_OFFSET(CTaskComplexGangLeader, m_wanderTimer, 0x20);
VALIDATE_OFFSET(CTaskComplexGangLeader, m_scanTimer, 0x2C);
VALIDATE_OFFSET(CTaskComplexGangLeader, m_exhaleTimer, 0x38);
VALIDATE_OFFSET(CTaskComplexGangLeader, m_animsReferenced, 0x44);
#pragma GCC diagnostic pop
