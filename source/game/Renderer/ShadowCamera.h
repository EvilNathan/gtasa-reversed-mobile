#pragma once

#include "../../core/Types.h"

// CShadowCamera — original in Renderer/RealTimeShadow.cpp
// (DWARF decl Renderer/RealTimeShadow.h:16, size 0x10). All 22
// ledger rows (20 unique symbols; C1/C2 and D1/D2 alias) are
// reimplemented in ShadowCamera.cpp from the arm64 disassembly
// of the locked target at 0x6DB11C..0x6DC18C. File is named
// ShadowCamera.* because CRealTimeShadow (same original TU) is
// a separate class/batch.
// Status: reversed, NOT yet verified on device (see ledger).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - RwRGBA is defined here (4 bytes, DWARF); PostEffects.h /
//   VehicleModelInfo.h / ProcObjects.h / Fx.h / ClothesBuilder.h
//   define it too. One definition must win.
// - RwCamera/RwTexture/RwRaster/RpLight/RpClump/RpAtomic/CPed/
//   RwV3d/RwV2d are forward-declared; ShadowCamera.cpp accesses
//   them at raw byte offsets observed in the disassembly.
// - GetRwCamera()/operator RwCamera*() are DWARF-declared but
//   have no ledger symbol (inlined at call sites, INFERENSI);
//   defined inline here so no extra symbol is emitted.
//
// Quirks preserved (TERAMATI):
// - ~CShadowCamera tail-calls Destroy().
// - Create() failure at any step calls Destroy() and returns
//   null; texture bytes [0x60]=2, [0x61]=0x33 are poked raw.
// - ReInitRasters() does not null-check camera/raster/texture.
// - Update(RpClump) restores geometry flags only on the
//   BeginUpdate-success path; GetTaskJetPack is called twice.
// - InvertRaster/DrawOutlineBorder/MakeGradientRaster leave
//   vertex UVs unwritten; RasterGradient leaves v0.v and v1.x
//   unwritten and gives v2 UV (0,1) instead of (1,0).
// - ShadowRasterRender reads size/raster from the global
//   RwEngineInstance camera chain, not from this, returns that
//   raster, and vertex 0 U is the bit pattern 0xFFFFFFFF.
// - RasterResample uses raster width for both axes.
// - RasterBlur ignores its int argument and the raster content:
//   returns the argument if a camera exists, else null.
// - RasterGradient swaps the camera raster, restores it even
//   when BeginUpdate fails, and returns the argument raster.
// - MakeGradientRaster returns null when raster height < 1
//   (even though a raster exists) and draws height+1 lines.

struct RwCamera;
struct RwTexture;
struct RwRaster;
struct RpLight;
struct RpClump;
struct RpAtomic;
struct RwV3d;
struct RwV2d;
class CPed;

// RwRGBA (bacolor.h, size 0x04).
struct RwRGBA {
    uint8 red;
    uint8 green;
    uint8 blue;
    uint8 alpha;
};
VALIDATE_SIZE(RwRGBA, 0x4);

class CShadowCamera {
public:
    RwCamera* m_pShadowCamera;   // 0x00
    RwTexture* m_pShadowTexture; // 0x08

    CShadowCamera();
    ~CShadowCamera();

    RwCamera* Create(int32 sizePow2);
    void Destroy();
    void ReInitRasters();
    RwCamera* SetFrustum(float frustum);
    RwCamera* SetLight(RpLight* light);
    RwCamera* SetCenter(RwV3d* center);
    RwCamera* Update(RpClump* clump, bool isVehicle, CPed* ped);
    RwCamera* Update(RpAtomic* atomic);
    RwRaster* ShadowRasterRender(RwV2d* coords);
    RwRaster* GetRwRenderRaster();
    RwTexture* GetRwRenderTexture();
    RwCamera* GetRwCamera() { return m_pShadowCamera; }
    operator RwCamera*() { return m_pShadowCamera; }
    RwRaster* RasterResample(RwRaster* raster);
    RwRaster* RasterBlur(RwRaster* raster, int32 blur);
    RwRaster* RasterGradient(RwRaster* raster);
    RwRaster* MakeGradientRaster();
    RwRaster* DrawOutlineBorder(const RwRGBA& colour);
    void InvertRaster();
    void ApplyAlphaMapToRaster();
};
VALIDATE_SIZE(CShadowCamera, 0x10);
VALIDATE_OFFSET(CShadowCamera, m_pShadowCamera, 0x0);
VALIDATE_OFFSET(CShadowCamera, m_pShadowTexture, 0x8);
