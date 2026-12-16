// Host test for CMentalState::Process (reversed, not
// verified). The ped/vehicle/intelligence are raw buffers
// with fields poked at the TERAMATI offsets Process reads.
#include "../source/game/Peds/MentalState.h"

#include "../source/game/Events/EventGroup.h"
#include "../source/game/Events/EventHealthLow.h"
#include "../source/game/Events/EventHealthReallyLow.h"
#include "../source/game/Events/EventHighAngerAtPlayer.h"
#include "../source/game/Events/EventLowAngerAtPlayer.h"

#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <new>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stubs: already reversed elsewhere -------------------
// CEvent / CEventEditableResponse / the four events /
// CEventGroup::Add are reversed in their own TUs; weak
// definitions here let this test link standalone and the
// real definitions win when linked together. The event
// type is read back through the virtual GetEventType so
// the test can tell which event Process raised.
static int addedTypes[8];
static int addedCount = 0;
static bool addedPersistent = true;
static const void* addedGroup = nullptr;

__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(
    std::size_t size) noexcept {
    return ::operator new(size, std::nothrow);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
    ::operator delete(ptr);
}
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
    const CEvent&) const {
    return false;
}
__attribute__((weak)) float CEvent::GetLocalSoundLevel() const {
    return 0.0f;
}
__attribute__((weak)) bool CEvent::DoInformVehicleOccupants(
    CPed*) const {
    return false;
}
__attribute__((weak)) bool CEvent::IsValid(CPed*) const { return true; }
__attribute__((weak)) bool CEvent::CanBeInterruptedBySameEvent() const {
    return false;
}
__attribute__((weak)) CEventEditableResponse::CEventEditableResponse()
    : m_bWitnessedFirstHand(true), m_iTaskType(200),
      m_iFacialTaskType(-1) {}
__attribute__((weak)) CEventEditableResponse::
    ~CEventEditableResponse() = default;
__attribute__((weak)) CEvent* CEventEditableResponse::Clone() const {
    return nullptr;
}
__attribute__((weak)) bool
CEventEditableResponse::HasEditableResponse() const {
    return true;
}

#define STUB_EVENT(Class, Type)                                        \
    __attribute__((weak)) Class::~Class() = default;                   \
    __attribute__((weak)) int32 Class::GetEventType() const {          \
        return Type;                                                   \
    }                                                                  \
    __attribute__((weak)) int32 Class::GetEventPriority() const {      \
        return 0;                                                      \
    }                                                                  \
    __attribute__((weak)) int32 Class::GetLifeTime() const {           \
        return 0;                                                      \
    }                                                                  \
    __attribute__((weak)) CEvent* Class::CloneEditable() const {       \
        return nullptr;                                                \
    }                                                                  \
    __attribute__((weak)) bool Class::AffectsPed(CPed*) const {        \
        return true;                                                   \
    }

STUB_EVENT(CEventHealthLow, 53)
STUB_EVENT(CEventHealthReallyLow, 52)
STUB_EVENT(CEventLowAngerAtPlayer, 50)
__attribute__((weak)) CEventHighAngerAtPlayer::
    CEventHighAngerAtPlayer() = default;
STUB_EVENT(CEventHighAngerAtPlayer, 51)

__attribute__((weak)) CEvent* CEventGroup::Add(CEvent& event,
                                               const bool bPersistent) {
    if (addedCount < 8)
        addedTypes[addedCount] = event.GetEventType();
    ++addedCount;
    addedPersistent = bPersistent;
    addedGroup = this;
    return nullptr;
}

// ---- fake ped -------------------------------------------------
alignas(16) static uint8 pedBuf[0x800];
alignas(16) static uint8 intelligenceBuf[0x440];
alignas(16) static uint8 vehicleBuf[0x700];

template <typename T>
static void poke(uint8* base, std::size_t offset, T value) {
    std::memcpy(base + offset, &value, sizeof(T));
}

struct Fixture {
    CMentalState ms{};

    // inVehicle: bInVehicle flag; withVehicle: m_pMyVehicle
    // non-null (vehicle health poked at +0x634).
    void run(float health, bool inVehicle, bool withVehicle,
             float vehicleHealth) {
        std::memset(pedBuf, 0, sizeof(pedBuf));
        std::memset(vehicleBuf, 0, sizeof(vehicleBuf));
        poke<float>(pedBuf, 0x6AC, health);
        poke<uint64>(pedBuf, 0x584, inVehicle ? (1ull << 8) : 0ull);
        poke<void*>(pedBuf, 0x538, intelligenceBuf);
        poke<void*>(pedBuf, 0x708,
                    withVehicle ? static_cast<void*>(vehicleBuf)
                                : nullptr);
        poke<float>(vehicleBuf, 0x634, vehicleHealth);
        addedCount = 0;
        addedPersistent = true;
        addedGroup = nullptr;
        ms.Process(*reinterpret_cast<const CPed*>(pedBuf));
    }
    void onFoot(float health) { run(health, false, false, 0.0f); }
    void inCar(float vehicleHealth) {
        run(100.0f, true, true, vehicleHealth);
    }
};

static bool added(int type) {
    return addedCount == 1 && addedTypes[0] == type;
}

int main() {
    CHECK(sizeof(CMentalState) == 0x1C);

    // ---- on foot: health crossings ----
    {
        Fixture f;
        f.ms.m_iLastHealth = 50;
        f.onFoot(49.9f); // truncates to 49
        CHECK(added(53)); // HealthLow
        CHECK(f.ms.m_iHealth == 49 && f.ms.m_iLastHealth == 49);
        CHECK(!addedPersistent);
        CHECK(addedGroup == intelligenceBuf + 0xC8);
    }
    {
        Fixture f;
        f.ms.m_iLastHealth = 50;
        f.onFoot(9.0f);
        CHECK(added(52)); // HealthReallyLow
    }
    {
        Fixture f;
        f.ms.m_iLastHealth = 50;
        f.onFoot(50.0f);
        CHECK(addedCount == 0);
    }
    {
        Fixture f; // already below 50: no Low, ReallyLow only
        f.ms.m_iLastHealth = 49;
        f.onFoot(10.0f);
        CHECK(addedCount == 0);
        f.ms.m_iLastHealth = 10;
        f.onFoot(9.0f);
        CHECK(added(52));
        f.ms.m_iLastHealth = 9; // already really low: silent
        f.onFoot(0.0f);
        CHECK(addedCount == 0);
    }
    {
        Fixture f; // negative health: stored wraps, the
                   // unsigned int32 comparison sees a huge
                   // value and raises nothing (quirk)
        f.ms.m_iLastHealth = 100;
        f.onFoot(-5.0f);
        CHECK(addedCount == 0);
        CHECK(f.ms.m_iHealth == 65531 && f.ms.m_iLastHealth == 65531);
    }

    // ---- in car: car-health crossings ----
    {
        Fixture f;
        f.ms.m_iLastCarHealth = 600;
        f.inCar(599.0f);
        CHECK(added(53));
        CHECK(f.ms.m_iCarHealth == 599 && f.ms.m_iLastCarHealth == 599);
        CHECK(f.ms.m_iHealth == 100); // ped health still sampled
    }
    {
        Fixture f;
        f.ms.m_iLastCarHealth = 600;
        f.inCar(300.0f);
        CHECK(added(53)); // 300 is Low, not ReallyLow
        f.ms.m_iLastCarHealth = 600;
        f.inCar(299.0f);
        CHECK(added(52));
        f.ms.m_iLastCarHealth = 600;
        f.inCar(600.0f);
        CHECK(addedCount == 0);
    }
    {
        Fixture f;
        f.ms.m_iLastCarHealth = 300;
        f.inCar(299.0f);
        CHECK(added(52));
        f.ms.m_iLastCarHealth = 299; // already really low
        f.inCar(0.0f);
        CHECK(addedCount == 0);
        f.ms.m_iLastCarHealth = 599; // no Low from below 600
        f.inCar(300.0f);
        CHECK(addedCount == 0);
    }
    {
        Fixture f; // bInVehicle but no vehicle: in-car
                   // branch on the stale m_iCarHealth
        f.ms.m_iLastCarHealth = 600;
        f.ms.m_iCarHealth = 100;
        f.ms.m_iLastHealth = 100;
        f.run(5.0f, true, false, 0.0f);
        CHECK(added(52)); // car ReallyLow, not ped health
        CHECK(f.ms.m_iCarHealth == 100);
    }
    {
        Fixture f; // on foot: car health untouched, but
                   // last-car still copies it
        f.ms.m_iCarHealth = 777;
        f.ms.m_iLastCarHealth = 600;
        f.onFoot(100.0f);
        CHECK(addedCount == 0);
        CHECK(f.ms.m_iCarHealth == 777 && f.ms.m_iLastCarHealth == 777);
    }

    // ---- anger crossings (health kept quiet) ----
    {
        Fixture f;
        f.ms.m_iLastAngerAtPlayer = 3;
        f.ms.m_iAngerAtPlayer = 4;
        f.onFoot(100.0f);
        CHECK(added(50)); // LowAnger
        CHECK(f.ms.m_iLastAngerAtPlayer == 4);
    }
    {
        Fixture f;
        f.ms.m_iLastAngerAtPlayer = 3;
        f.ms.m_iAngerAtPlayer = 7;
        f.onFoot(100.0f);
        CHECK(added(51)); // HighAnger, not Low
        f.ms.m_iLastAngerAtPlayer = 6;
        f.ms.m_iAngerAtPlayer = 7;
        f.onFoot(100.0f);
        CHECK(added(51));
        f.ms.m_iLastAngerAtPlayer = 7; // already high: silent
        f.ms.m_iAngerAtPlayer = 10;
        f.onFoot(100.0f);
        CHECK(addedCount == 0);
        f.ms.m_iLastAngerAtPlayer = 4; // mid to mid: silent
        f.ms.m_iAngerAtPlayer = 6;
        f.onFoot(100.0f);
        CHECK(addedCount == 0);
        f.ms.m_iLastAngerAtPlayer = 3;
        f.ms.m_iAngerAtPlayer = 3;
        f.onFoot(100.0f);
        CHECK(addedCount == 0);
    }

    // ---- both events in one call, health first ----
    {
        Fixture f;
        f.ms.m_iLastHealth = 100;
        f.ms.m_iLastAngerAtPlayer = 0;
        f.ms.m_iAngerAtPlayer = 7;
        f.ms.m_bInCarLastTime = 0xAB; // never touched
        std::memset(f.ms.m_angerTimer, 0xCD, sizeof(f.ms.m_angerTimer));
        f.onFoot(5.0f);
        CHECK(addedCount == 2);
        CHECK(addedTypes[0] == 52 && addedTypes[1] == 51);
        CHECK(f.ms.m_bInCarLastTime == 0xAB);
        for (uint8 b : f.ms.m_angerTimer)
            CHECK(b == 0xCD);
    }

    if (failures == 0)
        std::printf("test_mental_state: all checks passed\n");
    return failures ? 1 : 0;
}
