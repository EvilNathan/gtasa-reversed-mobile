#include "WidgetRegionRhythmSelect.h"

#include <cmath>
#include <cstring>

// CWidgetRegionRhythmSelect, reversed from libGTASA.so arm64
// 0x382B08..0x383514 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original
// are kept and noted inline.

namespace rhythmext {
// tBeatInfo (DWARF IOPAudioRPC.h:78-97, size 0xAC): only the
// fields Update reads are named. The canonical
// Audio/AudioEngine.h tBeatInfoBeat is an opaque pad, so the
// engine is reached through asm-labelled externals instead of
// redefining CAudioEngine/tBeatInfo here.
struct BeatInfoBeat {
    int32 Time; // 0x00
    int32 Type; // 0x04
};
struct BeatInfo {
    BeatInfoBeat BeatWindow[20]; // 0x00
    int32 bBeatInfoPresent;      // 0xA0
    int32 BeatTypeThisFrame;     // 0xA4 (not read here)
    int32 BeatNumber;            // 0xA8
};
VALIDATE_SIZE(BeatInfo, 0xAC);
VALIDATE_OFFSET(BeatInfo, bBeatInfoPresent, 0xA0);
VALIDATE_OFFSET(BeatInfo, BeatNumber, 0xA8);

// CAudioEngine::GetBeatInfo() (reversed, AudioEngine.cpp).
BeatInfo* GetBeatInfo(void* engine)
    asm("_ZN12CAudioEngine11GetBeatInfoEv");
extern uint8 AudioEngine[] asm("AudioEngine"); // 0xBB65F8
// CTheScripts::pActiveScripts (reversed, TheScripts.cpp);
// CRunningScript::ScriptName is at +0x10 (DWARF script.h).
extern void* pActiveScripts
    asm("_ZN11CTheScripts14pActiveScriptsE"); // 0x9A2028
// Platform pointer input (not reversed yet).
int32 LIB_PointerGetButton(int32 pointer, int32 button)
    asm("_Z20LIB_PointerGetButtonii");
void LIB_PointerGetCoordinates(int32 pointer, int32* x,
                               int32* y, float* pressure)
    asm("_Z25LIB_PointerGetCoordinatesiPiS_Pf");
// CSprite2d methods not declared on the minimal CSprite2d in
// HUD/Widget.h (class itself already reversed).
void SpriteDraw(void* sprite, CRect const& rect,
                CRGBA const& colour)
    asm("_ZN9CSprite2d4DrawERK5CRectRK5CRGBA");
void SpriteDrawRotated(void* sprite, CRect& rect, float angle,
                       CRGBA const& colour)
    asm("_ZN9CSprite2d11DrawRotatedER5CRectfRK5CRGBA");
} // namespace rhythmext

// File statics (nm _ZL6bScore / _ZL9nBeatTime, TERAMATI);
// nBeatTime starts at -1 (.data, TERAMATI).
static bool bScore;
static int32 nBeatTime = -1;

namespace {

// Direction colours/textures (TERAMATI): 0 up/yellow,
// 1 down/blue, 2 left/green, 3 right/orange.
CRGBA DirColour(int32 dir) {
    switch (dir) {
    case 0:
        return CRGBA(255, 255, 0, 255);
    case 1:
        return CRGBA(0, 0, 255, 255);
    case 2:
        return CRGBA(0, 255, 0, 255);
    default:
        return CRGBA(255, 165, 0, 255);
    }
}
char* DirTexture(int32 dir) {
    switch (dir) {
    case 0:
        return const_cast<char*>("up");
    case 1:
        return const_cast<char*>("down");
    case 2:
        return const_cast<char*>("left");
    default:
        return const_cast<char*>("right");
    }
}
} // namespace

// 0x382B08. Base buttonFlags 0, widgetFlags 4 (unnamed in
// HUD/Widget.h), mapping HID_MAPPING_UNKNOWN (TERAMATI
// immediates). nPrevDir is left uninitialised and
// vCurrAnchor/vCurrPoint are untouched in the original
// (TERAMATI: no stores); the canonical CVector2D default
// member initialisers zero the two vectors here instead
// (divergence, only observable before the first touch).
CWidgetRegionRhythmSelect::CWidgetRegionRhythmSelect(
    char const* textureName, WidgetPosition const& pos)
    : CWidgetButton(textureName, pos, 0, 4,
                    HID_MAPPING_UNKNOWN),
      nCurrDir(-1),
      nSpritePrevAlpha(0),
      bRhythm(false),
      fRadians(3.1415927f),
      fCurRadians(3.1415927f),
      SpriteNextColor(255, 255, 255, 255),
      SpritePrevColor(255, 255, 255, 255) {
    m_Sprite.SetTexture(const_cast<char*>("cring"));
    mSpriteNext.SetTexture(const_cast<char*>("up"));
    mSpriteCurrent.SetTexture(const_cast<char*>("up"));
    mSpritePrev.SetTexture(const_cast<char*>("up"));
}

// 0x382C50.
void CWidgetRegionRhythmSelect::Update() {
    CWidgetButton::Update();
    // Function statics (nm, TERAMATI), shared across
    // instances (quirk).
    static int32 nLastBeatNumber;
    static bool bAnchorSet;

    rhythmext::BeatInfo* info =
        rhythmext::GetBeatInfo(rhythmext::AudioEngine);
    bool hasBeat;
    int32 beatTime, beatType, beatNumber;
    if (info->bBeatInfoPresent) {
        hasBeat = true;
        beatTime = info->BeatWindow[10].Time;
        beatType = info->BeatWindow[10].Type;
        nBeatTime = beatTime;
        beatNumber = info->BeatNumber;
    } else {
        // Stale nBeatTime, type/number forced to -1
        // (TERAMATI).
        hasBeat = false;
        beatTime = nBeatTime;
        beatType = -1;
        beatNumber = -1;
    }

    bRhythm = false;
    bool rhythm = false;
    if (beatTime <= 3499) {
        void* script = rhythmext::pActiveScripts;
        if (script) {
            char const* name =
                static_cast<char const*>(script) + 0x10;
            // A matching script enables rhythm even when
            // the beat check below would fail (TERAMATI).
            if (std::strcmp(name, "lowgame") == 0 ||
                std::strcmp(name, "bdisply") == 0)
                rhythm = true;
        }
    }
    if (!rhythm) {
        if (beatType == -1)
            return;
        if ((uint32)(beatTime - 1) > 3498)
            return;
    }
    bRhythm = true;

    if (hasBeat) {
        if (nLastBeatNumber != beatNumber) {
            bScore = false;
            nPrevDir = -1;
            nLastBeatNumber = beatNumber;
        }
        SpriteNextColor = CRGBA(255, 255, 255, 255);
        if (bScore && (uint32)nPrevDir <= 3) {
            CRGBA colour = DirColour(nPrevDir);
            SpriteNextColor = colour;
            SpritePrevColor = colour;
            nSpritePrevAlpha = 255;
        }

        // Beat type to direction (TERAMATI jump table):
        // 1/14 down, 2/9 left, 3/13 up, 4/10 right; other
        // types 5..8/11/12 (and out of 1..14) do nothing.
        int32 dir = -1;
        switch (beatType) {
        case 1:
        case 14:
            dir = 1;
            break;
        case 2:
        case 9:
            dir = 2;
            break;
        case 3:
        case 13:
            dir = 0;
            break;
        case 4:
        case 10:
            dir = 3;
            break;
        default:
            break;
        }
        if (dir >= 0) {
            mSpriteNext.SetTexture(DirTexture(dir));
            // Scoring re-reads the nBeatTime global, not
            // the local copy (TERAMATI; same value here,
            // so the 4998 bound is unreachable dead code:
            // reaching this point already required
            // beatTime <= 3499).
            if ((uint32)(nBeatTime - 1) <= 4998 &&
                nCurrDir == dir) {
                mSpritePrev.SetTexture(DirTexture(dir));
                nPrevDir = nCurrDir;
                CRGBA colour = DirColour(dir);
                SpriteNextColor = colour;
                SpritePrevColor = colour;
                nSpritePrevAlpha = 255;
                bScore = true;
            }
        }

        // Fade the previous-direction sprite by 10/frame,
        // or instantly once BeatWindow[9] is in the future
        // (TERAMATI). Skipped entirely when no beat info
        // is present but a script enabled rhythm (quirk).
        if (nSpritePrevAlpha) {
            if (info->BeatWindow[9].Time > 0)
                nSpritePrevAlpha = 0;
            else if (nSpritePrevAlpha > 9)
                nSpritePrevAlpha -= 10;
            else
                nSpritePrevAlpha = 0;
        }
        SpritePrevColor.a = (uint8)nSpritePrevAlpha;
    }

    if (rhythmext::LIB_PointerGetButton(0, 0) == 3) {
        int32 ix, iy;
        rhythmext::LIB_PointerGetCoordinates(0, &ix, &iy,
                                             nullptr);
        vCurrPoint = CVector2D((float)ix, (float)iy);
        if (!bAnchorSet) {
            vCurrAnchor = vCurrPoint;
            bAnchorSet = true;
        }
        float dx = vCurrPoint.x - vCurrAnchor.x;
        float dy = vCurrPoint.y - vCurrAnchor.y;
        if (std::fabs(dx) > 22.0f || std::fabs(dy) > 22.0f) {
            vCurrAnchor = vCurrPoint;
            fRadians = std::atan2(-dx, dy);
        }
    } else {
        bAnchorSet = false;
        nCurrDir = -1;
    }

    // Angle to direction (TERAMATI bounds, in this order):
    // left/right are narrow sectors, up is only near
    // +/-pi, and everything else falls through to down
    // (quirk: down is the broad default sector).
    float f = fRadians;
    int32 dir;
    if (f >= 1.3f && f <= 1.9f)
        dir = 2;
    else if (f <= -1.3f && f >= -1.9f)
        dir = 3;
    else if (f >= -0.3f && f <= 0.3f)
        dir = 1;
    else
        dir = ((double)f < 2.9 && f >= -3.0f) ? 1 : 0;
    nCurrDir = dir;
    if (rhythmext::LIB_PointerGetButton(0, 0) != 3)
        nCurrDir = -1;
}

// 0x38333C. Nothing is drawn unless bRhythm; the base draw
// runs with m_Color.a forced to 255 (quirk, TERAMATI).
void CWidgetRegionRhythmSelect::Draw() {
    if (!bRhythm)
        return;
    m_Color.a = 255;
    CWidgetButton::Draw();

    float height =
        std::fabs(m_RectScreen.top - m_RectScreen.bottom);
    float width =
        std::fabs(m_RectScreen.right - m_RectScreen.left);
    float inset = height * 0.08f;
    float left = m_RectScreen.left + inset;
    float bottom = m_RectScreen.bottom + inset;
    // Right extent scales with height, top with width
    // (TERAMATI fmadd operands; only equal when square).
    CRect rect(left, width * 0.85f + bottom,
               height * 0.85f + left, bottom);
    rhythmext::SpriteDraw(&mSpriteNext, rect, SpriteNextColor);
    if (SpritePrevColor.a)
        rhythmext::SpriteDraw(&mSpritePrev, rect,
                              SpritePrevColor);
    if (rhythmext::LIB_PointerGetButton(0, 0) == 3) {
        CRGBA colour(255, 255, 255, 128);
        rhythmext::SpriteDrawRotated(&mSpriteCurrent, rect,
                                     fRadians, colour);
    }
}
