#pragma once

#include "WaterCannon.h"

// CWaterCannons — original in Renderer/watercannon.cpp (DWARF
// decl Renderer/watercannon.h:57, byte_size 0x01: a static-only
// class with no instance members, so there is no member offset
// to VALIDATE_OFFSET). All 4 ledger CWaterCannons functions are
// reimplemented in WaterCannons.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11) at 0x6F01F8..0x6F05A8. Status: reversed,
// NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly/relocations of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI): the only storage is the static
// aCannons[3] @ 0xD20880, symbol size 0xBE8 = 3 * 0x3F8
// (sizeof(CWaterCannon), see WaterCannon.h). No ctor/dtor
// symbol exists; the array lives in BSS and the embedded audio
// entities are constructed in _GLOBAL__sub_I_watercannon.cpp
// (see WaterCannon.h). Defining aCannons here default-
// constructs the CVector arrays through Core/Vector.h where
// the original BSS leaves them zero (deviation inherited from
// WaterCannon.h, TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Vehicles/Automobile.h carries a partial CWaterCannons
//   (only UpdateOne, same signature); the two headers cannot
//   be included together. Replace that copy with this header.
// - Core/Game.cpp reaches Init/Update through asm-label
//   externals; those bind to the definitions here unchanged.
// - Audio/AEWaterCannonAudioEntity.h cannot be included with
//   WaterCannon.h (see there), so Update calls
//   CAEWaterCannonAudioEntity::Service through an asm-label
//   external on the opaque embedded storage.
// - WaterCannon.h still says the plural class is not reversed
//   yet; that comment is stale after this batch.
//
// Quirks preserved (TERAMATI):
// - Init/UpdateOne inline CWaterCannon::Init (and UpdateOne
//   also Update_NewInput) in the original; the inlined bodies
//   are instruction-for-instruction the same stores/calls, so
//   this implementation calls the reversed out-of-line
//   functions instead. Observable behaviour is identical,
//   including rewriting WaterCannonIndexList once per cannon
//   and stamping LastTimeElementStored per cannon.
// - UpdateOne searches all three cannons for an ID match
//   before looking for a free (ID == 0) slot, so a match in a
//   later cannon wins over an earlier free slot, and id == 0
//   "matches" the first free cannon without Init (its ID stays
//   0 and LastTimeElementStored is not stamped). With no match
//   and no free slot the input is silently dropped. A newly
//   claimed cannon is Init()ed first and only then gets
//   ID = id. A matched cannon is not re-Init()ed and its
//   LastTimeElementStored is never refreshed here.
// - Update calls the audio entity's Service() for every
//   cannon unconditionally, interleaved per cannon with
//   Update_OncePerFrame(index) for cannons with ID != 0.
// - Render only renders cannons with ID != 0, in order, and
//   does not call Service().

class CWaterCannons {
public:
    static CWaterCannon aCannons[3]; // 0xD20880

    static void Init(); // 0x6F01F8
    // Parameter names INFERENSI: id is matched against
    // CWaterCannon::ID (callers pass the owning vehicle
    // pointer truncated to uint32); pos/speed are forwarded
    // to Update_NewInput.
    static void UpdateOne(uint32 id, CVector* pos,
                          CVector* speed); // 0x6F032C
    static void Update();                  // 0x6F04CC
    static void Render();                  // 0x6F054C
};

VALIDATE_SIZE(CWaterCannons, 0x1);
