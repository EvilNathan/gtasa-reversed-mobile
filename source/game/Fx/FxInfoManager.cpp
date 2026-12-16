#include "FxInfoManager.h"

#include <cstdio>
#include <cstring>
#include <new>

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoManager_c — see FxInfoManager.h. Reimplemented from the
// arm64 disassembly at 0x439BA8..0x43A804 (fxInfo.cpp) and
// 0x55A3C8..0x55AD7C (fxLoad.cpp) of the locked target.
// Status: reversed, NOT verified on device.

// g_fxMan (FxManager_c, 0xA06380, reversed elsewhere); only its
// FxMemoryPool_c at +0x100 is touched here, so the full
// FxManager.h (which pulls in duplicate FxSystem.h types) is
// not included. Same pattern as FxEmitter.cpp.
extern uint8 g_fxMan[] asm("g_fxMan");

// ReadLine (Effects/fxUtils.cpp, not reversed).
uint8 ReadLine(unsigned long long file, char* buf, int32 size)
    asm("_Z8ReadLineyPci");

namespace {
FxMemoryPool_c& FxMemPool() {
    return *reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100);
}

// The original allocates every FxInfo subclass as 0x30 pool
// bytes at align 4 and constructs it in place (operator new
// and the subclass ctor are inlined at every AddFxInfo site).
template <typename T>
FxInfo_c* CreateFxInfo() {
    void* mem = FxMemPool().GetMem(0x30, 4);
    return new (mem) T;
}
} // namespace

// 0x439BA8 (D1/D2): empty; pool memory is not freed.
FxInfoManager_c::~FxInfoManager_c() {}

// 0x439BAC: factory only; `this` is never touched and the
// result is not stored anywhere (TERAMATI).
FxInfo_c* FxInfoManager_c::AddFxInfo(int32 type) {
    switch (type) {
    case 0x1001: return CreateFxInfo<FxInfoEmRate_c>();
    case 0x1004: return CreateFxInfo<FxInfoEmSize_c>();
    case 0x1008: return CreateFxInfo<FxInfoEmSpeed_c>();
    case 0x1010: return CreateFxInfo<FxInfoEmDir_c>();
    case 0x1020: return CreateFxInfo<FxInfoEmAngle_c>();
    case 0x1040: return CreateFxInfo<FxInfoEmLife_c>();
    case 0x1080: return CreateFxInfo<FxInfoEmPos_c>();
    case 0x1100: return CreateFxInfo<FxInfoEmWeather_c>();
    case 0x1200: return CreateFxInfo<FxInfoEmRotation_c>();
    case 0x2001: return CreateFxInfo<FxInfoNoise_c>();
    case 0x2002: return CreateFxInfo<FxInfoForce_c>();
    case 0x2004: return CreateFxInfo<FxInfoFriction_c>();
    case 0x2008: return CreateFxInfo<FxInfoAttractPt_c>();
    case 0x2010: return CreateFxInfo<FxInfoAttractLine_c>();
    case 0x2020: return CreateFxInfo<FxInfoGroundCollide_c>();
    case 0x2040: return CreateFxInfo<FxInfoWind_c>();
    case 0x2080: return CreateFxInfo<FxInfoJitter_c>();
    case 0x2100: return CreateFxInfo<FxInfoRotSpeed_c>();
    case 0x2200: return CreateFxInfo<FxInfoFloat_c>();
    case 0x2400: return CreateFxInfo<FxInfoUnderwater_c>();
    case 0x4001: return CreateFxInfo<FxInfoColour_c>();
    case 0x4002: return CreateFxInfo<FxInfoSize_c>();
    case 0x4004: return CreateFxInfo<FxInfoSpriteRect_c>();
    case 0x4008: return CreateFxInfo<FxInfoHeatHaze_c>();
    case 0x4010: return CreateFxInfo<FxInfoTrail_c>();
    case 0x4020: return CreateFxInfo<FxInfoFlat_c>();
    case 0x4040: return CreateFxInfo<FxInfoDir_c>();
    case 0x4080: return CreateFxInfo<FxInfoAnimTexture_c>();
    case 0x4100: return CreateFxInfo<FxInfoColourRange_c>();
    case 0x4200: return CreateFxInfo<FxInfoSelfLit_c>();
    case 0x4400: return CreateFxInfo<FxInfoColourBright_c>();
    case 0x8001: return CreateFxInfo<FxInfoSmoke_c>();
    default: return nullptr;
    }
}

// 0x43A590
void FxInfoManager_c::ProcessEmissionInfo(float a, float b, float c,
                                          uint8 flag,
                                          EmissionInfo_t* info) {
    info->count = b * 10.0f;
    info->radius = 0.0f;
    info->sizeMin = {0.0f, 0.0f, 0.0f};
    info->sizeMax = {0.0f, 0.0f, 0.0f};
    info->speed = {0.0f, 0.0f};
    info->dir = {0.0f, 0.0f, 1.0f};
    info->angle = {0.0f, 0.0f};
    info->life = {1.0f, 0.0f};
    info->pos = {0.0f, 0.0f, 0.0f};
    info->rot[0] = 0.0f;
    info->rot[1] = 0.0f;
    info->weather[0] = 0.0f;
    info->weather[1] = 2.0f;
    info->weather[2] = 0.0f;
    info->weather[3] = 2.0f;
    // Bound re-read every iteration, as in the original.
    for (int32 i = 0; i < m_movementOffset; ++i) {
        FxInfo_c* fxInfo = m_fxInfoPtrs[i];
        if (fxInfo->m_type & 0x1000)
            fxInfo->GetValue(a, 0.0f, b, c, flag, info);
    }
}

// 0x43A670: pos/vel deliberately left untouched.
void FxInfoManager_c::ProcessMovementInfo(float a, float b, float c,
                                          float d, uint8 flag,
                                          MovementInfo_t* info) {
    info->rot[0] = 0.0f;
    info->rot[1] = 0.0f;
    info->rot[2] = 0.0f;
    info->rot[3] = 0.0f;
    info->hasFloatInfo = 0;
    info->hasUnderwaterInfo = 0;
    for (int32 i = m_movementOffset; i < m_renderOffset; ++i) {
        FxInfo_c* fxInfo = m_fxInfoPtrs[i];
        if (fxInfo->m_type & 0x2000)
            fxInfo->GetValue(a, b, c, d, flag, info);
    }
}

// 0x43A71C
void FxInfoManager_c::ProcessRenderInfo(float a, float b, float c,
                                        float d, uint8 flag,
                                        RenderInfo_t* info) {
    info->colour = {0xFF, 0xFF, 0xFF, 0xFF};
    info->colId = 0;
    info->size = {0.1f, 0.1f};
    info->sizeBias = {0.0f, 0.0f};
    info->spriteRect = {0.5f, -0.5f, 0.5f, -0.5f};
    info->trailId = 0;
    info->hasAnimTextures = 0;
    info->hasHeatHaze = 0;
    info->isSelfLit = 0;
    info->isFlat = 0;
    info->hasDir = 0;
    info->useVel = 0;
    info->smokeType = -1;
    for (int32 i = m_renderOffset; i < m_numFxInfos; ++i) {
        FxInfo_c* fxInfo = m_fxInfoPtrs[i];
        if (fxInfo->m_type >= 0x4000)
            fxInfo->GetValue(a, b, c, d, flag, info);
    }
}

namespace {
// One Load name-table row. The first ten (emission) names take
// no time-mode line; the rest read one when version >= 1
// (TERAMATI, 0x55A4BC..0x55AC78).
struct FxInfoName {
    const char* name;
    int32 type;
    bool readTimeMode;
};
constexpr FxInfoName kFxInfoNames[] = {
    {"FX_INFO_EMRATE_DATA:", 0x1001, false},
    {"FX_INFO_EMSIZE_DATA:", 0x1004, false},
    {"FX_INFO_EMSPEED_DATA:", 0x1008, false},
    {"FX_INFO_EMDIR_DATA:", 0x1010, false},
    {"FX_INFO_EMANGLE_DATA:", 0x1020, false},
    {"FX_INFO_EMLIFE_DATA:", 0x1040, false},
    {"FX_INFO_EMPOS_DATA:", 0x1080, false},
    {"FX_INFO_EMWEATHER_DATA:", 0x1100, false},
    {"FX_INFO_EMROTATION_DATA:", 0x1200, false},
    {"FX_INFO_NOISE_DATA:", 0x2001, true},
    {"FX_INFO_FORCE_DATA:", 0x2002, true},
    {"FX_INFO_FRICTION_DATA:", 0x2004, true},
    {"FX_INFO_ATTRACTPT_DATA:", 0x2008, true},
    {"FX_INFO_ATTRACTLINE_DATA:", 0x2010, true},
    {"FX_INFO_GROUNDCOLLIDE_DATA:", 0x2020, true},
    {"FX_INFO_WIND_DATA:", 0x2040, true},
    {"FX_INFO_JITTER_DATA:", 0x2080, true},
    {"FX_INFO_ROTSPEED_DATA:", 0x2100, true},
    {"FX_INFO_FLOAT_DATA:", 0x2200, true},
    {"FX_INFO_UNDERWATER_DATA:", 0x2400, true},
    {"FX_INFO_COLOUR_DATA:", 0x4001, true},
    {"FX_INFO_SIZE_DATA:", 0x4002, true},
    {"FX_INFO_SPRITERECT_DATA:", 0x4004, true},
    {"FX_INFO_HEATHAZE_DATA:", 0x4008, true},
    {"FX_INFO_TRAIL_DATA:", 0x4010, true},
    {"FX_INFO_FLAT_DATA:", 0x4020, true},
    {"FX_INFO_DIR_DATA:", 0x4040, true},
    {"FX_INFO_ANIMTEX_DATA:", 0x4080, true},
    {"FX_INFO_COLOURRANGE_DATA:", 0x4100, true},
    {"FX_INFO_SELFLIT_DATA:", 0x4200, true},
    {"FX_INFO_COLOURBRIGHT_DATA:", 0x4400, true},
    {"FX_INFO_SMOKE_DATA:", 0x8001, true},
};
} // namespace

// 0x55A3C8 (fxLoad.cpp)
void FxInfoManager_c::Load(unsigned long long file, int32 version) {
    char line[0x100];
    char name[0x80];
    ReadLine(file, line, 0x100);
    ReadLine(file, line, 0x100);
    std::sscanf(line, "%s %d", name, &m_numFxInfos);
    m_movementOffset = -1;
    m_renderOffset = -1;
    m_fxInfoPtrs = reinterpret_cast<FxInfo_c**>(
        FxMemPool().GetMem(m_numFxInfos * 8, 4));
    for (int32 i = 0; i < m_numFxInfos; ++i) {
        int32 timeModeParticle = 1;
        ReadLine(file, line, 0x100);
        std::sscanf(line, "%s", name);
        for (const FxInfoName& entry : kFxInfoNames) {
            if (std::strcmp(name, entry.name) != 0)
                continue;
            if (entry.readTimeMode && version >= 1) {
                ReadLine(file, line, 0x100);
                std::sscanf(line, "%s %d", name, &timeModeParticle);
            }
            m_fxInfoPtrs[i] = AddFxInfo(entry.type);
            m_fxInfoPtrs[i]->Load(file, version);
            ReadLine(file, line, 0x100);
            break;
        }
        // Unknown name: slot is left as the pool held it and is
        // still dereferenced here, exactly as in the original.
        m_fxInfoPtrs[i]->m_timeModeParticle =
            static_cast<uint8>(timeModeParticle);
        const uint16 type = m_fxInfoPtrs[i]->m_type;
        if (type & 0x1000) {
            // emission: latches neither offset
        } else if (type & 0x2000) {
            if (m_movementOffset == -1)
                m_movementOffset = static_cast<int8>(i);
        } else if (type & 0xC000) {
            if (m_renderOffset == -1)
                m_renderOffset = static_cast<int8>(i);
        }
    }
    if (m_renderOffset == -1)
        m_renderOffset = static_cast<int8>(m_numFxInfos);
    if (m_movementOffset == -1)
        m_movementOffset = m_renderOffset;
}
