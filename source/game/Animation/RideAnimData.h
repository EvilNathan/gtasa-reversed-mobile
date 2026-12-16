#pragma once

#include "../../core/Types.h"

// CRideAnimData — original decl Vehicles/Vehicle.h:206, ctor
// decl line 219, bodies Vehicles/Vehicle.cpp (ctor defined
// line 141; DWARF, TERAMATI). All 4 ledger CRideAnimData
// symbols (C1/C2 ctor at 0x6A5088, D1/D2 dtor at 0x6A5098)
// reimplemented in RideAnimData.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// sha256 12527bfd...af11, verified). Status: reversed, NOT
// verified on device. Claims are TERAMATI (DWARF/disassembly
// of the locked build) unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Layout (TERAMATI, DWARF byte_size 0x1C, all members
// public, no vtable, no padding): m_animGroup 0x00
// (AssocGroupId, Vehicle.h:209; spelled int32 here exactly
// as in the existing Vehicles/Vehicle.h copy so dedupe is
// drop-in — same size/ABI, assignments in Bike.cpp/Bmx.cpp
// already treat it as int32), m_fBarSteerAngle 0x04
// (line 211), m_fLeanAngle 0x08 (212),
// m_fDesiredLeanAngle 0x0C (213), m_fLeanFwd 0x10 (214),
// m_fAnimLeanLeft 0x14 (216), m_fAnimLeanFwd 0x18 (217).
//
// QUIRKS preserved (TERAMATI):
// - The ctor zeroes the WHOLE 0x1C object, m_animGroup
//   included (`str wzr, [x0, #0x18]`, `stp xzr, xzr,
//   [x0, #8]`, `str xzr, [x0]`): callers must set
//   m_animGroup after construction (CBike/CQuadBike do),
//   and re-constructing a live object silently wipes every
//   lean/steer value, not just resetting some of them.
// - The dtor is a bare `ret`: it clears nothing, so the
//   values survive destruction verbatim in the storage.
//
// CONFLICTS / DEDUPE for the coordinator (do not include
// together):
// - Vehicles/Vehicle.h already defines CRideAnimData with
//   the identical layout but NO ctor/dtor declared (its
//   header notes it is a DWARF-layout definition for a type
//   whose owning header was not reversed yet; Bike.h and
//   QuadBike.h note the same). That copy cannot declare the
//   bodies reversed here, so this header is the definition
//   with ctor/dtor; at integration delete the Vehicle.h
//   copy and include this header there instead (member
//   names/types/offsets are identical, so Bike/QuadBike/Bmx
//   need no changes). Until then, do not include both.
// - Bike.cpp and QuadBike.cpp call the ctor/dtor through
//   asm-label helpers (RideAnimDataCtor/RideAnimDataDtor,
//   symbols _ZN13CRideAnimDataC1Ev/D1Ev); those now resolve
//   to RideAnimData.cpp. Once Vehicle.h includes this
//   header they can call the member ctor/dtor directly and
//   the helpers can go (not done here: only this class's
//   files are in scope).

class CRideAnimData {
public:
    int32 m_animGroup;         // 0x00 AssocGroupId
    float m_fBarSteerAngle;    // 0x04
    float m_fLeanAngle;        // 0x08
    float m_fDesiredLeanAngle; // 0x0C
    float m_fLeanFwd;          // 0x10
    float m_fAnimLeanLeft;     // 0x14
    float m_fAnimLeanFwd;      // 0x18

    CRideAnimData();  // 0x6A5088 (C1/C2)
    ~CRideAnimData(); // 0x6A5098 (D1/D2)
};
VALIDATE_SIZE(CRideAnimData, 0x1C);
VALIDATE_OFFSET(CRideAnimData, m_animGroup, 0x0);
VALIDATE_OFFSET(CRideAnimData, m_fBarSteerAngle, 0x4);
VALIDATE_OFFSET(CRideAnimData, m_fLeanAngle, 0x8);
VALIDATE_OFFSET(CRideAnimData, m_fDesiredLeanAngle, 0xC);
VALIDATE_OFFSET(CRideAnimData, m_fLeanFwd, 0x10);
VALIDATE_OFFSET(CRideAnimData, m_fAnimLeanLeft, 0x14);
VALIDATE_OFFSET(CRideAnimData, m_fAnimLeanFwd, 0x18);
