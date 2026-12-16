#include "FxInfoGroundCollide.h"

#include <cmath>
#include <cstdlib>

#include "FxMemoryPool.h" // canonical FxMemoryPool_c owner

// FxInfoGroundCollide_c — see FxInfoGroundCollide.h.
// Reimplemented from the arm64 disassembly at
// 0x43B544..0x43B7F8 and 0x43C924..0x43C96C of the locked
// target. Status: reversed, NOT verified on device.

// g_fxMan (FxManager_c, reversed elsewhere); only its
// FxMemoryPool_c at +0x100 is touched here, so the full
// FxManager.h is not included (same pattern as the sibling
// FxInfo*_c TUs).
extern uint8 g_fxMan[] asm("g_fxMan");

// CColPoint layout stand-in (canonical owner
// Collision/ColPrimitives.h, size 0x2C, TERAMATI there);
// only m_vecPosition/m_vecNormal are read here. Named
// namespace so the asm-labelled declaration below does not
// trip -Wunused-but-set / internal-linkage warnings.
namespace FxGroundCollideDetail {
struct ColPointLayout {
    RwV3d m_vecPosition; // 0x00
    float m_pad0C;
    RwV3d m_vecNormal; // 0x10
    float m_pad1C;
    uint8 m_rest[0xC]; // 0x20: ColData x2 + depth
};
VALIDATE_SIZE(ColPointLayout, 0x2C);
VALIDATE_OFFSET(ColPointLayout, m_vecNormal, 0x10);
} // namespace FxGroundCollideDetail

namespace {
FxMemoryPool_c& FxMemPool() {
    return *reinterpret_cast<FxMemoryPool_c*>(g_fxMan + 0x100);
}
} // namespace

using FxGroundCollideDetail::ColPointLayout;

// Externals reversed elsewhere, declared with their original
// mangled names (bool parameters keep `bool`: ...bbbbbb).
bool CWorld_ProcessVerticalLine(const RwV3d& pos, float distZ,
                                ColPointLayout& colPoint,
                                void*& entity, bool buildings,
                                bool vehicles, bool peds,
                                bool objects, bool dummies,
                                bool seeThrough, void* storedPoly)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPoint"
        "RP7CEntitybbbbbbP15CStoredCollPoly");
float RwV3dNormalize(RwV3d* out, const RwV3d* in)
    asm("_Z14RwV3dNormalizeP5RwV3dPKS_");
float RwV3dLength(const RwV3d* vec) asm("_Z11RwV3dLengthPK5RwV3d");

// 0x43B544 (C1/C2): m_interpInfo is constructed first, then
// type/attribs are set and the m_keys array (3 pointers =
// 0x18 bytes, align 4) is taken from the global pool.
// m_timeModeParticle and m_interpInfo.m_numKeys stay
// uninitialised (TERAMATI).
FxInfoGroundCollide_c::FxInfoGroundCollide_c() {
    m_type = 0x2020;
    m_interpInfo.m_numAttribs = 3;
    m_interpInfo.m_keys =
        reinterpret_cast<int16**>(FxMemPool().GetMem(0x18, 4));
}

// 0x43C924 (D2; D0 at 0x43C938 adds operator delete): only
// m_interpInfo is destroyed; its pool memory is not freed.
FxInfoGroundCollide_c::~FxInfoGroundCollide_c() {}

// 0x43B5A4: `version` ignored; tail-call into the interp info.
void FxInfoGroundCollide_c::Load(unsigned long long file,
                                 int32 version) {
    (void)version;
    m_interpInfo.Load(file);
}

// 0x43B5AC: see the header for the full behaviour, including
// the NaN-only guard quirk, preserved exactly below.
void FxInfoGroundCollide_c::GetValue(float a, float b, float c,
                                     float d, uint8 flag,
                                     void* out) {
    (void)flag;
    MovementInfo_t* info = static_cast<MovementInfo_t*>(out);
    const float ratio = a / d; // computed either way (TERAMATI)
    const float time = m_timeModeParticle == 0 ? ratio : b;

    const RwV3d start = info->pos;
    ColPointLayout colPoint;
    void* entity; // uninitialised, as in the original
    if (!CWorld_ProcessVerticalLine(
            start, info->pos.z - info->vel.z, colPoint, entity,
            true, false, false, false, false, false, nullptr))
        return;
    // QUIRK: both ordered outcomes return; only NaN proceeds.
    if (colPoint.m_vecPosition.z > start.z)
        return;
    if (info->pos.z >= colPoint.m_vecPosition.z)
        return;

    float values[3]; // uninitialised, as in the original
    m_interpInfo.GetVal(values, time);

    const RwV3d& normal = colPoint.m_vecNormal;
    const RwV3d& vel = info->vel;
    float dot = normal.x * vel.x;
    dot = std::fmaf(normal.y, vel.y, dot);
    dot = std::fmaf(normal.z, vel.z, dot);
    const float scale = values[0] * (dot + dot);
    RwV3d reflected;
    reflected.x = std::fmaf(-normal.x, scale, vel.x);
    reflected.y = std::fmaf(-normal.y, scale, vel.y);
    reflected.z = std::fmaf(-normal.z, scale, vel.z);

    RwV3d random;
    random.x =
        std::fmaf(static_cast<float>(std::rand() % 10000),
                  0.0002f, -1.0f);
    random.y =
        std::fmaf(static_cast<float>(std::rand() % 10000),
                  0.0002f, -1.0f);
    random.z =
        std::fmaf(static_cast<float>(std::rand() % 10000),
                  0.0002f, -1.0f);
    RwV3dNormalize(&random, &random);
    const float randomScale = values[2] * c * 5.0f;
    random.x *= randomScale;
    random.y *= randomScale;
    random.z *= randomScale;

    const float length = RwV3dLength(&reflected);
    reflected.x += random.x;
    reflected.y += random.y;
    reflected.z += random.z;
    RwV3dNormalize(&reflected, &reflected);

    info->pos.z = colPoint.m_vecPosition.z;
    info->vel.x = values[1] * (length * reflected.x);
    info->vel.y = values[1] * (length * reflected.y);
    info->vel.z = values[1] * (length * reflected.z);
}
