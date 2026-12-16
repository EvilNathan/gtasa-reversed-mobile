// Host tests for CFormation (source/game/Task/Formation.cpp).
// Recording-free fakes for the already-reversed externals
// (weak, attribute in front of the definition); there are
// no not-yet-reversed externals. No libc/libm/std:: stubs.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <limits>

#include "game/Core/Pools.h"
#include "game/Maths/Matrix.h"
#include "game/Task/Formation.h"

// Globals the .cpp reads via asm labels / Pools.h.
void* g_modelInfoPtrs[256]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
CVehiclePool* CPools::ms_pVehiclePool;
CObjectPool* CPools::ms_pObjectPool;

namespace {

struct Raw {
    alignas(16) char b[0x900];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }
bool NearVec(const CVector& v, float x, float y, float z) {
    return Near(v.x, x) && Near(v.y, y) && Near(v.z, z);
}

uint8 g_canCover = 1;
Raw g_modelInfo, g_colModel;
CMatrix g_vehicleMatrix, g_objectMatrix;
alignas(16) unsigned char g_vehicleStorage[3 * 0xC68];
alignas(16) unsigned char g_objectStorage[3 * 0x220];
uint8 g_vehicleFlags[3];
uint8 g_objectFlags[3];
CVehiclePool g_vehiclePool;
CObjectPool g_objectPool;

void SetIdentity(CMatrix& m, CVector t) {
    m = CMatrix();
    m.xx = 1.0f;
    m.yy = 1.0f;
    m.zz = 1.0f;
    m.tx = t.x;
    m.ty = t.y;
    m.tz = t.z;
}

// ModelInfo at index 3; colModel box min +0x00, max +0x0C,
// sphere centre +0x18.
void SetColBox(CVector boxMin, CVector boxMax) {
    std::memset(g_modelInfo.b, 0, sizeof(g_modelInfo.b));
    std::memset(g_colModel.b, 0, sizeof(g_colModel.b));
    Put<void*>(g_modelInfo.b, 0x30, g_colModel.b);
    Put<CVector>(g_colModel.b, 0x0, boxMin);
    Put<CVector>(g_colModel.b, 0xC, boxMax);
    Put<CVector>(g_colModel.b, 0x18, CVector(0, 0, 0));
    g_modelInfoPtrs[3] = g_modelInfo.b;
}

void Reset() {
    CFormation::m_Destinations = CPointList();
    CFormation::m_DestinationPeds = CPedList();
    CFormation::m_Peds = CPedList();
    for (int i = 0; i < 8; ++i) {
        CFormation::m_aPedLinkToDestinations[i] = 777;
        CFormation::m_aFinalPedLinkToDestinations[i] = 777;
    }
    g_canCover = 1;
    std::memset(g_modelInfoPtrs, 0, sizeof(g_modelInfoPtrs));
    std::memset(g_vehicleStorage, 0, sizeof(g_vehicleStorage));
    std::memset(g_objectStorage, 0, sizeof(g_objectStorage));
    std::memset(g_vehicleFlags, 0, sizeof(g_vehicleFlags));
    std::memset(g_objectFlags, 0, sizeof(g_objectFlags));
    g_vehiclePool.m_aStorage =
        reinterpret_cast<CPlane*>(g_vehicleStorage);
    g_vehiclePool.m_aFlags = g_vehicleFlags;
    g_vehiclePool.m_nSize = 0;
    g_objectPool.m_aStorage =
        reinterpret_cast<CCutsceneObject*>(g_objectStorage);
    g_objectPool.m_aFlags = g_objectFlags;
    g_objectPool.m_nSize = 0;
    CPools::ms_pVehiclePool = &g_vehiclePool;
    CPools::ms_pObjectPool = &g_objectPool;
    SetIdentity(g_vehicleMatrix, CVector(0, 0, 0));
    SetIdentity(g_objectMatrix, CVector(0, 0, 0));
}

CPed* MakePed(Raw& raw, CVector pos, float heading = 0.0f) {
    std::memset(raw.b, 0, sizeof(raw.b));
    Put<CVector>(raw.b, 0x8, pos); // inline pos, no matrix
    Put<float>(raw.b, 0x6C4, heading);
    return reinterpret_cast<CPed*>(raw.b);
}

CPedList MakeList(CPed* a = nullptr, CPed* b = nullptr,
                  CPed* c = nullptr, CPed* d = nullptr,
                  CPed* e = nullptr) {
    CPedList list;
    CPed* members[5] = {a, b, c, d, e};
    for (CPed* member : members) {
        if (member)
            list.m_aMembers[list.m_nMembers++] = member;
    }
    return list;
}

void SetDestinations(const CVector* points, int count) {
    CFormation::m_Destinations = CPointList();
    CFormation::m_Destinations.m_nPoints = count;
    for (int i = 0; i < count; ++i)
        CFormation::m_Destinations.m_aPoints[i] = points[i];
}

void TestGenerateGather() {
    Reset();
    Raw leader;
    CPed* leaderPed = MakePed(leader, CVector(10, 20, 3));
    CFormation::m_Destinations.m_aPointHasBeenClaimed[0] = true;

    CPedList one;
    one.m_nMembers = 1;
    CFormation::GenerateGatherDestinations(&one, leaderPed);
    assert(CFormation::m_Destinations.m_nPoints == 1);
    assert(!CFormation::m_Destinations.m_aPointHasBeenClaimed[0]);
    // heading 0, angle pi/2, radius 1.25: +x from leader.
    assert(NearVec(CFormation::m_Destinations.m_aPoints[0],
                   11.25f, 20, 3));

    CPedList two;
    two.m_nMembers = 2;
    CFormation::GenerateGatherDestinations(&two, leaderPed);
    assert(CFormation::m_Destinations.m_nPoints == 2);
    assert(NearVec(CFormation::m_Destinations.m_aPoints[0],
                   11.5f, 20, 3));
    assert(NearVec(CFormation::m_Destinations.m_aPoints[1],
                   8.5f, 20, 3));

    CPedList five;
    five.m_nMembers = 5;
    CFormation::GenerateGatherDestinations(&five, leaderPed);
    assert(CFormation::m_Destinations.m_nPoints == 5);
    // Radius 2.5 past the table; first angle pi/5.
    assert(NearVec(CFormation::m_Destinations.m_aPoints[0],
                   10 + 2.5f * std::sin(0.6283185f),
                   20 + 2.5f * std::cos(0.6283185f), 3));

    CPedList none;
    none.m_nMembers = 0;
    CFormation::GenerateGatherDestinations(&none, leaderPed);
    assert(CFormation::m_Destinations.m_nPoints == 0);
    none.m_nMembers = -3;
    CFormation::GenerateGatherDestinations(&none, leaderPed);
    assert(CFormation::m_Destinations.m_nPoints == 0);

    CPedList many;
    many.m_nMembers = 30;
    CFormation::GenerateGatherDestinations(&many, leaderPed);
    assert(CFormation::m_Destinations.m_nPoints == 24);
}

void TestAroundCar() {
    Reset();
    SetColBox(CVector(-1, -2, 0), CVector(1, 2, 1));
    Raw vehicle;
    Put<int16>(vehicle.b, 0x32, 3);
    SetIdentity(g_vehicleMatrix, CVector(100, 0, 5));
    Put<void*>(vehicle.b, 0x18, &g_vehicleMatrix);
    CVehicle* car = reinterpret_cast<CVehicle*>(vehicle.b);
    // halfWidth = boxMax.x + 1.5 = 2.5, length = 4.

    CPedList one;
    one.m_nMembers = 1;
    CFormation::GenerateGatherDestinations_AroundCar(&one, car);
    assert(CFormation::m_Destinations.m_nPoints == 1);
    assert(NearVec(CFormation::m_Destinations.m_aPoints[0],
                   102.5f, 2, 5));

    CPedList four;
    four.m_nMembers = 4;
    CFormation::GenerateGatherDestinations_AroundCar(&four, car);
    assert(CFormation::m_Destinations.m_nPoints == 4);
    assert(NearVec(CFormation::m_Destinations.m_aPoints[0],
                   97.5f, 2, 5));
    assert(NearVec(CFormation::m_Destinations.m_aPoints[1],
                   97.5f, 0, 5));
    assert(NearVec(CFormation::m_Destinations.m_aPoints[2],
                   102.5f, 2, 5));
    assert(NearVec(CFormation::m_Destinations.m_aPoints[3],
                   102.5f, 0, 5));

    CPedList three;
    three.m_nMembers = 3;
    CFormation::GenerateGatherDestinations_AroundCar(&three, car);
    assert(CFormation::m_Destinations.m_nPoints == 3);
    assert(NearVec(CFormation::m_Destinations.m_aPoints[0],
                   97.5f, 2, 5));
    assert(NearVec(CFormation::m_Destinations.m_aPoints[2],
                   102.5f, 0, 5));

    // Scaled basis vectors are normalised first.
    g_vehicleMatrix.xx = 2.0f;
    g_vehicleMatrix.yy = 3.0f;
    CFormation::GenerateGatherDestinations_AroundCar(&one, car);
    assert(NearVec(CFormation::m_Destinations.m_aPoints[0],
                   102.5f, 2, 5));

    CPedList none;
    none.m_nMembers = 0;
    CFormation::GenerateGatherDestinations_AroundCar(&none, car);
    assert(CFormation::m_Destinations.m_nPoints == 0);
}

void TestFindNearest() {
    Reset();
    const CVector points[3] = {CVector(3, 4, 0), CVector(1, 0, 0),
                               CVector(0, 0, 2)};
    SetDestinations(points, 3);
    CFormation::m_Destinations.m_aPointHasBeenClaimed[1] = true;
    float dist = 10.0f;
    const int best = CFormation::FindNearestAvailableDestination(
        CVector(0, 0, 0), dist);
    assert(best == 2);
    assert(Near(dist, 12.0f)); // added, not assigned

    CFormation::m_Destinations.m_aPointHasBeenClaimed[0] = true;
    CFormation::m_Destinations.m_aPointHasBeenClaimed[2] = true;
    dist = 0.0f;
    assert(CFormation::FindNearestAvailableDestination(
               CVector(0, 0, 0), dist) == -1);
    assert(dist == 10000000.0f);

    // NaN distance is taken as best (b.ge skip quirk).
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const CVector nanPoints[2] = {CVector(1, 0, 0),
                                  CVector(nan, 0, 0)};
    SetDestinations(nanPoints, 2);
    dist = 0.0f;
    assert(CFormation::FindNearestAvailableDestination(
               CVector(0, 0, 0), dist) == 1);
    assert(std::isnan(dist));
}

void TestDistribute() {
    Reset();
    Raw a, b;
    CPedList list = MakeList(MakePed(a, CVector(0, 0, 0)),
                             MakePed(b, CVector(10, 0, 0)));
    const CVector dests[2] = {CVector(0, 10, 0),
                              CVector(10, 10, 0)};
    SetDestinations(dests, 2);
    CFormation::DistributeDestinations(&list);
    assert(CFormation::m_Peds.m_nMembers == 2);
    assert(CFormation::m_aFinalPedLinkToDestinations[0] == 0);
    assert(CFormation::m_aFinalPedLinkToDestinations[1] == 1);
    assert(CFormation::m_Destinations
               .m_aPointHasBeenClaimed[0]);
    assert(CFormation::m_Destinations
               .m_aPointHasBeenClaimed[1]);
    // Link 7 is never reset by the outer loop.
    assert(CFormation::m_aPedLinkToDestinations[7] == 777);

    // Scale: ped spread 1, destination spread 5.
    Reset();
    list = MakeList(MakePed(a, CVector(0, 0, 0)),
                    MakePed(b, CVector(2, 0, 0)));
    const CVector wide[2] = {CVector(0, 0, 0), CVector(10, 0, 0)};
    SetDestinations(wide, 2);
    CFormation::DistributeDestinations(&list);
    assert(CFormation::m_aFinalPedLinkToDestinations[0] == 0);
    assert(CFormation::m_aFinalPedLinkToDestinations[1] == 1);

    // No destinations: link -1, claimed[-1] byte written,
    // final links not copied (total 1e7 not < best init).
    Reset();
    list = MakeList(MakePed(a, CVector(0, 0, 0)));
    SetDestinations(nullptr, 0);
    CFormation::m_Destinations.m_aPoints[23] = CVector(0, 0, 0);
    CFormation::DistributeDestinations(&list);
    assert(CFormation::m_aPedLinkToDestinations[0] == -1);
    assert(CFormation::m_aFinalPedLinkToDestinations[0] == 777);
    const uint8* destBytes = reinterpret_cast<const uint8*>(
        &CFormation::m_Destinations);
    assert(destBytes[0x123] == 1);

    // Zero peds: early return, claimed flags untouched.
    Reset();
    CPedList empty;
    SetDestinations(dests, 2);
    CFormation::m_Destinations.m_aPointHasBeenClaimed[0] = true;
    CFormation::DistributeDestinations(&empty);
    assert(CFormation::m_Destinations
               .m_aPointHasBeenClaimed[0]);
    assert(CFormation::m_aFinalPedLinkToDestinations[0] == 777);
}

void TestCoverPointsDistribute() {
    Reset();
    Raw a, b;
    // A is between threat and destination (skipped), B
    // beyond it scores 1.
    CPedList list = MakeList(MakePed(a, CVector(5, 0, 0)),
                             MakePed(b, CVector(20, 0, 0)));
    const CVector dests[1] = {CVector(10, 0, 0)};
    SetDestinations(dests, 1);
    CFormation::DistributeDestinations_CoverPoints(
        &list, CVector(0, 0, 0));
    assert(CFormation::m_aFinalPedLinkToDestinations[0] == -1);
    assert(CFormation::m_aFinalPedLinkToDestinations[1] == 0);

    // Low score (<= 0.4) is not assigned.
    Reset();
    list = MakeList(MakePed(a, CVector(0, 10, 0)));
    SetDestinations(dests, 1);
    CFormation::DistributeDestinations_CoverPoints(
        &list, CVector(0, 0, 0));
    assert(CFormation::m_aFinalPedLinkToDestinations[0] == -1);

    // One ped cannot take two destinations.
    Reset();
    list = MakeList(MakePed(b, CVector(20, 0, 0)));
    const CVector two[2] = {CVector(10, 0, 0), CVector(11, 0, 0)};
    SetDestinations(two, 2);
    CFormation::DistributeDestinations_CoverPoints(
        &list, CVector(0, 0, 0));
    assert(CFormation::m_aFinalPedLinkToDestinations[0] == 0);

    // No destinations: final links reset to -1.
    Reset();
    SetDestinations(nullptr, 0);
    CFormation::DistributeDestinations_CoverPoints(
        &list, CVector(0, 0, 0));
    assert(CFormation::m_aFinalPedLinkToDestinations[0] == -1);
    assert(CFormation::m_aFinalPedLinkToDestinations[7] == -1);

    // Zero peds: final links untouched.
    Reset();
    CPedList empty;
    CFormation::DistributeDestinations_CoverPoints(
        &empty, CVector(0, 0, 0));
    assert(CFormation::m_aFinalPedLinkToDestinations[0] == 777);
}

void TestPedsToAttack() {
    Reset();
    Raw t0, t1, a, b, c;
    CFormation::m_DestinationPeds = MakeList(
        MakePed(t0, CVector(0, 0, 0)),
        MakePed(t1, CVector(100, 0, 0)));
    CPedList list = MakeList(MakePed(a, CVector(1, 0, 0)),
                             MakePed(b, CVector(2, 0, 0)),
                             MakePed(c, CVector(3, 0, 0)));
    // perTarget = max(ceil(3/2), 2) = 2.
    CFormation::DistributeDestinations_PedsToAttack(&list);
    assert(CFormation::m_aFinalPedLinkToDestinations[0] == 0);
    assert(CFormation::m_aFinalPedLinkToDestinations[1] == 0);
    assert(CFormation::m_aFinalPedLinkToDestinations[2] == 1);

    // Single target takes all (perTarget = ceil(3/1) = 3).
    Reset();
    CFormation::m_DestinationPeds =
        MakeList(MakePed(t0, CVector(0, 0, 0)));
    CFormation::DistributeDestinations_PedsToAttack(&list);
    assert(CFormation::m_aFinalPedLinkToDestinations[0] == 0);
    assert(CFormation::m_aFinalPedLinkToDestinations[2] == 0);

    // No targets: links stay -1 (guarded undefined case).
    Reset();
    CFormation::DistributeDestinations_PedsToAttack(&list);
    assert(CFormation::m_aFinalPedLinkToDestinations[0] == -1);

    // Zero peds: untouched.
    Reset();
    CPedList empty;
    CFormation::DistributeDestinations_PedsToAttack(&empty);
    assert(CFormation::m_aFinalPedLinkToDestinations[0] == 777);
}

void TestReturn() {
    Reset();
    Raw a, b, t0, t1;
    CPed* pedA = MakePed(a, CVector(0, 0, 0));
    CPed* pedB = MakePed(b, CVector(0, 0, 0));
    CPed* target0 = MakePed(t0, CVector(0, 0, 0));
    CPed* target1 = MakePed(t1, CVector(0, 0, 0));
    CFormation::m_Peds = MakeList(pedA, pedB, pedA);
    CFormation::m_DestinationPeds = MakeList(target0, target1);
    CFormation::m_aFinalPedLinkToDestinations[0] = -1;
    CFormation::m_aFinalPedLinkToDestinations[1] = 1;
    CFormation::m_aFinalPedLinkToDestinations[2] = 0;
    const CVector dests[3] = {CVector(1, 1, 1), CVector(2, 2, 2),
                              CVector(3, 3, 3)};
    SetDestinations(dests, 3);

    CPed* out = nullptr;
    CFormation::ReturnTargetPedForPed(pedB, &out);
    assert(out == target1);
    out = nullptr;
    // First A has a negative link; the duplicate wins.
    CFormation::ReturnTargetPedForPed(pedA, &out);
    assert(out == target0);
    Raw unknown;
    out = target0;
    CFormation::ReturnTargetPedForPed(
        MakePed(unknown, CVector(0, 0, 0)), &out);
    assert(out == target0); // unchanged

    CFormation::m_aFinalPedLinkToDestinations[1] = 2;
    CVector dest(-9, -9, -9);
    assert(CFormation::ReturnDestinationForPed(pedB, dest));
    assert(NearVec(dest, 3, 3, 3));
    // Count is ignored by the fixed 24-entry scan.
    CFormation::m_Peds.m_nMembers = 0;
    dest = CVector(-9, -9, -9);
    assert(CFormation::ReturnDestinationForPed(pedB, dest));
    assert(NearVec(dest, 3, 3, 3));
    dest = CVector(-9, -9, -9);
    assert(!CFormation::ReturnDestinationForPed(
        MakePed(unknown, CVector(0, 0, 0)), dest));
    assert(NearVec(dest, -9, -9, -9));
}

void TestBehindBox() {
    Reset();
    CMatrix matrix;
    SetIdentity(matrix, CVector(0, 0, 0));
    const CVector boxMin(-1, -2, 0);
    const CVector boxMax(1, 2, 0);
    CPointList list;
    // sphereCentre is never read: nullptr is fine.
    CFormation::FindCoverPointsBehindBox(
        &list, CVector(10, 0, 0), &matrix, nullptr, &boxMin,
        &boxMax, 100.0f);
    assert(list.m_nPoints == 2);
    assert(NearVec(list.m_aPoints[0], -1.7469f, 1.0679f, 0));
    assert(NearVec(list.m_aPoints[1], -0.7354f, -2.1471f, 0));

    // Height gate: |threat.z - tz| >= 7 adds nothing.
    list = CPointList();
    CFormation::FindCoverPointsBehindBox(
        &list, CVector(10, 0, 7), &matrix, nullptr, &boxMin,
        &boxMax, 100.0f);
    assert(list.m_nPoints == 0);

    // Radius gate per adjacent corner.
    list = CPointList();
    CFormation::FindCoverPointsBehindBox(
        &list, CVector(10, 0, 0), &matrix, nullptr, &boxMin,
        &boxMax, 10.0f);
    assert(list.m_nPoints == 1);
    assert(NearVec(list.m_aPoints[0], -0.7354f, -2.1471f, 0));

    // Full list: nothing added.
    list = CPointList();
    list.m_nPoints = 24;
    CFormation::FindCoverPointsBehindBox(
        &list, CVector(10, 0, 0), &matrix, nullptr, &boxMin,
        &boxMax, 100.0f);
    assert(list.m_nPoints == 24);
}

void SetupVehicleSlot(int slot, int32 type, CVector speed) {
    unsigned char* vehicle = g_vehicleStorage + slot * 0xC68;
    std::memset(vehicle, 0, 0xC68);
    Put<int16>(vehicle, 0x32, 3);
    Put<int32>(vehicle, 0x734, type);
    Put<CVector>(vehicle, 0x68, speed);
    Put<void*>(vehicle, 0x18, &g_vehicleMatrix);
}
void SetupObjectSlot(int slot, CVector pos, float zz) {
    unsigned char* object = g_objectStorage + slot * 0x220;
    std::memset(object, 0, 0x220);
    Put<CVector>(object, 0x8, pos);
    SetIdentity(g_objectMatrix, pos);
    g_objectMatrix.zz = zz;
    Put<void*>(object, 0x18, &g_objectMatrix);
}

void TestFindCoverPoints() {
    Reset();
    SetColBox(CVector(-1, -2, 0), CVector(1, 2, 1));
    SetupVehicleSlot(0, 0, CVector(0, 0, 0));
    g_vehicleFlags[1] = 0x80; // free slot, skipped
    g_vehiclePool.m_nSize = 2;
    SetupObjectSlot(0, CVector(5, 0, 0), 1.0f);
    g_objectPool.m_nSize = 1;
    CFormation::FindCoverPoints(CVector(10, 0, 0), 100.0f);
    // Two vehicle points, then the object point 1 unit
    // past the object away from the threat.
    assert(CFormation::m_Destinations.m_nPoints == 3);
    assert(NearVec(CFormation::m_Destinations.m_aPoints[2],
                   4, 0, 0));

    // Moving vehicle, wrong type, tall box: all rejected.
    SetupVehicleSlot(0, 0, CVector(1, 0, 0));
    g_objectPool.m_nSize = 0;
    CFormation::FindCoverPoints(CVector(10, 0, 0), 100.0f);
    assert(CFormation::m_Destinations.m_nPoints == 0);
    SetupVehicleSlot(0, 1, CVector(0, 0, 0));
    CFormation::FindCoverPoints(CVector(10, 0, 0), 100.0f);
    assert(CFormation::m_Destinations.m_nPoints == 0);
    SetupVehicleSlot(0, 0, CVector(0, 0, 0));
    SetColBox(CVector(-1, -2, 0), CVector(1, 2, 2));
    CFormation::FindCoverPoints(CVector(10, 0, 0), 100.0f);
    assert(CFormation::m_Destinations.m_nPoints == 0);
    SetColBox(CVector(-1, -2, 0), CVector(1, 2, 1));

    // Object gates: zz, CanBeUsed bit 0, radius.
    g_vehiclePool.m_nSize = 0;
    g_objectPool.m_nSize = 1;
    SetupObjectSlot(0, CVector(5, 0, 0), 0.5f);
    CFormation::FindCoverPoints(CVector(10, 0, 0), 100.0f);
    assert(CFormation::m_Destinations.m_nPoints == 0);
    SetupObjectSlot(0, CVector(5, 0, 0), 1.0f);
    g_canCover = 2; // bit 0 clear
    CFormation::FindCoverPoints(CVector(10, 0, 0), 100.0f);
    assert(CFormation::m_Destinations.m_nPoints == 0);
    g_canCover = 3;
    CFormation::FindCoverPoints(CVector(10, 0, 0), 100.0f);
    assert(CFormation::m_Destinations.m_nPoints == 1);
    CFormation::FindCoverPoints(CVector(10, 0, 0), 4.0f);
    assert(CFormation::m_Destinations.m_nPoints == 0);

    // Empty pools still clear previous destinations.
    g_objectPool.m_nSize = 0;
    CFormation::m_Destinations.m_nPoints = 5;
    CFormation::m_Destinations.m_aPointHasBeenClaimed[0] = true;
    CFormation::FindCoverPoints(CVector(10, 0, 0), 100.0f);
    assert(CFormation::m_Destinations.m_nPoints == 0);
    assert(!CFormation::m_Destinations.m_aPointHasBeenClaimed[0]);
}

} // namespace

// --- weak stubs: already reversed elsewhere --------------------
__attribute__((weak)) CMatrix::~CMatrix() {}
__attribute__((weak)) CMatrix&
CMatrix::operator=(const CMatrix& other) {
    std::memcpy(this, &other, sizeof(CMatrix));
    return *this;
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
__attribute__((weak)) CVector
operator*(const CMatrix& m, const CVector& v) {
    return CVector(m.tx + m.xx * v.x + m.xy * v.y + m.xz * v.z,
                   m.ty + m.yx * v.x + m.yy * v.y + m.yz * v.z,
                   m.tz + m.zx * v.x + m.zy * v.y + m.zz * v.z);
}
__attribute__((weak)) uint8 StubCanCover(void*)
    asm("_ZN7CObject26CanBeUsedToTakeCoverBehindEv");
__attribute__((weak)) uint8 StubCanCover(void*) {
    return g_canCover;
}

int main() {
    TestGenerateGather();
    TestAroundCar();
    TestFindNearest();
    TestDistribute();
    TestCoverPointsDistribute();
    TestPedsToAttack();
    TestReturn();
    TestBehindBox();
    TestFindCoverPoints();
    std::printf("test_formation: all tests passed\n");
    return 0;
}
