// CAudioZones — see AudioZones.h. Reversed from the arm64
// disassembly of the locked build (0x49BBDC..0x49C06C); NOT
// verified on device. Quirks of the original are preserved and
// marked "quirk".
#include "AudioZones.h"

#include <cmath>
#include <cstring>
#include <strings.h>

#include "../Core/Timer.h" // CTimer::m_FrameCounter

CAudioSphere CAudioZones::m_aSpheres[3];   // 0xBB9550
CAudioBox CAudioZones::m_aBoxes[158];      // 0xBB95A4
int32 CAudioZones::m_NumSpheres;           // 0xBBA474
int32 CAudioZones::m_NumBoxes;             // 0xBBA478
int32 CAudioZones::m_NumActiveSpheres;     // 0xBBA47C
int32 CAudioZones::m_NumActiveBoxes;       // 0xBBA480
int32 CAudioZones::m_aActiveSpheres[10];   // 0xBBA484
int32 CAudioZones::m_aActiveBoxes[10];     // 0xBBA4AC
bool CAudioZones::m_bRenderAudioZones;     // 0xBBA4D4

// 0xBBA4D8. Position of the last Update recompute (TERAMATI).
CVector LastUpdateCoors;

namespace {

float Distance(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

} // namespace

// 0x49BBDC
void CAudioZones::Init() {
    m_NumSpheres = 0;
    m_NumBoxes = 0;
    m_NumActiveSpheres = 0;
    m_NumActiveBoxes = 0;
    // quirk: LastUpdateCoors / m_bRenderAudioZones not reset.
}

// 0x49BC10
void CAudioZones::Update(bool forceUpdate, CVector coors) {
    if (!forceUpdate &&
        (CTimer::m_FrameCounter & 0xF) != 6) {
        // quirk: the original branches on fcmp/b.lt, so a NaN
        // distance also takes the early-out; !(d >= 20) spells
        // exactly that (TERAMATI).
        if (!(Distance(coors, LastUpdateCoors) >= 20.0f)) {
            return;
        }
    }

    LastUpdateCoors = coors;
    m_NumActiveSpheres = 0;
    m_NumActiveBoxes = 0;

    for (int32 i = 0; i < m_NumSpheres; ++i) {
        CAudioSphere& sphere = m_aSpheres[i];
        // Check order TERAMATI: active, then the 10-entry cap,
        // then distance. quirk: fcmp/b.ge lets a NaN distance
        // through as "inside" (!(d >= range)).
        if (sphere.m_bActive && m_NumActiveSpheres <= 9 &&
            !(Distance(coors, sphere.m_Coors) >= sphere.m_Range)) {
            m_aActiveSpheres[m_NumActiveSpheres++] = i;
        }
    }

    for (int32 i = 0; i < m_NumBoxes; ++i) {
        CAudioBox& box = m_aBoxes[i];
        // Comparison shapes TERAMATI from fcmp branch polarity:
        // min sides skip on <= (NaN skips), max sides skip on
        // >= (NaN passes). The 10-entry cap is checked between
        // the min-Z and max-Z tests (quirk placement, TERAMATI;
        // only observable through that NaN asymmetry).
        if (box.m_bActive && coors.x > box.GetMinX() &&
            !(coors.x >= box.GetMaxX()) &&
            coors.y > box.GetMinY() &&
            !(coors.y >= box.GetMaxY()) &&
            coors.z > box.GetMinZ() && m_NumActiveBoxes <= 9 &&
            !(coors.z >= box.GetMaxZ())) {
            m_aActiveBoxes[m_NumActiveBoxes++] = i;
        }
    }
}

// 0x49BE08
void CAudioZones::RegisterAudioSphere(char* name, int32 sound,
                                      bool active, float x, float y,
                                      float z, float range) {
    // quirk: no bounds check against m_aSpheres[3], and strcpy
    // into the 8-byte m_Name (TERAMATI).
    CAudioSphere& sphere = m_aSpheres[m_NumSpheres];
    std::strcpy(sphere.m_Name, name);
    sphere.m_Sound = static_cast<int16>(sound);
    sphere.m_bActive = active;
    sphere.m_Coors = CVector(x, y, z);
    sphere.m_Range = range;
    ++m_NumSpheres;
}

// 0x49BEAC
void CAudioZones::RegisterAudioBox(char* name, int32 sound,
                                   bool active, float minX,
                                   float minY, float minZ,
                                   float maxX, float maxY,
                                   float maxZ) {
    // quirk: no bounds check against m_aBoxes[158], and strcpy
    // into the 8-byte m_Name (TERAMATI). Coordinates are stored
    // as trunc(value * 8) (fcvtzs #3, TERAMATI); the original
    // saturates on overflow where the C++ conversion is UB
    // (BELUM TERBUKTI whether any data reaches that).
    CAudioBox& box = m_aBoxes[m_NumBoxes];
    std::strcpy(box.m_Name, name);
    box.m_Sound = static_cast<int16>(sound);
    box.m_bActive = active;
    box.m_iMinX = static_cast<int16>(static_cast<int32>(minX * 8.0f));
    box.m_iMinY = static_cast<int16>(static_cast<int32>(minY * 8.0f));
    box.m_iMinZ = static_cast<int16>(static_cast<int32>(minZ * 8.0f));
    box.m_iMaxX = static_cast<int16>(static_cast<int32>(maxX * 8.0f));
    box.m_iMaxY = static_cast<int16>(static_cast<int32>(maxY * 8.0f));
    box.m_iMaxZ = static_cast<int16>(static_cast<int32>(maxZ * 8.0f));
    ++m_NumBoxes;
}

// 0x49BF88
void CAudioZones::SwitchAudioZone(char* name, bool active) {
    // quirk: strcasecmp (case-insensitive) and no early exit —
    // every matching sphere and box is switched (TERAMATI).
    for (int32 i = 0; i < m_NumSpheres; ++i) {
        if (strcasecmp(name, m_aSpheres[i].m_Name) == 0) {
            m_aSpheres[i].m_bActive = active;
        }
    }
    for (int32 i = 0; i < m_NumBoxes; ++i) {
        if (strcasecmp(name, m_aBoxes[i].m_Name) == 0) {
            m_aBoxes[i].m_bActive = active;
        }
    }
}
