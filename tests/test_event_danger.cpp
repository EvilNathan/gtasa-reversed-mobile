// Host test for CEventDanger (reversed, not verified).
#include "../source/game/Events/EventDanger.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

// Every external below is already reversed elsewhere, so all
// stubs are weak (attribute in front of the out-of-line
// definition) and the real definitions win when linked
// together. No libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for CEventDanger itself: base vtables
// come from defining the base member functions below.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct State {
    int registerRef = 0, cleanUpRef = 0;
    int isAlive = 1, isAliveCalls = 0;
    void* leader = nullptr;
    int leaderCalls = 0;
    const void* leaderMembership = nullptr;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

static void* asBool(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(v));
}
template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}
// Entity/ped with simple-transform position, type byte at +0x5A.
static char* fakeEntity(int type, float x, float y, float z) {
    char* e = fakeObj();
    at<uint8>(e, 0x5A) = static_cast<uint8>(type);
    at<float>(e, 0x08) = x;
    at<float>(e, 0x0C) = y;
    at<float>(e, 0x10) = z;
    return e;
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
extern "C" __attribute__((weak)) void* stub_is_alive(void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(void*) {
    ++S.isAliveCalls;
    return asBool(S.isAlive);
}
extern "C" __attribute__((weak)) void* stub_get_leader(const void*)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv");
extern "C" __attribute__((weak)) void* stub_get_leader(
    const void* membership) {
    ++S.leaderCalls;
    S.leaderMembership = membership;
    return S.leader;
}

// CEvent / CEventEditableResponse are reversed in
// Events/Event.cpp and Events/EventEditableResponse.cpp: weak
// definitions here so this test links standalone.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(
    std::size_t size) noexcept {
    ++S.eventNewCalls;
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
    ++S.eventDeleteCalls;
    std::free(ptr);
}
__attribute__((weak)) int32 CEvent::GetEventType() const { return -1; }
__attribute__((weak)) int32 CEvent::GetEventPriority() const {
    return 0;
}
__attribute__((weak)) int32 CEvent::GetLifeTime() const { return 0; }
__attribute__((weak)) CEvent* CEvent::Clone() const { return nullptr; }
__attribute__((weak)) bool CEvent::AffectsPed(CPed*) const {
    return true;
}
__attribute__((weak)) bool CEvent::AffectsPedGroup(CPedGroup*) const {
    return true;
}
__attribute__((weak)) bool CEvent::IsCriminalEvent() const {
    return false;
}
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
__attribute__((weak)) bool CEvent::DoInformVehicleOccupants(
    CPed*) const {
    return false;
}
__attribute__((weak)) bool CEvent::IsValid(CPed*) const {
    return m_bIsPersistent || m_iAccumulatedTime <= GetLifeTime();
}
__attribute__((weak)) bool CEvent::CanBeInterruptedBySameEvent() const {
    return false;
}
__attribute__((weak)) CEventEditableResponse::CEventEditableResponse()
    : m_bWitnessedFirstHand(true), m_iTaskType(200),
      m_iFacialTaskType(-1) {}
__attribute__((weak)) CEventEditableResponse::
    ~CEventEditableResponse() = default;
__attribute__((weak)) CEvent* CEventEditableResponse::Clone() const {
    CEventEditableResponse* clone =
        static_cast<CEventEditableResponse*>(CloneEditable());
    clone->m_bWitnessedFirstHand = m_bWitnessedFirstHand;
    clone->m_iTaskType = m_iTaskType;
    clone->m_iFacialTaskType = m_iFacialTaskType;
    return clone;
}
__attribute__((weak)) bool
CEventEditableResponse::HasEditableResponse() const {
    return true;
}

// Counts virtual GetSourceEntity() calls (AffectsPedGroup quirk).
struct CountingDanger : CEventDanger {
    using CEventDanger::CEventDanger;
    mutable int sourceCalls = 0;
    CEntity* GetSourceEntity() const override {
        ++sourceCalls;
        return CEventDanger::GetSourceEntity();
    }
};

int main() {
    char* dangerPed = fakeEntity(3, 0, 0, 0);   // ped at origin
    char* ped = fakeEntity(3, 3, 4, 1000);      // 2D dist 5, z far
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);
    char* group = fakeObj(0x100);
    CPedGroup* groupPtr = reinterpret_cast<CPedGroup*>(group);

    // ---- ctor / dtor / accessors ----
    {
        CEventDanger ev(reinterpret_cast<CEntity*>(dangerPed), 5.0f);
        CHECK(S.registerRef == 1);
        CHECK(ev.m_pDangerousEntity ==
              reinterpret_cast<CEntity*>(dangerPed));
        CHECK(ev.m_dangerRadius == 5.0f);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
              ev.m_iFacialTaskType == -1);
        CHECK(ev.GetEventType() == 75);
        CHECK(ev.GetEventPriority() == 20);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(ev.GetSourceEntity() ==
              reinterpret_cast<CEntity*>(dangerPed));
        CHECK(ev.HasEditableResponse()); // inherited
    }
    CHECK(S.cleanUpRef == 1);
    {
        CEventDanger ev(nullptr, 1.0f);
        CHECK(S.registerRef == 1); // no register for null entity
        CHECK(ev.GetSourceEntity() == nullptr);
        CHECK(!ev.AffectsPed(pedPtr));
        S.leaderCalls = 0;
        CHECK(!ev.AffectsPedGroup(groupPtr));
        CHECK(S.leaderCalls == 0); // null source short-circuits
    }
    CHECK(S.cleanUpRef == 1); // no cleanup for null entity

    // ---- GetSourceEntity: vehicle resolves to driver ----
    {
        char* vehicle = fakeEntity(2, 0, 0, 0);
        char* driver = fakeEntity(3, 100, 0, 0);
        CEventDanger ev(reinterpret_cast<CEntity*>(vehicle), 5.0f);
        CHECK(ev.GetSourceEntity() ==
              reinterpret_cast<CEntity*>(vehicle)); // no driver
        at<void*>(vehicle, 0x5A0) = driver;
        CHECK(ev.GetSourceEntity() ==
              reinterpret_cast<CEntity*>(driver));
        at<uint8>(vehicle, 0x5A) = 1; // object: no driver lookup
        CHECK(ev.GetSourceEntity() ==
              reinterpret_cast<CEntity*>(vehicle));
        std::free(vehicle);
        std::free(driver);
    }

    // ---- AffectsPed ----
    {
        CEventDanger ev(reinterpret_cast<CEntity*>(dangerPed), 5.0f);
        S.isAlive = 1;
        // Boundary (2D dist == radius) and z ignored (quirk).
        CHECK(ev.AffectsPed(pedPtr));
        S.isAlive = 0;
        CHECK(!ev.AffectsPed(pedPtr)); // dead ped not affected
        S.isAlive = 1;
        at<float>(ped, 0x08) = 6.0f; // 2D dist sqrt(52) > 5
        const int aliveBefore = S.isAliveCalls;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.isAliveCalls == aliveBefore); // range checked first
        at<float>(ped, 0x08) = 3.0f;
        // Ped inside the dangerous entity (vehicle) itself.
        at<void*>(ped, 0x708) = dangerPed;
        CHECK(!ev.AffectsPed(pedPtr));
        at<void*>(ped, 0x708) = nullptr;
        // Matrix position wins over simple transform, both sides.
        char* pedMat = fakeObj(0x100);
        at<float>(pedMat, 0x30) = 100.0f; // far via matrix
        at<void*>(ped, 0x18) = pedMat;
        CHECK(!ev.AffectsPed(pedPtr));
        at<float>(pedMat, 0x30) = 3.0f;
        at<float>(pedMat, 0x34) = 4.0f;
        CHECK(ev.AffectsPed(pedPtr));
        at<void*>(ped, 0x18) = nullptr;
        std::free(pedMat);
        // NaN radius: fcmp/b.le in the original yields false.
        CEventDanger nanEv(reinterpret_cast<CEntity*>(dangerPed),
                           std::nanf(""));
        CHECK(!nanEv.AffectsPed(pedPtr));
    }

    // ---- AffectsPedGroup ----
    {
        CountingDanger ev(reinterpret_cast<CEntity*>(dangerPed),
                          5.0f);
        char* leader = fakeEntity(3, 3, 4, 1000); // 2D dist 5
        S.leader = leader;
        S.leaderCalls = 0;
        S.isAlive = 0; // no IsAlive check in group variant (quirk)
        CHECK(ev.AffectsPedGroup(groupPtr));
        CHECK(ev.sourceCalls == 2); // GetSourceEntity twice (quirk)
        CHECK(S.leaderCalls == 1);
        CHECK(S.leaderMembership == group + 0x10);
        at<float>(leader, 0x08) = 6.0f; // outside radius
        CHECK(!ev.AffectsPedGroup(groupPtr));
        at<float>(leader, 0x08) = 3.0f;
        S.leader = nullptr;
        CHECK(!ev.AffectsPedGroup(groupPtr)); // no leader
        S.isAlive = 1;
        std::free(leader);
    }
    {
        // Non-ped source: leader never consulted.
        char* object = fakeEntity(1, 0, 0, 0);
        CEventDanger ev(reinterpret_cast<CEntity*>(object), 5.0f);
        S.leaderCalls = 0;
        CHECK(!ev.AffectsPedGroup(groupPtr));
        CHECK(S.leaderCalls == 0);
        std::free(object);
        // Vehicle without driver: source is the vehicle, not ped.
        char* vehicle = fakeEntity(2, 0, 0, 0);
        CEventDanger vehEv(reinterpret_cast<CEntity*>(vehicle),
                           5.0f);
        CHECK(!vehEv.AffectsPedGroup(groupPtr));
        CHECK(S.leaderCalls == 0);
        // With a driver the source is a ped, but the leader's
        // distance is to the vehicle, not the driver (quirk):
        // driver far away, vehicle at origin, leader 5 away.
        char* driver = fakeEntity(3, 100, 0, 0);
        at<void*>(vehicle, 0x5A0) = driver;
        char* leader = fakeEntity(3, 3, 4, 0);
        S.leader = leader;
        CHECK(vehEv.AffectsPedGroup(groupPtr));
        // Move the vehicle far (driver stays far, leader near
        // origin): now out of range of the vehicle.
        at<float>(vehicle, 0x08) = 100.0f;
        CHECK(!vehEv.AffectsPedGroup(groupPtr));
        S.leader = nullptr;
        std::free(vehicle);
        std::free(driver);
        std::free(leader);
    }

    // ---- CloneEditable resets editable fields (quirk) ----
    {
        CEventDanger ev(reinterpret_cast<CEntity*>(dangerPed),
                        7.5f);
        ev.m_iTaskType = 7;
        ev.m_iFacialTaskType = 8;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iAccumulatedTime = 99;
        const int refsBefore = S.registerRef;
        CEvent* clone = ev.CloneEditable();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.registerRef == refsBefore + 1);
        CEventDanger* c = static_cast<CEventDanger*>(clone);
        CHECK(c->m_pDangerousEntity == ev.m_pDangerousEntity);
        CHECK(c->m_dangerRadius == 7.5f);
        CHECK(c->m_iTaskType == 200 && c->m_iFacialTaskType == -1);
        CHECK(c->m_bWitnessedFirstHand &&
              c->m_iAccumulatedTime == 0);
        const int cleanBefore = S.cleanUpRef;
        delete clone; // D0 -> CEvent::operator delete
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.eventDeleteCalls == 1);
    }

    std::free(dangerPed);
    std::free(ped);
    std::free(group);
    if (failures == 0)
        std::printf("test_event_danger: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
