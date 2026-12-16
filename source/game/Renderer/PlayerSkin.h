#pragma once

#include "../../core/Types.h"

// CPlayerSkin — original in Renderer/PlayerSkin.cpp (DWARF decl
// Renderer/PlayerSkin.h:13, size 0x01, static-only). All 6 ledger
// CPlayerSkin symbols reimplemented in PlayerSkin.cpp from the
// arm64 disassembly of the locked target at 0x6D5970..0x6D5B80.
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks kept (TERAMATI):
// - GetSkinTexture, when RwTextureRead fails, only sprintf()s a
//   fallback path into gString and still returns nullptr; the
//   fallback texture is never read. The "skins\%s.bmp" branch is
//   taken only when strcmp(name, "$$\"\"") != 0 AND name[0] != 0;
//   otherwise "models\generic\player.bmp" is formatted (with name
//   still passed as the unused vararg).
// - BeginFrontendSkinEdit / EndFrontendSkinEdit are empty (single
//   ret each).
// - RenderFrontendSkinEdit dereferences address 0x8 for the frame
//   pointer (INFERENSI: RpClumpGetFrame on a null clump, inlined
//   as clump->frame at +0x8) and ends with RpClumpRender(nullptr).
//   As written it cannot run; reproduced as-is, BELUM TERBUKTI
//   whether the original source held a null clump or a global the
//   compiler proved null.
//
// Integration conflicts (do not edit those files from here):
// - PlayerSkin.cpp declares a minimal Scene view (camera at +0x08,
//   frame at camera+0x08) and a local RwRGBAReal; Sprite.cpp has
//   its own Scene view and PostEffects.h defines RwRGBAReal (but
//   cannot be included next to TxdStore.h/Sprite2d.h: RwRaster /
//   RwOpenGLVertex / CRGBA redefinitions). Dedupe at integration.
// - tests/collision_stubs.cpp may weak-stub methods here; the
//   strong definitions in PlayerSkin.cpp win.

struct RwTexture; // Renderer/Sprite2d.h (canonical, via TxdStore.h)

class CPlayerSkin {
public:
    // uint32 in DWARF (PlayerSkin.h:26), at 0xCE9C0C. Passed to
    // CTxdStore's int32 slot parameters unchanged (TERAMATI).
    static uint32 m_txdSlot;

    // m_txdSlot = CTxdStore::AddTxdSlot("skin", "player", false);
    // CTxdStore::Create(slot); CTxdStore::AddRef(m_txdSlot).
    static void Initialise(); // 0x6D5970
    // CTxdStore::RemoveTxdSlot(m_txdSlot) (tail call).
    static void Shutdown(); // 0x6D59B4
    // PushCurrentTxd / SetCurrentTxd(m_txdSlot, nullptr) /
    // RwTextureRead(name, nullptr) / PopCurrentTxd; on failure
    // sprintf()s the fallback path into gString (see quirk above)
    // and returns nullptr.
    static RwTexture* GetSkinTexture(const char* name); // 0x6D59C4
    static void BeginFrontendSkinEdit(); // 0x6D5A5C, empty
    static void EndFrontendSkinEdit();   // 0x6D5A60, empty
    // Rotates the (null-clump) frame by a function-static
    // `rotation` that advances +2 degrees whenever at least 8 ms
    // of pause-mode time passed since the static `LastFlash`,
    // wrapping by -360 only when strictly greater than 360.
    // Transform = Scene camera frame modelling matrix (replace),
    // translate (1.35, 0.1, 7.725) preconcat, rotate about
    // (0, 1, 0) by rotation preconcat, update objects,
    // SetAmbientColours({0.65, 0.65, 0.65, 1}), RpClumpRender(null).
    static void RenderFrontendSkinEdit(); // 0x6D5A64
};
VALIDATE_SIZE(CPlayerSkin, 0x1);
