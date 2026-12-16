// CBrightLights bodies, reversed from the arm64 disassembly
// of the locked target (see BrightLights.h). Status:
// reversed, NOT yet verified on device. TERAMATI unless
// marked otherwise.
//
// External reach: TheCamera is read by raw offset (matrix
// pointer +0x18 -> translation +0x30, else simple-transform
// position +0x08, LODDistMultiplier +0xF4; offsets from
// Core/Camera.h canonical, same pattern as Renderer/
// Coronas.cpp) instead of including Core/Camera.h and its
// Entity chain. TempVertexBuffer vertices are 0x24 bytes
// (pos +0x00, normal +0x0C never written here, colour
// +0x18, u/v +0x1C/+0x20 never written here; same layout
// as Core/Rope.cpp).

#include "BrightLights.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>

enum RwRenderState : int32;
enum RwPrimitiveType : int32;
int32 RwRenderStateSet(RwRenderState state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");

struct RxObjSpace3DVertex {
    CVector pos;    // 0x00
    CVector normal; // 0x0C, never written here
    uint32 colour;  // 0x18
    float u, v;     // 0x1C, 0x20, never written here
};
VALIDATE_SIZE(RxObjSpace3DVertex, 0x24);
VALIDATE_OFFSET(RxObjSpace3DVertex, colour, 0x18);

extern RxObjSpace3DVertex TempVertexBuffer[] // 0xCFE6F8
    asm("TempVertexBuffer");
extern uint16 TempBufferRenderIndexList[] // 0xD1E6F8
    asm("TempBufferRenderIndexList");
extern int32 TempBufferIndicesStored // 0xD206F8
    asm("TempBufferIndicesStored");
extern int32 TempBufferVerticesStored // 0xD206FC
    asm("TempBufferVerticesStored");
extern uint8 TheCamera[] asm("TheCamera"); // 0xBBA8D0

RxObjSpace3DVertex* RwIm3DTransform(RxObjSpace3DVertex* vertices,
                                    uint32 count, void* matrix,
                                    uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
int32 RwIm3DRenderIndexedPrimitive(RwPrimitiveType type,
                                   uint16* indices, int32 count)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
int32 RwIm3DEnd() asm("_Z9RwIm3DEndv");
void LittleTest() asm("_Z10LittleTestv");

namespace {

template <typename T>
T& Field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 offset);
}

// fcvtzs saturation (TERAMATI instruction choice).
int32 TruncSat(float v) {
    if (v >= 2147483648.0f)
        return INT32_MAX;
    if (v <= -2147483649.0f)
        return INT32_MIN;
    return static_cast<int32>(v); // NaN: UB here, 0 on arm64
}

uint32 PackColour(int32 r, int32 g, int32 b, int32 a) {
    return (static_cast<uint32>(r) & 0xFF) |
           ((static_cast<uint32>(g) & 0xFF) << 8) |
           ((static_cast<uint32>(b) & 0xFF) << 16) |
           ((static_cast<uint32>(a) & 0xFF) << 24);
}

// Shared flush body (Render loop head / tail and
// RenderOutGeometryBuffer, TERAMATI identical): counters
// are zeroed even when the transform fails.
void FlushGeometryBuffer() {
    LittleTest();
    if (RwIm3DTransform(TempVertexBuffer,
                        static_cast<uint32>(
                            TempBufferVerticesStored),
                        nullptr, 1)) {
        RwIm3DRenderIndexedPrimitive(
            static_cast<RwPrimitiveType>(3),
            TempBufferRenderIndexList, TempBufferIndicesStored);
        RwIm3DEnd();
    }
    TempBufferVerticesStored = 0;
    TempBufferIndicesStored = 0;
}

void SetState(int32 state, uintptr_t value) {
    RwRenderStateSet(static_cast<RwRenderState>(state),
                     reinterpret_cast<void*>(value));
}

} // namespace

// File globals of the original TU (specialfx.cpp:1821-1824,
// DWARF float[6]/float[6]/UInt16[12]); values TERAMATI from
// .data. TrafficLightsSide multiplies Up, TrafficLightsUp
// multiplies Side (TERAMATI operand order in Render).
float TrafficLightsSide[6] = {-0.09f, 0.09f, 0.162f,
                              0.09f,  -0.09f, -0.162f}; // 0x88ED00
float TrafficLightsUp[6] = {0.162f, 0.162f, 0.0f,
                            -0.162f, -0.162f, 0.0f};    // 0x88ED18
uint16 TrafficLightIndices[12] = {0, 1, 5, 1, 2, 3,
                                  1, 3, 4, 1, 4, 5};    // 0x88ED30

CBrightLight CBrightLights::aBrightLights[MAX_NUM_BRIGHTLIGHTS];
int32 CBrightLights::NumBrightLights;

// 0x6E41BC.
void CBrightLights::Init() {
    NumBrightLights = 0;
}

// 0x6E702C. Camera position: matrix translation when a
// matrix exists, else the simple transform (TERAMATI).
// DistToCam is stored before the range reject (quirk), and
// a NaN distance passes it (b.gt not taken).
void CBrightLights::RegisterOne(CVector coors, CVector up,
                                CVector side, CVector front,
                                uint8 type, uint8 red,
                                uint8 green, uint8 blue) {
    if (type == 0)
        return;
    if (NumBrightLights > MAX_NUM_BRIGHTLIGHTS - 1)
        return;

    const void* matrix = Field<const void*>(TheCamera, 0x18);
    const CVector& camPos =
        matrix ? Field<const CVector>(const_cast<void*>(matrix),
                                      0x30)
               : Field<const CVector>(TheCamera, 0x08);
    const float dx = coors.x - camPos.x;
    const float dy = coors.y - camPos.y;
    const float dz = coors.z - camPos.z;
    const float dist =
        std::sqrt(std::fma(dz, dz,
                           std::fma(dx, dx, dy * dy))) /
        Field<float>(TheCamera, 0xF4); // LODDistMultiplier

    CBrightLight& light = aBrightLights[NumBrightLights];
    light.DistToCam = dist;
    if (dist > 60.0f)
        return;

    light.Coors = coors;
    light.Up = up;
    light.Side = side;
    light.Front = front;
    light.Type = type;
    light.Red = red;
    light.Green = green;
    light.Blue = blue;
    NumBrightLights++;
}

// 0x6E6FBC. Gated on the index counter, not
// NumBrightLights, and leaves NumBrightLights alone
// (TERAMATI quirks).
void CBrightLights::RenderOutGeometryBuffer() {
    if (TempBufferIndicesStored == 0)
        return;
    FlushGeometryBuffer();
}

// 0x6E6940. CBrightLight::Render is inlined per light.
// Render-state numbers/values TERAMATI (names per
// Renderer/PostEffects.h: 12 vertexAlpha, 8 zWrite,
// 10 blendSrc, 11 blendDst, 1 texture, 20 cullMode).
void CBrightLights::Render() {
    if (NumBrightLights == 0)
        return;

    SetState(12, 1);
    SetState(8, 1);
    SetState(10, 5);
    SetState(11, 6);
    SetState(1, 0);
    SetState(20, 1);

    // Counters are zeroed before the < 1 check, so a
    // negative NumBrightLights still clears them and then
    // falls into the tail state/zeroing (TERAMATI).
    TempBufferIndicesStored = 0;
    TempBufferVerticesStored = 0;
    if (NumBrightLights >= 1) {
        // Flicker colour; persists across lights whose Type
        // does not set it. Initial value is black: the
        // original seeds the three stack slots from the low
        // byte of a page address (0x710000, TERAMATI).
        int32 colourR = 0, colourG = 0, colourB = 0;
        // Index count as of the end of the previous light
        // (the original's w8); drives both flush checks.
        int32 pendingIndices = 0;

        for (int64 i = 0; i < NumBrightLights; i++) {
            if (pendingIndices != 0 &&
                !(pendingIndices < 0xFD9 &&
                  TempBufferVerticesStored < 0x7D9))
                FlushGeometryBuffer();

            const CBrightLight& light = aBrightLights[i];
            const int32 random = std::rand(); // every light
            if (light.Type <= CBrightLight::TRAFFICLIGHT_RED_SMALL) {
                const int32 intensity = TruncSat(
                    static_cast<float>(random & 0xFF) * 0.2f);
                // 1<<Type masks: green 1/13, orange 2/14,
                // red 3/15 (TERAMATI bit tests).
                const uint32 bit = 1u << light.Type;
                if (bit & 0x2002) {
                    colourG = 255;
                    colourR = intensity;
                    colourB = intensity;
                } else if (bit & 0x4004) {
                    colourB = intensity;
                    colourR = 255;
                    colourG = 128;
                } else if (bit & 0x8008) {
                    colourR = 255;
                    colourB = intensity;
                    colourG = intensity;
                }
            }

            // NaN DistToCam takes the 255 branch (b.ge).
            int32 alpha = 255;
            if (light.DistToCam >= 45.0f)
                alpha = TruncSat(std::fma(
                    (light.DistToCam - 45.0f) * -0.06666667f,
                    255.0f, 255.0f));

            if (light.Type >= CBrightLight::TRAFFICLIGHT_GREEN &&
                light.Type <= CBrightLight::CAR_WHITE_LONG) {
                // 6-vertex fan, alpha halved as unsigned.
                const int32 halfAlpha = TruncSat(
                    static_cast<float>(
                        static_cast<uint32>(alpha)) *
                    0.5f);
                const uint32 colour = PackColour(
                    colourR, colourG, colourB, halfAlpha);
                const int32 baseVertex = TempBufferVerticesStored;
                for (int32 j = 0; j < 6; j++) {
                    RxObjSpace3DVertex& v =
                        TempVertexBuffer[baseVertex + j];
                    v.pos.x = std::fma(
                        TrafficLightsUp[j], light.Side.x,
                        std::fma(TrafficLightsSide[j],
                                 light.Up.x, light.Coors.x));
                    v.pos.y = std::fma(
                        TrafficLightsUp[j], light.Side.y,
                        std::fma(TrafficLightsSide[j],
                                 light.Up.y, light.Coors.y));
                    v.pos.z = std::fma(
                        TrafficLightsUp[j], light.Side.z,
                        std::fma(TrafficLightsSide[j],
                                 light.Up.z, light.Coors.z));
                    v.colour = colour;
                }
                const int32 baseIndex = TempBufferIndicesStored;
                for (int32 j = 0; j < 12; j++)
                    TempBufferRenderIndexList[baseIndex + j] =
                        static_cast<uint16>(baseVertex +
                                            TrafficLightIndices[j]);
                TempBufferVerticesStored = baseVertex + 6;
                TempBufferIndicesStored = baseIndex + 12;
            } else if (light.Type >=
                           CBrightLight::
                               TRAFFICLIGHT_GREEN_SMALL &&
                       light.Type <=
                           CBrightLight::TRAFFICLIGHT_RED_SMALL) {
                // 8-vertex circle fan, radius 0.1 in the
                // Up/Side plane (TERAMATI constants). The
                // original calls sinf then cosf; a compiler
                // may merge them into sincosf — ulp-level
                // equivalence is BELUM TERBUKTI.
                const uint32 colour = PackColour(
                    colourR, colourG, colourB, alpha);
                const int32 baseVertex = TempBufferVerticesStored;
                for (int32 k = 0; k < 8; k++) {
                    const float angle =
                        static_cast<float>(k) * 0.78539819f;
                    const float sin01 =
                        std::sin(angle) * 0.1f; // sin first
                    const float cos01 = std::cos(angle) * 0.1f;
                    RxObjSpace3DVertex& v =
                        TempVertexBuffer[baseVertex + k];
                    v.pos.x = std::fma(
                        sin01, light.Side.x,
                        std::fma(cos01, light.Up.x,
                                 light.Coors.x));
                    v.pos.y = std::fma(
                        sin01, light.Side.y,
                        std::fma(cos01, light.Up.y,
                                 light.Coors.y));
                    v.pos.z = std::fma(
                        sin01, light.Side.z,
                        std::fma(cos01, light.Up.z,
                                 light.Coors.z));
                    v.colour = colour;
                }
                const int32 baseIndex = TempBufferIndicesStored;
                for (int32 j = 0; j < 6; j++) {
                    TempBufferRenderIndexList[baseIndex + j * 3] =
                        static_cast<uint16>(baseVertex);
                    TempBufferRenderIndexList[baseIndex + j * 3 + 1] =
                        static_cast<uint16>(baseVertex + j + 1);
                    TempBufferRenderIndexList[baseIndex + j * 3 + 2] =
                        static_cast<uint16>(baseVertex + j + 2);
                }
                TempBufferVerticesStored = baseVertex + 8;
                TempBufferIndicesStored = baseIndex + 18;
            }
            // Other Types emit nothing (TERAMATI).
            pendingIndices = TempBufferIndicesStored;
        }

        if (pendingIndices != 0)
            FlushGeometryBuffer();
    }

    SetState(12, 0);
    NumBrightLights = 0;
}
