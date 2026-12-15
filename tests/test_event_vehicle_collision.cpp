// Host test for CEventVehicleCollision (reversed, not verified).
#include "../source/game/Events/EventVehicleCollision.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

// Symbols already reversed elsewhere get weak stubs (attribute in
// front of the out-of-line definition) so the real definitions win
// when linked together; not-yet-reversed externals get strong
// test-only stubs. No libc/libm/std::/global new/delete stubs, and
// no vtable/typeinfo stubs for CEventVehicleCollision itself:
// the base vtable comes from defining the base members below.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

struct State {
    int registerRef = 0, cleanUpRef = 0;
    int isAlive = 1;
    void* simplestTask = nullptr;
    void* activeTask = nullptr;
    const void* simplestManager = nullptr;
    const void* activeManager = nullptr;
    int isGoTo = 0;
    int sidePed = 0, sideTarget = 0;
    int hitSidePedCalls = 0, hitSideVecCalls = 0;
    const void* hitSideVecArg = nullptr;
    int planesCalls = 0;
    float planesZ = 0.0f;
    CVector planeNormals[4] = {};
    float planeDs[4] = {};
    int setNewVehicleCalls = 0;
    void* setNewVehicleTask = nullptr;
    void* setNewVehicleVehicle = nullptr;
    int setNewVehicleDir = 999;
    int taskTypeSeq[4] = {};
    int taskTypeCalls = 0;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

static void* asInt(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(
        static_cast<uint32_t>(v)));
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*) {
    ++S.registerRef;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*) {
    ++S.cleanUpRef;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(const void*) {
    return asInt(S.isAlive);
}
extern "C" __attribute__((weak)) void* stub_simplest_task(const void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
extern "C" __attribute__((weak)) void* stub_simplest_task(
    const void* manager) {
    S.simplestManager = manager;
    return S.simplestTask;
}
extern "C" __attribute__((weak)) void* stub_active_task(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
extern "C" __attribute__((weak)) void* stub_active_task(
    const void* manager) {
    S.activeManager = manager;
    return S.activeTask;
}
extern "C" __attribute__((weak)) void* stub_hit_side_ped(const void*,
                                                          void*)
    asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK4CPedR7CEntity");
extern "C" __attribute__((weak)) void* stub_hit_side_ped(const void*,
                                                          void*) {
    ++S.hitSidePedCalls;
    return asInt(S.sidePed);
}
extern "C" __attribute__((weak)) void* stub_hit_side_vec(const void*,
                                                          void*)
    asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK7CVectorR7CEntity");
extern "C" __attribute__((weak)) void* stub_hit_side_vec(const void* vec,
                                                          void*) {
    ++S.hitSideVecCalls;
    S.hitSideVecArg = vec;
    return asInt(S.sideTarget);
}
extern "C" __attribute__((weak)) void* stub_planes(float, void*, void*,
                                                    void*)
    asm("_ZN20CPedGeometryAnalyser30ComputeEntityBoundingBoxPlanesEfR7CEntityP7CVectorPf");
extern "C" __attribute__((weak)) void* stub_planes(float z, void*,
                                                    void* normals,
                                                    void* ds) {
    ++S.planesCalls;
    S.planesZ = z;
    std::memcpy(normals, S.planeNormals, sizeof(S.planeNormals));
    std::memcpy(ds, S.planeDs, sizeof(S.planeDs));
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_set_new_vehicle(void*, void*,
                                                             int)
    asm("_ZN24CTaskComplexWalkRoundCar13SetNewVehicleEP8CVehiclei");
extern "C" __attribute__((weak)) void* stub_set_new_vehicle(void* task,
                                                             void* vehicle,
                                                             int dir) {
    ++S.setNewVehicleCalls;
    S.setNewVehicleTask = task;
    S.setNewVehicleVehicle = vehicle;
    S.setNewVehicleDir = dir;
    return nullptr;
}

// CEvent is reversed in Events/Event.cpp: weak definitions here so
// this test links standalone, real ones win when linked together.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(std::size_t size) noexcept {
    ++S.eventNewCalls;
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
    ++S.eventDeleteCalls;
    std::free(ptr);
}
__attribute__((weak)) int32 CEvent::GetEventType() const { return -1; }
__attribute__((weak)) int32 CEvent::GetEventPriority() const { return 0; }
__attribute__((weak)) int32 CEvent::GetLifeTime() const { return 0; }
__attribute__((weak)) CEvent* CEvent::Clone() const { return nullptr; }
__attribute__((weak)) bool CEvent::AffectsPed(CPed*) const { return true; }
__attribute__((weak)) bool CEvent::AffectsPedGroup(CPedGroup*) const {
    return true;
}
__attribute__((weak)) bool CEvent::IsCriminalEvent() const { return false; }
__attribute__((weak)) void CEvent::ReportCriminalEvent(CPed*) const {}
__attribute__((weak)) bool CEvent::HasEditableResponse() const {
    return false;
}
__attribute__((weak)) CEntity* CEvent::GetSourceEntity() const {
    return nullptr;
}
__attribute__((weak)) bool CEvent::TakesPriorityOver(
    const CEvent& other) const {
    return GetEventPriority() >= other.GetEventPriority();
}
__attribute__((weak)) float CEvent::GetLocalSoundLevel() const {
    return 0.0f;
}
__attribute__((weak)) bool CEvent::DoInformVehicleOccupants(CPed*) const {
    return false;
}
__attribute__((weak)) bool CEvent::IsValid(CPed*) const {
    return m_bIsPersistent || m_iAccumulatedTime <= GetLifeTime();
}
__attribute__((weak)) bool CEvent::CanBeInterruptedBySameEvent() const {
    return false;
}

// ---- strong stubs: not yet reversed ------------------------------
// CTask::IsGoToTask is unmapped in the ledger.
extern "C" void* stub_is_go_to(const void*)
    asm("_ZN5CTask10IsGoToTaskEPKS_");
extern "C" void* stub_is_go_to(const void*) { return asInt(S.isGoTo); }

// ---- fake objects -------------------------------------------------
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}
template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static char* fakePed() {
    char* ped = fakeObj();
    char* matrix = fakeObj(0x100);
    at<float>(matrix, 0x10) = 1.0f; // forward row (1,0,0)
    at<float>(matrix, 0x30) = 1.0f; // position (1,1,7)
    at<float>(matrix, 0x34) = 1.0f;
    at<float>(matrix, 0x38) = 7.0f;
    at<void*>(ped, 0x18) = matrix;
    at<void*>(ped, 0x538) = fakeObj(0x100); // intelligence block
    return ped;
}
static char* fakeVehicle() { return fakeObj(0x800); }
static int fakeTaskType(void*) {
    int i = S.taskTypeCalls++;
    if (i > 3)
        i = 3;
    return S.taskTypeSeq[i];
}
static char* fakeActiveTask() {
    static void* vtable[6] = {};
    vtable[5] = reinterpret_cast<void*>(&fakeTaskType);
    char* task = fakeObj(0x100);
    at<void*>(task, 0) = vtable;
    return task;
}
static CEventVehicleCollision makeEvent(void* vehicle,
                                        CVector normal = CVector(-1, 0, 0),
                                        int32 moveState = 0,
                                        uint16 forceReaction = 0) {
    return CEventVehicleCollision(
        7, 2.5f, static_cast<const CVehicle*>(vehicle), normal,
        CVector(10, 20, 30), moveState, forceReaction);
}
static void setPlanes(float nx, float d) {
    for (int i = 0; i < 4; ++i) {
        S.planeNormals[i] = CVector(nx, 0, 0);
        S.planeDs[i] = d;
    }
}

struct FakeEvent : CEvent {
    int32 GetEventType() const override { return 99; }
    int32 GetEventPriority() const override { return 999; }
    int32 GetLifeTime() const override { return 0; }
    CEvent* Clone() const override { return nullptr; }
};

int main() {
    char* vehicle = fakeVehicle();
    char* ped = fakePed();
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);

    // Statics / getters.
    CHECK(Near(CEventVehicleCollision::ms_fDamageThresholdSpeed, 0.05f));
    CHECK(Near(CEventVehicleCollision::ms_fMaxPlayerImpulse, 20.0f));
    CHECK(Near(CEventVehicleCollision::ms_fHighDamageImpulseThreshold,
               13.0f));
    CHECK(Near(CEventVehicleCollision::ms_fLowDamageImpulseThreshold,
               5.0f));

    // Ctor / dtor, moveState int8 truncation quirk.
    {
        S = State{};
        CEventVehicleCollision e =
            makeEvent(vehicle, CVector(1, 2, 3), 0x1FF, 9);
        CHECK(e.m_iPieceType == 7 && e.m_nForceReaction == 9);
        CHECK(e.m_iMoveState == -1 && e.m_iDirectionToWalkRoundCar == 0);
        CHECK(Near(e.m_fImpulseMagnitude, 2.5f));
        CHECK(e.m_pVehicle == reinterpret_cast<CVehicle*>(vehicle));
        CHECK(e.m_vNormal.x == 1 && e.m_vNormal.z == 3);
        CHECK(e.m_vPos.x == 10 && e.m_vPos.z == 30);
        CHECK(e.m_iAccumulatedTime == 0 && !e.m_bIsPersistent);
        CHECK(S.registerRef == 1);
        CHECK(e.GetEventType() == 1 && e.GetEventPriority() == 58);
        CHECK(e.GetLifeTime() == 0);
        // TakesPriorityOver always true (quirk).
        FakeEvent other;
        CHECK(e.TakesPriorityOver(other));
        CHECK(e.TakesPriorityOver(e));
    }
    CHECK(S.cleanUpRef == 1);
    {
        S = State{};
        CEventVehicleCollision e = makeEvent(nullptr);
        CHECK(!e.m_pVehicle && S.registerRef == 0);
    }
    CHECK(S.cleanUpRef == 0);

    // Clone: fields copied, forceReaction/direction/base reset.
    {
        S = State{};
        CEventVehicleCollision e =
            makeEvent(vehicle, CVector(1, 2, 3), -3, 9);
        e.m_iAccumulatedTime = 99;
        e.m_bIsPersistent = true;
        e.m_iDirectionToWalkRoundCar = 4;
        CEvent* clone = e.Clone();
        CHECK(clone && S.eventNewCalls == 1 && S.registerRef == 2);
        auto* c = static_cast<CEventVehicleCollision*>(clone);
        CHECK(c->m_iPieceType == 7 && c->m_iMoveState == -3);
        CHECK(c->m_nForceReaction == 0);
        CHECK(c->m_iDirectionToWalkRoundCar == 0);
        CHECK(Near(c->m_fImpulseMagnitude, 2.5f));
        CHECK(c->m_pVehicle == e.m_pVehicle);
        CHECK(c->m_vNormal.y == 2 && c->m_vPos.y == 20);
        CHECK(c->m_iAccumulatedTime == 0 && !c->m_bIsPersistent);
        delete clone;
        CHECK(S.eventDeleteCalls == 1 && S.cleanUpRef == 1);
    }

    // AffectsPed: basic gates. Default normal (-1,0,0), ped fwd
    // (1,0,0) gives dot -1.
    {
        CEventVehicleCollision e = makeEvent(vehicle);
        S = State{};
        CHECK(e.AffectsPed(pedPtr));
        const char* intel = at<const char*>(ped, 0x538);
        CHECK(S.simplestManager == intel + 0x08);
        CHECK(S.activeManager == intel + 0x08);

        S = State{};
        S.isAlive = 0;
        CHECK(!e.AffectsPed(pedPtr));
        S = State{};
        S.isAlive = 2; // bit 0 clear: still dead (quirk)
        CHECK(!e.AffectsPed(pedPtr));
        S = State{};
        S.isAlive = 3;
        CHECK(e.AffectsPed(pedPtr));

        // Force reaction short-circuits even with no vehicle,
        // but not when dead.
        CEventVehicleCollision forced = makeEvent(nullptr, CVector(1, 0, 0),
                                                  0, 1);
        S = State{};
        CHECK(forced.AffectsPed(pedPtr));
        S = State{};
        S.isAlive = 0;
        CHECK(!forced.AffectsPed(pedPtr));

        CEventVehicleCollision noVehicle = makeEvent(nullptr);
        S = State{};
        CHECK(!noVehicle.AffectsPed(pedPtr));

        at<uint8>(ped, 0x585) = 0x02; // only bit 0 blocks
        S = State{};
        CHECK(e.AffectsPed(pedPtr));
        at<uint8>(ped, 0x585) = 0x01;
        S = State{};
        CHECK(!e.AffectsPed(pedPtr));
        at<uint8>(ped, 0x585) = 0;

        at<int32>(vehicle, 0x734) = 5; // m_baseVehicleType
        S = State{};
        CHECK(!e.AffectsPed(pedPtr));
        at<int32>(vehicle, 0x734) = 4;
        S = State{};
        CHECK(e.AffectsPed(pedPtr));
        at<int32>(vehicle, 0x734) = 0;

        // Dot boundary -0.35 passes, above fails, NaN fails.
        CEventVehicleCollision edge =
            makeEvent(vehicle, CVector(-0.35f, 0, 0));
        S = State{};
        CHECK(edge.AffectsPed(pedPtr));
        CEventVehicleCollision above =
            makeEvent(vehicle, CVector(-0.34f, 0, 0));
        S = State{};
        CHECK(!above.AffectsPed(pedPtr));
        float nan = std::numeric_limits<float>::quiet_NaN();
        CEventVehicleCollision nanEvent =
            makeEvent(vehicle, CVector(nan, 0, 0));
        S = State{};
        CHECK(!nanEvent.AffectsPed(pedPtr));
    }

    // AffectsPed: go-to task / hit side / bounding-box planes.
    {
        CEventVehicleCollision e = makeEvent(vehicle);
        char* gotoTask = fakeObj(0x100);
        at<float>(gotoTask, 0x14) = 2.0f; // target (2,2,2)
        at<float>(gotoTask, 0x18) = 2.0f;
        at<float>(gotoTask, 0x1C) = 2.0f;
        char* otherVehicle = fakeVehicle();

        // Not a go-to task: straight to the active-task tail.
        S = State{};
        S.simplestTask = gotoTask;
        S.isGoTo = 0x100; // byte mask: 0 (quirk)
        CHECK(e.AffectsPed(pedPtr));
        CHECK(S.hitSidePedCalls == 0);

        // Different hit sides: planes skipped.
        S = State{};
        S.simplestTask = gotoTask;
        S.isGoTo = 1;
        S.sidePed = 1;
        S.sideTarget = 2;
        CHECK(e.AffectsPed(pedPtr));
        CHECK(S.hitSidePedCalls == 1 && S.hitSideVecCalls == 1);
        CHECK(S.hitSideVecArg == gotoTask + 0x14);
        CHECK(S.planesCalls == 0);

        // Same side, neither towing nor towed: rejected.
        S = State{};
        S.simplestTask = gotoTask;
        S.isGoTo = 1;
        CHECK(!e.AffectsPed(pedPtr));
        CHECK(S.planesCalls == 0);

        // Same side, towed vehicle set; ped pos (1,1,7) inside
        // all planes (x - 1.5 < 0), target (2,2,2) outside.
        at<void*>(vehicle, 0x640) = otherVehicle;
        S = State{};
        S.simplestTask = gotoTask;
        S.isGoTo = 1;
        setPlanes(1.0f, -1.5f);
        CHECK(e.AffectsPed(pedPtr));
        CHECK(S.planesCalls == 1 && Near(S.planesZ, 7.0f));

        // Target inside all planes (-x + 1.5 < 0), ped outside.
        S = State{};
        S.simplestTask = gotoTask;
        S.isGoTo = 1;
        setPlanes(-1.0f, 1.5f);
        CHECK(e.AffectsPed(pedPtr));

        // Neither inside.
        S = State{};
        S.simplestTask = gotoTask;
        S.isGoTo = 1;
        setPlanes(1.0f, 0.0f);
        CHECK(!e.AffectsPed(pedPtr));

        // One NaN plane distance: ped count drops to 3.
        S = State{};
        S.simplestTask = gotoTask;
        S.isGoTo = 1;
        setPlanes(1.0f, -1.5f);
        S.planeDs[2] = std::numeric_limits<float>::quiet_NaN();
        CHECK(!e.AffectsPed(pedPtr));
        at<void*>(vehicle, 0x640) = nullptr;
    }

    // AffectsPed: active-task tail (types 508 / 505).
    {
        CEventVehicleCollision e = makeEvent(vehicle);
        char* active = fakeActiveTask();
        char* otherVehicle = fakeVehicle();

        // Type 508, same vehicle: rejected, one vcall.
        at<void*>(active, 0x28) = vehicle;
        S = State{};
        S.activeTask = active;
        S.taskTypeSeq[0] = 508;
        CHECK(!e.AffectsPed(pedPtr));
        CHECK(S.taskTypeCalls == 1);

        // Type 508, towing vehicle is the task vehicle:
        // SetNewVehicle with direction bits 2..5 of byte +0x19
        // (0x0C -> 3), still true.
        at<void*>(active, 0x28) = otherVehicle;
        at<uint8>(active, 0x19) = 0x0C;
        at<void*>(vehicle, 0x638) = otherVehicle;
        S = State{};
        S.activeTask = active;
        S.taskTypeSeq[0] = 508;
        CHECK(e.AffectsPed(pedPtr));
        CHECK(S.setNewVehicleCalls == 1);
        CHECK(S.setNewVehicleTask == active);
        CHECK(S.setNewVehicleVehicle == vehicle);
        CHECK(S.setNewVehicleDir == 3);

        // Direction sign: byte 0x20 -> bits 2..5 = 8 -> -8.
        at<uint8>(active, 0x19) = 0x20;
        S = State{};
        S.activeTask = active;
        S.taskTypeSeq[0] = 508;
        CHECK(e.AffectsPed(pedPtr));
        CHECK(S.setNewVehicleDir == -8);
        at<void*>(vehicle, 0x638) = nullptr;

        // Type 508, towed vehicle is the task vehicle.
        at<void*>(vehicle, 0x640) = otherVehicle;
        S = State{};
        S.activeTask = active;
        S.taskTypeSeq[0] = 508;
        CHECK(e.AffectsPed(pedPtr));
        CHECK(S.setNewVehicleCalls == 1);
        at<void*>(vehicle, 0x640) = nullptr;

        // Type 508, unrelated vehicle: true, no retarget.
        S = State{};
        S.activeTask = active;
        S.taskTypeSeq[0] = 508;
        CHECK(e.AffectsPed(pedPtr));
        CHECK(S.setNewVehicleCalls == 0);

        // Type 505 on the second vcall, same vehicle at +0x18.
        at<void*>(active, 0x18) = vehicle;
        S = State{};
        S.activeTask = active;
        S.taskTypeSeq[0] = S.taskTypeSeq[1] = 505;
        CHECK(!e.AffectsPed(pedPtr));
        CHECK(S.taskTypeCalls == 2);

        // Type 505, different vehicle.
        at<void*>(active, 0x18) = otherVehicle;
        S = State{};
        S.activeTask = active;
        S.taskTypeSeq[0] = S.taskTypeSeq[1] = 505;
        CHECK(e.AffectsPed(pedPtr));
        CHECK(S.taskTypeCalls == 2);

        // First vcall 999, second 505 (quirk: re-asked).
        at<void*>(active, 0x18) = vehicle;
        S = State{};
        S.activeTask = active;
        S.taskTypeSeq[0] = 999;
        S.taskTypeSeq[1] = 505;
        CHECK(!e.AffectsPed(pedPtr));
        CHECK(S.taskTypeCalls == 2);

        // Unknown type both times.
        S = State{};
        S.activeTask = active;
        S.taskTypeSeq[0] = S.taskTypeSeq[1] = 999;
        CHECK(e.AffectsPed(pedPtr));
        CHECK(S.taskTypeCalls == 2);
    }

    if (failures == 0)
        std::printf("test_event_vehicle_collision: all checks passed\n");
    return failures ? 1 : 0;
}
