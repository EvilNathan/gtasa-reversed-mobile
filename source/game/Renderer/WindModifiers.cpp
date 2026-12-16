// CWindModifiers — reimplemented from the arm64 disassembly
// of the locked target (0x6F2FB8..0x6F31C0). Reversed, NOT
// verified. All offsets/constants TERAMATI unless marked
// otherwise.

#include "WindModifiers.h"

#include "../Core/Camera.h" // TheCamera (CPlaceable base fields)

#include <cmath>
#include <cstdlib>

// ---- statics (addresses in WindModifiers.h) -----------------------
int32 CWindModifiers::Number;
CWindModifier CWindModifiers::Array[16];

// 0x6F2FB8
void CWindModifiers::RegisterOne(CVector coors, int32 type,
                                 float multiplier) {
    if (Number > 15)
        return;
    // Camera position: m_pMat->t when allocated, else
    // m_transform.m_translate (inlined, TERAMATI).
    const CVector camPos =
        TheCamera.m_pMat
            ? CVector{TheCamera.m_pMat->tx, TheCamera.m_pMat->ty,
                      TheCamera.m_pMat->tz}
            : TheCamera.m_transform.m_translate;
    const float dx = coors.x - camPos.x;
    const float dy = coors.y - camPos.y;
    const float dz = coors.z - camPos.z;
    const float dist = std::sqrt(dz * dz + (dx * dx + dy * dy));
    if (dist >= 200.0f)
        return;
    // Number is incremented before the stores (TERAMATI);
    // no lower-bound check, so a negative Number writes
    // before Array exactly as the original does.
    CWindModifier& entry = Array[Number];
    Number++;
    entry.Coors = coors;
    entry.Type = type;
    entry.Multiplier = multiplier;
}

// 0x6F304C
bool CWindModifiers::FindWindModifier(CVector coors, float* pX,
                                      float* pY) {
    if (Number < 1)
        return false;
    const int32 number = Number; // read once (TERAMATI)
    float outX = 0.0f;
    float outY = 0.0f;
    bool found = false;
    for (int32 i = 0; i < number; i++) {
        const CWindModifier& entry = Array[i];
        if (entry.Type != CWindModifier::HELI)
            continue;
        const float heightDiff =
            std::fabs((coors.z + 15.0f) - entry.Coors.z);
        if (heightDiff >= 40.0f)
            continue;
        const float dx = coors.x - entry.Coors.x;
        const float dy = coors.y - entry.Coors.y;
        const float dz = coors.z - entry.Coors.z;
        const float dist = std::sqrt(dz * dz + (dx * dx + dy * dy));
        if (dist >= 50.0f)
            continue;
        // 1 - heightDiff/40, written as the original's
        // division by -40.0f then + 1.0f.
        float factor = heightDiff / -40.0f + 1.0f;
        float radial = 1.0f;
        if (dist >= 20.0f)
            radial = (dist - 20.0f) / -30.0f + 1.0f;
        factor *= 0.2f;
        found = true;
        radial *= entry.Multiplier;
        factor *= radial;
        // Overwritten per match: last one wins, no summing.
        // dist == 0 yields NaN here, as in the original.
        outX = dx * factor / dist;
        outY = dy * factor / dist;
    }
    if (!found)
        return false;
    const float scale =
        1.0f + static_cast<float>((std::rand() & 0x1F) - 16) * 0.0005f;
    *pX += outX * scale;
    *pY += outY * scale;
    return true;
}
