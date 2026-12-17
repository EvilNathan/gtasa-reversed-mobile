#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"

// CPhoneInfo / CPhone — script phone booths. Original in
// Control/phones.cpp (DWARF phones.h:13/33/52). All 14 ledger
// CPhoneInfo rows are reimplemented in PhoneInfo.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd..., 0x3E372C..0x3E4114). Status: reversed,
// NOT yet verified on device (verified only after Farhan's
// real-device test). Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF): CPhone is 0x50 with the pointer
// array at the unaligned offset 0x0C (align 4);
// CPhoneInfo is 0x0FA8 = 8 + 50 * 0x50. Neither class has a
// vtable. CPhone's own ctor/dtor are separate ledger rows
// (class CPhone, 0x3E3734/0x3E3738, both a bare ret) and are
// NOT defined here; CPhone is trivial in this header so the
// CPhoneInfo ctor/dtor stay bare rets like the original.
// Save()/Load() are declared in DWARF (phones.h:74-75) but have
// no symbol in the locked build, so they are not declared here.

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

// Pointer members carry a per-member packed attribute (as in
// Objects/Object.h): CVector is non-POD in Core/Vector.h, which
// makes GCC warn about a class-level packed attribute here.
class __attribute__((aligned(4))) CPhone {
public:
    // Anonymous union: CVector has NSDMI zeroes, but the
    // original CPhone/CPhoneInfo ctor+dtor are bare rets that
    // leave the array untouched (r6 traffic_timer_phone_3:
    // diff @8, orig sentinel 0x29 vs rev 0x00). Same trick as
    // Core/Phone.h.
    union { CVector vecPosition; }; // 0x00
    GxtChar* apMessages[6] __attribute__((packed)); // 0x0C
    uint32 TimeStuffHappened; // 0x3C
    CEntity* pEntity __attribute__((packed));       // 0x40
    ePhoneState nState;       // 0x48
    bool bNearBy;             // 0x4C
    uint8 pad4D[3];           // 0x4D

    // Declared (defined empty in Core/Phone.cpp) so the
    // union member does not delete the default ctor; the
    // array construction then calls the empty ctor 50x,
    // byte-identical to the original bare ret.
    CPhone();
    ~CPhone();
};

VALIDATE_SIZE(CPhone, 0x50);
VALIDATE_OFFSET(CPhone, vecPosition, 0x00);
VALIDATE_OFFSET(CPhone, apMessages, 0x0C);
VALIDATE_OFFSET(CPhone, TimeStuffHappened, 0x3C);
VALIDATE_OFFSET(CPhone, pEntity, 0x40);
VALIDATE_OFFSET(CPhone, nState, 0x48);
VALIDATE_OFFSET(CPhone, bNearBy, 0x4C);

class CPhoneInfo {
public:
    int32 nNumPhones;       // 0x00
    int32 nNumScriptPhones; // 0x04
    CPhone ms_aPhone[50];   // 0x08

    CPhoneInfo();  // 0x3E372C, empty (fields left uninitialised)
    ~CPhoneInfo(); // 0x3E3730, empty

    void Initialise(); // 0x3E373C
    void Shutdown();   // 0x3E382C
    int32 FindNearestFreePhone(CVector* pos); // 0x3E3834
    bool PhoneAtThisPosition(CVector pos);    // 0x3E3EE8
    void Update();                            // 0x3E38B8
    int32 GrabPhone(float x, float y);        // 0x3E3F34
    void SetPhoneMessage_Repeatedly(int32 phone, GxtChar* msg1,
                                    GxtChar* msg2, GxtChar* msg3,
                                    GxtChar* msg4, GxtChar* msg5,
                                    GxtChar* msg6); // 0x3E403C
    void SetPhoneMessage_JustOnce(int32 phone, GxtChar* msg1,
                                  GxtChar* msg2, GxtChar* msg3,
                                  GxtChar* msg4, GxtChar* msg5,
                                  GxtChar* msg6); // 0x3E4080
    bool HasMessageBeenDisplayed(int32 phone);    // 0x3E40C4
    bool IsMessageBeingDisplayed(int32 phone);    // 0x3E40F4
};

VALIDATE_SIZE(CPhoneInfo, 0x0FA8);
VALIDATE_OFFSET(CPhoneInfo, nNumPhones, 0x00);
VALIDATE_OFFSET(CPhoneInfo, nNumScriptPhones, 0x04);
VALIDATE_OFFSET(CPhoneInfo, ms_aPhone, 0x08);
