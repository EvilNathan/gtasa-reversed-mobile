// CPlayerSkin bodies — see PlayerSkin.h. All 6 ledger symbols,
// from the arm64 disassembly of the locked target
// (0x6D5970..0x6D5B80). Status: reversed, NOT verified.
#include "PlayerSkin.h"

#include <cstdio>
#include <cstring>

#include "../Animation/RpAnimBlend.h" // RwFrame, RpClump, RwV3d,
                                      // RwMatrixTag (canonical)
#include "../Core/Timer.h"            // CTimer (canonical)
#include "TxdStore.h"                 // CTxdStore, RwTexture

// ---- external RenderWare / game surface (TERAMATI via PLT) ----

// RwRGBAReal (bacolor.h, size 0x10). Local copy: PostEffects.h
// defines the same struct but cannot be included next to
// TxdStore.h (RwRaster/RwOpenGLVertex/CRGBA redefinitions).
struct RwRGBAReal {
    float red;   // 0x00
    float green; // 0x04
    float blue;  // 0x08
    float alpha; // 0x0C
};
VALIDATE_SIZE(RwRGBAReal, 0x10);
VALIDATE_OFFSET(RwRGBAReal, alpha, 0xC);

enum RwOpCombineType : int32; // RenderWare, values passed raw

RwTexture* RwTextureRead(const char* name, const char* mask); // 0x2742C8
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrixTag* matrix,
                          RwOpCombineType combine); // 0x270178
RwFrame* RwFrameTranslate(RwFrame* frame, const RwV3d* offset,
                          RwOpCombineType combine); // 0x270060
RwFrame* RwFrameRotate(RwFrame* frame, const RwV3d* axis, float angle,
                       RwOpCombineType combine); // 0x270204
RwFrame* RwFrameUpdateObjects(RwFrame* frame);   // 0x26F7B4
void SetAmbientColours(RwRGBAReal* colour);      // 0x6F6750
void RpClumpRender(RpClump* clump);              // 0x2BA6A4

extern char gString[] asm("gString"); // 0xBC0CE8

// Scene (0xC9B370): camera pointer at +0x08, the camera's frame
// pointer at camera+0x08, modelling matrix at frame+0x20
// (TERAMATI offsets; field names INFERENSI). Sprite.cpp carries
// its own Scene view; dedupe at integration.
struct PlayerSkinScene {
    void* pad0; // 0x00
    struct Camera {
        uint8 pad[0x8];
        RwFrame* frame; // camera+0x08
    }* camera;          // 0x08
};
extern PlayerSkinScene Scene asm("Scene");

uint32 CPlayerSkin::m_txdSlot; // 0xCE9C0C

void CPlayerSkin::Initialise() {
    const int32 slot = CTxdStore::AddTxdSlot("skin", "player", false);
    m_txdSlot = static_cast<uint32>(slot);
    CTxdStore::Create(slot);
    CTxdStore::AddRef(static_cast<int32>(m_txdSlot));
}

void CPlayerSkin::Shutdown() {
    CTxdStore::RemoveTxdSlot(static_cast<int32>(m_txdSlot));
}

RwTexture* CPlayerSkin::GetSkinTexture(const char* name) {
    CTxdStore::PushCurrentTxd();
    CTxdStore::SetCurrentTxd(static_cast<int32>(m_txdSlot), nullptr);
    RwTexture* texture = RwTextureRead(name, nullptr);
    CTxdStore::PopCurrentTxd();
    if (!texture) {
        // Quirk (TERAMATI): the fallback path is only formatted
        // into gString; nothing reads it back and nullptr is
        // returned either way. name is passed as the vararg in
        // both branches, used only by the skins format.
        if (std::strcmp(name, "$$\"\"") != 0 && name[0] != '\0') {
            std::sprintf(gString, "skins\\%s.bmp", name);
        } else {
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-extra-args"
            std::sprintf(gString, "models\\generic\\player.bmp", name);
#pragma GCC diagnostic pop
        }
    }
    return texture;
}

void CPlayerSkin::BeginFrontendSkinEdit() {}

void CPlayerSkin::EndFrontendSkinEdit() {}

void CPlayerSkin::RenderFrontendSkinEdit() {
    // Function statics (TERAMATI via nm): rotation at 0xCE9C10,
    // LastFlash at 0xCE9C14, both zero-initialised (.bss).
    static float rotation;
    static uint32 LastFlash;

    const RwV3d position{1.35f, 0.1f, 7.725f};
    const RwV3d axis{0.0f, 1.0f, 0.0f};
    RwRGBAReal ambient{0.65f, 0.65f, 0.65f, 1.0f};

    // Quirk (TERAMATI): the frame is loaded from address 0x8 —
    // INFERENSI RpClumpGetFrame(nullptr) inlined as clump->frame
    // (RpClump::frame at +0x8, RpAnimBlend.h), matching the
    // RpClumpRender(nullptr) at the end. The volatile read keeps
    // the load (and the crash) instead of letting the compiler
    // treat the whole body as unreachable.
    RpClump* clump = nullptr;
    RwFrame* frame = *reinterpret_cast<RwFrame* volatile*>(
        reinterpret_cast<char*>(clump) + 0x8);

    const uint32 now = CTimer::m_snTimeInMillisecondsPauseMode;
    if (now - LastFlash >= 8) { // unsigned compare (TERAMATI)
        rotation += 2.0f;
        if (rotation > 360.0f) {
            rotation += -360.0f;
        }
        LastFlash = now;
    }

    RwFrameTransform(frame, &Scene.camera->frame->modelling,
                     static_cast<RwOpCombineType>(0));
    RwFrameTranslate(frame, &position, static_cast<RwOpCombineType>(1));
    RwFrameRotate(frame, &axis, rotation, static_cast<RwOpCombineType>(1));
    RwFrameUpdateObjects(frame);
    SetAmbientColours(&ambient);
    RpClumpRender(clump);
}
