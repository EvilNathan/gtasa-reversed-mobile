// Fx_c — Effects/fx.cpp in the original. Bodies from the arm64
// disassembly at 0x433AA4..0x436C48 of the locked target build
// (sha256 12527bfd...). Status: reversed, NOT verified on device.
//
// External, not-yet-reversed callees are reached through asm labels
// with their original mangled names. FxSystem_c/FxManager_c are
// parallel work; only their original symbols are referenced here.

#include "Fx.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

class CPed;
struct RwTexture;

CPed* FindPlayerPed(int32 player);                    // 0x4EFAE0
CVehicle* FindPlayerVehicle(int32 player, bool a);    // 0x4EFDEC

namespace fx_ext {

// ---- FxManager_c (Effects/fxManager.cpp, external) ----
void FxMan_Init(void* man) asm("_ZN11FxManager_c4InitEv");
void FxMan_LoadFxProject(void* man, char* name)
    asm("_ZN11FxManager_c13LoadFxProjectEPc");
void FxMan_SetWindData(void* man, RwV3d* dir, float* wind)
    asm("_ZN11FxManager_c11SetWindDataEP5RwV3dPf");
FxSystem_c* FxMan_CreateFxSystem(void* man, char* name, RwV3d* pos,
                                 RwMatrixTag* mat, uint8 a)
    asm("_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh");
void FxMan_DestroyFxSystem(void* man, FxSystem_c* system)
    asm("_ZN11FxManager_c15DestroyFxSystemEP10FxSystem_c");
void FxMan_Update(void* man, RwCamera* camera, float timeStep)
    asm("_ZN11FxManager_c6UpdateEP8RwCameraf");
void FxMan_Render(void* man, RwCamera* camera, uint8 stage)
    asm("_ZN11FxManager_c6RenderEP8RwCamerah");
void FxMan_DestroyAll(void* man)
    asm("_ZN11FxManager_c19DestroyAllFxSystemsEv");
void FxMan_Exit(void* man) asm("_ZN11FxManager_c4ExitEv");
RwMatrixTag* FxMan_MatrixCreate(void* man)
    asm("_ZN11FxManager_c16FxRwMatrixCreateEv");
void FxMan_MatrixDestroy(void* man, RwMatrixTag* mat)
    asm("_ZN11FxManager_c17FxRwMatrixDestroyEP11RwMatrixTag");

// ---- FxSystem_c (Effects/fxSystem.cpp, external) ----
void FxSys_AddParticle(FxSystem_c* system, RwV3d* pos, RwV3d* vel,
                       float a, FxPrtMult_c* mult, float b, float c,
                       float d, uint8 e)
    asm("_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh");
void FxSys_EnablePrim(FxSystem_c* system, int32 prim, uint8 enable)
    asm("_ZN10FxSystem_c10EnablePrimEih");
void FxSys_Play(FxSystem_c* system) asm("_ZN10FxSystem_c4PlayEv");
void FxSys_Kill(FxSystem_c* system) asm("_ZN10FxSystem_c4KillEv");
void FxSys_PlayAndKill(FxSystem_c* system)
    asm("_ZN10FxSystem_c11PlayAndKillEv");
void FxSys_CopyParentMatrix(FxSystem_c* system)
    asm("_ZN10FxSystem_c16CopyParentMatrixEv");

// ---- other externals ----
uint8 Localisation_Blood() asm("_ZN13CLocalisation5BloodEv");
void Shadows_AddPermanentShadow(
    uint8 type, RwTexture* texture, CVector* pos, float a, float b,
    float c, float d, int16 e, uint8 f, uint8 g, uint8 h, float i,
    uint32 j, float k)
    asm("_ZN8CShadows18AddPermanentShadowEhP9RwTextureP7CVectorffffshhhfjf");
int32 SurfaceInfos_GetBulletFx(void* infos, uint32 surfaceId)
    asm("_ZN14SurfaceInfos_c11GetBulletFxEj");
void Placeable_AllocateMatrix(void* placeable)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
void SimpleTransform_UpdateMatrix(const void* transform, void* matrix)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
CVector Multiply3x3(const CVector& vec, const void* matrix)
    asm("_Z11Multiply3x3RK7CVectorRK7CMatrix");
float RwV3dNormalize(RwV3d* out, const RwV3d* in)
    asm("_Z14RwV3dNormalizeP5RwV3dPKS_");
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* mat)
    asm("_Z14RwMatrixUpdateP11RwMatrixTag");

extern uint8 ext_TheCamera[] asm("TheCamera"); // 0xBBA8D0
extern RwTexture* ext_gpBloodPoolTex asm("gpBloodPoolTex");
extern uint8 ext_g_surfaceInfos[] asm("g_surfaceInfos");
extern RwV3d ext_WindDir asm("_ZN8CWeather7WindDirE");
extern float ext_Wind asm("_ZN8CWeather4WindE");
extern uint32 ext_FrameCounter asm("_ZN6CTimer14m_FrameCounterE");
extern float ext_TimeStep asm("_ZN6CTimer12ms_fTimeStepE");

} // namespace fx_ext
using namespace fx_ext;

namespace {

RwV3d* AsV3d(CVector* v) { return reinterpret_cast<RwV3d*>(v); }
char* AsName(const char* s) { return const_cast<char*>(s); }

// rand() scaled to [0,1): (float)rand() * 2^-31 (TERAMATI).
float Rand01() {
    return static_cast<float>(std::rand()) * 4.656612873077393e-10f;
}
// (rand() % 10000) * 0.0001f (TERAMATI).
float Rand10000() {
    return static_cast<float>(std::rand() % 10000) * 0.0001f;
}

// TheCamera position: m_pMat->t (+0x18 -> +0x30) when a matrix is
// allocated, else the simple transform at +0x08 (TERAMATI; the
// CPlaceable::GetPosition inline in the original).
CVector CameraPosition() {
    const uint8* mat = *reinterpret_cast<uint8* const*>(
        ext_TheCamera + 0x18);
    const uint8* pos = mat ? mat + 0x30 : ext_TheCamera + 0x08;
    CVector result;
    std::memcpy(&result, pos, sizeof(result));
    return result;
}

float CameraDistSq(const CVector& pos) {
    CVector cam = CameraPosition();
    float dx = cam.x - pos.x;
    float dy = cam.y - pos.y;
    float dz = cam.z - pos.z;
    return dx * dx + dy * dy + dz * dz;
}

// CVehicle raw fields (offsets TERAMATI; names from Vehicles/
// Vehicle.h where that header pins the same offset).
const CVector& VehicleMoveSpeed(const CVehicle* vehicle) {
    return *reinterpret_cast<const CVector*>(
        reinterpret_cast<const uint8*>(vehicle) + 0x68);
}
uint16 VehicleSeedU16(const CVehicle* vehicle) { // ldrh sites
    uint16 seed;
    std::memcpy(&seed, reinterpret_cast<const uint8*>(vehicle) + 0x32,
                sizeof(seed));
    return seed;
}
int16 VehicleSeedS16(const CVehicle* vehicle) { // ldrsh sites
    int16 seed;
    std::memcpy(&seed, reinterpret_cast<const uint8*>(vehicle) + 0x32,
                sizeof(seed));
    return seed;
}
float VehicleGasPedal(const CVehicle* vehicle) { // +0x608
    float value;
    std::memcpy(&value, reinterpret_cast<const uint8*>(vehicle) + 0x608,
                sizeof(value));
    return value;
}
int32 VehicleType(const CVehicle* vehicle) { // +0x738
    int32 value;
    std::memcpy(&value, reinterpret_cast<const uint8*>(vehicle) + 0x738,
                sizeof(value));
    return value;
}
void* VehicleDriver(const CVehicle* vehicle) { // +0x5A0
    return *reinterpret_cast<void* const*>(
        reinterpret_cast<const uint8*>(vehicle) + 0x5A0);
}

void AddParticle(FxSystem_c* system, CVector* pos, CVector* vel,
                 float a, FxPrtMult_c* mult, float b, float c,
                 float d) {
    FxSys_AddParticle(system, AsV3d(pos), AsV3d(vel), a, mult, b, c, d,
                      0);
}

// Shared wheel-spray/grass/gravel/mud distance+frame gate
// (TERAMATI): returns false when the effect is culled this frame.
bool WheelGate(const CVehicle* vehicle, const CVector& position,
               const CVehicle* playerVehicle) {
    float distSq = CameraDistSq(position);
    if (distSq > 625.0f)
        return false;
    uint32 frame = ext_FrameCounter + VehicleSeedU16(vehicle);
    if (distSq > 400.0f) {
        if (frame & 3)
            return false;
    } else if (!(playerVehicle && distSq <= 64.0f)) {
        if (frame & 1)
            return false;
    }
    return true;
}

// AddWheelSand/AddWheelDust gate: frame culling depends on
// m_fxQuality of `this` (TERAMATI). Negative quality skips culling
// entirely (quirk).
bool WheelQualityGate(const Fx_c* fx, const CVehicle* vehicle,
                      const CVector& position,
                      const CVehicle* playerVehicle) {
    float distSq = CameraDistSq(position);
    if (distSq > 625.0f)
        return false;
    int32 quality = fx->m_fxQuality;
    if (quality < 0)
        return true;
    uint32 frame = ext_FrameCounter +
                   static_cast<uint32>(VehicleSeedS16(vehicle));
    bool nearPlayer = playerVehicle && distSq <= 64.0f;
    if (quality >= 1) {
        if (frame & 1)
            return false;
        if (!nearPlayer && (frame & 3))
            return false;
    } else { // FX_QUALITY_LOW
        if (frame & 3)
            return false;
        if (!nearPlayer && (frame & 7))
            return false;
    }
    return true;
}

void DrainEntityFxList(Fx_c* fx) {
    ListItem_c* item = fx->m_entityFxList.m_head;
    while (item) {
        ListItem_c* next = item->m_next;
        fx->m_entityFxList.RemoveItem(item);
        EntityFx_c* entityFx = static_cast<EntityFx_c*>(item);
        FxMan_DestroyFxSystem(&g_fxMan, entityFx->m_fxSystem);
        entityFx->~EntityFx_c();
        operator delete(entityFx);
        item = next;
    }
}

} // namespace

Fx_c g_fx; // 0xA062A8

Fx_c::Fx_c() = default;  // only m_entityFxList is constructed
Fx_c::~Fx_c() = default; // only m_entityFxList is destroyed

// 0x433AB4
bool Fx_c::Init() {
    FxMan_Init(&g_fxMan);
    FxMan_LoadFxProject(&g_fxMan, AsName("models\\effects.fxp"));
    FxMan_SetWindData(&g_fxMan, &ext_WindDir, &ext_Wind);
    InitStaticSystems();
    m_randomizer = 0;
    return true;
}

// 0x433B18
void Fx_c::InitStaticSystems() {
    CVector origin(0.0f, 0.0f, 0.0f);
    m_fxSysBlood = FxMan_CreateFxSystem(
        &g_fxMan, AsName("prt_blood"), AsV3d(&origin), nullptr, 1);
    m_fxSysBoatSplash = FxMan_CreateFxSystem(
        &g_fxMan, AsName("prt_boatsplash"), AsV3d(&origin), nullptr, 1);
    m_fxSysBubble = FxMan_CreateFxSystem(
        &g_fxMan, AsName("prt_bubble"), AsV3d(&origin), nullptr, 1);
    m_fxSysDebris = FxMan_CreateFxSystem(
        &g_fxMan, AsName("prt_cardebris"), AsV3d(&origin), nullptr, 1);
    m_fxSysSmoke = FxMan_CreateFxSystem(
        &g_fxMan, AsName("prt_collisionsmoke"), AsV3d(&origin),
        nullptr, 1);
    m_fxSysGunshell = FxMan_CreateFxSystem(
        &g_fxMan, AsName("prt_gunshell"), AsV3d(&origin), nullptr, 1);
    m_fxSysSand = FxMan_CreateFxSystem(
        &g_fxMan, AsName("prt_sand"), AsV3d(&origin), nullptr, 1);
    m_fxSysSand2 = FxMan_CreateFxSystem(
        &g_fxMan, AsName("prt_sand2"), AsV3d(&origin), nullptr, 1);
    m_fxSysSmokeHuge = FxMan_CreateFxSystem(
        &g_fxMan, AsName("prt_smoke_huge"), AsV3d(&origin), nullptr, 1);
    m_fxSysSmoke2 = FxMan_CreateFxSystem(
        &g_fxMan, AsName("prt_smokeII_3_expand"), AsV3d(&origin),
        nullptr, 1);
    m_fxSysSpark = FxMan_CreateFxSystem(
        &g_fxMan, AsName("prt_spark"), AsV3d(&origin), nullptr, 1);
    m_fxSysSpark2 = FxMan_CreateFxSystem(
        &g_fxMan, AsName("prt_spark_2"), AsV3d(&origin), nullptr, 1);
    m_fxSysSplash = FxMan_CreateFxSystem(
        &g_fxMan, AsName("prt_splash"), AsV3d(&origin), nullptr, 1);
    m_fxSysWake = FxMan_CreateFxSystem(
        &g_fxMan, AsName("prt_wake"), AsV3d(&origin), nullptr, 1);
    m_fxSysWaterSplash = FxMan_CreateFxSystem(
        &g_fxMan, AsName("prt_watersplash"), AsV3d(&origin), nullptr,
        1);
    m_fxSysWheelDirt = FxMan_CreateFxSystem(
        &g_fxMan, AsName("prt_wheeldirt"), AsV3d(&origin), nullptr, 1);
    m_fxSysGlass = FxMan_CreateFxSystem(
        &g_fxMan, AsName("prt_glass"), AsV3d(&origin), nullptr, 1);
}

// 0x433D6C
void Fx_c::InitEntitySystems() {}

// 0x433D70
void Fx_c::Exit() {
    DrainEntityFxList(this);
    ExitStaticSystems();
    FxMan_Exit(&g_fxMan);
}

// 0x433DF4
void Fx_c::ExitEntitySystems() { DrainEntityFxList(this); }

// 0x433E5C
void Fx_c::ExitStaticSystems() {
    FxMan_DestroyFxSystem(&g_fxMan, m_fxSysBlood);
    FxMan_DestroyFxSystem(&g_fxMan, m_fxSysBoatSplash);
    FxMan_DestroyFxSystem(&g_fxMan, m_fxSysBubble);
    FxMan_DestroyFxSystem(&g_fxMan, m_fxSysDebris);
    FxMan_DestroyFxSystem(&g_fxMan, m_fxSysSmoke);
    FxMan_DestroyFxSystem(&g_fxMan, m_fxSysGunshell);
    FxMan_DestroyFxSystem(&g_fxMan, m_fxSysSand);
    FxMan_DestroyFxSystem(&g_fxMan, m_fxSysSand2);
    FxMan_DestroyFxSystem(&g_fxMan, m_fxSysSmokeHuge);
    FxMan_DestroyFxSystem(&g_fxMan, m_fxSysSmoke2);
    FxMan_DestroyFxSystem(&g_fxMan, m_fxSysSpark);
    FxMan_DestroyFxSystem(&g_fxMan, m_fxSysSpark2);
    FxMan_DestroyFxSystem(&g_fxMan, m_fxSysSplash);
    FxMan_DestroyFxSystem(&g_fxMan, m_fxSysWake);
    FxMan_DestroyFxSystem(&g_fxMan, m_fxSysWaterSplash);
    FxMan_DestroyFxSystem(&g_fxMan, m_fxSysWheelDirt);
    FxMan_DestroyFxSystem(&g_fxMan, m_fxSysGlass);
}

// 0x433F48
void Fx_c::Update(RwCamera* camera, float timeStep) {
    FxMan_Update(&g_fxMan, camera, timeStep);
}

// 0x433F54
void Fx_c::Render(RwCamera* camera, uint8 renderStage) {
    FxMan_Render(&g_fxMan, camera, renderStage);
}

// 0x433F60. Quirk: m_entityFxList is not cleared.
void Fx_c::Reset() {
    FxMan_DestroyAll(&g_fxMan);
    InitStaticSystems();
}

// 0x433F8C
void Fx_c::AddBlood(CVector& position, CVector& direction, int32 count,
                    float brightness) {
    if (!Localisation_Blood())
        return;
    if (CameraDistSq(position) > 625.0f)
        return;
    FxPrtMult_c mult(0.5f, 0.0f, 0.0f, 1.0f, 0.8f, 0.0f, 0.8f);
    while (count > 0) {
        mult.m_size = Rand10000() * 0.3f + 0.7f;
        CVector velocity(direction.x * 1.5f, direction.y * 1.5f,
                         direction.z * 1.5f);
        velocity.x += Rand10000() * 2.0f - 1.0f;
        velocity.y += Rand10000() * 2.0f - 1.0f;
        velocity.z += Rand10000() * 2.0f - 1.0f;
        AddParticle(g_fx.m_fxSysBlood, &position, &velocity, 0.0f,
                    &mult, -1.0f, brightness, 0.6f);
        --count;
    }
    // Blood pool decal every 8th call in slots 2 and 5 (TERAMATI).
    CVector poolPos(position.x + direction.x * 0.5f,
                    position.y + direction.y * 0.5f,
                    position.z + direction.z * 0.5f);
    poolPos.x += Rand10000() * 0.2f - 0.1f;
    poolPos.y += Rand10000() * 0.2f - 0.1f;
    poolPos.z += 1.0f;
    int32 slot = (m_randomizer + 1) & 7;
    m_randomizer += 1;
    if (slot == 2) {
        Shadows_AddPermanentShadow(
            1, ext_gpBloodPoolTex, &poolPos, 0.2f, 0.0f, 0.0f, -0.2f,
            255, 200, 0, 0, 4.0f,
            static_cast<uint32>(std::rand() & 0xFFF) + 8000, 1.0f);
    } else if (slot == 5) {
        Shadows_AddPermanentShadow(
            1, ext_gpBloodPoolTex, &poolPos, 0.1f, 0.0f, 0.0f,
            brightness, 255, 200, 0, 0, 4.0f,
            static_cast<uint32>(std::rand() & 0xFFF) + 2000, 1.0f);
    }
}

// 0x434334. Quirk: emits into g_fx.m_fxSysBlood, not debris.
void Fx_c::AddWood(CVector& position, CVector& direction, int32 count,
                   float brightness) {
    if (CameraDistSq(position) > 625.0f)
        return;
    FxPrtMult_c mult(0.5f, 0.25f, 0.0f, 1.0f, 0.3f, 0.0f, 1.0f);
    while (count >= 1) {
        mult.m_red = Rand10000() * 0.12f + 0.13f;
        mult.m_green = Rand10000() * 0.03f + 0.12f;
        mult.m_blue = Rand10000() * 0.03f + 0.04f;
        mult.m_size = Rand10000() * 0.3f + 0.7f;
        CVector velocity(direction.x * 4.0f, direction.y * 4.0f,
                         direction.z * 4.0f);
        velocity.x += Rand10000() * 4.0f - 2.0f;
        velocity.y += Rand10000() * 4.0f - 2.0f;
        velocity.z += Rand10000() * 4.0f - 2.0f;
        AddParticle(g_fx.m_fxSysBlood, &position, &velocity, 0.0f,
                    &mult, -1.0f, brightness, 0.6f);
        --count;
    }
}

// 0x434614
void Fx_c::AddSparks(CVector& position, CVector& direction,
                     float power, int32 count, CVector velocity,
                     uint8 sparkType, float spread, float lifeScale) {
    float distSq = CameraDistSq(position);
    if (distSq > 22500.0f)
        return;
    if (distSq > 225.0f && (ext_FrameCounter & 1))
        return;
    FxPrtMult_c mult(1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f,
                     lifeScale * 0.8f);
    if (count < 1)
        return;
    CVector step(velocity.x * ext_TimeStep, velocity.y * ext_TimeStep,
                 velocity.z * ext_TimeStep);
    for (int32 i = 0; i < count; ++i) {
        float t = 1.0f - static_cast<float>(i) /
                             static_cast<float>(count);
        CVector dir = direction;
        dir.x += Rand01() * (2.0f * spread) - spread;
        dir.y += Rand01() * (2.0f * spread) - spread;
        dir.z += Rand01() * (2.0f * spread) - spread;
        CVector vel(dir.x * power, dir.y * power, dir.z * power);
        CVector pos(position.x - step.x * t, position.y - step.y * t,
                    position.z - step.z * t);
        AddParticle(sparkType ? g_fx.m_fxSysSpark
                              : g_fx.m_fxSysSpark2,
                    &pos, &vel, t * 0.05f, &mult, -1.0f, 1.2f, 0.6f);
    }
}

// 0x43486C
void Fx_c::AddTyreBurst(CVector& position, CVector& direction) {
    if (CameraDistSq(position) > 625.0f)
        return;
    FxPrtMult_c mult(1.0f, 1.0f, 1.0f, 0.4f, 0.12f, 0.0f, 0.1f);
    const float times[4] = {0.0f, 0.05f, 0.1f, 0.15f};
    for (float time : times) {
        AddParticle(g_fx.m_fxSysSmoke2, &position, &direction, time,
                    &mult, -1.0f, 1.2f, 0.6f);
    }
}

// 0x4349F8
void Fx_c::AddBulletImpact(CVector& position, CVector& direction,
                           int32 surfaceId, int32 count,
                           float brightness) {
    int32 fx = SurfaceInfos_GetBulletFx(
        ext_g_surfaceInfos, static_cast<uint32>(surfaceId));
    if (fx == 0)
        return;
    if (CameraDistSq(position) > 22500.0f)
        return;
    switch (fx) {
    case 1: { // sparks + smoke
        AddSparks(position, direction, 3.0f, count,
                  CVector(0.0f, 0.0f, 0.0f), 1, 0.4f, 1.0f);
        FxPrtMult_c mult(1.0f, 1.0f, 1.0f, 0.15f, 0.4f, 0.0f, 0.075f);
        if (count >= 8) {
            mult.m_size += mult.m_size;
            count = 1;
        } else {
            count = 2;
        }
        for (int32 i = 0; i < count; ++i) {
            AddParticle(g_fx.m_fxSysSmoke2, &position, &direction,
                        static_cast<float>(i) * 0.05f, &mult, -1.0f,
                        brightness, 0.6f);
        }
        break;
    }
    case 2:
    case 4: { // sand-coloured dust
        FxPrtMult_c mult(0.81f, 0.67f, 0.57f, 0.15f, 0.4f, 0.0f, 0.3f);
        if (fx == 4) {
            mult.m_red = 0.6f;
            mult.m_green = 0.6f;
            mult.m_blue = 0.6f;
        }
        if (count >= 8) {
            mult.m_size += mult.m_size;
            count = 2;
        } else {
            count = 4;
        }
        CVector velocity(direction.x * 0.3f, direction.y * 0.3f,
                         direction.z * 0.3f);
        for (int32 i = 0; i < count; ++i) {
            AddParticle(g_fx.m_fxSysSand, &position, &velocity,
                        static_cast<float>(i) * 0.05f, &mult, -1.0f,
                        brightness, 0.6f);
        }
        break;
    }
    case 3: // wood
        AddWood(position, direction,
                static_cast<int32>(static_cast<float>(count) * 0.5f),
                1.0f);
        break;
    default:
        break;
    }
}

// 0x434D00. The count argument is unused in the original.
void Fx_c::AddPunchImpact(CVector& position, CVector& direction,
                          int32 count) {
    (void)count;
    if (CameraDistSq(position) > 625.0f)
        return;
    FxPrtMult_c mult(1.0f, 1.0f, 1.0f, 0.4f, 0.12f, 0.0f, 0.1f);
    AddParticle(g_fx.m_fxSysSmoke2, &position, &direction, 0.0f, &mult,
                -1.0f, 1.2f, 0.6f);
    AddParticle(g_fx.m_fxSysSmoke2, &position, &direction, 0.05f,
                &mult, -1.0f, 1.2f, 0.6f);
}

namespace {

void SetupColourMult(FxPrtMult_c& mult, RwRGBA& colour, float scale) {
    mult.m_red = static_cast<float>(colour.r) / 255.0f;
    mult.m_green = static_cast<float>(colour.g) / 255.0f;
    mult.m_blue = static_cast<float>(colour.b) / 255.0f;
    mult.m_alpha = static_cast<float>(colour.a) / 255.0f;
    mult.m_size = scale;
    mult.m_rot = Rand10000() * 0.5f + 0.5f;
    mult.m_life = 0.2f;
}

CVector DebrisVelocity() {
    return CVector((Rand01() * 0.5f - 0.25f) * 20.0f,
                   (Rand01() * 0.5f - 0.25f) * 20.0f,
                   (Rand01() * 0.15f + 0.1f) * 20.0f);
}

} // namespace

// 0x434E30
void Fx_c::AddDebris(CVector& position, RwRGBA& colour, float scale,
                     int32 count) {
    if (CameraDistSq(position) > 625.0f)
        return;
    FxPrtMult_c mult;
    SetupColourMult(mult, colour, scale);
    // Static local in the original (_ZZN4Fx_c9AddDebris...E8debrisId).
    static int32 debrisId = 0;
    while (count >= 1) {
        CVector velocity = DebrisVelocity();
        FxSys_EnablePrim(g_fx.m_fxSysDebris, 0, 0);
        FxSys_EnablePrim(g_fx.m_fxSysDebris, 1, 0);
        FxSys_EnablePrim(g_fx.m_fxSysDebris, 2, 0);
        FxSys_EnablePrim(g_fx.m_fxSysDebris, 3, 0);
        FxSys_EnablePrim(g_fx.m_fxSysDebris, debrisId, 1);
        AddParticle(g_fx.m_fxSysDebris, &position, &velocity, 0.0f,
                    &mult, -1.0f, scale, 0.6f);
        debrisId = (debrisId + 1) & 3;
        --count;
    }
}

// 0x435094
void Fx_c::AddGlass(CVector& position, RwRGBA& colour, float scale,
                    int32 count) {
    if (CameraDistSq(position) > 625.0f)
        return;
    FxPrtMult_c mult;
    SetupColourMult(mult, colour, scale);
    while (count >= 1) {
        CVector velocity = DebrisVelocity();
        AddParticle(g_fx.m_fxSysGlass, &position, &velocity, 0.0f,
                    &mult, -1.0f, scale, 0.6f);
        --count;
    }
}

// 0x435294
void Fx_c::AddWheelSpray(CVehicle* vehicle, CVector position,
                         uint8 moving, uint8 sprayType,
                         float brightness) {
    CVehicle* playerVehicle = FindPlayerVehicle(-1, false);
    if (!WheelGate(vehicle, position, playerVehicle))
        return;
    const CVector& moveSpeed = VehicleMoveSpeed(vehicle);
    if (!moving) {
        float speed = std::sqrt(moveSpeed.x * moveSpeed.x +
                                moveSpeed.y * moveSpeed.y +
                                moveSpeed.z * moveSpeed.z);
        if (speed <= 0.01f)
            return;
    }
    FxPrtMult_c mult(1.0f, 1.0f, 1.0f, 0.05f, 0.0f, 1.0f, 0.0f);
    float power = 1.0f;
    if (!moving) {
        float speed2 = 2.0f * std::sqrt(moveSpeed.x * moveSpeed.x +
                                        moveSpeed.y * moveSpeed.y +
                                        moveSpeed.z * moveSpeed.z);
        if (speed2 <= 1.0f)
            power = speed2;
    }
    // Alpha table at 0x74432C (TERAMATI): {0.15, 0.2}.
    static const float kAlpha[2] = {0.15f, 0.2f};
    float alpha = kAlpha[sprayType ? 1 : 0];
    mult.m_alpha = alpha * power + alpha;
    mult.m_size = 0.2f * power + 0.2f;
    mult.m_life = 0.08f;
    float randUnit = Rand01();
    CVector step(moveSpeed.x * ext_TimeStep,
                 moveSpeed.y * ext_TimeStep,
                 moveSpeed.z * ext_TimeStep);
    int32 count = static_cast<int32>(std::sqrt(
        step.x * step.x + step.y * step.y + step.z * step.z));
    if (count <= 1)
        count = 1;
    float a = 10.0f * power + 10.0f;
    float velScale = (30.0f - a) + randUnit * (2.0f * a);
    CVector velocity(moveSpeed.x * velScale, moveSpeed.y * velScale,
                     moveSpeed.z * velScale);
    for (int32 i = 0; i < count; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(count);
        CVector pos(position.x - step.x * t,
                    position.y - step.y * t,
                    position.z - step.z * t + 0.25f);
        // Quirk: velocity.z accumulates across iterations.
        velocity.z += power * (Rand01() + 1.0f);
        AddParticle(g_fx.m_fxSysBoatSplash, &pos, &velocity, 0.0f,
                    &mult, -1.0f, brightness, 0.6f);
    }
}

namespace {

// AddWheelGrass/Gravel/Mud shared body; only the mult colour
// differs (TERAMATI). The uint8 argument is unused in all three.
void AddWheelDirt(CVehicle* vehicle, CVector position,
                  float brightness, float red, float green,
                  float blue) {
    void* driver = VehicleDriver(vehicle);
    if (driver != FindPlayerPed(0) && driver != FindPlayerPed(1))
        return;
    CVehicle* playerVehicle = FindPlayerVehicle(-1, false);
    if (!WheelGate(vehicle, position, playerVehicle))
        return;
    FxPrtMult_c mult(red, green, blue, 1.0f, 0.0f, 0.0f, 0.05f);
    const CVector& moveSpeed = VehicleMoveSpeed(vehicle);
    for (int32 i = 0; i < 3; ++i) {
        mult.m_size = Rand01() * 0.03f + 0.03f;
        CVector velocity(-1.5f * moveSpeed.x * Rand01(),
                         -1.5f * moveSpeed.y * Rand01(),
                         Rand01() * 1.5f + 2.0f);
        CVector pos(position.x + Rand01() * 0.4f - 0.2f,
                    position.y + Rand01() * 0.4f - 0.2f, position.z);
        AddParticle(g_fx.m_fxSysWheelDirt, &pos, &velocity, 0.0f,
                    &mult, -1.0f, brightness, 0.6f);
    }
}

// AddWheelSand/AddWheelDust shared body (TERAMATI identical apart
// from mult colour and m_life scale). Both emit into m_fxSysSand.
void AddWheelSandDust(Fx_c* fx, CVehicle* vehicle, CVector position,
                      uint8 moving, float brightness, float red,
                      float green, float blue, float lifeScale) {
    CVehicle* playerVehicle = FindPlayerVehicle(-1, false);
    if (!WheelQualityGate(fx, vehicle, position, playerVehicle))
        return;
    FxPrtMult_c mult(red, green, blue, 0.5f, 1.0f, 0.0f, 0.0f);
    const CVector& moveSpeed = VehicleMoveSpeed(vehicle);
    float gasPedal = VehicleGasPedal(vehicle);
    float power = 1.0f;
    if (!moving) {
        float speed2 = 2.0f * std::sqrt(moveSpeed.x * moveSpeed.x +
                                        moveSpeed.y * moveSpeed.y +
                                        moveSpeed.z * moveSpeed.z);
        if (speed2 <= 1.0f)
            power = speed2;
    }
    mult.m_size = power * 0.9f + 0.1f;
    mult.m_life = power * lifeScale + 0.1f;
    float sizeScale = 0.5f;
    float countScale = 2.0f;
    switch (VehicleType(vehicle)) {
    case 2:
    case 9:
        break;
    case 10:
        sizeScale = 0.25f;
        break;
    default:
        sizeScale = 0.7f;
        countScale = 1.5f;
        break;
    }
    mult.m_size *= sizeScale;
    CVector step(moveSpeed.x * ext_TimeStep,
                 moveSpeed.y * ext_TimeStep,
                 moveSpeed.z * ext_TimeStep);
    int32 count = static_cast<int32>(
        countScale * std::sqrt(step.x * step.x + step.y * step.y +
                               step.z * step.z));
    if (count <= 1)
        count = 1;
    for (int32 i = 0; i < count; ++i) {
        float t = 1.0f - static_cast<float>(i) /
                             static_cast<float>(count);
        CVector velocity(-40.0f * std::fabs(gasPedal) * moveSpeed.x *
                             Rand01(),
                         -40.0f * std::fabs(gasPedal) * moveSpeed.y *
                             Rand01(),
                         Rand01() * (power + 0.6f) + 0.2f);
        CVector pos(position.x - step.x * t,
                    position.y - step.y * t,
                    position.z - step.z * t);
        AddParticle(g_fx.m_fxSysSand, &pos, &velocity, 0.0f, &mult,
                    -1.0f, brightness, 0.7f);
    }
}

void TriggerNamed(CVector& position, const char* name) {
    if (CameraDistSq(position) > 625.0f)
        return;
    FxSystem_c* system = FxMan_CreateFxSystem(
        &g_fxMan, AsName(name), AsV3d(&position), nullptr, 0);
    if (system)
        FxSys_PlayAndKill(system);
}

} // namespace

// 0x4355D8
void Fx_c::AddWheelGrass(CVehicle* vehicle, CVector position,
                         uint8 unused, float brightness) {
    (void)unused;
    AddWheelDirt(vehicle, position, brightness, 0.09f, 0.09f, 0.03f);
}

// 0x43587C
void Fx_c::AddWheelGravel(CVehicle* vehicle, CVector position,
                          uint8 unused, float brightness) {
    (void)unused;
    AddWheelDirt(vehicle, position, brightness, 0.25f, 0.25f, 0.25f);
}

// 0x435B20
void Fx_c::AddWheelMud(CVehicle* vehicle, CVector position,
                       uint8 unused, float brightness) {
    (void)unused;
    AddWheelDirt(vehicle, position, brightness, 0.25f, 0.12f, 0.06f);
}

// 0x435DCC
void Fx_c::AddWheelSand(CVehicle* vehicle, CVector position,
                        uint8 moving, float brightness) {
    AddWheelSandDust(this, vehicle, position, moving, brightness,
                     0.81f, 0.67f, 0.57f, 0.1f);
}

// 0x436160
FxQuality_e Fx_c::GetFxQuality() { return m_fxQuality; }

// 0x436168. Quirk: emits into g_fx.m_fxSysSand, not m_fxSysSand2.
void Fx_c::AddWheelDust(CVehicle* vehicle, CVector position,
                        uint8 moving, float brightness) {
    AddWheelSandDust(this, vehicle, position, moving, brightness,
                     0.51f, 0.44f, 0.31f, 0.05f);
}

// 0x436504
void Fx_c::TriggerWaterHydrant(CVector& position) {
    TriggerNamed(position, "water_hydrant");
}

// 0x436994
void Fx_c::TriggerWaterSplash(CVector& position) {
    TriggerNamed(position, "water_splash_big");
}

// 0x436A24
void Fx_c::TriggerBulletSplash(CVector& position) {
    TriggerNamed(position, "water_splash");
}

// 0x436AB4
void Fx_c::TriggerFootSplash(CVector& position) {
    TriggerNamed(position, "water_splsh_sml");
}

// 0x436594
void Fx_c::TriggerGunshot(CEntity* entity, CVector& position,
                          CVector& direction, bool flash) {
    if (CameraDistSq(position) > 625.0f)
        return;
    RwMatrixTag* matrix = nullptr;
    RwMatrixTag* ownedMatrix = nullptr;
    CVector localPos(0.0f, 0.0f, 0.0f);
    if (entity) {
        const uint8* entityBytes =
            reinterpret_cast<const uint8*>(entity);
        const uint8* mat = *reinterpret_cast<uint8* const*>(
            entityBytes + 0x18);
        const uint8* posPtr = mat ? mat + 0x30 : entityBytes + 0x08;
        CVector entityPos;
        std::memcpy(&entityPos, posPtr, sizeof(entityPos));
        CVector offset(position.x - entityPos.x,
                       position.y - entityPos.y,
                       position.z - entityPos.z);
        if (!mat) {
            Placeable_AllocateMatrix(entity);
            mat = *reinterpret_cast<uint8* const*>(entityBytes + 0x18);
            SimpleTransform_UpdateMatrix(entityBytes + 0x08,
                                         const_cast<uint8*>(mat));
        }
        localPos = Multiply3x3(offset, mat);
        const uint8* rwObject = *reinterpret_cast<uint8* const*>(
            entityBytes + 0x20);
        if (!rwObject)
            return;
        const uint8* frame =
            *reinterpret_cast<uint8* const*>(rwObject + 0x08);
        matrix = reinterpret_cast<RwMatrixTag*>(
            const_cast<uint8*>(frame + 0x20));
    } else {
        matrix = FxMan_MatrixCreate(&g_fxMan);
        CreateMatFromVec(matrix, &position, &direction);
        ownedMatrix = matrix;
        if (!matrix)
            return;
    }
    if (flash) {
        FxSystem_c* system = FxMan_CreateFxSystem(
            &g_fxMan, AsName("gunflash"), AsV3d(&localPos), matrix, 0);
        if (system) {
            if (!entity)
                FxSys_CopyParentMatrix(system);
            FxSys_PlayAndKill(system);
        }
    }
    FxSystem_c* system = FxMan_CreateFxSystem(
        &g_fxMan, AsName("gunsmoke"), AsV3d(&localPos), matrix, 0);
    if (system) {
        if (!entity)
            FxSys_CopyParentMatrix(system);
        FxSys_PlayAndKill(system);
    }
    if (ownedMatrix)
        FxMan_MatrixDestroy(&g_fxMan, ownedMatrix);
}

// 0x436774. Builds a matrix whose up axis is the normalised
// direction; at = right x up, with the reference axis (0,-1,0),
// or (0,0,1) when direction is exactly (0,0,-1) (TERAMATI).
void Fx_c::CreateMatFromVec(RwMatrixTag* matrix, CVector* position,
                            CVector* direction) {
    float* m = reinterpret_cast<float*>(matrix);
    float ax = 0.0f, ay = -1.0f, az = 0.0f;
    if (direction->x == 0.0f && direction->y == 0.0f &&
        direction->z == -1.0f) {
        ay = 0.0f;
        az = 1.0f;
    }
    // Identity, preserving the pad/flags word at +0x0C with
    // 0x20003 OR-ed in (TERAMATI).
    uint32 flags;
    std::memcpy(&flags, m + 3, sizeof(flags));
    m[0] = 1.0f; m[1] = 0.0f; m[2] = 0.0f;
    flags |= 0x20003u;
    std::memcpy(m + 3, &flags, sizeof(flags));
    m[4] = 0.0f; m[5] = 1.0f; m[6] = 0.0f; m[7] = 0.0f;
    m[8] = 0.0f; m[9] = 0.0f; m[10] = 1.0f; m[11] = 0.0f;
    m[12] = position->x; m[13] = position->y; m[14] = position->z;
    m[15] = 0.0f;
    // up = direction, normalised in place.
    m[4] = direction->x; m[5] = direction->y; m[6] = direction->z;
    RwV3dNormalize(reinterpret_cast<RwV3d*>(m + 4),
                   reinterpret_cast<RwV3d*>(m + 4));
    CVector up(m[4], m[5], m[6]);
    // Component-wise as in the disassembly (0x436840..0x436868);
    // note this degenerates to a zero right vector for direction
    // (0,0,1) — only (0,0,-1) gets the alternate axis above.
    CVector right(az * up.z - ay * up.y, ay * up.x - ax * up.z,
                  ax * up.y - az * up.x);
    CVector at(right.y * up.z - right.z * up.y,
               right.z * up.x - right.x * up.z,
               right.x * up.y - right.y * up.x);
    m[0] = right.x; m[1] = right.y; m[2] = right.z;
    m[8] = at.x; m[9] = at.y; m[10] = at.z;
    RwMatrixUpdate(matrix);
}

// 0x4368A0. No null check on the created matrix (TERAMATI).
void Fx_c::TriggerTankFire(CVector& position, CVector& direction) {
    if (CameraDistSq(position) > 625.0f)
        return;
    RwMatrixTag* matrix = FxMan_MatrixCreate(&g_fxMan);
    CreateMatFromVec(matrix, &position, &direction);
    CVector origin(0.0f, 0.0f, 0.0f);
    FxSystem_c* system = FxMan_CreateFxSystem(
        &g_fxMan, AsName("tank_fire"), AsV3d(&origin), matrix, 0);
    if (system) {
        FxSys_CopyParentMatrix(system);
        FxSys_PlayAndKill(system);
    }
    FxMan_MatrixDestroy(&g_fxMan, matrix);
}

// 0x436B44
void Fx_c::SetFxQuality(FxQuality_e quality) { m_fxQuality = quality; }

// 0x436B4C
void Fx_c::CreateEntityFx(CEntity* entity, char* fxName,
                          RwV3d* position, RwMatrixTag* matrix) {
    FxSystem_c* system =
        FxMan_CreateFxSystem(&g_fxMan, fxName, position, matrix, 1);
    if (!system)
        return;
    EntityFx_c* item = new EntityFx_c;
    item->m_fxSystem = system;
    item->m_entity = entity;
    m_entityFxList.AddItem(item);
    FxSys_Play(system);
}

// 0x436BD0
void Fx_c::DestroyEntityFx(CEntity* entity) {
    ListItem_c* item = m_entityFxList.m_head;
    while (item) {
        ListItem_c* next = item->m_next;
        EntityFx_c* entityFx = static_cast<EntityFx_c*>(item);
        if (entityFx->m_entity == entity) {
            m_entityFxList.RemoveItem(item);
            FxSys_Kill(entityFx->m_fxSystem);
            entityFx->~EntityFx_c();
            operator delete(entityFx);
        }
        item = next;
    }
}
