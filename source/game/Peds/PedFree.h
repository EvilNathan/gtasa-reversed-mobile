#pragma once

#include "Ped.h" // canonical CPed (0x988), AssocGroupId, RpClump

// PedFree — the 4 free functions of the original Peds/Ped.cpp
// (ledger source_file_dwarf='.../Peds/Ped.cpp', class-less rows
// besides _GLOBAL__sub_I_Ped.cpp; the 115 CPed rows of the same
// TU are already done in Ped.cpp), reimplemented in PedFree.cpp
// from the arm64 disassembly/DWARF of the locked target
// (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the copy read). Status: reversed, NOT verified
// on device. Claims are TERAMATI (disassembly/DWARF/relocations)
// unless marked INFERENSI / BELUM TERBUKTI. DWARF carries no
// formal-parameter DIEs for these, so parameter names are
// INFERENSI from use; types/returns are from the mangled names
// and DW_AT_type (RwObject* / bool / void / void).

struct RwObject; // RenderWare; only the flags byte at +0x02 is
                 // touched (full layout in Peds/ClothesBuilder.h,
                 // which cannot be included with Ped.h)

// 0x59B0A0, size 56, decl Ped.cpp:6104, RwObject*.
// RwObject callback shape (INFERENSI): data carries an atomic
// id in its low 32 bits. flags byte (+0x02) is OVERWRITTEN
// with 0x04 when CVisibilityPlugins::GetAtomicId((RpAtomic*)
// object) == (uint32)data, else 0x00 — every other flag bit
// is cleared either way (TERAMATI quirk), and the high half
// of data is ignored (32-bit compare, TERAMATI). Returns
// object unchanged. No null check (TERAMATI).
RwObject* SetAtomicVisibilityCB(RwObject* object, void* data);

// 0x59DE5C, size 168, decl Ped.cpp:8491, bool.
// Inlined CPool<CPed, CCopPed>::IsValidPtr over
// CPools::ms_pPedPool (0xBC3BB8; stride 0x9C8, flag bit 7 =
// free, generation bits ignored): the modular-inverse index
// arithmetic only accepts a pointer within the first 8 bytes
// of a slot (TERAMATI quirk, same window as
// IsPedPointerValid_NotInWorld in Core/PoolsTemplate.cpp).
// Pool-invalid (incl. nullptr ped) returns false. Then, in
// TERAMATI order: if m_nPedFlags.bInVehicle (+0x585 bit 0)
// and m_pMyVehicle (+0x708) is non-null, tail-returns
// IsEntityPointerValid(m_pMyVehicle) — the entry list is not
// consulted on that path. Otherwise a non-null
// m_listEntryInfo head (+0xD8) returns true, and failing
// that the result is FindPlayerPed(-1) == ped (so the player
// ped is valid even with no entry list, and an in-vehicle ped
// with a null vehicle falls through to these checks).
bool IsPedPointerValid(CPed* ped);

// 0x59E3D8, size 136, decl Ped.cpp:8653, void.
// block = CAnimManager::GetAnimationBlock(blockName) is
// fetched BEFORE the first association (TERAMATI order) and
// never null-checked: a null block with at least one
// association dereferences block+0x14 (TERAMATI quirk), while
// a null block with no associations is harmless. Walks
// RpAnimBlendClumpGetFirstAssociation(clump) /
// RpAnimBlendGetNextAssociation(assoc); for each association
// whose hierarchy index into CAnimManager::ms_aAnimations
// (0xB8EB80, element stride 0x28) lies in
// [block->m_animIndex, m_animIndex + m_numAnims) it stores
// m_fBlendDelta (+0x34) = -1000.0f, i.e. an instant
// blend-out (name INFERENSI). The index uses the original
// (diff >> 3) * 0xCCCCCCCD low-32 arithmetic, so a hierarchy
// pointer only lands on its element index within the first
// 8 bytes of the element (TERAMATI quirk); the range end
// wraps as int32 like the original add.
void RemoveAnimsFromAnimationBlock(RpClump* clump,
                                   const char* blockName);

// 0x59E460, size 4, decl Ped.cpp:8672, void.
// A single ret: does nothing at all, whatever the arguments
// (TERAMATI quirk — empty/stripped in this build). Parameter
// names beyond ped/group are not recoverable (BELUM TERBUKTI).
void PlayRandomAnimationsFromAnimBlock(CPed* ped,
                                       AssocGroupId group,
                                       uint32 a3, int32 a4);
