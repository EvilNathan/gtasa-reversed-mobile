#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskTimer, CPathFind/ThePaths, CTask/CTaskSimple (via TaskAttack.h)

// CTaskSimpleCreateCarAndGetIn — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:1612, size 0x40). All 9 ledger
// symbols reimplemented in TaskSimpleCreateCarAndGetIn.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 832 (0x340). ProcessPed finds the path node
// closest to m_vPedPos; while none is found it runs m_timer
// (2000 ms) and finishes when the timer expires. Once found
// it stores the node position in m_vPos, and (only while no
// vehicle exists yet) refuses to spawn while that position
// or the ped is camera-visible or the ped position is not
// clear. It then stands the ped still, requests the car
// model until loaded (streaming status 1), creates the car
// for script and puts the ped in as driver. While the
// vehicle entity flags at +0x28 have any of 0x40004 set the
// task stays unfinished; once clear it cleans the vehicle
// up and finishes (flag meaning INFERENSI from siblings:
// entity flags word, bits 2 and 18).
//
// Quirks kept (TERAMATI): the ctor and Clone leave m_vPos
// and the timer pad bytes 0x3E..0x3F untouched; Clone does
// not copy m_pVehicle/m_vPos/the timer; MakeAbortable
// always returns true; the dtor does not null m_pVehicle
// after cleanup (ProcessPed does); a null return from
// CreateCarForScript would be dereferenced at +0x28 with no
// check; the timer Start path does not clear m_bIsStopped
// (the stopped branch then re-arms the start time), and
// the expiry comparison is unsigned.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h and CTaskTimer
//   from TaskComplexFollowNodeRoute.h (which also defines
//   CTaskComplex/CPointRoute — do not include
//   PedGeometryAnalyser.h together with this header).
//   TaskSimpleCarDrive.h/TaskSimpleInAir.h carry their own
//   CTaskTimer layouts; do not include them with this one.
// - CPed/CVehicle/CEvent are forward-declared only; the
//   .cpp reaches their fields by raw offset (each offset
//   noted). Externals are reached via asm labels with the
//   original mangled names.
// - TaskComplexCarDrive.cpp and
//   TaskComplexGoToPointAnyMeans.cpp construct this class
//   through an asm-label ctor with a 0x40 allocation, and
//   tests/collision_stubs.cpp carries a weak inert ctor;
//   switch the callers to this header at dedupe.

class CTaskSimpleCreateCarAndGetIn : public CTaskSimple {
public:
    CVector m_vPedPos;        // 0x10
    int32 m_iDesiredCarModel; // 0x1C
    CVehicle* m_pVehicle;     // 0x20
    // Anonymous union: the repo CVector zero-initialises,
    // the original leaves m_vPos untouched in the ctor.
    union { CVector m_vPos; }; // 0x28
    CTaskTimer m_timer;        // 0x34, pad 0x3E..0x3F untouched

    CTaskSimpleCreateCarAndGetIn(const CVector& vPedPos,
                                 int32 iDesiredCarModel); // 0x615B04 (C1/C2)
    ~CTaskSimpleCreateCarAndGetIn() override; // 0x615B64 / D0 0x615BE8

    CTask* Clone() const override;      // 0x617320
    int32 GetTaskType() const override; // 0x61738C, returns 832
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x617394
    bool ProcessPed(CPed* ped) override;              // 0x615C74
};
VALIDATE_SIZE(CTaskSimpleCreateCarAndGetIn, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleCreateCarAndGetIn, m_vPedPos, 0x10);
VALIDATE_OFFSET(CTaskSimpleCreateCarAndGetIn, m_iDesiredCarModel,
                0x1C);
VALIDATE_OFFSET(CTaskSimpleCreateCarAndGetIn, m_pVehicle, 0x20);
VALIDATE_OFFSET(CTaskSimpleCreateCarAndGetIn, m_vPos, 0x28);
VALIDATE_OFFSET(CTaskSimpleCreateCarAndGetIn, m_timer, 0x34);
#pragma GCC diagnostic pop
