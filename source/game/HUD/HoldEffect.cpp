#include "HoldEffect.h"

#include <cmath>

// CHoldEffect, reversed from libGTASA.so arm64
// 0x352060..0x3524F4 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline.

namespace holdextern { // external symbols, original mangled names
// CWidget::SetTextureStatic (reversed in Widget.cpp; Widget.h
// cannot be included here, see HoldEffect.h conflict note).
void SetTextureStatic(CSprite2d& sprite, char* name)
    asm("_ZN7CWidget16SetTextureStaticER9CSprite2dPc"); // 0x3733E0
void RwIm2DRenderPrimitive_BUGFIX(RwPrimitiveType type,
                                  RwOpenGLVertex* vertices,
                                  int32 count)
    asm("_Z28RwIm2DRenderPrimitive_BUGFIX15RwPrimitiveType"
        "P14RwOpenGLVertexi"); // 0x6F5DCC
int32 RwRenderStateSet(RwRenderState state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv"); // 0x27D668
} // namespace holdextern

CHoldEffect* CHoldEffect::m_pChainHead;
CHoldEffect* CHoldEffect::m_pChainTail;

// 0x352060. Appends this at the chain tail. maVertices and the
// pad bytes are left uninitialised (quirk, TERAMATI). A null
// name leaves the sprite textureless; otherwise the texture is
// loaded through CWidget::SetTextureStatic with the const cast
// away (tail call in the original).
CHoldEffect::CHoldEffect(char const* name, bool square,
                         CRGBA colour, bool explicitRender)
    : m_pPrev(m_pChainTail),
      m_pNext(nullptr),
      m_RectScreen(1000000.0f, -1000000.0f, -1000000.0f,
                   1000000.0f),
      m_fProgress(0.0f),
      m_bSquare(square),
      m_Color(colour),
      m_bExplicitRender(explicitRender) {
    if (m_pPrev)
        m_pPrev->m_pNext = this;
    else
        m_pChainHead = this;
    m_pChainTail = this;
    if (name)
        holdextern::SetTextureStatic(m_Sprite, (char*)name);
}

// 0x35212C. Unlinks from the chain; ~CSprite2d runs after the
// body (tail call in the original).
CHoldEffect::~CHoldEffect() {
    if (m_pPrev)
        m_pPrev->m_pNext = m_pNext;
    else
        m_pChainHead = m_pNext;
    if (m_pNext)
        m_pNext->m_pPrev = m_pPrev;
    else
        m_pChainTail = m_pPrev;
}

// 0x352400. z = NearScreenZ + 1.0f (quirk, as in CSprite2d).
// count < 1 writes nothing; count > 48 overruns maVertices
// (quirk, no clamp in the original).
void CHoldEffect::SetVertices(int32 count, float* pos, float* uv,
                              CRGBA const& colour) {
    for (int32 i = 0; i < count; i++) {
        RwIm2DVertex& v = maVertices[i];
        v.x = pos[2 * i];
        v.y = pos[2 * i + 1];
        v.z = CSprite2d::NearScreenZ + 1.0f;
        v.rhw = CSprite2d::RecipNearClip;
        v.r = colour.r;
        v.g = colour.g;
        v.b = colour.b;
        v.a = colour.a;
        v.s = uv[2 * i];
        v.t = uv[2 * i + 1];
    }
}

// 0x352164. Triangle fan sweeping from angle -pi/2 in pi/8
// steps; segment count is int(max(progress * 16, 1)) truncated,
// so any progress in (0, 1/16] still draws one segment and
// progress > 1 overruns the 48-vertex arrays (quirk, no clamp).
// Radius uses the rect WIDTH for both axes, scaled 0.6 for
// square effects and 0.5 otherwise (TERAMATI); u is normalised
// by width, v by height, both from left/bottom. NaN progress
// passes the <= 0 test and draws one segment (fmaxnm quirk,
// TERAMATI). The original inlines SetVertices; calling it is
// the same observable behaviour.
void CHoldEffect::Draw() {
    if (m_fProgress <= 0.0f)
        return;
    if (!m_Sprite.mpTexture)
        return;

    int32 count =
        (int32)std::fmax(m_fProgress * 16.0f, 1.0f);
    if (count > 0) {
        float pos[96];
        float uv[96];
        float centreX = (m_RectScreen.left + m_RectScreen.right) *
                        0.5f;
        float centreY = (m_RectScreen.top + m_RectScreen.bottom) *
                        0.5f;
        float width =
            std::fabs(m_RectScreen.right - m_RectScreen.left);
        float height =
            std::fabs(m_RectScreen.top - m_RectScreen.bottom);
        float radius = width * (m_bSquare ? 0.6f : 0.5f);
        for (int32 i = 0; i < count; i++) {
            // Centre, then outer(i+1), then outer(i): winding
            // order is the original's (TERAMATI).
            pos[6 * i] = centreX;
            pos[6 * i + 1] = centreY;
            uv[6 * i] = 0.5f;
            uv[6 * i + 1] = 0.5f;
            for (int32 k = 0; k < 2; k++) {
                float angle = (float)(i + 1 - k) * 0.39269909f -
                              1.57079637f;
                float x = centreX + radius * std::cos(angle);
                float y = centreY + radius * std::sin(angle);
                pos[6 * i + 2 + 2 * k] = x;
                pos[6 * i + 3 + 2 * k] = y;
                uv[6 * i + 2 + 2 * k] =
                    (x - m_RectScreen.left) / width;
                uv[6 * i + 3 + 2 * k] =
                    (y - m_RectScreen.bottom) / height;
            }
        }
        SetVertices(3 * count, pos, uv, m_Color);
    }

    m_Sprite.SetRenderState();
    holdextern::RwIm2DRenderPrimitive_BUGFIX(
        (RwPrimitiveType)3, maVertices, 3 * count);
    holdextern::RwRenderStateSet((RwRenderState)1, nullptr);
}

// 0x352490. Walks the whole chain calling the empty Update
// (quirk: still dereferences every link, TERAMATI).
void CHoldEffect::UpdateAll() {
    for (CHoldEffect* e = m_pChainHead; e; e = e->m_pNext)
        e->Update();
}

// 0x3524A8. Explicit-render effects are skipped; their owner
// draws them (see ExplicitRender, INFERENSI).
void CHoldEffect::DrawAll() {
    for (CHoldEffect* e = m_pChainHead; e; e = e->m_pNext) {
        if (!e->m_bExplicitRender)
            e->Draw();
    }
}
