#pragma once

#include "Vehicle.h" // canonical CVehicle (reused, not redefined)

// VehicleFree — the 11 free functions of the original
// Vehicles/Vehicle.cpp not yet reversed (ledger
// source_file_dwarf='Vehicles/Vehicle.cpp', status != reversed,
// excluding the 2 CRT entries __cxx_global_array_dtor and
// _GLOBAL__sub_I_Vehicle.cpp), reimplemented in VehicleFree.cpp
// from the arm64 disassembly of the locked target (libGTASA.so
// SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified). Status: reversed, NOT verified on device. Claims
// are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Vehicle.cpp already declares most of these locally (its
// upgrade/visibility code calls them); these declarations are
// the same signatures, so no conflict at integration —
// Vehicle.cpp's local declarations can simply be replaced by
// including this header (coordinator's call, not done here).

// 0x6A9220, size 196, DWARF Vehicle.cpp:3170. Registers the
// driver/passengers as killed by the player (unless coop),
// flags each for destruction, removes the vehicle from the
// world and deletes it.
void DestroyVehicleAndDriverAndPassengers(CVehicle* pVehicle);

// 0x6AC20C, size 76, DWARF Vehicle.cpp:4522. RwObject callback:
// `data` is the wanted visibility id (1/2, passed as a pointer
// value); sets the object's flags byte to 4 on match, else 0.
RwObject* SetVehicleAtomicVisibilityCB(RwObject* pObject,
                                       void* data);
// 0x6AC258, size 72, DWARF Vehicle.cpp:4533. RwFrame callback:
// recurses over the frame's objects and child frames.
RwFrame* SetVehicleAtomicVisibilityCB(RwFrame* pFrame, void* data);

// 0x6ADB20, size 8, DWARF Vehicle.cpp:5475. RpMaterial
// callback: stores the low byte of `pData` (the alpha, passed
// as a pointer value) into the material colour's alpha byte.
RpMaterial* SetCompAlphaCB(RpMaterial* pMaterial, void* pData);

// 0x6B0CC8, size 140, DWARF Vehicle.cpp:7951. RpAtomic
// callback: `data` is the upgrade index (pointer value);
// destroys the atomic when it is the matching upgrade.
RpAtomic* RemoveUpgradeCB(RpAtomic* pAtomic, void* data);
// 0x6B0D54, size 80, DWARF Vehicle.cpp:7976. RpAtomic callback:
// `data` points to {int32 upgrade; void* found}; on match
// stores the atomic in `found` and returns nullptr to stop.
RpAtomic* FindUpgradeCB(RpAtomic* pAtomic, void* data);

// 0x6B0DA4, size 144, DWARF Vehicle.cpp:7998. RwObject
// callback: `pData` points to an int32 receiving the atomic id;
// destroys non-upgrade atomics.
RwObject* RemoveObjectsCB(RwObject* pObject, void* pData);
// 0x6B0E34, size 72, DWARF Vehicle.cpp:8027. RwFrame callback:
// recurses over the frame's objects and child frames.
RwFrame* RemoveObjectsCB(RwFrame* pFrame, void* pData);

// 0x6B0E7C, size 100, DWARF Vehicle.cpp:8038. RwObject
// callback: clones the atomic into the file-static
// gpClumpToAddTo clump and puts the clone on frame `pData`.
RwObject* CopyObjectsCB(RwObject* pObject, void* pData);

// 0x6B0EE0, size 84, DWARF Vehicle.cpp:8054. RwObject callback:
// `data` points to {int32 upgrade; void* found}; on the first
// non-upgrade atomic with a model info, stores it in `found`
// and returns nullptr to stop.
RwObject* FindReplacementUpgradeCB(RwObject* pObject, void* data);

// 0x6B0F34, size 72, DWARF Vehicle.cpp:8076. RpAtomic callback:
// destroys the atomic if it has a model info. `pData` unused.
RpAtomic* RemoveAllUpgradesCB(RpAtomic* pAtomic, void* pData);
