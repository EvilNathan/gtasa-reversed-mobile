#pragma once

#include "../../core/Types.h"

// RQTexture — original RWMBR/SDK/rq/RQTexture.h:53 (DWARF),
// size 0x30, vtable 7 slots: ~RQTexture, (deleting dtor),
// SetAniso, SetWrap, SetMipMode, UploadMip (pure), Select
// (pure). All 14 ledger RQTexture symbols (0x265438..0x26B2C4)
// are reimplemented in RQTexture.cpp from the arm64
// disassembly of the locked target (SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// The ctor (RQTexture.h:65) and the small getters
// (RQTexture.h:81..139) have no ledger symbols: they were
// inline in the original header. The ctor body is TERAMATI
// inlined in Create (0x265468..0x2654A0); the getters are
// INFERENSI from their names/members. IsSelected/GetSelected
// bodies are INFERENSI (selected[4] scan / index, no bounds
// check visible anywhere).
//
// CONFLICTS / DEDUPE for the coordinator:
// - ES2Texture (RQES2Texture.cpp:178, size 0x38) is declared
//   here minimally because Create constructs it; only its
//   inline ctor (line 186, TERAMATI in Create) is defined.
//   Its dtor/UploadMip/Select (ledger ES2Texture 0x266B04 /
//   0x266C48 / 0x266EA0), second ctor (RQRenderTarget*,
//   line 189) and statics (curActiveTexture, boundTextures[8],
//   activeTextures[3]) stay external/undeclared. When
//   ES2Texture itself is reversed, move it to its own TU.
// - RQRenderTarget is only forward-declared (target member).

// DWARF enumerator values TERAMATI.
enum RQTextureFormat : int32 {
    TF_RGBA_8888 = 0,
    TF_RGB_888 = 1,
    TF_RGB_565 = 2,
    TF_RGBA_5551 = 3,
    TF_RGBA_4444 = 4,
    TF_L_8 = 5,
    TF_LA_88 = 6,
    TF_DXT1 = 7,
    TF_DXT1A = 8,
    TF_DXT3 = 9,
    TF_DXT5 = 10,
    TF_ATC_NoAlpha = 11,
    TF_ATC_InterpAlpha = 12,
    TF_ATC_ExplicitAlpha = 13,
    TF_PVR_2BPP_RGB = 14,
    TF_PVR_2BPP_RGBA = 15,
    TF_PVR_4BPP_RGB = 16,
    TF_PVR_4BPP_RGBA = 17,
    TF_ETC1 = 18,
};

enum RQWrapMode : int32 {
    WM_Repeat = 0,
    WM_Clamp = 1,
};

enum RQMipMode : int32 {
    MM_None = 0,
    MM_NearestLinear = 1,
    MM_LinearLinear = 2,
};

enum RQAnisoMode : int32 {
    AM_Normal = 0,
    AM_High = 1,
};

class RQRenderTarget;

class RQTexture {
protected:
    uint32 width;       // 0x08
    uint32 height;      // 0x0C
    bool hasMips;       // 0x10 (pad 0x11..0x13 uninitialised)
    RQTextureFormat format; // 0x14
    RQWrapMode xWrap;   // 0x18
    RQWrapMode yWrap;   // 0x1C
    RQMipMode mipMode;  // 0x20
    RQAnisoMode anisoMode; // 0x24
    RQRenderTarget* target; // 0x28

    static RQTexture* selected[4]; // 0x89A2E8

    // Inline in the original; defaults TERAMATI from the
    // constant block at 0x712F00 stored to +0x18 in Create:
    // xWrap = yWrap = WM_Clamp, mipMode = MM_None,
    // anisoMode = AM_Normal, target = nullptr.
    RQTexture(RQTextureFormat format_, uint32 width_,
              uint32 height_, bool hasMips_)
        : width(width_), height(height_), hasMips(hasMips_),
          format(format_), xWrap(WM_Clamp), yWrap(WM_Clamp),
          mipMode(MM_None), anisoMode(AM_Normal),
          target(nullptr) {}

public:
    virtual ~RQTexture(); // 0x26B2C0 (empty)

    // Inline getters (INFERENSI bodies, see header note).
    uint32 GetWidth() const { return width; }
    uint32 GetHeight() const { return height; }
    bool HasMips() const { return hasMips; }
    RQTextureFormat GetFormat() const { return format; }
    RQWrapMode GetWrapX() const { return xWrap; }
    RQWrapMode GetWrapY() const { return yWrap; }
    RQMipMode GetMipMode() const { return mipMode; }
    bool IsSelected() const {
        for (RQTexture* tex : selected)
            if (tex == this)
                return true;
        return false;
    }

    void GetMipDimensions(uint32 mip, int32& outWidth,
                          int32& outHeight) const; // 0x269310
    uint32 GetMipSize(uint32 mip) const;           // 0x2695D4
    uint32 GetNumComponents() const;               // 0x269704
    static RQTexture* GetSelected(uint32 index) {
        return selected[index]; // INFERENSI, no bounds check
    }

    virtual void SetAniso(RQAnisoMode mode);       // 0x268FDC
    virtual void SetWrap(RQWrapMode x, RQWrapMode y); // 0x2690E4
    virtual void SetMipMode(RQMipMode mode);       // 0x269208

    static uint32 GetTextureSize(uint32 width, uint32 height,
                                 RQTextureFormat format); // 0x2693CC
    static uint32 GetMipOffset(uint32 width, uint32 height,
                               RQTextureFormat format,
                               uint32 mip); // 0x2694A4
    static void ConvertToRaw32(uint8* dst, uint8* src,
                               uint32 width, uint32 height,
                               RQTextureFormat format); // 0x26996C
    static void ConvertToRaw16(uint8* dst, uint8* src,
                               uint32 width, uint32 height,
                               RQTextureFormat format); // 0x26A000

    static RQTexture* Create(RQTextureFormat format, uint32 width,
                             uint32 height, bool hasMips); // 0x265438
    static void Delete(RQTexture* tex);                    // 0x265564

    virtual void UploadMip(uint32 mip, const void* data) = 0;
    virtual void Select(uint32 stage) = 0;

    // Layout pin (members are protected, so the offsetof
    // checks live in this complete-class context; never
    // called, emits nothing).
    static void ValidateLayout() {
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
    VALIDATE_OFFSET(RQTexture, width, 0x08);
    VALIDATE_OFFSET(RQTexture, height, 0x0C);
    VALIDATE_OFFSET(RQTexture, hasMips, 0x10);
    VALIDATE_OFFSET(RQTexture, format, 0x14);
    VALIDATE_OFFSET(RQTexture, xWrap, 0x18);
    VALIDATE_OFFSET(RQTexture, yWrap, 0x1C);
    VALIDATE_OFFSET(RQTexture, mipMode, 0x20);
    VALIDATE_OFFSET(RQTexture, anisoMode, 0x24);
    VALIDATE_OFFSET(RQTexture, target, 0x28);
#pragma GCC diagnostic pop
    }
};

VALIDATE_SIZE(RQTexture, 0x30);

// Minimal ES2Texture (see CONFLICTS above). texID +0x30 DWARF.
class ES2Texture : public RQTexture {
    uint32 texID; // 0x30, GLuint; padding 0x34..0x37

public:
    // Inline in the original (RQES2Texture.cpp:186).
    ES2Texture(RQTextureFormat format_, uint32 width_,
               uint32 height_, bool hasMips_)
        : RQTexture(format_, width_, height_, hasMips_),
          texID(0) {}
    ~ES2Texture() override; // external, 0x266B04
    void UploadMip(uint32 mip, const void* data) override; // 0x266C48
    void Select(uint32 stage) override;                    // 0x266EA0
};

VALIDATE_SIZE(ES2Texture, 0x38);
