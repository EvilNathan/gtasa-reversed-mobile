#pragma once

#include "../../core/Types.h"
#include "TaskSimpleCarDrive.h" // CTaskSimpleCarDrive (base),
                                // CTask/CTaskSimple via TaskAttack.h

// CTaskSimpleCarSetTempAction — original in Task/TaskCar.cpp
// (DWARF decl Task/TaskCar.h:1906, size 0x80). All 11 ledger
// symbols reimplemented in TaskSimpleCarSetTempAction.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 723 (0x2D3). The ctor is the base
// CTaskSimpleCarDrive ctor inlined with utility=nullptr and
// driveAnyCar=false (TERAMATI: it calls CTaskSimple's ctor
// directly and replicates the base field init, including the
// uninitialised bop fields and flag bits 6-7), then stores
// m_iAction/m_iTime. ProcessPed adopts the ped's vehicle
// (CPed+0x708) when m_pTargetVehicle is null, delegates to the
// base, and then drives the vehicle's autopilot temp action
// (CVehicle+0x4EB TempAction byte, +0x4EC TempActionFinish;
// names from Vehicles/Vehicle.h in this repo): base finished
// (true) clears TempAction and stamps TempActionFinish=now
// (not now+m_iTime, quirk) and returns true, or false when
// there is no vehicle; base not finished (false) with a
// pending m_iAction writes it truncated to a byte, stamps
// TempActionFinish=now+m_iTime, clears m_iAction (m_iTime is
// kept, quirk) and returns false; with no pending action it
// returns whether TempAction is already 0. MakeAbortable
// delegates to the base and, when that returns true and a
// vehicle is set, likewise clears TempAction and stamps
// TempActionFinish=now; m_iAction is not cleared there
// (quirk). Clone/CreateTask rebuild through the ctor, so all
// base drive/bop state resets (quirk). Serialize writes type,
// vehicle pool ref, m_iAction, m_iTime; unlike some sibling
// tasks it calls GettPoolVehicleRef even for a null vehicle,
// with no -1 substitution (quirk, TERAMATI). The D1/D2 body
// at 0x608750 is byte-identical to the base dtor (the derived
// dtor is empty); D0 tail-calls CTask::operator delete.
//
// Layout conflict (do not edit that file from here; dedupe
// when integrating): DWARF puts m_iAction at 0x74, reusing
// the base tail padding past the flags byte at 0x70, with
// m_iTime at 0x78. The repo CTaskSimpleCarDrive header
// spells that padding out as m_pad71[7], so declaring
// m_iAction here would push it to 0x78. It is therefore
// accessed at raw offset 0x74 (m_pad71[3..6]) in the .cpp
// and only m_iTime is a real member. Dedupe: drop m_pad71
// from TaskSimpleCarDrive.h and declare m_iAction here;
// offsets/size are unchanged.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskSimpleCarDrive/CTaskTimer come from
//   TaskSimpleCarDrive.h; do not include
//   TaskComplexFollowNodeRoute.h in the same TU (it carries a
//   second CTaskTimer layout). CTaskComplex is not needed
//   here.
// - CPed/CVehicle/CEvent are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted)
//   and externals via asm labels with the original mangled
//   names.

class CTaskSimpleCarSetTempAction : public CTaskSimpleCarDrive {
public:
    // int32 m_iAction; // 0x74, in base m_pad71[3..6], see above
    int32 m_iTime;      // 0x78
    // 0x7C..0x7F tail padding (untouched by the ctor)

    // Base ctor with utility=nullptr, driveAnyCar=false
    // (inlined in the original, TERAMATI). The int args are
    // const int in DWARF (same mangling); parameter names are
    // INFERENSI (DWARF carries none).
    CTaskSimpleCarSetTempAction(CVehicle* vehicle, int32 action,
                                int32 time); // 0x6084F0 (C1/C2)
    ~CTaskSimpleCarSetTempAction() override; // 0x608750/D0 0x60859C

    CTask* Clone() const override;      // 0x60CA64
    int32 GetTaskType() const override; // 0x60CB1C, returns 723
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x6085C0
    bool ProcessPed(CPed* ped) override;              // 0x608608
    void Serialize() override;                        // 0x60CB24

    static CTask* CreateTask(); // 0x587DE0
};
VALIDATE_SIZE(CTaskSimpleCarSetTempAction, 0x80);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarSetTempAction, m_iTime, 0x78);
VALIDATE_OFFSET(CTaskSimpleCarDrive, m_pad71, 0x71);
#pragma GCC diagnostic pop
