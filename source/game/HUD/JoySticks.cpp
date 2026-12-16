// CJoySticks — see JoySticks.h. Reimplemented from the arm64
// disassembly of the locked target build; addresses in
// comments are that build's. Status: reversed, NOT yet
// verified on device.

#include "JoySticks.h"

// 0x70A7D4 (C1/C2). ClearJoyInfo inlined for both entries
// (TERAMATI: stores at +0/+4/+6 and +0x10/+0x14/+0x16 only).
CJoySticks::CJoySticks() {
    for (int32 JoyNumber = 0; JoyNumber < 2; JoyNumber++)
        ClearJoyInfo(JoyNumber);
}

// 0x70A7F0. No bounds check (TERAMATI); wVendorID,
// wProductID and the +7 padding byte are not cleared.
void CJoySticks::ClearJoyInfo(int32 JoyNumber) {
    JoyStickNum[JoyNumber].wDeviceID = 0;
    JoyStickNum[JoyNumber].bJoyAttachedToPort = false;
    JoyStickNum[JoyNumber].bZAxisPresent = false;
    JoyStickNum[JoyNumber].bZRotPresent = false;
}
