#pragma once

#include "../../core/Types.h"

// C_PcSave — SaveLoad/PCSave.cpp in the original (DWARF PCSave.h:37,
// byte_size 0x04, no vtable). All 5 ledger symbols reimplemented in
// PcSave.cpp from the arm64 disassembly at 0x5D42D8..0x5D4808 of the
// locked target (libGTASA.so SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device.
//
// Layout/signatures are DWARF (TERAMATI): the only member is
// ErrorCode (int, offset 0). SaveSlot returns Int8 (signed char,
// mangling 'a') — that is how the failure value 2 survives; it is
// NOT bool. DeleteSlot returns bool. SetSaveDirectory is static
// (no artificial this parameter in DWARF); the other four are not.
//
// DWARF also declares C_PcSave() (PCSave.h:43), GetErrorCode (:49)
// and SetErrorCode (:50), but none has a symbol in the locked
// build/ledger (inline in the original header, INFERENSI), so they
// are declared only here and their bodies are BELUM TERBUKTI. That
// keeps the out-of-line symbol set at exactly the 5 ledger rows.

class C_PcSave {
public:
    int32 ErrorCode; // 0x00 (DWARF int)

    C_PcSave(); // declared only, no symbol in locked build

    int8 SaveSlot(int8 slot, bool flag);   // 0x5D4338
    void PopulateSlotInfo();               // 0x5D44E8
    bool DeleteSlot(int8 slot);            // 0x5D4708
    static void SetSaveDirectory(const char* dir); // 0x5D42D8
    int32 GetErrorCode();                  // declared only, no symbol
    void SetErrorCode(int32 code);         // declared only, no symbol
    void GenerateGameFilename(int32 slot, char* name); // 0x5D444C
};

VALIDATE_SIZE(C_PcSave, 0x4);
VALIDATE_OFFSET(C_PcSave, ErrorCode, 0x0);

// Globals defined in the original PCSave.cpp (DWARF decl lines and
// .data/.bss contents TERAMATI); storage is defined in PcSave.cpp.
extern C_PcSave PcSaveHelper;             // 0xC9B318
extern char DefaultPCSaveFileName[260];   // 0x88CB08, init "GTASAsf"
extern char MarketingPCSaveFileName[260]; // 0x88CC0C, init "GTASAmf"
extern char TopLineEmptyFile[27];         // 0x88CD10, "THIS FILE IS NOT VALID YET"
extern bool g_bSaving;                    // 0xC9B31C
