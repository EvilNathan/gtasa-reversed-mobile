#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

// CVehicleAnimGroup — original in Vehicles/VehicleAnimGroupData.h
// (DWARF decl line 18, size 0x94, no vtable TERAMATI: no
// _ZTV17CVehicleAnimGroup symbol). All 3 ledger rows are
// reimplemented in VehicleAnimGroup.cpp from the arm64
// disassembly + DWARF of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Layout (DWARF members, same as the copy in HandlingDataMgr.h):
//   int8   m_firstGroup              0x00
//   int8   m_secondGroup             0x01
//   int32  m_flags                   0x04 (bit per anim class,
//                                         see GetGroup)
//   int32  m_specialFlags            0x08 (untouched by these 3)
//   float  m_criticalBlendTimes[5]   0x0C
//   float  m_processDoorStartTimes[4] 0x20 (untouched here)
//   float  m_processDoorStopTimes[4]  0x30 (untouched here)
//   CVector m_offsets[7]             0x40 (door-offset cache)
//
// Integration conflict (do not edit that file from here; dedupe
// when integrating — this is the owning header):
// - Vehicles/HandlingDataMgr.h defines its own struct
//   CVehicleAnimGroup (identical layout, no methods) plus
//   CVehicleAnimGroupData::m_vehicleAnimGroups; including both
//   headers in one TU is a redefinition until HandlingDataMgr.h
//   drops its copy and includes this one.
// - DWARF also declares two ctors (VehicleAnimGroupData.h:53/71)
//   with no out-of-line symbol in the target (inlined into
//   _GLOBAL__sub_I_VehicleAnimGroupData.cpp, TERAMATI) and no
//   ledger row, so their bodies are BELUM TERBUKTI and not
//   declared here.
class CVehicleAnimGroup {
public:
    int8 m_firstGroup;   // 0x00
    int8 m_secondGroup;  // 0x01
    // 0x02..0x03 padding
    int32 m_flags;       // 0x04
    int32 m_specialFlags; // 0x08
    float m_criticalBlendTimes[5];    // 0x0C
    float m_processDoorStartTimes[4]; // 0x20
    float m_processDoorStopTimes[4];  // 0x30
    CVector m_offsets[7];             // 0x40

    // 0x6B6F24. Returns m_secondGroup when the flag bit for the
    // anim's class is set in m_flags, else m_firstGroup (both
    // sign-extended from int8; DWARF return type int).
    int32 GetGroup(int32 animId);
    // 0x6B6F74. One of m_criticalBlendTimes[0..4] by anim class,
    // 0.0f for anims with no critical blend time.
    float ComputeCriticalBlendTime(int32 animId);
    // 0x6B6FB4. Cached m_offsets[door]; on a zero cache entry it
    // is filled from the last keyframe translation of the door
    // anim (see VehicleAnimGroup.cpp). `door` is not range
    // checked (quirk TERAMATI).
    CVector ComputeAnimDoorOffsets(int32 door);
};
VALIDATE_SIZE(CVehicleAnimGroup, 0x94);
VALIDATE_OFFSET(CVehicleAnimGroup, m_firstGroup, 0x0);
VALIDATE_OFFSET(CVehicleAnimGroup, m_secondGroup, 0x1);
VALIDATE_OFFSET(CVehicleAnimGroup, m_flags, 0x4);
VALIDATE_OFFSET(CVehicleAnimGroup, m_specialFlags, 0x8);
VALIDATE_OFFSET(CVehicleAnimGroup, m_criticalBlendTimes, 0xC);
VALIDATE_OFFSET(CVehicleAnimGroup, m_processDoorStartTimes, 0x20);
VALIDATE_OFFSET(CVehicleAnimGroup, m_processDoorStopTimes, 0x30);
VALIDATE_OFFSET(CVehicleAnimGroup, m_offsets, 0x40);
