// CMissionTextOffsets — see MissionTextOffsets.h.
// Reimplemented from the arm64 disassembly
// (0x66D2A8-0x66D364) of the locked libGTASA.so. Status:
// reversed, NOT device-verified.
//
// External (TERAMATI via PLT/GOT relocation at 0x2254F0):
// CFileMgr::Read_old (0x4D2C64, reversed in FileMgr.cpp)
// via its canonical header, exact mangling from the class
// declaration. No other calls, no vtable/typeinfo.
//
// Quirks retained (TERAMATI):
// - entries = size / 12 (unsigned magic divide at
//   0x66D2BC); Read_old(file, this, entries * 12) reads
//   straight into OffsetEntries with no clamp to the
//   200-entry array, so entries > 200 overruns the
//   object (entries >= 201 also overwrites the
//   NumberOfEntries field). The byte count reaches
//   Read_old as a plain int32 (entries * 12 > 2 GiB goes
//   negative). The Read_old result and the trailing
//   int32 argument are ignored (w4 is never read).
// - *offset advances by entries * 12 only: the
//   size % 12 remainder is neither read nor counted
//   (uint32 wrap; a null offset faults only after the
//   read, before NumberOfEntries is stored).
// - Between the read and the final store the original
//   runs a store-free loop over the entry count
//   (0x66D2F0-0x66D348, compiler-unrolled; the same loop
//   is inlined in CText::Load at 0x66D7F4). Its only
//   observable effect is that it never terminates when
//   entries > 0xFFFF: the loop compares entries against
//   a uint16-truncated counter (cmp w23, w8, uxth /
//   b.hi at 0x66D340), which can never reach entries.
//   INFERENSI: the source loop was an empty
//   `for (uint16 i = 0; i < NumberOfEntries; i++)` or
//   similar; BELUM TERBUKTI what it was for. The loop
//   below keeps exactly the observable behaviour
//   (terminates iff entries <= 0xFFFF, no state change);
//   the counter is volatile so the optimiser cannot
//   delete the loop (and with it the hang).
// - NumberOfEntries = (uint16)entries is stored last
//   (strh at 0x66D34C), after the loop, overwriting
//   whatever the read left at +0x960.

#include "MissionTextOffsets.h"

#include "FileMgr.h"

// 0x66D2A8
void CMissionTextOffsets_Load(CMissionTextOffsets* self,
                              uint32 size,
                              unsigned long long file,
                              uint32* offset, int32 /*unused*/) {
    uint32 entries = size / 12;
    CFileMgr::Read_old(file, reinterpret_cast<char*>(self),
                       static_cast<int32>(entries * 12));
    *offset += entries * 12;
    // Store-free count loop (see header): hangs forever
    // for entries > 0xFFFF, as in the original.
    for (volatile uint32 i = 0;
         entries > static_cast<uint16>(i); i++) {
    }
    self->NumberOfEntries = static_cast<uint16>(entries);
}
