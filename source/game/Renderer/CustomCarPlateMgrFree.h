#pragma once

#include "CustomCarPlateMgr.h" // CCustomCarPlateMgr (canonical,
                               // already reversed) + via
                               // CarFXRenderer.h: RwTexture
                               // (name 0x20), RpMaterial
                               // (texture 0x00), RpAtomic
                               // (geometry 0x30), RpGeometry;
                               // via Weather.h: CWeather

// CustomCarPlateMgrFree -- the 4 file-static callbacks of
// original Renderer/CustomCarPlateMgr.cpp, the only ledger
// symbols of that TU not yet reversed:
//   SetCustomCarPlateCB             0x6C896C (56 bytes)
//   SetCustomCarPlateAfterUpgradeCB 0x6C89E4 (52 bytes)
//   SetCarPlateMatCB                0x6C8ECC (240 bytes)
//   SetCarPlateMatAfterUpgradeCB    0x6C8FBC (208 bytes)
// Reimplemented in CustomCarPlateMgrFree.cpp from the arm64
// disassembly of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT verified on device (verified only by
// Farhan after a real-device test). Claims are TERAMATI
// (disassembly/nm/relocations of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layouts touched (canonical headers, VALIDATE_* there):
// RpAtomic::geometry +0x30, RpMaterial::texture +0x00,
// RwTexture::name +0x20, CCustomCarPlateMgr size 0x01
// (static-only). No new struct is introduced here.
//
// Shared file statics of the original TU (TERAMATI nm):
// currentCarPlateDesign 0xCC7ED0 (uint8, BSS) and
// pPlateMaterial 0xCC7ED8 (RpMaterial*, BSS). They are
// defined in CustomCarPlateMgrFree.cpp under their original
// _ZL symbols and declared here so the integrator can make
// CustomCarPlateMgr.cpp (SetupClump /
// SetupClumpAfterVehicleUpgrade write them) share the same
// objects instead of its current anonymous-namespace copies.
//
// Quirks preserved (TERAMATI): no null check on atomic /
// material themselves (only material->texture is checked);
// name compares are strcasecmp with the literal first
// ("carplate" 0x763526, then "carpback" 0x76352F);
// SetCarPlateMatCB stores pPlateMaterial BEFORE
// CreatePlateTexture and keeps it even when creation fails
// (then no SetTexture/Destroy); the created texture is
// destroyed right after RpMaterialSetTexture; design 0xFF
// resolves through the inlined GetMapRegionPlateDesign
// (CWeather::WeatherRegion 1->2, 2->0, 3->1, 4->1, else 0,
// packed-constant shift 0x01010002 >> (region-1)*8 with
// uint8 truncation), any other design indexes
// pPlatebackTexTab unchecked (design > 2 reads out of
// bounds); SetCustomCarPlateAfterUpgradeCB ignores its data
// argument and passes the geometry itself as the material
// callback's data; every callback returns its first
// argument unchanged, ignoring callee results.
//
// Integration conflicts (do not edit those files from here):
// - Renderer/CustomCarPlateMgr.cpp carries anonymous-
//   namespace copies of these 4 callbacks plus its own
//   currentCarPlateDesign/pPlateMaterial; at integration
//   delete those copies, include this header there, and let
//   SetupClump/SetupClumpAfterVehicleUpgrade pass these
//   callbacks and write these statics (single shared state,
//   as in the original TU). Until then, linking both TUs
//   keeps two disjoint states -- the class TU's Setup* path
//   does not drive these callbacks.
// - The callbacks are local (t) symbols in the original;
//   they are declared/defined with global asm labels here
//   so tests/other TUs can link them (repo pattern for
//   _ZL definitions).
// - tests/collision_stubs.cpp may weak-stub these symbols;
//   the strong definitions here win.

extern uint8 currentCarPlateDesign
    asm("_ZL21currentCarPlateDesign"); // 0xCC7ED0
extern RpMaterial* pPlateMaterial
    asm("_ZL14pPlateMaterial"); // 0xCC7ED8

// 0x6C896C: RpGeometryForAllMaterials(atomic->geometry,
// SetCarPlateMatCB, data) with data (plate text) forwarded
// untouched; returns atomic.
RpAtomic* SetCustomCarPlateCB(RpAtomic* atomic, void* data)
    asm("_ZL19SetCustomCarPlateCBP8RpAtomicPv");
// 0x6C89E4: data ignored; geometry forwarded as the
// material callback's data; returns atomic.
RpAtomic* SetCustomCarPlateAfterUpgradeCB(RpAtomic* atomic,
                                          void* data)
    asm("_ZL31SetCustomCarPlateAfterUpgradeCBP8RpAtomicPv");
// 0x6C8ECC: data is the plate text. "carplate" -> remember
// material in pPlateMaterial, create+set+destroy plate
// texture; "carpback" -> plateback texture for
// currentCarPlateDesign; null texture / other names:
// untouched. Returns material.
RpMaterial* SetCarPlateMatCB(RpMaterial* material, void* data)
    asm("_ZL16SetCarPlateMatCBP10RpMaterialPv");
// 0x6C8FBC: data is the RpGeometry. "carplate" -> replace
// material with pPlateMaterial in that geometry;
// "carpback" as above. Returns material.
RpMaterial* SetCarPlateMatAfterUpgradeCB(RpMaterial* material,
                                         void* data)
    asm("_ZL28SetCarPlateMatAfterUpgradeCBP10RpMaterialPv");
