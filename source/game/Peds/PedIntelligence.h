#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

// CPedIntelligence — original in Peds/PedIntelligence.cpp
// (DWARF decl PedIntelligence.h:1294, size 0x440; Save/Load in
// SaveLoad/savegame_overlay.cpp, operator new/delete inlined
// from Core/Pools.h). All 66 ledger rows (64 unique bodies;
// C1/C2 ctor and D1/D2 dtor share bodies) are reimplemented in
// PedIntelligence.cpp from the arm64 disassembly of the locked
// target build (libGTASA.so SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Peds/Ped.h carries a layout-exact stand-in CPedIntelligence
//   (m_pPed + opaque sub-objects, same size/offsets) because
//   CPed only points to it. This header cannot include Ped.h
//   (redefinition); CPed/CEntity/CTask/... are forward-declared
//   here and PedIntelligence.cpp reaches their fields by raw
//   offset with the offset noted. Delete the stand-in in
//   Ped.h and include this header when integrating.
// - Sub-objects (CTaskManager/CEventHandler/CEventGroup/the
//   scanners/CMentalState/CPedStuckChecker) are opaque byte
//   blocks at their DWARF offsets; their ctors/dtors/methods
//   are external (not yet reversed) and reached via asm
//   labels. CEventScanner::Clear's field writes are inlined
//   in FlushIntelligence/ctor exactly as the original does.
// - C2dEffect* m_pEffectInUse lives at +0x300, inside the
//   CEventScanner block (TERAMATI from Get/SetEffectInUse);
//   which scanner field it aliases is BELUM TERBUKTI.

class CPed;
class CEntity;
class CVehicle;
class CTask;
class CTaskSimpleSwim;
class CTaskSimpleJetPack;
class CTaskSimpleClimb;
class CTaskSimpleFight;
class CTaskSimpleUseGun;
class CTaskSimpleThrowProjectile;
class CTaskSimpleHoldEntity;
class CTaskSimpleDuck;
class CTaskSimpleInAir;
class C2dEffect;

class CPedIntelligence {
public:
    // Statics (DWARF decl lines 1298-1304, 1541-1542; values
    // TERAMATI from .rodata/.data of the locked build).
    static const float ms_fSenseRange;                    // 0x75D7B4, 15
    static const float ms_fSenseRangeOfMissionPeds;       // 0x75D7B8, 30
    static const float ms_fSenseRangeOfGangPeds;          // 0x75D7BC, 40
    static const float ms_fFollowNodeThresholdDistance;   // 0x75D7C0, 30
    static int32 ms_iDesiredMoveState;                    // 0x88C298, 6
    static const int32 ms_iStaticCounterStuckCount;       // 0x75D7C4, 30
    static const uint32 ms_iNumCollisionFramesTolerance;  // 0x75D7D4, 4
    static const float ms_iStaticCountColPosToleranceSqr; // 0x75D7D8, 0.0625

    CPed* m_pPed;                       // 0x00
    uint8 m_taskManager[0x60];          // 0x08 CTaskManager
    uint8 m_eventHandler[0x60];         // 0x68 CEventHandler
    uint8 m_eventGroup[0x98];           // 0xC8 CEventGroup
    int32 m_iDecisionMakerType;         // 0x160
    int32 m_iDecisionMakerTypeInGroup;  // 0x164
    float m_fHearingRange;              // 0x168
    float m_fSeeingRange;               // 0x16C
    int32 m_iMaxNumFriendsToInform;     // 0x170
    float m_fMaxInformFriendDistance;   // 0x174
    float m_fFollowNodeThresholdDistance; // 0x178
    int8 m_iNextEventResponseSequence;  // 0x17C
    uint8 m_iHighestPriorityEventType;  // 0x17D
    uint8 m_iHighestPriorityEventPriority; // 0x17E
    uint8 m_pad17F;                     // 0x17F padding
    uint8 m_vehicleScanner[0x98];       // 0x180 CVehicleScanner
    uint8 m_pedScanner[0x98];           // 0x218 CPedScanner
    uint8 m_mentalState[0x20];          // 0x2B0 CMentalState
    uint8 m_eventScanner[0x130];        // 0x2D0 CEventScanner
    uint8 m_collisionEventScanner[0x4]; // 0x400 CCollisionEventScanner
    uint8 m_stuckChecker[0x10];         // 0x404 CPedStuckChecker
    int32 m_iStaticCounter;             // 0x414
    uint32 m_iNumFramesWithoutCollision; // 0x418
    CVector m_vPedPositionAtFirstCollision; // 0x41C
    CEntity* m_pInterestingEntities[3]; // 0x428

    // Ledger symbols in address order.
    void Save();                                        // 0x577574
    void Load();                                        // 0x5778B0
    CTaskSimpleSwim* GetTaskSwim() const;               // 0x5B5C4C
    CTaskSimpleJetPack* GetTaskJetPack() const;         // 0x5B5C94
    CTaskSimpleClimb* GetTaskClimb() const;             // 0x5B5CEC
    int32 GetMoveStateFromGoToTask() const;             // 0x5B779C
    float CanSeeEntityWithLights(const CEntity*, bool) const; // 0x5B87DC
    bool FindRespectedFriendInInformRange();            // 0x5B8AE4
    bool Respects(const CPed&) const;                   // 0x5B8BEC
    void SetPedDecisionMakerType(int32);                // 0x5BA338
    CTask* FindTaskByType(int32) const;                 // 0x5BC444
    CPedIntelligence(CPed*);                            // 0x5BC510 C1/C2
    ~CPedIntelligence();                                // 0x5BC714 D1/D2
    void SetPedDecisionMakerTypeInGroup(int32);         // 0x5BC874
    void RestorePedDecisionMakerType();                 // 0x5BC87C
    void SetHearingRange(float);                        // 0x5BC894
    void SetSeeingRange(float);                         // 0x5BC89C
    bool IsInHearingRange(const CVector&) const;        // 0x5BC8A4
    bool IsInSeeingRange(const CVector&) const;         // 0x5BC8F8
    bool IsInSeeingRange(CEntity*) const;               // 0x5BC978
    bool IsRespondingToEvent(int32) const;              // 0x5BCA38
    void AddTaskPhysResponse(CTask*, bool);             // 0x5BCA40
    void AddTaskEventResponseTemp(CTask*, bool);        // 0x5BCA50
    void AddTaskEventResponseNonTemp(CTask*, bool);     // 0x5BCA60
    void AddTaskPrimaryMaybeInGroup(CTask*, bool);      // 0x5BCA70
    CTaskSimpleFight* GetTaskFighting() const;          // 0x5BCB20
    CTaskSimpleUseGun* GetTaskUseGun() const;           // 0x5BCB80
    CTaskSimpleThrowProjectile* GetTaskThrow() const;   // 0x5BCBE0
    CTaskSimpleHoldEntity* GetTaskHold(bool) const;     // 0x5BCC40
    CTaskSimpleDuck* GetTaskDuck(bool) const;           // 0x5BCCF4
    CTaskSimpleInAir* GetTaskInAir() const;             // 0x5BCD8C
    bool GetUsingParachute() const;                     // 0x5BCDCC
    void SetTaskDuckSecondary(uint16);                  // 0x5BCE70
    void ClearTaskDuckSecondary();                      // 0x5BCFF8
    void ClearTasks(bool, bool);                        // 0x5BD0FC
    void FlushImmediately(bool);                        // 0x5BD2D0
    C2dEffect* GetEffectInUse() const;                  // 0x5BD5C0
    void SetEffectInUse(C2dEffect*);                    // 0x5BD5C8
    void ProcessFirst();                                // 0x5BD5D0
    void ProcessStaticCounter();                        // 0x5BD6E8
    void Process();                                     // 0x5BD87C
    void LookAtInterestingEntities();                   // 0x5BD914
    void ProcessAfterProcCol();                         // 0x5BDB00
    void ProcessAfterPreRender();                       // 0x5BDC18
    void ProcessEventHandler();                         // 0x5BDE6C
    bool IsFriendlyWith(const CPed&) const;             // 0x5BDE74
    bool IsThreatenedBy(const CPed&) const;             // 0x5BDF04
    CVehicle* IsInACarOrEnteringOne();                  // 0x5BDF6C
    static bool AreFriends(const CPed&, const CPed&);   // 0x5BDFC8
    bool IsPedGoingSomewhereOnFoot() const;             // 0x5BE0B8
    void FlushIntelligence();                           // 0x5BE0E0
    bool TestForStealthKill(CPed*, bool);               // 0x5BE214
    void RecordEventForScript(int32, int32);            // 0x5BE484
    uint8 HasInterestingEntites();                      // 0x5BE4A8 (Bool8)
    uint8 IsInterestingEntity(CEntity*);                // 0x5BE4D0 (Bool8)
    void AddInterestingEntity(CEntity*);                // 0x5BE500
    uint8 RemoveInterestingEntity(CEntity*);            // 0x5BE5AC (Bool8)
    void RemoveAllInterestingEntities();                // 0x5BE664
    bool IsPedGoingForCarDoor();                        // 0x5BE6C0
    void SortAndStaggerAllPedsEventScannerTimers();     // 0x5BE748
    static void* operator new(std::size_t);             // 0x5BF164
    static void* operator new(std::size_t, int32);      // 0x5BF1E8
    static void operator delete(void*);                 // 0x5BF240
    static void operator delete(void*, int32);          // 0x5BF288
};

VALIDATE_SIZE(CPedIntelligence, 0x440);
VALIDATE_OFFSET(CPedIntelligence, m_pPed, 0x0);
VALIDATE_OFFSET(CPedIntelligence, m_taskManager, 0x8);
VALIDATE_OFFSET(CPedIntelligence, m_eventHandler, 0x68);
VALIDATE_OFFSET(CPedIntelligence, m_eventGroup, 0xC8);
VALIDATE_OFFSET(CPedIntelligence, m_iDecisionMakerType, 0x160);
VALIDATE_OFFSET(CPedIntelligence, m_fHearingRange, 0x168);
VALIDATE_OFFSET(CPedIntelligence, m_iMaxNumFriendsToInform, 0x170);
VALIDATE_OFFSET(CPedIntelligence, m_iNextEventResponseSequence, 0x17C);
VALIDATE_OFFSET(CPedIntelligence, m_vehicleScanner, 0x180);
VALIDATE_OFFSET(CPedIntelligence, m_pedScanner, 0x218);
VALIDATE_OFFSET(CPedIntelligence, m_mentalState, 0x2B0);
VALIDATE_OFFSET(CPedIntelligence, m_eventScanner, 0x2D0);
VALIDATE_OFFSET(CPedIntelligence, m_collisionEventScanner, 0x400);
VALIDATE_OFFSET(CPedIntelligence, m_stuckChecker, 0x404);
VALIDATE_OFFSET(CPedIntelligence, m_iStaticCounter, 0x414);
VALIDATE_OFFSET(CPedIntelligence, m_iNumFramesWithoutCollision, 0x418);
VALIDATE_OFFSET(CPedIntelligence, m_vPedPositionAtFirstCollision, 0x41C);
VALIDATE_OFFSET(CPedIntelligence, m_pInterestingEntities, 0x428);
