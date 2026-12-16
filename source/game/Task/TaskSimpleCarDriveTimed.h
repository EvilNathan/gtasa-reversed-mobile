#pragma once

#include "../../core/Types.h"
#include "TaskSimpleCarDrive.h" // CTaskSimpleCarDrive (base),
                                // CTaskTimer, CTask/CTaskSimple
                                // via TaskAttack.h

// CTaskSimpleCarDriveTimed — original in Task/TaskCar.cpp
// (DWARF decl Task/TaskCar.h:1383, size 0x88). All 6 ledger
// symbols reimplemented in TaskSimpleCarDriveTimed.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified before starting). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 719 (0x2CF). A CTaskSimpleCarDrive with a time
// budget: ProcessPed starts m_timer for m_iTime ms on first
// call, returns true (finished, base not called) once the
// timer is out of time, and otherwise tail-delegates to
// CTaskSimpleCarDrive::ProcessPed. The ctor/dtor were inline
// in the original header (INFERENSI: no C1/C2/D1/D2 symbol
// in the locked build; vtable _ZTV24CTaskSimpleCarDriveTimed
// @ 0x82BE48 slot 0 is CTaskSimpleCarDrive D2 and slot 1 the
// weak own D0 0x3FEFC4, which calls the base D2 then
// CTask::operator delete — TERAMATI); both are inline here
// too, and the 5 out-of-line ledger bodies are weak in the
// .cpp, matching the locked build. Whether the ctor's time
// argument had a default value is BELUM TERBUKTI (DWARF
// carries none; call sites pass e.g. 2000 or 0), so none is
// declared here.
//
// Quirks kept (TERAMATI): the ctor passes utility=nullptr
// and driveAnyCar=false to the base (so the base bop fields
// and flag bits 6-7 stay uninitialised) and zeroes only
// m_timer's start/duration/active/stopped — timer pad bytes
// 0x82..0x83 and tail bytes 0x84..0x87 keep allocation
// contents. Clone/CreateTask
// rebuild through the ctor, so all base drive/bop state and
// the timer reset; only vehicle and m_iTime carry over.
// ProcessPed's timer Start does not clear m_bIsStopped, so a
// stopped timer (even one that was never active) resumes
// with start=now and its full duration; the out-of-time
// comparison is unsigned (start+duration <= now). Serialize
// writes type, vehicle pool ref (-1 for a null vehicle,
// unlike the SetTempAction sibling) and m_iTime; the timer
// is not saved.
//
// Layout conflict (do not edit that file from here; dedupe
// when integrating): DWARF puts m_iTime at 0x74, reusing the
// base tail padding past the flags byte at 0x70, with
// m_timer at 0x78. The repo CTaskSimpleCarDrive header
// spells that padding out as m_pad71[7], so declaring
// m_iTime here would push it to 0x78. It is therefore
// accessed at raw offset 0x74 (m_pad71[3..6]) and only
// m_timer is a real member; the overlay struct below
// validates both offsets. Dedupe: drop m_pad71 from
// TaskSimpleCarDrive.h and declare m_iTime here;
// offsets/size are unchanged.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskSimpleCarDrive/CTaskTimer come from
//   TaskSimpleCarDrive.h (CTask/CTaskSimple from
//   TaskAttack.h through it); do not include TaskManager.h
//   or TaskComplexFollowNodeRoute.h in the same TU (second
//   CTaskComplex/CTaskTimer layouts).
// - Several TUs inline-construct this class via a weak
//   extern vtable reference (TaskComplexWander.cpp,
//   TaskComplexEnterCar.cpp, TaskComplexLeaveCar.cpp,
//   TaskComplexEnterCarAsPassengerWait.cpp,
//   TaskComplexUseWaterCannon.cpp,
//   TaskComplexFollowLeaderAnyMeans.cpp, PedIntelligence.cpp)
//   and Task.cpp reaches CreateTask through an asm label;
//   point them at this header at dedupe. tests/
//   collision_stubs.cpp carries weak inert stubs for
//   CreateTask and the vtable.
// - CPed/CVehicle are forward-declared only (via
//   TaskAttack.h); externals are reached via asm labels with
//   the original mangled names in the .cpp.

class CTaskSimpleCarDriveTimed : public CTaskSimpleCarDrive {
public:
    // int32 m_iTime; // 0x74, in base m_pad71[3..6], see above
    CTaskTimer m_timer; // 0x78
    // 0x84..0x87 tail padding (untouched by ctor)

    // Inline in the original (TaskCar.h:1387); no ctor symbol
    // in the locked build (TERAMATI). Base ctor with
    // utility=nullptr, driveAnyCar=false, then m_iTime and a
    // zeroed timer (pad bytes untouched, quirk). The int arg
    // is const int in DWARF (same mangling); its name is
    // INFERENSI (DWARF carries none).
    inline __attribute__((always_inline))
    CTaskSimpleCarDriveTimed(CVehicle* vehicle, int32 time)
        : CTaskSimpleCarDrive(vehicle, nullptr, false) {
        *reinterpret_cast<int32*>(m_pad71 + 3) = time; // 0x74
        m_timer.m_bIsActive = 0;  // 0x80, halfword with 0x81
        m_timer.m_bIsStopped = 0; // 0x81
        m_timer.m_iStartTime = 0; // 0x78, qword with 0x7C
        m_timer.m_iDuration = 0;  // 0x7C
    }
    // Inline in the original; only the weak D0 0x3FEFC4 is
    // emitted (base D2, then CTask operator delete —
    // TERAMATI). Slot 0 stays the base D2 in the original;
    // this TU's vtable slot 0 is the generated D1/D2 pair
    // forwarding to it (extra weak symbols, see report).
    ~CTaskSimpleCarDriveTimed() override {}

    // Weak 0x3FEFE8. Fresh ctor state; only vehicle and
    // m_iTime copied (quirk).
    CTask* Clone() const override;
    // Weak 0x3FF044, returns 719.
    int32 GetTaskType() const override;
    // Weak 0x3FF04C. Type, vehicle ref (-1 if null), m_iTime.
    void Serialize() override;
    // Weak 0x3FF18C. Starts/resumes m_timer; true when out
    // of time, else the base ProcessPed result.
    bool ProcessPed(CPed* ped) override;

    // Weak 0x587B60. Loads vehicle ref, then m_iTime.
    static CTask* CreateTask();
};
VALIDATE_SIZE(CTaskSimpleCarDriveTimed, 0x88);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCarDriveTimed, m_timer, 0x78);
VALIDATE_OFFSET(CTaskSimpleCarDrive, m_pad71, 0x71);
#pragma GCC diagnostic pop

// Overlay of the own members (see layout conflict above);
// validates the offsets read from DWARF/disassembly.
struct alignas(8) CTaskSimpleCarDriveTimedTail {
    uint8 m_pad00[0x74];
    int32 m_iTime;      // 0x74
    CTaskTimer m_timer; // 0x78
    uint8 m_pad84[4];   // 0x84
};
VALIDATE_SIZE(CTaskSimpleCarDriveTimedTail, 0x88);
VALIDATE_OFFSET(CTaskSimpleCarDriveTimedTail, m_iTime, 0x74);
VALIDATE_OFFSET(CTaskSimpleCarDriveTimedTail, m_timer, 0x78);
