#pragma once

#include "../Peds/Ped.h" // CPed (canonical); CVehicle fwd-declared there

// TaskCarAccessoriesFree2 — the 2 free functions of
// Task/TaskCarAccessories.cpp still unmapped in the ledger.
// Reimplemented in TaskCarAccessoriesFree2.cpp from the arm64
// disassembly of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT verified on device. Claims TERAMATI
// (disassembly/DWARF/relocations) unless marked INFERENSI /
// BELUM TERBUKTI. Parameter names are INFERENSI (DWARF carries
// none); types/addresses are TERAMATI. DWARF return type is
// Bool8, spelled uint8 here (same ABI; return type is not
// mangled).
//
// Both pick a speech id from the vehicle's audio type
// (CAEVehicleAudioEntity at vehicle+0x198, canonical
// Vehicles/Vehicle.h m_VehicleAudioEntity offset; that header
// cannot be included with Peds/Ped.h — duplicate CPhysical
// stand-ins — so the member is reached by offset and the
// audio getters through asm-labelled externs) and call
// CPed::Say(id, delay, 1.0f, 0, 0, 0) on the speaking ped.
// The result is true unless Say's low 16 bits are all set
// (0xFFFF, INFERENSI the -1 failure return). No pointer is
// null-checked. Speech id meanings are BELUM TERBUKTI; only
// the numeric ids are TERAMATI.
//
// Integration note: TaskSimpleCarSlowDragPedOut.cpp and
// TaskSimpleBikeJacked.cpp carry inlined copies of both
// bodies; dedupe against these definitions when integrating.

// 0x613070, size 160, TaskCarAccessories.cpp:6249 (DWARF).
// The jacking ped speaks. Quirk TERAMATI: the vehicle audio
// type is queried twice — first == 1 selects 0x79 with no
// second query; otherwise the type is queried again and a
// nonzero second result selects 0x7C, while a zero second
// result falls through to the occupant's sex
// (CAEPedSpeechAudioEntity at occupant+0x340, canonical
// CPed::m_PedSpeechAudioEntity; IsPedFemaleForAudio
// 0x478C08): female 0x7A, male 0x7B. Type comparisons use
// only the low 16 bits of the int16 result.
uint8 SayJacking(CPed* ped, CPed* occupant, CVehicle* vehicle,
                 uint32 delay);

// 0x613110, size 92, TaskCarAccessories.cpp:6237 (DWARF).
// The jacked ped speaks: vehicle audio type (queried once,
// low 16 bits) nonzero selects 0x77, zero selects 0x76.
uint8 SayJacked(CPed* ped, CVehicle* vehicle, uint32 delay);
