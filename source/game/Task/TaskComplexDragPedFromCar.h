#pragma once

#include "../../core/Types.h"
#include "TaskComplexEnterCar.h" // CTaskComplexEnterCar (0x70)

// CTaskComplexDragPedFromCar — original in Task/TaskCar.cpp
// (DWARF decl Task/TaskCar.h:445, size 0x78, public base
// CTaskComplexEnterCar). All 11 ledger symbols reimplemented
// in TaskComplexDragPedFromCar.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 703. The ctor is EnterCar(nullptr, false, false,
// true, false) inlined (quitAfterDraggingPedOut set, no
// vehicle yet) plus the registered target ped and the int
// argument stored into the base m_iDraggedPedDownTime (0x30).
// CreateFirstSubTask adopts the target ped's vehicle as
// m_pTargetVehicle, sets asDriver from whether the target is
// the vehicle's driver, forces quitAfterDraggingPedOut, picks
// m_iTargetSeat, then delegates to
// CTaskComplexEnterCar::CreateFirstSubTask. ControlSubTask
// aborts the subtask and finishes (CTaskSimpleNone) once the
// target ped is out of the vehicle, unless getting-in flags
// were already set (m_nNumGettingInSet != 0), in which case
// it delegates to the base. MakeAbortable/CreateNextSubTask/
// CreateNextSubTask_AfterSimpleCarAlign are inherited from
// CTaskComplexEnterCar (vtable TERAMATI at 0x836068).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplexEnterCar comes from TaskComplexEnterCar.h;
//   CTaskComplex/CTask from TaskComplexFollowNodeRoute.h /
//   TaskAttack.h via it. Do not include TaskManager.h in the
//   same TU (duplicate CTaskComplex).
// - CPed/CVehicle are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   The inline-constructed CTaskSimpleNone gets its vtable
//   pointer from a weak extern reference to the original
//   vtable symbol, so host tests link without stubbing it.
// - EventHandler.cpp, TaskComplexKillPedOnFoot.cpp and
//   TaskComplexArrestPed.cpp already reach this ctor through
//   local asm-label stand-ins; Task.cpp does the same for
//   CreateTask. Those resolve to the definitions here.

class CPed;

class CTaskComplexDragPedFromCar : public CTaskComplexEnterCar {
public:
    // draggedPedDownTime is stored raw into the base
    // m_iDraggedPedDownTime; the target reference is
    // registered only when non-null (TERAMATI).
    CTaskComplexDragPedFromCar(CPed* targetPed,
                               int32 draggedPedDownTime);
    // 0x600AEC (C1/C2)
    // Cleans up the target reference, then the base dtor
    // cleans up the vehicle reference (TERAMATI).
    ~CTaskComplexDragPedFromCar() override; // 0x600B84 / D0 0x600BC4

    // Fresh ctor with the stored fields; move state, flags
    // and seat reset to ctor defaults (TERAMATI).
    CTask* Clone() const override;      // 0x60A4A4
    int32 GetTaskType() const override; // 0x60A54C, returns 703
    // CTaskSimpleNone when there is no target ped, it has no
    // vehicle, it is not flagged in-vehicle, or it is neither
    // passenger nor driver of its vehicle (TERAMATI).
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x600C0C
    // A null subtask is dereferenced on the abort path
    // (quirk, TERAMATI).
    CTask* ControlSubTask(CPed* ped) override;     // 0x600D38
    void Serialize() override;                     // 0x60A554

    static CTask* CreateTask(); // 0x586F54

    // Declared in the original header (DWARF :462/:463) but
    // only ever inlined — no out-of-line symbol in the
    // ledger, so the bodies are inline here too.
    // GetTargetPed is non-const in the original (DWARF).
    CPed* GetTargetPed() { return m_pTargetPed; }
    // Both inlined call sites (0x5E3258, 0x659344) read only
    // flag bit 2 at +0x20 (TERAMATI); the polarity is
    // INFERENSI: the bit starts set in the ctor and the base
    // clears it once the ped has been dragged out, so
    // achieved means the bit is clear. BELUM TERBUKTI on
    // device.
    bool AchievedDragPedFromCar() const {
        return !m_bQuitAfterDraggingPedOut;
    }

public: // protected in the original (DWARF :478)
    CPed* m_pTargetPed; // 0x70
};
VALIDATE_SIZE(CTaskComplexDragPedFromCar, 0x78);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexDragPedFromCar, m_pTargetPed, 0x70);
#pragma GCC diagnostic pop
