#pragma once

#include "../../core/Types.h"
#include "RQTexture.h"
#include "RenderQueue.h"

// RQRenderTarget — original RWMBR/SDK/rq/RQRenderTarget.h:19
// (DWARF), size 0x18, no vtable. All 6 ledger RQRenderTarget
// symbols (0x265D88..0x269840) are reimplemented in
// RQRenderTarget.cpp from the arm64 disassembly of the locked
// target (SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// The protected ctor (RQRenderTarget.h:28) and the getters
// (RQRenderTarget.h:32..67) have no ledger symbols: they were
// inline in the original header. The ctor body is TERAMATI
// inlined in both Create overloads (stores colorType/depthType
// only; targetTexture/sharedDepth are set by the derived
// ES2RenderTarget ctor). Getter bodies are INFERENSI from
// their names/members; HasDepth is INFERENSI as
// depthType != TDT_None (BELUM TERBUKTI whether sharedDepth
// also counts).
//
// CONFLICTS / DEDUPE for the coordinator:
// - ES2RenderTarget (RQES2Texture.cpp:530, size 0x28) is
//   declared here minimally because Create constructs it; only
//   its inline ctors (lines 537/545, TERAMATI inlined in
//   Create) are defined. ResolveBackBuffer (line 554) and the
//   static backBuffer (0x85248C) stay external. When
//   ES2RenderTarget itself is reversed, move it to its own TU.
// - RQTexture::target (+0x28) is protected and RQRenderTarget
//   is not a friend, so the ES2RenderTarget ctors write it by
//   offset (TERAMATI store at 0x265DEC/0x265F3C). A friend
//   declaration or an ES2Texture(RQRenderTarget*) ctor in
//   RQTexture.h would remove the offset write.
// - GetES2TargetFormat (0x265420, RQRenderTarget.h) is a free
//   function, not a ledger RQRenderTarget symbol; its mapping
//   (colorType == TCT_RGB_565 ? TF_RGB_565 : TF_RGBA_8888) is
//   inlined in the ctors below exactly as in Create.

// DWARF enumerator values TERAMATI (RQRenderTarget.h:8/13).
enum RQTargetColorType : int32 {
    TCT_RGB_565 = 0,
    TCT_RGBA_8888 = 1,
};

enum RQTargetDepthType : int32 {
    TDT_None = 0,
    TDT_LowAcc = 1,
    TDT_HighAcc = 2,
};

class RQRenderTarget {
protected:
    RQTexture* targetTexture;     // 0x00
    RQTargetColorType colorType;  // 0x08
    RQTargetDepthType depthType;  // 0x0C
    RQRenderTarget* sharedDepth;  // 0x10

    static RQRenderTarget* selected; // 0x89A308

    // Inline in the original; TERAMATI stores are colorType /
    // depthType only (targetTexture/sharedDepth are written by
    // the derived ctor right after). Null-initialising them
    // here is unobservable in Create.
    RQRenderTarget(RQTargetColorType colorType_,
                   RQTargetDepthType depthType_)
        : targetTexture(nullptr), colorType(colorType_),
          depthType(depthType_), sharedDepth(nullptr) {}

public:
    // Inline getters (INFERENSI bodies, see header note).
    // GetWidth/GetHeight/GetTextureFormat dereference
    // targetTexture unchecked (INFERENSI).
    uint32 GetWidth() const { return targetTexture->GetWidth(); }
    uint32 GetHeight() const { return targetTexture->GetHeight(); }
    RQTextureFormat GetTextureFormat() const {
        return targetTexture->GetFormat();
    }
    RQTexture* GetTexture() { return targetTexture; }
    bool HasDepth() const { return depthType != TDT_None; }
    RQTargetColorType GetColorType() const { return colorType; }
    RQTargetDepthType GetDepthType() const { return depthType; }
    RQRenderTarget* GetSharedDepth() const { return sharedDepth; }
    static RQRenderTarget* GetSelectedTarget() { return selected; }

    static RQRenderTarget* Create(uint32 width, uint32 height,
                                  RQTargetColorType colorType,
                                  RQTargetDepthType depthType); // 0x265D88
    // Shares sharedDepthTarget's depth: depthType is copied
    // from it (dereferenced unchecked, quirk TERAMATI).
    static RQRenderTarget* Create(uint32 width, uint32 height,
                                  RQTargetColorType colorType,
                                  RQRenderTarget* sharedDepthTarget); // 0x265ED4
    // No-op when target is already selected unless force
    // (parameter name INFERENSI). Also enqueues rqDisableCull with
    // 1 for a square target texture, 0 otherwise (TERAMATI;
    // nullptr target enqueues 0).
    static void Select(RQRenderTarget* target, bool force); // 0x266024
    static void Viewport(int32 x, int32 y, uint32 width,
                         uint32 height); // 0x269728
    // color is copied as 4 floats, dereferenced unchecked
    // (quirk TERAMATI).
    static void Clear(uint32 flags, float* color, float depth,
                      int32 stencil); // 0x269840
    // Enqueues rqTargetDelete; if target was selected, first
    // enqueues rqTargetSelect(nullptr) and clears selected
    // after that enqueue (TERAMATI order). No null check:
    // Delete(nullptr) with nothing selected still enqueues
    // both commands (quirk TERAMATI).
    static void Delete(RQRenderTarget* target); // 0x266250

    // Layout pin (members are protected, so the offsetof
    // checks live in this complete-class context; never
    // called, emits nothing).
    static void ValidateLayout() {
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
    VALIDATE_OFFSET(RQRenderTarget, targetTexture, 0x00);
    VALIDATE_OFFSET(RQRenderTarget, colorType, 0x08);
    VALIDATE_OFFSET(RQRenderTarget, depthType, 0x0C);
    VALIDATE_OFFSET(RQRenderTarget, sharedDepth, 0x10);
#pragma GCC diagnostic pop
    }
};

VALIDATE_SIZE(RQRenderTarget, 0x18);

// Minimal ES2RenderTarget (see CONFLICTS above). Members and
// offsets DWARF TERAMATI; GLuint is uint32.
class ES2RenderTarget : public RQRenderTarget {
public:
    uint32 colorBuffer; // 0x18
    uint32 depthBuffer; // 0x1C
    uint32 frameBuffer; // 0x20
    // pad 0x24..0x27
    static uint32 backBuffer; // external, 0x85248C

    // Inline in the original (RQES2Texture.cpp:537), TERAMATI
    // inlined in Create 0x265D88. Quirk: any colorType other
    // than TCT_RGB_565 maps to TF_RGBA_8888. The texture is
    // created mip-less and its protected target member (+0x28)
    // is written by offset (see CONFLICTS).
    ES2RenderTarget(uint32 width, uint32 height,
                    RQTargetColorType colorType_,
                    RQTargetDepthType depthType_)
        : RQRenderTarget(colorType_, depthType_), colorBuffer(0),
          depthBuffer(0), frameBuffer(0) {
        targetTexture = new ES2Texture(
            colorType_ == TCT_RGB_565 ? TF_RGB_565 : TF_RGBA_8888,
            width, height, false);
        *reinterpret_cast<RQRenderTarget**>(
            reinterpret_cast<char*>(targetTexture) + 0x28) = this;
    }
    // Inline in the original (RQES2Texture.cpp:545), TERAMATI
    // inlined in Create 0x265ED4: depthType copied from the
    // shared target (unchecked deref), sharedDepth = shared.
    ES2RenderTarget(uint32 width, uint32 height,
                    RQTargetColorType colorType_,
                    ES2RenderTarget* shared)
        : RQRenderTarget(colorType_, shared->depthType),
          colorBuffer(0), depthBuffer(0), frameBuffer(0) {
        sharedDepth = shared;
        targetTexture = new ES2Texture(
            colorType_ == TCT_RGB_565 ? TF_RGB_565 : TF_RGBA_8888,
            width, height, false);
        *reinterpret_cast<RQRenderTarget**>(
            reinterpret_cast<char*>(targetTexture) + 0x28) = this;
    }
};

VALIDATE_SIZE(ES2RenderTarget, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(ES2RenderTarget, colorBuffer, 0x18);
VALIDATE_OFFSET(ES2RenderTarget, depthBuffer, 0x1C);
VALIDATE_OFFSET(ES2RenderTarget, frameBuffer, 0x20);
#pragma GCC diagnostic pop
