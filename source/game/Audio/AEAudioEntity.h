#pragma once

// CAEAudioEntity — original Audio/AEAudioEntity.cpp (decl
// Audio/AEAudioEntity.h:64, size 0x90). Both ledger symbols are
// reimplemented in AEAudioEntity.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256 12527bfd...):
// UpdateParameters 0x46C204 and ~CAEAudioEntity 0x6F2FA4.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI. gta-reversed PC was not used.
//
// The layout-true class definition (size 0x90, m_pGameEntity
// 0x08, ScratchSound 0x10, VALIDATE_SIZE/OFFSET) already lives
// in AETwinLoopSoundEntity.h and is reused here, not redefined.
// Note (TERAMATI, DWARF): m_pGameEntity (AEAudioEntity.h:86)
// and ScratchSound (:87) are protected in the original; the
// reused definition spells them public — same layout/ABI.
// Vtable _ZTV14CAEAudioEntity @ 0x82F580 (size 0x18), one slot:
// UpdateParameters (reloc at +0x10 -> 0x46C204); the destructor
// is NOT virtual. The default ctor (AEAudioEntity.h:71) has no
// out-of-line symbol (DWARF: inlined at call sites); the reused
// definition's implicit ctor matches — it sets only the vtable
// pointer and default-constructs ScratchSound, leaving
// m_pGameEntity uninitialised (quirk). The repo CVector
// zero-initialises ScratchSound's positions where the original
// leaves them uninitialised (deviation inherited from
// Core/Vector.h, via AESound.h).
// m_pAudioEventVolumes (AEAudioEntity.h:80, int8*) is the
// static at 0xC55B70 (BSS, zero-initialised); defined in
// AEAudioEntity.cpp (INFERENSI: that TU, as UpdateParameters'
// source file; the symbol itself is TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Audio/AEVehicleAudioEntity.h defines a second, identical
//   CAEAudioEntity (plus partial CAESound/CAETwinLoopSoundEntity);
//   this header cannot be included together with it. Dedupe:
//   delete those partials there and include AESound.h +
//   AETwinLoopSoundEntity.h (or this header).
// - Audio/AudioEngine.cpp asm-declares the static and vtable
//   with a wrong length prefix (_ZN13CAEAudioEntity... /
//   _ZTV13CAEAudioEntity); the real prefix is 14. Peds/Ped.cpp
//   asm-declares the vtable correctly; replace with this header.
// - tests/collision_stubs.cpp weak-stubs
//   _ZN14CAEAudioEntity20m_pAudioEventVolumesE (plus the wrong-13
//   spelling); several tests (test_ae_vehicle_audio,
//   test_ae_ped_speech, test_ae_collision_audio_entity,
//   test_ae_ped_audio_entity, test_ae_script_audio_entity,
//   test_ae_weapon_audio_entity, test_fx_system, test_fx_manager,
//   test_ae_twin_loop_sound_entity, ...) define
//   UpdateParameters/~CAEAudioEntity/m_pAudioEventVolumes strong.
//   The definitions in AEAudioEntity.cpp must replace those
//   (weak-stub them or delete) once it joins the library.

#include "AETwinLoopSoundEntity.h" // CAEAudioEntity (0x90), CAESound
