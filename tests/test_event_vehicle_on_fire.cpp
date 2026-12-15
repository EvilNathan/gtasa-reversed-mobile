// Host test for CEventVehicleOnFire (reversed, not verified).
#include "../source/game/Events/EventVehicleOnFire.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>

// Every external below is already reversed elsewhere, so all
// stubs are weak (attribute in front of the out-of-line
// definition) and the real definitions win when linked
// together. No libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for CEventVehicleOnFire itself: base
// vtables come from defining the base member functions below.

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
    const void* registerRefAddr = nullptr;
    int isPlayer = 0, isPlayerCalls = 0;
    int isAlive = 1, isAliveCalls = 0;
    void* group = nullptr;
    int getGroupCalls = 0;
    int isLeader = 0, isLeaderCalls = 0;
    const void* leaderMembership = nullptr;
    const void* leaderPed = nullptr;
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
static char* fakeEntity(float x, float y, float z) {
    char* e = fakeObj();
    at<float>(e, 0x08) = x;
    at<float>(e, 0x0C) = y;
    at<float>(e, 0x10) = z;
    return e;
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void*,
                                                          void* ref) {
    ++S.registerRef;
    S.registerRefAddr = ref;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*) {
    ++S.cleanUpRef;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_is_player(void*)
    asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) void* stub_is_player(void*) {
    ++S.isPlayerCalls;
    return asBool(S.isPlayer);
}
extern "C" __attribute__((weak)) void* stub_is_alive(void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(void*) {
    ++S.isAliveCalls;
    return asBool(S.isAlive);
}
extern "C" __attribute__((weak)) void* stub_get_peds_group(void*)
    asm("_ZN10CPedGroups12GetPedsGroupEPK4CPed");
extern "C" __attribute__((weak)) void* stub_get_peds_group(void*) {
    ++S.getGroupCalls;
    return S.group;
}
extern "C" __attribute__((weak)) void* stub_is_leader(void*, void*)
    asm("_ZNK19CPedGroupMembership8IsLeaderEPK4CPed");
extern "C" __attribute__((weak)) void* stub_is_leader(void* membership,
                                                       void* ped) {
    ++S.isLeaderCalls;
    S.leaderMembership = membership;
    S.leaderPed = ped;
    return asBool(S.isLeader);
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

int main() {
    char* vehicle = fakeEntity(0, 0, 0);
    char* otherVehicle = fakeEntity(0, 0, 0);
    char* ped = fakeEntity(6, 8, 0); // 3D dist 10: boundary
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);
    char* group = fakeObj(0x100);

    // ---- ctor / dtor / accessors ----
    {
        CEventVehicleOnFire ev(
            reinterpret_cast<CVehicle*>(vehicle));
        CHECK(S.registerRef == 1);
        CHECK(S.registerRefAddr == &ev.m_pVehicleOnFire);
        CHECK(ev.m_pVehicleOnFire ==
              reinterpret_cast<CVehicle*>(vehicle));
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
              ev.m_iFacialTaskType == -1);
        CHECK(ev.GetEventType() == 79);
        CHECK(ev.GetEventPriority() == 54);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(std::fabs(ev.GetLocalSoundLevel() - 60.0f) < 1e-5f);
        CHECK(ev.HasEditableResponse()); // inherited
    }
    CHECK(S.cleanUpRef == 1);
    {
        CEventVehicleOnFire ev(nullptr);
        CHECK(S.registerRef == 1); // no register for null vehicle
        S.isPlayerCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.isPlayerCalls == 0); // null vehicle short-circuits
    }
    CHECK(S.cleanUpRef == 1); // no cleanup for null vehicle

    // ---- AffectsPed: distance path ----
    {
        CEventVehicleOnFire ev(
            reinterpret_cast<CVehicle*>(vehicle));
        CHECK(ev.AffectsPed(pedPtr)); // distSq == 100 boundary
        at<float>(ped, 0x10) = 1.0f; // z counts (3D): 101 > 100
        CHECK(!ev.AffectsPed(pedPtr));
        at<float>(ped, 0x10) = 0.0f;
        at<float>(ped, 0x08) = std::nanf("");
        CHECK(!ev.AffectsPed(pedPtr)); // NaN yields false
        at<float>(ped, 0x08) = 6.0f;
        // Matrix position wins over simple transform, both sides.
        char* pedMat = fakeObj(0x100);
        at<float>(pedMat, 0x30) = 100.0f;
        at<void*>(ped, 0x18) = pedMat;
        CHECK(!ev.AffectsPed(pedPtr));
        at<float>(pedMat, 0x30) = 0.0f;
        at<float>(pedMat, 0x34) = 0.0f;
        at<float>(pedMat, 0x38) = 10.0f;
        CHECK(ev.AffectsPed(pedPtr));
        at<void*>(ped, 0x18) = nullptr;
        std::free(pedMat);
        char* vehMat = fakeObj(0x100);
        at<float>(vehMat, 0x30) = 100.0f;
        at<void*>(vehicle, 0x18) = vehMat;
        CHECK(!ev.AffectsPed(pedPtr));
        at<void*>(vehicle, 0x18) = nullptr;
        std::free(vehMat);
    }

    // ---- AffectsPed: player / alive / group gates ----
    {
        CEventVehicleOnFire ev(
            reinterpret_cast<CVehicle*>(vehicle));
        S.isPlayer = 1;
        S.isAliveCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr)); // player never affected
        CHECK(S.isAliveCalls == 0);    // IsPlayer checked first
        S.isPlayer = 0;
        S.isAlive = 0;
        S.getGroupCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr)); // dead ped not affected
        CHECK(S.getGroupCalls == 0);
        S.isAlive = 1;
        // Grouped ped: IsLeader consulted at group+0x10.
        S.group = group;
        S.isLeader = 1;
        S.isLeaderCalls = 0;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.isLeaderCalls == 1);
        CHECK(S.leaderMembership == group + 0x10);
        CHECK(S.leaderPed == ped);
        S.group = nullptr;
    }

    // ---- AffectsPed: bInVehicle quirks ----
    {
        CEventVehicleOnFire ev(
            reinterpret_cast<CVehicle*>(vehicle));
        at<float>(ped, 0x08) = 1000.0f; // far away
        at<uint32>(ped, 0x584) = 0x100; // bInVehicle
        // In this vehicle: affected with no distance check.
        at<void*>(ped, 0x708) = vehicle;
        CHECK(ev.AffectsPed(pedPtr));
        // No recorded vehicle: still affected (flag alone).
        at<void*>(ped, 0x708) = nullptr;
        CHECK(ev.AffectsPed(pedPtr));
        // In a different vehicle: unaffected, before IsPlayer.
        at<void*>(ped, 0x708) = otherVehicle;
        S.isPlayerCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.isPlayerCalls == 0);
        // Different vehicle recorded but flag clear: distance
        // path applies (far -> false, near -> true).
        at<uint32>(ped, 0x584) = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        at<float>(ped, 0x08) = 6.0f;
        CHECK(ev.AffectsPed(pedPtr));
        // Grouped non-leader in this vehicle: unaffected,
        // unlike a grouped leader (quirk).
        at<void*>(ped, 0x708) = vehicle;
        at<uint32>(ped, 0x584) = 0x100;
        at<float>(ped, 0x08) = 1000.0f;
        S.group = group;
        S.isLeader = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        S.isLeader = 1;
        CHECK(ev.AffectsPed(pedPtr));
        S.group = nullptr;
        at<void*>(ped, 0x708) = nullptr;
        at<uint32>(ped, 0x584) = 0;
        at<float>(ped, 0x08) = 6.0f;
    }

    // ---- CloneEditable resets editable fields (quirk) ----
    {
        CEventVehicleOnFire ev(
            reinterpret_cast<CVehicle*>(vehicle));
        ev.m_iTaskType = 7;
        ev.m_iFacialTaskType = 8;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iAccumulatedTime = 99;
        const int refsBefore = S.registerRef;
        CEvent* clone = ev.CloneEditable();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.registerRef == refsBefore + 1);
        CEventVehicleOnFire* c =
            static_cast<CEventVehicleOnFire*>(clone);
        CHECK(c->m_pVehicleOnFire == ev.m_pVehicleOnFire);
        CHECK(c->m_iTaskType == 200 && c->m_iFacialTaskType == -1);
        CHECK(c->m_bWitnessedFirstHand &&
              c->m_iAccumulatedTime == 0);
        const int cleanBefore = S.cleanUpRef;
        delete clone; // virtual dtor + pool delete
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.eventDeleteCalls == 1);
    }

    std::free(vehicle);
    std::free(otherVehicle);
    std::free(ped);
    std::free(group);
    if (failures == 0)
        std::printf("all checks passed\n");
    return failures ? 1 : 0;
}
