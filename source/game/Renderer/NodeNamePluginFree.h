#pragma once

#include "../../core/Types.h"
#include "RwFrame.h" // RwFrame / RwBool / RwFrameRegisterPlugin and
                     // the RwPluginObject* callback aliases
                     // (canonical, baframe.cpp)

// NodeNamePlugin free functions — original in
// RwStuff/NodeNamePlugin.cpp. All 9 ledger symbols of that TU
// (0x57405C..0x574218) are reimplemented in
// NodeNamePluginFree.cpp from the arm64 disassembly of the
// locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test). Claims are TERAMATI
// (disassembly/symbols of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The plugin data is a fixed 0x18-byte name slot appended to
// every RwFrame (TERAMATI: RegisterPlugin size 0x18, strncpy
// bound 0x17 plus an explicit terminator at byte 0x17 in
// SetFrameNodeName). Its field name is INFERENSI; only the
// size/offset behaviour is observed. The slot offset returned
// by RwFrameRegisterPlugin is kept in the file-static
// gPluginOffset (0xC885C0, .bss, so 0 before Attach — that is
// why the guards below test > 0 / < 1 rather than != -1).
// Plugin ID 0x0253F2FE (TERAMATI immediate in Attach).
//
// Engine function pointer used here: RwEngineInstance + 0x220
// strlen (TERAMATI offset, INFERENSI name, same slot as
// RwBinTex.cpp/RwTexture.cpp).
//
// Integration conflicts (do not edit those files from here):
// - Core/MainFree.h already declares NodeNamePluginAttach with
//   the identical signature; dedupe.
// - Core/FileLoader.cpp, ModelInfo/ClumpModelInfo.h,
//   ModelInfo/PedWeaponTimeModelInfo.h and
//   Animation/RpAnimBlend.cpp declare GetFrameNodeName as
//   returning const char* (same mangling
//   _Z16GetFrameNodeNameP7RwFrame, cannot be declared next to
//   the char* form below); Peds/ClothesBuilder.cpp declares
//   the char* form. Pick one spelling at integration.
// - tests/collision_stubs.cpp weak-stubs Get/SetFrameNodeName;
//   the strong definitions here win.

struct RwStream; // incomplete here (bastream.h)

// Plugin payload appended to RwFrame (size TERAMATI, see above).
struct NodeNamePluginData {
    char name[0x18]; // 0x00
};
VALIDATE_SIZE(NodeNamePluginData, 0x18);
VALIDATE_OFFSET(NodeNamePluginData, name, 0x0);

// ---- NodeNamePlugin.cpp API (addresses TERAMATI) -----------------
// Registers the 0x18-byte plugin (ID 0x0253F2FE) on RwFrame and
// its stream callbacks, stores the returned offset in
// gPluginOffset, and returns offset != -1. The stream
// registration runs unconditionally, even when registration
// failed with -1, and its result is ignored (quirk, TERAMATI).
RwBool NodeNamePluginAttach(); // 0x57405C
// strncpy(frame + offset, name, 0x17) then forces byte 0x17 to
// 0, so names truncate to 23 chars. No-op while offset < 1
// (before Attach / failed registration).
void SetFrameNodeName(RwFrame* frame, const char* name); // 0x5741DC
// frame + offset, or nullptr while offset <= 0.
char* GetFrameNodeName(RwFrame* frame); // 0x574218

// ---- file-static plugin callbacks (internal linkage in the
// original, _ZL... symbols; defined in NodeNamePluginFree.cpp,
// exercised in tests through the registered pointers) ----------
// NodeNameConstructor 0x5740D4: zeroes name[0] when offset >= 1,
// else leaves the object untouched; returns the object either way.
// NodeNameDestructor 0x5740EC: empty; returns the object.
// NodeNameCopy 0x5740F0: strncpy(dst + gPluginOffset,
// src + gPluginOffset, 0x17) with NO offset guard (a failed
// registration copies at -1, quirk) and no explicit terminator:
// byte 0x17 of dst keeps its old value when src fills all 23
// copied bytes. Returns dst.
// NodeNameStreamRead 0x574128: RwStreamRead(stream,
// object + gPluginOffset, length), then writes a terminator at
// slot[length] with no bounds check (length == 0x18 writes one
// past the slot, quirk); read result ignored, stream returned.
// NodeNameStreamWrite 0x574170: RwStreamWrite(stream,
// object + gPluginOffset, length); write result ignored,
// stream returned.
// NodeNameStreamGetSize 0x5741A8: engine strlen(object +
// gPluginOffset), except a null sum (object == -gPluginOffset)
// returns 0 without calling strlen. No offset guard: before
// Attach (offset 0) it is strlen(object) itself.
