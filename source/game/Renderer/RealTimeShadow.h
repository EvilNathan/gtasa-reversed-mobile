#pragma once

#include "../../core/Types.h"
#include "ShadowCamera.h" // CShadowCamera, RwRGBA, RwCamera/RwTexture/RpLight/RpClump/RpAtomic fwd

// CRealTimeShadow — original in Renderer/RealTimeShadow.cpp
// (DWARF decl Renderer/RealTimeShadow.h:55, size 0x50). All 13
// ledger rows (11 unique symbols; C1/C2 and D1/D2 alias) are
// reimplemented in RealTimeShadow.cpp from the arm64 disassembly
// of the locked target at 0x6DC18C..0x6DC990.
// Status: reversed, NOT yet verified on device (see ledger).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - RwSphere is defined here (0x10, DWARF); VisibilityPlugins.h
//   and ClothesBuilder.h define it too. One definition must win.
// - Shadows.h / Physical.h / Building.h / Object.h / Vehicle.h /
//   Ped.h only forward-declare CRealTimeShadow; this header is
//   the full definition and can replace those forward decls.
// - Physical.h / Building.cpp carry a partial
//   CRealTimeShadowManager declaration (ReturnRealTimeShadow /
//   DoShadowThisFrame only); the manager itself (size 0x170,
//   DWARF) is a separate class/batch, not defined here.
//   RealTimeShadow.cpp reaches its embedded cameras at raw
//   offsets +0x150 (m_IPCameraMB) / +0x160 (m_IPCameraGradient).
// - GetClumpBoundingSphere()/GetClumpWorldBoundingSphere() are
//   DWARF-declared but have no ledger symbol (inlined at call
//   sites, INFERENSI); defined inline here so no extra symbol
//   is emitted.
//
// Quirks preserved (TERAMATI):
// - Ctor leaves both bounding spheres untouched.
// - Destroy()/~CRealTimeShadow() are identical bodies; the
//   light frame is destroyed even if it is null (only the
//   light pointer itself is checked).
// - Create() stores AA/blur/gradient only on success; the
//   int type argument only picks the shadow size (0->2^9,
//   1->2^8, anything else->2^4) and is not stored.
// - SetShadowedObject() with a null RwObject returns false but
//   keeps m_pPhysical set; with an rpObject type other than
//   1/2/3 it Destroy()s itself and returns false. Type 3 sets
//   up neither sphere, so the frustum/center use stale values.
// - SetLightProperties() dereferences the light unchecked;
//   only its frame is null-checked (and returned as-is).
// - Update() never blurs: m_nNumBlurPass only nulls the raster
//   handed to the manager gradient camera when the manager MB
//   camera is absent, and that call is skipped entirely when
//   MobileSettings quality == 2 or gradient-disappear is off.
// - GetShadowRwTexture()/DrawBorderAroundTexture()/Update()/
//   Render() dereference m_ShadowCamera unchecked.
// - Render() ignores its float argument; its int argument is
//   floor-divided by 4 (negative values give remainder 0..3).

class CPhysical;
struct RwFrame;

// RwSphere (basphere.h, size 0x10).
struct RwSphere {
    float centre[3]; // 0x00
    float radius;    // 0x0C
};
VALIDATE_SIZE(RwSphere, 0x10);
VALIDATE_OFFSET(RwSphere, radius, 0xC);

class CRealTimeShadow {
public:
    CPhysical* m_pPhysical;              // 0x00
    uint8 m_usedThisFrame;               // 0x08 (bool8)
    int8 m_fadeVal;                      // 0x09
    uint8 m_pad0A[0x10 - 0x0A];          // 0x0A
    CShadowCamera* m_ShadowCamera;       // 0x10
    bool m_bAAResample;                  // 0x18
    uint8 m_pad19[0x1C - 0x19];          // 0x19
    uint32 m_nNumBlurPass;               // 0x1C
    bool m_bGradientDistDisappear;       // 0x20
    uint8 m_pad21[0x24 - 0x21];          // 0x21
    uint32 m_rpObjectType;               // 0x24
    RpLight* m_pDirectionalLight;        // 0x28
    RwSphere m_ClumpBoundingSphere;      // 0x30
    RwSphere m_ClumpWorldBoundingSphere; // 0x40

    CRealTimeShadow();
    ~CRealTimeShadow();

    bool Create(int32 type, bool aaResample, int32 numBlurPass,
                bool gradientDistDisappear);
    bool SetShadowedObject(CPhysical* physical);
    void Destroy();
    RwTexture* Update();
    RwTexture* GetShadowRwTexture();
    void Render(int32 index, float scale);
    RwFrame* SetLightProperties(float angleX, float angleY,
                                bool copyToCamera);
    void DrawBorderAroundTexture(const RwRGBA& colour);
    RwSphere* GetClumpBoundingSphere() { return &m_ClumpBoundingSphere; }
    RwSphere* GetClumpWorldBoundingSphere() {
        return &m_ClumpWorldBoundingSphere;
    }
    CShadowCamera* GetShadowCamera();
};
VALIDATE_SIZE(CRealTimeShadow, 0x50);
VALIDATE_OFFSET(CRealTimeShadow, m_pPhysical, 0x0);
VALIDATE_OFFSET(CRealTimeShadow, m_usedThisFrame, 0x8);
VALIDATE_OFFSET(CRealTimeShadow, m_fadeVal, 0x9);
VALIDATE_OFFSET(CRealTimeShadow, m_ShadowCamera, 0x10);
VALIDATE_OFFSET(CRealTimeShadow, m_bAAResample, 0x18);
VALIDATE_OFFSET(CRealTimeShadow, m_nNumBlurPass, 0x1C);
VALIDATE_OFFSET(CRealTimeShadow, m_bGradientDistDisappear, 0x20);
VALIDATE_OFFSET(CRealTimeShadow, m_rpObjectType, 0x24);
VALIDATE_OFFSET(CRealTimeShadow, m_pDirectionalLight, 0x28);
VALIDATE_OFFSET(CRealTimeShadow, m_ClumpBoundingSphere, 0x30);
VALIDATE_OFFSET(CRealTimeShadow, m_ClumpWorldBoundingSphere, 0x40);
