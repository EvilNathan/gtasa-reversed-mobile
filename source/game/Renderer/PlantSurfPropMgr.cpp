// CPlantSurfPropMgr — reimplemented from the arm64 disassembly
// of the locked target (0x390F1C..0x391094, 0x6C0874..0x6C08A4).
// Reversed, NOT verified. All offsets/constants TERAMATI unless
// marked otherwise.

#include "PlantSurfPropMgr.h"

#include <cstring>

// ---- statics (addresses in PlantSurfPropMgr.h) ---------------------
CPlantSurfProp* CPlantSurfPropMgr::m_SurfPropPtrTab[178];
CPlantSurfProp CPlantSurfPropMgr::m_SurfPropTab[57];
uint32 CPlantSurfPropMgr::m_countSurfPropsAllocated;

// ---- externals (asm-label = original mangled name) -----------------
// CRGBA::CRGBA(uint8,uint8,uint8,uint8) 0x6C5998, still unmapped
// (separate ledger class). The original builds a CRGBA temp and
// copies its 4 bytes into the RwRGBA field; no CRGBA definition
// is duplicated here (Renderer/PlantMgr.h carries a local copy
// without this ctor).
void ext_rgbaConstruct(void* self, uint8 r, uint8 g, uint8 b, uint8 a)
    asm("_ZN5CRGBAC1Ehhhh");

CPlantSurfPropMgr::CPlantSurfPropMgr() {}
CPlantSurfPropMgr::~CPlantSurfPropMgr() {}

void CPlantSurfPropMgr::Shutdown() {}

bool8 CPlantSurfPropMgr::Initialise() {
    m_countSurfPropsAllocated = 0;
    std::memset(m_SurfPropPtrTab, 0, sizeof(m_SurfPropPtrTab));
    for (CPlantSurfProp& prop : m_SurfPropTab) {
        prop.m_nPlantSlotID = 0;
        for (CPlantSurfPropPlantData& data : prop.m_PlantData) {
            data.m_nModelID = 0xFFFF;
            data.m_nTextureID = 0;
            RwRGBA color;
            ext_rgbaConstruct(&color, 0xFF, 0xFF, 0xFF, 0xFF);
            data.m_rgbaColor = color;
            // One strh 0x00FF in the original: intensity 0xFF,
            // intensityVar 0; the padding after them is untouched.
            data.m_nIntensity = 0xFF;
            data.m_nIntensityVar = 0;
            data.m_fScaleXY = 1.0f;
            data.m_fScaleZ = 1.0f;
            data.m_fScaleVarXY = 0.0f;
            data.m_fScaleVarZ = 0.0f;
            data.m_fDensity = 0.0f;
            data.m_fWindBendScale = 0.0f;
            data.m_fWindBendVar = 0.0f;
        }
    }
    return 1;
}

CPlantSurfProp* CPlantSurfPropMgr::AllocSurfProperties(uint16 surfaceId,
                                                       bool8 flag) {
    if (flag != 0) {
        // Quirk: a nonzero flag only resets the count.
        m_countSurfPropsAllocated = 0;
        return nullptr;
    }
    if (m_countSurfPropsAllocated > 56)
        return nullptr;
    CPlantSurfProp* prop = &m_SurfPropTab[m_countSurfPropsAllocated];
    m_countSurfPropsAllocated++;
    // No bounds check on surfaceId in the original.
    m_SurfPropPtrTab[surfaceId] = prop;
    return prop;
}

bool8 CPlantSurfPropMgr::LoadPlantsDat(const char*) {
    return 1;
}

CPlantSurfProp* CPlantSurfPropMgr::GetSurfProperties(uint16 surfaceId) {
    if (surfaceId > 177)
        return nullptr;
    return m_SurfPropPtrTab[surfaceId];
}
