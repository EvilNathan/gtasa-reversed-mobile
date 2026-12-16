// Host tests for CCollisionEventScanner (reversed, NOT
// verified on device). Stubs for already-reversed symbols are
// weak (front, out-of-line) so real definitions win when
// linked. No libc/libm/std::/new/delete/vtable/typeinfo stubs:
// the derived-event vtables are only referenced weakly by the
// implementation and their values are never asserted here
// (events are identified by a tag byte the ctor stubs plant).
#undef NDEBUG
#include "../source/game/Peds/CollisionEventScanner.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Core/Vector.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// ---- controllable stub state ----
static std::vector<std::string> calls;
static std::vector<void*> players;
static void* stubTask = nullptr;
static bool stubIsGoTo = false;
static bool stubBalaclava = false;
static bool stubAffects = true;
static int32 stubHitSide = 3;
static int32 stubLocalDir = 2;
static uint32 stubAcquaintances = 0;
static uint32 stubPedFlag = 0;
static char stubColModel[0x38];
static char stubGlobalGroup[0x98];
static struct EventRec {
    std::string kind;
    uint16 piece;
    float impulse;
    const void* entity;
    float nx, ny, nz, px, py, pz;
    int32 move, otherMove;
    uint32 time;
    int32 weapon, pieceType;
    uint8 hitDir;
    bool a, b;
} lastEvent{};
static std::vector<std::string> addedTags;
static std::vector<void*> addedGroups;
static void* lastSayPed = nullptr;
static uint16 lastSaySound = 0;
static struct KillRec {
    void* ped;
    void* vehicle;
    float impulse;
    bool b;
    int count;
} lastKill{};
static struct DamageRec {
    void* ped;
    void* entity;
    int32 weapon, damage, piece, dir;
    int count;
} lastDamage{};
static int computeCalls = 0;
static int registerCalls = 0;
static int cleanUpCalls = 0;
static int colModelCalls = 0;

static bool IsPlayerPtr(const void* p) {
    for (void* q : players)
        if (q == p)
            return true;
    return false;
}

// ---- weak global: defined by a reversed TU ----
extern "C" __attribute__((weak)) uint32 stubTimeMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;

// ---- weak stubs: already-reversed symbols ----
#define WEAK_STUB(name, sym)                                            \
    extern "C" __attribute__((weak)) void name(void*) asm(sym);         \
    extern "C" __attribute__((weak)) void name(void* self)

WEAK_STUB(stub_BuildingDtor, "_ZN23CEventBuildingCollisionD1Ev") {
    calls.push_back("buildingDtor");
    (void)self;
}
WEAK_STUB(stub_ObjectDtor, "_ZN21CEventObjectCollisionD1Ev") {
    calls.push_back("objectDtor");
    (void)self;
}
WEAK_STUB(stub_VehicleDtor, "_ZN22CEventVehicleCollisionD1Ev") {
    calls.push_back("vehicleDtor");
    (void)self;
}
WEAK_STUB(stub_PedCollDtorD1, "_ZN25CEventPedCollisionWithPedD1Ev") {
    calls.push_back("pedCollDtorD1");
    (void)self;
}
WEAK_STUB(stub_PedCollDtorD2, "_ZN25CEventPedCollisionWithPedD2Ev") {
    calls.push_back("pedCollDtorD2");
    (void)self;
}
WEAK_STUB(stub_AcqPedDtor, "_ZN21CEventAcquaintancePedD2Ev") {
    calls.push_back("acqPedDtor");
    (void)self;
}
WEAK_STUB(stub_EditableDtor, "_ZN22CEventEditableResponseD2Ev") {
    calls.push_back("editableDtor");
    (void)self;
}
WEAK_STUB(stub_DamageDtor, "_ZN12CEventDamageD1Ev") {
    calls.push_back("damageDtor");
    (void)self;
}
WEAK_STUB(stub_CalcDtor,
          "_ZN28CPedDamageResponseCalculatorD1Ev") {
    calls.push_back("calcDtor");
    (void)self;
}
#undef WEAK_STUB

static void RecordEvent(const char* kind, void* self, uint16 piece,
                        float impulse, const void* entity,
                        const CVector& normal, const CVector& pos,
                        int32 move, int32 otherMove) {
    lastEvent = {};
    lastEvent.kind = kind;
    lastEvent.piece = piece;
    lastEvent.impulse = impulse;
    lastEvent.entity = entity;
    lastEvent.nx = normal.x;
    lastEvent.ny = normal.y;
    lastEvent.nz = normal.z;
    lastEvent.px = pos.x;
    lastEvent.py = pos.y;
    lastEvent.pz = pos.z;
    lastEvent.move = move;
    lastEvent.otherMove = otherMove;
    std::memset(self, 0, 0x40);
    static_cast<char*>(self)[0x3F] = kind[0];
    calls.push_back(kind);
}

#define COLLISION_CTOR(name, sym, kind)                                 \
    extern "C" __attribute__((weak)) void name(                         \
        void*, uint16, float, const void*, const CVector&,              \
        const CVector&, int32) asm(sym);                                \
    extern "C" __attribute__((weak)) void name(                         \
        void* self, uint16 piece, float impulse,                        \
        const void* entity, const CVector& normal,                      \
        const CVector& pos, int32 move) {                               \
        RecordEvent(kind, self, piece, impulse, entity, normal, pos,    \
                    move, -1);                                          \
    }
COLLISION_CTOR(stub_BuildingCtor,
               "_ZN23CEventBuildingCollisionC1EtfPK9CBuilding"
               "RK7CVectorS5_i",
               "building")
COLLISION_CTOR(stub_ObjectCtor,
               "_ZN21CEventObjectCollisionC1EtfPK7CObject"
               "RK7CVectorS5_i",
               "object")
#undef COLLISION_CTOR

extern "C" __attribute__((weak)) void stub_VehicleCtor(
    void*, uint16, float, const void*, const CVector&,
    const CVector&, int32, uint16)
    asm("_ZN22CEventVehicleCollisionC1EtfPK8CVehicleRK7CVector"
        "S5_it");
extern "C" __attribute__((weak)) void stub_VehicleCtor(
    void* self, uint16 piece, float impulse, const void* entity,
    const CVector& normal, const CVector& pos, int32 move,
    uint16 arg) {
    RecordEvent("vehicle", self, piece, impulse, entity, normal,
                pos, move, arg);
}

#define PEDCOLL_CTOR(name, sym, kind)                                   \
    extern "C" __attribute__((weak)) void name(                         \
        void*, uint16, float, const void*, const CVector&,              \
        const CVector&, int32, int32) asm(sym);                         \
    extern "C" __attribute__((weak)) void name(                         \
        void* self, uint16 piece, float impulse,                        \
        const void* other, const CVector& normal,                       \
        const CVector& pos, int32 move, int32 otherMove) {              \
        RecordEvent(kind, self, piece, impulse, other, normal, pos,     \
                    move, otherMove);                                   \
    }
PEDCOLL_CTOR(stub_PedCollCtorC1,
             "_ZN25CEventPedCollisionWithPedC1EtfPK4CPed"
             "RK7CVectorS5_ii",
             "pedCollC1")
PEDCOLL_CTOR(stub_PedCollCtorC2,
             "_ZN25CEventPedCollisionWithPedC2EtfPK4CPed"
             "RK7CVectorS5_ii",
             "pedCollC2")
#undef PEDCOLL_CTOR

extern "C" __attribute__((weak)) void stub_AcqPedCtor(void*, void*)
    asm("_ZN21CEventAcquaintancePedC2EP4CPed");
extern "C" __attribute__((weak)) void stub_AcqPedCtor(void* self,
                                                      void* ped) {
    std::memset(self, 0, 0x20);
    static_cast<char*>(self)[0x1F] = 'h';
    lastEvent = {};
    lastEvent.kind = "hate";
    lastEvent.entity = ped;
    calls.push_back("hate");
}
extern "C" __attribute__((weak)) void stub_EditableCtor(void*)
    asm("_ZN22CEventEditableResponseC2Ev");
extern "C" __attribute__((weak)) void stub_EditableCtor(void* self) {
    std::memset(self, 0, 0x38);
    static_cast<char*>(self)[0x37] = 's';
    calls.push_back("editableCtor");
}
extern "C" __attribute__((weak)) void stub_DamageCtor(
    void*, void*, uint32, int32, int32, uint8, bool, bool)
    asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType"
        "14ePedPieceTypeshbb");
extern "C" __attribute__((weak)) void stub_DamageCtor(
    void* self, void* inflictor, uint32 time, int32 weapon,
    int32 pieceType, uint8 hitDir, bool a, bool b) {
    std::memset(self, 0, 0x50);
    static_cast<char*>(self)[0x4F] = 'd';
    lastEvent = {};
    lastEvent.kind = "damage";
    lastEvent.entity = inflictor;
    lastEvent.time = time;
    lastEvent.weapon = weapon;
    lastEvent.pieceType = pieceType;
    lastEvent.hitDir = hitDir;
    lastEvent.a = a;
    lastEvent.b = b;
    calls.push_back("damage");
}
extern "C" __attribute__((weak)) bool stub_DamageAffects(
    const void*, void*)
    asm("_ZNK12CEventDamage10AffectsPedEP4CPed");
extern "C" __attribute__((weak)) bool stub_DamageAffects(
    const void*, void*) {
    calls.push_back("affects");
    return stubAffects;
}
extern "C" __attribute__((weak)) void stub_CalcCtor(
    void*, const void*, float, int32, int32, bool)
    asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf"
        "11eWeaponType14ePedPieceTypesb");
extern "C" __attribute__((weak)) void stub_CalcCtor(
    void* self, const void* inflictor, float impulse, int32 weapon,
    int32 pieceType, bool b) {
    std::memset(self, 0, 0x18);
    lastEvent = {};
    lastEvent.kind = "calc";
    lastEvent.entity = inflictor;
    lastEvent.impulse = impulse;
    lastEvent.weapon = weapon;
    lastEvent.pieceType = pieceType;
    lastEvent.a = b;
    calls.push_back("calc");
}
extern "C" __attribute__((weak)) void stub_CalcCompute(void*, void*,
                                                        void*, bool)
    asm("_ZN28CPedDamageResponseCalculator21ComputeDamageResponse"
        "EP4CPedR18CPedDamageResponseb");
extern "C" __attribute__((weak)) void stub_CalcCompute(void*, void*,
                                                        void*,
                                                        bool b) {
    computeCalls++;
    CHECK(b);
    calls.push_back("compute");
}
extern "C" __attribute__((weak)) bool stub_EventGroupAdd(void*,
                                                          void*, bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
extern "C" __attribute__((weak)) bool stub_EventGroupAdd(
    void* group, void* event, bool priority) {
    CHECK(!priority);
    addedGroups.push_back(group);
    // Tag byte planted by the ctor stubs (offset varies by
    // event size; scan the tail bytes).
    char tag = '?';
    for (int i = 0x1F; i < 0x50; i++) {
        char c = static_cast<char*>(event)[i];
        if (c >= 'a' && c <= 'z')
            tag = c;
    }
    addedTags.push_back(std::string(1, tag));
    calls.push_back("add");
    return true;
}
extern "C" __attribute__((weak)) void* stub_GlobalGroup()
    asm("_Z19GetEventGlobalGroupv");
extern "C" __attribute__((weak)) void* stub_GlobalGroup() {
    calls.push_back("globalGroup");
    return stubGlobalGroup;
}
extern "C" __attribute__((weak)) void* stub_GetSimplest(const void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
extern "C" __attribute__((weak)) void* stub_GetSimplest(
    const void*) {
    return stubTask;
}
extern "C" __attribute__((weak)) bool stub_IsGoTo(const void*)
    asm("_ZN5CTask10IsGoToTaskEPKS_");
extern "C" __attribute__((weak)) bool stub_IsGoTo(const void*) {
    return stubIsGoTo;
}
extern "C" __attribute__((weak)) bool stub_IsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) bool stub_IsPlayer(const void* p) {
    return IsPlayerPtr(p);
}
extern "C" __attribute__((weak)) void stub_Kill(void*, void*, float,
                                                bool)
    asm("_ZN4CPed14KillPedWithCarEP8CVehiclefb");
extern "C" __attribute__((weak)) void stub_Kill(void* ped,
                                                void* vehicle,
                                                float impulse,
                                                bool b) {
    lastKill = {ped, vehicle, impulse, b, lastKill.count + 1};
    calls.push_back("kill");
}
extern "C" __attribute__((weak)) void stub_Say(void*, uint16, uint32,
                                               float, uint8, uint8,
                                               uint8)
    asm("_ZN4CPed3SayEtjfhhh");
extern "C" __attribute__((weak)) void stub_Say(void* ped, uint16 sound,
                                               uint32, float volume,
                                               uint8, uint8, uint8) {
    lastSayPed = ped;
    lastSaySound = sound;
    CHECK(volume == 1.0f);
    calls.push_back("say");
}
extern "C" __attribute__((weak)) int32 stub_GetLocalDir(void*,
                                                        const void*)
    asm("_ZN4CPed17GetLocalDirectionERK9CVector2D");
extern "C" __attribute__((weak)) int32 stub_GetLocalDir(
    void*, const void* dir) {
    const float* d = static_cast<const float*>(dir);
    CHECK(d[0] == -1.0f && d[1] == 0.0f);
    calls.push_back("localDir");
    return stubLocalDir;
}
extern "C" __attribute__((weak)) bool stub_GenerateDamage(
    void*, void*, int32, int32, int32, int32)
    asm("_ZN7CWeapon19GenerateDamageEventEP4CPedP7CEntity"
        "11eWeaponTypei14ePedPieceTypesi");
extern "C" __attribute__((weak)) bool stub_GenerateDamage(
    void* ped, void* entity, int32 weapon, int32 damage,
    int32 piece, int32 dir) {
    lastDamage = {ped, entity, weapon, damage, piece, dir,
                  lastDamage.count + 1};
    calls.push_back("generateDamage");
    return true;
}
extern "C" __attribute__((weak)) int32 stub_HitSide(const void*,
                                                    const void*)
    asm("_ZN20CPedGeometryAnalyser17ComputePedHitSideERK4CPed"
        "RK9CPhysical");
extern "C" __attribute__((weak)) int32 stub_HitSide(const void*,
                                                    const void*) {
    calls.push_back("hitSide");
    return stubHitSide;
}
extern "C" __attribute__((weak)) uint32 stub_GetAcq(const void*,
                                                    int32)
    asm("_ZNK13CAcquaintance16GetAcquaintancesEi");
extern "C" __attribute__((weak)) uint32 stub_GetAcq(const void*,
                                                    int32 type) {
    CHECK(type == 4);
    return stubAcquaintances;
}
extern "C" __attribute__((weak)) uint32 stub_GetPedFlag(int32)
    asm("_ZN8CPedType10GetPedFlagEi");
extern "C" __attribute__((weak)) uint32 stub_GetPedFlag(int32) {
    return stubPedFlag;
}
extern "C" __attribute__((weak)) void* stub_GetColModel(void*)
    asm("_ZN7CEntity11GetColModelEv");
extern "C" __attribute__((weak)) void* stub_GetColModel(void*) {
    colModelCalls++;
    return stubColModel;
}
extern "C" __attribute__((weak)) void stub_RegisterRef(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void stub_RegisterRef(void*,
                                                       void**) {
    registerCalls++;
    calls.push_back("registerRef");
}
extern "C" __attribute__((weak)) void stub_CleanUpRef(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void stub_CleanUpRef(void*,
                                                      void**) {
    cleanUpCalls++;
    calls.push_back("cleanUpRef");
}
extern "C" __attribute__((weak)) CVector stub_MatrixMul(
    const void*, const CVector&)
    asm("_ZmlRK7CMatrixRK7CVector");
extern "C" __attribute__((weak)) CVector stub_MatrixMul(
    const void* matrix, const CVector& v) {
    const float* m = static_cast<const float*>(matrix);
    // Identity rotation in tests: centre + translation.
    return CVector(v.x + m[12], v.y + m[13], v.z + m[14]);
}
extern "C" __attribute__((weak)) float stub_LimitAngle(float)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
extern "C" __attribute__((weak)) float stub_LimitAngle(float a) {
    return a;
}
extern "C" __attribute__((weak)) void stub_Normalise(CVector*)
    asm("_ZN7CVector9NormaliseEv");
extern "C" __attribute__((weak)) void stub_Normalise(CVector* v) {
    float mag = std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (mag > 0) {
        v->x /= mag;
        v->y /= mag;
        v->z /= mag;
    }
}
extern "C" __attribute__((weak)) bool stub_Balaclava(void*)
    asm("_ZN15CPedClothesDesc21GetIsWearingBalaclavaEv");
extern "C" __attribute__((weak)) bool stub_Balaclava(void*) {
    calls.push_back("balaclavaCheck");
    return stubBalaclava;
}

// ---- fake objects ----
struct Fake {
    std::vector<char> buf;
    explicit Fake(std::size_t n = 0x900) : buf(n, 0) {}
    void* p() { return buf.data(); }
    template <typename T>
    T& at(std::size_t off) {
        return *reinterpret_cast<T*>(buf.data() + off);
    }
};

static void Reset() {
    calls.clear();
    addedTags.clear();
    addedGroups.clear();
    players.clear();
    stubTask = nullptr;
    stubIsGoTo = false;
    stubBalaclava = false;
    stubAffects = true;
    stubAcquaintances = 0;
    stubPedFlag = 0;
    lastKill = {};
    lastDamage = {};
    computeCalls = 0;
    registerCalls = 0;
    cleanUpCalls = 0;
    colModelCalls = 0;
    lastSayPed = nullptr;
    std::memset(stubColModel, 0, sizeof(stubColModel));
}

static bool HasCall(const char* name) {
    for (auto& c : calls)
        if (c == name)
            return true;
    return false;
}

// Ped + intelligence + damage entity of the given type.
struct Fixture {
    Fake ped, intel, entity, group, playerData, clothes, matrix;
    CCollisionEventScanner scanner;
    Fixture(uint32 type, float impulse) {
        ped.at<void*>(0x538) = intel.p();
        ped.at<float>(0x124) = impulse;
        ped.at<void*>(0x128) = entity.p();
        ped.at<CVector>(0x130) = CVector(1, 0, 0);
        ped.at<CVector>(0x13C) = CVector(4, 5, 6);
        ped.at<uint16>(0x148) = 7;
        ped.at<float>(0xB0) = 70.0f;
        entity.at<uint8>(0x5A) = static_cast<uint8>(type);
    }
    void scan() {
        scanner.ScanForCollisionEvents(
            *reinterpret_cast<CPed*>(ped.p()),
            reinterpret_cast<CEventGroup*>(group.p()));
    }
    void makePlayer() {
        players.push_back(ped.p());
        ped.at<void*>(0x540) = playerData.p();
        playerData.at<void*>(0x8) = clothes.p();
    }
};

int main() {
    // Layout / inline members.
    CHECK(sizeof(CCollisionEventScanner) == 1);
    {
        CCollisionEventScanner s;
        CHECK(!s.m_bAlreadyHitByCar);
        s.SetHitByCar();
        CHECK(s.m_bAlreadyHitByCar);
    }

    // Early exits still clear m_bAlreadyHitByCar.
    Reset();
    {
        Fixture f(1, 2.0f);
        f.ped.at<void*>(0x128) = nullptr;
        f.scanner.m_bAlreadyHitByCar = true;
        f.scan();
        CHECK(!f.scanner.m_bAlreadyHitByCar);
        CHECK(calls.empty());
    }
    Reset();
    {
        Fixture f(1, 0.0f);
        f.scanner.m_bAlreadyHitByCar = true;
        f.scan();
        CHECK(!f.scanner.m_bAlreadyHitByCar);
        CHECK(calls.empty());
    }

    // Building event, move state from go-to task.
    Reset();
    {
        Fixture f(1, 2.5f);
        Fake task(0x20);
        task.at<int32>(0x10) = 5;
        stubTask = task.p();
        stubIsGoTo = true;
        f.scan();
        CHECK(lastEvent.kind == "building");
        CHECK(lastEvent.piece == 7 && lastEvent.impulse == 2.5f);
        CHECK(lastEvent.entity == f.entity.p());
        CHECK(lastEvent.nx == 1 && lastEvent.px == 4);
        CHECK(lastEvent.move == 5);
        CHECK(addedGroups.size() == 1 &&
              addedGroups[0] == f.group.p());
        CHECK(HasCall("buildingDtor"));
    }

    // Object: low impulse -> event with raw impulse.
    Reset();
    {
        Fixture f(4, 0.5f);
        f.ped.at<uint8>(0x584) = 1; // standing
        f.scan();
        CHECK(lastEvent.kind == "object");
        CHECK(lastEvent.impulse == 0.5f);
        CHECK(lastDamage.count == 0);
    }
    // Object: high impulse, standing, non-player (threshold 1)
    // -> damage 2.5 * 10 = 25, NOCollisionVehicle set.
    Reset();
    {
        Fixture f(4, 2.5f);
        f.ped.at<uint8>(0x584) = 1;
        f.scan();
        CHECK(lastDamage.count == 1);
        CHECK(lastDamage.weapon == 54 && lastDamage.damage == 25);
        CHECK(lastDamage.piece == 3 && lastDamage.dir == 2);
        CHECK(f.ped.at<void*>(0x180) == f.entity.p());
    }
    // Object: player threshold 2; head-on velocity reduces the
    // adjusted impulse below it -> event instead of damage.
    Reset();
    {
        Fixture f(4, 2.5f);
        f.makePlayer();
        f.ped.at<uint8>(0x584) = 1;
        f.ped.at<float>(0x6BC) = -0.01f; // dot = -0.01
        f.scan(); // adjusted = 2.5 - 0.7 = 1.8 <= 2
        CHECK(lastDamage.count == 0);
        CHECK(lastEvent.kind == "object");
        CHECK(lastEvent.impulse == 2.5f); // raw
    }
    // Object flags 0x40004 suppress damage.
    Reset();
    {
        Fixture f(4, 9.0f);
        f.ped.at<uint8>(0x584) = 1;
        f.entity.at<uint64>(0x28) = 0x4;
        f.scan();
        CHECK(lastDamage.count == 0);
        CHECK(lastEvent.kind == "object");
    }

    // Ped vs ped, both non-player: C1 event + reciprocal C1
    // with negated normal, move states not swapped.
    Reset();
    {
        Fixture f(3, 1.5f);
        Fake otherIntel;
        f.entity.at<void*>(0x538) = otherIntel.p();
        f.scan();
        CHECK(addedTags.size() == 2);
        CHECK(lastEvent.kind == "pedCollC1");
        CHECK(lastEvent.entity == f.ped.p());
        CHECK(lastEvent.nx == -1.0f);
        CHECK(addedGroups[1] ==
              static_cast<char*>(otherIntel.p()) + 0xC8);
    }
    // Reciprocal skipped when the other ped has a damage entity.
    Reset();
    {
        Fixture f(3, 1.5f);
        Fake otherIntel, dummy;
        f.entity.at<void*>(0x538) = otherIntel.p();
        f.entity.at<void*>(0x128) = dummy.p();
        f.scan();
        CHECK(addedTags.size() == 1);
    }
    // Player hits ped: C2 event, other says sound 28.
    Reset();
    {
        Fixture f(3, 1.5f);
        Fake otherIntel;
        f.entity.at<void*>(0x538) = otherIntel.p();
        f.makePlayer();
        f.scan();
        CHECK(HasCall("pedCollC2"));
        CHECK(lastSayPed == f.entity.p() && lastSaySound == 28);
        CHECK(HasCall("pedCollDtorD2"));
    }
    // Ped hits player: C2, mental timer update, ped says,
    // acquaintance-hate event when flags match.
    Reset();
    {
        Fixture f(3, 1.5f);
        Fake otherIntel;
        f.entity.at<void*>(0x538) = otherIntel.p();
        players.push_back(f.entity.p());
        stubTimeMs = 10000;
        char* mental = static_cast<char*>(f.intel.p()) + 0x2B0;
        mental[0xC] = 1; // active
        mental[0xD] = 1; // restart flag
        stubAcquaintances = 0x10;
        stubPedFlag = 0x10;
        f.scan();
        CHECK(lastSayPed == f.ped.p());
        CHECK(HasCall("hate"));
        CHECK(mental[0xD] == 0);
        CHECK(*reinterpret_cast<uint32*>(mental + 0x4) == 10000);
        CHECK(*reinterpret_cast<uint32*>(mental + 0x8) == 3000);
        CHECK(mental[0x0] == 1);
    }

    // Vehicle: already hit -> nothing (bool cleared).
    Reset();
    {
        Fixture f(2, 5.0f);
        f.entity.at<CVector>(0x68) = CVector(3, 0, 0);
        f.scanner.m_bAlreadyHitByCar = true;
        f.scan();
        CHECK(calls.empty());
        CHECK(!f.scanner.m_bAlreadyHitByCar);
    }
    // Vehicle slow, non-player: vehicle collision event.
    Reset();
    {
        Fixture f(2, 5.0f);
        f.entity.at<CVector>(0x68) = CVector(0.01f, 0, 0);
        f.scan();
        CHECK(lastEvent.kind == "vehicle");
        CHECK(lastEvent.otherMove == 0);
        CHECK(lastKill.count == 0);
    }
    // Vehicle slow, player: no event.
    Reset();
    {
        Fixture f(2, 5.0f);
        f.makePlayer();
        f.entity.at<CVector>(0x68) = CVector(0.01f, 0, 0);
        f.scan();
        CHECK(addedTags.empty());
        CHECK(lastKill.count == 0);
    }
    // Vehicle slow but attached to a vehicle: damage path.
    Reset();
    {
        Fixture f(2, 5.0f);
        Fake attach;
        attach.at<uint8>(0x5A) = 2;
        f.ped.at<void*>(0x150) = attach.p();
        f.entity.at<CVector>(0x68) = CVector(0.01f, 0, 0);
        stubTimeMs = 4242;
        f.scan();
        CHECK(HasCall("hitSide"));
        CHECK(HasCall("calc"));
        CHECK(HasCall("damage"));
        CHECK(computeCalls == 1);
        CHECK(lastKill.count == 0);
    }
    // Vehicle fast, non-player, not attached: kill, raw impulse.
    Reset();
    {
        Fixture f(2, 30.0f);
        f.entity.at<CVector>(0x68) = CVector(3, 0, 0);
        f.scan();
        CHECK(lastKill.count == 1);
        CHECK(lastKill.impulse == 30.0f);
        CHECK(lastKill.vehicle == f.entity.p());
    }
    // Trailer (type 6) fast path kills at 15 before the rest;
    // then the fast non-player path kills again (quirk: no
    // early return).
    Reset();
    {
        Fixture f(2, 30.0f);
        f.entity.at<int32>(0x738) = 6;
        f.entity.at<uint8>(0x64) = 0x4;
        f.ped.at<uint8>(0x28) = 0x10;
        f.ped.at<uint8>(0x584) = 1;
        f.entity.at<CVector>(0x68) = CVector(3, 0, 0);
        f.scan();
        CHECK(lastKill.count == 2);
        CHECK(lastKill.impulse == 30.0f);
    }
    // Vehicle fast, player, heading into ped: kill capped 20.
    Reset();
    {
        Fixture f(2, 30.0f);
        f.makePlayer();
        // Vehicle at origin heading 0 (matrix identity, xy=0,
        // yy=1), ped at (0,-5): centre (0,0) -> diff (0,5),
        // atan2(0,5)=0, angleDiff=0 < boundAngle.
        f.entity.at<void*>(0x18) = f.matrix.p();
        f.matrix.at<float>(0x00) = 1; // xx
        f.matrix.at<float>(0x14) = 1; // yy
        f.ped.at<CVector>(0x8) = CVector(0, -5, 0);
        float* col = reinterpret_cast<float*>(stubColModel);
        col[0] = -1; col[1] = -2; col[2] = 0; // min
        col[3] = 1;  col[4] = 2;  col[5] = 1; // max
        f.entity.at<CVector>(0x68) = CVector(3, 0, 0);
        f.scan();
        CHECK(colModelCalls == 2); // quirk: called twice
        CHECK(lastKill.count == 1);
        CHECK(lastKill.impulse == 20.0f); // min(30, 20)
    }
    // Vehicle fast, player, moving away (dot <= 0.1): no kill.
    Reset();
    {
        Fixture f(2, 30.0f);
        f.makePlayer();
        f.entity.at<void*>(0x18) = f.matrix.p();
        f.matrix.at<float>(0x00) = 1;
        f.matrix.at<float>(0x14) = 1;
        f.ped.at<CVector>(0x8) = CVector(0, -5, 0);
        float* col = reinterpret_cast<float*>(stubColModel);
        col[0] = -1; col[1] = -2; col[3] = 1; col[4] = 2;
        f.entity.at<CVector>(0x68) = CVector(-3, 0, 0);
        f.scan();
        CHECK(lastKill.count == 0);
    }

    // Balaclava bump sound: building, player, impulse > 3 ->
    // volume 40 sound event to the global group; throttled on
    // an immediate second scan (static timer).
    Reset();
    {
        Fixture f(1, 4.0f);
        f.makePlayer();
        stubBalaclava = true;
        stubTimeMs = 100000;
        f.scan();
        CHECK(HasCall("editableCtor"));
        CHECK(registerCalls == 1 && cleanUpCalls == 1);
        CHECK(addedGroups.back() ==
              static_cast<void*>(stubGlobalGroup));
        const int adds = static_cast<int>(addedTags.size());
        f.scan(); // within 1000 ms: no second sound
        CHECK(static_cast<int>(addedTags.size()) == adds + 1);
        stubTimeMs = 102000;
        f.scan(); // throttle expired: sound again
        CHECK(HasCall("editableCtor"));
        CHECK(registerCalls == 2);
    }
    // Balaclava door sound: object with door flag + turn speed.
    Reset();
    {
        Fixture f(4, 0.5f);
        f.makePlayer();
        stubBalaclava = true;
        stubTimeMs = 200000;
        f.entity.at<uint8>(0x64) = 0x20;
        f.entity.at<float>(0x7C) = 0.5f;
        f.scan();
        CHECK(HasCall("editableCtor"));
        CHECK(registerCalls == 1);
    }
    // No balaclava: no sound.
    Reset();
    {
        Fixture f(1, 4.0f);
        f.makePlayer();
        stubBalaclava = false;
        stubTimeMs = 300000;
        f.scan();
        CHECK(!HasCall("editableCtor"));
    }
    // Unknown entity type: only the balaclava check runs.
    Reset();
    {
        Fixture f(5, 4.0f);
        f.scan();
        CHECK(addedTags.empty());
        CHECK(lastKill.count == 0);
    }

    if (failures == 0)
        std::printf("all collision event scanner tests passed\n");
    return failures ? 1 : 0;
}
