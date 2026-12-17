#pragma once

#include "../../core/Types.h"

// GameStateFree — the 6 free functions of the original
// win/GameState.cpp (ledger source_file_dwarf=
// 'win/GameState.cpp'), reimplemented in GameStateFree.cpp
// from the arm64 disassembly/DWARF/relocations of the locked
// target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified). Status: reversed, NOT verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI. DWARF has no formal-parameter DIEs for these
// (optimised out), so parameter names are INFERENSI from use;
// types are from the mangled names + DWARF return types.
//
// Integration/dedupe (coordinator): Osw.cpp carries a local
// eSaveTypes copy plus local declarations of DoGameState /
// DoGameRestart / SaveGameForPause with these exact
// signatures; Pad.cpp declares SaveGameForPause(int, char*)
// asm-labelled to the same symbol; MenuManager.cpp declares
// IsPlayingGame asm-labelled. Replace those with this header.
// SaveGameStateType is defined in GameStateFree.cpp (DWARF
// decl win/GameState.cpp:507); TheScripts.cpp /
// SaveScreen.cpp extern it as int32, same storage.

// eSaveTypes (original Control/script.h:41, DWARF
// enumerators TERAMATI, incl. the "eTeminateSave" spelling).
enum eSaveTypes : int32 {
    eCheckpointSave = 0,
    eAutoSave = 1,
    eTeminateSave = 2,
    eExitSave = 3,
    eOddjobSave = 4,
    eStartmissionSave = 5,
    eNormalSave = 6,
};

// 0x88F850, .data. Written by SaveGameForPause before any of
// its gates, so even a refused save updates it (TERAMATI).
extern eSaveTypes SaveGameStateType;

// 0x70A1F0, size 24, decl GameState.cpp:52, return bool
// (DWARF). True iff gGameState == 9.
bool IsPlayingGame();

// 0x70A208, size 800, decl GameState.cpp:58, return void
// (DWARF: no type). One step of the gGameState boot machine
// (states 0..9; >9 does nothing). Every path ends by setting
// WasForegroundApp = 1 if it was 0 (TERAMATI).
void DoGameState();

// 0x70A528, size 240, decl GameState.cpp:402, return bool
// (DWARF). True iff a restart was actually performed
// (gMobileMenu.m_WantsToRestartGame was set).
bool DoGameRestart();

// 0x70A618, size 4, decl GameState.cpp:485, return void
// (DWARF: no type). Bare `ret` in this build (TERAMATI):
// both arguments are ignored, callers still call it.
void SaveCheckpoint(const char* name, int32 index);

// 0x70A61C, size 412, decl GameState.cpp:513, return bool
// (DWARF). Pause/exit autosave into PcSave slot 8 or 9.
// Refused (false) unless gGameState == 9 and the
// type/mission-script gate passes; eNormalSave (6) is always
// refused (TERAMATI gate arithmetic).
bool SaveGameForPause(eSaveTypes type, char* name);

// 0x70A7B8, size 12, decl GameState.cpp:582, return bool
// (DWARF). Tail call: CGenericGameStorage::
// CheckSlotDataValid(9, false) (TERAMATI).
bool IsSaveGameForPause();
