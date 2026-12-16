// Host test for CEventCarUpsideDown (reversed, not verified).
#include "../source/game/Events/EventCarUpsideDown.h"

#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            std::abort();                                               \
        }                                                               \
    } while (0)

// CEvent, CEntity::RegisterReference, CPed::IsPlayer and
// CPed::IsAlive are already reversed elsewhere
// (Events/Event.cpp, Core/Entity.cpp, Peds/Ped.cpp): weak
// definitions here so this test links standalone, real ones
// win when linked together. No libc/libm/std::/global
// new/delete/vtable/typeinfo stubs for CEventCarUpsideDown
// itself.
static int eventNewCalls = 0, eventDeleteCalls = 0;
static int registerCalls = 0, isPlayerCalls = 0, isAliveCalls = 0;
static const void* lastRegisterThis = nullptr;
static const void* lastRegisterSlot = nullptr;
static const void* lastIsPlayerThis = nullptr;
static const void* lastIsAliveThis = nullptr;
// Returned as raw words: the implementation tests bit 0
// only, so values like 2 (bit 0 clear) and 3 (bit 0 set)
// pin that down.
static void* stubIsPlayer = nullptr;
static void* stubIsAlive =
    reinterpret_cast<void*>(uintptr_t{1});

__attribute__((weak)) void* stub_RegisterReference(void* self,
                                                   void* slot)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void* stub_RegisterReference(void* self,
                                                   void* slot) {
    ++registerCalls;
    lastRegisterThis = self;
    lastRegisterSlot = slot;
    return nullptr;
}
__attribute__((weak)) void* stub_IsPlayer(const void* self)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) void* stub_IsPlayer(const void* self) {
    ++isPlayerCalls;
    lastIsPlayerThis = self;
    return stubIsPlayer;
}
__attribute__((weak)) void* stub_IsAlive(const void* self)
    asm("_ZNK4CPed7IsAliveEv");
__attribute__((weak)) void* stub_IsAlive(const void* self) {
    ++isAliveCalls;
    lastIsAliveThis = self;
    return stubIsAlive;
}

__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(
    std::size_t size) noexcept {
    ++eventNewCalls;
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
    ++eventDeleteCalls;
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

namespace {

// Fake CPed/CVehicle storage at the offsets the
// implementation reads: ped+0x548 CharCreatedBy, ped+0x584
// m_nPedFlags bit 8 (bInVehicle), ped+0x590 flags word bit 17
// (bGetOutUpsideDownCar), ped+0x708 m_pMyVehicle, vehicle+0x734
// m_baseVehicleType.
alignas(8) char pedStorage[0x800];
alignas(8) char vehicleStorage[0x800];
alignas(8) char otherVehicleStorage[0x800];

template <typename T>
T& at(char* base, int offset) {
    return *reinterpret_cast<T*>(base + offset);
}

void* word(uintptr_t v) { return reinterpret_cast<void*>(v); }

// Happy-path ped: in vehicle, wants out of the upside-down
// car, CharCreatedBy 1, own vehicle type 0.
CPed* fakePed() {
    std::memset(pedStorage, 0, sizeof(pedStorage));
    std::memset(vehicleStorage, 0, sizeof(vehicleStorage));
    at<unsigned char>(pedStorage, 0x548) = 1;    // CharCreatedBy
    at<unsigned int>(pedStorage, 0x584) = 0x100; // bInVehicle
    at<unsigned int>(pedStorage, 0x590) = 1u << 17;
    at<char*>(pedStorage, 0x708) = vehicleStorage;
    at<int>(vehicleStorage, 0x734) = 0; // m_baseVehicleType
    return reinterpret_cast<CPed*>(pedStorage);
}

} // namespace

int main() {
    CPed* ped = fakePed();
    auto* vehicle =
        reinterpret_cast<CVehicle*>(vehicleStorage);
    auto* otherVehicle =
        reinterpret_cast<CVehicle*>(otherVehicleStorage);

    // Ctor with a vehicle registers a reference on it;
    // inline virtuals and inherited behaviour. The stored
    // vehicle is not the source entity.
    {
        const int before = registerCalls;
        CEventCarUpsideDown e(vehicle);
        CHECK(registerCalls == before + 1);
        CHECK(lastRegisterThis == vehicleStorage);
        CHECK(lastRegisterSlot == &e.m_pVehicle);
        CHECK(e.m_pVehicle == vehicle);
        CHECK(e.m_iAccumulatedTime == 0);
        CHECK(!e.m_bIsPersistent);
        CHECK(e.GetEventType() == 45);
        CHECK(e.GetEventPriority() == 18);
        CHECK(e.GetLifeTime() == 0);
        CHECK(!e.HasEditableResponse());
        CHECK(e.GetSourceEntity() == nullptr);
        CHECK(!e.IsCriminalEvent());
        // Destructor registers AGAIN instead of cleaning up
        // (quirk): same vehicle, same slot.
        const int beforeDtor = registerCalls;
        {
            CEventCarUpsideDown scoped(vehicle);
            CHECK(registerCalls == beforeDtor + 1);
        }
        CHECK(registerCalls == beforeDtor + 2);
        CHECK(lastRegisterThis == vehicleStorage);
    }

    // Null vehicle: neither ctor nor dtor registers.
    {
        const int before = registerCalls;
        {
            CEventCarUpsideDown e(nullptr);
            CHECK(e.m_pVehicle == nullptr);
            CHECK(registerCalls == before);
        }
        CHECK(registerCalls == before);
    }

    // AffectsPed happy path. The event's own vehicle is
    // ignored entirely (quirk): null or a different vehicle
    // changes nothing.
    {
        CEventCarUpsideDown e(nullptr);
        stubIsPlayer = word(0);
        stubIsAlive = word(1);
        CHECK(e.AffectsPed(ped));
        CHECK(lastIsPlayerThis == pedStorage);
        CHECK(lastIsAliveThis == pedStorage);
        CEventCarUpsideDown other(otherVehicle);
        CHECK(other.AffectsPed(ped));
        // Only bit 0 of IsPlayer/IsAlive counts.
        stubIsPlayer = word(2);
        CHECK(e.AffectsPed(ped));
        stubIsPlayer = word(3);
        CHECK(!e.AffectsPed(ped));
        stubIsPlayer = word(0);
        stubIsAlive = word(2);
        CHECK(!e.AffectsPed(ped));
        stubIsAlive = word(3);
        CHECK(e.AffectsPed(ped));
        stubIsAlive = word(1);
    }

    // AffectsPed: player peds are rejected before any flag
    // or IsAlive check; each missing flag rejects too, and
    // neighbouring flag bits do not substitute.
    {
        CEventCarUpsideDown e(nullptr);
        const int aliveBefore = isAliveCalls;
        stubIsPlayer = word(1);
        CHECK(!e.AffectsPed(ped));
        stubIsPlayer = word(0);
        at<unsigned int>(pedStorage, 0x584) = ~0x100u;
        CHECK(!e.AffectsPed(ped));
        at<unsigned int>(pedStorage, 0x584) = 0x100;
        at<unsigned int>(pedStorage, 0x590) = ~(1u << 17);
        CHECK(!e.AffectsPed(ped));
        at<unsigned int>(pedStorage, 0x590) = 1u << 17;
        CHECK(isAliveCalls == aliveBefore);
        CHECK(e.AffectsPed(ped));
    }

    // AffectsPed vehicle-type matrix. CharCreatedBy == 2:
    // null ped vehicle is a clean false, types 5/2/9 reject.
    // Any other CharCreatedBy: type 5 is allowed (quirk),
    // only 2/9 reject. (The null-vehicle dereference on the
    // non-2 path is not exercised here.)
    {
        CEventCarUpsideDown e(nullptr);
        at<unsigned char>(pedStorage, 0x548) = 2;
        at<char*>(pedStorage, 0x708) = nullptr;
        const int aliveBefore = isAliveCalls;
        CHECK(!e.AffectsPed(ped));
        CHECK(isAliveCalls == aliveBefore);
        at<char*>(pedStorage, 0x708) = vehicleStorage;
        for (int type : {5, 2, 9}) {
            at<int>(vehicleStorage, 0x734) = type;
            CHECK(!e.AffectsPed(ped));
        }
        for (int type : {0, 1, 3, 4, 6, 10, -1}) {
            at<int>(vehicleStorage, 0x734) = type;
            CHECK(e.AffectsPed(ped));
        }
        for (int createdBy : {0, 1, 3, 255}) {
            at<unsigned char>(pedStorage, 0x548) =
                static_cast<unsigned char>(createdBy);
            at<int>(vehicleStorage, 0x734) = 5;
            CHECK(e.AffectsPed(ped)); // type 5 allowed (quirk)
            for (int type : {2, 9}) {
                at<int>(vehicleStorage, 0x734) = type;
                CHECK(!e.AffectsPed(ped));
            }
            at<int>(vehicleStorage, 0x734) = 0;
            CHECK(e.AffectsPed(ped));
        }
        ped = fakePed(); // restore happy-path storage
        CHECK(e.AffectsPed(ped));
    }

    // Clone resets accumulated time and persistence (quirk),
    // carries the vehicle and registers on it; deleting the
    // clone registers once more (dtor quirk) and frees
    // through CEvent::operator delete.
    {
        CEventCarUpsideDown e(vehicle);
        e.m_iAccumulatedTime = 999;
        e.m_bIsPersistent = true;
        const int newsBefore = eventNewCalls;
        const int registerBefore = registerCalls;
        CEvent* cloneBase = e.Clone();
        CHECK(cloneBase != nullptr);
        CHECK(eventNewCalls == newsBefore + 1);
        CHECK(registerCalls == registerBefore + 1);
        auto* clone = static_cast<CEventCarUpsideDown*>(cloneBase);
        CHECK(clone->m_pVehicle == vehicle);
        CHECK(lastRegisterSlot == &clone->m_pVehicle);
        CHECK(clone->m_iAccumulatedTime == 0);
        CHECK(!clone->m_bIsPersistent);
        CHECK(clone->GetEventType() == 45);
        CHECK(clone->GetEventPriority() == 18);
        const int deletesBefore = eventDeleteCalls;
        const int registerBeforeDelete = registerCalls;
        delete cloneBase;
        CHECK(eventDeleteCalls == deletesBefore + 1);
        CHECK(registerCalls == registerBeforeDelete + 1);
    }

    std::printf("test_event_car_upside_down OK\n");
    return 0;
}
