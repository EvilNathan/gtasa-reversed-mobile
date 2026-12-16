// Host test for CEventSoundLoud (reversed, not verified).
#include "../source/game/Events/EventSoundLoud.h"

#include "../source/game/Core/Vector.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>

// Every external below is already reversed elsewhere, so all
// stubs are weak (attribute in front of the out-of-line
// definition) and the real definitions win when linked
// together. No libc/libm/std::/global new/delete stubs, and
// no vtable/typeinfo stubs: vtables come from defining the
// member functions below. The CEventSoundLoud virtuals that
// have no ledger symbol are not reversed yet, so those get
// strong inert definitions instead (see below).

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct State {
    int isPlayer = 0, isPlayerCalls = 0;
    int isAlive = 1, isAliveCalls = 0;
    float soundLevel = 0.0f;
    int getSoundLevelCalls = 0;
    const void* getSoundLevelEntity = nullptr;
    CVector getSoundLevelPos;
    const void* getSoundLevelThis = nullptr;
};
static State S;

static void* asBool(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(v));
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_is_player(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) void* stub_is_player(const void*) {
    ++S.isPlayerCalls;
    return asBool(S.isPlayer);
}
extern "C" __attribute__((weak)) void* stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(const void*) {
    ++S.isAliveCalls;
    return asBool(S.isAlive);
}

// CEvent / CEventEditableResponse are reversed in
// Events/Event.cpp and Events/EventEditableResponse.cpp: weak
// definitions here so this test links standalone.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(
    std::size_t size) noexcept {
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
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
// Controllable stand-in for the reversed CEvent::GetSoundLevel
// (0x441438): records its arguments and returns S.soundLevel,
// so the >= 70.0f gate in AffectsPed is tested exactly.
__attribute__((weak)) float
CEvent::GetSoundLevel(const CEntity* entity,
                      const CVector& pos) const {
    ++S.getSoundLevelCalls;
    S.getSoundLevelThis = this;
    S.getSoundLevelEntity = entity;
    S.getSoundLevelPos = pos;
    return S.soundLevel;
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

// The remaining CEventSoundLoud virtuals are not reversed
// yet (no ledger symbols, declared but undefined in the
// header), so they get strong inert definitions here — the
// key-function destructor among them, which is also what
// lets the test subclass below link. GetSourceEntity is the
// one AffectsPed actually dispatches to (slot 11), so it
// faithfully returns the stored entity (INFERENSI body) and
// counts its calls.
static int getSourceCalls = 0;
CEventSoundLoud::~CEventSoundLoud() = default;
int32 CEventSoundLoud::GetEventType() const { return -1; }
int32 CEventSoundLoud::GetEventPriority() const { return 0; }
int32 CEventSoundLoud::GetLifeTime() const { return 0; }
CEvent* CEventSoundLoud::CloneEditable() const { return nullptr; }
CEntity* CEventSoundLoud::GetSourceEntity() const {
    ++getSourceCalls;
    return m_pEntityMakingSound;
}
float CEventSoundLoud::GetLocalSoundLevel() const {
    return m_Volume;
}

template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

int main() {
    char* entity = static_cast<char*>(std::calloc(1, 0x100));
    char* ped = static_cast<char*>(std::calloc(1, 0x100));
    char* matrix = static_cast<char*>(std::calloc(1, 0x100));
    CEntity* entityPtr = reinterpret_cast<CEntity*>(entity);
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);
    // Ped simple-transform position at +0x08, no matrix.
    at<CVector>(ped, 0x08) = CVector(1.0f, 2.0f, 3.0f);

    CEventSoundLoud ev;
    ev.m_pEntityMakingSound = entityPtr;
    ev.m_Volume = 90.0f;
    CHECK(ev.GetVolume() == 90.0f);
    CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
    CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
          ev.m_iFacialTaskType == -1);

    // Loud enough at the ped: affects. GetSoundLevel gets a
    // null entity and the ped's simple-transform position.
    S.soundLevel = 85.0f;
    CHECK(ev.AffectsPed(pedPtr));
    CHECK(S.isPlayerCalls == 1 && S.isAliveCalls == 1);
    CHECK(getSourceCalls == 1);
    CHECK(S.getSoundLevelCalls == 1);
    CHECK(S.getSoundLevelThis == &ev);
    CHECK(S.getSoundLevelEntity == nullptr);
    CHECK(S.getSoundLevelPos.x == 1.0f &&
          S.getSoundLevelPos.y == 2.0f &&
          S.getSoundLevelPos.z == 3.0f);

    // Threshold is >= 70.0f exactly.
    S.soundLevel = 70.0f;
    CHECK(ev.AffectsPed(pedPtr));
    S.soundLevel = std::nextafter(70.0f, 0.0f);
    CHECK(!ev.AffectsPed(pedPtr));
    S.soundLevel = 0.0f;
    CHECK(!ev.AffectsPed(pedPtr));
    // NaN fails the fcmp/cset ge gate.
    S.soundLevel = std::numeric_limits<float>::quiet_NaN();
    CHECK(!ev.AffectsPed(pedPtr));
    S.soundLevel = 85.0f;

    // Player ped: rejected before IsAlive is asked.
    S.isPlayer = 1;
    {
        const int alive = S.isAliveCalls;
        const int src = getSourceCalls;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.isAliveCalls == alive);
        CHECK(getSourceCalls == src);
    }
    S.isPlayer = 0;

    // Dead ped: rejected before the source is asked.
    S.isAlive = 0;
    {
        const int src = getSourceCalls;
        const int lvl = S.getSoundLevelCalls;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(getSourceCalls == src);
        CHECK(S.getSoundLevelCalls == lvl);
    }
    S.isAlive = 1;

    // Null source: false (opposite of CEventSoundQuiet), and
    // GetSoundLevel is never reached, however loud.
    ev.m_pEntityMakingSound = nullptr;
    {
        const int lvl = S.getSoundLevelCalls;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.getSoundLevelCalls == lvl);
    }
    ev.m_pEntityMakingSound = entityPtr;

    // Ped matrix position wins over the simple transform.
    at<void*>(ped, 0x18) = matrix;
    at<CVector>(matrix, 0x30) = CVector(7.0f, 8.0f, 9.0f);
    CHECK(ev.AffectsPed(pedPtr));
    CHECK(S.getSoundLevelPos.x == 7.0f &&
          S.getSoundLevelPos.y == 8.0f &&
          S.getSoundLevelPos.z == 9.0f);
    at<void*>(ped, 0x18) = nullptr;

    std::free(entity);
    std::free(ped);
    std::free(matrix);
    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
