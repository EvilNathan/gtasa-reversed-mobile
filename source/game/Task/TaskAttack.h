#pragma once

#include <cstddef>

#include "../../core/Types.h"
#include "../Collision/ColModel.h" // CColModel, CCollisionData, CColSphere
#include "../Core/Vector.h"

// CTaskSimpleFight — original in Task/TaskAttack.cpp (DWARF decl
// Task/TaskAttack.h:150, size 0x40). All 29 ledger symbols
// reimplemented in TaskAttack.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Command ids in m_nNextCommand/m_nLastCommand (TERAMATI from the
// StartAnim/ProcessPed switches): 0 idle, 1 move, 2 block,
// 3..10 the directional/block moves, 11..14 attacks (the int arg
// of StartAnim is then the move index), 15..18 the player
// move-state commands. m_nComboSet is an eMeleeCombo (4..16 are
// the loaded combos; m_aComboData is indexed combo-4, so values
// below 4 read before the array in several places — quirk kept,
// GetRange is the one place that clamps to index 0).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple are defined minimally below (DWARF Task.h
//   layout/vtable order); other TUs forward-declare CTask or carry
//   local stand-ins (Collision.h, Core/*.cpp) — replace those
//   with this header at dedupe. CTaskSimpleFight is only
//   forward-declared in Peds/PedIntelligence.h.
// - AssocGroupId/AnimationId are forward-declared enums here
//   (full enums in Animation/AnimManager.h, not included to avoid
//   its include web); tMeleeComboSet::nAnimGroup is int32 for the
//   same reason (DWARF type AssocGroupId, same size/ABI).
// - CPed/CEntity/CVehicle/CObject/CPlayerPed/CEvent/
//   CAnimBlendAssociation are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted).
//   Externals are reached via asm labels with the original
//   mangled names.

class CPed;
class CPlayerPed;
class CEntity;
class CVehicle;
class CObject;
class CEvent;
class CAnimBlendAssociation;
enum AssocGroupId : int32;
enum AnimationId : int32;

// eMeleeCombo (DWARF, TaskAttack.h): only the values the code
// compares against are named in comments; the enum itself is
// kept whole because GetComboType returns it.
enum eMeleeCombo : int32 {
    MCOMBO_IDLE = 0,
    MCOMBO_MOVE = 1,
    MCOMBO_BLOCK = 2,
    MCOMBO_END = 3,
    MCOMBO_UNARMED_1 = 4,
    MCOMBO_UNARMED_2 = 5,
    MCOMBO_UNARMED_3 = 6,
    MCOMBO_UNARMED_4 = 7,
    MCOMBO_BBALLBAT = 8,
    MCOMBO_KNIFE = 9,
    MCOMBO_GOLFCLUB = 10,
    MCOMBO_SWORD = 11,
    MCOMBO_CHAINSAW = 12,
    MCOMBO_DILDO = 13,
    MCOMBO_FLOWERS = 14,
    MCOMBO_KICK_STD = 15,
    MCOMBO_PISTOL_WHIP = 16,
    MCOMBO_NUM = 17,
};

// tMeleeComboSet (DWARF size 0x88). aHitSound/aAltHitSound are
// tAudioEvent[5] (int32 each, TERAMATI stride).
struct tMeleeComboSet {
    int32 nAnimGroup;       // 0x00 AssocGroupId
    float fGroupRange;      // 0x04
    float aFireTime[5];     // 0x08
    float aComboTime[5];    // 0x1C
    float aRadius[5];       // 0x30
    float aGroundLoopStart; // 0x44
    float aBlockLoopStart;  // 0x48
    float aBlockLoopEnd;    // 0x4C
    uint8 aHitLevel[5];     // 0x50
    uint8 aDamage[5];       // 0x55
    int32 aHitSound[5];     // 0x5C (0x5A..0x5B padding)
    int32 aAltHitSound[5];  // 0x70
    uint16 nFlags;          // 0x84
    uint16 m_pad86;         // 0x86
};
VALIDATE_SIZE(tMeleeComboSet, 0x88);
VALIDATE_OFFSET(tMeleeComboSet, nAnimGroup, 0x0);
VALIDATE_OFFSET(tMeleeComboSet, fGroupRange, 0x4);
VALIDATE_OFFSET(tMeleeComboSet, aFireTime, 0x8);
VALIDATE_OFFSET(tMeleeComboSet, aComboTime, 0x1C);
VALIDATE_OFFSET(tMeleeComboSet, aRadius, 0x30);
VALIDATE_OFFSET(tMeleeComboSet, aGroundLoopStart, 0x44);
VALIDATE_OFFSET(tMeleeComboSet, aBlockLoopStart, 0x48);
VALIDATE_OFFSET(tMeleeComboSet, aBlockLoopEnd, 0x4C);
VALIDATE_OFFSET(tMeleeComboSet, aHitLevel, 0x50);
VALIDATE_OFFSET(tMeleeComboSet, aDamage, 0x55);
VALIDATE_OFFSET(tMeleeComboSet, aHitSound, 0x5C);
VALIDATE_OFFSET(tMeleeComboSet, aAltHitSound, 0x70);
VALIDATE_OFFSET(tMeleeComboSet, nFlags, 0x84);

// CTask (DWARF Task.h, size 0x10). Virtual order TERAMATI from
// DWARF vtable_elem_location: ~CTask 0/1, Clone 2, GetSubTask 3,
// IsSimpleTask 4, GetTaskType 5, StopTimer 6, MakeAbortable 7,
// Serialize 8. Slots 2/3/4/5/7 are __cxa_pure_virtual in the
// _ZTV5CTask relocations of libGTASA.so ab39a4ce (TERAMATI;
// slot 0/1 are D2/D0, so the destructor itself is not pure and
// the abstract class's D0 is the compiler's brk #1 trap).
// Bodies live in Task.cpp (not reversed here); declared only
// so the vtable/ABI match.
class CTask {
public:
    CTask* m_pParent; // 0x08

    CTask();
    virtual ~CTask();
    static void* operator new(std::size_t size);
    static void operator delete(void* ptr);
    virtual CTask* Clone() const = 0;
    virtual CTask* GetSubTask() const = 0;
    virtual bool IsSimpleTask() const = 0;
    virtual int32 GetTaskType() const = 0;
    virtual void StopTimer(const CEvent* event);
    virtual bool MakeAbortable(CPed* ped, int32 priority,
                               const CEvent* event) = 0;
    virtual void Serialize();
};
VALIDATE_SIZE(CTask, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTask, m_pParent, 0x8);
#pragma GCC diagnostic pop

// CTaskSimple (DWARF size 0x10, no extra members): adds
// ProcessPed (vtable 9, __cxa_pure_virtual in _ZTV11CTaskSimple
// of ab39a4ce, as are Clone/GetTaskType/MakeAbortable) and
// SetPedPosition (vtable 10). Abstract: D0 0x5D74FC traps.
class CTaskSimple : public CTask {
public:
    CTaskSimple();
    ~CTaskSimple() override;
    CTask* GetSubTask() const override;
    bool IsSimpleTask() const override;
    virtual bool ProcessPed(CPed* ped) = 0;
    virtual bool SetPedPosition(CPed* ped);
};
VALIDATE_SIZE(CTaskSimple, 0x10);

class CTaskSimpleFight : public CTaskSimple {
public:
    // Statics (addresses TERAMATI from nm of the locked build).
    static tMeleeComboSet m_aComboData[13];   // 0xC9C368
    static CVector m_aHitOffset[7];           // 0xC9CA50
    static CColModel m_sStrikeColModel;       // 0xC9CAA8
    static CCollisionData m_sStrikeColData;   // 0xC9CAE0
    static CColSphere m_sStrikeSpheres[1];    // 0xC9CB38

    bool m_bIsFinished;             // 0x10
    bool m_bIsInControl;            // 0x11
    bool m_bAnimsReferenced;        // 0x12
    uint8 m_pad13;                  // 0x13
    AssocGroupId m_nRequiredAnimGroup; // 0x14
    uint16 m_nIdlePeriod;           // 0x18
    uint16 m_nIdleCounter;          // 0x1A
    int8 m_nContinueStrike;         // 0x1C
    int8 m_nChainCounter;           // 0x1D
    uint8 m_pad1E[2];               // 0x1E
    CEntity* m_pTargetEntity;       // 0x20
    CAnimBlendAssociation* m_pAnim;     // 0x28
    CAnimBlendAssociation* m_pIdleAnim; // 0x30
    int8 m_nComboSet;               // 0x38
    int8 m_nCurrentMove;            // 0x39
    int8 m_nNextCommand;            // 0x3A
    int8 m_nLastCommand;            // 0x3B
    uint8 m_pad3C[4];               // 0x3C

    // idlePeriod is clamped to 0xEA60 when idlePeriod>>5 >= 0x753
    // (TERAMATI; the stored value is the low 16 bits either way).
    CTaskSimpleFight(CEntity* target, int32 command,
                     uint32 idlePeriod); // 0x5D9A38
    ~CTaskSimpleFight() override;        // 0x5D9AD4 / D0 0x5D9B84

    CTask* Clone() const override;       // 0x5EDD2C
    int32 GetTaskType() const override;  // 0x5EDDD8, returns 1016
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5D9BA8
    bool ProcessPed(CPed* ped) override; // 0x5D9EBC

    // Sets m_bIsInControl, retargets (register/unregister), and
    // raises m_nNextCommand to command if it is higher. Always
    // returns true (TERAMATI).
    bool ControlFight(CEntity* target, int8 command); // 0x5DB9A0
    // m_aComboData[max(combo,4)-4].fGroupRange (clamp TERAMATI).
    float GetRange() const;              // 0x5DBA18
    float GetStrikeDamage(CPed* ped);    // 0x5DBB90
    bool BeHitWhileBlocking(CPed* ped, CPed* attacker,
                            int8 comboSet, int8 move); // 0x5DBA44

    static void LoadMeleeData();                 // 0x55EF0C
    static uint8 GetHitLevel(const char* name);  // 0x561BF4
    static int16 GetHitSound(int32 index);       // 0x561CA4
    static eMeleeCombo GetComboType(char* name); // 0x5DCDD4
    static void FinishMeleeAnimCB(CAnimBlendAssociation* anim,
                                  void* data);   // 0x5DA888

    void SetPlayerMoveAnim(CPlayerPed* ped);     // 0x5D9CEC
    int8 GetAvailableComboSet(CPed* ped, int8 command); // 0x5DA664
    // move is only used for attack commands (11..14); a negative
    // move just clears m_nNextCommand (quirk, TERAMATI).
    void StartAnim(CPed* ped, int32 move);       // 0x5DA8F4
    int16 ChooseAttackPlayer(CPed* ped);         // 0x5DAE0C
    int16 ChooseAttackAI(CPed* ped);             // 0x5DB154
    uint8 FightStrike(CPed* ped, CVector& pos);  // 0x5DB274
    CPed* FightHitPed(CPed* ped, CPed* attacker, CVector& pos,
                      CVector& hitPos, int16 piece); // 0x5DBC40
    void FightHitCar(CPed* ped, CVehicle* vehicle, CVector& pos,
                     CVector& hitPos, int16 piece,
                     uint8 surface);             // 0x5DC2E8
    void FightHitObj(CPed* ped, CObject* object, CVector& pos,
                     CVector& hitPos, int16 piece,
                     uint8 surface);             // 0x5DC648
    void FightSetUpCol(float radius);            // 0x5DC8AC
    bool FindTargetOnGround(CPed* ped);          // 0x5DC954
};
VALIDATE_SIZE(CTaskSimpleFight, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleFight, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleFight, m_bIsInControl, 0x11);
VALIDATE_OFFSET(CTaskSimpleFight, m_bAnimsReferenced, 0x12);
VALIDATE_OFFSET(CTaskSimpleFight, m_nRequiredAnimGroup, 0x14);
VALIDATE_OFFSET(CTaskSimpleFight, m_nIdlePeriod, 0x18);
VALIDATE_OFFSET(CTaskSimpleFight, m_nIdleCounter, 0x1A);
VALIDATE_OFFSET(CTaskSimpleFight, m_nContinueStrike, 0x1C);
VALIDATE_OFFSET(CTaskSimpleFight, m_nChainCounter, 0x1D);
VALIDATE_OFFSET(CTaskSimpleFight, m_pTargetEntity, 0x20);
VALIDATE_OFFSET(CTaskSimpleFight, m_pAnim, 0x28);
VALIDATE_OFFSET(CTaskSimpleFight, m_pIdleAnim, 0x30);
VALIDATE_OFFSET(CTaskSimpleFight, m_nComboSet, 0x38);
VALIDATE_OFFSET(CTaskSimpleFight, m_nCurrentMove, 0x39);
VALIDATE_OFFSET(CTaskSimpleFight, m_nNextCommand, 0x3A);
VALIDATE_OFFSET(CTaskSimpleFight, m_nLastCommand, 0x3B);
#pragma GCC diagnostic pop
