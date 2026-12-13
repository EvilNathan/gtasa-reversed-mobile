// Host tests for Fx_c. No device, no game process. FxManager_c /
// FxSystem_c / List_c / FxPrtMult_c and other not-yet-reversed
// externals are strong recording stubs; already-reversed externals
// (CTimer statics, SurfaceInfos_c, CPlaceable, Multiply3x3,
// FindPlayer*) are weak stubs so the real objects win at link time
// when present.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Fx/Fx.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

// ---- recording state ----
struct CreatedSystem {
    std::string name;
    uint8 flag;
    FxSystem_c* system;
};
static std::vector<CreatedSystem> g_created;
static std::vector<FxSystem_c*> g_destroyed;
static std::vector<FxSystem_c*> g_played;
static std::vector<FxSystem_c*> g_killed;
static std::vector<FxSystem_c*> g_playAndKilled;
static std::vector<FxSystem_c*> g_copyParent;
static std::string g_project;
static int g_manInit = 0, g_manExit = 0, g_destroyAll = 0;
static int g_manUpdate = 0, g_manRender = 0;
static int g_nextSystem = 0x1000;

struct Particle {
    FxSystem_c* system;
    CVector pos, vel;
    float a, b, c, d;
    FxPrtMult_c mult;
};
static std::vector<Particle> g_particles;
static std::vector<std::pair<int, int>> g_enablePrim;
static int g_shadowCalls = 0;
static uint32 g_lastShadowLife = 0;
static int g_bulletFx = 0;
static uint8 g_blood = 1;

// ---- strong stubs: not yet reversed ----
extern uint8 StubFxManStorage[] asm("g_fxMan");
uint8 StubFxManStorage[0x100] = {};
uint8 TheCamera[0x100] = {};
struct RwTexture;
RwTexture* gpBloodPoolTex = reinterpret_cast<RwTexture*>(0xB100D);


#define ASM_STUB(ret, name, mangled, params) \
    ret name params asm(mangled);            \
    ret name params

ASM_STUB(void, StubManInit, "_ZN11FxManager_c4InitEv", (void*)) {
    ++g_manInit;
}
ASM_STUB(void, StubManLoad, "_ZN11FxManager_c13LoadFxProjectEPc",
         (void*, char* name)) {
    g_project = name;
}
ASM_STUB(void, StubManWind, "_ZN11FxManager_c11SetWindDataEP5RwV3dPf",
         (void*, RwV3d* dir, float* wind)) {
    CHECK(dir != nullptr);
    CHECK(wind != nullptr);
}
ASM_STUB(FxSystem_c*, StubManCreate,
         "_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh",
         (void*, char* name, RwV3d*, RwMatrixTag*, uint8 flag)) {
    FxSystem_c* system =
        reinterpret_cast<FxSystem_c*>(static_cast<uintptr_t>(
            g_nextSystem += 0x10));
    g_created.push_back({name, flag, system});
    return system;
}
ASM_STUB(void, StubManDestroy,
         "_ZN11FxManager_c15DestroyFxSystemEP10FxSystem_c",
         (void*, FxSystem_c* system)) {
    g_destroyed.push_back(system);
}
ASM_STUB(void, StubManUpdate, "_ZN11FxManager_c6UpdateEP8RwCameraf",
         (void*, RwCamera*, float)) {
    ++g_manUpdate;
}
ASM_STUB(void, StubManRender, "_ZN11FxManager_c6RenderEP8RwCamerah",
         (void*, RwCamera*, uint8)) {
    ++g_manRender;
}
ASM_STUB(void, StubManDestroyAll,
         "_ZN11FxManager_c19DestroyAllFxSystemsEv", (void*)) {
    ++g_destroyAll;
}
ASM_STUB(void, StubManExit, "_ZN11FxManager_c4ExitEv", (void*)) {
    ++g_manExit;
}
static float g_fakeMatrix[16] = {};
ASM_STUB(RwMatrixTag*, StubManMatrixCreate,
         "_ZN11FxManager_c16FxRwMatrixCreateEv", (void*)) {
    return reinterpret_cast<RwMatrixTag*>(g_fakeMatrix);
}
static int g_matrixDestroy = 0;
ASM_STUB(void, StubManMatrixDestroy,
         "_ZN11FxManager_c17FxRwMatrixDestroyEP11RwMatrixTag",
         (void*, RwMatrixTag*)) {
    ++g_matrixDestroy;
}
ASM_STUB(void, StubAddParticle,
         "_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh",
         (FxSystem_c* system, RwV3d* pos, RwV3d* vel, float a,
          FxPrtMult_c* mult, float b, float c, float d, uint8)) {
    Particle p;
    p.system = system;
    std::memcpy(static_cast<void*>(&p.pos), pos, sizeof(p.pos));
    std::memcpy(static_cast<void*>(&p.vel), vel, sizeof(p.vel));
    p.a = a; p.b = b; p.c = c; p.d = d; p.mult = *mult;
    g_particles.push_back(p);
}
ASM_STUB(void, StubEnablePrim, "_ZN10FxSystem_c10EnablePrimEih",
         (FxSystem_c*, int32 prim, uint8 enable)) {
    g_enablePrim.push_back({prim, enable});
}
ASM_STUB(void, StubPlay, "_ZN10FxSystem_c4PlayEv",
         (FxSystem_c* system)) {
    g_played.push_back(system);
}
ASM_STUB(void, StubKill, "_ZN10FxSystem_c4KillEv",
         (FxSystem_c* system)) {
    g_killed.push_back(system);
}
ASM_STUB(void, StubPlayAndKill, "_ZN10FxSystem_c11PlayAndKillEv",
         (FxSystem_c* system)) {
    g_playAndKilled.push_back(system);
}
ASM_STUB(void, StubCopyParent, "_ZN10FxSystem_c16CopyParentMatrixEv",
         (FxSystem_c* system)) {
    g_copyParent.push_back(system);
}
ASM_STUB(uint8, StubBlood, "_ZN13CLocalisation5BloodEv", ()) {
    return g_blood;
}
ASM_STUB(void, StubShadow,
         "_ZN8CShadows18AddPermanentShadowEhP9RwTextureP7CVectorffffshhhfjf",
         (uint8, RwTexture*, CVector*, float, float, float, float,
          int16, uint8, uint8, uint8, float, uint32 life, float)) {
    ++g_shadowCalls;
    g_lastShadowLife = life;
}
ASM_STUB(float, StubNormalize, "_Z14RwV3dNormalizeP5RwV3dPKS_",
         (RwV3d* out, const RwV3d* in)) {
    float v[3];
    std::memcpy(v, in, sizeof(v));
    float len = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (len > 0.0f) {
        v[0] /= len; v[1] /= len; v[2] /= len;
    }
    std::memcpy(out, v, sizeof(v));
    return len;
}
ASM_STUB(RwMatrixTag*, StubMatrixUpdate, "_Z14RwMatrixUpdateP11RwMatrixTag",
         (RwMatrixTag* mat)) {
    return mat;
}

// CWeather statics via asm-labelled variables.
extern float StubWindDir[3] asm("_ZN8CWeather7WindDirE");
float StubWindDir[3] = {1.0f, 0.0f, 0.0f};
extern float StubWind asm("_ZN8CWeather4WindE");
float StubWind = 0.5f;

// List_c / ListItem_c: minimal real list for traversal tests.
ListItem_c::ListItem_c() : m_prev(nullptr), m_next(nullptr) {}
ListItem_c::~ListItem_c() {}
List_c::List_c() : m_head(nullptr), m_tail(nullptr), m_numItems(0) {}
List_c::~List_c() {}
int32 List_c::AddItem(ListItem_c* item) {
    item->m_prev = nullptr;
    item->m_next = m_head;
    if (m_head)
        m_head->m_prev = item;
    else
        m_tail = item;
    m_head = item;
    return ++m_numItems;
}
int32 List_c::RemoveItem(ListItem_c* item) {
    if (item->m_prev)
        item->m_prev->m_next = item->m_next;
    else
        m_head = item->m_next;
    if (item->m_next)
        item->m_next->m_prev = item->m_prev;
    else
        m_tail = item->m_prev;
    return --m_numItems;
}

FxPrtMult_c::FxPrtMult_c()
    : m_red(1), m_green(1), m_blue(1), m_alpha(1), m_size(1),
      m_rot(0), m_life(1) {}
FxPrtMult_c::FxPrtMult_c(float r, float g, float b, float a, float s,
                         float rot, float life)
    : m_red(r), m_green(g), m_blue(b), m_alpha(a), m_size(s),
      m_rot(rot), m_life(life) {}

// ---- weak stubs: already reversed elsewhere ----
__attribute__((weak)) extern uint32 StubFrameCounter
    asm("_ZN6CTimer14m_FrameCounterE");
__attribute__((weak)) uint32 StubFrameCounter = 0;
__attribute__((weak)) extern float StubTimeStep
    asm("_ZN6CTimer12ms_fTimeStepE");
__attribute__((weak)) float StubTimeStep = 1.0f;
__attribute__((weak)) extern uint8 StubSurfaceInfos[]
    asm("g_surfaceInfos");
__attribute__((weak)) uint8 StubSurfaceInfos[16] = {};
#define ASM_WEAK_STUB(ret, name, mangled, params) \
    ret name params asm(mangled);                 \
    __attribute__((weak)) ret name params
ASM_WEAK_STUB(int32, StubGetBulletFx,
              "_ZN14SurfaceInfos_c11GetBulletFxEj", (void*, uint32)) {
    return g_bulletFx;
}
ASM_WEAK_STUB(void, StubAllocateMatrix,
              "_ZN10CPlaceable14AllocateMatrixEv", (void*)) {}
ASM_WEAK_STUB(void, StubUpdateMatrix,
              "_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix",
              (const void*, void*)) {}
ASM_WEAK_STUB(CVector, StubMultiply3x3,
              "_Z11Multiply3x3RK7CVectorRK7CMatrix",
              (const CVector& vec, const void*)) {
    return vec;
}
class CPed;
static void* g_playerPed = nullptr;
static void* g_playerVehicle = nullptr;
__attribute__((weak)) CPed* FindPlayerPed(int32) {
    return static_cast<CPed*>(g_playerPed);
}
__attribute__((weak)) CVehicle* FindPlayerVehicle(int32, bool) {
    return static_cast<CVehicle*>(g_playerVehicle);
}

static void ResetRecords() {
    g_created.clear();
    g_destroyed.clear();
    g_played.clear();
    g_killed.clear();
    g_playAndKilled.clear();
    g_copyParent.clear();
    g_particles.clear();
    g_enablePrim.clear();
}

int main() {
    std::srand(12345);
    // TheCamera at origin, no matrix.
    std::memset(TheCamera, 0, sizeof(TheCamera));

    // Init: manager init, project load, 17 static systems in order.
    CHECK(g_fx.Init());
    CHECK(g_manInit == 1);
    CHECK(g_project == "models\\effects.fxp");
    CHECK(g_created.size() == 17);
    CHECK(g_created[0].name == "prt_blood" && g_created[0].flag == 1);
    CHECK(g_created[9].name == "prt_smokeII_3_expand");
    CHECK(g_created[16].name == "prt_glass");
    CHECK(g_fx.m_fxSysBlood == g_created[0].system);
    CHECK(g_fx.m_fxSysGlass == g_created[16].system);
    CHECK(g_fx.m_randomizer == 0);
    g_fx.SetFxQuality(FX_QUALITY_HIGH);
    CHECK(g_fx.GetFxQuality() == FX_QUALITY_HIGH);
    g_fx.Update(nullptr, 1.0f);
    g_fx.Render(nullptr, 0);
    CHECK(g_manUpdate == 1 && g_manRender == 1);
    g_fx.InitEntitySystems(); // empty, must not crash

    CVector pos(1.0f, 2.0f, 3.0f), dir(0.0f, 0.0f, 1.0f);

    // AddBlood: 2 particles into blood system; pool shadow appears
    // on slots 2 and 5 of the randomizer cycle.
    ResetRecords();
    g_fx.m_randomizer = 0;
    g_fx.AddBlood(pos, dir, 2, 0.9f);
    CHECK(g_particles.size() == 2);
    CHECK(g_particles[0].system == g_fx.m_fxSysBlood);
    CHECK(Near(g_particles[0].mult.m_red, 0.5f));
    CHECK(Near(g_particles[0].c, 0.9f));
    CHECK(g_fx.m_randomizer == 1);
    CHECK(g_shadowCalls == 0);
    for (int i = 0; i < 7; ++i)
        g_fx.AddBlood(pos, dir, 0, 0.9f);
    CHECK(g_shadowCalls == 2); // slots 2 and 5
    CHECK(g_lastShadowLife >= 2000 && g_lastShadowLife < 6100);
    g_blood = 0;
    ResetRecords();
    g_fx.AddBlood(pos, dir, 3, 0.9f);
    CHECK(g_particles.empty());
    g_blood = 1;
    CVector far(100.0f, 0.0f, 0.0f);
    g_fx.AddBlood(far, dir, 3, 0.9f);
    CHECK(g_particles.empty());

    // AddWood quirk: blood system.
    ResetRecords();
    g_fx.AddWood(pos, dir, 3, 0.8f);
    CHECK(g_particles.size() == 3);
    CHECK(g_particles[0].system == g_fx.m_fxSysBlood);

    // AddSparks: type selects spark vs spark2; far culling.
    ResetRecords();
    g_fx.AddSparks(pos, dir, 2.0f, 4, CVector(0, 0, 0), 1, 0.4f, 1.0f);
    CHECK(g_particles.size() == 4);
    CHECK(g_particles[0].system == g_fx.m_fxSysSpark);
    CHECK(Near(g_particles[0].a, 0.05f)); // t=1
    ResetRecords();
    g_fx.AddSparks(pos, dir, 2.0f, 1, CVector(0, 0, 0), 0, 0.4f, 1.0f);
    CHECK(g_particles[0].system == g_fx.m_fxSysSpark2);
    ResetRecords();
    CVector veryFar(200.0f, 0.0f, 0.0f);
    g_fx.AddSparks(veryFar, dir, 2.0f, 4, CVector(0, 0, 0), 1, 0.4f,
                   1.0f);
    CHECK(g_particles.empty());

    // Tyre burst + punch: smoke2, fixed times.
    ResetRecords();
    g_fx.AddTyreBurst(pos, dir);
    CHECK(g_particles.size() == 4);
    CHECK(g_particles[3].system == g_fx.m_fxSysSmoke2);
    CHECK(Near(g_particles[3].a, 0.15f));
    ResetRecords();
    g_fx.AddPunchImpact(pos, dir, 99);
    CHECK(g_particles.size() == 2);

    // Bullet impact dispatch.
    ResetRecords();
    g_bulletFx = 1;
    g_fx.AddBulletImpact(pos, dir, 0, 2, 0.7f);
    CHECK(g_particles.size() == 4); // 2 sparks + 2 smoke
    ResetRecords();
    g_bulletFx = 4;
    g_fx.AddBulletImpact(pos, dir, 0, 2, 0.7f);
    CHECK(g_particles.size() == 4);
    CHECK(g_particles[0].system == g_fx.m_fxSysSand);
    CHECK(Near(g_particles[0].mult.m_red, 0.6f));
    ResetRecords();
    g_bulletFx = 3;
    g_fx.AddBulletImpact(pos, dir, 0, 4, 0.7f);
    CHECK(g_particles.size() == 2); // wood count halved
    ResetRecords();
    g_bulletFx = 0;
    g_fx.AddBulletImpact(pos, dir, 0, 4, 0.7f);
    CHECK(g_particles.empty());

    // Debris: prim cycling; glass system.
    ResetRecords();
    RwRGBA colour{255, 128, 0, 255};
    g_fx.AddDebris(pos, colour, 2.0f, 2);
    CHECK(g_particles.size() == 2);
    CHECK(g_particles[0].system == g_fx.m_fxSysDebris);
    CHECK(Near(g_particles[0].mult.m_red, 1.0f));
    CHECK(Near(g_particles[0].c, 2.0f)); // scale as brightness
    CHECK(g_enablePrim.size() == 10);
    CHECK(g_enablePrim[4].first == 0 && g_enablePrim[4].second == 1);
    CHECK(g_enablePrim[9].first == 1 && g_enablePrim[9].second == 1);
    ResetRecords();
    g_fx.AddGlass(pos, colour, 1.0f, 1);
    CHECK(g_particles[0].system == g_fx.m_fxSysGlass);

    // Wheel effects with a fake vehicle buffer.
    static uint8 vehicleBuf[0x800] = {};
    CVehicle* vehicle = reinterpret_cast<CVehicle*>(vehicleBuf);
    CVector moveSpeed(0.0f, 1.0f, 0.0f);
    std::memcpy(vehicleBuf + 0x68, &moveSpeed, sizeof(moveSpeed));
    void* driver = reinterpret_cast<void*>(0xD21E);
    std::memcpy(vehicleBuf + 0x5A0, &driver, sizeof(driver));
    g_playerPed = driver;
    g_playerVehicle = vehicleBuf;
    StubFrameCounter = 0;
    ResetRecords();
    g_fx.AddWheelGrass(vehicle, CVector(0, 0, 0), 0, 0.9f);
    CHECK(g_particles.size() == 3);
    CHECK(g_particles[0].system == g_fx.m_fxSysWheelDirt);
    CHECK(Near(g_particles[0].mult.m_red, 0.09f));
    g_playerPed = nullptr;
    ResetRecords();
    g_fx.AddWheelGrass(vehicle, CVector(0, 0, 0), 0, 0.9f);
    CHECK(g_particles.empty()); // driver is not a player ped
    g_playerPed = driver;

    // Wheel spray: boat splash system.
    ResetRecords();
    g_fx.AddWheelSpray(vehicle, CVector(0, 0, 0), 1, 0, 0.9f);
    CHECK(!g_particles.empty());
    CHECK(g_particles[0].system == g_fx.m_fxSysBoatSplash);
    CHECK(Near(g_particles[0].mult.m_alpha, 0.3f)); // 0.15*1+0.15

    // Sand/dust quality gate: LOW culls 7 of 8 frames away from
    // the player vehicle; here player vehicle exists and dist=0,
    // so only the frame&3 test applies.
    g_fx.SetFxQuality(FX_QUALITY_LOW);
    StubFrameCounter = 1;
    ResetRecords();
    g_fx.AddWheelSand(vehicle, CVector(0, 0, 0), 1, 0.9f);
    CHECK(g_particles.empty());
    StubFrameCounter = 4;
    g_fx.AddWheelSand(vehicle, CVector(0, 0, 0), 1, 0.9f);
    CHECK(!g_particles.empty());
    CHECK(g_particles[0].system == g_fx.m_fxSysSand);
    ResetRecords();
    g_fx.AddWheelDust(vehicle, CVector(0, 0, 0), 1, 0.9f);
    CHECK(!g_particles.empty());
    CHECK(g_particles[0].system == g_fx.m_fxSysSand); // quirk
    CHECK(Near(g_particles[0].mult.m_red, 0.51f));
    StubFrameCounter = 0;

    // Triggers.
    ResetRecords();
    g_fx.TriggerWaterHydrant(pos);
    CHECK(g_created.size() == 1);
    CHECK(g_created[0].name == "water_hydrant");
    CHECK(g_created[0].flag == 0);
    CHECK(g_playAndKilled.size() == 1);
    ResetRecords();
    g_fx.TriggerFootSplash(far);
    CHECK(g_created.empty());

    // CreateMatFromVec: direction (1,0,0) -> up=x, right=-y, at=z.
    float mat[16] = {};
    mat[3] = 0x1.0p-149f; // flags word bit pattern preserved+OR
    CVector matPos(5.0f, 6.0f, 7.0f), matDir(1.0f, 0.0f, 0.0f);
    g_fx.CreateMatFromVec(reinterpret_cast<RwMatrixTag*>(mat),
                          &matPos, &matDir);
    CHECK(Near(mat[4], 1.0f) && Near(mat[5], 0.0f));
    CHECK(Near(mat[0], 0.0f) && Near(mat[1], -1.0f));
    CHECK(Near(mat[8], 0.0f) && Near(mat[10], 1.0f));
    CHECK(Near(mat[12], 5.0f) && Near(mat[14], 7.0f));
    uint32 flags;
    std::memcpy(&flags, &mat[3], sizeof(flags));
    CHECK((flags & 0x20003u) == 0x20003u);
    // Direction (0,0,-1) alternate axis.
    CVector downDir(0.0f, 0.0f, -1.0f);
    g_fx.CreateMatFromVec(reinterpret_cast<RwMatrixTag*>(mat),
                          &matPos, &downDir);
    CHECK(Near(mat[6], -1.0f));
    CHECK(Near(mat[0], -1.0f));
    CHECK(Near(mat[9], -1.0f));

    // Gunshot without entity: gunflash+gunsmoke, copy parent.
    ResetRecords();
    g_matrixDestroy = 0;
    g_fx.TriggerGunshot(nullptr, pos, dir, true);
    CHECK(g_created.size() == 2);
    CHECK(g_created[0].name == "gunflash");
    CHECK(g_created[1].name == "gunsmoke");
    CHECK(g_copyParent.size() == 2);
    CHECK(g_matrixDestroy == 1);
    ResetRecords();
    g_fx.TriggerTankFire(pos, dir);
    CHECK(g_created.size() == 1 && g_created[0].name == "tank_fire");

    // Entity FX list lifecycle.
    ResetRecords();
    static uint8 entityBuf[0x40] = {};
    CEntity* entity = reinterpret_cast<CEntity*>(entityBuf);
    char fxName[] = "test_fx";
    g_fx.CreateEntityFx(entity, fxName, nullptr, nullptr);
    CHECK(g_created.size() == 1 && g_created[0].flag == 1);
    CHECK(g_played.size() == 1);
    CHECK(g_fx.m_entityFxList.m_numItems == 1);
    g_fx.DestroyEntityFx(entity);
    CHECK(g_killed.size() == 1);
    CHECK(g_fx.m_entityFxList.m_numItems == 0);
    // Exit drains remaining entity fx via DestroyFxSystem.
    g_fx.CreateEntityFx(entity, fxName, nullptr, nullptr);
    ResetRecords();
    g_fx.Exit();
    CHECK(g_destroyed.size() == 18); // 1 entity + 17 static
    CHECK(g_manExit == 1);
    CHECK(g_fx.m_entityFxList.m_numItems == 0);

    // Reset recreates static systems without clearing entity list.
    ResetRecords();
    g_fx.Reset();
    CHECK(g_destroyAll == 1);
    CHECK(g_created.size() == 17);

    if (failures == 0)
        std::printf("test_fx: all checks passed\n");
    return failures ? 1 : 0;
}
