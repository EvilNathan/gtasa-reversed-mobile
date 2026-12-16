// Host tests for CTaskUtilityLineUpPedWithCar
// (source/game/Task/TaskUtilityLineUpPedWithCar.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front,
// out-of-line), the rest are strong and live only here. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs; vptr is
// never asserted. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <initializer_list>

#include "game/Core/General.h"
#include "game/Core/Timer.h"
#include "game/Maths/Maths.h"
#include "game/Task/TaskUtilityLineUpPedWithCar.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            assert(cond);                                               \
        }                                                               \
    } while (0)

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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }
bool VecNear(const CVector& v, float x, float y, float z) {
    return Near(v.x, x) && Near(v.y, y) && Near(v.z, z);
}

Raw g_vehicle, g_ped, g_handling, g_modelInfo, g_structure, g_anim,
    g_hierarchy;
CMatrix g_vehMat, g_pedMat;
void* g_vtable[0x40];
float g_height = 0.5f;
float HeightFn(const void*) { return g_height; }

int g_getGroupCalls = 0;
int32 g_getGroupAnim = -1;
float g_critResult = 0.0f;
int g_critCalls = 0;
int g_offsetCalls = 0;
int32 g_offsetIndex[8] = {};
CVector g_offsetResult{1.0f, 2.0f, 3.0f};
int g_bikeCalls = 0;
CVector g_bikeA, g_bikeB;
uint8 g_upsideDown = 0;
int g_findZCalls = 0;
float g_findZResult = 0.0f;
bool g_findZSet = false;
int g_setMatrixCalls = 0;
CMatrix g_setMatrixArg;
int g_quatConvertCalls = 0;
int g_slerpCacheCalls = 0;
float g_cacheAngle = 1.0f;
int32 g_cacheFlag = 1;
float g_setRotateZArg = 0.0f;
float g_setRotateArgs[3] = {};

void Reset() {
    for (Raw* r : {&g_vehicle, &g_ped, &g_handling, &g_modelInfo,
                   &g_structure, &g_anim, &g_hierarchy})
        std::memset(r->b, 0, sizeof(r->b));
    g_vehMat = CMatrix{};
    g_pedMat = CMatrix{};
    g_vehMat.xx = 1.0f;
    g_vehMat.yy = 1.0f;
    g_vehMat.zz = 1.0f;
    g_vehMat.tx = 10.0f;
    g_vehMat.ty = 20.0f;
    g_vehMat.tz = 30.0f;
    g_pedMat.xx = 1.0f;
    g_pedMat.yy = 1.0f;
    g_pedMat.zz = 1.0f;
    g_pedMat.tx = 1.0f;
    g_pedMat.ty = 2.0f;
    g_pedMat.tz = 3.0f;
    std::memset(g_vtable, 0, sizeof(g_vtable));
    g_vtable[0x1B0 / 8] = reinterpret_cast<void*>(&HeightFn);
    Put<void*>(g_vehicle.b, 0, g_vtable);
    Put<void*>(g_vehicle.b, 0x18, &g_vehMat);
    Put<void*>(g_vehicle.b, 0x4A8, g_handling.b);
    Put<int16>(g_vehicle.b, 0x32, 100);
    Put<float>(g_handling.b, 0xD4, 0.5f); // seat offset dist
    Put<uint8>(g_handling.b, 0xDE, 2);    // anim group
    Put<void*>(g_ped.b, 0x18, &g_pedMat);
    Put<void*>(g_modelInfo.b, 0x90, g_structure.b);
    Put<int32>(g_modelInfo.b, 0x6C, 0);
    Put<CVector>(g_structure.b, 0x30, CVector(4.0f, 5.0f, 6.0f));
    Put<CVector>(g_structure.b, 0x3C, CVector(7.0f, 8.0f, 9.0f));
    Put<void*>(g_anim.b, 0x28, g_hierarchy.b);
    Put<float>(g_hierarchy.b, 0x18, 2.0f); // total time
    Put<float>(g_anim.b, 0x38, 1.0f);      // current time
    Put<float>(g_anim.b, 0x30, 0.25f);     // blend amount
    g_height = 0.5f;
    g_getGroupCalls = g_critCalls = g_offsetCalls = 0;
    g_bikeCalls = g_findZCalls = g_setMatrixCalls = 0;
    g_quatConvertCalls = g_slerpCacheCalls = 0;
    g_critResult = 0.0f;
    g_offsetResult = CVector(1.0f, 2.0f, 3.0f);
    g_upsideDown = 0;
    g_findZSet = false;
    g_cacheAngle = 1.0f;
    g_cacheFlag = 1;
    CTimer::m_snTimeInMilliseconds = 1000;
    CTimer::ms_fTimeStep = 1.0f;
}

CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CAnimBlendAssociation* Anim() {
    return reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
}
void SetAnimId(int16 id) { Put<int16>(g_anim.b, 0x44, id); }
} // namespace

// --- data externals (strong, test-only) -----------------------
void* ms_modelInfoPtrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
char m_vehicleAnimGroups[0x94 * 256]
    asm("_ZN21CVehicleAnimGroupData19m_vehicleAnimGroupsE");
uint32 CTimer::m_snTimeInMilliseconds;
float CTimer::ms_fTimeStep;

// --- already-reversed symbols: weak stubs ---------------------
__attribute__((weak)) CMatrix::CMatrix(const CMatrix& other) {
    std::memcpy(this, &other, sizeof(*this));
}
__attribute__((weak)) CMatrix::~CMatrix() {}
__attribute__((weak)) CMatrix&
CMatrix::operator=(const CMatrix& other) {
    std::memcpy(this, &other, sizeof(*this));
    return *this;
}
__attribute__((weak)) void CMatrix::SetRotateZ(float angle) {
    g_setRotateZArg = angle;
    xx = std::cos(angle);
    yy = std::cos(angle);
    zz = 1.0f;
    tx = ty = tz = 0.0f;
}
__attribute__((weak)) void CMatrix::SetRotateZOnly(float angle) {
    g_setRotateZArg = angle;
    xx = std::cos(angle);
    yy = std::cos(angle);
    zz = 1.0f;
}
__attribute__((weak)) void CMatrix::SetRotate(float x, float y,
                                              float z) {
    g_setRotateArgs[0] = x;
    g_setRotateArgs[1] = y;
    g_setRotateArgs[2] = z;
    tx = ty = tz = 0.0f;
}
__attribute__((weak)) RwMatrixTag*
CMatrix::CopyToRwMatrix(RwMatrixTag* rw) const {
    rw->right = RwV3d{xx, yx, zx};
    rw->up = RwV3d{xy, yy, zy};
    rw->at = RwV3d{xz, yz, zz};
    rw->pos = RwV3d{tx, ty, tz};
    return rw;
}
__attribute__((weak)) void CMatrix::UpdateMatrix(RwMatrixTag* rw) {
    xx = rw->right.x;
    yx = rw->right.y;
    zx = rw->right.z;
    xy = rw->up.x;
    yy = rw->up.y;
    zy = rw->up.z;
    xz = rw->at.x;
    yz = rw->at.y;
    zz = rw->at.z;
    tx = rw->pos.x;
    ty = rw->pos.y;
    tz = rw->pos.z;
    m_pRwMat = rw;
}
__attribute__((weak)) CVector Multiply3x3(const CMatrix& m,
                                          const CVector& v) {
    return CVector(m.xx * v.x + m.xy * v.y + m.xz * v.z,
                   m.yx * v.x + m.yy * v.y + m.yz * v.z,
                   m.zx * v.x + m.zy * v.y + m.zz * v.z);
}
__attribute__((weak)) CVector Multiply3x3(const CVector& v,
                                          const CMatrix& m) {
    return CVector(v.x * m.xx + v.y * m.yx + v.z * m.zx,
                   v.x * m.xy + v.y * m.yy + v.z * m.zy,
                   v.x * m.xz + v.y * m.yz + v.z * m.zz);
}
__attribute__((weak)) float CGeneral::LimitRadianAngle(float a) {
    return a;
}
__attribute__((weak)) void FakeSetMatrix(void*, const CMatrix& mat)
    asm("_ZN10CPlaceable9SetMatrixERK7CMatrix");
__attribute__((weak)) void FakeSetMatrix(void*, const CMatrix& mat) {
    ++g_setMatrixCalls;
    g_setMatrixArg = mat;
}

// --- not-yet-reversed externals: strong fakes -----------------
extern "C" {
int32 FakeGetGroup(const void*, int32 animId)
    asm("_ZN17CVehicleAnimGroup8GetGroupEi");
int32 FakeGetGroup(const void*, int32 animId) {
    ++g_getGroupCalls;
    g_getGroupAnim = animId;
    return 7;
}
float FakeCrit(const void*, int32)
    asm("_ZN17CVehicleAnimGroup24ComputeCriticalBlendTimeEi");
float FakeCrit(const void*, int32) {
    ++g_critCalls;
    return g_critResult;
}
void FakeBike(const CVehicle*, CVector&, CVector, CVector)
    asm("_ZN5CBike29GetCorrectedWorldDoorPositionER7CVectorS0_S0_");
void FakeBike(const CVehicle*, CVector& out, CVector a, CVector b) {
    ++g_bikeCalls;
    g_bikeA = a;
    g_bikeB = b;
    out = CVector(100.0f, 200.0f, 300.0f);
}
uint8 FakeUpsideDown(const CVehicle*)
    asm("_ZNK8CVehicle12IsUpsideDownEv");
uint8 FakeUpsideDown(const CVehicle*) { return g_upsideDown; }
void FakeFindZ(CVector*)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
void FakeFindZ(CVector* v) {
    ++g_findZCalls;
    if (g_findZSet)
        v->z = g_findZResult;
}
void FakeQuatConvert(void*, const RwMatrixTag*)
    asm("_Z23RtQuatConvertFromMatrixP6RtQuatPK11RwMatrixTag");
void FakeQuatConvert(void* quat, const RwMatrixTag*) {
    ++g_quatConvertCalls;
    float* q = static_cast<float*>(quat);
    q[0] = 0.0f;
    q[1] = 0.0f;
    q[2] = 0.0f;
    q[3] = 1.0f;
}
void FakeSlerpCache(void*, void*, void*)
    asm("_Z21RtQuatSetupSlerpCacheP6RtQuatS0_P16RtQuatSlerpCache");
void FakeSlerpCache(void* a, void* b, void* cache) {
    ++g_slerpCacheCalls;
    std::memcpy(cache, a, 16);
    std::memcpy(static_cast<char*>(cache) + 16, b, 16);
    Put<float>(cache, 0x20, g_cacheAngle);
    Put<int32>(cache, 0x24, g_cacheFlag);
}
} // extern "C"

// Returns CVector/CMatrix by value, so no C linkage.
CVector FakeDoorOffsets(const void*, int32)
    asm("_ZN17CVehicleAnimGroup22ComputeAnimDoorOffsetsEi");
CVector FakeDoorOffsets(const void*, int32 index) {
    if (g_offsetCalls < 8)
        g_offsetIndex[g_offsetCalls] = index;
    ++g_offsetCalls;
    return g_offsetResult;
}
CMatrix FakeMatrixMultiply(const CMatrix&, const CMatrix&)
    asm("_ZmlRK7CMatrixS1_");
CMatrix FakeMatrixMultiply(const CMatrix& a, const CMatrix&) {
    return a;
}

int main() {
    ms_modelInfoPtrs[100] = g_modelInfo.b;
    std::memset(m_vehicleAnimGroups, 0, sizeof(m_vehicleAnimGroups));

    // Ctor / dtor.
    Reset();
    {
        CTaskUtilityLineUpPedWithCar task(CVector(1.0f, 2.0f, 3.0f),
                                          600, 1, 10);
        CHECK(VecNear(task.m_vInitialBlendVector, 1, 2, 3));
        CHECK(Near(task.m_fGroundZCoord, -999.99f));
        CHECK(task.m_iBlendTime == 1600);
        CHECK(task.m_nZFlag == 1);
        CHECK(task.m_iTargetDoor == 10);
    }

    // GetLocalPositionToOpenCarDoor: door 8, no anim.
    // seatOffset = 0.5 * 2 = 1; offset (1,2,3), seat (4,5,6)
    // -> (1 + 1 + 4, 5 - 2, 6 - 3) = (6,3,3), index 0.
    Reset();
    {
        CTaskUtilityLineUpPedWithCar task(CVector(), 0, 0, 8);
        CVector r = task.GetLocalPositionToOpenCarDoor(Vehicle(),
                                                       2.0f, nullptr);
        CHECK(VecNear(r, 6, 3, 3));
        CHECK(g_offsetCalls == 1 && g_offsetIndex[0] == 0);
    }
    // Door 11: rear seat (7,8,9), seatOffset zeroed by the
    // flags-bit-0 + door 9/11 rule when the byte is set.
    Reset();
    Put<uint8>(g_vehicle.b, 0x569, 1);
    {
        CTaskUtilityLineUpPedWithCar task(CVector(), 0, 0, 11);
        CVector r = task.GetLocalPositionToOpenCarDoor(Vehicle(),
                                                       2.0f, nullptr);
        // (-(0 + 7) - 1, 8 - 2, 9 - 3)
        CHECK(VecNear(r, -8, 6, 6));
        CHECK(g_offsetIndex[0] == 1);
    }
    // Door 18: offset + front seat, index 2.
    Reset();
    {
        CTaskUtilityLineUpPedWithCar task(CVector(), 0, 0, 18);
        CVector r = task.GetLocalPositionToOpenCarDoor(Vehicle(),
                                                       1.0f, nullptr);
        CHECK(VecNear(r, 5, 7, 9));
        CHECK(g_offsetIndex[0] == 2);
    }
    // Unknown door: seat only, index 0 without anim.
    Reset();
    {
        CTaskUtilityLineUpPedWithCar task(CVector(), 0, 0, 3);
        CVector r = task.GetLocalPositionToOpenCarDoor(Vehicle(),
                                                       1.0f, nullptr);
        CHECK(VecNear(r, 4, 5, 6));
        CHECK(g_offsetIndex[0] == 0);
    }
    // Anim 374 picks the door-switch index (door 3 -> 3);
    // anim 378 forces index 0; anim 389 with group flag bit 5
    // blends two offset calls by blend amount 0.25.
    Reset();
    SetAnimId(374);
    {
        CTaskUtilityLineUpPedWithCar task(CVector(), 0, 0, 3);
        task.GetLocalPositionToOpenCarDoor(Vehicle(), 1.0f, Anim());
        CHECK(g_offsetIndex[0] == 3);
    }
    Reset();
    SetAnimId(378);
    {
        CTaskUtilityLineUpPedWithCar task(CVector(), 0, 0, 11);
        task.GetLocalPositionToOpenCarDoor(Vehicle(), 1.0f, Anim());
        CHECK(g_offsetIndex[0] == 0);
    }
    Reset();
    SetAnimId(389);
    m_vehicleAnimGroups[2 * 0x94 + 0x8] = 0x20;
    {
        CTaskUtilityLineUpPedWithCar task(CVector(), 0, 0, 8);
        CVector r = task.GetLocalPositionToOpenCarDoor(Vehicle(),
                                                       0.0f, Anim());
        CHECK(g_offsetCalls == 2);
        // offset stays (1,2,3): 0.25*v + 0.75*v; seatOffset 0
        CHECK(VecNear(r, 5, 3, 3));
    }
    m_vehicleAnimGroups[2 * 0x94 + 0x8] = 0;
    // Bike base type: correction, then back to local space.
    Reset();
    Put<int32>(g_vehicle.b, 0x734, 9);
    {
        CTaskUtilityLineUpPedWithCar task(CVector(), 0, 0, 8);
        CVector r = task.GetLocalPositionToOpenCarDoor(Vehicle(),
                                                       2.0f, nullptr);
        CHECK(g_bikeCalls == 1);
        CHECK(VecNear(g_bikeA, -1, 2, 3)); // offset.x negated
        CHECK(VecNear(g_bikeB, 5, 5, 6));  // seatOffset + seat.x
        // (100,200,300) - vehPos (10,20,30), identity matrix
        CHECK(VecNear(r, 90, 180, 270));
    }
    // GetPositionToOpenCarDoor: local (6,3,3) + vehPos.
    Reset();
    {
        CTaskUtilityLineUpPedWithCar task(CVector(), 0, 0, 8);
        CVector r =
            task.GetPositionToOpenCarDoor(Vehicle(), 2.0f, nullptr);
        CHECK(VecNear(r, 16, 23, 33));
    }

    // ProcessPed, no anim, zFlag 0, vehicle flag bit 0 set
    // (skips ground search), blend time already passed.
    // zz = 1 > -0.8, door 8: desired = atan2(0, 1) = 0.
    // Second pass (blend 1) target = local(0.5) + vehPos =
    // (1 + 0.5 + 4 + 10, 3 + 20, 3 + 30) = (15.5, 23, 33).
    // ground = 33, compareZ = first z = 33 (blend 0 gives
    // seatOffset 0, same z), final z = 33. blendRatio 0 <=
    // 0.2 and vehicle type 0 -> SetMatrix path with local at
    // blend 0: mat pos += (5,3,3) -> (15,23,33).
    Reset();
    Put<uint8>(g_vehicle.b, 0x65, 1);
    Put<CVector>(g_ped.b, 0x68, CVector(9.0f, 9.0f, 9.0f));
    Put<float>(g_ped.b, 0x74, 9.0f);
    {
        CTaskUtilityLineUpPedWithCar task(CVector(), -1000, 0, 8);
        CHECK(task.ProcessPed(Ped(), Vehicle(), nullptr) == false);
        CHECK(Near(Get<float>(g_ped.b, 0x6C8), 0.0f));
        CHECK(Near(Get<float>(g_ped.b, 0x6C4), 0.0f));
        CHECK(VecNear(Get<CVector>(g_ped.b, 0x68), 0, 0, 0));
        CHECK(Near(Get<float>(g_ped.b, 0x74), 0.0f));
        CHECK(Near(task.m_fGroundZCoord, 33.0f));
        CHECK(g_setMatrixCalls == 1);
        CHECK(Near(g_setMatrixArg.tx, 15.0f));
        CHECK(Near(g_setMatrixArg.ty, 23.0f));
        CHECK(Near(g_setMatrixArg.tz, 33.0f));
        CHECK(g_findZCalls == 0);
    }
    // ProcessPed ground search: flag bit 0 clear, FindZ
    // lowers z below groundRef - 0.5, so z is restored.
    // delta = target - vehPos = (5.5, 3, 3); dot with right
    // (1,0,0) = 5.5; groundRef = 30 - 0.5 + 0 + 1 = 30.5.
    Reset();
    g_findZSet = true;
    g_findZResult = 10.0f;
    {
        CTaskUtilityLineUpPedWithCar task(CVector(), -1000, 0, 8);
        CHECK(task.ProcessPed(Ped(), Vehicle(), nullptr) == false);
        CHECK(g_findZCalls == 1);
        CHECK(Near(task.m_fGroundZCoord, 33.0f));
    }
    // FindZ raises z above the threshold: ground follows it.
    Reset();
    g_findZSet = true;
    g_findZResult = 40.0f;
    {
        CTaskUtilityLineUpPedWithCar task(CVector(), -1000, 0, 8);
        task.ProcessPed(Ped(), Vehicle(), nullptr);
        CHECK(Near(task.m_fGroundZCoord, 40.0f));
    }
    // Upside-down base type 5 with flag bit set: target z + 1
    // feeds m_fGroundZCoord only.
    Reset();
    Put<uint8>(g_vehicle.b, 0x65, 1);
    Put<int32>(g_vehicle.b, 0x734, 5);
    g_upsideDown = 1;
    {
        CTaskUtilityLineUpPedWithCar task(CVector(), -1000, 0, 8);
        task.ProcessPed(Ped(), Vehicle(), nullptr);
        CHECK(Near(task.m_fGroundZCoord, 34.0f));
    }
    // Blend time in the future: position/heading interpolate.
    // t = 300/600 = 0.5; first target (blendRatio 0) x =
    // 1 + 0 + 4 + 10 = 15, y = 23; out = (15 - 0.5*2,
    // 23 - 0.5*4) = (14, 21) via the SetRotate path
    // (vehicle type 2 blocks the SetMatrix path).
    Reset();
    Put<uint8>(g_vehicle.b, 0x65, 1);
    Put<int32>(g_vehicle.b, 0x738, 2);
    Put<float>(g_ped.b, 0x6C4, 1.0f);
    {
        CTaskUtilityLineUpPedWithCar task(CVector(2.0f, 4.0f, 9.0f),
                                          300, 0, 8);
        CHECK(task.ProcessPed(Ped(), Vehicle(), nullptr) == false);
        CHECK(Near(g_pedMat.tx, 14.0f));
        CHECK(Near(g_pedMat.ty, 21.0f));
        CHECK(Near(task.m_vInitialBlendVector.z, 0.0f));
        // desired 0, current 1 -> 1 - 0.5 * 1 = 0.5
        CHECK(Near(Get<float>(g_ped.b, 0x6C4), 0.5f));
        CHECK(Near(g_setRotateArgs[2], 0.5f));
    }
    // Anim 360 (359..362 slerp branch): GetGroup + critical
    // blend time consulted, blendRatio = 1 - 0.5 = 0.5.
    Reset();
    Put<uint8>(g_vehicle.b, 0x65, 1);
    SetAnimId(360);
    g_critResult = 0.25f;
    {
        CTaskUtilityLineUpPedWithCar task(CVector(), -1000, 0, 8);
        CHECK(task.ProcessPed(Ped(), Vehicle(), Anim()) == false);
        CHECK(g_getGroupCalls == 1 && g_getGroupAnim == 360);
        CHECK(g_critCalls == 1);
        CHECK(g_quatConvertCalls == 2);
        CHECK(g_slerpCacheCalls == 1);
        CHECK(g_setMatrixCalls == 1);
    }
    // Anim 374 (373..377 slerp branch), crit <= 0 path.
    Reset();
    Put<uint8>(g_vehicle.b, 0x65, 1);
    SetAnimId(374);
    g_critResult = -0.25f;
    {
        CTaskUtilityLineUpPedWithCar task(CVector(), -1000, 0, 8);
        CHECK(task.ProcessPed(Ped(), Vehicle(), Anim()) == false);
        CHECK(g_slerpCacheCalls == 1);
        CHECK(g_setMatrixCalls == 1);
    }
    // zFlag 2: target is the ped position, desired heading
    // untouched when zz > -0.8 and door != 18.
    Reset();
    Put<uint8>(g_vehicle.b, 0x65, 1);
    Put<float>(g_ped.b, 0x6C8, 7.0f);
    Put<float>(g_ped.b, 0x70, 0.0f);
    {
        CTaskUtilityLineUpPedWithCar task(CVector(), -1000, 2, 8);
        CHECK(task.ProcessPed(Ped(), Vehicle(), nullptr) == false);
        CHECK(Near(Get<float>(g_ped.b, 0x6C8), 7.0f));
        CHECK(Near(task.m_fGroundZCoord, 3.0f));
    }

    std::printf("all tests passed\n");
    return 0;
}
