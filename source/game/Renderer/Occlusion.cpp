#include "Occlusion.h"

#include "../Core/Camera.h" // CCamera/TheCamera (m_pMat, m_transform,
                            // m_viewMatrix at +0xA10)
#include "../Core/Game.h"   // CGame::currArea
#include "../Maths/Maths.h" // operator*(CMatrix, CVector)

#include <cmath>
#include <cstring>

// Bodies from the arm64 disassembly at 0x6D2FF0..0x6D5970 of
// the locked target (SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Externals: COccluder::ProcessOneOccluder (0x6D37FC, separate
// class/batch, still unmapped), TheCamera (Core/Camera.cpp),
// CGame::currArea (Core/Game.cpp), operator*(CMatrix, CVector)
// (Maths/Maths.cpp, 0x53906C), memcpy. CDraw/RsGlobal have no
// canonical header yet (Sprite.cpp declares them locally too);
// the minimal declarations below collide with Sprite.cpp's when
// integrated — dedupe then.

class CDraw {
public:
    static float ms_fFOV; // 0x88E6BC
};

// RsGlobal (0xC9B320): int32 width/height at +0x8/+0xC, read
// as int bits and converted (TERAMATI).
struct OcclusionRsGlobal {
    uint8 pad[0x8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern OcclusionRsGlobal RsGlobal asm("RsGlobal");

COccluder COcclusion::aOccluders[1000];
int32 COcclusion::NumOccludersOnMap;
COccluder COcclusion::aInteriorOccluders[40];
int32 COcclusion::NumInteriorOccludersOnMap;
CActiveOccluder COcclusion::aActiveOccluders[28];
int32 COcclusion::NumActiveOccluders;
bool COcclusion::bRenderShadows;
int16 COcclusion::FarAwayList = -1;
int16 COcclusion::NearbyList = -1;
int16 COcclusion::ListWalkThroughFA = -1;
int16 COcclusion::PreviousListWalkThroughFA = -1;

namespace {

// ARM fcvtzs semantics (TERAMATI): truncate toward zero, NaN
// becomes 0, overflow saturates. A plain C++ cast would be UB
// for the out-of-range inputs the original accepts.
int32 Fcvtzs(float value) {
    if (!(value > -2147483648.0f))
        return value < 0.0f ? INT32_MIN : 0; // NaN/-0 land here
    if (value >= 2147483648.0f)
        return INT32_MAX;
    return static_cast<int32>(value);
}

// fcvtzs with #2 fixed-point bits: trunc(value * 4).
int32 Fcvtzs2(float value) { return Fcvtzs(value * 4.0f); }

int16 Store16(int32 value) {
    return static_cast<int16>(static_cast<uint16>(value));
}

CVector CameraPosition() {
    return TheCamera.m_pMat
               ? CVector(TheCamera.m_pMat->tx, TheCamera.m_pMat->ty,
                         TheCamera.m_pMat->tz)
               : TheCamera.m_transform.m_translate;
}

// Distance from the camera to the occluder centre, minus half
// the larger of length/width (TERAMATI, both list walks in
// ProcessBeforeRendering inline this exact computation,
// including the fma contraction and fmaxnm).
float OccluderDistance(const COccluder& occluder) {
    const CVector cam = CameraPosition();
    const float dx = cam.x - occluder.iCenterX * 0.25f;
    const float dy = cam.y - occluder.iCenterY * 0.25f;
    const float dz = cam.z - occluder.iCenterZ * 0.25f;
    const float dist =
        std::sqrt(std::fma(dx, dx, dy * dy) + dz * dz);
    const float maxDim = std::fmax(occluder.iLength * 0.25f,
                                   occluder.iWidth * 0.25f);
    return std::fma(maxDim, -0.5f, dist);
}

} // namespace

// 0x6D2FF0
void COcclusion::Init() {
    NumOccludersOnMap = 0;
    NumInteriorOccludersOnMap = 0;
    FarAwayList = -1;
    NearbyList = -1;
    ListWalkThroughFA = -1;
    PreviousListWalkThroughFA = -1;
    // Quirk: NumActiveOccluders and bRenderShadows untouched.
}

// 0x6D3040
void COcclusion::AddOne(float centreX, float centreY, float centreZ,
                        float width, float length, float height,
                        float rotZ, float rotY, float rotX,
                        uint32 flags, bool interior) {
    const int32 widthInt = Fcvtzs(std::fabs(width));
    const int32 lengthInt = Fcvtzs(std::fabs(length));
    const int32 heightInt = Fcvtzs(std::fabs(height));

    // Quirk (TERAMATI, literal): this is not a plain zero-dim
    // count. It proceeds only when no dimension truncates to 0,
    // or width does (alone or with exactly one of length/
    // height); a lone zero length or height, length+height
    // zero, and all three zero are rejected.
    int32 count = 1;
    const int32 lengthZero = lengthInt == 0 ? 1 : 0;
    if (lengthInt == 0)
        count = 2;
    if (widthInt == 0)
        count = lengthZero;
    if (heightInt == 0)
        count++;
    if (count > 1)
        return;

    // Normalise to [0, 360]; exactly 360 stays 360 and becomes
    // byte 256 -> 0 below. Quirk: NaN/infinite rotations loop
    // forever here, as in the original.
    while (rotZ < 0.0f)
        rotZ += 360.0f;
    while (rotZ > 360.0f)
        rotZ -= 360.0f;
    while (rotY < 0.0f)
        rotY += 360.0f;
    while (rotY > 360.0f)
        rotY -= 360.0f;
    while (rotX < 0.0f)
        rotX += 360.0f;
    while (rotX > 360.0f)
        rotX -= 360.0f;

    // degrees -> radians -> turns/256, truncated to a byte.
    constexpr float kDegToRad = 0.01745329238474369f;
    constexpr float kRadToByte = 40.7436637878418f;
    const uint8 rotZByte = static_cast<uint8>(
        Fcvtzs(rotZ * kDegToRad * kRadToByte));
    const uint8 rotYByte = static_cast<uint8>(
        Fcvtzs(rotY * kDegToRad * kRadToByte));
    const uint8 rotXByte = static_cast<uint8>(
        Fcvtzs(rotX * kDegToRad * kRadToByte));

    COccluder* slot;
    if (interior) {
        // No lower-bound check: a negative count writes before
        // the array (quirk, both branches).
        if (NumInteriorOccludersOnMap > 39)
            return;
        slot = &aInteriorOccluders[NumInteriorOccludersOnMap];
    } else {
        if (NumOccludersOnMap > 999)
            return;
        slot = &aOccluders[NumOccludersOnMap];
        // Push onto the far-away list head. Interior occluders
        // skip this entirely and keep whatever NextInList/
        // bDontStream the slot already had (quirk).
        slot->NextInList = FarAwayList;
        slot->bDontStream = flags != 0 ? 1 : 0;
        FarAwayList = Store16(NumOccludersOnMap);
    }

    slot->iCenterX = Store16(Fcvtzs2(centreX));
    slot->iCenterY = Store16(Fcvtzs2(centreY));
    slot->iCenterZ = Store16(Fcvtzs2(centreZ));
    // Dimensions lose their fraction first, then scale by 4.
    slot->iLength = Store16(Fcvtzs2(static_cast<float>(lengthInt)));
    slot->iWidth = Store16(Fcvtzs2(static_cast<float>(widthInt)));
    slot->iHeight = Store16(Fcvtzs2(static_cast<float>(heightInt)));
    slot->iRotZ = rotZByte;
    slot->iRotY = rotYByte;
    slot->iRotX = rotXByte;

    if (interior)
        NumInteriorOccludersOnMap++;
    else
        NumOccludersOnMap++;
}

// 0x6D3290
void COcclusion::ProcessBeforeRendering() {
    NumActiveOccluders = 0;

    if (CGame::currArea != AREA_MAIN_MAP) {
        // Interior: every interior occluder, in order, until
        // the 28 active slots fill (the loop keeps walking
        // past that, it just stops calling ProcessOneOccluder).
        for (int32 i = 0; i < NumInteriorOccludersOnMap; ++i) {
            if (NumActiveOccluders <= 27 &&
                aInteriorOccluders[i].ProcessOneOccluder(
                    &aActiveOccluders[NumActiveOccluders]))
                NumActiveOccluders++;
        }
    } else {
        // Walk at most 16 entries of the far-away list per
        // call, resuming where the last call stopped
        // (ListWalkThroughFA/PreviousListWalkThroughFA), moving
        // occluders closer than 250 to the nearby list.
        int16 current;
        if (ListWalkThroughFA == -1) {
            PreviousListWalkThroughFA = -1;
            ListWalkThroughFA = FarAwayList;
            current = FarAwayList;
        } else {
            // Quirk: resuming does not reset
            // PreviousListWalkThroughFA, however stale it is.
            current = ListWalkThroughFA;
        }
        for (int32 iter = -1; iter < 15; ++iter) {
            if (current == -1)
                break;
            COccluder& occluder = aOccluders[current];
            if (OccluderDistance(occluder) >= 250.0f) {
                PreviousListWalkThroughFA = current;
                ListWalkThroughFA =
                    static_cast<int16>(occluder.NextInList);
                current = ListWalkThroughFA;
            } else {
                const int16 next =
                    static_cast<int16>(occluder.NextInList);
                if (PreviousListWalkThroughFA != -1)
                    aOccluders[PreviousListWalkThroughFA]
                        .NextInList = next;
                else
                    FarAwayList = next;
                occluder.NextInList = NearbyList;
                NearbyList = current;
                ListWalkThroughFA = next;
                current = next;
            }
        }

        // Process the whole nearby list, moving occluders now
        // at/past 250 back to the far-away list. NaN distance
        // counts as nearby in both walks (comparisons above).
        if (NearbyList != -1) {
            int16 previous = -1;
            int16 nearby = NearbyList;
            for (;;) {
                if (NumActiveOccluders <= 27 &&
                    aOccluders[nearby].ProcessOneOccluder(
                        &aActiveOccluders[NumActiveOccluders]))
                    NumActiveOccluders++;
                const int16 next =
                    static_cast<int16>(aOccluders[nearby].NextInList);
                if (OccluderDistance(aOccluders[nearby]) < 250.0f) {
                    if (next == -1)
                        break;
                    previous = nearby;
                    nearby = next;
                } else {
                    if (previous != -1)
                        aOccluders[previous].NextInList = next;
                    else
                        NearbyList = next;
                    aOccluders[nearby].NextInList = FarAwayList;
                    FarAwayList = nearby;
                    if (next == -1)
                        break;
                    nearby = next;
                }
            }
        }
    }

    // Cull active occluders hidden behind a nearer one.
    int32 numActive = NumActiveOccluders;
    for (int32 i = 0; i < numActive; ++i) {
        for (int32 j = 0; j < numActive; ++j) {
            if (j == i)
                continue;
            if (aActiveOccluders[j].DistToCam >=
                aActiveOccluders[i].DistToCam)
                continue;
            if (!OccluderHidesBehind(&aActiveOccluders[i],
                                     &aActiveOccluders[j]))
                continue;
            // Remove i by shifting the tail down one slot
            // (element-wise memcpy in the original), then
            // re-examine the new occupant of slot i.
            numActive--;
            for (int32 k = i; k < numActive; ++k)
                std::memcpy(&aActiveOccluders[k],
                            &aActiveOccluders[k + 1],
                            sizeof(CActiveOccluder));
            NumActiveOccluders = numActive;
            i--;
            break;
        }
    }
}

// 0x6D4568
bool COcclusion::OccluderHidesBehind(CActiveOccluder* a,
                                     CActiveOccluder* b) {
    // Quirks (TERAMATI): a->LinesUsed is read signed, but the
    // zero case re-reads b->LinesUsed unsigned, so b == -1
    // does not count as empty there; a negative a->LinesUsed
    // returns true at once, and a non-positive b->LinesUsed
    // makes the inner test vacuous. NaN values never fail the
    // < 0 test.
    if (a->LinesUsed == 0)
        return static_cast<uint8>(b->LinesUsed) == 0;
    if (a->LinesUsed < 1)
        return true;
    for (int32 i = 0; i < a->LinesUsed; ++i) {
        const COcclusionLine& lineA = a->Lines[i];
        const float endX =
            std::fma(lineA.DeltaX, lineA.Length, lineA.BaseX);
        const float endY =
            std::fma(lineA.Length, lineA.DeltaY, lineA.BaseY);
        for (int32 j = 0; j < b->LinesUsed; ++j) {
            const COcclusionLine& lineB = b->Lines[j];
            const float baseSide = std::fma(
                -(lineA.BaseX - lineB.BaseX), lineB.DeltaY,
                lineB.DeltaX * (lineA.BaseY - lineB.BaseY));
            if (baseSide < 0.0f)
                return false;
            const float endSide = std::fma(
                -(endX - lineB.BaseX), lineB.DeltaY,
                lineB.DeltaX * (endY - lineB.BaseY));
            if (endSide < 0.0f)
                return false;
        }
    }
    return true;
}

// 0x6D5764
bool COcclusion::IsPositionOccluded(CVector pos, float radius) {
    if (NumActiveOccluders == 0)
        return false;
    const CVector camSpace = TheCamera.m_viewMatrix * pos;
    if (camSpace.z <= 1.0f)
        return false;
    if (NumActiveOccluders < 1)
        return false;

    const float invZ = 1.0f / camSpace.z;
    const float fovScale = 70.0f / CDraw::ms_fFOV;
    const float scaleX =
        invZ * static_cast<float>(RsGlobal.maximumWidth);
    const float scaleY =
        invZ * static_cast<float>(RsGlobal.maximumHeight);
    const float screenX = camSpace.x * scaleX;
    const float screenY = camSpace.y * scaleY;
    const float screenRadius =
        std::fmax(scaleX * fovScale, scaleY * fovScale) * radius;
    const CVector camPos = CameraPosition();
    const float depth = camSpace.z - radius;

    for (int32 index = 0; index < NumActiveOccluders; ++index) {
        const CActiveOccluder& occluder = aActiveOccluders[index];
        if (depth <= static_cast<float>(occluder.DistToCam))
            continue;
        bool occluded = true;
        for (int32 i = 0; i < occluder.LinesUsed; ++i) {
            const COcclusionLine& line = occluder.Lines[i];
            const float value = std::fma(
                -(screenX - line.BaseX), line.DeltaY,
                (screenY - line.BaseY) * line.DeltaX);
            if (value < screenRadius) {
                occluded = false;
                break;
            }
        }
        if (!occluded)
            continue;
        // FacesUsed <= 0 occludes on the line test alone.
        for (int32 i = 0; i < occluder.FacesUsed; ++i) {
            const CVector& normal = occluder.FaceNormals[i];
            const float side =
                std::fma(pos.z, normal.z,
                         std::fma(pos.x, normal.x,
                                  pos.y * normal.y)) -
                occluder.FaceOffset[i];
            if (std::fabs(side) < radius) {
                occluded = false;
                break;
            }
            const float camSide =
                std::fma(camPos.z, normal.z,
                         std::fma(camPos.x, normal.x,
                                  camPos.y * normal.y)) -
                occluder.FaceOffset[i];
            if (side * camSide >= 0.0f) {
                occluded = false;
                break;
            }
        }
        if (occluded)
            return true;
    }
    return false;
}
