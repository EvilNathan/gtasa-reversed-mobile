#pragma once

#include "../../core/Types.h"

// CGroupEventHandler — original in Peds/PedGroup.cpp (DWARF
// source_file for all 32 ledger rows). All 32 ledger symbols
// reimplemented in GroupEventHandler.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims TERAMATI (disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Every function is static (no this in any ledger mangling).
// Return type CTaskAllocator* is INFERENSI from the returned
// allocator-or-null pattern (TERAMATI in x0); helpers that
// never allocate return nullptr. IsKillTaskAppropriate
// returns bool (TERAMATI w0 0/1).
//
// Integration conflicts (dedupe when integrating; do not edit
// those files from here):
// - CPed/CPedGroup/CEvent/CEventGroupEvent/CTaskAllocator/
//   CVehicle are forward-declared only; fields are reached by
//   raw offset in the .cpp. Placeholder definitions of some of
//   these in other repo headers must be merged later.
// - CPedGroupIntelligence::SetTask is already reversed in
//   PedGroupIntelligence.cpp; it is called here through an
//   asm-label declaration (this = group+0x60, INFERENSI; the
//   original leaves x0 unset because SetTask ignores this).
// - Class size: no DWARF size was read for this statics-only
//   class; sizeof==1 is BELUM TERBUKTI.

class CPed;
class CPedGroup;
class CEvent;
class CEventGroupEvent;
class CTaskAllocator;

class CGroupEventHandler {
public:
    // Ledger symbols in address order.
    static CTaskAllocator* ComputeEventResponseTasks(const CEventGroupEvent&, CPedGroup*); // 0x5AEAB0
    static CTaskAllocator* ComputeResponseLeaderEnteredCar(const CEvent&, CPedGroup*, CPed*); // 0x5AED1C
    static CTaskAllocator* ComputeResponseLeaderExitedCar(const CEvent&, CPedGroup*, CPed*); // 0x5AF554
    static CTaskAllocator* ComputeResponsLeaderQuitEnteringCar(const CEvent&, CPedGroup*, CPed*); // 0x5AF868
    static CTaskAllocator* ComputeResponseLeaderEnterExit(const CEvent&, CPedGroup*, CPed*); // 0x5AF9C4
    static CTaskAllocator* ComputeResponsePedThreat(const CEvent&, CPedGroup*, CPed*); // 0x5AFAB4
    static CTaskAllocator* ComputeResponsePedFriend(const CEvent&, CPedGroup*, CPed*); // 0x5AFC28
    static CTaskAllocator* ComputeResponseSeenCop(const CEvent&, CPedGroup*, CPed*); // 0x5AFDD4
    static CTaskAllocator* ComputeResponseDamage(const CEvent&, CPedGroup*, CPed*); // 0x5AFE84
    static CTaskAllocator* ComputeResponseSexyPed(const CEvent&, CPedGroup*, CPed*); // 0x5AFFB8
    static CTaskAllocator* ComputeResponseGunAimedAt(const CEvent&, CPedGroup*, CPed*); // 0x5B0188
    static CTaskAllocator* ComputeResponseShotFired(const CEvent&, CPedGroup*, CPed*); // 0x5B02A4
    static CTaskAllocator* ComputeResponseDraggedOutCar(const CEvent&, CPedGroup*, CPed*); // 0x5B0364
    static CTaskAllocator* ComputeResponseVehicleDamage(const CEvent&, CPedGroup*, CPed*); // 0x5B0468
    static CTaskAllocator* ComputeResponseNewGangMember(const CEvent&, CPedGroup*, CPed*); // 0x5B056C
    static CTaskAllocator* ComputeResponsePlayerCommand(const CEvent&, CPedGroup*, CPed*); // 0x5B0704
    static CTaskAllocator* ComputeResponseDanger(const CEvent&, CPedGroup*, CPed*); // 0x5B081C
    static CTaskAllocator* ComputeLeanOnVehicleResponse(const CEvent&, CPedGroup*, CPed*); // 0x5B087C
    static CTaskAllocator* ComputeKillThreatsBasicResponse(CPedGroup*, CPed*, CPed*, uint8); // 0x5B08FC
    static CTaskAllocator* ComputeFleePedResponse(CPedGroup*, CPed*, CPed*, uint8); // 0x5B0978
    static CTaskAllocator* ComputeStareResponse(CPedGroup*, CPed*, CPed*, int32, int32); // 0x5B0AD0
    static CTaskAllocator* ComputeHassleThreatResponse(CPedGroup*, CPed*, CPed*, bool); // 0x5B0C24
    static CTaskAllocator* ComputeMemberResponses(const CEvent&, CPedGroup*, CPed*); // 0x5B0E40
    static CTaskAllocator* ComputeDrivebyResponse(CPedGroup*, CPed*, CPed*); // 0x5B0F58
    static CTaskAllocator* ComputeDoDealResponse(CPedGroup*, CPed*, CPed*); // 0x5B0F8C
    static CTaskAllocator* ComputeGreetResponse(CPedGroup*, CPed*, CPed*); // 0x5B125C
    static CTaskAllocator* ComputeHandSignalResponse(CPedGroup*, CPed*, CPed*); // 0x5B1550
    static CTaskAllocator* ComputeHassleSexyPedResponse(CPedGroup*, CPed*, CPed*); // 0x5B160C
    static CTaskAllocator* ComputeKillPlayerBasicResponse(CPedGroup*, CPed*, CPed*, uint8); // 0x5B16F8
    static CTaskAllocator* ComputeResponseGather(const CEvent&, CPedGroup*, CPed*); // 0x5B188C
    static bool IsKillTaskAppropriate(CPedGroup*, CPed*); // 0x5B19E8
    static CTaskAllocator* ComputeWalkAlongsideResponse(CPedGroup*, CPed*, CPed*); // 0x5B1B10
};

VALIDATE_SIZE(CGroupEventHandler, 0x1);
