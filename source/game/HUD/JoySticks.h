#pragma once

#include "../../core/Types.h"

// CJoySticks — win/osw.cpp in the original (DWARF win.h:244,
// byte_size 0x20; JoyStruct win.h:230, byte_size 0x10). All 3
// ledger CJoySticks symbols (ctor C1/C2, ClearJoyInfo)
// reimplemented in JoySticks.cpp from the arm64 disassembly at
// 0x70A7D4..0x70A804 of the locked target build (SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout and signatures are DWARF of the locked build
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI.
// wDeviceID is DWARF UINT and wVendorID/wProductID are DWARF
// DWORD, both typedefs of unsigned int (msvc_pch_emu.h:250/245);
// uint32 here, no global UINT/DWORD alias introduced.
//
// Quirks kept (TERAMATI):
// - ClearJoyInfo zeroes only wDeviceID and the three bools
//   (str wzr / strh wzr at +4 covering both first bools /
//   strb wzr at +6). wVendorID, wProductID and the padding
//   byte at +7 are left untouched.
// - ClearJoyInfo has no bounds check: the index is
//   sign-extended and scaled by 16 (add x8, x0, w1, sxtw #4),
//   so a negative or >= 2 index writes outside JoyStickNum.
// - The ctor is ClearJoyInfo(0) + ClearJoyInfo(1) (inlined,
//   osw.cpp:310; loop variable JoyNumber at :307, bound 2 is
//   INFERENSI from the array size), so it likewise leaves
//   wVendorID/wProductID/padding of both entries untouched.

struct JoyStruct {
    uint32 wDeviceID;        // +0x00 UINT
    bool bJoyAttachedToPort; // +0x04
    bool bZAxisPresent;      // +0x05
    bool bZRotPresent;       // +0x06
    // +0x07 padding
    uint32 wVendorID;        // +0x08 DWORD
    uint32 wProductID;       // +0x0C DWORD
};

class CJoySticks {
public:
    JoyStruct JoyStickNum[2]; // +0x00

    CJoySticks();                  // 0x70A7D4 (C1/C2)
    void ClearJoyInfo(int32 JoyNumber); // 0x70A7F0
};

VALIDATE_SIZE(JoyStruct, 0x10);
VALIDATE_OFFSET(JoyStruct, wDeviceID, 0x00);
VALIDATE_OFFSET(JoyStruct, bJoyAttachedToPort, 0x04);
VALIDATE_OFFSET(JoyStruct, bZAxisPresent, 0x05);
VALIDATE_OFFSET(JoyStruct, bZRotPresent, 0x06);
VALIDATE_OFFSET(JoyStruct, wVendorID, 0x08);
VALIDATE_OFFSET(JoyStruct, wProductID, 0x0C);

VALIDATE_SIZE(CJoySticks, 0x20);
VALIDATE_OFFSET(CJoySticks, JoyStickNum, 0x00);
