#pragma once

// CPickup (singular) — the 10 ledger methods of the pickup slot
// struct, reimplemented in Pickup.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256 12527bfd...).
// Original in Control/pickups.cpp (DWARF decl Control/pickups.h;
// IsPickUpCloseEnoughForObjects inlines CPlaceable::GetPosition
// from Core/Placeable.h per the ledger source_file_dwarf).
// Status: reversed, NOT yet verified on device (verified only
// after Farhan's real-device test). Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The CPickup layout itself (size 0x24, pObject packed at +0x04)
// and the method declarations already live in the canonical
// Objects/Pickups.h (CPickups batch); this header only re-exports
// them so Pickup.cpp / tests include the singular name. Do NOT
// include Objects/Object.h, Buildings/Building.h or
// Core/Physical.h here: they carry conflicting
// CPhysical/CDummyObject/CObject definitions (integration
// conflict noted in Pickups.h); Pickup.cpp reaches CObject and
// friends through raw offsets + asm-label externals instead.
//
// Ledger (10/10, counted in ledger/functions-arm64.csv):
//   Remove 0x3E427C, IsPickUpCloseEnoughForObjects 0x3E4678,
//   GiveUsAPickUpObject 0x3E46D4, GetRidOfObjects 0x3E4A20,
//   Update 0x3E4AB4, FindTextIndexForString 0x3E67F4,
//   ProcessGunShot 0x3E6D74, ExtractAmmoFromPickup 0x3E6F30,
//   FindStringForTextIndex 0x3E7374,
//   PickUpShouldBeInvisible 0x3E73E4.

#include "Pickups.h"

// Re-pin the layout this batch depends on (already validated in
// Pickups.h; repeated so this header stands alone as evidence).
VALIDATE_SIZE(CPickup, 0x24);
VALIDATE_OFFSET(CPickup, CurrentValue, 0x00);
VALIDATE_OFFSET(CPickup, pObject, 0x04);
VALIDATE_OFFSET(CPickup, MonetaryValue, 0x0C);
VALIDATE_OFFSET(CPickup, RegenerationTime, 0x10);
VALIDATE_OFFSET(CPickup, CoorsX, 0x14);
VALIDATE_OFFSET(CPickup, CoorsY, 0x16);
VALIDATE_OFFSET(CPickup, CoorsZ, 0x18);
VALIDATE_OFFSET(CPickup, MoneyPerDay, 0x1A);
VALIDATE_OFFSET(CPickup, MI, 0x1C);
VALIDATE_OFFSET(CPickup, ReferenceIndex, 0x1E);
VALIDATE_OFFSET(CPickup, Type, 0x20);
// +0x21 flag byte: State bit0, bNoAmmo bit1,
// bHelpMessageDisplayed bit2, bIsPickupNearby bit3,
// TextIndex bits4..6 (TERAMATI, Pickups.h).
