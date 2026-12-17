#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexProstituteSolicit — original in
// Task/TaskGangs.cpp (DWARF decl Task/TaskGangs.h:839, size
// 0x40). All 15 ledger symbols reimplemented in
// TaskComplexProstituteSolicit.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1309 (0x51d). Subtask types created/handled here:
// 203 stand still, 700 enter car as passenger, 704 leave car,
// 725 car drive, 907 seek entity (inline-constructed
// CTaskComplexSeekEntity<CEntitySeekPosCalculatorXYOffset>),
// 920 turn to face entity, 1302 (handled by CreateSubTask as
// nullptr). IsTaskValid/GetRidOfPlayerProstitute are static
// (TERAMATI: no this use; call sites pass only the ped args).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in
//   the same TU).
// - CPed/CEvent are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   The inline-constructed 907 subtask gets its vtable
//   pointers from weak extern references to the original
//   vtable symbols, so host tests link without stubbing them.

class CPed;
class CEvent;

class CTaskComplexProstituteSolicit : public CTaskComplex {
public:
    static const float ms_fMaxSolicitDistanceSqr;    // 0x760860, 100
    static const int32 ms_iGiveUpTime;               // 0x760864, 10000
    static const float ms_fMaxSolicitSpeedSqr;       // 0x760868, 4
    static const float ms_fSlowEnoughSpeedForSexSqr; // 0x76086C, 0.5625
    static const float ms_fMinSecludedDistForSexSqr; // 0x760870, 400
    static const float ms_fTooCloseDistForSexSqr;    // 0x760874, 56.25
    static const int32 ms_iScanForPedsFreq;          // 0x760878, 1000
    static const float ms_fGiveUpDistanceSqr;        // 0x76087C, 16
    static const int32 ms_iChargePerSec;             // 0x760880, 2
    static const int32 ms_iHealthPerSec;             // 0x760884, 2
    static const int32 ms_iShagFreqSlow;             // 0x760888, 850
    static const int32 ms_iShagFreqMid;              // 0x76088C, 450
    static const int32 ms_iShagFreqFast;             // 0x760890, 120

    // m_InitialVehiclePos and the top three flag bits are left
    // as whatever the allocation contained (quirk, TERAMATI);
    // the ctor writes (flags & 0xe000) | 0x2c0, so
    // firstTime/waitAfterEnteringCar/doSexAudio start set and
    // all other low flag bits start cleared.
    // The punter reference is registered unconditionally
    // (even when null, TERAMATI).
    CTaskComplexProstituteSolicit(CPed* punter); // 0x62FA90
    // Clears the player ped intelligence slot at +0xC8
    // (whatever it points to) and the sex-cam flag; the
    // punter reference itself is never cleaned up (quirk).
    ~CTaskComplexProstituteSolicit() override; // 0x62FAF0 / D0 0x62FB58

    CTask* Clone() const override;        // 0x6314D8
    int32 GetTaskType() const override;   // 0x63154C, returns 1309
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x62FBC8
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x630174
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x62FDDC
    CTask* ControlSubTask(CPed* ped) override;     // 0x630424
    void Serialize() override;                     // 0x631554

    static bool IsTaskValid(CPed* ped, CPed* punter); // 0x62FC0C
    static void GetRidOfPlayerProstitute();           // 0x62FD98

public: // protected in the original (DWARF)
    CPed* m_pPunterPed; // 0x18
    // Union so the ctor leaves it untouched (CVector has
    // default member initialisers); see quirk note above.
    union {
        CVector m_InitialVehiclePos; // 0x20
    };
    uint32 m_iLastTimeCarMoving;    // 0x2C
    uint32 m_iNextTimeToScanForPeds; // 0x30
    uint32 m_iSecondsCounter;       // 0x34
    int16 m_iShaggingFreq;          // 0x38
    int16 m_iShagTimeLeft;          // 0x3A
    uint16 m_bWaitingToStopInSecludedSpot : 1; // 0x3C bit0
    uint16 m_bHavingSex : 1;                   // bit1
    uint16 m_bHadEnough : 1;                   // bit2
    uint16 m_bPedsNearby : 1;                  // bit3
    uint16 m_bPedsReallyNear : 1;              // bit4
    uint16 m_bCopNearby : 1;                   // bit5
    uint16 m_bFirstTime : 1;                   // bit6
    uint16 m_bWaitAfterEnteringCar : 1;        // bit7
    uint16 m_bSexCamModeEnabled : 1;           // bit8
    uint16 m_bDoSexAudio : 1;                  // bit9
    uint16 m_bAgreedToSex : 1;                 // bit10
    uint16 m_bNoMoreHealth : 1;                // bit11
    uint16 m_bHavePrintedSecludedMessage : 1;  // bit12
    // bits13..15 untouched by the ctor (quirk, TERAMATI)

protected:
    CTask* CreateSubTask(int32 type, CPed* ped); // 0x62FEBC
};
VALIDATE_SIZE(CTaskComplexProstituteSolicit, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexProstituteSolicit, m_pPunterPed, 0x18);
VALIDATE_OFFSET(CTaskComplexProstituteSolicit, m_InitialVehiclePos,
                0x20);
VALIDATE_OFFSET(CTaskComplexProstituteSolicit,
                m_iLastTimeCarMoving, 0x2C);
VALIDATE_OFFSET(CTaskComplexProstituteSolicit,
                m_iNextTimeToScanForPeds, 0x30);
VALIDATE_OFFSET(CTaskComplexProstituteSolicit, m_iSecondsCounter,
                0x34);
VALIDATE_OFFSET(CTaskComplexProstituteSolicit, m_iShaggingFreq,
                0x38);
VALIDATE_OFFSET(CTaskComplexProstituteSolicit, m_iShagTimeLeft,
                0x3A);
#pragma GCC diagnostic pop
