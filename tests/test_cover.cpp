// Host tests for CCover (source/game/Task/Cover.cpp).
// Recording fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the definition), the
// rest are strong and live only here. No libc/libm/std:: stubs.
// Reversed != verified: these tests pin the behaviour read from
// the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "game/Task/Cover.h"

// Globals the .cpp reads via asm labels.
uint32 g_frameCounter asm("_ZN6CTimer14m_FrameCounterE");
void* g_vehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
void* g_objectPool asm("_ZN6CPools14ms_pObjectPoolE");
alignas(16) unsigned char g_sectors[14400 * 16]
    asm("_ZN6CWorld11ms_aSectorsE");
uint16 g_scanCode asm("_ZN6CWorld19ms_nCurrentScanCodeE");
void* g_modelInfoPtrs[256] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

namespace {
struct Raw {
    alignas(16) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

// Fake state.
CVector g_playerPos;
int g_playerCoorsCalls = 0;
void* g_playerVehicle = nullptr;
bool g_canCover = true;
int g_flushCalls = 0, g_allocateCalls = 0, g_updateMatrixCalls = 0;
int g_registerCalls = 0, g_cleanUpCalls = 0, g_clearScanCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerSlot = nullptr;
Raw g_fakeMatrix;
void* g_effects[8] = {};
int g_behindCount = 2;
CVector g_behindPoints[2];
int g_behindCalls = 0;
float g_behindFloat = 0.0f;
int g_nodeNewCalls = 0, g_nodeDeleteCalls = 0;

void ResetFakes() {
    g_playerPos = CVector(0, 0, 0);
    g_playerCoorsCalls = 0;
    g_playerVehicle = nullptr;
    g_canCover = true;
    g_flushCalls = g_allocateCalls = g_updateMatrixCalls = 0;
    g_registerCalls = g_cleanUpCalls = g_clearScanCalls = 0;
    g_registerEntity = nullptr;
    g_registerSlot = nullptr;
    std::memset(g_fakeMatrix.b, 0, sizeof(g_fakeMatrix.b));
    Put<float>(g_fakeMatrix.b, 0x28, 1.0f); // zz
    for (void*& e : g_effects)
        e = nullptr;
    g_behindCount = 2;
    g_behindPoints[0] = CVector(1, 0, 0);
    g_behindPoints[1] = CVector(5, 0, 0);
    g_behindCalls = 0;
    g_behindFloat = 0.0f;
    g_nodeNewCalls = g_nodeDeleteCalls = 0;
}

void ResetCover() {
    std::memset(static_cast<void*>(CCover::m_aPoints), 0,
                sizeof(CCover::m_aPoints));
    CCover::m_NumPoints = 0;
    CCover::m_ListOfProcessedBuildings.m_pHead = nullptr;
    g_frameCounter = 1; // no dispatch
    g_vehiclePool = nullptr;
    g_objectPool = nullptr;
    std::memset(g_sectors, 0, sizeof(g_sectors));
    g_scanCode = 7;
    std::memset(g_modelInfoPtrs, 0, sizeof(g_modelInfoPtrs));
}

// Entity fixture: transform pos +0x08, matrix +0x18, model
// index +0x32, scan code +0x48, ipl +0x4A, info +0x5A, move
// speed +0x68; bound centre for the fake at +0x300.
void SetEntityPos(Raw& e, CVector pos) {
    Put<CVector>(e.b, 0x8, pos);
    Put<CVector>(e.b, 0x300, pos);
}
void SetMatrix(Raw& e, Raw& m, CVector pos, float zz = 1.0f) {
    std::memset(m.b, 0, sizeof(m.b));
    Put<CVector>(m.b, 0x30, pos);
    Put<float>(m.b, 0x28, zz);
    Put<void*>(e.b, 0x18, m.b);
}
// ModelInfo fixture at index 3: num2dEffects +0x27, colModel
// +0x30; colModel box max +0x0C, sphere radius +0x24.
Raw g_modelInfo, g_colModel;
void SetModelInfo(float radius, uint8 numEffects = 0) {
    std::memset(g_modelInfo.b, 0, sizeof(g_modelInfo.b));
    std::memset(g_colModel.b, 0, sizeof(g_colModel.b));
    Put<uint8>(g_modelInfo.b, 0x27, numEffects);
    Put<void*>(g_modelInfo.b, 0x30, g_colModel.b);
    Put<float>(g_colModel.b, 0x24, radius);
    Put<CVector>(g_colModel.b, 0xC, CVector(2, 3, 4)); // box max
    g_modelInfoPtrs[3] = g_modelInfo.b;
}
void SetModelIndex(Raw& e) { Put<int16>(e.b, 0x32, 3); }

} // namespace

// --- weak stubs: already reversed elsewhere --------------------
__attribute__((weak)) void StubAllocateMatrix(void* p)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
__attribute__((weak)) void StubAllocateMatrix(void* p) {
    ++g_allocateCalls;
    Put<void*>(p, 0x18, g_fakeMatrix.b);
}
__attribute__((weak)) void StubUpdateMatrix(const void* t, void* m)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
__attribute__((weak)) void StubUpdateMatrix(const void* t, void* m) {
    ++g_updateMatrixCalls;
    Put<CVector>(m, 0x30, Get<CVector>(t, 0));
    Put<float>(m, 0x28, 1.0f);
}
__attribute__((weak)) bool StubCanCover(void*)
    asm("_ZN7CObject26CanBeUsedToTakeCoverBehindEv");
__attribute__((weak)) bool StubCanCover(void*) { return g_canCover; }
__attribute__((weak)) CVector StubBoundCentre(const void* e)
    asm("_ZNK7CEntity14GetBoundCentreEv");
__attribute__((weak)) CVector StubBoundCentre(const void* e) {
    return Get<CVector>(e, 0x300);
}
__attribute__((weak)) void StubCleanUp(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUp(void*, void**) {
    ++g_cleanUpCalls;
}
__attribute__((weak)) void StubRegister(void* e, void** slot)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* e, void** slot) {
    ++g_registerCalls;
    g_registerEntity = e;
    g_registerSlot = slot;
}
__attribute__((weak)) void StubClearScan()
    asm("_ZN6CWorld14ClearScanCodesEv");
__attribute__((weak)) void StubClearScan() { ++g_clearScanCalls; }
__attribute__((weak)) void* StubGet2dEffect(void*, int32 i)
    asm("_ZN14CBaseModelInfo11Get2dEffectEi");
__attribute__((weak)) void* StubGet2dEffect(void*, int32 i) {
    return g_effects[i];
}
__attribute__((weak)) CVector StubMultiply3x3(const void*,
                                              const CVector& v)
    asm("_Z11Multiply3x3RK7CMatrixRK7CVector");
__attribute__((weak)) CVector StubMultiply3x3(const void*,
                                              const CVector& v) {
    return v; // identity rotation
}
__attribute__((weak)) CVector StubMatrixMul(const void* m,
                                            const CVector& v)
    asm("_ZmlRK7CMatrixRK7CVector");
__attribute__((weak)) CVector StubMatrixMul(const void* m,
                                            const CVector& v) {
    const CVector t = Get<CVector>(m, 0x30);
    return CVector(v.x + t.x, v.y + t.y, v.z + t.z);
}
__attribute__((weak)) CVector StubCross(const CVector& a,
                                        const CVector& b)
    asm("_Z12CrossProductRK7CVectorS1_");
__attribute__((weak)) CVector StubCross(const CVector& a,
                                        const CVector& b) {
    return CVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                   a.x * b.y - a.y * b.x);
}
__attribute__((weak)) void CVector::Normalise() {
    const float mag = x * x + y * y + z * z;
    if (mag <= 0.0f) {
        x = 1.0f;
        return;
    }
    const float inv = 1.0f / std::sqrt(mag);
    x *= inv;
    y *= inv;
    z *= inv;
}

// --- strong stubs: not yet reversed ----------------------------
void StubFlush(void* list) asm("_ZN18CPtrListDoubleLink5FlushEv");
void StubFlush(void* list) {
    ++g_flushCalls;
    Put<void*>(list, 0, nullptr);
}
CVector StubPlayerCoors(int32) asm("_Z15FindPlayerCoorsi");
CVector StubPlayerCoors(int32) {
    ++g_playerCoorsCalls;
    return g_playerPos;
}
void* StubPlayerVehicle(int32, bool) asm("_Z17FindPlayerVehicleib");
void* StubPlayerVehicle(int32, bool) { return g_playerVehicle; }
bool StubIsMember(void* list, void* item)
    asm("_ZN8CPtrList14IsMemberOfListEPv");
bool StubIsMember(void* list, void* item) {
    void* node = Get<void*>(list, 0);
    while (node) {
        if (Get<void*>(node, 0) == item)
            return true;
        node = Get<void*>(node, 8);
    }
    return false;
}
void* StubNodeNew(std::size_t size)
    asm("_ZN18CPtrNodeDoubleLinknwEm");
void* StubNodeNew(std::size_t size) {
    ++g_nodeNewCalls;
    return std::malloc(size);
}
void StubNodeDelete(void* node) asm("_ZN18CPtrNodeDoubleLinkdlEPv");
void StubNodeDelete(void* node) {
    ++g_nodeDeleteCalls;
    std::free(node);
}
void StubPointListEmpty(void* list) asm("_ZN10CPointList5EmptyEv");
void StubPointListEmpty(void* list) { Put<int32>(list, 0, 0); }
void StubBehindBox(void* list, CVector, void*, const CVector*,
                   const CVector*, const CVector*, float f)
    asm("_ZN10CFormation24FindCoverPointsBehindBoxEP10CPointList"
        "7CVectorP7CMatrixPKS2_S6_S6_f");
void StubBehindBox(void* list, CVector, void*, const CVector*,
                   const CVector*, const CVector*, float f) {
    ++g_behindCalls;
    g_behindFloat = f;
    Put<int32>(list, 0, g_behindCount);
    Put<CVector>(list, 4, g_behindPoints[0]);
    Put<CVector>(list, 4 + 12, g_behindPoints[1]);
}

namespace {

void TestInitAndAdd() {
    ResetFakes();
    ResetCover();
    Raw building, other;
    SetEntityPos(building, CVector(0, 0, 0));
    CCover::m_NumPoints = 5;
    CCover::m_aPoints[0].m_Type = 3;
    int dummyNode = 0;
    CCover::m_ListOfProcessedBuildings.m_pHead = &dummyNode;
    CCover::Init();
    assert(CCover::m_NumPoints == 0);
    assert(CCover::m_aPoints[0].m_Type == 0);
    assert(g_flushCalls == 1);
    assert(CCover::m_ListOfProcessedBuildings.m_pHead == nullptr);

    CVector coors(10, 0, 0);
    CCover::AddCoverPoint(3, (CEntity*)building.b, &coors, 7, 64);
    assert(CCover::m_NumPoints == 1);
    assert(CCover::m_aPoints[0].m_Type == 3);
    assert(CCover::m_aPoints[0].m_Usage == 7);
    assert(CCover::m_aPoints[0].m_CoverDirection == 64);
    assert(CCover::m_aPoints[0].m_pEntity == (CEntity*)building.b);
    assert(Near(CCover::m_aPoints[0].m_Coors.x, 10));
    assert(g_registerCalls == 1);
    assert(g_registerSlot ==
           (void**)&CCover::m_aPoints[0].m_pEntity);

    // Exact duplicate and too-close points are rejected.
    CCover::AddCoverPoint(3, (CEntity*)other.b, &coors, 0, 0);
    CVector close(10.5f, 0, 0);
    CCover::AddCoverPoint(3, (CEntity*)other.b, &close, 0, 200);
    assert(CCover::m_NumPoints == 1);
    // 1.0 away, same direction: rejected (quirk sign as written);
    // opposite direction: accepted into the next free slot.
    CVector one(11, 0, 0);
    CCover::AddCoverPoint(3, (CEntity*)other.b, &one, 0, 64);
    assert(CCover::m_NumPoints == 1);
    CCover::AddCoverPoint(3, (CEntity*)other.b, &one, 0, 64 + 128);
    assert(CCover::m_NumPoints == 2);
    assert(CCover::m_aPoints[1].m_Type == 3);

    // Same entity for type 1 is rejected; building-type entity
    // with ipl 0 skips RegisterReference, ipl 2 does not.
    ResetCover();
    ResetFakes();
    Raw object;
    SetEntityPos(object, CVector(50, 0, 0));
    Put<uint8>(object.b, 0x5A, 1); // nType 1
    Put<uint8>(object.b, 0x4A, 0); // ipl
    CCover::AddCoverPoint(1, (CEntity*)object.b, nullptr, 0, 0xFF);
    assert(CCover::m_NumPoints == 1);
    assert(g_registerCalls == 0);
    // Coors untouched when coors is null (stale zero here).
    assert(Near(CCover::m_aPoints[0].m_Coors.x, 0));
    CCover::AddCoverPoint(1, (CEntity*)object.b, nullptr, 0, 0xFF);
    assert(CCover::m_NumPoints == 1);
    Put<uint8>(object.b, 0x4A, 2);
    Raw object2;
    SetEntityPos(object2, CVector(80, 0, 0));
    Put<uint8>(object2.b, 0x5A, 1);
    Put<uint8>(object2.b, 0x4A, 2);
    CCover::AddCoverPoint(1, (CEntity*)object2.b, nullptr, 0, 0xFF);
    assert(CCover::m_NumPoints == 2);
    assert(g_registerCalls == 1);

    CCover::m_NumPoints = 100;
    CVector far(500, 0, 0);
    CCover::AddCoverPoint(3, (CEntity*)other.b, &far, 0, 0);
    assert(CCover::m_NumPoints == 100);
}

void TestRemoveAndProvide() {
    ResetFakes();
    ResetCover();
    Raw entity, other;
    CCover::m_aPoints[0].m_Type = 1;
    CCover::m_aPoints[0].m_pEntity = (CEntity*)entity.b;
    CCover::m_aPoints[1].m_Type = 2;
    CCover::m_aPoints[1].m_pEntity = (CEntity*)other.b;
    CCover::m_NumPoints = 2;
    CCover::RemoveCoverPointsForThisEntity((CEntity*)entity.b);
    assert(CCover::m_aPoints[0].m_Type == 0);
    assert(CCover::m_aPoints[0].m_pEntity == nullptr);
    assert(CCover::m_aPoints[1].m_Type == 2);
    assert(CCover::m_NumPoints == 1);
    assert(g_cleanUpCalls == 1);

    CCoverPoint point{};
    point.m_Type = 2;
    point.m_pEntity = nullptr;
    CCover::RemoveCoverPointIfEntityLost(&point);
    assert(point.m_Type == 0);
    assert(CCover::m_NumPoints == 0);
    point.m_Type = 0;
    CCover::RemoveCoverPointIfEntityLost(&point);
    assert(CCover::m_NumPoints == 0);

    assert(!CCover::DoesCoverPointStillProvideCover(
        nullptr, CVector(0, 0, 0)));
    point.m_Type = 1;
    point.m_pEntity = (CEntity*)entity.b;
    assert(CCover::DoesCoverPointStillProvideCover(
        &point, CVector(0, 0, 0)));
    // Type 3, dir 0: dot = -(threat.y - coors.y).
    point.m_Type = 3;
    point.m_CoverDirection = 0;
    point.m_Coors = CVector(0, 0, 0);
    assert(CCover::DoesCoverPointStillProvideCover(
        &point, CVector(0, -5, 0)));
    assert(!CCover::DoesCoverPointStillProvideCover(
        &point, CVector(0, 5, 0)));
    point.m_pEntity = nullptr;
    assert(!CCover::DoesCoverPointStillProvideCover(
        &point, CVector(0, -5, 0)));
    assert(point.m_Type == 0); // freed on the way out
}

void TestDirections() {
    CVector v = CCover::FindVectorFromDir(0);
    assert(Near(v.x, 0) && Near(v.y, 1) && Near(v.z, 0));
    v = CCover::FindVectorFromDir(64);
    assert(Near(v.x, -1) && Near(v.y, 0));
    assert(CCover::FindDirFromVector(CVector(0, 1, 0)) == 255);
    assert(CCover::FindDirFromVector(CVector(0, -1, 0)) == 127);
    assert(CCover::FindDirFromVector(CVector(-1, 0, 0)) == 63);
    assert(CCover::FindDirFromVector(CVector(1, 0, 0)) == 191);
}

void TestTriangles() {
    struct Tri {
        int32 i[3];
        uint8 surface, lighting;
        uint8 pad[2];
    } tri{{0, 1, 2}, 0, 0, {0, 0}};
    CVector verts[3] = {CVector(0, 0, 0), CVector(3, 0, 0),
                        CVector(0, 4, 0)};
    int32 pair[2] = {0, 1};
    CVector missing = CCover::FindVectorFromFirstToMissingVertex(
        (CColTriangle*)&tri, pair, verts);
    assert(Near(missing.x, 0) && Near(missing.y, 4));
    int32 pair2[2] = {1, 2};
    missing = CCover::FindVectorFromFirstToMissingVertex(
        (CColTriangle*)&tri, pair2, verts);
    assert(Near(missing.x, -3) && Near(missing.y, 0));
    assert(Near(CCover::CalculateHorizontalSize(
                    (CColTriangle*)&tri, verts),
                5.0f));

    int32 out1 = -1, out2 = -1;
    verts[0].z = 1; verts[1].z = 3; verts[2].z = 2;
    CCover::Find2HighestPoints((CColTriangle*)&tri, verts, out1,
                               out2);
    assert(out1 == 1 && out2 == 2);
    verts[0].z = 3; verts[1].z = 1; verts[2].z = 2;
    CCover::Find2HighestPoints((CColTriangle*)&tri, verts, out1,
                               out2);
    assert(out1 == 0 && out2 == 2);
    verts[0].z = 2; verts[1].z = 3; verts[2].z = 1;
    CCover::Find2HighestPoints((CColTriangle*)&tri, verts, out1,
                               out2);
    assert(out1 == 0 && out2 == 1);
    verts[0].z = verts[1].z = verts[2].z = 1;
    CCover::Find2HighestPoints((CColTriangle*)&tri, verts, out1,
                               out2);
    assert(out1 == 0 && out2 == 1);

    CVector triVerts[3] = {CVector(0, 0, 0), CVector(10, 0, 0),
                           CVector(0, 10, 0)};
    CVector normal(0, 0, 1);
    assert(CCover::DoLineCheckWithinObject(
        (CColTriangle*)&tri, 1, triVerts, &normal,
        CVector(2, 2, -5), CVector(2, 2, 5)));
    assert(!CCover::DoLineCheckWithinObject(
        (CColTriangle*)&tri, 1, triVerts, &normal,
        CVector(20, 20, -5), CVector(20, 20, 5)));
    assert(!CCover::DoLineCheckWithinObject(
        (CColTriangle*)&tri, 1, triVerts, &normal,
        CVector(2, 2, 5), CVector(2, 2, 10)));
    assert(!CCover::DoLineCheckWithinObject(
        (CColTriangle*)&tri, 0, triVerts, &normal,
        CVector(2, 2, -5), CVector(2, 2, 5)));
}

void TestBuildingPoints() {
    ResetFakes();
    ResetCover();
    Raw building, matrix;
    SetEntityPos(building, CVector(0, 0, 0));
    SetMatrix(building, matrix, CVector(10, 0, 0));
    SetModelIndex(building);
    SetModelInfo(10.0f, 2);
    g_playerPos = CVector(0, 0, 0);
    assert(CCover::ShouldThisBuildingHaveItsCoverPointsCreated(
        (CBuilding*)building.b));
    g_playerPos = CVector(100, 0, 0);
    assert(!CCover::ShouldThisBuildingHaveItsCoverPointsCreated(
        (CBuilding*)building.b));

    Raw effect0, effect1;
    Put<uint8>(effect0.b, 0xC, 3); // not a cover effect
    Put<CVector>(effect1.b, 0x0, CVector(1, 2, 3));
    Put<uint8>(effect1.b, 0xC, 9);
    Put<CVector>(effect1.b, 0x10, CVector(0, 1, 9));
    Put<uint8>(effect1.b, 0x18, 7);
    g_effects[0] = effect0.b;
    g_effects[1] = effect1.b;
    CCover::FindCoverPointsForThisBuilding(
        (CBuilding*)building.b);
    assert(CCover::m_NumPoints == 1);
    assert(CCover::m_aPoints[0].m_Type == 3);
    assert(CCover::m_aPoints[0].m_Usage == 7);
    assert(CCover::m_aPoints[0].m_CoverDirection == 255);
    assert(Near(CCover::m_aPoints[0].m_Coors.x, 11));
    assert(Near(CCover::m_aPoints[0].m_Coors.y, 2));
    assert(Near(CCover::m_aPoints[0].m_Coors.z, 3));
}

void TestFindAndReserve() {
    ResetFakes();
    ResetCover();
    Raw ped, otherPed, building;
    SetEntityPos(ped, CVector(0, 0, 0));
    CCoverPoint& point = CCover::m_aPoints[0];
    point.m_Type = 3;
    point.m_pEntity = (CEntity*)building.b;
    point.m_Coors = CVector(5, 0, 0);
    point.m_CoverDirection = 0; // threat must be at y < 0 side
    CCover::m_NumPoints = 1;
    CVector threat(5, -10, 0);
    CCoverPoint* found =
        CCover::FindAndReserveCoverPoint((CPed*)ped.b, threat,
                                         false);
    assert(found == &point);
    assert(point.m_pPedsUsingThisCover[0] == (CPed*)ped.b);
    assert(g_registerCalls == 1);
    // Now occupied for another ped.
    assert(CCover::FindAndReserveCoverPoint((CPed*)otherPed.b,
                                            threat, false) ==
           nullptr);
    // Threat on the wrong side.
    point.m_pPedsUsingThisCover[0] = nullptr;
    CVector threat2(5, 10, 0);
    assert(CCover::FindAndReserveCoverPoint((CPed*)ped.b, threat2,
                                            false) == nullptr);
    // checkThreat: point farther from threat than ped + 4.
    point.m_Coors = CVector(14, 0, 0);
    CVector threat3(0, -1, 0);
    assert(CCover::FindAndReserveCoverPoint((CPed*)ped.b, threat3,
                                            true) == nullptr);
    assert(CCover::FindAndReserveCoverPoint((CPed*)ped.b, threat3,
                                            false) == &point);

    // Vehicle point quirk: both slots occupied still returns
    // the point, unreserved; only slot 0 occupied is skipped.
    ResetCover();
    ResetFakes();
    Raw vehicle, pedA, pedB;
    SetEntityPos(vehicle, CVector(3, 0, 0));
    CCoverPoint& vpoint = CCover::m_aPoints[0];
    vpoint.m_Type = 2;
    vpoint.m_pEntity = (CEntity*)vehicle.b;
    vpoint.m_pPedsUsingThisCover[0] = (CPed*)pedA.b;
    vpoint.m_pPedsUsingThisCover[1] = (CPed*)pedB.b;
    CCover::m_NumPoints = 1;
    CVector anyThreat(0, 0, 0);
    assert(CCover::FindAndReserveCoverPoint((CPed*)ped.b,
                                            anyThreat, false) ==
           &vpoint);
    assert(vpoint.m_pPedsUsingThisCover[0] == (CPed*)pedA.b);
    vpoint.m_pPedsUsingThisCover[1] = nullptr;
    assert(CCover::FindAndReserveCoverPoint((CPed*)ped.b,
                                            anyThreat, false) ==
           nullptr);

    // Lost entity is freed during the scan.
    vpoint.m_pEntity = nullptr;
    vpoint.m_pPedsUsingThisCover[0] = nullptr;
    assert(CCover::FindAndReserveCoverPoint((CPed*)ped.b,
                                            anyThreat, false) ==
           nullptr);
    assert(vpoint.m_Type == 0);
    assert(CCover::m_NumPoints == 0);
}

void TestFindCoordinates() {
    ResetFakes();
    ResetCover();
    Raw ped, otherPed, entity;
    SetEntityPos(ped, CVector(0, 0, 0));
    SetModelIndex(entity);
    SetModelInfo(10.0f);
    CCoverPoint point{};
    point.m_pPedsUsingThisCover[0] = (CPed*)ped.b;
    CVector threat(10, 0, 0), out(-1, -1, -1);

    point.m_Type = 3;
    point.m_Coors = CVector(4, 5, 6);
    assert(CCover::FindCoordinatesCoverPoint(&point, (CPed*)ped.b,
                                             threat, out));
    assert(Near(out.x, 4) && Near(out.y, 5) && Near(out.z, 6));
    assert(!CCover::FindCoordinatesCoverPoint(
        &point, (CPed*)otherPed.b, threat, out));

    // Type 1: radius = max(boxMax.x, boxMax.y) + 0.4 = 3.4,
    // out = entityPos - dirToThreat * radius.
    point.m_Type = 1;
    point.m_pEntity = (CEntity*)entity.b;
    SetEntityPos(entity, CVector(0, 0, 0));
    assert(CCover::FindCoordinatesCoverPoint(&point, (CPed*)ped.b,
                                             threat, out));
    assert(Near(out.x, -3.4f) && Near(out.y, 0));

    // Type 2: nearer of the two behind-box points.
    point.m_Type = 2;
    g_behindPoints[0] = CVector(5, 0, 0);
    g_behindPoints[1] = CVector(1, 0, 0);
    assert(CCover::FindCoordinatesCoverPoint(&point, (CPed*)ped.b,
                                             threat, out));
    assert(Near(out.x, 1));
    assert(g_behindCalls == 1);
    assert(Near(g_behindFloat, 1000000.0f));
    g_behindCount = 1;
    assert(!CCover::FindCoordinatesCoverPoint(&point, (CPed*)ped.b,
                                              threat, out));
    point.m_pEntity = nullptr;
    assert(!CCover::FindCoordinatesCoverPoint(&point, (CPed*)ped.b,
                                              threat, out));
}

void TestUpdatePrune() {
    ResetFakes();
    ResetCover();
    Raw object, objectMatrix, vehicle, building;
    SetEntityPos(object, CVector(0, 0, 0));
    SetMatrix(object, objectMatrix, CVector(0, 0, 0), 0.5f);
    SetEntityPos(vehicle, CVector(0, 0, 0));
    Put<CVector>(vehicle.b, 0x68, CVector(1, 0, 0)); // fast
    CCover::m_aPoints[0].m_Type = 1;
    CCover::m_aPoints[0].m_pEntity = (CEntity*)object.b;
    CCover::m_aPoints[1].m_Type = 2;
    CCover::m_aPoints[1].m_pEntity = (CEntity*)vehicle.b;
    CCover::m_aPoints[2].m_Type = 3;
    CCover::m_aPoints[2].m_pEntity = nullptr;
    CCover::m_aPoints[3].m_Type = 3;
    CCover::m_aPoints[3].m_pEntity = (CEntity*)building.b;
    CCover::m_NumPoints = 4;
    CCover::Update();
    assert(CCover::m_aPoints[0].m_Type == 0);
    assert(CCover::m_aPoints[1].m_Type == 0);
    assert(CCover::m_aPoints[2].m_Type == 0);
    assert(CCover::m_aPoints[3].m_Type == 3);
    assert(CCover::m_NumPoints == 1);
    // Entity pointer left stale on prune.
    assert(CCover::m_aPoints[0].m_pEntity == (CEntity*)object.b);
}

struct PoolFixture {
    alignas(16) unsigned char storage[2 * 0xC68];
    int8 flags[2];
    Raw pool;
    PoolFixture() {
        std::memset(storage, 0, sizeof(storage));
        flags[0] = flags[1] = 0;
        Put<void*>(pool.b, 0x0, storage);
        Put<void*>(pool.b, 0x8, flags);
        Put<int32>(pool.b, 0x10, 2);
    }
};

void TestUpdateVehicleScan() {
    ResetFakes();
    ResetCover();
    PoolFixture fixture;
    g_vehiclePool = fixture.pool.b;
    g_frameCounter = 26;
    // Slot 1 free, slot 0 a stopped car near the player.
    fixture.flags[1] = -1;
    unsigned char* veh = fixture.storage;
    Put<CVector>(veh, 0x8, CVector(5, 0, 0));
    Put<uint8>(veh, 0x56E, 0x4);
    CCover::Update();
    assert(CCover::m_NumPoints == 1);
    assert(CCover::m_aPoints[0].m_Type == 2);
    assert(CCover::m_aPoints[0].m_pEntity == (CEntity*)veh);
    // Moving vehicle: its point is pruned and not re-added.
    Put<CVector>(veh, 0x68, CVector(1, 0, 0));
    CCover::Update();
    assert(CCover::m_NumPoints == 0);
    assert(CCover::m_aPoints[0].m_Type == 0);
}

void TestUpdateObjectScan() {
    ResetFakes();
    ResetCover();
    PoolFixture fixture;
    g_objectPool = fixture.pool.b;
    g_frameCounter = 28;
    fixture.flags[1] = -1;
    unsigned char* object = fixture.storage;
    Raw matrix;
    Put<CVector>(object, 0x8, CVector(5, 0, 0));
    std::memset(matrix.b, 0, sizeof(matrix.b));
    Put<CVector>(matrix.b, 0x30, CVector(5, 0, 0));
    Put<float>(matrix.b, 0x28, 1.0f);
    Put<void*>(object, 0x18, matrix.b);
    CCover::Update();
    assert(CCover::m_NumPoints == 1);
    assert(CCover::m_aPoints[0].m_Type == 1);
    // Tilted object (zz <= 0.95) is skipped.
    ResetCover();
    g_objectPool = fixture.pool.b;
    g_frameCounter = 28;
    Put<float>(matrix.b, 0x28, 0.9f);
    CCover::Update();
    assert(CCover::m_NumPoints == 0);
}

struct TestNode {
    void* item;
    TestNode* next;
    TestNode* prev;
};

void TestUpdateBuildingScan() {
    ResetFakes();
    ResetCover();
    g_frameCounter = 5;
    SetModelInfo(10.0f, 0);
    // Far processed building with a cover point: both go.
    Raw farBuilding;
    SetEntityPos(farBuilding, CVector(1000, 0, 0));
    SetModelIndex(farBuilding);
    TestNode* farNode = (TestNode*)std::malloc(sizeof(TestNode));
    farNode->item = farBuilding.b;
    farNode->next = farNode->prev = nullptr;
    CCover::m_ListOfProcessedBuildings.m_pHead = farNode;
    CCover::m_aPoints[0].m_Type = 3;
    CCover::m_aPoints[0].m_pEntity = (CEntity*)farBuilding.b;
    CCover::m_NumPoints = 1;
    // Near building in sector (60,60).
    Raw nearBuilding;
    SetEntityPos(nearBuilding, CVector(0, 0, 0));
    SetModelIndex(nearBuilding);
    TestNode sectorNode{nearBuilding.b, nullptr, nullptr};
    unsigned char* sector = g_sectors + (60 * 120 + 60) * 16;
    Put<void*>(sector, 0, &sectorNode);

    CCover::Update();
    assert(CCover::m_aPoints[0].m_Type == 0);
    assert(CCover::m_NumPoints == 0);
    assert(g_nodeDeleteCalls == 1);
    assert(g_nodeNewCalls == 1);
    TestNode* head =
        (TestNode*)CCover::m_ListOfProcessedBuildings.m_pHead;
    assert(head != nullptr);
    assert(head->item == nearBuilding.b);
    assert(head->next == nullptr && head->prev == nullptr);
    assert(Get<uint16>(nearBuilding.b, 0x48) == 8); // scan code
    assert(g_scanCode == 8);
    std::free(head);
    CCover::m_ListOfProcessedBuildings.m_pHead = nullptr;

    // In a vehicle: sector scan is skipped entirely.
    ResetCover();
    ResetFakes();
    g_frameCounter = 5;
    g_playerVehicle = nearBuilding.b;
    Put<void*>(sector, 0, &sectorNode);
    CCover::Update();
    assert(g_nodeNewCalls == 0);
    assert(CCover::m_ListOfProcessedBuildings.m_pHead == nullptr);
}

} // namespace

int main() {
    TestInitAndAdd();
    TestRemoveAndProvide();
    TestDirections();
    TestTriangles();
    TestBuildingPoints();
    TestFindAndReserve();
    TestFindCoordinates();
    TestUpdatePrune();
    TestUpdateVehicleScan();
    TestUpdateObjectScan();
    TestUpdateBuildingScan();
    std::printf("test_cover: OK\n");
    return 0;
}
