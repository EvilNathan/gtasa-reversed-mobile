// Host test for CEventAttractor (reversed, not verified).
#include "../source/game/Events/EventAttractor.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

// Stub strength: externals already reversed elsewhere get
// weak stubs (attribute in front of the out-of-line
// definition) so the real definitions win when linked
// together; FindPlayerWanted and g_ikChainMan are not yet
// reversed (only weak inert stubs exist in
// collision_stubs.cpp), so their stubs here are STRONG. No
// libc/libm/std::/global new/delete stubs (rand/srand are
// the real libc ones, as in the original), and no
// vtable/typeinfo stubs for CEventAttractor itself: base
// vtables come from defining the base member functions
// below.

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
    void* effects[8] = {};
    int get2dEffectCalls = 0;
    int isAlive = 1;
    void* foundTask = nullptr;
    int findTaskType = -1;
    void* wanted = nullptr;
    int wantedArg = 0, wantedCalls = 0;
    int pedMICan = 1, pedMIModel = -1;
    const char* pedMIName = nullptr;
    void* activeTask = nullptr;
    const void* taskManagerThis = nullptr;
    int taskType = 0;
    int isLooking = 0;
    int lookAtCalls = 0;
    char lookAtName[32] = {};
    void* lookAtPed = nullptr;
    void* lookAtEntity = nullptr;
    int lookAtDuration = 0, lookAtArg5 = 0, lookAtArg9 = 0,
        lookAtArg10 = 0;
    int lookAtFlag7 = -1, lookAtFlag11 = -1;
    float lookAtBlend = 0.0f;
    float lookAtVec[3] = {};
    int allocateMatrixCalls = 0;
    void* allocatedMatrix = nullptr;
    int updateMatrixCalls = 0;
    const void* updateMatrixThis = nullptr;
    void* updateMatrixArg = nullptr;
    const void* mulMatrix = nullptr;
    const void* mulVec = nullptr;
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
extern "C" __attribute__((weak)) void* stub_get_2d_effect(void*, int)
    asm("_ZN14CBaseModelInfo11Get2dEffectEi");
extern "C" __attribute__((weak)) void* stub_get_2d_effect(void*,
                                                           int i) {
    ++S.get2dEffectCalls;
    return S.effects[i];
}
__attribute__((weak)) void* stub_model_info_ptrs[20000]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern "C" __attribute__((weak)) void* stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(const void*) {
    return asBool(S.isAlive);
}
extern "C" __attribute__((weak)) void* stub_find_task(const void*, int)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
extern "C" __attribute__((weak)) void* stub_find_task(const void*,
                                                       int type) {
    S.findTaskType = type;
    return S.foundTask;
}
extern "C" __attribute__((weak)) void* stub_ped_mi_can(int, char*)
    asm("_ZN11CPopulation32PedMICanBeCreatedAtThisAttractorEiPc");
extern "C" __attribute__((weak)) void* stub_ped_mi_can(int model,
                                                        char* name) {
    S.pedMIModel = model;
    S.pedMIName = name;
    return asBool(S.pedMICan);
}
extern "C" __attribute__((weak)) void* stub_get_active_task(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
extern "C" __attribute__((weak)) void* stub_get_active_task(
    const void* self) {
    S.taskManagerThis = self;
    return S.activeTask;
}
extern "C" __attribute__((weak)) void* stub_is_looking(void*, void*)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
extern "C" __attribute__((weak)) void* stub_is_looking(void*, void*) {
    return asBool(S.isLooking);
}
extern "C" __attribute__((weak)) void stub_look_at(
    void*, char*, void*, void*, int, int, float*, unsigned char,
    float, int, int, unsigned char)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
extern "C" __attribute__((weak)) void stub_look_at(
    void*, char* name, void* ped, void* entity, int duration,
    int arg5, float* vec, unsigned char flag7, float blend,
    int arg9, int arg10, unsigned char flag11) {
    ++S.lookAtCalls;
    std::strncpy(S.lookAtName, name, sizeof(S.lookAtName) - 1);
    S.lookAtPed = ped;
    S.lookAtEntity = entity;
    S.lookAtDuration = duration;
    S.lookAtArg5 = arg5;
    S.lookAtVec[0] = vec[0];
    S.lookAtVec[1] = vec[1];
    S.lookAtVec[2] = vec[2];
    S.lookAtFlag7 = flag7;
    S.lookAtBlend = blend;
    S.lookAtArg9 = arg9;
    S.lookAtArg10 = arg10;
    S.lookAtFlag11 = flag11;
}
extern "C" __attribute__((weak)) void* stub_allocate_matrix(void*)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
extern "C" __attribute__((weak)) void* stub_allocate_matrix(
    void* entity) {
    ++S.allocateMatrixCalls;
    at<void*>(entity, 0x18) = S.allocatedMatrix;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_update_matrix(const void*,
                                                           void*)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
extern "C" __attribute__((weak)) void* stub_update_matrix(
    const void* self, void* matrix) {
    ++S.updateMatrixCalls;
    S.updateMatrixThis = self;
    S.updateMatrixArg = matrix;
    return nullptr;
}
struct Vec3 {
    float x, y, z;
};
extern "C" __attribute__((weak)) Vec3 stub_matrix_mul_vec(const void*,
                                                           const void*)
    asm("_ZmlRK7CMatrixRK7CVector");
extern "C" __attribute__((weak)) Vec3 stub_matrix_mul_vec(
    const void* matrix, const void* vec) {
    S.mulMatrix = matrix;
    S.mulVec = vec;
    return Vec3{1.0f, 2.0f, 3.0f};
}
__attribute__((weak)) float stub_rain asm("_ZN8CWeather4RainE");

// ---- STRONG stubs: not yet reversed ------------------------------
extern "C" void* stub_find_player_wanted(int)
    asm("_Z16FindPlayerWantedi");
extern "C" void* stub_find_player_wanted(int player) {
    ++S.wantedCalls;
    S.wantedArg = player;
    return S.wanted;
}
alignas(16) char stub_g_ik_chain_man[0x100] asm("g_ikChainMan");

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

// Counts virtual GetEventType() calls (AffectsPed quirk) and
// can report a non-27 type.
struct CountingAttractor : CEventAttractor {
    using CEventAttractor::CEventAttractor;
    mutable int typeCalls = 0;
    int32 type = 27;
    int32 GetEventType() const override {
        ++typeCalls;
        return type;
    }
};

static int32 fakeGetTaskType(const void*) { return S.taskType; }

int main() {
    std::srand(1);
    char* entity = fakeObj();
    char* effect = fakeObj(0x100);
    char* modelInfo = fakeObj(0x100);
    char* ped = fakeObj();
    char* intelligence = fakeObj(0x100);
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);
    CEntity* entityPtr = reinterpret_cast<CEntity*>(entity);
    C2dEffect* effectPtr = reinterpret_cast<C2dEffect*>(effect);

    at<int16>(entity, 0x32) = 42; // model index
    stub_model_info_ptrs[42] = modelInfo;
    at<uint8>(modelInfo, 0x27) = 2; // 2d-effect count
    at<uint8>(effect, 0x0C) = 3;    // effect type
    std::strcpy(effect + 0x38, "PED_ATM");
    S.effects[0] = fakeObj(0x100);
    S.effects[1] = effect;
    at<void*>(ped, 0x538) = intelligence;
    at<int16>(ped, 0x32) = 7;

    // ---- ctor / dtor / accessors ----
    {
        CEventAttractor ev(effectPtr, entityPtr, 1);
        CHECK(S.registerRef == 1);
        CHECK(ev.m_pEffect == effectPtr && ev.m_pEntity == entityPtr);
        CHECK(ev.m_forceUse == 1);
        CHECK(ev.GetEffect() == effectPtr);
        CHECK(ev.GetEntity() == entityPtr);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
              ev.m_iFacialTaskType == -1);
        CHECK(ev.GetEventType() == 27);
        CHECK(ev.GetEventPriority() == 0);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(ev.HasEditableResponse()); // inherited
        CHECK(ev.GetSourceEntity() == nullptr); // inherited
    }
    CHECK(S.cleanUpRef == 1);
    {
        CEventAttractor ev(effectPtr, nullptr, 0);
        CHECK(S.registerRef == 1); // no register for null entity
        CHECK(!ev.AffectsPed(pedPtr)); // type 27, null entity
    }
    CHECK(S.cleanUpRef == 1); // no cleanup for null entity

    // ---- IsEffectActive ----
    S.get2dEffectCalls = 0;
    CHECK(CEventAttractor::IsEffectActive(entityPtr, effectPtr));
    CHECK(S.get2dEffectCalls == 2); // match is second entry
    S.effects[0] = effect;
    S.get2dEffectCalls = 0;
    CHECK(CEventAttractor::IsEffectActive(entityPtr, effectPtr));
    CHECK(S.get2dEffectCalls == 1); // early exit (quirk)
    S.effects[0] = S.effects[1];
    S.effects[1] = fakeObj(0x100);
    at<uint8>(effect, 0x0C) = 2; // wrong type byte
    CHECK(!CEventAttractor::IsEffectActive(entityPtr, effectPtr));
    at<uint8>(effect, 0x0C) = 3;
    S.effects[0] = fakeObj(0x100);
    CHECK(!CEventAttractor::IsEffectActive(entityPtr, effectPtr));
    at<uint8>(modelInfo, 0x27) = 0; // no effects at all
    S.get2dEffectCalls = 0;
    CHECK(!CEventAttractor::IsEffectActive(entityPtr, effectPtr));
    CHECK(S.get2dEffectCalls == 0);
    at<uint8>(modelInfo, 0x27) = 2;
    S.effects[1] = effect; // active again for AffectsPed

    // ---- AffectsPed gates ----
    {
        CountingAttractor ev(effectPtr, entityPtr, 0);
        S.isAlive = 0;
        CHECK(!ev.AffectsPed(pedPtr)); // dead ped
        CHECK(ev.typeCalls == 0);
        S.isAlive = 1;
        // Effect inactive: second GetEventType gate stops it.
        S.effects[1] = fakeObj(0x100);
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(ev.typeCalls == 2);
        S.effects[1] = effect;
        // Already has the attractor task (1215).
        S.foundTask = fakeObj(0x100);
        ev.typeCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.findTaskType == 1215);
        CHECK(ev.typeCalls == 2); // ped type != 6: no third call
        S.foundTask = nullptr;
        // Non-27 type skips the IsEffectActive gate entirely.
        ev.type = 28;
        S.effects[1] = fakeObj(0x100);
        S.get2dEffectCalls = 0;
        at<uint8>(effect, 0x35) = 0; // first roll always fails
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.get2dEffectCalls == 0);
        ev.type = 27;
        S.effects[1] = effect;
    }
    // Player branch: ped type 6.
    {
        CountingAttractor ev(effectPtr, entityPtr, 0);
        at<int32>(ped, 0x720) = 6;
        char* wanted = fakeObj(0x100);
        S.wanted = wanted;
        S.wantedCalls = 0;
        at<int32>(wanted, 0x2C) = 1; // wanted: blocked
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.wantedCalls == 1 && S.wantedArg == -1);
        CHECK(ev.typeCalls == 3); // third GetEventType (quirk)
        at<int32>(wanted, 0x2C) = 0;
        at<uint8>(effect, 0x34) = 4; // subtype must be 5 here
        CHECK(!ev.AffectsPed(pedPtr));
        at<uint8>(effect, 0x34) = 5;
        S.pedMICan = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.pedMIModel == 7);
        CHECK(S.pedMIName == effect + 0x38);
        S.pedMICan = 1;
        at<uint8>(effect, 0x35) = 0; // pass player gate, fail roll
        CHECK(!ev.AffectsPed(pedPtr));
        at<int32>(ped, 0x720) = 0;
        at<uint8>(effect, 0x34) = 0;
        std::free(wanted);
    }
    // Active task 233 blocks unless forced.
    {
        char* task = fakeObj(0x100);
        void** vtable = reinterpret_cast<void**>(fakeObj(0x100));
        vtable[5] = reinterpret_cast<void*>(&fakeGetTaskType);
        at<void*>(task, 0) = vtable;
        S.activeTask = task;
        S.taskType = 233;
        CEventAttractor ev(effectPtr, entityPtr, 0);
        at<uint8>(effect, 0x35) = 100;
        at<uint8>(effect, 0x36) = 0; // would return true
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.taskManagerThis == intelligence + 0x08);
        CEventAttractor forced(effectPtr, entityPtr, 1);
        CHECK(forced.AffectsPed(pedPtr)); // force skips task+rolls
        S.taskType = 100;
        CHECK(ev.AffectsPed(pedPtr)); // second roll >= 0: true
        S.activeTask = nullptr;
        std::free(task);
        std::free(vtable);
    }
    // Rain gate for subtype 4, then percentage rolls.
    {
        CEventAttractor ev(effectPtr, entityPtr, 0);
        at<uint8>(effect, 0x34) = 4;
        stub_rain = 0.1f; // < 0.2: blocked
        at<uint8>(effect, 0x35) = 100;
        at<uint8>(effect, 0x36) = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        stub_rain = 0.2f; // boundary: not < 0.2, proceeds
        CHECK(ev.AffectsPed(pedPtr));
        at<uint8>(effect, 0x34) = 0;
        at<uint8>(effect, 0x35) = 0; // roll 0..99 >= 0: false
        CHECK(!ev.AffectsPed(pedPtr));
    }
    // Look-at path: both rolls pass, returns false (quirk).
    {
        CEventAttractor ev(effectPtr, entityPtr, 0);
        at<uint8>(effect, 0x35) = 100;
        at<uint8>(effect, 0x36) = 100;
        S.isLooking = 1;
        S.lookAtCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.lookAtCalls == 0); // already looking
        S.isLooking = 0;
        char* matrix = fakeObj(0x100);
        at<void*>(entity, 0x18) = matrix;
        CHECK(!ev.AffectsPed(pedPtr)); // queued, still false
        CHECK(S.lookAtCalls == 1);
        CHECK(std::strcmp(S.lookAtName, "CEventAttractor") == 0);
        CHECK(S.lookAtPed == ped && S.lookAtEntity == nullptr);
        CHECK(S.lookAtDuration >= 2000 && S.lookAtDuration < 4000);
        CHECK(S.lookAtArg5 == -1 && S.lookAtArg9 == 500 &&
              S.lookAtArg10 == 3);
        CHECK(S.lookAtFlag7 == 0 && S.lookAtFlag11 == 0);
        CHECK(S.lookAtBlend == 0.25f);
        CHECK(S.lookAtVec[0] == 1.0f && S.lookAtVec[1] == 2.0f &&
              S.lookAtVec[2] == 3.0f);
        CHECK(S.mulMatrix == matrix && S.mulVec == effect);
        CHECK(S.allocateMatrixCalls == 0);
        // Null matrix: allocate + update from simple transform.
        at<void*>(entity, 0x18) = nullptr;
        S.allocatedMatrix = matrix;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.allocateMatrixCalls == 1);
        CHECK(S.updateMatrixCalls == 1);
        CHECK(S.updateMatrixThis == entity + 0x08);
        CHECK(S.updateMatrixArg == matrix);
        CHECK(S.lookAtCalls == 2);
        std::free(matrix);
    }

    // ---- CloneEditable resets editable fields (quirk) ----
    {
        CEventAttractor ev(effectPtr, entityPtr, 1);
        ev.m_iTaskType = 7;
        ev.m_iFacialTaskType = 8;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iAccumulatedTime = 99;
        const int refsBefore = S.registerRef;
        CEvent* clone = ev.CloneEditable();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.registerRef == refsBefore + 1);
        CEventAttractor* c = static_cast<CEventAttractor*>(clone);
        CHECK(c->m_pEffect == effectPtr &&
              c->m_pEntity == entityPtr && c->m_forceUse == 1);
        CHECK(c->m_iTaskType == 200 && c->m_iFacialTaskType == -1);
        CHECK(c->m_bWitnessedFirstHand &&
              c->m_iAccumulatedTime == 0);
        const int cleanBefore = S.cleanUpRef;
        delete clone; // D0 -> CEvent::operator delete
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.eventDeleteCalls == 1);
    }

    std::free(entity);
    std::free(effect);
    std::free(modelInfo);
    std::free(ped);
    std::free(intelligence);
    if (failures == 0)
        std::printf("test_event_attractor: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
