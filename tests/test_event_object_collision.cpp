// Host test for CEventObjectCollision (reversed, not verified).
#include "../source/game/Events/EventObjectCollision.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Symbols already reversed elsewhere get weak stubs (attribute in
// front of the out-of-line definition) so the real definitions win
// when linked together; there are no not-yet-reversed externals in
// this TU, so no strong stubs are needed. No libc/libm/std::/
// global new/delete stubs, and no vtable/typeinfo stubs for
// CEventObjectCollision itself: the base vtable comes from
// defining the base members below.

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
    return ped;
}
static CEventObjectCollision makeEvent(void* object,
                                       CVector normal = CVector(-1, 0, 0),
                                       int32 moveState = 0) {
    return CEventObjectCollision(
        7, 2.5f, static_cast<const CObject*>(object), normal,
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
    char* object = fakeObj(0x100);
    char* ped = fakePed();

    // Static / getters.
    CHECK(Near(CEventObjectCollision::ms_fStraightAheadDotProduct,
               0.9397f));

    // Ctor / dtor, moveState truncation quirk.
    {
        S = State{};
        CEventObjectCollision e = makeEvent(object, CVector(1, 2, 3),
                                            0x10001);
        CHECK(e.m_iPieceType == 7 && e.m_iMoveState == 1);
        CHECK(Near(e.m_fImpulseMagnitude, 2.5f));
        CHECK(e.m_pObject == reinterpret_cast<CObject*>(object));
        CHECK(e.m_vNormal.x == 1 && e.m_vNormal.z == 3);
        CHECK(e.m_vPos.x == 10 && e.m_vPos.z == 30);
        CHECK(e.m_iAccumulatedTime == 0 && !e.m_bIsPersistent);
        CHECK(S.registerRef == 1);
        CHECK(e.GetEventType() == 5 && e.GetEventPriority() == 57);
        CHECK(e.GetLifeTime() == 0);
    }
    CHECK(S.cleanUpRef == 1);
    {
        S = State{};
        CEventObjectCollision e = makeEvent(nullptr);
        CHECK(!e.m_pObject && S.registerRef == 0);
    }
    CHECK(S.cleanUpRef == 0);

    // TakesPriorityOver: always true (quirk), even over itself
    // and a higher-priority event.
    {
        CEventObjectCollision e = makeEvent(object);
        FakeEvent same(5), other(7);
        CHECK(e.TakesPriorityOver(same));
        CHECK(e.TakesPriorityOver(other));
        CHECK(e.TakesPriorityOver(e));
    }

    // Clone: fields copied, base reset (quirk), ref registered.
    {
        S = State{};
        CEventObjectCollision e = makeEvent(object, CVector(1, 2, 3),
                                            -3);
        e.m_iAccumulatedTime = 99;
        e.m_bIsPersistent = true;
        CEvent* clone = e.Clone();
        CHECK(clone && S.eventNewCalls == 1 && S.registerRef == 2);
        auto* c = static_cast<CEventObjectCollision*>(clone);
        CHECK(c->m_iPieceType == 7 && c->m_iMoveState == -3);
        CHECK(Near(c->m_fImpulseMagnitude, 2.5f));
        CHECK(c->m_pObject == e.m_pObject);
        CHECK(c->m_vNormal.y == 2 && c->m_vPos.y == 20);
        CHECK(c->m_iAccumulatedTime == 0 && !c->m_bIsPersistent);
        delete clone;
        CHECK(S.eventDeleteCalls == 1 && S.cleanUpRef == 1);
    }

    // AffectsPed gates, in original order. moveState and the
    // normal are not consulted (quirk).
    {
        CEventObjectCollision e = makeEvent(object, CVector(1, 0, 0), 1);
        S = State{};
        CHECK(e.AffectsPed(reinterpret_cast<CPed*>(ped)));

        at<void*>(ped, 0x150) = object; // in vehicle (INFERENSI)
        S = State{};
        CHECK(!e.AffectsPed(reinterpret_cast<CPed*>(ped)));
        at<void*>(ped, 0x150) = nullptr;

        CEventObjectCollision noObject = makeEvent(nullptr);
        S = State{};
        CHECK(!noObject.AffectsPed(reinterpret_cast<CPed*>(ped)));

        at<uint8>(object, 0x64) = 0x20; // bDoorPhysics (INFERENSI)
        S = State{};
        CHECK(!e.AffectsPed(reinterpret_cast<CPed*>(ped)));
        at<uint8>(object, 0x64) = 0xDF; // every other bit set
        S = State{};
        CHECK(e.AffectsPed(reinterpret_cast<CPed*>(ped)));
        at<uint8>(object, 0x64) = 0;

        S = State{};
        S.playerPed = ped;
        CHECK(!e.AffectsPed(reinterpret_cast<CPed*>(ped)));
        S = State{};
        S.isAlive = 0;
        CHECK(!e.AffectsPed(reinterpret_cast<CPed*>(ped)));
    }

    // IsHeadOnCollision: dot < -0.9397.
    {
        char* facing = fakePed(-1, 0, 0);
        CEventObjectCollision e = makeEvent(object, CVector(1, 0, 0));
        CHECK(e.IsHeadOnCollision(*reinterpret_cast<CPed*>(facing)));
        CHECK(!e.IsHeadOnCollision(*reinterpret_cast<CPed*>(ped)));
        // Vertical normal: flattened to zero, Normalise quirk (1,0,0).
        CEventObjectCollision vert = makeEvent(object, CVector(0, 0, 5));
        CHECK(vert.IsHeadOnCollision(*reinterpret_cast<CPed*>(facing)));
        CHECK(!vert.IsHeadOnCollision(*reinterpret_cast<CPed*>(ped)));
        // Normal (3,4,99) -> flat (0.6,0.8,0); dot -0.8 not head-on
        // (threshold is stricter than the building variant's 0.866).
        CEventObjectCollision diag = makeEvent(object, CVector(3, 4, 99));
        char* down = fakePed(0, -1, 0);
        CHECK(!diag.IsHeadOnCollision(*reinterpret_cast<CPed*>(down)));
        char* opposite = fakePed(-0.6f, -0.8f, 0);
        CHECK(diag.IsHeadOnCollision(*reinterpret_cast<CPed*>(opposite)));
        // Boundary: dot exactly -0.9397 is not head-on (strict <).
        char* edge = fakePed(-0.9397f, 0, 0);
        CHECK(!e.IsHeadOnCollision(*reinterpret_cast<CPed*>(edge)));
        char* past = fakePed(-0.94f, 0, 0);
        CHECK(e.IsHeadOnCollision(*reinterpret_cast<CPed*>(past)));
    }

    if (failures == 0)
        std::printf("test_event_object_collision: all checks passed\n");
    return failures ? 1 : 0;
}
