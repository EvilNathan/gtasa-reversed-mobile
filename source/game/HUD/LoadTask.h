#pragma once

#include "../Audio/AEMP3BankLoader.h" // canonical LoadTask etc.

// LoadTask — original in Audio/AEMP3BankLoader.cpp (DWARF
// decl AEMP3BankLoader.cpp:53, byte_size 0x28; this header
// lives in HUD/ only because the worker assignment named
// that path — the class itself is audio). The canonical
// layout already lives in Audio/AEMP3BankLoader.h (reused
// here, not redefined): result OSArray<SoundData> +0x00,
// fromZIP +0x10, bankId +0x18, soundId +0x1C, intoSlotId
// +0x20, statics lastZIP/lastHandle, plus SoundData (0x20)
// and BankData (0x8), with VALIDATE_SIZE/VALIDATE_OFFSET
// pinned there. Both ledger LoadTask symbols are
// reimplemented in LoadTask.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, verified before starting):
// Load 0x3388E0 (412 bytes), TryLoadSound 0x338A7C
// (1308 bytes). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly/
// relocations of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// AEMP3BankLoader.h declares no LoadTask methods, and C++
// cannot reopen the struct, so the two methods are
// declared below as free functions with an explicit `self`
// and asm labels carrying the exact original mangled
// names (same pattern as Core/KeyArray.h).
// CONFLICT/integration note for the coordinator: when
// AEMP3BankLoader.h is deduped, move these declarations
// into LoadTask as members (dropping `self`/asm labels)
// and adjust the definitions/callers; the bodies do not
// change. The TU globals (bankInfo, soundInfoFile,
// killLoaderThread) and LoadTask::lastZIP/lastHandle stay
// defined in Audio/AEMP3BankLoader.cpp, not here.
//
// Signatures are DWARF (TERAMATI): Load
// (AEMP3BankLoader.cpp:210) returns void, TryLoadSound
// (AEMP3BankLoader.cpp:76) returns bool ('b' mangling
// class; the int parameter mangles 'i'). Parameter names
// are INFERENSI. No ctor/dtor symbol exists in the ledger
// (the implicit ctor is inlined at the allocation site,
// TERAMATI), so none is declared/defined here.
//
// Quirks preserved (TERAMATI, detail in LoadTask.cpp):
// - Load with a single soundId ignores TryLoadSound's
//   result and always appends the (possibly half-filled)
//   SoundData; whole-bank Load stops at the first failure
//   and only checks killLoaderThread after each append.
// - TryLoadSound with no ZIP only compares the requested
//   index against bankInfo[bankId].numSounds (no bankId
//   bounds check) and loads nothing.
// - The bank number in the "Bank_%03d/sound_%03d" path is
//   remapped per pack range (see LoadTask.cpp); .mp3 is
//   tried before .wav, and a zero-length ZIP entry counts
//   as success with a null buffer.
// - lastZIP/lastHandle cache the open pack file; open,
//   read, seek and decode results are mostly unchecked,
//   and SoundData is only partially initialised up front
//   (info past BankOffset keeps the caller's bytes until
//   the SOUNDINF read overwrites it).
// - MP3 data gets a silence trim (leading/trailing, with
//   a step-back to a sign change) unless the loop offset
//   is negative and the decoded length exceeds 999 ms;
//   WAV data is taken as a raw 44-byte-header file with
//   no header validation.

VALIDATE_SIZE(LoadTask, 0x28);
VALIDATE_OFFSET(LoadTask, result, 0x0);
VALIDATE_OFFSET(LoadTask, soundId, 0x1C);
VALIDATE_SIZE(SoundData, 0x20);
VALIDATE_OFFSET(SoundData, buffer, 0x0);
VALIDATE_OFFSET(SoundData, channels, 0xC);

// 0x3388E0, void LoadTask::Load()
void LoadTask_Load(LoadTask* self)
    asm("_ZN8LoadTask4LoadEv");
// 0x338A7C, bool LoadTask::TryLoadSound(int, SoundData&)
bool LoadTask_TryLoadSound(LoadTask* self, int soundIndex,
                           SoundData& out)
    asm("_ZN8LoadTask12TryLoadSoundEiR9SoundData");
