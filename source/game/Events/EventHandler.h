#pragma once

#include "../../core/Types.h"

// CEventHandler + CEventHandlerHistory — EventHandler/EventHandler.cpp
// in the original (DWARF EventHandler.h:70, byte_size 0x60; history
// byte_size 0x30). All 78 CEventHandler ledger symbols plus the 14
// CEventHandlerHistory symbols from the same DWARF source file are
// reimplemented in EventHandler.cpp from the arm64 disassembly at
// 0x4500D0..0x45A3AC (locked SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device.
//
// Member names/offsets are DWARF (TERAMATI). CPed/CEvent/CTask stay
// opaque here; the .cpp reaches their fields by DWARF offset and calls
// their functions through asm-labelled externals, like the other
// reversed classes. Event/task subclass parameters are CEvent*/CTask*
// in the original mangled names, so they are declared that way here.

class CPed;
class CEntity;
class CEvent;
class CEventDamage;
class CTask;
class CTaskSimple;
enum eWeaponType : int32;

// CTaskTimer layout (DWARF): start/duration/active/stopped, size 0x10
// with tail padding (it fills history +0x20..+0x30).
struct CTaskTimer {
    int32 m_iStartTime;   // 0x00
    int32 m_iDuration;    // 0x04
    uint8 m_bIsActive;    // 0x08
    uint8 m_bIsStopped;   // 0x09
    uint8 pad[6];         // 0x0A
};

VALIDATE_SIZE(CTaskTimer, 0x10);
VALIDATE_OFFSET(CTaskTimer, m_iDuration, 0x4);
VALIDATE_OFFSET(CTaskTimer, m_bIsActive, 0x8);
VALIDATE_OFFSET(CTaskTimer, m_bIsStopped, 0x9);

class CEventHandlerHistory {
public:
    CTask* m_pAbortedTask;        // 0x00
    CEvent* m_pCurrentEventActive;  // 0x08 (non-temp)
    CEvent* m_pCurrentEventPassive; // 0x10 (temp)
    CEvent* m_pStoredEventActive;   // 0x18
    CTaskTimer m_storeTimer;        // 0x20

    CEventHandlerHistory() = default;
    ~CEventHandlerHistory();                       // 0x4500D0
    void Flush();                                  // 0x450134
    void ClearAllEvents();                         // 0x450198
    bool IsRespondingToEvent(int eventType) const; // 0x4501E4
    void StoreActiveEvent();                       // 0x450280
    void TickStoredEvent(CPed* ped);               // 0x4502D4
    void RecordCurrentEvent(CPed* ped, const CEvent& event); // 0x4502F4
    void ClearTempEvent();                         // 0x450474
    void ClearNonTempEvent();                      // 0x4504A8
    int32 GetCurrentEventPriority() const;         // 0x4504DC
    CEvent* GetCurrentEvent() const;               // 0x450504
    CEvent* GetStoredActiveEvent() const;          // 0x45051C
    bool TakesPriorityOverCurrentEvent(const CEvent& event); // 0x450524
};

VALIDATE_SIZE(CEventHandlerHistory, 0x30);
VALIDATE_OFFSET(CEventHandlerHistory, m_pCurrentEventActive, 0x8);
VALIDATE_OFFSET(CEventHandlerHistory, m_pCurrentEventPassive, 0x10);
VALIDATE_OFFSET(CEventHandlerHistory, m_pStoredEventActive, 0x18);
VALIDATE_OFFSET(CEventHandlerHistory, m_storeTimer, 0x20);

class CEventHandler {
public:
    CPed* m_pPed;                          // 0x00
    CEventHandlerHistory m_history;        // 0x08
    CTask* m_pTaskPhysResponse;            // 0x38
    CTask* m_pTaskEventResponse;           // 0x40
    CTaskSimple* m_pTaskSecondaryAim;      // 0x48
    CTaskSimple* m_pTaskSecondarySay;      // 0x50
    CTaskSimple* m_pTaskSecondaryPartialAnim; // 0x58

    explicit CEventHandler(CPed* ped);     // 0x4505F8
    ~CEventHandler();                      // 0x450620
    int32 GetCurrentEventType() const;     // 0x450684 (-1 = none)
    void SetEventResponseTask(const CEvent& event) const; // 0x4506AC
    void HandleEvents();                   // 0x45084C
    void ComputeEventResponseTask(CEvent* event, CTask* abortedTask); // 0x450BF4
    static CTask* ComputeEventResponseTask(const CPed& ped,
                                           const CEvent& event); // 0x4518D0
    void Flush();                          // 0x451A3C
    void FlushImmediately();               // 0x451B18
    static bool IsTemporaryEvent(const CEvent& event); // 0x450428
    bool IsKillTaskAppropriate(CPed* ped1, CPed* ped2,
                               const CEvent& event);   // 0x459C34
    void ComputePersonalityResponseToDamage(CEventDamage* event,
                                            CEntity* inflictor); // 0x459C90
    static void RegisterKill(const CPed* ped, const CEntity* inflictedBy,
                             eWeaponType weaponUsed,
                             bool wasHeadShot);        // 0x45A298
    void RecordPassiveEvent(const CEvent& event);      // 0x45A3A4 (ret)
    void RecordActiveEvent(const CEvent& event);       // 0x45A3A8 (ret)

    // Compute*Response(event, activeTask, simplestTask); the original
    // often ignores the task parameters (LTO leaves them unset at the
    // dispatch tail calls — TERAMATI), they are passed properly here.
    void ComputeVehicleCollisionResponse(CEvent*, CTask*, CTask*);        // 0x451B7C
    void ComputePedCollisionWithPedResponse(CEvent*, CTask*, CTask*);     // 0x452030
    void ComputePedCollisionWithPlayerResponse(CEvent*, CTask*, CTask*);  // 0x452ADC
    void ComputePlayerCollisionWithPedResponse(CEvent*, CTask*, CTask*);  // 0x4532C0
    void ComputeObjectCollisionResponse(CEvent*, CTask*, CTask*);         // 0x4538A4
    void ComputeBuildingCollisionResponse(CEvent*, CTask*, CTask*);       // 0x453930
    void ComputeDraggedOutCarResponse(CEvent*, CTask*, CTask*);           // 0x453E4C
    void ComputeDamageResponse(CEvent*, CTask*, CTask*, CTask*);          // 0x4545F0
    void ComputeDeathResponse(CEvent*, CTask*, CTask*);                   // 0x454FB8
    void ComputeDeadPedResponse(CEvent*, CTask*, CTask*);                 // 0x455000
    void ComputeVehiclePotentialCollisionResponse(CEvent*, CTask*, CTask*); // 0x455220
    void ComputeVehiclePotentialPassiveCollisionResponse(CEvent*, CTask*, CTask*); // 0x455A0C
    void ComputeVehicleHitAndRunResponse(CEvent*, CTask*, CTask*);        // 0x455ACC (ret)
    void ComputeShotFiredResponse(CEvent*, CTask*, CTask*);               // 0x455AD0
    void ComputeReviveResponse(CEvent*, CTask*, CTask*);                  // 0x455F34
    void ComputeChatPartnerResponse(CEvent*, CTask*, CTask*);             // 0x45605C
    void ComputeSexyPedResponse(CEvent*, CTask*, CTask*);                 // 0x4560F0
    void ComputeSexyVehicleResponse(CEvent*, CTask*, CTask*);             // 0x45615C
    void ComputePedToChaseResponse(CEvent*, CTask*, CTask*);              // 0x45620C
    void ComputePedToFleeResponse(CEvent*, CTask*, CTask*);               // 0x4562BC
    void ComputeAttractorResponse(CEvent*, CTask*, CTask*);               // 0x456348
    void ComputePotentialPedCollideResponse(CEvent*, CTask*, CTask*);     // 0x4563DC
    void ComputePedEnteredVehicleResponse(CEvent*, CTask*, CTask*);       // 0x456598
    void ComputeVehicleToStealResponse(CEvent*, CTask*, CTask*);          // 0x456864
    void ComputeKnockOffBikeResponse(CEvent*, CTask*, CTask*);            // 0x4568B4
    void ComputeGunAimedAtResponse(CEvent*, CTask*, CTask*);              // 0x456F84
    void ComputeScriptCommandResponse(CEvent*, CTask*, CTask*);           // 0x4574E4
    void ComputeVehicleDiedResponse(CEvent*, CTask*, CTask*);             // 0x457658
    void ComputePedFriendResponse(CEvent*, CTask*, CTask*);               // 0x457708
    void ComputePedThreatResponse(CEvent*, CTask*, CTask*);               // 0x45781C
    void ComputeSeenCopResponse(CEvent*, CTask*, CTask*);                 // 0x4580A4
    void ComputePedThreatBadlyLitResponse(CEvent*, CTask*, CTask*);       // 0x45816C
    void ComputePedSoundQuietResponse(CEvent*, CTask*, CTask*);           // 0x4581D4
    void ComputeLowHealthResponse(CEvent*, CTask*, CTask*);               // 0x458260
    void ComputeReallyLowHealthResponse(CEvent*, CTask*, CTask*);         // 0x4582DC
    void ComputeLowAngerAtPlayerResponse(CEvent*, CTask*, CTask*);        // 0x458358
    void ComputeHighAngerAtPlayerResponse(CEvent*, CTask*, CTask*);       // 0x458458
    void ComputeOnFireResponse(CEvent*, CTask*, CTask*);                  // 0x458558
    void ComputeBuildingCollisionPassiveResponse(CEvent*, CTask*, CTask*); // 0x4585C4 (ret)
    void ComputeWaterCannonResponse(CEvent*, CTask*, CTask*);             // 0x4585C8
    void ComputeInWaterResponse(CEvent*, CTask*, CTask*);                 // 0x4586DC
    void ComputeInteriorUseInfoResponse(CEvent*, CTask*, CTask*);         // 0x45870C
    void ComputeSignalAtPedResponse(CEvent*, CTask*, CTask*);             // 0x45874C
    void ComputePassObjectResponse(CEvent*, CTask*, CTask*);              // 0x45878C
    void ComputeCreatePartnerTaskResponse(CEvent*, CTask*, CTask*);       // 0x4587C8
    void ComputePlayerWantedLevelResponse(CEvent*, CTask*, CTask*);       // 0x458884
    void ComputeVehicleOnFireResponse(CEvent*, CTask*, CTask*);           // 0x4588B4
    void ComputeCopCarBeingStolenResponse(CEvent*, CTask*, CTask*);       // 0x458BDC
    void ComputeVehicleDamageResponse(CEvent*, CTask*, CTask*);           // 0x458C84
    void ComputeSpecialResponse(CEvent*, CTask*, CTask*);                 // 0x4590D4
    void ComputeGotKnockedOverByCarResponse(CEvent*, CTask*, CTask*);     // 0x4593EC
    void ComputeObjectCollisionPassiveResponse(CEvent*, CTask*, CTask*);  // 0x45959C
    void ComputeCarUpsideDownResponse(CEvent*, CTask*, CTask*);           // 0x459624
    void ComputePotentialWalkIntoFireResponse(CEvent*, CTask*, CTask*);   // 0x4596C4
    void ComputeShotFiredWhizzedByResponse(CEvent*, CTask*, CTask*);      // 0x4597E4
    void ComputeFireNearbyResponse(CEvent*, CTask*, CTask*);              // 0x459904
    void ComputeSeenPanickedPedResponse(CEvent*, CTask*, CTask*);         // 0x459950
    void ComputeAreaCodesResponse(CEvent*, CTask*, CTask*);               // 0x459A80
    void ComputeOnEscalatorResponse(CEvent*, CTask*, CTask*);             // 0x459AC4
    void ComputeDangerResponse(CEvent*, CTask*, CTask*);                  // 0x459B14
    void ComputeDontJoinGroupResponse(CEvent*, CTask*, CTask*);           // 0x459C00
};

VALIDATE_SIZE(CEventHandler, 0x60);
VALIDATE_OFFSET(CEventHandler, m_history, 0x8);
VALIDATE_OFFSET(CEventHandler, m_pTaskPhysResponse, 0x38);
VALIDATE_OFFSET(CEventHandler, m_pTaskEventResponse, 0x40);
VALIDATE_OFFSET(CEventHandler, m_pTaskSecondaryAim, 0x48);
VALIDATE_OFFSET(CEventHandler, m_pTaskSecondarySay, 0x50);
VALIDATE_OFFSET(CEventHandler, m_pTaskSecondaryPartialAnim, 0x58);
