#include "WidgetRegion.h"

#include <cmath>

// CWidgetRegion, reversed from libGTASA.so arm64
// 0x37FED4..0x380298 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace regionext {
// CSprite2d::Draw(CRect const&, CRGBA const&); not declared on
// the minimal CSprite2d in HUD/Widget.h.
void SpriteDraw(void* sprite, CRect const& rect, CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
// CSprite2d::Draw(CRect const&, CRGBA const&, 8 UV floats).
void SpriteDrawUV(void* sprite, CRect const& rect,
                  CRGBA const& colour, float u0, float v0, float u1,
                  float v1, float u2, float v2, float u3, float v3)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBAffffffff");

// RsGlobal: only the screen size fields are claimed (TERAMATI:
// int32 width at +0x08, height at +0x0C).
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern RsGlobalType RsGlobal asm("RsGlobal");
} // namespace regionext

// 0x37FED4. Flags arrive as int32 here but uint32 in the base
// ctor (TERAMATI: same register, no conversion).
CWidgetRegion::CWidgetRegion(char const* textureName,
                             WidgetPosition const& pos, int32 flags,
                             HIDMapping mapping)
    : CWidget(textureName, pos, (uint32)flags, mapping) {}

// 0x37FF04. Bare tail call to the base implementation (TERAMATI).
void CWidgetRegion::Update() { CWidget::Update(); }

// 0x37FF08. Nothing is drawn without a texture or at alpha 0
// (TERAMATI: m_Sprite.m_pTexture and m_Color.a checks).
void CWidgetRegion::Draw() {
    if (m_Sprite.m_pTexture && m_Color.a)
        regionext::SpriteDraw(&m_Sprite, m_RectScreen, m_Color);
}

// 0x37FF30. this is unused (TERAMATI); the value is returned
// untouched at the 640 reference width, else scaled by
// width / 640 in that operation order (value / 640 * width).
float CWidgetRegion::StretchX(float value) {
    int32 width = regionext::RsGlobal.maximumWidth;
    if (width == 640)
        return value;
    return value / 640.0f * (float)width;
}

// 0x37FF5C. Same shape against the 448 reference height.
float CWidgetRegion::StretchY(float value) {
    int32 height = regionext::RsGlobal.maximumHeight;
    if (height == 448)
        return value;
    return value / 448.0f * (float)height;
}

// 0x37FF88. Nine-slice frame: the rect is split into a 3x3 grid
// whose corner size is min(half-extent, corner) per axis
// (TERAMATI fabs/fminnm), drawn bottom row first with UV bands
// 0 / 0.33 / 0.66 / 1 on both axes (TERAMATI constants). The
// colour is white with alpha truncated from the float argument
// (TERAMATI fcvtzs into CRGBA(255, 255, 255, alpha)). No
// texture/alpha early-out here, unlike Draw (quirk, TERAMATI).
// UV corner order per quad is (left,bottom) (right,bottom)
// (left,top) (right,top) (INFERENSI from the value pattern).
void CWidgetRegion::DrawFrame(float corner, CRect rect, float alpha) {
    CRGBA colour(255, 255, 255, (uint8)(int32)alpha);

    float cornerX =
        std::fmin(std::fabs(rect.right - rect.left) * 0.5f, corner);
    float cornerY =
        std::fmin(std::fabs(rect.top - rect.bottom) * 0.5f, corner);

    float xs[4] = {rect.left, rect.left + cornerX,
                   rect.right - cornerX, rect.right};
    // Rows bottom to top: {top, bottom} per row (CRect top is
    // the maximum y).
    float rowTop[3] = {rect.bottom + cornerY, rect.top - cornerY,
                       rect.top};
    float rowBottom[3] = {rect.bottom, rect.bottom + cornerY,
                          rect.top - cornerY};
    float uv[4] = {0.0f, 0.33f, 0.66f, 1.0f};

    for (int32 row = 0; row < 3; row++) {
        for (int32 col = 0; col < 3; col++) {
            CRect quad(xs[col], rowTop[row], xs[col + 1],
                       rowBottom[row]);
            regionext::SpriteDrawUV(&m_Sprite, quad, colour, uv[col],
                                    uv[row], uv[col + 1], uv[row],
                                    uv[col], uv[row + 1],
                                    uv[col + 1], uv[row + 1]);
        }
    }
}
