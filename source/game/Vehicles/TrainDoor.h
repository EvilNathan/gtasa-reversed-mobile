#pragma once

#include "../../core/Types.h"
#include "Vehicle.h" // CVehicle (canonical; only named by Process)

// CTrainDoor — original in Vehicles/door.cpp (DWARF decl
// Vehicles/door.h:33, size 0x18, no base class, no vtable
// TERAMATI: no _ZTV10CTrainDoor symbol and no virtuals in
// DWARF). All 6 ledger CTrainDoor rows are reimplemented in
// TrainDoor.cpp from the arm64 disassembly + DWARF of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The two translation limits are NOT used as named max/min:
// every ledger body picks the open/closed value purely by
// comparing |fMaxTrans| against |fMinTrans| (open = larger
// magnitude, closed = smaller magnitude), so the field names
// only match the semantics when the caller stored them that
// way (quirk TERAMATI, kept in TrainDoor.cpp).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Automobile.h defines CDoor (also size 0x18, same door.h)
//   and Train.h/Boat.h type their door members as CDoor.
//   CTrainDoor is a distinct class with a different member
//   split at 0x08..0x0A (bPositive/m_nDoorState/nAxes vs
//   CDoor m_nDirn/m_nAxis/m_nDoorState); whether any live
//   member should be retyped CTrainDoor is BELUM TERBUKTI.
// - DWARF also declares a default ctor (door.h:47), Init,
//   Process, RetDoorTransVel, RetDoorTrans, RetAxes and
//   RetDoorState, but none of them has an out-of-line symbol
//   in the target (nm TERAMATI) and none is a ledger row, so
//   their bodies are BELUM TERBUKTI (presumably inline in
//   door.h, INFERENSI). Only declarations are kept here,
//   except the ctor, which is defaulted so the class stays
//   constructible; whether the original ctor zeroed the
//   fields is BELUM TERBUKTI.

class CTrainDoor {
public:
    float fMaxTrans;    // 0x00
    float fMinTrans;    // 0x04
    bool bPositive;     // 0x08
    uint8 m_nDoorState; // 0x09 (DWARF UInt8)
    uint8 nAxes;        // 0x0A
    // 0x0B padding
    float m_fTrans;     // 0x0C
    float m_fPrevTrans; // 0x10
    float m_fTransVel;  // 0x14

    CTrainDoor() = default; // door.h:47, no out-of-line symbol

    // Declared in DWARF, no out-of-line symbol, not ledger
    // rows; bodies BELUM TERBUKTI (see header note). Mangling
    // is exact: Init(float, float, bool, uint8) ends Effbh
    // (b = bool, h = uint8).
    void Init(float maxTrans, float minTrans, bool positive,
              uint8 axes); // door.h:53
    void Process(CVehicle* vehicle); // door.h:61

    // Ledger rows, implemented in TrainDoor.cpp.
    void Open(float ratio);                   // 0x6918D0
    bool IsClosed() const;                    // 0x691818
    bool IsFullyOpen() const;                 // 0x691854
    bool IsInUse();                           // 0x6918A8
    float RetTranslationWhenClosed() const;   // 0x69183C
    float RetTranslationWhenOpen() const;     // 0x691890

    // Declared in DWARF, no out-of-line symbol, not ledger
    // rows; bodies BELUM TERBUKTI (see header note).
    float RetDoorTransVel() const; // door.h:65
    float RetDoorTrans() const;    // door.h:66
    uint8 RetAxes() const;         // door.h:72
    uint8 RetDoorState() const;    // door.h:73 (DWARF UInt8)
};

VALIDATE_SIZE(CTrainDoor, 0x18);
VALIDATE_OFFSET(CTrainDoor, fMaxTrans, 0x0);
VALIDATE_OFFSET(CTrainDoor, fMinTrans, 0x4);
VALIDATE_OFFSET(CTrainDoor, bPositive, 0x8);
VALIDATE_OFFSET(CTrainDoor, m_nDoorState, 0x9);
VALIDATE_OFFSET(CTrainDoor, nAxes, 0xA);
VALIDATE_OFFSET(CTrainDoor, m_fTrans, 0xC);
VALIDATE_OFFSET(CTrainDoor, m_fPrevTrans, 0x10);
VALIDATE_OFFSET(CTrainDoor, m_fTransVel, 0x14);
