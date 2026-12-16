// Host tests for CSetPiece (reversed, NOT verified on device).
// Recording fakes for every external: stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), the unmapped FindPlayer* are strong. No global
// new/delete, libc/libm/std:: or vtable/typeinfo stubs; the
// class operator-new fakes are the reversed pool allocators,
// and vehicle/ped vptrs point at a local fake vtable (never
// asserted). CTaskComplexBeCop's vtable stays a weak extern in
// the source, so it links as null here.
#undef NDEBUG
#include "../source/game/Control/SetPiece.h"
#include "../source/game/Collision/ColPrimitives.h"
#include "../source/game/Vehicles/CarAI.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.0001f)

namespace {
template <typename T>
T Get(const void* p, int offset) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + offset, sizeof(T));
    return v;
}
template <typename T>
void Put(void* p, int offset, T v) {
    std::memcpy(static_cast<char*>(p) + offset, &v, sizeof(T));
}

alignas(16) char g_playerPed[0x800];
alignas(16) char g_playerData[0x100];
alignas(16) char g_wanted[0x100];
alignas(16) char g_intelligence[0x100];
alignas(16) char g_modelInfo[0x100];
alignas(16) char g_colModel[0x100];
void* g_fakeVtable[64];

CVector g_playerCoors{0, 0, 0};
CVector g_playerSpeed{0, 0, 0};
int g_coorsCalls = 0, g_speedCalls = 0;
void* g_playerVehicle = nullptr;
int32 g_mi = 596;
bool g_hit = true;
float g_hitZ = 10.0f;
float g_height = 1.5f;
float g_groundZ = 7.0f;
std::vector<int> g_collideQueue;
std::vector<void*> g_allocs;
std::vector<std::size_t> g_allocSizes;
std::vector<void*> g_added, g_removed, g_deleted, g_occupants;
std::vector<void*> g_lawStateCars;
std::vector<int> g_lawStates;
struct VerticalCall {
    CVector pos;
    float distZ;
    bool flags[6];
};
std::vector<VerticalCall> g_vertical;
struct CollideCall {
    CVector pos;
    float radius;
    bool dist2D;
    int16 maxCount;
    void** entities;
    bool flags[5];
};
std::vector<CollideCall> g_collide;
struct GoToCall {
    void* self;
    int32 moveState;
    CVector target;
    float radius, slowDown;
    bool overShoot, stopExactly;
};
std::vector<GoToCall> g_goTo;
struct WanderCall {
    void* self;
    int32 moveState;
    int dir;
    bool sensibly;
    float radius;
};
std::vector<WanderCall> g_wander;
struct SetTaskCall {
    void* manager;
    void* task;
    int32 slot;
    bool keep;
};
std::vector<SetTaskCall> g_setTask;
std::vector<CVector2D> g_groundProbes;
int g_carCtorCalls = 0, g_pedCtorCalls = 0;

void FakeDelete(void* p) { g_deleted.push_back(p); }
float FakeHeight(void*) { return g_height; }

void* FakeAlloc(std::size_t size, uint8 fill) {
    void* p = std::malloc(size);
    std::memset(p, fill, size);
    g_allocs.push_back(p);
    g_allocSizes.push_back(size);
    return p;
}
void SetupEntity(void* p) {
    Put<void*>(p, 0, g_fakeVtable);
    void* mat = std::calloc(1, 0x40);
    Put<void*>(p, 0x18, mat);
}

void Reset() {
    std::memset(g_playerPed, 0, sizeof(g_playerPed));
    std::memset(g_playerData, 0, sizeof(g_playerData));
    std::memset(g_wanted, 0, sizeof(g_wanted));
    std::memset(g_intelligence, 0, sizeof(g_intelligence));
    std::memset(g_modelInfo, 0, sizeof(g_modelInfo));
    std::memset(g_colModel, 0, sizeof(g_colModel));
    for (void*& s : g_fakeVtable)
        s = nullptr;
    g_fakeVtable[1] = reinterpret_cast<void*>(&FakeDelete);
    g_fakeVtable[54] = reinterpret_cast<void*>(&FakeHeight);
    Put<void*>(g_playerPed, 0x540, g_playerData);
    Put<void*>(g_playerData, 0, g_wanted);
    Put<int32>(g_wanted, 0x2C, 1);
    Put<void*>(g_colModel, 0x24, nullptr); // overwritten below
    Put<float>(g_colModel, 0x24, 2.5f);
    Put<void*>(g_modelInfo, 0x30, g_colModel);
    g_playerCoors = CVector(0, 0, 0);
    g_playerSpeed = CVector(0, 0, 0);
    g_coorsCalls = g_speedCalls = 0;
    g_playerVehicle = nullptr;
    g_mi = 596;
    g_hit = true;
    g_hitZ = 10.0f;
    g_height = 1.5f;
    g_groundZ = 7.0f;
    g_collideQueue.clear();
    g_allocs.clear();
    g_allocSizes.clear();
    g_added.clear();
    g_removed.clear();
    g_deleted.clear();
    g_occupants.clear();
    g_lawStateCars.clear();
    g_lawStates.clear();
    g_vertical.clear();
    g_collide.clear();
    g_goTo.clear();
    g_wander.clear();
    g_setTask.clear();
    g_groundProbes.clear();
    g_carCtorCalls = g_pedCtorCalls = 0;
}

// Area [-100,100]^2, Gen1 (10,0) Helper1 (10,10),
// Gen2 (-10,0) Helper2 (-10,10); fixed point is value * 4.
CSetPiece MakePiece(uint8 type) {
    CSetPiece p{};
    p.LastActivationTime = 0;
    p.iActivationAreaMinX = -400;
    p.iActivationAreaMinY = -400;
    p.iActivationAreaMaxX = 400;
    p.iActivationAreaMaxY = 400;
    p.iGenerationCoors1X = 40;
    p.iGenerationCoors1Y = 0;
    p.iGenerationCoors2X = -40;
    p.iGenerationCoors2Y = 0;
    p.iHelperPoint1X = 40;
    p.iHelperPoint1Y = 40;
    p.iHelperPoint2X = -40;
    p.iHelperPoint2Y = 40;
    p.Type = type;
    return p;
}
void SetWanted(int32 level) { Put<int32>(g_wanted, 0x2C, level); }
} // namespace

// ---- strong stubs: FindPlayer* (unmapped) ----
CVector FindPlayerCoors(int32) asm("_Z15FindPlayerCoorsi");
CVector FindPlayerCoors(int32 player) {
    CHECK(player == -1);
    g_coorsCalls++;
    return g_playerCoors;
}
CVector FindPlayerSpeed(int32) asm("_Z15FindPlayerSpeedi");
CVector FindPlayerSpeed(int32 player) {
    CHECK(player == -1);
    g_speedCalls++;
    return g_playerSpeed;
}
extern "C" {
void* FindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* FindPlayerPed(int32 player) {
    CHECK(player == -1);
    return g_playerPed;
}
void* FindPlayerVehicle(int32, bool) asm("_Z17FindPlayerVehicleib");
void* FindPlayerVehicle(int32 player, bool a) {
    CHECK(player == -1);
    CHECK(a == false);
    return g_playerVehicle;
}
} // extern "C"

// ---- weak stubs: already reversed ----
extern "C" {
__attribute__((weak)) uint32 timerNow
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
__attribute__((weak)) extern const float goToRadius
    asm("_ZN34CTaskComplexGoToPointAndStandStill16ms_fTarget"
        "RadiusE") = 0.5f;
__attribute__((weak)) extern const float goToSlowDown
    asm("_ZN34CTaskComplexGoToPointAndStandStill20ms_fSlowDown"
        "DistanceE") = 2.0f;
__attribute__((weak)) extern const float wanderRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE") = 0.5f;
__attribute__((weak)) void* modelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

__attribute__((weak)) int32 StubGetDefaultCopCarModel(uint32)
    asm("_ZN10CStreaming21GetDefaultCopCarModelEj");
__attribute__((weak)) int32 StubGetDefaultCopCarModel(uint32 flags) {
    CHECK(flags == 1);
    return g_mi;
}
__attribute__((weak)) void* StubVehicleNew(std::size_t)
    asm("_ZN8CVehiclenwEm");
__attribute__((weak)) void* StubVehicleNew(std::size_t size) {
    return FakeAlloc(size, 0xAA);
}
__attribute__((weak)) void StubAutomobileCtor(void*, int32, uint8,
                                              uint8)
    asm("_ZN11CAutomobileC1Eihh");
__attribute__((weak)) void StubAutomobileCtor(void* self, int32 model,
                                              uint8 a, uint8 b) {
    g_carCtorCalls++;
    CHECK(model == g_mi);
    CHECK(a == 1 && b == 1);
    SetupEntity(self);
    Put<int16>(self, 0x32, 10);       // m_nModelIndex
    Put<uint8>(self, 0x5A, 0xE2);     // status 28, type 2
    Put<int8>(self, 0x4EB, 0x55);     // TempAction sentinel
    modelInfoPtrs[10] = g_modelInfo;
}
__attribute__((weak)) void StubChangeLawEnforcerState(void*, uint8)
    asm("_ZN8CVehicle22ChangeLawEnforcerStateEh");
__attribute__((weak)) void StubChangeLawEnforcerState(void* self,
                                                      uint8 state) {
    g_lawStateCars.push_back(self);
    g_lawStates.push_back(state);
}
__attribute__((weak)) void* StubPedNew(std::size_t)
    asm("_ZN4CPednwEm");
__attribute__((weak)) void* StubPedNew(std::size_t size) {
    return FakeAlloc(size, 0xAA);
}
__attribute__((weak)) void StubCopPedCtor(void*, int32)
    asm("_ZN7CCopPedC1E8eCopType");
__attribute__((weak)) void StubCopPedCtor(void* self, int32 type) {
    g_pedCtorCalls++;
    CHECK(type == 0);
    SetupEntity(self);
    Put<void*>(self, 0x538, g_intelligence);
    Put<uint64>(self, 0x584, 0);
}
__attribute__((weak)) void StubWorldAdd(void*)
    asm("_ZN6CWorld3AddEP7CEntity");
__attribute__((weak)) void StubWorldAdd(void* e) {
    g_added.push_back(e);
}
__attribute__((weak)) void StubWorldRemove(void*)
    asm("_ZN6CWorld6RemoveEP7CEntity");
__attribute__((weak)) void StubWorldRemove(void* e) {
    g_removed.push_back(e);
}
__attribute__((weak)) bool StubProcessVerticalLine(
    const CVector&, float, CColPoint&, void*&, bool, bool, bool,
    bool, bool, bool, void*)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPoint"
        "RP7CEntitybbbbbbP15CStoredCollPoly");
__attribute__((weak)) bool StubProcessVerticalLine(
    const CVector& pos, float distZ, CColPoint& colPoint,
    void*& entity, bool b, bool v, bool p, bool o, bool d,
    bool s, void* stored) {
    VerticalCall c;
    c.pos = pos;
    c.distZ = distZ;
    c.flags[0] = b; c.flags[1] = v; c.flags[2] = p;
    c.flags[3] = o; c.flags[4] = d; c.flags[5] = s;
    g_vertical.push_back(c);
    CHECK(stored == nullptr);
    entity = nullptr;
    colPoint.m_vecPosition.z = g_hitZ;
    return g_hit;
}
__attribute__((weak)) void StubFindObjectsKindaColliding(
    const CVector&, float, bool, int16*, int16, void**, bool, bool,
    bool, bool, bool)
    asm("_ZN6CWorld25FindObjectsKindaCollidingERK7CVectorfbPss"
        "PP7CEntitybbbbb");
__attribute__((weak)) void StubFindObjectsKindaColliding(
    const CVector& pos, float radius, bool dist2D, int16* count,
    int16 maxCount, void** entities, bool b, bool v, bool p,
    bool o, bool d) {
    CollideCall c;
    c.pos = pos;
    c.radius = radius;
    c.dist2D = dist2D;
    c.maxCount = maxCount;
    c.entities = entities;
    c.flags[0] = b; c.flags[1] = v; c.flags[2] = p;
    c.flags[3] = o; c.flags[4] = d;
    g_collide.push_back(c);
    *count = g_collideQueue.empty() ? 0 : g_collideQueue.front();
    if (!g_collideQueue.empty())
        g_collideQueue.erase(g_collideQueue.begin());
}
__attribute__((weak)) float StubFindGroundZForCoord(float, float)
    asm("_ZN6CWorld19FindGroundZForCoordEff");
__attribute__((weak)) float StubFindGroundZForCoord(float x, float y) {
    g_groundProbes.push_back(CVector2D(x, y));
    return g_groundZ;
}
__attribute__((weak)) void StubVectorNormalise(CVector*)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubVectorNormalise(CVector* v) {
    float len = std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (len <= 0) {
        v->x = 1.0f;
        return;
    }
    v->x /= len;
    v->y /= len;
    v->z /= len;
}
__attribute__((weak)) void* StubTaskNew(std::size_t)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    return FakeAlloc(size, 0xAA);
}
__attribute__((weak)) void StubGoToCtor(void*, int32, const CVector&,
                                        float, float, bool, bool)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVector"
        "ffbb");
__attribute__((weak)) void StubGoToCtor(void* self, int32 moveState,
                                        const CVector& target,
                                        float radius, float slowDown,
                                        bool overShoot,
                                        bool stopExactly) {
    g_goTo.push_back({self, moveState, target, radius, slowDown,
                      overShoot, stopExactly});
}
__attribute__((weak)) void StubWanderCtor(void*, int32, uint8, bool,
                                          float)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
__attribute__((weak)) void StubWanderCtor(void* self, int32 moveState,
                                          uint8 dir, bool sensibly,
                                          float radius) {
    g_wander.push_back({self, moveState, dir, sensibly, radius});
}
__attribute__((weak)) void StubSetTask(void*, void*, int32, bool)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
__attribute__((weak)) void StubSetTask(void* manager, void* task,
                                       int32 slot, bool keep) {
    g_setTask.push_back({manager, task, slot, keep});
}
} // extern "C"

__attribute__((weak)) void
CCarAI::AddPoliceCarOccupants(CVehicle* vehicle, bool always) {
    CHECK(always == false);
    g_occupants.push_back(vehicle);
}

int main() {
    // Cooldown: exactly LastActivationTime + 40000 still blocked
    // (unsigned <=), +1 proceeds. Type 0 / outside area: no spawn.
    Reset();
    timerNow = 41000;
    CSetPiece piece = MakePiece(1);
    piece.LastActivationTime = 1000;
    piece.Update();
    CHECK(g_coorsCalls == 0);
    timerNow = 41001;
    piece.Type = 0;
    piece.Update();
    CHECK(g_coorsCalls == 1);
    CHECK(g_allocs.empty());
    Reset();
    timerNow = 5000;
    piece = MakePiece(1);
    g_playerCoors = CVector(100.1f, 0, 0);
    piece.Update();
    CHECK(g_allocs.empty());
    g_playerCoors = CVector(100.0f, -100.0f, 0); // edges inclusive
    piece.Update();
    CHECK(g_occupants.size() == 2);

    // Type 1: two alley cars.
    Reset();
    timerNow = 5000;
    piece = MakePiece(1);
    piece.Update();
    CHECK(g_allocSizes.size() == 2);
    CHECK(g_allocSizes[0] == 0xBC8 && g_allocSizes[1] == 0xBC8);
    CHECK(g_added.size() == 2 && g_occupants.size() == 2);
    CHECK(g_lawStates.size() == 2 && g_lawStates[0] == 1);
    CHECK(piece.LastActivationTime == 5000);
    void* car = g_added[0];
    CHECK(Get<uint8>(car, 0x5A) == 0x1A); // status 3, type kept
    CHECK(Get<uint8>(car, 0x500) == 4);   // CruiseSpeed
    CHECK_F(Get<float>(car, 0x4F8), 4.0f);
    CHECK(Get<int8>(car, 0x4E9) == 1);    // DrivingMode
    CHECK(Get<int8>(car, 0x4EA) == 0x18); // Mission
    CHECK(Get<int8>(car, 0x4EB) == 0x55); // TempAction untouched
    CHECK_F(Get<float>(car, 0x51C), 10.0f);
    CHECK_F(Get<float>(car, 0x520), 10.0f);
    CHECK(Get<uint32>(car, 0x524) == 0);
    CHECK(Get<uint32>(car, 0x658) == 30000);
    void* mat = Get<void*>(car, 0x18);
    CHECK_F(Get<float>(mat, 0x30), 10.0f);
    CHECK_F(Get<float>(mat, 0x34), 0.0f);
    CHECK_F(Get<float>(mat, 0x38), 11.5f); // hit 10 + height 1.5
    // Direction Gen1->Helper1 is +Y: forward (0,1,0), right (1,0,0)
    CHECK_F(Get<float>(mat, 0x10), 0.0f);
    CHECK_F(Get<float>(mat, 0x14), 1.0f);
    CHECK_F(Get<float>(mat, 0x00), 1.0f);
    CHECK_F(Get<float>(mat, 0x04), 0.0f);
    CHECK_F(Get<float>(mat, 0x28), 1.0f);
    // Probe arguments.
    CHECK(g_vertical.size() == 2);
    CHECK_F(g_vertical[0].pos.z, 1000.0f);
    CHECK_F(g_vertical[0].distZ, -1000.0f);
    CHECK(g_vertical[0].flags[0] && !g_vertical[0].flags[1] &&
          !g_vertical[0].flags[2] && !g_vertical[0].flags[3] &&
          g_vertical[0].flags[4] && !g_vertical[0].flags[5]);
    CHECK(g_collide.size() == 2);
    CHECK_F(g_collide[0].radius, 2.5f); // col model +0x24
    CHECK(!g_collide[0].dist2D && g_collide[0].maxCount == 16);
    CHECK(g_collide[0].entities == nullptr);
    CHECK(!g_collide[0].flags[0] && g_collide[0].flags[1] &&
          g_collide[0].flags[2] && !g_collide[0].flags[3] &&
          !g_collide[0].flags[4]);

    // Type 8: fast alley, CruiseSpeed 0x18.
    Reset();
    timerNow = 5000;
    piece = MakePiece(8);
    piece.Update();
    CHECK(Get<uint8>(g_added[0], 0x500) == 0x18);
    CHECK_F(Get<float>(g_added[0], 0x4F8), 24.0f);

    // Type 1 gates + second car failure removes/deletes first.
    Reset();
    timerNow = 5000;
    SetWanted(0);
    piece = MakePiece(1);
    piece.Update();
    CHECK(g_allocs.empty());
    Reset();
    timerNow = 5000;
    g_playerVehicle = g_playerPed;
    piece.Update();
    CHECK(g_allocs.empty());
    Reset();
    timerNow = 5000;
    g_collideQueue = {0, 1};
    piece.Update();
    CHECK(g_added.size() == 1);
    CHECK(g_removed.size() == 1 && g_removed[0] == g_added[0]);
    CHECK(g_deleted.size() == 2); // second car + removed first
    CHECK(g_occupants.empty());
    CHECK(piece.LastActivationTime == 0);

    // Type 2 blocking / type 3 ramming: wanted >= 2, in vehicle,
    // moving towards Gen1 (player at origin, Gen1 at +X).
    for (int type = 2; type <= 3; type++) {
        Reset();
        timerNow = 5000;
        SetWanted(2);
        g_playerVehicle = g_playerPed;
        g_playerSpeed = CVector(1, 0, 0);
        piece = MakePiece(static_cast<uint8>(type));
        piece.Update();
        CHECK(g_added.size() == 1);
        CHECK(g_coorsCalls == 3); // area + 2x dot probe
        CHECK(g_speedCalls == 2);
        car = g_added[0];
        CHECK(Get<uint8>(car, 0x500) == 0x10);
        CHECK(Get<int8>(car, 0x4E9) == (type == 2 ? 3 : 2));
        CHECK(Get<int8>(car, 0x4EA) == (type == 2 ? 0x1A : 3));
        CHECK(Get<int8>(car, 0x4EB) == 9);
        CHECK(Get<uint32>(car, 0x4EC) == 5100);
        CHECK(Get<uint32>(car, 0x658) == 15000);
        CHECK_F(Get<float>(car, 0x68), 0.0f);
        CHECK_F(Get<float>(car, 0x6C), 2.0f / 3.0f);
        CHECK_F(Get<float>(car, 0x70), 0.0f);
        CHECK(piece.LastActivationTime == 5000);
    }
    // Moving away / wanted 1 / on foot: no spawn. NaN dot spawns.
    Reset();
    timerNow = 5000;
    SetWanted(2);
    g_playerVehicle = g_playerPed;
    g_playerSpeed = CVector(-1, 0, 0);
    piece = MakePiece(2);
    piece.Update();
    CHECK(g_allocs.empty());
    g_playerSpeed = CVector(std::nanf(""), 0, 0);
    piece.Update();
    CHECK(g_added.size() == 1);
    Reset();
    timerNow = 5000;
    SetWanted(1);
    g_playerVehicle = g_playerPed;
    g_playerSpeed = CVector(1, 0, 0);
    piece.Update();
    CHECK(g_allocs.empty());

    // Type 4: one cop on foot.
    Reset();
    timerNow = 5000;
    piece = MakePiece(4);
    piece.Update();
    CHECK(g_allocSizes.size() == 3);
    CHECK(g_allocSizes[0] == 0x9C8);
    CHECK(g_allocSizes[1] == 0x38 && g_allocSizes[2] == 0x70);
    void* ped = g_added[0];
    mat = Get<void*>(ped, 0x18);
    CHECK_F(Get<float>(mat, 0x30), 10.0f);
    CHECK_F(Get<float>(mat, 0x38), 10.9f); // hit + 0.9
    CHECK(Get<uint32>(ped, 0x6B8) == 15000);
    CHECK((Get<uint64>(ped, 0x584) >> 38) & 1);
    CHECK(g_groundProbes.size() == 1);
    CHECK_F(g_groundProbes[0].x, 10.0f);
    CHECK_F(g_groundProbes[0].y, 10.0f);
    CHECK(g_goTo.size() == 1);
    CHECK(g_goTo[0].moveState == 6);
    CHECK_F(g_goTo[0].target.x, 10.0f);
    CHECK_F(g_goTo[0].target.y, 10.0f);
    CHECK_F(g_goTo[0].target.z, 7.0f);
    CHECK_F(g_goTo[0].radius, 0.5f);
    CHECK_F(g_goTo[0].slowDown, 2.0f);
    CHECK(!g_goTo[0].overShoot && !g_goTo[0].stopExactly);
    CHECK(g_wander.size() == 1);
    CHECK(g_wander[0].moveState == 4 && g_wander[0].dir == 0);
    CHECK(g_wander[0].sensibly);
    CHECK_F(g_wander[0].radius, 0.5f);
    void* beCop = g_wander[0].self;
    CHECK(Get<void*>(beCop, 0x38) == g_goTo[0].self);
    CHECK(Get<uint64>(beCop, 0x40) == 0);
    CHECK(Get<uint16>(beCop, 0x48) == 0);
    CHECK(Get<uint32>(beCop, 0x4C) == 0);
    CHECK(Get<uint32>(beCop, 0x50) == 0);
    CHECK(Get<void*>(beCop, 0x58) == nullptr);
    CHECK(Get<uint64>(beCop, 0x60) == 0);
    CHECK(Get<uint16>(beCop, 0x68) == 0);
    // Padding the original never writes keeps the alloc fill.
    CHECK(Get<uint8>(beCop, 0x54) == 0xAA);
    CHECK(Get<uint8>(beCop, 0x6A) == 0xAA);
    CHECK(g_setTask.size() == 1);
    CHECK(g_setTask[0].manager ==
          static_cast<char*>(g_intelligence) + 8);
    CHECK(g_setTask[0].task == beCop);
    CHECK(g_setTask[0].slot == 3 && !g_setTask[0].keep);
    CHECK(piece.LastActivationTime == 5000);
    CHECK_F(g_collide[0].radius, 0.6f);

    // Type 5: second ped goes to Helper1 xy, ground of Helper2;
    // second failure removes/deletes the first, no stamp.
    Reset();
    timerNow = 5000;
    piece = MakePiece(5);
    piece.Update();
    CHECK(g_added.size() == 2);
    CHECK(g_goTo.size() == 2);
    CHECK_F(g_goTo[1].target.x, 10.0f);  // Helper1, quirk
    CHECK_F(g_goTo[1].target.y, 10.0f);
    CHECK(g_groundProbes.size() == 2);
    CHECK_F(g_groundProbes[1].x, -10.0f); // Helper2 probe
    CHECK(piece.LastActivationTime == 5000);
    Reset();
    timerNow = 5000;
    g_collideQueue = {0, 1};
    piece = MakePiece(5);
    piece.Update();
    CHECK(g_added.size() == 1);
    CHECK(g_removed.size() == 1 && g_deleted.size() == 1);
    CHECK(g_setTask.size() == 1); // first was already tasked
    CHECK(piece.LastActivationTime == 0);
    CHECK(g_pedCtorCalls == 1); // second never allocated

    // Type 6: cars independent. Player moving -X: away from
    // Gen1 (+X), towards Gen2 (-X) -> only second spawns.
    Reset();
    timerNow = 5000;
    SetWanted(2);
    g_playerVehicle = g_playerPed;
    g_playerSpeed = CVector(-1, 0, 0);
    piece = MakePiece(6);
    piece.Update();
    CHECK(g_added.size() == 1);
    mat = Get<void*>(g_added[0], 0x18);
    CHECK_F(Get<float>(mat, 0x30), -10.0f);
    CHECK(Get<int8>(g_added[0], 0x4EA) == 0x1A);
    CHECK(piece.LastActivationTime == 5000);
    // First succeeds, second collides: stamp already written.
    Reset();
    timerNow = 5000;
    SetWanted(2);
    g_playerVehicle = g_playerPed;
    g_playerSpeed = CVector(1, 0, 0); // towards Gen1 only
    g_collideQueue = {0};
    piece = MakePiece(7);
    piece.Update();
    CHECK(g_added.size() == 1);
    CHECK(Get<int8>(g_added[0], 0x4EA) == 3); // ramming mission
    CHECK(piece.LastActivationTime == 5000);

    // TryToGenerateCopCar direct: no model, collision delete.
    Reset();
    timerNow = 5000;
    g_mi = -1;
    piece = MakePiece(1);
    CHECK(piece.TryToGenerateCopCar(CVector2D(1, 2),
                                    CVector2D(3, 4)) == nullptr);
    CHECK(g_allocs.empty());
    Reset();
    g_collideQueue = {2};
    CHECK(piece.TryToGenerateCopCar(CVector2D(1, 2),
                                    CVector2D(3, 4)) == nullptr);
    CHECK(g_deleted.size() == 1);
    CHECK(g_added.empty() && g_lawStates.empty());
    // Vertical miss: z stays 1000.
    Reset();
    g_hit = false;
    void* direct = piece.TryToGenerateCopCar(CVector2D(1, 2),
                                             CVector2D(1, 6));
    CHECK(direct != nullptr);
    mat = Get<void*>(direct, 0x18);
    CHECK_F(Get<float>(mat, 0x38), 1000.0f);

    // TryToGenerateCopPed direct: collision -> no allocation;
    // vertical miss -> z stays 1000.
    Reset();
    g_collideQueue = {1};
    CHECK(piece.TryToGenerateCopPed(CVector2D(1, 2)) == nullptr);
    CHECK(g_allocs.empty());
    Reset();
    g_hit = false;
    direct = piece.TryToGenerateCopPed(CVector2D(1, 2));
    CHECK(direct != nullptr);
    mat = Get<void*>(direct, 0x18);
    CHECK_F(Get<float>(mat, 0x38), 1000.0f);
    CHECK(g_added.size() == 1);

    if (failures == 0)
        std::printf("test_set_piece: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
