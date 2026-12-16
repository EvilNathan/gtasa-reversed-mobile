// Host tests for CPedPlacement (reversed, NOT verified on
// device). All four externals (CWorld x3, CCollision) and
// CModelInfo::ms_modelInfoPtrs are already reversed, so
// their recording stubs are weak (attribute in front of the
// out-of-line definition). No libc/libm/std::/new/delete/
// vtable/typeinfo stubs. Fake ped/vehicle are raw buffers
// with the TERAMATI field offsets; no vptr is asserted.
#undef NDEBUG
#include "../source/game/Peds/PedPlacement.h"
#include "../source/game/Collision/ColPrimitives.h" // CColPoint
#include "../source/game/Core/Entity.h"             // CEntity
#include "../source/game/Core/Vector.h"             // CVector

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { \
    std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); \
    failures++; } } while (0)

template <typename T>
static T& at(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}

// ---- fixture state ----
static int cntFindObjects;
static CVector lastFindPos;
static float lastFindRadius;
static bool lastFindDist2D;
static int16 lastFindMax;
static CEntity** lastFindEntities;
static bool lastFindBools[5];
static int16 g_findCount;

static int cntSphere;
static CVector lastSpherePos;
static float lastSphereRadius;
static CEntity* lastSphereIgnore;
static bool lastSphereBools[6];
static CEntity* g_sphereHit;

static int cntColModels;
static const void* lastColMatA;
static const void* lastColModelA;
static const void* lastColMatB;
static const void* lastColModelB;
static void* lastColPoints;
static void* lastColPoints2;
static float* lastColFloats;
static bool lastColMultiple;
static int32 g_colResult;

static int cntVertical;
static CVector lastProbe[2];
static float lastEndZ[2];
static bool lastVerticalBools[6];
static void* lastStoredPoly;
static bool g_verticalHit[2];
static float g_verticalZ[2];

struct Raw {
    alignas(16) char bytes[0x800];
    Raw() { std::memset(bytes, 0, sizeof(bytes)); }
};
static Raw ped, vehicle, pedMatrix, vehicleMatrix;
static Raw pedModelInfo, vehicleModelInfo;
static char pedColModel[0x40], vehicleColModel[0x40];

// ---- weak stubs: already-reversed externals ----
__attribute__((weak)) void* stubModelInfoPtrs[64]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

__attribute__((weak)) void stubFindObjects(
    const CVector& pos, float radius, bool dist2D, int16* count,
    int16 maxCount, CEntity** entities, bool b, bool v, bool p,
    bool o, bool d)
    asm("_ZN6CWorld25FindObjectsKindaCollidingERK7CVectorfbPss"
        "PP7CEntitybbbbb");
__attribute__((weak)) void stubFindObjects(
    const CVector& pos, float radius, bool dist2D, int16* count,
    int16 maxCount, CEntity** entities, bool b, bool v, bool p,
    bool o, bool d) {
    cntFindObjects++;
    lastFindPos = pos;
    lastFindRadius = radius;
    lastFindDist2D = dist2D;
    lastFindMax = maxCount;
    lastFindEntities = entities;
    lastFindBools[0] = b; lastFindBools[1] = v;
    lastFindBools[2] = p; lastFindBools[3] = o;
    lastFindBools[4] = d;
    *count = g_findCount;
}

__attribute__((weak)) CEntity* stubSphere(
    CVector pos, float radius, CEntity* ignore, bool b, bool v,
    bool p, bool o, bool d, bool c)
    asm("_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntity"
        "bbbbbb");
__attribute__((weak)) CEntity* stubSphere(
    CVector pos, float radius, CEntity* ignore, bool b, bool v,
    bool p, bool o, bool d, bool c) {
    cntSphere++;
    lastSpherePos = pos;
    lastSphereRadius = radius;
    lastSphereIgnore = ignore;
    lastSphereBools[0] = b; lastSphereBools[1] = v;
    lastSphereBools[2] = p; lastSphereBools[3] = o;
    lastSphereBools[4] = d; lastSphereBools[5] = c;
    return g_sphereHit;
}

__attribute__((weak)) int32 stubColModels(
    const void* matA, void* modelA, const void* matB,
    void* modelB, void* points, void* points2, float* floats,
    bool multiple)
    asm("_ZN10CCollision16ProcessColModelsERK7CMatrixR9CColModel"
        "S2_S4_P9CColPointS6_Pfb");
__attribute__((weak)) int32 stubColModels(
    const void* matA, void* modelA, const void* matB,
    void* modelB, void* points, void* points2, float* floats,
    bool multiple) {
    cntColModels++;
    lastColMatA = matA; lastColModelA = modelA;
    lastColMatB = matB; lastColModelB = modelB;
    lastColPoints = points; lastColPoints2 = points2;
    lastColFloats = floats; lastColMultiple = multiple;
    return g_colResult;
}

__attribute__((weak)) bool stubVertical(
    const CVector& pos, float endZ, CColPoint& colPoint,
    CEntity*& entity, bool b, bool v, bool p, bool o, bool d,
    bool s, void* storedPoly)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPoint"
        "RP7CEntitybbbbbbP15CStoredCollPoly");
__attribute__((weak)) bool stubVertical(
    const CVector& pos, float endZ, CColPoint& colPoint,
    CEntity*& entity, bool b, bool v, bool p, bool o, bool d,
    bool s, void* storedPoly) {
    const int i = cntVertical < 2 ? cntVertical : 1;
    cntVertical++;
    lastProbe[i] = pos;
    lastEndZ[i] = endZ;
    lastVerticalBools[0] = b; lastVerticalBools[1] = v;
    lastVerticalBools[2] = p; lastVerticalBools[3] = o;
    lastVerticalBools[4] = d; lastVerticalBools[5] = s;
    lastStoredPoly = storedPoly;
    entity = nullptr;
    colPoint.m_vecPosition.z = g_verticalZ[i];
    return g_verticalHit[i];
}

static void reset() {
    cntFindObjects = cntSphere = cntColModels = cntVertical = 0;
    g_findCount = 0;
    g_sphereHit = nullptr;
    g_colResult = 0;
    g_verticalHit[0] = g_verticalHit[1] = false;
    g_verticalZ[0] = g_verticalZ[1] = 0.0f;
    std::memset(ped.bytes, 0, sizeof(ped.bytes));
    std::memset(vehicle.bytes, 0, sizeof(vehicle.bytes));
    std::memset(pedMatrix.bytes, 0, sizeof(pedMatrix.bytes));
    std::memset(vehicleMatrix.bytes, 0, sizeof(vehicleMatrix.bytes));
    // Ped: matrix pos (1,2,3), inline pos (9,9,9), model 7.
    at<void*>(&ped, 0x18) = &pedMatrix;
    at<CVector>(&pedMatrix, 0x30) = CVector(1.0f, 2.0f, 3.0f);
    at<CVector>(&ped, 0x8) = CVector(9.0f, 9.0f, 9.0f);
    at<int16>(&ped, 0x32) = 7;
    // Vehicle: matrix, model 9, plain car, not big.
    at<void*>(&vehicle, 0x18) = &vehicleMatrix;
    at<int16>(&vehicle, 0x32) = 9;
    at<void*>(&pedModelInfo, 0x30) = pedColModel;
    at<void*>(&vehicleModelInfo, 0x30) = vehicleColModel;
    stubModelInfoPtrs[7] = &pedModelInfo;
    stubModelInfoPtrs[9] = &vehicleModelInfo;
}

int main() {
    // IsPositionClearForPed: -1 defaults, flag forwarding.
    reset();
    CEntity* entities[3] = {};
    CHECK(CPedPlacement::IsPositionClearForPed(
        CVector(4.0f, 5.0f, 6.0f), -1.0f, -1, entities, 5, 0, 2));
    CHECK(cntFindObjects == 1);
    CHECK(lastFindPos.x == 4.0f && lastFindPos.z == 6.0f);
    CHECK(lastFindRadius == 0.75f);
    CHECK(lastFindDist2D);
    CHECK(lastFindMax == 2);
    CHECK(lastFindEntities == entities);
    CHECK(!lastFindBools[0] && lastFindBools[1] &&
          !lastFindBools[2] && lastFindBools[3] &&
          !lastFindBools[4]);
    // Passthrough values; count != 0 (incl. negative) not clear.
    g_findCount = 3;
    CHECK(!CPedPlacement::IsPositionClearForPed(
        CVector(), 2.5f, 0, nullptr, 0, 1, 0));
    CHECK(lastFindRadius == 2.5f && lastFindMax == 0);
    CHECK(!lastFindBools[1] && lastFindBools[2]);
    g_findCount = -1;
    CHECK(!CPedPlacement::IsPositionClearForPed(
        CVector(), -1.5f, 65538, nullptr, 1, 1, 1));
    CHECK(lastFindRadius == -1.5f); // only exact -1 replaced
    CHECK(lastFindMax == 2);        // int16 truncation

    // IsPositionClearOfCars(CVector*): sphere args + passthrough.
    reset();
    CVector pos(10.0f, 20.0f, 30.0f);
    CHECK(CPedPlacement::IsPositionClearOfCars(&pos) == nullptr);
    CHECK(cntSphere == 1 && lastSphereRadius == 0.25f);
    CHECK(lastSpherePos.x == 10.0f && lastSpherePos.z == 30.0f);
    CHECK(lastSphereIgnore == nullptr);
    CHECK(!lastSphereBools[0] && lastSphereBools[1] &&
          !lastSphereBools[2] && !lastSphereBools[3] &&
          !lastSphereBools[4] && !lastSphereBools[5]);
    g_sphereHit = reinterpret_cast<CEntity*>(&vehicle);
    CHECK(CPedPlacement::IsPositionClearOfCars(&pos) ==
          reinterpret_cast<CEntity*>(&vehicle));

    // IsPositionClearOfCars(CPed*): no hit.
    reset();
    CHECK(CPedPlacement::IsPositionClearOfCars(
              reinterpret_cast<const CPed*>(&ped)) == nullptr);
    CHECK(lastSpherePos.x == 1.0f && lastSpherePos.y == 2.0f &&
          lastSpherePos.z == 3.0f); // matrix pos wins
    CHECK(cntColModels == 0);
    // Inline pos when no matrix.
    at<void*>(&ped, 0x18) = nullptr;
    CPedPlacement::IsPositionClearOfCars(
        reinterpret_cast<const CPed*>(&ped));
    CHECK(lastSpherePos.x == 9.0f);
    at<void*>(&ped, 0x18) = &pedMatrix;
    // Plain non-big car: hit returned, no col-model test.
    g_sphereHit = reinterpret_cast<CEntity*>(&vehicle);
    CHECK(CPedPlacement::IsPositionClearOfCars(
              reinterpret_cast<const CPed*>(&ped)) ==
          reinterpret_cast<CEntity*>(&vehicle));
    CHECK(cntColModels == 0);
    // Big car: col-model test decides.
    at<uint8>(&vehicle, 0x569) = 0x04;
    g_colResult = 0;
    CHECK(CPedPlacement::IsPositionClearOfCars(
              reinterpret_cast<const CPed*>(&ped)) == nullptr);
    CHECK(cntColModels == 1);
    CHECK(lastColMatA == &pedMatrix &&
          lastColModelA == pedColModel);
    CHECK(lastColMatB == &vehicleMatrix &&
          lastColModelB == vehicleColModel);
    CHECK(lastColPoints != nullptr && lastColPoints2 == nullptr);
    CHECK(lastColFloats == nullptr && !lastColMultiple);
    g_colResult = 2;
    CHECK(CPedPlacement::IsPositionClearOfCars(
              reinterpret_cast<const CPed*>(&ped)) ==
          reinterpret_cast<CEntity*>(&vehicle));
    // Other vehicle type, not big: also col-model test.
    at<uint8>(&vehicle, 0x569) = 0;
    at<int32>(&vehicle, 0x738) = 5;
    g_colResult = 0;
    cntColModels = 0;
    CHECK(CPedPlacement::IsPositionClearOfCars(
              reinterpret_cast<const CPed*>(&ped)) == nullptr);
    CHECK(cntColModels == 1);

    // FindZCoorForPed: both hit, higher wins, +1 written.
    reset();
    g_verticalHit[0] = g_verticalHit[1] = true;
    g_verticalZ[0] = 10.0f;
    g_verticalZ[1] = 12.0f;
    CVector zpos(100.0f, 200.0f, 50.0f);
    CHECK(CPedPlacement::FindZCoorForPed(&zpos));
    CHECK(zpos.z == 13.0f && zpos.x == 100.0f);
    CHECK(cntVertical == 2);
    CHECK(lastProbe[0].x == 100.0f && lastProbe[0].y == 200.0f &&
          lastProbe[0].z == 50.5f);
    CHECK(std::fabs(lastProbe[1].x - 100.1f) < 1e-4f &&
          std::fabs(lastProbe[1].y - 200.1f) < 1e-4f &&
          lastProbe[1].z == 50.5f);
    CHECK(lastEndZ[0] == -50.0f && lastEndZ[1] == -50.0f);
    CHECK(lastVerticalBools[0] && lastVerticalBools[1] &&
          !lastVerticalBools[2] && !lastVerticalBools[3] &&
          lastVerticalBools[4] && !lastVerticalBools[5]);
    CHECK(lastStoredPoly == nullptr);
    // One miss: other probe used; miss contributes -100.
    reset();
    g_verticalHit[0] = true;
    g_verticalZ[0] = 7.0f;
    zpos = CVector(0.0f, 0.0f, 50.0f);
    CHECK(CPedPlacement::FindZCoorForPed(&zpos));
    CHECK(zpos.z == 8.0f);
    // Both miss: untouched, false.
    reset();
    zpos = CVector(0.0f, 0.0f, 50.0f);
    CHECK(!CPedPlacement::FindZCoorForPed(&zpos));
    CHECK(zpos.z == 50.0f);
    // Boundary: hit z == -99 fails (strict >), -98.5 passes.
    reset();
    g_verticalHit[0] = g_verticalHit[1] = true;
    g_verticalZ[0] = g_verticalZ[1] = -99.0f;
    zpos = CVector(0.0f, 0.0f, 0.0f);
    CHECK(!CPedPlacement::FindZCoorForPed(&zpos));
    CHECK(zpos.z == 0.0f);
    g_verticalZ[1] = -98.5f;
    CHECK(CPedPlacement::FindZCoorForPed(&zpos));
    CHECK(zpos.z == -97.5f);
    // NaN hit z: fmaxnm picks the other probe.
    reset();
    g_verticalHit[0] = g_verticalHit[1] = true;
    g_verticalZ[0] = std::numeric_limits<float>::quiet_NaN();
    g_verticalZ[1] = 3.0f;
    zpos = CVector(0.0f, 0.0f, 0.0f);
    CHECK(CPedPlacement::FindZCoorForPed(&zpos));
    CHECK(zpos.z == 4.0f);

    if (failures == 0)
        std::printf("test_ped_placement OK\n");
    return failures ? 1 : 0;
}
