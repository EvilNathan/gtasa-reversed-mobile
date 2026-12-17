#pragma once

#include "../ModelInfo/ModelInfo.h" // canonical CModelInfo,
                                    // CBaseModelInfo, CCamera/TheCamera
                                    // (do not redefine)

// GetModelFromName + ScaleLODDistance — the 2 remaining unmapped
// ledger rows whose source_file_dwarf is exactly
// AndNSight/C:/Projects/GTASANew/Code/ModelInfo/ModelInfo.h
// (24 rows: 22 reversed elsewhere, these 2 unmapped; TERAMATI,
// ledger filter). Reimplemented in ModelInfoTemplate.cpp from
// the arm64 disassembly of the locked target (libGTASA.so
// SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661
// da4edc6af11, verified on the copy read). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
//   GetModelFromName(const char*)  0x460DCC, 20 B
//   ScaleLODDistance(uint16)       0x5572BC, 56 B
//
// DWARF (TERAMATI): GetModelFromName is declared in
// Animation/AnimBlendAssocGroup.cpp:57 returning CBaseModelInfo*
// and inlines CModelInfo::ResetModelInfoSearch() from
// ModelInfo/ModelInfo.h:59; ScaleLODDistance is declared in
// Core/FileLoader_overlay.cpp:3625 returning void and inlines
// CModelInfo::GetModelInfo(int) from ModelInfo/ModelInfo.h:113.
// That inlining is why both rows carry ModelInfo.h as their
// DWARF source file.
//
// Layout (TERAMATI, canonical headers): CModelInfo::
// ms_modelInfoPtrs is CBaseModelInfo*[20000] @ 0xB666E0,
// ms_lastPositionSearched int32 @ 0xB8D7E0,
// CBaseModelInfo::m_lodDistance float at +0x38 (size 0x48),
// CCamera::LODDistMultiplier float at TheCamera (0xBBA8D0)
// +0xF4. VALIDATE_SIZE/VALIDATE_OFFSET for all of these already
// live in ModelInfo/BaseModelInfo.h and ModelInfo/ModelInfo.h.
//
// Behaviour (TERAMATI, disassembly):
// - GetModelFromName stores 0 into ms_lastPositionSearched
//   first (the inlined ResetModelInfoSearch), then tail-calls
//   CModelInfo::GetModelInfo(name, nullptr) @ 0x45C6CC via PLT
//   and forwards its return value. Quirk: the cursor reset
//   happens even when the lookup then misses, and no id is
//   ever reported (nullptr), so a hit only moves the cursor.
// - ScaleLODDistance reads ms_modelInfoPtrs[modelId] with no
//   bounds check (quirk: modelId is uint16, so ids >= 20000
//   read past the 20000-entry array). A null slot returns
//   immediately without touching TheCamera. Otherwise it
//   scales in place, in this exact order:
//     m_lodDistance *= TheCamera.LODDistMultiplier;
//     m_lodDistance *= 1.5f;
//   Quirks: the two multiplies are sequential (not folded
//   into one factor) and the write is destructive — calling
//   it again compounds the scaling; the original value is
//   not preserved anywhere.

// 0x460DCC
CBaseModelInfo* GetModelFromName(const char* name);
// 0x5572BC
void ScaleLODDistance(uint16 modelId);
