#pragma once

#include "../../core/Types.h"
#include "Vector.h"

// CPhone — one script phone booth. Original in Control/phones.h
// (DWARF decl phones.h:33, byte_size 0x50, ctor decl :43;
// definition phones.cpp:109) and reimplemented in Phone.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified before starting). All 4
// ledger CPhone symbols: ctor C1/C2 0x3E3734 and dtor D1/D2
// 0x3E3738, each a single bare `ret` (4 bytes, TERAMATI). Status:
// reversed, NOT yet verified on device (verified only after
// Farhan's real-device test). Claims are TERAMATI (DWARF/
// disassembly of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF; same layout already used by
// Control/PhoneInfo.h): 0x50 bytes, align 4, no vtable. The
// pointer array sits at the unaligned offset 0x0C, so pointer
// members carry a per-member packed attribute (as in
// Objects/Object.h). Quirk kept: ctor and dtor touch nothing —
// every field is left uninitialised by construction (the
// original bodies are bare rets), so callers must not read a
// fresh CPhone before CPhoneInfo::Initialise fills it.
//
// vecPosition is wrapped in an anonymous union so the empty
// ctor does not run CVector's zero-initialising member
// initialisers (Core/Vector.h): with a plain CVector member the
// ctor would zero 12 bytes the original leaves untouched.
//
// CONFLICT for the integrator (outside this worker's 3 files):
// Control/PhoneInfo.h currently defines its own CPhone /
// ePhoneState / GxtChar (trivial, no ctor/dtor declared). This
// header is the canonical home; PhoneInfo.h should include it
// and drop its copies. Layout is identical either way, and with
// the union above CPhoneInfo's ctor/dtor stay observably empty
// (50 bare-ret CPhone ctor/dtor calls).

class CEntity;

using GxtChar = uint16; // DWARF typedef, same alias as Font.h

enum ePhoneState : int32 { // phones.h:13, DWARF enumerators
    VACANT = 0,
    OCCUPIED = 1,
    DESTROYED = 2,
    SCRIPT_DISABLED = 3,
    SCRIPT_RINGING_MESSAGEONCE = 4,
    SCRIPT_RINGING_MESSAGEREPEATEDLY = 5,
    SCRIPT_RINGING_MESSAGEREPEATEDLY_ALREADY = 6,
    SCRIPT_QUIET_MESSAGEONCE = 7,
    SCRIPT_QUIET_MESSAGEREPEATEDLY = 8,
    SCRIPT_RINGING_NOMESSAGE = 9,
};

class __attribute__((aligned(4))) CPhone {
public:
    union {
        CVector vecPosition; // 0x00 (see header note)
    };
    GxtChar* apMessages[6] __attribute__((packed)); // 0x0C
    uint32 TimeStuffHappened;                       // 0x3C
    CEntity* pEntity __attribute__((packed));       // 0x40
    ePhoneState nState;                             // 0x48
    bool bNearBy;                                   // 0x4C
    uint8 pad4D[3];                                 // 0x4D

    CPhone();  // 0x3E3734, empty (fields left uninitialised)
    ~CPhone(); // 0x3E3738, empty
};

VALIDATE_SIZE(CPhone, 0x50);
VALIDATE_OFFSET(CPhone, vecPosition, 0x00);
VALIDATE_OFFSET(CPhone, apMessages, 0x0C);
VALIDATE_OFFSET(CPhone, TimeStuffHappened, 0x3C);
VALIDATE_OFFSET(CPhone, pEntity, 0x40);
VALIDATE_OFFSET(CPhone, nState, 0x48);
VALIDATE_OFFSET(CPhone, bNearBy, 0x4C);
