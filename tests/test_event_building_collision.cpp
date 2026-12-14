// Host test for CEventBuildingCollision (reversed, not verified).
#include "../source/game/Events/EventBuildingCollision.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Symbols already reversed elsewhere get weak stubs (attribute in
// front of the out-of-line definition) so the real definitions win
// when linked together; not-yet-reversed externals get strong
// test-only stubs. No libc/libm/std::/global new/delete stubs, and
// no vtable/typeinfo stubs for CEventBuildingCollision itself:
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
    void* playerPed = nullptr; // IsPlayer true only for this
    int isAlive = 1;
    int currentTypeSeq[8] = {}; // per GetCurrentEventType call
    int currentTypeCalls = 0;
    void* currentEvent = nullptr;
    void* foundTask = nullptr;
    int findTaskType = -1;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

static void* asBool(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(v));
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
extern "C" __attribute__((weak)) void* stub_is_player(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) void* stub_is_player(const void* p) {
    return asBool(p == S.playerPed);
}
extern "C" __attribute__((weak)) void* stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(const void*) {
    return asBool(S.isAlive);
}
extern "C" __attribute__((weak)) void* stub_normalise(void*)
    asm("_ZN7CVector9NormaliseEv");
extern "C" __attribute__((weak)) void* stub_normalise(void* p) {
    // Real CVector::Normalise semantics incl. zero-length quirk.
    float* v = static_cast<float*>(p);
    float mag2 = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
    if (mag2 <= 0.0f) {
        v[0] = 1.0f;
        return nullptr;
    }
    float inv = 1.0f / std::sqrt(mag2);
    v[0] *= inv;
    v[1] *= inv;
    v[2] *= inv;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_current_type(const void*)
    asm("_ZNK13CEventHandler19GetCurrentEventTypeEv");
extern "C" __attribute__((weak)) void* stub_current_type(const void*) {
    int i = S.currentTypeCalls++;
    if (i > 7)
        i = 7;
    return asBool(S.currentTypeSeq[i]);
}
extern "C" __attribute__((weak)) void* stub_current_event(const void*)
    asm("_ZNK20CEventHandlerHistory15GetCurrentEventEv");
extern "C" __attribute__((weak)) void* stub_current_event(const void*) {
    return S.currentEvent;
}
extern "C" __attribute__((weak)) void* stub_find_task(const void*, int)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
extern "C" __attribute__((weak)) void* stub_find_task(const void*,
                                                       int type) {
    S.findTaskType = type;
    return S.foundTask;
}
__attribute__((weak)) void* stub_model_infos[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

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
// CBuildingPotentialCollisionScanner value 0.707f TERAMATI.
float stub_normal_z_threshold
    asm("_ZN34CBuildingPotentialCollisionScanner20ms_fNormalZThresholdE") =
        0.707f;

// ---- fake objects -------------------------------------------------
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}
template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static char* fakePed(float fwdX = 1.0f, float fwdY = 0.0f,
                     float fwdZ = 0.0f) {
    char* ped = fakeObj();
    char* matrix = fakeObj(0x100);
    at<float>(matrix, 0x10) = fwdX; // forward row
    at<float>(matrix, 0x14) = fwdY;
    at<float>(matrix, 0x18) = fwdZ;
    at<void*>(ped, 0x18) = matrix;
    at<void*>(ped, 0x538) = fakeObj(0x100); // intelligence block
    return ped;
}
static char* fakeBuilding(uint8 flagByte = 0, int16 modelIndex = 0) {
    char* building = fakeObj(0x100);
    at<uint8>(building, 0x2A) = flagByte;
    at<int16>(building, 0x32) = modelIndex;
    return building;
}
static void setBounds(float minX, float minY, float minZ, float maxX,
                      float maxY, float maxZ) {
    static char* modelInfo = fakeObj(0x100);
    static float bounds[6];
    bounds[0] = minX;
    bounds[1] = minY;
    bounds[2] = minZ;
    bounds[3] = maxX;
    bounds[4] = maxY;
    bounds[5] = maxZ;
    at<void*>(modelInfo, 0x30) = bounds;
    stub_model_infos[0] = modelInfo;
}
static CEventBuildingCollision makeEvent(void* building,
                                         CVector normal = CVector(-1, 0, 0),
                                         int32 moveState = 0) {
    return CEventBuildingCollision(
        7, 2.5f, static_cast<const CBuilding*>(building), normal,
        CVector(10, 20, 30), moveState);
}

struct FakeEvent : CEvent {
    int32 type;
    explicit FakeEvent(int32 t) : type(t) {}
    int32 GetEventType() const override { return type; }
    int32 GetEventPriority() const override { return 999; }
    int32 GetLifeTime() const override { return 0; }
    CEvent* Clone() const override { return nullptr; }
};

int main() {
    char* building = fakeBuilding();
    char* ped = fakePed();

    // Statics / getters.
    CHECK(Near(CEventBuildingCollision::ms_fMaxTreatBuildingAsObjectSize,
               6.0f));
    CHECK(Near(CEventBuildingCollision::ms_fMaxTreatBuildingAsObjectHeight,
               2.0f));
    CHECK(Near(CEventBuildingCollision::ms_fStraightAheadDotProduct,
               0.866f));

    // Ctor / dtor, moveState truncation quirk.
    {
        S = State{};
        CEventBuildingCollision e = makeEvent(building, CVector(1, 2, 3),
                                              0x10001);
        CHECK(e.m_iPieceType == 7 && e.m_iMoveState == 1);
        CHECK(Near(e.m_fImpulseMagnitude, 2.5f));
        CHECK(e.m_pBuilding ==
              reinterpret_cast<CBuilding*>(building));
        CHECK(e.m_vNormal.x == 1 && e.m_vNormal.z == 3);
        CHECK(e.m_vPos.x == 10 && e.m_vPos.z == 30);
        CHECK(e.m_iAccumulatedTime == 0 && !e.m_bIsPersistent);
        CHECK(S.registerRef == 1);
        CHECK(e.GetEventType() == 6 && e.GetEventPriority() == 59);
        CHECK(e.GetLifeTime() == 0 && e.CanBeInterruptedBySameEvent());
    }
    CHECK(S.cleanUpRef == 1);
    {
        S = State{};
        CEventBuildingCollision e = makeEvent(nullptr);
        CHECK(!e.m_pBuilding && S.registerRef == 0);
    }
    CHECK(S.cleanUpRef == 0);

    // TakesPriorityOver: type inequality only (quirk).
    {
        CEventBuildingCollision e = makeEvent(building);
        FakeEvent same(6), other(7);
        CHECK(!e.TakesPriorityOver(same));
        CHECK(e.TakesPriorityOver(other)); // despite priority 999
        CHECK(!e.TakesPriorityOver(e));
    }

    // Clone: fields copied, base reset (quirk), ref registered.
    {
        S = State{};
        CEventBuildingCollision e = makeEvent(building, CVector(1, 2, 3),
                                              -3);
        e.m_iAccumulatedTime = 99;
        e.m_bIsPersistent = true;
        CEvent* clone = e.Clone();
        CHECK(clone && S.eventNewCalls == 1 && S.registerRef == 2);
        auto* c = static_cast<CEventBuildingCollision*>(clone);
        CHECK(c->m_iPieceType == 7 && c->m_iMoveState == -3);
        CHECK(Near(c->m_fImpulseMagnitude, 2.5f));
        CHECK(c->m_pBuilding == e.m_pBuilding);
        CHECK(c->m_vNormal.y == 2 && c->m_vPos.y == 20);
        CHECK(c->m_iAccumulatedTime == 0 && !c->m_bIsPersistent);
        delete clone;
        CHECK(S.eventDeleteCalls == 1 && S.cleanUpRef == 1);
    }

    // CanTreatBuildingAsObject.
    {
        char* flagged = fakeBuilding(0x40);
        setBounds(0, 0, 0, 100, 100, 100);
        CHECK(CEventBuildingCollision::CanTreatBuildingAsObject(
            *reinterpret_cast<CBuilding*>(flagged)));
        auto can = [&]() {
            return CEventBuildingCollision::CanTreatBuildingAsObject(
                *reinterpret_cast<CBuilding*>(building));
        };
        setBounds(0, 0, 0, 5, 5, 10); // tall, both small
        CHECK(can());
        setBounds(0, 0, 0, 7, 5, 10); // tall, one big
        CHECK(!can());
        setBounds(0, 0, 0, 7, 5, 1); // low, one small suffices
        CHECK(can());
        setBounds(0, 0, 0, 7, 7, 1); // low, both big
        CHECK(!can());
        setBounds(0, 0, 10, 7, 5, 5); // dz = -5, no fabs (quirk)
        CHECK(can());
        setBounds(0, 0, 0, 6, 5, 2); // dx == size, dz == height
        CHECK(!can());
        setBounds(5, 5, 0, 0, 0, 10); // reversed x/y: fabs extents
        CHECK(can());
    }

    // IsHeadOnCollision.
    {
        char* facing = fakePed(-1, 0, 0);
        CEventBuildingCollision e = makeEvent(building, CVector(1, 0, 0));
        CHECK(e.IsHeadOnCollision(*reinterpret_cast<CPed*>(facing)));
        CHECK(!e.IsHeadOnCollision(*reinterpret_cast<CPed*>(ped)));
        // Vertical normal: flattened to zero, Normalise quirk (1,0,0).
        CEventBuildingCollision vert =
            makeEvent(building, CVector(0, 0, 5));
        CHECK(vert.IsHeadOnCollision(*reinterpret_cast<CPed*>(facing)));
        CHECK(!vert.IsHeadOnCollision(*reinterpret_cast<CPed*>(ped)));
        // Normal (3,4,99) -> flat (0.6,0.8,0); dot -0.8 not head-on.
        CEventBuildingCollision diag =
            makeEvent(building, CVector(3, 4, 99));
        char* down = fakePed(0, -1, 0);
        CHECK(!diag.IsHeadOnCollision(*reinterpret_cast<CPed*>(down)));
        char* opposite = fakePed(-0.6f, -0.8f, 0);
        CHECK(diag.IsHeadOnCollision(*reinterpret_cast<CPed*>(opposite)));
    }

    // AffectsPed: basic gates. Default normal (-1,0,0), ped fwd
    // (1,0,0) gives dot -1.
    {
        S = State{};
        CEventBuildingCollision e = makeEvent(building);
        CHECK(e.AffectsPed(reinterpret_cast<CPed*>(ped)));
        CHECK(S.currentTypeCalls == 3); // re-called per check
        CHECK(S.findTaskType == 267);

        S = State{};
        S.playerPed = ped;
        CHECK(!e.AffectsPed(reinterpret_cast<CPed*>(ped)));
        S = State{};
        S.isAlive = 0;
        CHECK(!e.AffectsPed(reinterpret_cast<CPed*>(ped)));

        CEventBuildingCollision moving = makeEvent(building, CVector(-1, 0, 0), 1);
        S = State{};
        CHECK(!moving.AffectsPed(reinterpret_cast<CPed*>(ped)));
        CEventBuildingCollision neg = makeEvent(building, CVector(-1, 0, 0), -1);
        S = State{};
        CHECK(neg.AffectsPed(reinterpret_cast<CPed*>(ped)));

        // Steep normal z: building flag decides.
        CEventBuildingCollision steep =
            makeEvent(building, CVector(-1, 0, 1));
        S = State{};
        CHECK(!steep.AffectsPed(reinterpret_cast<CPed*>(ped)));
        at<uint8>(building, 0x2A) = 0x40;
        S = State{};
        CHECK(steep.AffectsPed(reinterpret_cast<CPed*>(ped)));
        at<uint8>(building, 0x2A) = 0;
        CEventBuildingCollision shallow =
            makeEvent(building, CVector(-1, 0, 0.5f));
        S = State{};
        CHECK(shallow.AffectsPed(reinterpret_cast<CPed*>(ped)));

        at<void*>(ped, 0x150) = building; // in vehicle (INFERENSI)
        S = State{};
        CHECK(!e.AffectsPed(reinterpret_cast<CPed*>(ped)));
        at<void*>(ped, 0x150) = nullptr;

        // Dot above -0.422: facing away from the wall normal.
        CEventBuildingCollision away = makeEvent(building, CVector(1, 0, 0));
        S = State{};
        CHECK(!away.AffectsPed(reinterpret_cast<CPed*>(ped)));
        CEventBuildingCollision slight =
            makeEvent(building, CVector(-0.4f, 0.9165f, 0));
        S = State{};
        CHECK(!slight.AffectsPed(reinterpret_cast<CPed*>(ped)));
    }

    // AffectsPed: current-event and task gates. Normal x=-0.45
    // (normalised) gives dot -0.45: past -0.422, above -0.5.
    {
        CEventBuildingCollision e =
            makeEvent(building, CVector(-0.45f, 0.893f, 0));
        char* current = fakeObj(0x100);
        at<void*>(current, 0x18) = building;

        S = State{};
        S.currentTypeSeq[0] = S.currentTypeSeq[1] = S.currentTypeSeq[2] = 6;
        S.currentEvent = current;
        CHECK(!e.AffectsPed(reinterpret_cast<CPed*>(ped)));

        at<void*>(current, 0x18) = nullptr; // different building
        S = State{};
        S.currentTypeSeq[0] = S.currentTypeSeq[1] = S.currentTypeSeq[2] = 6;
        S.currentEvent = current;
        CHECK(e.AffectsPed(reinterpret_cast<CPed*>(ped)));

        at<void*>(current, 0x18) = building;
        S = State{};
        S.currentTypeSeq[0] = S.currentTypeSeq[1] = S.currentTypeSeq[2] = 60;
        S.currentEvent = current;
        CHECK(!e.AffectsPed(reinterpret_cast<CPed*>(ped)));

        // Dot -1 (facing fully away): same-building current event
        // does not block.
        CEventBuildingCollision full = makeEvent(building);
        S = State{};
        S.currentTypeSeq[0] = S.currentTypeSeq[1] = S.currentTypeSeq[2] = 6;
        S.currentEvent = current;
        CHECK(full.AffectsPed(reinterpret_cast<CPed*>(ped)));

        S = State{};
        S.foundTask = current; // task 267 active
        CHECK(!full.AffectsPed(reinterpret_cast<CPed*>(ped)));

        S = State{};
        S.currentTypeSeq[0] = S.currentTypeSeq[1] = S.currentTypeSeq[2] = 31;
        CHECK(!full.AffectsPed(reinterpret_cast<CPed*>(ped)));

        S = State{};
        S.currentTypeSeq[0] = S.currentTypeSeq[1] = S.currentTypeSeq[2] = 7;
        CHECK(full.AffectsPed(reinterpret_cast<CPed*>(ped)));
    }

    if (failures == 0)
        std::printf("test_event_building_collision: all checks passed\n");
    return failures ? 1 : 0;
}
