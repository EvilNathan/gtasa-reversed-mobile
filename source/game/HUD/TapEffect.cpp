#include "TapEffect.h"

// CTapEffect, reversed from libGTASA.so arm64
// 0x36AE4C..0x36B1E4 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original are
// kept and noted inline. Labels: TERAMATI = read from the
// disassembly/DWARF, INFERENSI = inferred, BELUM TERBUKTI =
// not proven.

namespace tapext {
// CSprite2d::Draw(CRect const&, CRGBA const&) 0x6ED6E0; not
// declared on the minimal CSprite2d in HUD/Widget.h (same
// pattern as WidgetRegion.cpp).
void SpriteDraw(void* sprite, CRect const& rect, CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");

// RsGlobal: only the screen size fields are claimed (TERAMATI:
// int32 width at +0x08, height at +0x0C).
struct RsGlobalType {
    uint8 pad00[8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern RsGlobalType RsGlobal asm("RsGlobal");
} // namespace tapext

CTapEffect* CTapEffect::m_pChainHead;
CTapEffect* CTapEffect::m_pChainTail;

// 0x36AE4C. Appends itself at the chain tail, converts vecScreen
// from device pixels to 640x448 reference space (divide by the
// screen size first, then multiply, TERAMATI operation order),
// starts at scale 0 / rate 200 (one 64-bit store 0x43480000_
// 00000000 at +0x20), and only then loads the texture. A null
// pszSprite leaves the sprite textureless (TERAMATI).
CTapEffect::CTapEffect(char const* pszSprite, CVector2D vecScreen)
    : m_fScale(0.0f), m_fRate(200.0f) {
    // m_Sprite and m_RectScreen are default-constructed first
    // (member order); the CRect defaults are the original
    // CRect::Init values (left/bottom +1e6, top/right -1e6,
    // TERAMATI .rodata 0x739080).
    m_pPrev = m_pChainTail;
    m_pNext = nullptr;
    if (m_pChainTail)
        m_pChainTail->m_pNext = this;
    else
        m_pChainHead = this;
    m_pChainTail = this;

    m_vecScreen.x = vecScreen.x / (float)tapext::RsGlobal.maximumWidth *
                    640.0f;
    m_vecScreen.y = vecScreen.y / (float)tapext::RsGlobal.maximumHeight *
                    448.0f;

    if (pszSprite)
        CWidget::SetTextureStatic(m_Sprite,
                                  const_cast<char*>(pszSprite));
}

// 0x36AF28. Unlinks from the chain (head/tail fixed up when the
// neighbour on that side is null), then ~CSprite2d runs as the
// member destructor (tail call in the original, TERAMATI).
CTapEffect::~CTapEffect() {
    if (m_pPrev)
        m_pPrev->m_pNext = m_pNext;
    else
        m_pChainHead = m_pNext;
    if (m_pNext)
        m_pNext->m_pPrev = m_pPrev;
    else
        m_pChainTail = m_pPrev;
}

// 0x36AF60. Advances scale/rate in double precision with the
// frame elapsed time (fmadd, TERAMATI): scale += elapsed * rate,
// rate += elapsed * -250, floored at 25 (fmaxnm). The screen
// rect is centred on m_vecScreen scaled back to device pixels;
// quirk (TERAMATI): the half-extent uses the X scale factor
// (width/640) for both axes, so the rect is square in device
// pixels even when the aspect differs from 640x448. Once scale
// passes 60 the object deletes itself (the original also has a
// dead `this != nullptr` check before the comparison, TERAMATI;
// it has no observable effect and is not reproduced). The
// unlink + ~CSprite2d + operator delete are inlined in the
// original rather than a call to ~CTapEffect (TERAMATI).
void CTapEffect::Update() {
    double elapsed = CWidget::m_fElapsedTime;
    m_fScale = (float)(elapsed * (double)m_fRate + (double)m_fScale);
    float rate = (float)(elapsed * -250.0 + (double)m_fRate);
    m_fRate = rate > 25.0f ? rate : 25.0f;

    float scaleX = (float)tapext::RsGlobal.maximumWidth / 640.0f;
    float scaleY = (float)tapext::RsGlobal.maximumHeight / 448.0f;
    float extent = scaleX * m_fScale;
    float centreX = m_vecScreen.x * scaleX;
    float centreY = m_vecScreen.y * scaleY;
    m_RectScreen.left = centreX - extent;
    m_RectScreen.top = centreY + extent;
    m_RectScreen.right = centreX + extent;
    m_RectScreen.bottom = centreY - extent;

    if (m_fScale > 60.0f)
        delete this;
}

// 0x36B06C. Nothing without a texture (TERAMATI). Alpha is 128
// up to scale 30, then fades linearly to 0 at scale 60:
// 128 + (scale - 30) / -30 * 128, truncated to int and passed
// through CRGBA's uint8 parameter. Quirk (TERAMATI): there is
// no alpha gate and no clamp, so a scale past 60 (possible if
// Draw runs before the Update that deletes the effect) wraps
// the alpha byte instead of disappearing.
void CTapEffect::Draw() {
    if (!m_Sprite.m_pTexture)
        return;
    int32 alpha = 128;
    if (m_fScale > 30.0f)
        alpha = (int32)(128.0f + (m_fScale - 30.0f) / -30.0f * 128.0f);
    tapext::SpriteDraw(&m_Sprite, m_RectScreen,
                       CRGBA(255, 255, 255, (uint8)alpha));
}

// 0x36B0F4. The next pointer is saved before Update() because
// Update() may delete the current effect (TERAMATI).
void CTapEffect::UpdateAll() {
    for (CTapEffect* p = m_pChainHead; p;) {
        CTapEffect* next = p->m_pNext;
        p->Update();
        p = next;
    }
}

// 0x36B12C. Draw() is inlined in the original and the next
// pointer is fetched after drawing (TERAMATI); calling Draw()
// here is observably the same (INFERENSI: Draw never mutates
// the chain).
void CTapEffect::DrawAll() {
    for (CTapEffect* p = m_pChainHead; p; p = p->m_pNext)
        p->Draw();
}
