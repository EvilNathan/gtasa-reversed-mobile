// CCheckpoint::Render, reversed from the arm64 disassembly of
// the locked target at 0x6E8314 (1204 bytes; jump table at
// 0x764DE0). Status: reversed, NOT yet verified on device.
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Dispatch on m_nType (TERAMATI): types 0/1/2 share the
// water-clamp + type-2 marker path (type 1 also draws the
// finish-flag sprite, type 0 also queues a direction arrow);
// type 3 places a type-4 marker only when the player is at
// least 2*m_fSize away; types 4/5/7/8 place one type-4 marker;
// type 6 places four type-4 markers along m_pointDir; any
// other type (including the 257 free sentinel) is a no-op.
//
// Quirks kept (TERAMATI):
// - Types 0/1/2 mutate m_pos.z up to the water level when the
//   water is at/above it, and pass flag=false to PlaceMarker
//   exactly then; no water / water below / NaN water all pass
//   flag=true and leave m_pos.z alone.
// - The type-1 sprite path dereferences gpFinishFlagTex and
//   its first field (raster, INFERENSI) with no null check,
//   sets render states 1/8/6/12/2 but restores only 1/8/6/12
//   (texture-address 2 is left at 1), and draws with
//   intensity 255, u1=u2=0.
// - Type 6 alpha is rwColour.a + 0xF0 / +0xE0 / +0xD0 passed
//   through a uint8 parameter, i.e. it wraps modulo 256.
// - Type 3 distance uses m_fSize (not m_fCameraRange); a NaN
//   distance places the marker (b.lt not taken).
// - The type-0 direction arrow is queued in the first
//   inactive ms_directionArrows slot (silently dropped when
//   all 5 are active) with normal = -m_pointDir, colour
//   (255,64,64,255) (rodata 0x764DA0), fSize = m_fSize/1.6f
//   (rodata 0x73EB00) and pos.z = m_pos.z + 3 (after the
//   possible water clamp).

#include "Checkpoint.h"

#include <cmath>
#include <cstdint>

// ---- externals (TERAMATI via PLT/GOT relocations) ----
// Reversed elsewhere, reached by asm label because their
// canonical headers cannot be included here (see Checkpoint.h):
//   C3dMarkers::PlaceMarker 0x6E7A50, ms_directionArrows
//   0xCFE4B8 (Renderer/3dMarkers.h layout, mirrored below),
//   CSprite::CalcScreenCoors 0x6E9DF8 (RwV3d layout == CVector),
//   CSprite::RenderOneXLUSprite 0x6EA5AC,
//   CWaterLevel::GetWaterLevelNoWaves 0x6BA8DC.
struct C3dMarker;
C3dMarker* ext_PlaceMarker(unsigned long long id, uint16 type,
                           CVector& pos, float size, uint8 r,
                           uint8 g, uint8 b, uint8 a,
                           uint16 pulsePeriod, float pulseFraction,
                           int16 rotateRate, float nx, float ny,
                           float nz, bool flag)
    asm("_ZN10C3dMarkers11PlaceMarkerEytR7CVectorfhhhhtfsfffb");

struct DirectionArrow { // C3dMarkers::directionArrows, 0x30
    bool bActive;       // 0x00
    uint8 m_pad01[3];   // 0x01
    CVector pos;        // 0x04
    float fSize;        // 0x10
    CVector normal;     // 0x14
    int32 r, g, b, a;   // 0x20
};
VALIDATE_SIZE(DirectionArrow, 0x30);
VALIDATE_OFFSET(DirectionArrow, pos, 0x04);
VALIDATE_OFFSET(DirectionArrow, fSize, 0x10);
VALIDATE_OFFSET(DirectionArrow, normal, 0x14);
VALIDATE_OFFSET(DirectionArrow, r, 0x20);
extern DirectionArrow ext_directionArrows[5]
    asm("_ZN10C3dMarkers18ms_directionArrowsE");

bool ext_CalcScreenCoors(const CVector& pos, CVector* screen,
                         float* w, float* h, bool checkFar,
                         bool checkNear)
    asm("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb");
void ext_RenderOneXLUSprite(float x, float y, float z, float sizeX,
                            float sizeY, uint8 r, uint8 g, uint8 b,
                            int16 intensity, float rhw, uint8 alpha,
                            uint8 flipU, uint8 flipV, float u1,
                            float u2)
    asm("_ZN7CSprite18RenderOneXLUSpriteEfffffhhhsfhhhff");
bool ext_GetWaterLevelNoWaves(float x, float y, float z,
                              float* level, float* bigWaves,
                              float* smallWaves)
    asm("_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_");

// Not yet reversed (ledger unmapped), plain declarations with
// the original signatures (same as Control/Checkpoints.cpp):
//   FindPlayerCoors(int) 0x4EFEA8 (CVector by value),
//   RwRenderStateSet(RwRenderState, void*) 0x27D668.
CVector FindPlayerCoors(int32 player);
int32 RwRenderStateSet(RwRenderState state, void* value);

// Defined in Renderer/SpecialFX.cpp (0xCFE420); only its first
// field is read here, as the texture raster (INFERENSI).
struct RwTexture;
extern RwTexture* gpFinishFlagTex;

namespace {

void SetState(RwRenderState state, std::uintptr_t value) {
    RwRenderStateSet(state, reinterpret_cast<void*>(value));
}

// The shared type-4 marker call of types 3/4/5/6/7/8: normal
// is m_pointDir, rotateRate/pulse come from the checkpoint.
void PlaceType4(CCheckpoint& cp, CVector& pos, uint8 alpha) {
    ext_PlaceMarker(cp.m_nIdentifier, 4, pos, cp.m_fSize,
                    cp.rwColour.r, cp.rwColour.g, cp.rwColour.b,
                    alpha, cp.m_nPulsePeriod, cp.m_fPulseFraction,
                    cp.m_nRotateRate, cp.m_pointDir.x,
                    cp.m_pointDir.y, cp.m_pointDir.z, false);
}

} // namespace

// 0x6E8314.
void CCheckpoint::Render() {
    switch (m_nType) {
    case 0:
    case 1:
    case 2: {
        float waterLevel = 0.0f;
        bool flag = true;
        if (ext_GetWaterLevelNoWaves(m_pos.x, m_pos.y, m_pos.z,
                                     &waterLevel, nullptr,
                                     nullptr) &&
            waterLevel >= m_pos.z) { // NaN: flag stays true
            flag = false;
            m_pos.z = waterLevel;
        }
        if (m_nType == 1) {
            CVector flagPos(m_pos.x, m_pos.y, m_pos.z + 3.0f);
            SetState(rwRENDERSTATETEXTURERASTER,
                     reinterpret_cast<std::uintptr_t>(
                         *reinterpret_cast<void**>(gpFinishFlagTex)));
            SetState(rwRENDERSTATEZWRITEENABLE, 0);
            SetState(rwRENDERSTATEZTESTENABLE, 1);
            SetState(rwRENDERSTATEVERTEXALPHAENABLE, 1);
            SetState(rwRENDERSTATETEXTUREADDRESS, 1);
            CVector screen;
            float w = 0.0f, h = 0.0f;
            if (ext_CalcScreenCoors(flagPos, &screen, &w, &h,
                                    false, true)) {
                ext_RenderOneXLUSprite(
                    screen.x, screen.y, screen.z,
                    m_fSize * w * 0.5f, m_fSize * h * 0.5f,
                    rwColour.r, rwColour.g, rwColour.b, 255,
                    1.0f / screen.z, rwColour.a, 0, 0, 0.0f, 0.0f);
            }
            SetState(rwRENDERSTATETEXTURERASTER, 0);
            SetState(rwRENDERSTATEZWRITEENABLE, 1);
            SetState(rwRENDERSTATEZTESTENABLE, 1);
            SetState(rwRENDERSTATEVERTEXALPHAENABLE, 0);
            // TEXTUREADDRESS deliberately not restored (quirk).
        }
        ext_PlaceMarker(m_nIdentifier, 2, m_pos, m_fSize * 1.5f,
                        rwColour.r, rwColour.g, rwColour.b,
                        rwColour.a, m_nPulsePeriod,
                        m_fPulseFraction, 1, 0.0f, 0.0f, 0.0f,
                        flag);
        if (m_nType != 0)
            return;
        for (DirectionArrow& arrow : ext_directionArrows) {
            if (arrow.bActive)
                continue;
            arrow.pos = CVector(m_pos.x, m_pos.y, m_pos.z + 3.0f);
            arrow.fSize = m_fSize / 1.6f;
            arrow.normal = CVector(-m_pointDir.x, -m_pointDir.y,
                                   -m_pointDir.z);
            arrow.r = 255;
            arrow.g = 64;
            arrow.b = 64;
            arrow.a = 255;
            arrow.bActive = true;
            return;
        }
        return;
    }
    case 3: {
        const CVector player = FindPlayerCoors(-1);
        const float dx = player.x - m_pos.x;
        const float dy = player.y - m_pos.y;
        const float dz = player.z - m_pos.z;
        // fmadd order: dy*dy, then dx, then dz (TERAMATI).
        const float dist = std::sqrt(
            std::fma(dz, dz, std::fma(dx, dx, dy * dy)));
        if (dist < m_fSize + m_fSize) // NaN places (quirk)
            return;
        PlaceType4(*this, m_pos, rwColour.a);
        return;
    }
    case 6: {
        // pos + k * m_pointDir * m_multiSize for k = 1, 2, 3
        // (fmadd with the pre-scaled direction, TERAMATI), then
        // m_pos itself; alpha wraps modulo 256 (quirk).
        static const int kAlphaAdd[3] = {0xF0, 0xE0, 0xD0};
        for (int k = 1; k <= 3; k++) {
            const float scale = static_cast<float>(k);
            CVector pos(
                std::fma(scale * m_pointDir.x, m_multiSize,
                         m_pos.x),
                std::fma(scale * m_pointDir.y, m_multiSize,
                         m_pos.y),
                std::fma(scale * m_pointDir.z, m_multiSize,
                         m_pos.z));
            PlaceType4(*this, pos,
                       static_cast<uint8>(rwColour.a +
                                          kAlphaAdd[k - 1]));
        }
        PlaceType4(*this, m_pos, rwColour.a);
        return;
    }
    case 4:
    case 5:
    case 7:
    case 8:
        PlaceType4(*this, m_pos, rwColour.a);
        return;
    default:
        return;
    }
}
