
// Differential A/B: Events subsystem (CEvent* family, event group /
// handler / history, inform queues, damage calculator).
//
// Isolation design (no game state is initialised in the test process):
//  * Event objects are crafted byte buffers (sentinel pre-filled,
//    identical on both sides). Pointer members point at shared dummy
//    entity/ped/vehicle buffers, so pointer fields compare equal
//    bitwise; only the vtable word (+0x00) is normalised before
//    expectMem, since orig/rev vtables live in different libraries.
//  * Dummy entities carry entity-type bits 1 (building) at +0x5A, so
//    CEntity::RegisterReference early-returns for them (type 1 with
//    flags +0x2A & 0x440 clear and +0x4A clear, TERAMATI orig
//    0x4F3B58). A type-3 variant is used where a method branches on
//    "is ped"; RegisterReference on it would scavenge reference
//    nodes from the (null) ped/vehicle/object pools, so a fake
//    CReferences::pEmptyList node list is installed in both
//    libraries for every case (RefGuard) and restored afterwards.
//    Dummy ped intelligence (+0x538) points at a zeroed intelligence
//    buffer whose task manager holds one fake task (type 200), so
//    orig TaskManager queries return it instead of dereferencing a
//    null simplest task (CEventPotentialWalkIntoVehicle::AffectsPed
//    has no null check there in the original).
//  * A fake CEvent (18-slot vtable mirroring CEvent) and fake CTask
//    drive CEventGroup / history / handler / inform queues; control
//    fields live at +0x80 in the fake event buffer, delete/clone
//    activity is counted and compared.
//  * Clone / D0 / operator new/delete run against a fake event pool
//    installed in both libraries' CPools::ms_pEventPool (stride
//    0x58); pool flags/freeIndex are compared after each operation
//    and the real globals are restored afterwards.
//  * CTimer::m_snTimeInMilliseconds is seeded on BOTH sides
//    (rev reads its rev_ global; r5) where timing matters; rand() is
//    re-seeded before each side where a path consumes it.
//  * ms_modelInfoPtrs[1234] (both arrays) is pointed at a
//    dummy model info for the attractor / walk-into-object /
//    building-as-object paths and restored afterwards. The dummy
//    carries a fake vtable (GetRwModelType slot returns 0) because
//    CBaseModelInfo::Get2dEffect calls it virtually; a zeroed
//    vtable word crashed IsEffectActive with a nonzero effect
//    count.
//  * CEventGroup / CEventGlobalGroup do NOT inherit CEvent's pool
//    operator delete: their D0 tail-calls the global operator
//    delete (TERAMATI orig 0x4409A0 / 0x44113C -> PLT _ZdlPv), so
//    D0 is tested on malloc'd objects, never on pool/stack slots
//    (free(stack) aborted with signal 6).
//  * The inform queues' Init/Flush/Add/Process and
//    CEventHandler::RegisterKill are STATIC (entry arrays are
//    class statics); they are called without a `this` argument.
//    Passing a dummy object shifted Add's arguments so the event
//    pointer became the dummy entity (zero vtable).
//  * Crafted-event variants never poke a scalar over a pointer
//    slot: pointer members live at +0x10/+0x18/+0x20/+0x38/+0x48
//    across the family, so scalar pokes are confined to the
//    +0x28/+0x30/+0x40 qwords (plus per-class pokes where the
//    offset is known scalar, e.g. Damage weapon +0x24, Sound
//    volume +0x20). The editable facial type at +0x10 is left 0:
//    poking -1 there made the +0x10 pointer 0x0000FFFF for every
//    non-editable event, and dtors/clones dereferenced it.
//
// Not A/B-tested here (68/929, recorded in the case list by omission):
//  * 58 CEventHandler::Compute*Response functions: they allocate
//    tasks from the task pool and drive ped/game state.
//  * CEventEditableResponse::ComputeResponseTaskOfType (decision
//    maker globals), CEventDamage::ComputeDeathAnim/ComputeDamageAnim
//    (real ped anim clump), CEventKnockOffBike::SetPedOutCar /
//    CalcForcesAndAnims / SetPedSafePosition (car-exit task +
//    ped/vehicle physics), CEventGunAimedAt::
//    AddGunAimedAtEventToVehicleOccupants (real occupant groups).
//  * CEvent D0 and CEventEditableResponse D0: deleting destructors
//    of (near-)abstract bases are pure-virtual traps in both
//    libraries; calling them crashes by design.
// Paths inside claimed functions that need live game state are also
// avoided (e.g. ReportCriminalEvent configurations that would call
// CWanted::RegisterCrime, TriggerLookAt with a source entity,
// ComputeResponseTaskType reaching the decision maker); the early /
// dummy-safe paths are compared instead. AffectsPed compares the
// return value and the (possibly mutated) event buffer; mutations of
// the dummy ped itself are not compared.
#include "../framework.h"
#include <cstdlib>

namespace {

using i8 = int8_t; using u8 = uint8_t; using i16 = int16_t;
using u16 = uint16_t; using i32 = int32_t; using u32 = uint32_t;
using i64 = int64_t; using u64 = uint64_t;
struct Vec { float x, y, z; };

template <typename T> T& at(void* b, int off) {
    return *reinterpret_cast<T*>(static_cast<char*>(b) + off);
}
template <typename T> const T& atc(const void* b, int off) {
    return *reinterpret_cast<const T*>(static_cast<const char*>(b) + off);
}
void zero(void* b, size_t n) { std::memset(b, 0, n); }
void sent(void* b, size_t n, u8 v = 0xA5) { std::memset(b, v, n); }

// Compare size bytes with the vtable word normalised away.
void expectObj(dt::Ctx& c, const void* a, const void* b, size_t n,
               const char* what) {
    alignas(16) unsigned char x[0x100], y[0x100];
    std::memcpy(x, a, n); std::memcpy(y, b, n);
    std::memset(x, 0, 8); std::memset(y, 0, 8);
    c.expectMem(x, y, n, what);
}
void expectPtrEq(dt::Ctx& c, const void* a, const void* b, const char* w) {
    c.expectEq<i64>(reinterpret_cast<intptr_t>(a),
                    reinterpret_cast<intptr_t>(b), w);
}

// ---------------- fake task ----------------
// vtable: 0 D1, 1 D0(free), 2 Clone, 3 GetSubTask, 4 IsSimpleTask,
// 5 GetTaskType, 6 unused, 7 MakeAbortable. Control: type +0x20,
// flags byte +0x18, heap flag +0x28.
int g_taskDeletes = 0, g_taskClones = 0, g_taskAborts = 0;
void* fakeTaskAlloc(int type, bool heap);
void taskD1(void*) {}
void taskD0(void* t) {
    ++g_taskDeletes;
    if (atc<u8>(t, 0x28)) std::free(t);
}
void* taskClone(void* t) {
    ++g_taskClones;
    void* n = fakeTaskAlloc(atc<i32>(t, 0x20), true);
    at<u8>(n, 0x18) = atc<u8>(t, 0x18);
    return n;
}
void* taskSub(void*) { return nullptr; }
bool taskSimple(void*) { return true; }
int taskType(void* t) { return atc<i32>(t, 0x20); }
bool taskAbort(void*, void*, int, void*) { ++g_taskAborts; return true; }
// 9 real CTask slots (8 = Serialize) plus padding, so a stray
// virtual call past MakeAbortable cannot read past the array.
void* g_taskVt[12] = {(void*)taskD1, (void*)taskD0, (void*)taskClone,
                     (void*)taskSub, (void*)taskSimple, (void*)taskType,
                     (void*)taskD1, (void*)taskAbort, (void*)taskD1,
                     (void*)taskD1, (void*)taskD1, (void*)taskD1};
void fakeTaskInit(void* t, int type, bool heap) {
    zero(t, 0x30);
    at<void*>(t, 0) = g_taskVt;
    at<i32>(t, 0x20) = type;
    at<u8>(t, 0x28) = heap ? 1 : 0;
}
void* fakeTaskAlloc(int type, bool heap) {
    void* t = std::malloc(0x30);
    fakeTaskInit(t, type, heap);
    return t;
}

// ---------------- fake event ----------------
// 0xC0 buffer; control block at +0x80 (Ctrl is 0x30 bytes,
// so it ends at +0xB0 -- the old 0x90 buffer overflowed it): type, priority, lifetime,
// source, flags (affects/affectsGroup/editable/criminal/valid/
// canInterrupt/informVeh/takesMode), localSound, id, heap, slot17mode.
struct Ctrl {
    i32 type, priority, lifetime;
    void* source;
    u8 affects, affectsGroup, editable, criminal, valid, canInterrupt,
       informVeh, heap;
    float localSound;
    i32 id;
    i32 slot17; // 0 = CloneEditable, 1 = CloneScriptTask
};
Ctrl& ctrl(void* e) { return at<Ctrl>(e, 0x80); }
const Ctrl& ctrlc(const void* e) { return atc<Ctrl>(e, 0x80); }
int g_evDeletes = 0, g_evClones = 0, g_evReports = 0, g_evLastDeleted = -1;
void* fakeEventAlloc(const Ctrl& k, bool heap);
void evD1(void*) {}
void evD0(void* e) {
    ++g_evDeletes;
    g_evLastDeleted = ctrlc(e).id;
    if (ctrlc(e).heap) std::free(e);
}
int evType(void* e) { return ctrlc(e).type; }
int evPrio(void* e) { return ctrlc(e).priority; }
int evLife(void* e) { return ctrlc(e).lifetime; }
void* evClone(void* e) {
    ++g_evClones;
    void* n = fakeEventAlloc(ctrlc(e), true);
    std::memcpy(static_cast<char*>(n) + 8, static_cast<char*>(e) + 8, 0x78);
    return n;
}
bool evAffects(void* e, void*) { return ctrlc(e).affects != 0; }
bool evAffectsGroup(void* e, void*) { return ctrlc(e).affectsGroup != 0; }
bool evCriminal(void* e) { return ctrlc(e).criminal != 0; }
void evReport(void*, void*) { ++g_evReports; }
bool evEditable(void* e) { return ctrlc(e).editable != 0; }
void* evSource(void* e) { return ctrlc(e).source; }
bool evTakes(void* e, void* other) {
    int op = reinterpret_cast<int (*)(void*)>(
        atc<void* const*>(other, 0)[3])(other);
    return ctrlc(e).priority >= op;
}
float evLocal(void* e) { return ctrlc(e).localSound; }
bool evInformVeh(void* e, void*) { return ctrlc(e).informVeh != 0; }
bool evValid(void* e, void*) { return ctrlc(e).valid != 0; }
bool evCanInterrupt(void* e) { return ctrlc(e).canInterrupt != 0; }
void* evSlot17(void* e) {
    if (ctrlc(e).slot17 == 1) { // CloneScriptTask: task at +0x18
        void* t = atc<void*>(e, 0x18);
        if (!t) return nullptr;
        return reinterpret_cast<void* (*)(void*)>(
            atc<void* const*>(t, 0)[2])(t);
    }
    return evClone(e); // CloneEditable
}
// 18 real slots (17 = CloneEditable/CloneScriptTask) plus padding.
void* g_evVt[24] = {(void*)evD1, (void*)evD0, (void*)evType, (void*)evPrio,
    (void*)evLife, (void*)evClone, (void*)evAffects, (void*)evAffectsGroup,
    (void*)evCriminal, (void*)evReport, (void*)evEditable, (void*)evSource,
    (void*)evTakes, (void*)evLocal, (void*)evInformVeh, (void*)evValid,
    (void*)evCanInterrupt, (void*)evSlot17, (void*)evD1, (void*)evD1,
    (void*)evD1, (void*)evD1, (void*)evD1, (void*)evD1};
void fakeEventInit(void* e, const Ctrl& k, bool heap) {
    zero(e, 0xC0);
    at<void*>(e, 0) = g_evVt;
    at<u8>(e, 0x0D) = 1;        // witnessed first hand
    at<i16>(e, 0x0E) = 200;     // editable task type
    // +0x10 facial type stays 0: -1 there is a 0xFFFF pointer for
    // non-editable events whose first member sits at +0x10.
    ctrl(e) = k;
    ctrl(e).heap = heap ? 1 : 0;
}
void* fakeEventAlloc(const Ctrl& k, bool heap) {
    void* e = std::malloc(0xC0);
    fakeEventInit(e, k, heap);
    return e;
}
Ctrl mkCtrl(int type, int prio) {
    Ctrl k{};
    k.type = type; k.priority = prio; k.lifetime = 1000;
    k.affects = 1; k.affectsGroup = 1; k.valid = 1; k.canInterrupt = 1;
    k.localSound = 42.0f;
    return k;
}
void deleteFake(void* e) { // through vtable D0, like the game does
    if (e) reinterpret_cast<void (*)(void*)>(atc<void* const*>(e, 0)[1])(e);
}

// ---------------- dummy entity / ped / vehicle ----------------
alignas(16) unsigned char g_matrix[0x40];
alignas(16) unsigned char g_intel[0x600];
alignas(16) unsigned char g_task200[0x30];
alignas(16) unsigned char g_stats[0x100];
alignas(16) unsigned char g_playerData[0x100];
alignas(16) unsigned char g_modelInfo[0x60];
alignas(16) unsigned char g_colModel[0x60];
alignas(16) float g_bounds[6] = {-2.f, -3.f, -1.f, 2.f, 3.f, 1.f};
// Fake CBaseModelInfo vtable: every slot returns 0/null. Slot 10
// (GetRwModelType) is called virtually by Get2dEffect; slot 5 is
// GetModelType. A zeroed vtable word crashed those paths.
int modelInfoRet0(void*) { return 0; }
void* g_modelInfoVt[16] = {
    (void*)modelInfoRet0, (void*)modelInfoRet0, (void*)modelInfoRet0,
    (void*)modelInfoRet0, (void*)modelInfoRet0, (void*)modelInfoRet0,
    (void*)modelInfoRet0, (void*)modelInfoRet0, (void*)modelInfoRet0,
    (void*)modelInfoRet0, (void*)modelInfoRet0, (void*)modelInfoRet0,
    (void*)modelInfoRet0, (void*)modelInfoRet0, (void*)modelInfoRet0,
    (void*)modelInfoRet0};

void initSharedDummies() {
    zero(g_matrix, sizeof g_matrix);
    at<float>(g_matrix, 0x10) = 0.f; at<float>(g_matrix, 0x14) = -1.f;
    at<float>(g_matrix, 0x18) = 0.f; // forward row (0,-1,0)
    at<float>(g_matrix, 0x30) = 10.f; at<float>(g_matrix, 0x34) = 20.f;
    at<float>(g_matrix, 0x38) = 1.f; // position
    zero(g_intel, sizeof g_intel);
    fakeTaskInit(g_task200, 200, false);
    at<void*>(g_intel, 0x08) = g_task200; // task manager primary slot
    zero(g_stats, sizeof g_stats);
    at<float>(g_stats, 0x2C) = 0.5f; // defend multiplier
    zero(g_playerData, sizeof g_playerData);
    zero(g_modelInfo, sizeof g_modelInfo);
    at<void*>(g_modelInfo, 0x00) = g_modelInfoVt;
    at<void*>(g_modelInfo, 0x30) = g_colModel;
    zero(g_colModel, sizeof g_colModel);
    std::memcpy(g_colModel, g_bounds, sizeof g_bounds); // box at +0x00
    at<float>(g_colModel, 0x24) = 1.5f;     // bounding radius
}
// Universal dummy: building type bits (RegisterReference-safe) with
// ped/vehicle fields filled in. typeBits 3 = ped for branch tests.
void makeDummy(void* b, int typeBits) {
    zero(b, 0x1000);
    at<float>(b, 0x08) = 10.f; at<float>(b, 0x0C) = 20.f;
    at<float>(b, 0x10) = 1.f;                  // inline position
    at<void*>(b, 0x18) = g_matrix;             // matrix
    at<i16>(b, 0x32) = 1234;                  // model index
    at<u8>(b, 0x5A) = (u8)(typeBits & 7);      // entity type bits
    at<void*>(b, 0x538) = g_intel;             // intelligence
    at<i32>(b, 0x54C) = 0;                     // ped state (alive)
    at<float>(b, 0x6AC) = 100.f;               // health
    at<float>(b, 0x6B4) = 50.f;                // armour
    at<i32>(b, 0x720) = 2;                     // ped type (civilian)
    at<void*>(b, 0x728) = g_stats;             // ped stats
    at<i32>(b, 0x734) = 0;                     // vehicle type
    at<u8>(b, 0x5EC) = 3;                      // max passengers
}
struct Dummies {
    alignas(16) unsigned char type1[0x1000];
    alignas(16) unsigned char type3[0x1000];
    alignas(16) unsigned char ped[0x1000];
    alignas(16) unsigned char intel[0x600];
    void init() {
        initSharedDummies();
        makeDummy(type1, 1);
        makeDummy(type3, 3);
        makeDummy(ped, 3);
        zero(intel, sizeof intel);
        at<void*>(intel, 0x08) = g_task200;
        at<void*>(ped, 0x538) = intel;
        at<void*>(intel, 0x00) = ped; // intelligence back-pointer
    }
};

// Crafted event buffer variants:
//  0: zeroed (null pointers), base fields set
//  1: pointer slots 0x10/0x18/0x20/0x38/0x48 = dummy type1
//  2: same pointers (type1) + scalar pokes in the qwords that
//     hold no pointer in any family member (0x28/0x30/0x40)
//  3: same pointers type3 (ped) + the same scalar pokes
// Scalar pokes must not overlap a pointer slot: the old variant 2
// wrote volume at +0x20 and weapon at +0x24, i.e. a garbage
// pointer at +0x20 for Attractor/DraggedOutCar/PedEnteredMyVehicle/
// PotentialWalkIntoPed/VehicleDamage, and move state at +0x38
// corrupted KnockOffBike's dragging-ped pointer. Per-class scalar
// pokes (Damage weapon, Sound volume) are applied when the
// caller passes the class mangled name.
void craftEvent(void* b, int variant, Dummies& d,
                const char* mangled = nullptr) {
    zero(b, 0xC0);
    at<void*>(b, 0) = g_evVt;
    at<u8>(b, 0x0D) = 1;
    at<i16>(b, 0x0E) = 200;
    // +0x10 stays 0 (see fakeEventInit).
    ctrl(b) = mkCtrl(999, 10);
    if (variant == 1) {
        for (int off : {0x10, 0x18, 0x20, 0x38, 0x48})
            at<void*>(b, off) = d.type1;
    } else if (variant == 2 || variant == 3) {
        void* p = variant == 2 ? (void*)d.type1 : (void*)d.type3;
        for (int off : {0x10, 0x18, 0x20, 0x38, 0x48})
            at<void*>(b, off) = p;
        at<i32>(b, 0x28) = 3;                       // hit zone/move state
        at<u8>(b, 0x2C) = 1;                        // hit dir / flag byte
        at<i32>(b, 0x30) = 2;                       // anim group/down time
        at<i32>(b, 0x34) = 7;                       // anim id
        at<float>(b, 0x40) = 10.f;                  // damage response
        at<float>(b, 0x44) = 5.f;
        // 0x48 stays a valid pointer (KnockOffBike vehicle); the
        // Damage response bytes there are the pointer's low bytes.
    }
    if (mangled && std::strstr(mangled, "CEventGunShot")) {
        // Sane shot geometry for every variant (r4: variant 1
        // left pointer bits as origin + silent byte, sending
        // AffectsPed into LOS with a garbage origin: orig=1
        // rev=0).  Ped dummy is at (10,20,1), forward (0,-1,0);
        // origin (10,10,1) gives a positive dot and a clear LOS.
        at<float>(b, 0x20) = 10.f; at<float>(b, 0x24) = 10.f;
        at<float>(b, 0x28) = 1.f;  // shot origin
        at<float>(b, 0x2C) = 10.f; at<float>(b, 0x30) = 20.f;
        at<float>(b, 0x34) = 1.f;  // shot target
        at<u8>(b, 0x38) = 0;       // not silent
    }
    if (mangled && (std::strstr(mangled, "CEventSoundLoud") ||
                    std::strstr(mangled, "CEventSoundQuiet"))) {
        // Keep the fake vtable consistent with the members:
        // virtual GetSourceEntity/GetLocalSoundLevel must agree
        // with m_pEntityMakingSound (+0x18) and m_Volume (+0x20)
        // (r4 SoundQuiet AffectsPed orig=0 rev=1).
        at<float>(b, 0x20) = 80.f;
        ctrl(b).source = variant ? at<void*>(b, 0x18) : nullptr;
        ctrl(b).localSound = 80.f;
    }
    if (mangled && variant >= 2) {
        auto has = [&](const char* sub) {
            return std::strstr(mangled, sub) != nullptr;
        };
        if (has("CEventDamage")) {
            at<i32>(b, 0x20) = 12345;   // damage time (scalar here)
            at<i32>(b, 0x24) = 25;      // weapon
        } else if (has("CEventSoundLoud") || has("CEventSoundQuiet")) {
            at<float>(b, 0x20) = 80.f;  // volume (scalar here)
        } else if (has("CEventGunShot")) {
            at<u8>(b, 0x38) = 0;        // silent flag (scalar here)
        } else if (has("CollisionWithPed") ||
                   has("CollisionWithPlayer")) {
            at<i16>(b, 0x38) = 4;       // ped move state (scalar)
            at<i16>(b, 0x3A) = 4;       // other ped move state
        } else if (has("CEventBuildingCollision") ||
                   has("CEventObjectCollision") ||
                   has("CEventVehicleCollision")) {
            at<i16>(b, 0x10) = 4;       // move state/force reaction
            at<float>(b, 0x14) = 2.5f;  // impulse magnitude
        }
    }
}

// ---------------- fake event pool ----------------
struct FakePool {
    alignas(16) unsigned char pool[0x20];
    alignas(16) unsigned char storage[16 * 0x58];
    unsigned char flags[16];
    void init(int size, int freeIndex) {
        zero(pool, sizeof pool);
        sent(storage, sizeof storage, 0x5A);
        std::memset(flags, 0x80, sizeof flags); // all free
        at<void*>(pool, 0x00) = storage;
        at<void*>(pool, 0x08) = flags;
        at<i32>(pool, 0x10) = size;
        at<i32>(pool, 0x14) = freeIndex;
    }
};
struct PoolGuard {
    void** origSlot = nullptr; void** revSlot = nullptr;
    void* oldOrig = nullptr; void* oldRev = nullptr;
    FakePool po, pr;
    bool install(dt::Ctx& c, int size = 16, int freeIndex = 0) {
        origSlot = c.orig<void**>("_ZN6CPools13ms_pEventPoolE");
        revSlot = c.rev<void**>("_ZN6CPools13ms_pEventPoolE");
        if (!origSlot || !revSlot) { c.check(false, "ms_pEventPool"); return false; }
        oldOrig = *origSlot; oldRev = *revSlot;
        po.init(size, freeIndex); pr.init(size, freeIndex);
        *origSlot = po.pool; *revSlot = pr.pool;
        return true;
    }
    void compare(dt::Ctx& c, const char* what) {
        c.expectMem(po.flags, pr.flags, 16, what);
        c.expectEq<i32>(atc<i32>(po.pool, 0x14), atc<i32>(pr.pool, 0x14), what);
    }
    ~PoolGuard() {
        if (origSlot) *origSlot = oldOrig;
        if (revSlot) *revSlot = oldRev;
    }
};

// Timer + model-info array entry seeded on BOTH sides: rev
// code reads its own rev_ globals for these, not the original's
// (r5 global_inform_queues Friends Set time orig=501000
// rev=1000 = rev timer never seeded).
struct TimerGuard {
    u32* t = nullptr; u32* tr = nullptr; u32 old = 0; u32 oldR = 0;
    bool install(dt::Ctx& c) {
        t = c.orig<u32*>("_ZN6CTimer22m_snTimeInMillisecondsE");
        tr = c.rev<u32*>("_ZN6CTimer22m_snTimeInMillisecondsE");
        if (!t || !tr) { c.check(false, "timer"); return false; }
        old = *t; oldR = *tr;
        return true;
    }
    void set(u32 v) { if (t) *t = v; if (tr) *tr = v; }
    ~TimerGuard() { if (t) *t = old; if (tr) *tr = oldR; }
};
struct ModelInfoGuard {
    void** arr = nullptr; void** arrR = nullptr;
    void* old = nullptr; void* oldR = nullptr;
    bool install(dt::Ctx& c) {
        arr = c.orig<void**>("_ZN10CModelInfo16ms_modelInfoPtrsE");
        arrR = c.rev<void**>("_ZN10CModelInfo16ms_modelInfoPtrsE");
        if (!arr || !arrR) { c.check(false, "modelInfoPtrs"); return false; }
        old = arr[1234]; oldR = arrR[1234];
        arr[1234] = g_modelInfo;
        arrR[1234] = g_modelInfo;
        return true;
    }
    ~ModelInfoGuard() {
        if (arr) arr[1234] = old;
        if (arrR) arrR[1234] = oldR;
    }
};

// Fake CReferences::pEmptyList in both libraries. Without it,
// RegisterReference on a type-3 dummy (or any non-building entity)
// scavenges nodes from the null ped/vehicle/object pools and
// dereferences a null pool (orig 0x4F3B9C..). Nodes are
// {pNext, ppReferenceAddress}; 512 per side is far above what a
// case can hold at once (ctors without dtors re-register the same
// stack address, which RegisterReference dedupes).
struct RefGuard {
    struct Node { void* next; void* ref; };
    static Node nodesOrig[512];
    static Node nodesRev[512];
    void** origSlot = nullptr; void** revSlot = nullptr;
    void* oldOrig = nullptr; void* oldRev = nullptr;
    static void link(Node* nodes) {
        for (int i = 0; i < 512; ++i) {
            nodes[i].next = i + 1 < 512 ? (void*)&nodes[i + 1] : nullptr;
            nodes[i].ref = nullptr;
        }
    }
    bool install(dt::Ctx& c) {
        origSlot = c.orig<void**>("_ZN11CReferences10pEmptyListE");
        revSlot = c.rev<void**>("_ZN11CReferences10pEmptyListE");
        if (!origSlot || !revSlot) { c.check(false, "pEmptyList"); return false; }
        oldOrig = *origSlot; oldRev = *revSlot;
        link(nodesOrig); link(nodesRev);
        *origSlot = &nodesOrig[0];
        *revSlot = &nodesRev[0];
        return true;
    }
    ~RefGuard() {
        if (origSlot) *origSlot = oldOrig;
        if (revSlot) *revSlot = oldRev;
    }
};
RefGuard::Node RefGuard::nodesOrig[512];
RefGuard::Node RefGuard::nodesRev[512];

struct Row { const char* mangled; int size; int kind; };


// ---- case: base CEvent + CEventEditableResponse + pool new/delete ----
void case_base(dt::Ctx& c) {
    Dummies d; d.init();
    RefGuard rg; if (!rg.install(c)) return;
    using VoidFn = void (*)(void*);
    // CEvent C2 / D1 / D2 on sentinel buffers
    {
        VoidFn oc, rc;
        if (!c.pair("_ZN6CEventC2Ev", oc, rc)) return;
        alignas(16) unsigned char a[0xC0], b[0xC0]; // craftEvent-sized
        sent(a, 0x10); sent(b, 0x10);
        oc(a); rc(b);
        expectObj(c, a, b, 0x10, "CEvent C2");
        for (const char* m : {"_ZN6CEventD1Ev", "_ZN6CEventD2Ev"}) {
            VoidFn od, rd;
            if (!c.pair(m, od, rd)) return;
            craftEvent(a, 0, d); craftEvent(b, 0, d);
            at<i32>(a, 8) = at<i32>(b, 8) = 777;
            od(a); rd(b);
            expectObj(c, a, b, 0x10, m);
        }
    }
    // operator new/delete against fake pools
    {
        using NewFn = void* (*)(unsigned long);
        using DelFn = void (*)(void*);
        NewFn on, rn; DelFn od, rd;
        if (!c.pair("_ZN6CEventnwEm", on, rn)) return;
        if (!c.pair("_ZN6CEventdlEPv", od, rd)) return;
        PoolGuard pg;
        if (!pg.install(c)) return;
        void* pa[4]; void* pb[4];
        const unsigned long sizes[4] = {0x10, 0x58, 0x200, 0};
        for (int i = 0; i < 4; ++i) {
            pa[i] = on(sizes[i]); pb[i] = rn(sizes[i]);
            c.expectEq<i64>(pa[i] ? (char*)pa[i] - (char*)pg.po.storage : -1,
                            pb[i] ? (char*)pb[i] - (char*)pg.pr.storage : -1,
                            "operator new slot");
            if (pa[i] && pb[i]) c.expectMem(pa[i], pb[i], 0x58, "new slot bytes");
        }
        pg.compare(c, "pool after new");
        od(pa[1]); rd(pb[1]);
        pg.compare(c, "pool after delete");
        void* qa = on(0x10); void* qb = rn(0x10); // reuse freed slot
        c.expectEq<i64>(qa ? (char*)qa - (char*)pg.po.storage : -1,
                        qb ? (char*)qb - (char*)pg.pr.storage : -1, "new reuse");
        pg.compare(c, "pool after reuse");
        // fill the pool, then one more must fail identically
        for (int i = 0; i < 16; ++i) { on(0x10); rn(0x10); }
        c.check(on(0x10) == nullptr, "pool full orig");
        c.check(rn(0x10) == nullptr, "pool full rev");
        pg.compare(c, "pool full");
    }
    // CalcSoundLevelIncrement sweep
    {
        using Fn = float (*)(float, float);
        Fn o, r;
        if (!c.pair("_ZN6CEvent23CalcSoundLevelIncrementEff", o, r)) return;
        const float vals[] = {0.f, 1.f, 10.f, 45.f, 70.f, 100.f, -5.f, 1e6f};
        for (float x : vals) for (float y : vals)
            c.expectF32(o(x, y), r(x, y), "CalcSoundLevelIncrement");
    }
    // CEvent::GetSoundLevel with fake event control
    {
        using Fn = float (*)(void*, const void*, const Vec*);
        Fn o, r;
        if (!c.pair("_ZNK6CEvent13GetSoundLevelEPK7CEntityRK7CVector", o, r)) return;
        alignas(16) unsigned char ea[0xC0], eb[0xC0];
        const Vec pos{10.f, 20.f, 1.f};
        const Vec far{100.f, 20.f, 1.f};
        for (int type : {15, 62, 999}) {
            for (int srcMode = 0; srcMode < 3; ++srcMode) {
                Ctrl k = mkCtrl(type, 10);
                k.source = srcMode == 0 ? nullptr
                         : srcMode == 1 ? (void*)d.type1 : (void*)d.ped;
                fakeEventInit(ea, k, false); fakeEventInit(eb, k, false);
                at<Vec>(ea, 0x28) = at<Vec>(eb, 0x28) = Vec{12.f, 22.f, 1.f};
                const void* ent = srcMode == 2 ? (const void*)d.ped : nullptr;
                c.expectF32(o(ea, ent, &pos), r(eb, ent, &pos), "GetSoundLevel");
                c.expectF32(o(ea, nullptr, &far), r(eb, nullptr, &far),
                            "GetSoundLevel far");
            }
        }
    }
    // EditableResponse C2/D1/D2/Clone/HasEditable/WillRespond
    {
        VoidFn oc, rc;
        if (!c.pair("_ZN22CEventEditableResponseC2Ev", oc, rc)) return;
        alignas(16) unsigned char a[0xC0], b[0xC0]; // craftEvent-sized
        sent(a, 0x18); sent(b, 0x18);
        oc(a); rc(b);
        expectObj(c, a, b, 0x18, "EditableResponse C2");
        for (const char* m : {"_ZN22CEventEditableResponseD1Ev",
                              "_ZN22CEventEditableResponseD2Ev"}) {
            VoidFn od, rd;
            if (!c.pair(m, od, rd)) return;
            craftEvent(a, 0, d); craftEvent(b, 0, d);
            od(a); rd(b);
            expectObj(c, a, b, 0x18, m);
        }
        using BoolFn = bool (*)(void*);
        BoolFn oh, rh, ow, rw;
        if (!c.pair("_ZNK22CEventEditableResponse19HasEditableResponseEv", oh, rh)) return;
        if (!c.pair("_ZNK22CEventEditableResponse11WillRespondEv", ow, rw)) return;
        for (int tt : {200, 0, 1, -1, 0x403}) {
            craftEvent(a, 0, d); craftEvent(b, 0, d);
            at<i16>(a, 0x0E) = at<i16>(b, 0x0E) = (i16)tt;
            c.expectEq<int>(oh(a), rh(b), "HasEditableResponse");
            c.expectEq<int>(ow(a), rw(b), "WillRespond");
        }
        using CloneFn = void* (*)(void*);
        CloneFn ocl, rcl;
        if (!c.pair("_ZNK22CEventEditableResponse5CloneEv", ocl, rcl)) return;
        alignas(16) unsigned char ea[0xC0], eb[0xC0];
        Ctrl k = mkCtrl(15, 35);
        fakeEventInit(ea, k, false); fakeEventInit(eb, k, false);
        at<i16>(ea, 0x0E) = at<i16>(eb, 0x0E) = 0x102;
        at<i16>(ea, 0x10) = at<i16>(eb, 0x10) = 7;
        at<u8>(ea, 0x0D) = at<u8>(eb, 0x0D) = 0;
        g_evClones = 0;
        void* ca = ocl(ea); int clonesA = g_evClones;
        g_evClones = 0;
        void* cb = rcl(eb);
        c.expectEq<int>(clonesA, g_evClones, "Editable Clone count");
        c.check((ca == nullptr) == (cb == nullptr), "Editable Clone null");
        if (ca && cb) expectObj(c, ca, cb, 0x18, "Editable Clone bytes");
        deleteFake(ca); deleteFake(cb);
    }
    // ComputeResponseTaskType: early-return paths only (decision
    // maker paths need game state, see header note)
    {
        alignas(16) unsigned char ea[0xC0], eb[0xC0];
        // Void in both libraries: comparing the return register
        // compared garbage (r5 orig=-1232772992 rev=-1232787008).
        using PedFn = void (*)(void*, void*, bool);
        PedFn o, r;
        if (!c.pair("_ZN22CEventEditableResponse23ComputeResponseTaskTypeEP4CPedb", o, r)) return;
        for (int tt : {0, 1, 0x403, -5}) {
            craftEvent(ea, 0, d); craftEvent(eb, 0, d);
            at<i16>(ea, 0x0E) = at<i16>(eb, 0x0E) = (i16)tt;
            o(ea, d.ped, false); r(eb, d.ped, false);
            o(ea, d.ped, true); r(eb, d.ped, true);
            expectObj(c, ea, eb, 0x18, "ComputeResponseTaskType state");
        }
        using GrpFn = void (*)(void*, void*);
        GrpFn og, rg;
        if (!c.pair("_ZN22CEventEditableResponse23ComputeResponseTaskTypeEP9CPedGroup", og, rg)) return;
        alignas(16) unsigned char grp[0x4A0];
        zero(grp, sizeof grp);
        for (int tt : {0, 200, 0x403}) {
            craftEvent(ea, 0, d); craftEvent(eb, 0, d);
            at<i16>(ea, 0x0E) = at<i16>(eb, 0x0E) = (i16)tt;
            og(ea, grp); rg(eb, grp);
            expectObj(c, ea, eb, 0x18, "ComputeResponseTaskType group state");
        }
    }
    // InformGroup / InformRespectedFriends / InformVehicleOccupants /
    // TriggerLookAt: dummy-safe paths
    {
        alignas(16) unsigned char ea[0xC0], eb[0xC0];
        using BoolPed = bool (*)(void*, void*);
        BoolPed og, rg, orf, rrf, ovo, rvo, otl, rtl;
        if (!c.pair("_ZNK22CEventEditableResponse11InformGroupEP4CPed", og, rg)) return;
        if (!c.pair("_ZNK22CEventEditableResponse22InformRespectedFriendsEP4CPed", orf, rrf)) return;
        if (!c.pair("_ZNK22CEventEditableResponse22InformVehicleOccupantsEP4CPed", ovo, rvo)) return;
        if (!c.pair("_ZNK22CEventEditableResponse13TriggerLookAtEP4CPed", otl, rtl)) return;
        craftEvent(ea, 0, d); craftEvent(eb, 0, d);
        c.expectEq<int>(og(ea, d.ped), rg(eb, d.ped), "InformGroup no group");
        // respected friends: witnessed x maxFriends(intel+0x170)
        for (int wit : {0, 1}) for (int mf : {0, -1, 3}) {
            craftEvent(ea, 0, d); craftEvent(eb, 0, d);
            at<u8>(ea, 0x0D) = at<u8>(eb, 0x0D) = (u8)wit;
            at<i32>(d.intel, 0x170) = mf;
            c.expectEq<int>(orf(ea, d.ped), rrf(eb, d.ped),
                            "InformRespectedFriends");
        }
        at<i32>(d.intel, 0x170) = 0;
        // vehicle occupants: not in vehicle; in vehicle variants
        alignas(16) unsigned char veh[0x1000], driver[0x1000], dintel[0x600];
        makeDummy(veh, 2);
        makeDummy(driver, 3);
        zero(dintel, sizeof dintel);
        at<void*>(driver, 0x538) = dintel;
        for (int mode = 0; mode < 4; ++mode) {
            craftEvent(ea, 0, d); craftEvent(eb, 0, d);
            ctrl(ea).informVeh = ctrl(eb).informVeh = mode >= 2 ? 1 : 0;
            at<u8>(ea, 0x0D) = at<u8>(eb, 0x0D) = mode == 3 ? 1 : 0;
            at<u8>(d.ped, 0x585) = mode == 0 ? 0 : 1; // in vehicle
            at<void*>(d.ped, 0x708) = mode == 0 ? nullptr : (void*)veh;
            at<void*>(veh, 0x5A0) = mode == 3 ? (void*)driver : nullptr;
            at<u8>(veh, 0x5EC) = 0;
            zero(dintel, sizeof dintel); // driver event group empty
            int del0 = g_evDeletes;
            bool va = ovo(ea, d.ped);
            int delA = g_evDeletes - del0;
            i32 cntA = atc<i32>(dintel, 0xC8 + 0x10);
            void* storedA = atc<void*>(dintel, 0xC8 + 0x18);
            u8 persA = storedA ? atc<u8>(storedA, 0x0C) : 0;
            if (storedA) { deleteFake(storedA); }
            zero(dintel, sizeof dintel);
            del0 = g_evDeletes;
            bool vb = rvo(eb, d.ped);
            c.expectEq<int>(va, vb, "InformVehicleOccupants");
            c.expectEq<int>(delA, g_evDeletes - del0, "InformVehicleOccupants del");
            c.expectEq<i32>(cntA, atc<i32>(dintel, 0xC8 + 0x10),
                            "InformVehicleOccupants group count");
            void* storedB = atc<void*>(dintel, 0xC8 + 0x18);
            c.expectEq<int>(persA, storedB ? atc<u8>(storedB, 0x0C) : 0,
                            "InformVehicleOccupants persistent");
            if (storedB) deleteFake(storedB);
        }
        at<u8>(d.ped, 0x585) = 0; at<void*>(d.ped, 0x708) = nullptr;
        // TriggerLookAt without source entity
        craftEvent(ea, 0, d); craftEvent(eb, 0, d);
        ctrl(ea).source = ctrl(eb).source = nullptr;
        c.expectEq<int>(otl(ea, d.ped), rtl(eb, d.ped), "TriggerLookAt no source");
    }
}


// ---- case: CEventGroup (all 16) with fake events ----
struct GroupApi {
    void (*ctor)(void*, void*); void (*dtor1)(void*); void (*dtor2)(void*);
    void (*dtor0)(void*); void (*flush)(void*, bool);
    bool (*add)(void*, void*, bool); void (*remove)(void*, void*);
    bool (*hasType)(void*, const void*); void* (*getType)(void*, int);
    bool (*has)(void*, const void*); void (*tick)(void*);
    void (*reorg)(void*); void (*removeInvalid)(void*, bool);
    void* (*highest)(void*); bool (*hasScript)(void*, int);
};
bool loadGroup(dt::Ctx& c, GroupApi& g, bool revSide) {
    auto get = [&](const char* m) -> void* {
        return revSide ? c.rev<void*>(m) : c.orig<void*>(m);
    };
    g.ctor = (decltype(g.ctor))get("_ZN11CEventGroupC1EP4CPed");
    g.dtor1 = (decltype(g.dtor1))get("_ZN11CEventGroupD1Ev");
    g.dtor2 = (decltype(g.dtor2))get("_ZN11CEventGroupD2Ev");
    g.dtor0 = (decltype(g.dtor0))get("_ZN11CEventGroupD0Ev");
    g.flush = (decltype(g.flush))get("_ZN11CEventGroup5FlushEb");
    g.add = (decltype(g.add))get("_ZN11CEventGroup3AddER6CEventb");
    g.remove = (decltype(g.remove))get("_ZN11CEventGroup6RemoveEP6CEvent");
    g.hasType = (decltype(g.hasType))get("_ZNK11CEventGroup14HasEventOfTypeEPK6CEvent");
    g.getType = (decltype(g.getType))get("_ZNK11CEventGroup14GetEventOfTypeEi");
    g.has = (decltype(g.has))get("_ZNK11CEventGroup8HasEventEPK6CEvent");
    g.tick = (decltype(g.tick))get("_ZN11CEventGroup10TickEventsEv");
    g.reorg = (decltype(g.reorg))get("_ZN11CEventGroup10ReorganiseEv");
    g.removeInvalid = (decltype(g.removeInvalid))get("_ZN11CEventGroup19RemoveInvalidEventsEb");
    g.highest = (decltype(g.highest))get("_ZNK11CEventGroup23GetHighestPriorityEventEv");
    g.hasScript = (decltype(g.hasScript))get("_ZNK11CEventGroup26HasScriptCommandOfTaskTypeEi");
    // C2 checked separately in case body
    bool ok = g.ctor && g.dtor1 && g.dtor2 && g.dtor0 && g.flush && g.add &&
              g.remove && g.hasType && g.getType && g.has && g.tick &&
              g.reorg && g.removeInvalid && g.highest && g.hasScript;
    if (!ok) c.check(false, "CEventGroup symbols");
    return ok;
}
// Snapshot of a group: count + per-slot (type,prio,accum,persistent,id)
struct GroupSnap { i32 count; i32 v[16][5]; };
GroupSnap snapGroup(const void* g) {
    GroupSnap s{}; s.count = atc<i32>(g, 0x10);
    for (int i = 0; i < 16; ++i) {
        void* e = atc<void*>(g, 0x18 + 8 * i);
        if (!e) { s.v[i][0] = -999; continue; }
        s.v[i][0] = ctrlc(e).type; s.v[i][1] = ctrlc(e).priority;
        s.v[i][2] = atc<i32>(e, 8); s.v[i][3] = atc<u8>(e, 0x0C);
        s.v[i][4] = ctrlc(e).id;
    }
    return s;
}
void expectGroup(dt::Ctx& c, const void* a, const void* b, const char* w) {
    GroupSnap x = snapGroup(a), y = snapGroup(b);
    c.expectMem(&x, &y, sizeof x, w);
}
void freeGroupSlots(void* g) {
    for (int i = 0; i < 16; ++i) {
        void* e = atc<void*>(g, 0x18 + 8 * i);
        if (e) deleteFake(e);
        at<void*>(g, 0x18 + 8 * i) = nullptr;
    }
}
void case_group(dt::Ctx& c) {
    Dummies d; d.init();
    RefGuard rg; if (!rg.install(c)) return;
    GroupApi go, gr;
    if (!loadGroup(c, go, false) || !loadGroup(c, gr, true)) return;
    using CtorFn = void (*)(void*, void*);
    CtorFn oc2, rc2;
    if (!c.pair("_ZN11CEventGroupC2EP4CPed", oc2, rc2)) return;
    alignas(16) unsigned char ga[0x98], gb[0x98];
    // ctor C1/C2 with ped and null, sentinel prefill
    for (int which = 0; which < 2; ++which) {
        for (void* ped : {(void*)nullptr, (void*)d.ped}) {
            sent(ga, sizeof ga); sent(gb, sizeof gb);
            (which ? oc2 : go.ctor)(ga, ped);
            (which ? rc2 : gr.ctor)(gb, ped);
            expectObj(c, ga, gb, 0x98, "CEventGroup ctor");
        }
    }
    auto fresh = [&](void* ped) {
        go.ctor(ga, ped); gr.ctor(gb, ped);
    };
    auto addBoth = [&](const Ctrl& k, bool prio, const char* w) {
        alignas(16) unsigned char ea[0xC0], eb[0xC0];
        fakeEventInit(ea, k, false); fakeEventInit(eb, k, false);
        int del0 = g_evDeletes, clo0 = g_evClones;
        bool va = go.add(ga, ea, prio);
        int delA = g_evDeletes - del0, cloA = g_evClones - clo0;
        del0 = g_evDeletes; clo0 = g_evClones;
        bool vb = gr.add(gb, eb, prio);
        c.expectEq<int>(va, vb, w);
        c.expectEq<int>(delA, g_evDeletes - del0, w);
        c.expectEq<int>(cloA, g_evClones - clo0, w);
        expectGroup(c, ga, gb, w);
    };
    // Add with null ped: clone + persistent; fill to capacity
    fresh(nullptr);
    for (int i = 0; i < 18; ++i) {
        Ctrl k = mkCtrl(100 + i, i * 3); k.id = i;
        addBoth(k, i % 2 == 0, "Group Add null ped");
    }
    // queries on the full group
    {
        alignas(16) unsigned char probe[0xC0];
        for (int t : {100, 105, 999}) {
            Ctrl k = mkCtrl(t, 1); fakeEventInit(probe, k, false);
            c.expectEq<int>(go.hasType(ga, probe), gr.hasType(gb, probe),
                            "HasEventOfType");
            void* xa = go.getType(ga, t); void* xb = gr.getType(gb, t);
            c.expectEq<int>(xa ? ctrlc(xa).id : -1, xb ? ctrlc(xb).id : -1,
                            "GetEventOfType");
        }
        c.expectEq<int>(go.hasType(ga, nullptr), gr.hasType(gb, nullptr),
                        "HasEventOfType null");
        void* slotA = atc<void*>(ga, 0x18 + 8 * 3);
        void* slotB = atc<void*>(gb, 0x18 + 8 * 3);
        c.expectEq<int>(go.has(ga, slotA), gr.has(gb, slotB), "HasEvent in");
        alignas(16) unsigned char stranger[0xC0];
        fakeEventInit(stranger, mkCtrl(100, 1), false);
        c.expectEq<int>(go.has(ga, stranger), gr.has(gb, stranger),
                        "HasEvent stranger");
        c.expectEq<int>(go.has(ga, nullptr), gr.has(gb, nullptr),
                        "HasEvent null");
        void* ha = go.highest(ga); void* hb = gr.highest(gb);
        c.expectEq<int>(ha ? ctrlc(ha).id : -1, hb ? ctrlc(hb).id : -1,
                        "GetHighestPriorityEvent");
        go.tick(ga); gr.tick(gb);
        expectGroup(c, ga, gb, "TickEvents");
        go.tick(ga); gr.tick(gb);
        expectGroup(c, ga, gb, "TickEvents 2");
    }
    // Remove present/absent/null; count quirk compared via snapshot
    {
        void* slotA = atc<void*>(ga, 0x18 + 8 * 5);
        void* slotB = atc<void*>(gb, 0x18 + 8 * 5);
        int del0 = g_evDeletes;
        go.remove(ga, slotA); int delA = g_evDeletes - del0;
        del0 = g_evDeletes;
        gr.remove(gb, slotB);
        c.expectEq<int>(delA, g_evDeletes - del0, "Remove deletes");
        expectGroup(c, ga, gb, "Remove");
        alignas(16) unsigned char stranger[0xC0];
        fakeEventInit(stranger, mkCtrl(100, 1), false);
        go.remove(ga, stranger); gr.remove(gb, stranger);
        go.remove(ga, nullptr); gr.remove(gb, nullptr);
        expectGroup(c, ga, gb, "Remove absent/null");
        go.reorg(ga); gr.reorg(gb);
        expectGroup(c, ga, gb, "Reorganise");
    }
    // RemoveInvalidEvents: invalid + type 32, both flag values
    for (bool flag : {false, true}) {
        fresh(nullptr);
        Ctrl k1 = mkCtrl(50, 10); k1.id = 1;
        Ctrl k2 = mkCtrl(51, 10); k2.id = 2; k2.valid = 0;
        Ctrl k3 = mkCtrl(32, 10); k3.id = 3;
        Ctrl k4 = mkCtrl(52, 10); k4.id = 4;
        addBoth(k1, false, "setup invalid"); addBoth(k2, false, "setup invalid");
        addBoth(k3, false, "setup invalid"); addBoth(k4, false, "setup invalid");
        int del0 = g_evDeletes;
        go.removeInvalid(ga, flag); int delA = g_evDeletes - del0;
        del0 = g_evDeletes;
        gr.removeInvalid(gb, flag);
        c.expectEq<int>(delA, g_evDeletes - del0, "RemoveInvalidEvents del");
        expectGroup(c, ga, gb, "RemoveInvalidEvents");
        freeGroupSlots(ga); freeGroupSlots(gb);
    }
    // GetHighestPriorityEvent: script-command strictness + AffectsPed
    {
        fresh(d.ped);
        Ctrl a = mkCtrl(50, 60); a.id = 1;
        Ctrl b = mkCtrl(32, 60); b.id = 2;
        Ctrl e = mkCtrl(32, 61); e.id = 3;
        Ctrl f = mkCtrl(51, 99); f.id = 4; f.affects = 0;
        // insert directly (Add with ped would RecordEventForScript)
        void* ea[4]; void* eb[4];
        Ctrl ks[4] = {a, b, e, f};
        for (int i = 0; i < 4; ++i) {
            ea[i] = fakeEventAlloc(ks[i], true);
            eb[i] = fakeEventAlloc(ks[i], true);
            at<void*>(ga, 0x18 + 8 * i) = ea[i];
            at<void*>(gb, 0x18 + 8 * i) = eb[i];
        }
        at<i32>(ga, 0x10) = at<i32>(gb, 0x10) = 4;
        void* ha = go.highest(ga); void* hb = gr.highest(gb);
        c.expectEq<int>(ha ? ctrlc(ha).id : -1, hb ? ctrlc(hb).id : -1,
                        "Highest script strict");
        // HasScriptCommandOfTaskType: script event task at +0x18
        alignas(16) unsigned char task[0x30];
        fakeTaskInit(task, 243, false);
        at<void*>(ea[1], 0x18) = task; at<void*>(eb[1], 0x18) = task;
        for (int tt : {243, 200, 0})
            c.expectEq<int>(go.hasScript(ga, tt), gr.hasScript(gb, tt),
                            "HasScriptCommandOfTaskType");
        freeGroupSlots(ga); freeGroupSlots(gb);
    }
    // Add with ped: AffectsPed false rejects without recording
    {
        fresh(d.ped);
        Ctrl k = mkCtrl(60, 10); k.id = 9; k.affects = 0;
        addBoth(k, false, "Group Add reject");
        freeGroupSlots(ga); freeGroupSlots(gb);
    }
    // Flush(false) clears all; Flush(true) keeps first script 243
    for (bool keep : {false, true}) {
        fresh(nullptr);
        Ctrl k1 = mkCtrl(32, 10); k1.id = 1;
        Ctrl k2 = mkCtrl(50, 10); k2.id = 2;
        Ctrl k3 = mkCtrl(32, 10); k3.id = 3;
        addBoth(k1, false, "setup flush"); addBoth(k2, false, "setup flush");
        addBoth(k3, false, "setup flush");
        alignas(16) unsigned char task[0x30];
        fakeTaskInit(task, 243, false);
        at<void*>(atc<void*>(ga, 0x18), 0x18) = task;
        at<void*>(atc<void*>(gb, 0x18), 0x18) = task;
        int del0 = g_evDeletes;
        go.flush(ga, keep); int delA = g_evDeletes - del0;
        del0 = g_evDeletes;
        gr.flush(gb, keep);
        c.expectEq<int>(delA, g_evDeletes - del0, "Flush del");
        expectGroup(c, ga, gb, "Flush");
        freeGroupSlots(ga); freeGroupSlots(gb);
    }
    // D1/D2 flush slots; D0 on a heap object (see below)
    for (int which = 0; which < 2; ++which) {
        fresh(nullptr);
        Ctrl k = mkCtrl(70, 10); k.id = 5;
        addBoth(k, false, "setup dtor");
        int del0 = g_evDeletes;
        (which ? go.dtor2 : go.dtor1)(ga); int delA = g_evDeletes - del0;
        del0 = g_evDeletes;
        (which ? gr.dtor2 : gr.dtor1)(gb);
        c.expectEq<int>(delA, g_evDeletes - del0, "Group dtor del");
        expectObj(c, ga, gb, 0x98, "Group dtor state");
    }
    {
        // CEventGroup does not inherit CEvent's pool operator
        // delete: D0 tail-calls the GLOBAL operator delete (orig
        // 0x4409A0 -> PLT _ZdlPv, TERAMATI). The object must be a
        // heap allocation; the old fake-pool slot was stack memory
        // and free() aborted (signal 6).
        void* sa = std::malloc(0x98);
        void* sb = std::malloc(0x98);
        go.ctor(sa, nullptr); gr.ctor(sb, nullptr);
        Ctrl k = mkCtrl(71, 10); k.id = 6;
        alignas(16) unsigned char ea[0xC0], eb[0xC0];
        fakeEventInit(ea, k, false); fakeEventInit(eb, k, false);
        go.add(sa, ea, false); gr.add(sb, eb, false);
        int del0 = g_evDeletes;
        go.dtor0(sa); int delA = g_evDeletes - del0;
        del0 = g_evDeletes;
        gr.dtor0(sb);
        c.expectEq<int>(delA, g_evDeletes - del0, "Group D0 deletes");
        c.expectEq<int>(delA, 1, "Group D0 deletes one");
    }
}


// ---- case: CEventHandler (claimed subset) + CEventHandlerHistory ----
void case_handler_upto(dt::Ctx& c, int upto, int from = 0) {
    Dummies d; d.init();
    RefGuard rg; if (!rg.install(c)) return;
    TimerGuard tg;
    if (!tg.install(c)) return;
    using VoidFn = void (*)(void*);
    // History: no ctor symbol; crafted zeroed buffer 0x30
    alignas(16) unsigned char ha[0x30], hb[0x30];
    alignas(16) unsigned char hda[0x60], hdb[0x60];
    auto freshHist = [&]() { zero(ha, sizeof ha); zero(hb, sizeof hb); };
    auto expectHist = [&](const char* w) {
        // pointer slots hold distinct fake clones: compare shape only
        for (int off : {0, 8, 0x10, 0x18}) {
            void* x = atc<void*>(ha, off); void* y = atc<void*>(hb, off);
            c.expectEq<int>(x != nullptr, y != nullptr, w);
            if (x && y && off != 0)
                c.expectEq<int>(ctrlc(x).type, ctrlc(y).type, w);
        }
        c.expectMem(ha + 0x20, hb + 0x20, 0x10, w);
    };
    auto freeHist = [&]() {
        for (int off : {8, 0x10, 0x18}) {
            if (atc<void*>(ha, off)) deleteFake(atc<void*>(ha, off));
            if (atc<void*>(hb, off)) deleteFake(atc<void*>(hb, off));
        }
        freshHist();
    };
    if (from == 1) goto hseg1;
    if (from == 2) goto hseg2;
    if (from == 3) goto hseg3;
    if (from == 4) goto hseg4;
    if (from == 5) goto hseg5;
    if (from == 6) goto hseg6;
    // D1/D2/Flush/ClearAllEvents with fake events in slots
    for (const char* m : {"_ZN20CEventHandlerHistoryD1Ev",
                          "_ZN20CEventHandlerHistoryD2Ev",
                          "_ZN20CEventHandlerHistory5FlushEv",
                          "_ZN20CEventHandlerHistory14ClearAllEventsEv"}) {
        VoidFn o, r;
        if (!c.pair(m, o, r)) return;
        freshHist();
        Ctrl k = mkCtrl(50, 10);
        at<void*>(ha, 8) = fakeEventAlloc(k, true);
        at<void*>(hb, 8) = fakeEventAlloc(k, true);
        at<void*>(ha, 0x10) = fakeEventAlloc(k, true);
        at<void*>(hb, 0x10) = fakeEventAlloc(k, true);
        at<void*>(ha, 0x18) = fakeEventAlloc(k, true);
        at<void*>(hb, 0x18) = fakeEventAlloc(k, true);
        alignas(16) unsigned char task[0x30];
        fakeTaskInit(task, 200, false);
        at<void*>(ha, 0) = task; at<void*>(hb, 0) = task; // aborted: kept
        int del0 = g_evDeletes;
        o(ha); int delA = g_evDeletes - del0;
        del0 = g_evDeletes;
        r(hb);
        c.expectEq<int>(delA, g_evDeletes - del0, m);
        expectHist(m);
        freeHist();
    }
    // RecordCurrentEvent: temporary vs non-temporary vs script (32)
    {
        using Fn = void (*)(void*, void*, const void*);
        Fn o, r;
        if (!c.pair("_ZN20CEventHandlerHistory18RecordCurrentEventEP4CPedRK6CEvent", o, r)) return;
        for (int type : {1, 9, 32, 50, 93}) {
            freshHist();
            tg.set(100000);
            alignas(16) unsigned char ea[0xC0], eb[0xC0];
            Ctrl k = mkCtrl(type, 40);
            fakeEventInit(ea, k, false); fakeEventInit(eb, k, false);
            int clo0 = g_evClones;
            o(ha, d.ped, ea); int cloA = g_evClones - clo0;
            clo0 = g_evClones;
            r(hb, d.ped, eb);
            c.expectEq<int>(cloA, g_evClones - clo0, "RecordCurrentEvent clones");
            expectHist("RecordCurrentEvent");
            freeHist();
        }
        // second record replaces slots
        freshHist(); tg.set(200000);
        alignas(16) unsigned char ea[0xC0], eb[0xC0];
        fakeEventInit(ea, mkCtrl(1, 40), false);
        fakeEventInit(eb, mkCtrl(1, 40), false);
        o(ha, d.ped, ea); r(hb, d.ped, eb);
        fakeEventInit(ea, mkCtrl(50, 40), false);
        fakeEventInit(eb, mkCtrl(50, 40), false);
        int del0 = g_evDeletes;
        o(ha, d.ped, ea); int delA = g_evDeletes - del0;
        del0 = g_evDeletes;
        r(hb, d.ped, eb);
        c.expectEq<int>(delA, g_evDeletes - del0, "RecordCurrentEvent replace del");
        expectHist("RecordCurrentEvent replace");
        freeHist();
    }
  hseg1:
    if (upto < 1) return; // split checkpoint
    // StoreActiveEvent / TickStoredEvent / getters / clear temp/non-temp
    {
        VoidFn oStore, rStore;
        if (!c.pair("_ZN20CEventHandlerHistory16StoreActiveEventEv", oStore, rStore)) return;
        using TickFn = void (*)(void*, void*);
        TickFn oTick, rTick;
        if (!c.pair("_ZN20CEventHandlerHistory15TickStoredEventEP4CPed", oTick, rTick)) return;
        using GetFn = void* (*)(void*);
        GetFn oCur, rCur, oStored, rStored;
        if (!c.pair("_ZNK20CEventHandlerHistory15GetCurrentEventEv", oCur, rCur)) return;
        if (!c.pair("_ZNK20CEventHandlerHistory20GetStoredActiveEventEv", oStored, rStored)) return;
        using IntFn = int (*)(void*);
        IntFn oPrio, rPrio;
        if (!c.pair("_ZNK20CEventHandlerHistory23GetCurrentEventPriorityEv", oPrio, rPrio)) return;
        using RespFn = bool (*)(void*, int);
        RespFn oResp, rResp;
        if (!c.pair("_ZNK20CEventHandlerHistory19IsRespondingToEventEi", oResp, rResp)) return;
        using TakesFn = bool (*)(void*, const void*);
        TakesFn oTakes, rTakes;
        if (!c.pair("_ZN20CEventHandlerHistory29TakesPriorityOverCurrentEventERK6CEvent", oTakes, rTakes)) return;
        VoidFn oCT, rCT, oCN, rCN;
        if (!c.pair("_ZN20CEventHandlerHistory14ClearTempEventEv", oCT, rCT)) return;
        if (!c.pair("_ZN20CEventHandlerHistory17ClearNonTempEventEv", oCN, rCN)) return;

        freshHist(); tg.set(300000);
        Ctrl k = mkCtrl(50, 44);
        at<void*>(ha, 8) = fakeEventAlloc(k, true);
        at<void*>(hb, 8) = fakeEventAlloc(k, true);
        oStore(ha); rStore(hb);
        expectHist("StoreActiveEvent");
        void* xa = oCur(ha); void* xb = rCur(hb);
        c.expectEq<int>(xa ? ctrlc(xa).type : -1, xb ? ctrlc(xb).type : -1,
                        "GetCurrentEvent");
        xa = oStored(ha); xb = rStored(hb);
        c.expectEq<int>(xa ? ctrlc(xa).type : -1, xb ? ctrlc(xb).type : -1,
                        "GetStoredActiveEvent");
        c.expectEq<int>(oPrio(ha), rPrio(hb), "GetCurrentEventPriority");
        for (int t : {50, 51, 0})
            c.expectEq<int>(oResp(ha, t), rResp(hb, t), "IsRespondingToEvent");
        alignas(16) unsigned char probe[0xC0];
        for (int p : {10, 44, 90}) {
            fakeEventInit(probe, mkCtrl(60, p), false);
            c.expectEq<int>(oTakes(ha, probe), rTakes(hb, probe),
                            "TakesPriorityOverCurrentEvent");
        }
        // tick before expiry, then past the 2000ms store duration
        tg.set(301000);
        oTick(ha, d.ped); rTick(hb, d.ped);
        expectHist("TickStoredEvent early");
        tg.set(305000);
        oTick(ha, d.ped); rTick(hb, d.ped);
        expectHist("TickStoredEvent expired");
        oCT(ha); rCT(hb);
        expectHist("ClearTempEvent");
        oCN(ha); rCN(hb);
        expectHist("ClearNonTempEvent");
        freeHist();
        // empty history getters
        freshHist();
        c.check(oCur(ha) == nullptr && rCur(hb) == nullptr, "GetCurrentEvent empty");
        c.check(oStored(ha) == nullptr && rStored(hb) == nullptr,
                "GetStoredActiveEvent empty");
        c.expectEq<int>(oPrio(ha), rPrio(hb), "GetCurrentEventPriority empty");
        fakeEventInit(probe, mkCtrl(60, 1), false);
        c.expectEq<int>(oTakes(ha, probe), rTakes(hb, probe),
                        "TakesPriorityOverCurrentEvent empty");
    }
    // Handler ctor/dtor/GetCurrentEventType/Flush/FlushImmediately
    {
        using CtorFn = void (*)(void*, void*);
        for (const char* m : {"_ZN13CEventHandlerC1EP4CPed",
                              "_ZN13CEventHandlerC2EP4CPed"}) {
            CtorFn o, r;
            if (!c.pair(m, o, r)) return;
            sent(hda, sizeof hda); sent(hdb, sizeof hdb);
            o(hda, d.ped); r(hdb, d.ped);
            expectObj(c, hda, hdb, 0x60, m);
            sent(hda, sizeof hda); sent(hdb, sizeof hdb);
            o(hda, nullptr); r(hdb, nullptr);
            expectObj(c, hda, hdb, 0x60, m);
        }
        CtorFn oc, rc;
        if (!c.pair("_ZN13CEventHandlerC1EP4CPed", oc, rc)) return;
        oc(hda, d.ped); rc(hdb, d.ped);
        using IntFn = int (*)(void*);
        IntFn ogt, rgt;
        if (!c.pair("_ZNK13CEventHandler19GetCurrentEventTypeEv", ogt, rgt)) return;
        c.expectEq<int>(ogt(hda), rgt(hdb), "GetCurrentEventType empty");
        Ctrl k = mkCtrl(77, 10);
        at<void*>(hda, 0x08 + 8) = fakeEventAlloc(k, true);
        at<void*>(hdb, 0x08 + 8) = fakeEventAlloc(k, true);
        c.expectEq<int>(ogt(hda), rgt(hdb), "GetCurrentEventType active");
        // Flush / FlushImmediately / D1 / D2 with fake tasks+events
        for (const char* m : {"_ZN13CEventHandler5FlushEv",
                              "_ZN13CEventHandler16FlushImmediatelyEv",
                              "_ZN13CEventHandlerD1Ev",
                              "_ZN13CEventHandlerD2Ev"}) {
            VoidFn o, r;
            if (!c.pair(m, o, r)) return;
            oc(hda, d.ped); rc(hdb, d.ped);
            for (int off : {0x38, 0x40, 0x48, 0x50, 0x58}) {
                at<void*>(hda, off) = fakeTaskAlloc(200, true);
                at<void*>(hdb, off) = fakeTaskAlloc(200, true);
            }
            at<void*>(hda, 0x10) = fakeEventAlloc(k, true);
            at<void*>(hdb, 0x10) = fakeEventAlloc(k, true);
            int td0 = g_taskDeletes, ed0 = g_evDeletes;
            o(hda);
            int tdA = g_taskDeletes - td0, edA = g_evDeletes - ed0;
            td0 = g_taskDeletes; ed0 = g_evDeletes;
            r(hdb);
            c.expectEq<int>(tdA, g_taskDeletes - td0, m);
            c.expectEq<int>(edA, g_evDeletes - ed0, m);
            // handler slots nulled identically (history ptrs shape-only)
            for (int off : {0x38, 0x40, 0x48, 0x50, 0x58})
                c.expectEq<int>(atc<void*>(hda, off) != nullptr,
                                atc<void*>(hdb, off) != nullptr, m);
        }
    }
  hseg2:
    if (upto < 2) return; // split checkpoint
    // IsTemporaryEvent sweep
    {
        using Fn = bool (*)(const void*);
        Fn o, r;
        if (!c.pair("_ZN13CEventHandler16IsTemporaryEventERK6CEvent", o, r)) return;
        alignas(16) unsigned char e[0xC0];
        for (int t = -5; t <= 120; ++t) {
            fakeEventInit(e, mkCtrl(t, 10), false);
            c.expectEq<int>(o(e), r(e), "IsTemporaryEvent");
        }
    }
    // RecordPassive/Active (empty bodies), empty Compute* responses
    {
        using Fn = void (*)(void*, const void*);
        alignas(16) unsigned char e[0xC0];
        fakeEventInit(e, mkCtrl(50, 10), false);
        for (const char* m : {"_ZN13CEventHandler18RecordPassiveEventERK6CEvent",
                              "_ZN13CEventHandler17RecordActiveEventERK6CEvent"}) {
            Fn o, r;
            if (!c.pair(m, o, r)) return;
            o(hda, e); r(hdb, e);
            c.check(true, m);
        }
        using Fn3 = void (*)(void*, void*, void*, void*);
        for (const char* m :
             {"_ZN13CEventHandler31ComputeVehicleHitAndRunResponseEP6CEventP5CTaskS3_",
              "_ZN13CEventHandler39ComputeBuildingCollisionPassiveResponseEP6CEventP5CTaskS3_"}) {
            Fn3 o, r;
            if (!c.pair(m, o, r)) return;
            o(hda, e, nullptr, nullptr); r(hdb, e, nullptr, nullptr);
            c.check(true, m);
        }
    }
    // ComputeEventResponseTask unknown type: slots reset only
    {
        using CtorFn = void (*)(void*, void*);
        CtorFn oc, rc;
        if (!c.pair("_ZN13CEventHandlerC1EP4CPed", oc, rc)) return;
        using Fn = void (*)(void*, void*, void*);
        Fn o, r;
        if (!c.pair("_ZN13CEventHandler24ComputeEventResponseTaskEP6CEventP5CTask", o, r)) return;
        alignas(16) unsigned char ea[0xC0], eb[0xC0];
        for (int type : {999, -3}) {
            oc(hda, d.ped); rc(hdb, d.ped);
            fakeEventInit(ea, mkCtrl(type, 10), false);
            fakeEventInit(eb, mkCtrl(type, 10), false);
            o(hda, ea, nullptr); r(hdb, eb, nullptr);
            for (int off : {0x38, 0x40, 0x48, 0x50, 0x58})
                c.expectEq<int>(atc<void*>(hda, off) != nullptr,
                                atc<void*>(hdb, off) != nullptr,
                                "ComputeEventResponseTask unknown");
        }
        // Static overload (TERAMATI orig 0x4518D0: x0 is the ped,
        // stored into a stack handler): no handler `this`. Passing
        // one shifted the arguments so the event became the dummy
        // ped (zero vtable) and GetEventType dereferenced it.
        using Fn2 = void* (*)(const void*, const void*);
        Fn2 o2, r2;
        if (!c.pair("_ZN13CEventHandler24ComputeEventResponseTaskERK4CPedRK6CEvent", o2, r2)) return;
        fakeEventInit(ea, mkCtrl(999, 10), false);
        fakeEventInit(eb, mkCtrl(999, 10), false);
        void* ta = o2(d.ped, ea);
        void* tb = r2(d.ped, eb);
        c.expectEq<int>(ta != nullptr, tb != nullptr,
                        "ComputeEventResponseTask ped unknown");
        if (ta) deleteFake(ta);
        if (tb) deleteFake(tb);
    }
    // SetEventResponseTask with fake tasks / null tasks
    {
        using CtorFn = void (*)(void*, void*);
        CtorFn oc, rc;
        if (!c.pair("_ZN13CEventHandlerC1EP4CPed", oc, rc)) return;
        using Fn = void (*)(void*, const void*);
        Fn o, r;
        if (!c.pair("_ZNK13CEventHandler20SetEventResponseTaskERK6CEvent", o, r)) return;
        alignas(16) unsigned char ea[0xC0], eb[0xC0];
        alignas(16) unsigned char intelB[0x600];
        for (int mode = 0; mode < 3; ++mode) {
            oc(hda, d.ped); rc(hdb, d.ped);
            int type = mode == 1 ? 1 : 50; // temporary vs not
            fakeEventInit(ea, mkCtrl(type, 10), false);
            fakeEventInit(eb, mkCtrl(type, 10), false);
            ctrl(ea).editable = ctrl(eb).editable = 0;
            void* tasksA[5] = {}; void* tasksB[5] = {};
            if (mode > 0) {
                const int offs[5] = {0x38, 0x40, 0x48, 0x50, 0x58};
                for (int i = 0; i < 5; ++i) {
                    tasksA[i] = fakeTaskAlloc(200 + i, true);
                    tasksB[i] = fakeTaskAlloc(200 + i, true);
                    at<void*>(hda, offs[i]) = tasksA[i];
                    at<void*>(hdb, offs[i]) = tasksB[i];
                }
            }
            // orig side uses d.intel, rev side a twin intelligence
            zero(d.intel, sizeof d.intel);
            at<void*>(d.intel, 0x08) = g_task200;
            at<void*>(d.ped, 0x538) = d.intel;
            int ab0 = g_taskAborts;
            o(hda, ea);
            int abA = g_taskAborts - ab0;
            // snapshot task-manager slots (types) of orig side
            i32 slotTypesA[16];
            for (int i = 0; i < 16; ++i) {
                void* t = atc<void*>(d.intel, 0x08 + 8 * i);
                slotTypesA[i] = t ? atc<i32>(t, 0x20) : -1;
            }
            zero(intelB, sizeof intelB);
            at<void*>(intelB, 0x08) = g_task200;
            at<void*>(d.ped, 0x538) = intelB;
            ab0 = g_taskAborts;
            r(hdb, eb);
            c.expectEq<int>(abA, g_taskAborts - ab0, "SetEventResponseTask aborts");
            for (int i = 0; i < 16; ++i) {
                void* t = atc<void*>(intelB, 0x08 + 8 * i);
                c.expectEq<i32>(slotTypesA[i], t ? atc<i32>(t, 0x20) : -1,
                                "SetEventResponseTask tm slots");
            }
            for (int i = 0; i < 5; ++i) {
                if (tasksA[i]) deleteFake(tasksA[i]);
                if (tasksB[i]) deleteFake(tasksB[i]);
            }
        }
        at<void*>(d.ped, 0x538) = d.intel;
        zero(d.intel, sizeof d.intel);
        at<void*>(d.intel, 0x08) = g_task200;
    }
  hseg3:
    if (upto < 3) return; // split checkpoint
    // HandleEvents: empty group, then unknown-type fake event
    {
        using CtorFn = void (*)(void*, void*);
        CtorFn oc, rc;
        if (!c.pair("_ZN13CEventHandlerC1EP4CPed", oc, rc)) return;
        VoidFn o, r;
        if (!c.pair("_ZN13CEventHandler12HandleEventsEv", o, r)) return;
        alignas(16) unsigned char intelB[0x600];
        for (int mode = 0; mode < 2; ++mode) {
            oc(hda, d.ped); rc(hdb, d.ped);
            zero(d.intel, sizeof d.intel);
            zero(intelB, sizeof intelB);
            // no primary task; event group at intel+0xC8
            if (mode == 1) {
                Ctrl k = mkCtrl(999, 10);
                void* ea = fakeEventAlloc(k, true);
                void* eb = fakeEventAlloc(k, true);
                at<void*>(d.intel, 0xC8) = d.ped;
                at<i32>(d.intel, 0xC8 + 0x10) = 1;
                at<void*>(d.intel, 0xC8 + 0x18) = ea;
                at<void*>(intelB, 0xC8) = d.ped;
                at<i32>(intelB, 0xC8 + 0x10) = 1;
                at<void*>(intelB, 0xC8 + 0x18) = eb;
            }
            at<void*>(d.ped, 0x538) = d.intel;
            int del0 = g_evDeletes;
            o(hda);
            int delA = g_evDeletes - del0;
            i32 cntA = atc<i32>(d.intel, 0xC8 + 0x10);
            at<void*>(d.ped, 0x538) = intelB;
            del0 = g_evDeletes;
            r(hdb);
            c.expectEq<int>(delA, g_evDeletes - del0, "HandleEvents del");
            c.expectEq<i32>(cntA, atc<i32>(intelB, 0xC8 + 0x10),
                            "HandleEvents group count");
            for (int off : {0x38, 0x40, 0x48, 0x50, 0x58})
                c.expectEq<int>(atc<void*>(hda, off) != nullptr,
                                atc<void*>(hdb, off) != nullptr, "HandleEvents slots");
            freeGroupSlots(d.intel + 0xC8);
            freeGroupSlots(intelB + 0xC8);
        }
        at<void*>(d.ped, 0x538) = d.intel;
        zero(d.intel, sizeof d.intel);
        at<void*>(d.intel, 0x08) = g_task200;
    }
  hseg4:
    if (upto < 4) return; // split checkpoint
    // IsKillTaskAppropriate / RegisterKill (early paths)
    {
        using CtorFn = void (*)(void*, void*);
        CtorFn oc, rc;
        if (!c.pair("_ZN13CEventHandlerC1EP4CPed", oc, rc)) return;
        oc(hda, d.ped); rc(hdb, d.ped);
        using Fn = bool (*)(void*, void*, void*, const void*);
        Fn o, r;
        if (!c.pair("_ZN13CEventHandler21IsKillTaskAppropriateEP4CPedS1_RK6CEvent", o, r)) return;
        alignas(16) unsigned char e[0xC0], ped2[0x1000];
        fakeEventInit(e, mkCtrl(9, 65), false);
        makeDummy(ped2, 3);
        for (int created : {0, 2}) {
            at<u8>(d.ped, 0x548) = (u8)created;
            c.expectEq<int>(o(hda, d.ped, ped2, e), r(hdb, d.ped, ped2, e),
                            "IsKillTaskAppropriate");
        }
        at<u8>(d.ped, 0x548) = 0;
    }
  hseg6:
    if (upto < 6) return; // split checkpoint (RegisterKill alone:
    // r5 handler_5 crashed with both in one case)
    {
        // RegisterKill is static: no handler `this`. Passing one
        // shifted every argument (ped became the handler buffer).
        using RegFn = void (*)(const void*, const void*, int, bool);
        RegFn oreg, rreg;
        if (!c.pair("_ZN13CEventHandler12RegisterKillEPK4CPedPK7CEntity11eWeaponTypeb", oreg, rreg)) return;
        // r7 handler_5b crash: non-player paths fall through to
        // CDarkel::RegisterKillNotByPlayer, whose IsInPlayerGroup
        // dereferences FindPlayerPed(-1)->m_pPlayerData (+0x540)
        // unchecked; with no player seeded that is a null deref
        // on both sides. Seed Players[0] with a dummy player
        // ped + zeroed player data (group 0) on both sides.
        {
            alignas(16) static unsigned char player[0x1000];
            alignas(16) static unsigned char playerData[0x100];
            makeDummy(player, 3);
            zero(playerData, sizeof playerData);
            at<void*>(player, 0x540) = playerData;
            for (int side = 0; side < 2; ++side) {
                void** players = side
                    ? c.rev<void**>("_ZN6CWorld7PlayersE")
                    : c.orig<void**>("_ZN6CWorld7PlayersE");
                int32_t* focus = side
                    ? c.rev<int32_t*>("_ZN6CWorld13PlayerInFocusE")
                    : c.orig<int32_t*>("_ZN6CWorld13PlayerInFocusE");
                int32_t* active = side
                    ? c.rev<int32_t*>("_ZN10CGameLogic13ActivePlayersE")
                    : c.orig<int32_t*>("_ZN10CGameLogic13ActivePlayersE");
                if (players) players[0] = player;
                if (focus) *focus = 0;
                if (active) *active = 0;
            }
        }
        oreg(nullptr, d.type3, 25, false);
        rreg(nullptr, d.type3, 25, false);
        oreg(d.ped, d.type3, 25, true);   // non-player inflictor
        rreg(d.ped, d.type3, 25, true);
        oreg(d.ped, nullptr, 0, false);
        rreg(d.ped, nullptr, 0, false);
        c.check(true, "RegisterKill early paths");
    }
  hseg5:
    if (upto != 5) return; // split checkpoint (only handler_6;
    // hseg6/RegisterKill falls through with upto == 6)
    // ComputePersonalityResponseToDamage (early paths)
    {
        using CtorFn = void (*)(void*, void*);
        CtorFn oc, rc;
        if (!c.pair("_ZN13CEventHandlerC1EP4CPed", oc, rc)) return;
        oc(hda, d.ped); rc(hdb, d.ped);
        using PersFn = void (*)(void*, void*, void*);
        PersFn op, rp;
        if (!c.pair("_ZN13CEventHandler34ComputePersonalityResponseToDamageEP12CEventDamageP7CEntity", op, rp)) return;
        alignas(16) unsigned char ea[0xC0], eb[0xC0];
        craftEvent(ea, 2, d, "CEventDamage"); craftEvent(eb, 2, d, "CEventDamage");
        at<i16>(ea, 0x0E) = at<i16>(eb, 0x0E) = 200;
        at<void*>(hda, 0x40) = g_task200; at<void*>(hdb, 0x40) = g_task200;
        op(hda, ea, nullptr); rp(hdb, eb, nullptr);
        c.expectEq<int>(atc<void*>(hda, 0x40) != nullptr,
                        atc<void*>(hdb, 0x40) != nullptr,
                        "ComputePersonality null inflictor");
        op(hda, ea, d.type3); rp(hdb, eb, d.type3);
        c.expectEq<int>(atc<void*>(hda, 0x40) != nullptr,
                        atc<void*>(hdb, 0x40) != nullptr,
                        "ComputePersonality taskType 200");
    }
}


// ---- case: CEventGlobalGroup + inform queues ----
void case_global(dt::Ctx& c) {
    Dummies d; d.init();
    RefGuard rg; if (!rg.install(c)) return;
    TimerGuard tg;
    if (!tg.install(c)) return;
    using VoidFn = void (*)(void*);
    alignas(16) unsigned char ga[0x98], gb[0x98];
    // GlobalGroup ctor C1/C2, D1/D2
    for (const char* m : {"_ZN17CEventGlobalGroupC1Ev",
                          "_ZN17CEventGlobalGroupC2Ev"}) {
        VoidFn o, r;
        if (!c.pair(m, o, r)) return;
        sent(ga, sizeof ga); sent(gb, sizeof gb);
        o(ga); r(gb);
        expectObj(c, ga, gb, 0x98, m);
    }
    auto freshGlobal = [&](int n) {
        zero(ga, sizeof ga); zero(gb, sizeof gb);
        at<i32>(ga, 0x10) = at<i32>(gb, 0x10) = n;
        for (int i = 0; i < n; ++i) {
            Ctrl k = mkCtrl(50 + i, 10 + i);
            k.id = i;
            k.source = i % 2 ? (void*)d.type1 : nullptr;
            k.localSound = 30.f + 20.f * i;
            at<void*>(ga, 0x18 + 8 * i) = fakeEventAlloc(k, true);
            at<void*>(gb, 0x18 + 8 * i) = fakeEventAlloc(k, true);
        }
    };
    for (const char* m : {"_ZN17CEventGlobalGroupD1Ev",
                          "_ZN17CEventGlobalGroupD2Ev"}) {
        VoidFn o, r;
        if (!c.pair(m, o, r)) return;
        freshGlobal(3);
        int del0 = g_evDeletes;
        o(ga); int delA = g_evDeletes - del0;
        del0 = g_evDeletes;
        r(gb);
        c.expectEq<int>(delA, g_evDeletes - del0, m);
        expectGroup(c, ga, gb, m);
    }
    // D0 on a heap object: like CEventGroup D0 it tail-calls the
    // global operator delete (orig 0x44113C -> PLT _ZdlPv), not
    // the event pool. A pool-slot/stack object aborts in free().
    {
        VoidFn o, r;
        if (!c.pair("_ZN17CEventGlobalGroupD0Ev", o, r)) return;
        VoidFn oc, rc;
        if (!c.pair("_ZN17CEventGlobalGroupC1Ev", oc, rc)) return;
        void* sa = std::malloc(0x98);
        void* sb = std::malloc(0x98);
        oc(sa); rc(sb);
        Ctrl k = mkCtrl(72, 10); k.id = 7;
        at<i32>(sa, 0x10) = at<i32>(sb, 0x10) = 1;
        at<void*>(sa, 0x18) = fakeEventAlloc(k, true);
        at<void*>(sb, 0x18) = fakeEventAlloc(k, true);
        int del0 = g_evDeletes;
        o(sa); int delA = g_evDeletes - del0;
        del0 = g_evDeletes;
        r(sb);
        c.expectEq<int>(delA, g_evDeletes - del0, "GlobalGroup D0 deletes");
        c.expectEq<int>(delA, 1, "GlobalGroup D0 deletes one");
    }
    // GetSoundLevel over fake events
    {
        using Fn = float (*)(void*, void*, Vec*);
        Fn o, r;
        if (!c.pair("_ZN17CEventGlobalGroup13GetSoundLevelEP7CEntityR7CVector", o, r)) return;
        Vec pos{10.f, 20.f, 1.f};
        for (int n : {0, 1, 4}) {
            freshGlobal(n);
            c.expectF32(o(ga, nullptr, &pos), r(gb, nullptr, &pos),
                        "Global GetSoundLevel null entity");
            c.expectF32(o(ga, d.type1, &pos), r(gb, d.type1, &pos),
                        "Global GetSoundLevel entity");
            c.expectF32(o(ga, d.ped, &pos), r(gb, d.ped, &pos),
                        "Global GetSoundLevel other entity");
            freeGroupSlots(ga); freeGroupSlots(gb);
        }
    }
    // AddEventsToPed: clones land in ped's event group (m_pPed null)
    {
        using Fn = void (*)(void*, void*);
        Fn o, r;
        if (!c.pair("_ZN17CEventGlobalGroup14AddEventsToPedEP4CPed", o, r)) return;
        alignas(16) unsigned char intelB[0x600];
        for (int n : {0, 3}) {
            freshGlobal(n);
            zero(d.intel, sizeof d.intel);
            at<void*>(d.ped, 0x538) = d.intel;
            int del0 = g_evDeletes, clo0 = g_evClones;
            o(ga, d.ped);
            int delA = g_evDeletes - del0, cloA = g_evClones - clo0;
            GroupSnap snapA = snapGroup(d.intel + 0xC8);
            freeGroupSlots(d.intel + 0xC8);
            zero(intelB, sizeof intelB);
            at<void*>(d.ped, 0x538) = intelB;
            del0 = g_evDeletes; clo0 = g_evClones;
            r(gb, d.ped);
            c.expectEq<int>(delA, g_evDeletes - del0, "AddEventsToPed del");
            c.expectEq<int>(cloA, g_evClones - clo0, "AddEventsToPed clones");
            GroupSnap snapB = snapGroup(intelB + 0xC8);
            c.expectMem(&snapA, &snapB, sizeof snapA, "AddEventsToPed group");
            freeGroupSlots(intelB + 0xC8);
            freeGroupSlots(ga); freeGroupSlots(gb);
        }
        at<void*>(d.ped, 0x538) = d.intel;
        zero(d.intel, sizeof d.intel);
        at<void*>(d.intel, 0x08) = g_task200;
    }
    // AddEventsToGroup: non-47 types are rejected by group intelligence
    {
        using Fn = void (*)(void*, void*);
        Fn o, r;
        if (!c.pair("_ZN17CEventGlobalGroup16AddEventsToGroupEP9CPedGroup", o, r)) return;
        alignas(16) unsigned char grp[0x4A0];
        zero(grp, sizeof grp);
        freshGlobal(2);
        int del0 = g_evDeletes, clo0 = g_evClones;
        o(ga, grp);
        int delA = g_evDeletes - del0, cloA = g_evClones - clo0;
        del0 = g_evDeletes; clo0 = g_evClones;
        r(gb, grp);
        c.expectEq<int>(delA, g_evDeletes - del0, "AddEventsToGroup del");
        c.expectEq<int>(cloA, g_evClones - clo0, "AddEventsToGroup clones");
        freeGroupSlots(ga); freeGroupSlots(gb);
        freshGlobal(0);
        o(ga, nullptr); r(gb, nullptr); // empty: group not dereferenced
        c.check(true, "AddEventsToGroup empty");
    }
    // GetEventGlobalGroup singleton per library
    {
        using Fn = void* (*)();
        Fn o, r;
        if (!c.pair("_Z19GetEventGlobalGroupv", o, r)) return;
        void* a1 = o(); void* a2 = o();
        void* b1 = r(); void* b2 = r();
        c.check(a1 != nullptr && a1 == a2, "GetEventGlobalGroup orig stable");
        c.check(b1 != nullptr && b1 == b2, "GetEventGlobalGroup rev stable");
        if (a1 && b1) {
            c.expectEq<i32>(atc<i32>(a1, 0x10), atc<i32>(b1, 0x10),
                            "GetEventGlobalGroup count");
            c.expectEq<int>(atc<void*>(a1, 8) != nullptr,
                            atc<void*>(b1, 8) != nullptr,
                            "GetEventGlobalGroup ped");
        }
    }
    // ---- CInformFriendsEvent (0x18) ----
    {
        alignas(16) unsigned char ea[0x18], eb[0x18];
        for (const char* m : {"_ZN19CInformFriendsEventC1Ev",
                              "_ZN19CInformFriendsEventC2Ev"}) {
            VoidFn o, r;
            if (!c.pair(m, o, r)) return;
            sent(ea, sizeof ea); sent(eb, sizeof eb);
            o(ea); r(eb);
            c.expectMem(ea, eb, 0x18, m);
        }
        using SetFn = void (*)(void*, void*, void*, int);
        SetFn oSet, rSet;
        if (!c.pair("_ZN19CInformFriendsEvent3SetEP4CPedP6CEventi", oSet, rSet)) return;
        VoidFn oProc, rProc, oFlush, rFlush;
        if (!c.pair("_ZN19CInformFriendsEvent7ProcessEv", oProc, rProc)) return;
        if (!c.pair("_ZN19CInformFriendsEvent5FlushEv", oFlush, rFlush)) return;
        // Set + Process not due + Flush
        tg.set(500000);
        zero(ea, sizeof ea); zero(eb, sizeof eb);
        void* fa = fakeEventAlloc(mkCtrl(50, 10), true);
        void* fb = fakeEventAlloc(mkCtrl(50, 10), true);
        oSet(ea, d.type1, fa, 1000);
        rSet(eb, d.type1, fb, 1000);
        c.expectEq<i32>(atc<i32>(ea, 0x10), atc<i32>(eb, 0x10), "Friends Set time");
        expectPtrEq(c, atc<void*>(ea, 0), atc<void*>(eb, 0), "Friends Set ped");
        oProc(ea); rProc(eb); // not due
        c.expectEq<int>(atc<void*>(ea, 8) != nullptr,
                        atc<void*>(eb, 8) != nullptr, "Friends Process early");
        int del0 = g_evDeletes;
        oFlush(ea); int delA = g_evDeletes - del0;
        del0 = g_evDeletes;
        rFlush(eb);
        c.expectEq<int>(delA, g_evDeletes - del0, "Friends Flush del");
        c.expectMem(ea, eb, 0x18, "Friends Flush state");
        // Process due: event added (cloned) to ped group, then flushed
        zero(ea, sizeof ea); zero(eb, sizeof eb);
        fa = fakeEventAlloc(mkCtrl(51, 10), true);
        fb = fakeEventAlloc(mkCtrl(51, 10), true);
        tg.set(600000);
        oSet(ea, d.type1, fa, 100);
        rSet(eb, d.type1, fb, 100);
        zero(g_intel, sizeof g_intel); // type1 intelligence
        tg.set(601000);
        del0 = g_evDeletes;
        oProc(ea);
        int delA2 = g_evDeletes - del0;
        GroupSnap snapA = snapGroup(g_intel + 0xC8);
        freeGroupSlots(g_intel + 0xC8);
        zero(g_intel, sizeof g_intel);
        del0 = g_evDeletes;
        rProc(eb);
        c.expectEq<int>(delA2, g_evDeletes - del0, "Friends Process due del");
        GroupSnap snapB = snapGroup(g_intel + 0xC8);
        c.expectMem(&snapA, &snapB, sizeof snapA, "Friends Process due group");
        freeGroupSlots(g_intel + 0xC8);
        c.expectMem(ea, eb, 0x18, "Friends Process due state");
        // D1/D2 flush stored event
        for (const char* m : {"_ZN19CInformFriendsEventD1Ev",
                              "_ZN19CInformFriendsEventD2Ev"}) {
            VoidFn o, r;
            if (!c.pair(m, o, r)) return;
            zero(ea, sizeof ea); zero(eb, sizeof eb);
            at<void*>(ea, 8) = fakeEventAlloc(mkCtrl(50, 10), true);
            at<void*>(eb, 8) = fakeEventAlloc(mkCtrl(50, 10), true);
            del0 = g_evDeletes;
            o(ea); delA = g_evDeletes - del0;
            del0 = g_evDeletes;
            r(eb);
            c.expectEq<int>(delA, g_evDeletes - del0, m);
            c.expectMem(ea, eb, 0x18, m);
        }
    }
    // ---- CInformGroupEvent (0x20) ----
    {
        alignas(16) unsigned char ea[0x20], eb[0x20];
        alignas(16) unsigned char grp[0x4A0];
        zero(grp, sizeof grp);
        for (const char* m : {"_ZN17CInformGroupEventC1Ev",
                              "_ZN17CInformGroupEventC2Ev"}) {
            VoidFn o, r;
            if (!c.pair(m, o, r)) return;
            sent(ea, sizeof ea); sent(eb, sizeof eb);
            o(ea); r(eb);
            c.expectMem(ea, eb, 0x20, m);
        }
        using SetFn = void (*)(void*, void*, void*, void*, int);
        SetFn oSet, rSet;
        if (!c.pair("_ZN17CInformGroupEvent3SetEP4CPedP9CPedGroupP6CEventi", oSet, rSet)) return;
        VoidFn oProc, rProc, oFlush, rFlush;
        if (!c.pair("_ZN17CInformGroupEvent7ProcessEv", oProc, rProc)) return;
        if (!c.pair("_ZN17CInformGroupEvent5FlushEv", oFlush, rFlush)) return;
        tg.set(700000);
        zero(ea, sizeof ea); zero(eb, sizeof eb);
        void* fa = fakeEventAlloc(mkCtrl(50, 10), true);
        void* fb = fakeEventAlloc(mkCtrl(50, 10), true);
        oSet(ea, d.type1, grp, fa, 1000);
        rSet(eb, d.type1, grp, fb, 1000);
        c.expectEq<i32>(atc<i32>(ea, 0x18), atc<i32>(eb, 0x18), "Group Set time");
        oProc(ea); rProc(eb); // not due
        c.expectEq<int>(atc<void*>(ea, 0x10) != nullptr,
                        atc<void*>(eb, 0x10) != nullptr, "Group Process early");
        tg.set(702000); // due; ped in no group -> flush only
        int del0 = g_evDeletes;
        oProc(ea); int delA = g_evDeletes - del0;
        del0 = g_evDeletes;
        rProc(eb);
        c.expectEq<int>(delA, g_evDeletes - del0, "Group Process due del");
        // group pointer is not cleared by Flush (quirk): compare shape
        expectPtrEq(c, atc<void*>(ea, 8), atc<void*>(eb, 8), "Group Flush group ptr");
        c.expectEq<i32>(atc<i32>(ea, 0x18), atc<i32>(eb, 0x18), "Group Flush time");
        // Flush + D1/D2
        for (int which = 0; which < 3; ++which) {
            VoidFn o, r;
            const char* m = which == 0 ? "_ZN17CInformGroupEvent5FlushEv"
                          : which == 1 ? "_ZN17CInformGroupEventD1Ev"
                                       : "_ZN17CInformGroupEventD2Ev";
            if (!c.pair(m, o, r)) return;
            zero(ea, sizeof ea); zero(eb, sizeof eb);
            at<void*>(ea, 0x10) = fakeEventAlloc(mkCtrl(50, 10), true);
            at<void*>(eb, 0x10) = fakeEventAlloc(mkCtrl(50, 10), true);
            del0 = g_evDeletes;
            o(ea); delA = g_evDeletes - del0;
            del0 = g_evDeletes;
            r(eb);
            c.expectEq<int>(delA, g_evDeletes - del0, m);
            c.expectEq<i32>(atc<i32>(ea, 0x18), atc<i32>(eb, 0x18), m);
        }
    }
    // ---- queues (static entry arrays per library) ----
    // Init/Flush/Add/Process are STATIC (entry array is a class
    // static); only ctor/dtor take the dummy object. Passing qa as
    // a `this` shifted Add's arguments: ped became the stack
    // buffer and event the dummy entity (zero vtable), crashing
    // on event->GetEventType().
    {
        // Friends queue
        alignas(16) unsigned char qa[8], qb[8];
        for (const char* m : {"_ZN24CInformFriendsEventQueueC1Ev",
                              "_ZN24CInformFriendsEventQueueC2Ev",
                              "_ZN24CInformFriendsEventQueueD1Ev",
                              "_ZN24CInformFriendsEventQueueD2Ev"}) {
            VoidFn o, r;
            if (!c.pair(m, o, r)) return;
            sent(qa, sizeof qa); sent(qb, sizeof qb);
            o(qa); r(qb);
            c.expectMem(qa, qb, sizeof qa, m);
        }
        using VoidStaticFn = void (*)();
        VoidStaticFn oInit, rInit, oFlush, rFlush, oProc, rProc;
        if (!c.pair("_ZN24CInformFriendsEventQueue4InitEv", oInit, rInit)) return;
        if (!c.pair("_ZN24CInformFriendsEventQueue5FlushEv", oFlush, rFlush)) return;
        if (!c.pair("_ZN24CInformFriendsEventQueue7ProcessEv", oProc, rProc)) return;
        using AddFn = bool (*)(void*, void*);
        AddFn oAdd, rAdd;
        if (!c.pair("_ZN24CInformFriendsEventQueue3AddEP4CPedP6CEvent", oAdd, rAdd)) return;
        oInit(); rInit();
        tg.set(800000);
        for (int i = 0; i < 8; ++i) {
            void* fa = fakeEventAlloc(mkCtrl(100 + i, 10), true);
            void* fb = fakeEventAlloc(mkCtrl(100 + i, 10), true);
            std::srand(1234 + i);
            bool va = oAdd(d.type1, fa);
            std::srand(1234 + i);
            bool vb = rAdd(d.type1, fb);
            c.expectEq<int>(va, vb, "FriendsQueue Add");
            if (!va) deleteFake(fa);
            if (!vb) deleteFake(fb);
        }
        // duplicate type for same ped + queue full
        void* fa = fakeEventAlloc(mkCtrl(100, 10), true);
        void* fb = fakeEventAlloc(mkCtrl(100, 10), true);
        std::srand(7); bool va = oAdd(d.type1, fa);
        std::srand(7); bool vb = rAdd(d.type1, fb);
        c.expectEq<int>(va, vb, "FriendsQueue Add dup/full");
        if (!va) deleteFake(fa);
        if (!vb) deleteFake(fb);
        // process before earliest delay (300ms) then after latest (800ms)
        zero(g_intel, sizeof g_intel);
        tg.set(800299);
        int del0 = g_evDeletes;
        oProc(); int delA = g_evDeletes - del0;
        del0 = g_evDeletes;
        rProc();
        c.expectEq<int>(delA, g_evDeletes - del0, "FriendsQueue Process early");
        tg.set(801000);
        del0 = g_evDeletes;
        oProc(); delA = g_evDeletes - del0;
        GroupSnap snapA = snapGroup(g_intel + 0xC8);
        freeGroupSlots(g_intel + 0xC8);
        zero(g_intel, sizeof g_intel);
        del0 = g_evDeletes;
        rProc();
        c.expectEq<int>(delA, g_evDeletes - del0, "FriendsQueue Process due del");
        GroupSnap snapB = snapGroup(g_intel + 0xC8);
        c.expectMem(&snapA, &snapB, sizeof snapA, "FriendsQueue Process group");
        freeGroupSlots(g_intel + 0xC8);
        oFlush(); rFlush();
        c.check(true, "FriendsQueue Flush");
    }
    {
        // Group queue (types 36/37 avoided: player-group state)
        alignas(16) unsigned char qa[8], qb[8];
        alignas(16) unsigned char grp[0x4A0];
        zero(grp, sizeof grp);
        for (const char* m : {"_ZN22CInformGroupEventQueueC1Ev",
                              "_ZN22CInformGroupEventQueueC2Ev",
                              "_ZN22CInformGroupEventQueueD1Ev",
                              "_ZN22CInformGroupEventQueueD2Ev"}) {
            VoidFn o, r;
            if (!c.pair(m, o, r)) return;
            sent(qa, sizeof qa); sent(qb, sizeof qb);
            o(qa); r(qb);
            c.expectMem(qa, qb, sizeof qa, m);
        }
        using VoidStaticFn = void (*)();
        VoidStaticFn oInit, rInit, oFlush, rFlush, oProc, rProc;
        if (!c.pair("_ZN22CInformGroupEventQueue4InitEv", oInit, rInit)) return;
        if (!c.pair("_ZN22CInformGroupEventQueue5FlushEv", oFlush, rFlush)) return;
        if (!c.pair("_ZN22CInformGroupEventQueue7ProcessEv", oProc, rProc)) return;
        using AddFn = bool (*)(void*, void*, void*);
        AddFn oAdd, rAdd;
        if (!c.pair("_ZN22CInformGroupEventQueue3AddEP4CPedP9CPedGroupP6CEvent", oAdd, rAdd)) return;
        oInit(); rInit();
        tg.set(900000);
        for (int i = 0; i < 8; ++i) {
            void* fa = fakeEventAlloc(mkCtrl(100 + i, 10), true);
            void* fb = fakeEventAlloc(mkCtrl(100 + i, 10), true);
            bool va = oAdd(d.type1, grp, fa);
            bool vb = rAdd(d.type1, grp, fb);
            c.expectEq<int>(va, vb, "GroupQueue Add");
            if (!va) deleteFake(fa);
            if (!vb) deleteFake(fb);
        }
        void* fa = fakeEventAlloc(mkCtrl(100, 10), true);
        void* fb = fakeEventAlloc(mkCtrl(100, 10), true);
        bool va = oAdd(d.type1, grp, fa);
        bool vb = rAdd(d.type1, grp, fb);
        c.expectEq<int>(va, vb, "GroupQueue Add dup/full");
        if (!va) deleteFake(fa);
        if (!vb) deleteFake(fb);
        // delay 0: due once timer advances past inform time
        int del0 = g_evDeletes;
        oProc(); int delA = g_evDeletes - del0;
        del0 = g_evDeletes;
        rProc();
        c.expectEq<int>(delA, g_evDeletes - del0, "GroupQueue Process same time");
        tg.set(900001);
        del0 = g_evDeletes;
        oProc(); delA = g_evDeletes - del0;
        del0 = g_evDeletes;
        rProc();
        c.expectEq<int>(delA, g_evDeletes - del0, "GroupQueue Process due del");
        oFlush(); rFlush();
        c.check(true, "GroupQueue Flush");
    }
}


// ---- generic runners over ledger tables ----
bool contains(const char* s, const char* sub) {
    return std::strstr(s, sub) != nullptr;
}
// Twin ped buffers so mutating methods compare cleanly.
struct PedTwin {
    alignas(16) unsigned char pedA[0x1000], pedB[0x1000];
    alignas(16) unsigned char intelA[0x600], intelB[0x600];
    alignas(16) unsigned char veh[0x1000];
    void init(Dummies& d, int mode) {
        makeDummy(pedA, 3); makeDummy(pedB, 3);
        makeDummy(veh, 2);
        zero(intelA, sizeof intelA); zero(intelB, sizeof intelB);
        at<void*>(intelA, 0x08) = g_task200;
        at<void*>(intelB, 0x08) = g_task200;
        at<void*>(pedA, 0x538) = intelA;
        at<void*>(pedB, 0x538) = intelB;
        at<void*>(intelA, 0) = pedA; at<void*>(intelB, 0) = pedB;
        (void)d;
        if (mode == 1) { // dead
            at<i32>(pedA, 0x54C) = at<i32>(pedB, 0x54C) = 54;
            at<float>(pedA, 0x6AC) = at<float>(pedB, 0x6AC) = 0.f;
        } else if (mode == 2) { // player
            at<i32>(pedA, 0x720) = at<i32>(pedB, 0x720) = 0;
            at<void*>(pedA, 0x540) = g_playerData;
            at<void*>(pedB, 0x540) = g_playerData;
        } else if (mode == 3) { // in vehicle
            for (unsigned char* p : {pedA, pedB}) {
                at<u8>(p, 0x585) |= 1;
                at<u32>(p, 0x584) |= 0x100;
                at<u32>(p, 0x590) |= (1u << 17);
                at<void*>(p, 0x708) = veh;
            }
        } else if (mode == 4) { // on fire / standing on escalator-ish
            for (unsigned char* p : {pedA, pedB}) {
                at<void*>(p, 0x900) = d.type1;
                at<void*>(p, 0x6F8) = d.type1;
            }
        }
    }
};
bool isGroupEvent(const char* m) { return contains(m, "CEventGroupEvent"); }
bool isScriptCmd(const char* m) { return contains(m, "CEventScriptCommand"); }
bool unguardedCtor(const char* m) {
    // Ctors that RegisterReference without a null check
    // (TERAMATI in the reversed sources): constructing/cloning
    // these with a null member dereferences nullptr.
    return contains(m, "CEventVehicleDied") ||
           contains(m, "CEventPotentialWalkIntoPed") ||
           contains(m, "CEventPedEnteredMyVehicle") ||
           contains(m, "CEventVehicleHitAndRun");
}

void runTpl(dt::Ctx& c, const Row* rows, size_t n) {
    Dummies d; d.init();
    RefGuard rg; if (!rg.install(c)) return;
    ModelInfoGuard mg; mg.install(c);
    using Fn = int (*)(void*);
    for (size_t i = 0; i < n; ++i) {
        Fn o, r;
        if (!c.pair(rows[i].mangled, o, r)) return;
        alignas(16) unsigned char a[0xC0], b[0xC0];
        for (int variant : {0, 1, 2, 3}) {
            craftEvent(a, variant, d, rows[i].mangled); craftEvent(b, variant, d, rows[i].mangled);
            if (isScriptCmd(rows[i].mangled)) {
                at<void*>(a, 0x18) = nullptr; at<void*>(b, 0x18) = nullptr;
                at<u8>(a, 0x20) = at<u8>(b, 0x20) = 0;
            }
            if (isGroupEvent(rows[i].mangled)) {
                at<void*>(a, 0x18) = d.type1; at<void*>(b, 0x18) = d.type1;
            }
            c.expectEq<int>(o(a), r(b), rows[i].mangled);
        }
        // CEventScriptCommand priority: force / task types
        if (isScriptCmd(rows[i].mangled) && rows[i].kind == 1) {
            alignas(16) unsigned char task[0x30];
            for (int tt : {401, 212, 1304, 1600, 217, 200}) {
                for (int flag : {0, 2}) {
                    craftEvent(a, 0, d, rows[i].mangled); craftEvent(b, 0, d, rows[i].mangled);
                    fakeTaskInit(task, tt, false);
                    at<u8>(task, 0x18) = (u8)flag;
                    at<void*>(a, 0x18) = task; at<void*>(b, 0x18) = task;
                    c.expectEq<int>(o(a), r(b), "ScriptCommand priority task");
                }
            }
            craftEvent(a, 0, d, rows[i].mangled); craftEvent(b, 0, d, rows[i].mangled);
            at<u8>(a, 0x20) = at<u8>(b, 0x20) = 1; // force
            c.expectEq<int>(o(a), r(b), "ScriptCommand priority force");
        }
        // CEventStuckInAir priority: ped / handler state
        if (contains(rows[i].mangled, "CEventStuckInAir") && rows[i].kind == 1) {
            PedTwin pt; pt.init(d, 0);
            alignas(16) unsigned char cur[0xC0];
            for (int curType : {93, 50}) {
                for (int d8 : {0, 2}) {
                    craftEvent(a, 0, d, rows[i].mangled); craftEvent(b, 0, d, rows[i].mangled);
                    at<void*>(a, 0x10) = pt.pedA;
                    at<void*>(b, 0x10) = pt.pedB;
                    fakeEventInit(cur, mkCtrl(curType, 10), false);
                    at<void*>(pt.intelA, 0x68 + 0x10) = cur;
                    at<void*>(pt.intelB, 0x68 + 0x10) = cur;
                    at<i32>(pt.intelA, 0xD8) = at<i32>(pt.intelB, 0xD8) = d8;
                    c.expectEq<int>(o(a), r(b), "StuckInAir priority");
                }
            }
        }
    }
}

void runAffects(dt::Ctx& c, const Row* rows, size_t n) {
    Dummies d; d.init();
    RefGuard rg; if (!rg.install(c)) return;
    ModelInfoGuard mg; mg.install(c);
    TimerGuard tg; tg.install(c); tg.set(1000000);
    using PedFn = bool (*)(void*, void*);
    // (event variant, ped mode) combos, all dummy-safe
    const int combos[][2] = {{0,1},{1,0},{2,0},{3,2},{1,3},{2,4},{3,1},{2,3}};
    alignas(16) unsigned char grpA[0x4A0], grpB[0x4A0];
    alignas(16) unsigned char curEv[0xC0], innerEv[0xC0];
    for (size_t i = 0; i < n; ++i) {
        PedFn o, r;
        if (!c.pair(rows[i].mangled, o, r)) return;
        alignas(16) unsigned char a[0xC0], b[0xC0];
        if (rows[i].kind == 0) { // AffectsPed
            for (auto& combo : combos) {
                // VehicleToSteal dereferences FindPlayerPed(-1)
                // (null here) when alive with a vehicle: dead only.
                if (contains(rows[i].mangled, "CEventVehicleToSteal") &&
                    combo[1] != 1)
                    continue;
                PedTwin pt; pt.init(d, combo[1]);
                craftEvent(a, combo[0], d, rows[i].mangled); craftEvent(b, combo[0], d, rows[i].mangled);
                void* innerA = nullptr; void* innerB = nullptr;
                if (isGroupEvent(rows[i].mangled)) {
                    innerA = fakeEventAlloc(mkCtrl(50, 10), true);
                    innerB = fakeEventAlloc(mkCtrl(50, 10), true);
                    at<void*>(a, 0x18) = innerA; at<void*>(b, 0x18) = innerB;
                }
                if (isScriptCmd(rows[i].mangled)) {
                    at<void*>(a, 0x18) = nullptr; at<void*>(b, 0x18) = nullptr;
                    at<u8>(a, 0x20) = at<u8>(b, 0x20) = 0;
                }
                std::srand(4242);
                bool va = o(a, pt.pedA);
                std::srand(4242);
                bool vb = r(b, pt.pedB);
                c.expectEq<int>(va, vb, rows[i].mangled);
                // event buffer mutation compared (inner ptr normalised)
                if (innerA) { at<void*>(a, 0x18) = nullptr; at<void*>(b, 0x18) = nullptr; }
                expectObj(c, a, b, 0x50, rows[i].mangled);
                if (innerA) { deleteFake(innerA); deleteFake(innerB); }
            }
        } else { // AffectsPedGroup
            for (int variant : {0, 1, 2, 3}) {
                for (int curType : {47, 50}) {
                    zero(grpA, sizeof grpA); zero(grpB, sizeof grpB);
                    PedTwin pt; pt.init(d, 0);
                    at<void*>(grpA, 0x50) = pt.pedA; // leader slot
                    at<void*>(grpB, 0x50) = pt.pedB;
                    fakeEventInit(innerEv, mkCtrl(curType, 10), false);
                    fakeEventInit(curEv, mkCtrl(47, 10), false);
                    at<void*>(curEv, 0x18) = innerEv;
                    at<void*>(grpA, 0x68) = curEv;
                    at<void*>(grpB, 0x68) = curEv;
                    craftEvent(a, variant, d, rows[i].mangled); craftEvent(b, variant, d, rows[i].mangled);
                    void* innerA = nullptr; void* innerB = nullptr;
                    if (isGroupEvent(rows[i].mangled)) {
                        Ctrl k = mkCtrl(50, 10);
                        k.affectsGroup = variant % 2;
                        innerA = fakeEventAlloc(k, true);
                        innerB = fakeEventAlloc(k, true);
                        at<void*>(a, 0x18) = innerA;
                        at<void*>(b, 0x18) = innerB;
                    }
                    if (isScriptCmd(rows[i].mangled)) {
                        at<void*>(a, 0x18) = nullptr;
                        at<void*>(b, 0x18) = nullptr;
                    }
                    std::srand(99);
                    bool va = o(a, grpA);
                    std::srand(99);
                    bool vb = r(b, grpB);
                    c.expectEq<int>(va, vb, rows[i].mangled);
                    if (innerA) { deleteFake(innerA); deleteFake(innerB); }
                }
            }
        }
    }
}


void runMisc(dt::Ctx& c, const Row* rows, size_t n) {
    Dummies d; d.init();
    RefGuard rg; if (!rg.install(c)) return;
    ModelInfoGuard mg; mg.install(c);
    TimerGuard tg; tg.install(c); tg.set(1000000);
    alignas(16) unsigned char a[0xC0], b[0xC0], other[0xC0];
    for (size_t i = 0; i < n; ++i) {
        const Row& row = rows[i];
        switch (row.kind) {
        case 0: { // TakesPriorityOver
            using Fn = bool (*)(void*, const void*);
            Fn o, r;
            if (!c.pair(row.mangled, o, r)) return;
            for (int variant : {0, 1, 2, 3}) {
                for (int otype : {0, 8, 9, 10, 32, 58, 66, 93, 999}) {
                    for (int oprio : {0, 50, 100}) {
                        craftEvent(a, variant, d, row.mangled); craftEvent(b, variant, d, row.mangled);
                        ctrl(a).priority = ctrl(b).priority = 50;
                        ctrl(a).type = ctrl(b).type = 999;
                        if (isGroupEvent(row.mangled)) {
                            at<void*>(a, 0x18) = d.type1;
                            at<void*>(b, 0x18) = d.type1;
                        }
                        if (isScriptCmd(row.mangled)) {
                            at<void*>(a, 0x18) = nullptr;
                            at<void*>(b, 0x18) = nullptr;
                            at<u8>(a, 0x20) = at<u8>(b, 0x20) = 0;
                        }
                        if (variant == 2 &&
                            contains(row.mangled, "CEventDamage")) {
                            // killed byte; +0x48 is a pointer slot
                            // (KnockOffBike vehicle) for other classes
                            at<u8>(a, 0x48) = at<u8>(b, 0x48) = 1;
                        }
                        Ctrl k = mkCtrl(otype, oprio);
                        k.source = d.type1;
                        fakeEventInit(other, k, false);
                        at<void*>(other, 0x18) = d.type3;
                        c.expectEq<int>(o(a, other), r(b, other), row.mangled);
                    }
                }
            }
            break;
        }
        case 1: { // GetSourceEntity
            using Fn = void* (*)(void*);
            Fn o, r;
            if (!c.pair(row.mangled, o, r)) return;
            for (int variant : {0, 1, 3}) {
                for (int driver : {0, 1}) {
                    craftEvent(a, variant, d, row.mangled); craftEvent(b, variant, d, row.mangled);
                    at<void*>(d.type1, 0x5A0) = driver ? (void*)d.ped : nullptr;
                    at<void*>(d.type3, 0x5A0) = driver ? (void*)d.ped : nullptr;
                    expectPtrEq(c, o(a), r(b), row.mangled);
                }
            }
            at<void*>(d.type1, 0x5A0) = nullptr;
            at<void*>(d.type3, 0x5A0) = nullptr;
            break;
        }
        case 2: { // GetLocalSoundLevel
            using Fn = float (*)(void*);
            Fn o, r;
            if (!c.pair(row.mangled, o, r)) return;
            for (int variant : {0, 1, 2}) {
                craftEvent(a, variant, d, row.mangled); craftEvent(b, variant, d, row.mangled);
                if (contains(row.mangled, "CEventGunShot")) {
                    at<u8>(a, 0x38) = at<u8>(b, 0x38) = 0;
                    c.expectF32(o(a), r(b), row.mangled);
                    at<u8>(a, 0x38) = at<u8>(b, 0x38) = 1;
                }
                c.expectF32(o(a), r(b), row.mangled);
            }
            break;
        }
        case 3: case 8: { // CanBeInterruptedBySameEvent / HasEditableResponse
            using Fn = bool (*)(void*);
            Fn o, r;
            if (!c.pair(row.mangled, o, r)) return;
            for (int variant : {0, 1, 2, 3}) {
                craftEvent(a, variant, d, row.mangled); craftEvent(b, variant, d, row.mangled);
                c.expectEq<int>(o(a), r(b), row.mangled);
            }
            break;
        }
        case 4: case 5: { // IsCriminalEvent / ReportCriminalEvent
            // Only non-criminal configurations: the RegisterCrime
            // path needs the wanted global (null in this process).
            if (row.kind == 4) {
                using Fn = bool (*)(void*);
                Fn o, r;
                if (!c.pair(row.mangled, o, r)) return;
                for (int variant : {1, 2, 3}) {
                    craftEvent(a, variant, d, row.mangled); craftEvent(b, variant, d, row.mangled);
                    ctrl(a).criminal = ctrl(b).criminal = 0;
                    at<void*>(d.type1, 0x5A0) = nullptr;
                    c.expectEq<int>(o(a), r(b), row.mangled);
                }
            } else {
                using Fn = void (*)(void*, void*);
                Fn o, r;
                if (!c.pair(row.mangled, o, r)) return;
                PedTwin pt; pt.init(d, 0);
                for (int variant : {1, 2}) {
                    craftEvent(a, variant, d, row.mangled); craftEvent(b, variant, d, row.mangled);
                    ctrl(a).criminal = ctrl(b).criminal = 0;
                    at<void*>(d.type1, 0x5A0) = nullptr;
                    o(a, pt.pedA); r(b, pt.pedB);
                    c.check(true, row.mangled);
                }
            }
            break;
        }
        case 6: { // IsValid
            using Fn = bool (*)(void*, void*);
            Fn o, r;
            if (!c.pair(row.mangled, o, r)) return;
            for (int mode : {0, 1}) {
                for (int accum : {0, 50, 150}) {
                    for (int pers : {0, 1}) {
                        PedTwin pt; pt.init(d, mode);
                        craftEvent(a, 1, d, row.mangled); craftEvent(b, 1, d, row.mangled);
                        ctrl(a).lifetime = ctrl(b).lifetime = 100;
                        at<i32>(a, 8) = at<i32>(b, 8) = accum;
                        at<u8>(a, 0x0C) = at<u8>(b, 0x0C) = (u8)pers;
                        c.expectEq<int>(o(a, pt.pedA), r(b, pt.pedB), row.mangled);
                        c.expectEq<int>(o(a, nullptr), r(b, nullptr), row.mangled);
                    }
                }
            }
            break;
        }
        case 7: { // DoInformVehicleOccupants
            using Fn = bool (*)(void*, void*);
            Fn o, r;
            if (!c.pair(row.mangled, o, r)) return;
            for (int variant : {0, 2}) {
                for (int mode : {0, 3}) {
                    PedTwin pt; pt.init(d, mode);
                    craftEvent(a, variant, d, row.mangled); craftEvent(b, variant, d, row.mangled);
                    c.expectEq<int>(o(a, pt.pedA), r(b, pt.pedB), row.mangled);
                }
            }
            break;
        }
        case 9: { // IsHeadOnCollision
            using Fn = bool (*)(void*, const void*);
            Fn o, r;
            if (!c.pair(row.mangled, o, r)) return;
            PedTwin pt; pt.init(d, 0);
            const float normals[][3] = {{0,-1,0},{0,1,0},{1,0,0},{0,0,1}};
            for (auto& nrm : normals) {
                craftEvent(a, 1, d, row.mangled); craftEvent(b, 1, d, row.mangled);
                at<Vec>(a, 0x20) = at<Vec>(b, 0x20) = Vec{nrm[0], nrm[1], nrm[2]};
                c.expectEq<int>(o(a, pt.pedA), r(b, pt.pedB), row.mangled);
            }
            break;
        }
        case 10: { // CanTreatBuildingAsObject (static)
            using Fn = bool (*)(const void*);
            Fn o, r;
            if (!c.pair(row.mangled, o, r)) return;
            alignas(16) unsigned char bld[0x1000];
            makeDummy(bld, 1);
            for (int flag : {0, 0x40}) {
                at<u16>(bld, 0x2A) = (u16)flag;
                c.expectEq<int>(o(bld), r(bld), row.mangled);
            }
            at<u16>(bld, 0x2A) = 0;
            const float exts[][6] = {
                {-2,-3,-1, 2,3,1}, {0,0,0, 0.001f,3,1},
                {0,0,0, 2,0.001f,1}, {0,0,0, 2,3,0.001f},
                {-10,-10,-10, 10,10,10}};
            for (auto& e : exts) {
                std::memcpy(g_bounds, e, sizeof g_bounds);
                std::memcpy(g_colModel, g_bounds, sizeof g_bounds);
                c.expectEq<int>(o(bld), r(bld), row.mangled);
            }
            float def[6] = {-2,-3,-1, 2,3,1};
            std::memcpy(g_bounds, def, sizeof def);
            std::memcpy(g_colModel, g_bounds, sizeof g_bounds);
            break;
        }
        case 11: { // IsEffectActive (static)
            using Fn = bool (*)(const void*, const void*);
            Fn o, r;
            if (!c.pair(row.mangled, o, r)) return;
            alignas(16) unsigned char effect[0x40];
            for (int count : {0, 1, 2}) {
                for (int etype : {0, 3}) {
                    zero(effect, sizeof effect);
                    at<u8>(effect, 0x0C) = (u8)etype;
                    at<u8>(g_modelInfo, 0x27) = (u8)count;
                    at<i16>(g_modelInfo, 0x28) = 0;
                    c.expectEq<int>(o(d.type1, effect), r(d.type1, effect),
                                    row.mangled);
                }
            }
            at<u8>(g_modelInfo, 0x27) = 0;
            break;
        }
        case 12: { // IsSameEventForAI
            using Fn = bool (*)(void*, void*);
            Fn o, r;
            if (!c.pair(row.mangled, o, r)) return;
            alignas(16) unsigned char oa[0xC0], ob[0xC0];
            for (int variant : {0, 2, 3}) {
                craftEvent(a, variant, d, row.mangled); craftEvent(b, variant, d, row.mangled);
                craftEvent(oa, variant, d, row.mangled); craftEvent(ob, variant, d, row.mangled);
                c.expectEq<int>(o(a, oa), r(b, ob), row.mangled);
                at<i32>(oa, 0x24) = at<i32>(ob, 0x24) = 99;
                c.expectEq<int>(o(a, oa), r(b, ob), row.mangled);
            }
            break;
        }
        case 13: { // ProcessDamage (no instant-kill: RemoveBodyPart
                   // needs a real ped clump)
            using Fn = void (*)(void*, void*);
            Fn o, r;
            if (!c.pair(row.mangled, o, r)) return;
            for (int killed : {0, 1}) {
                for (float hl : {0.f, 10.f, 200.f}) {
                    PedTwin pt; pt.init(d, 0);
                    craftEvent(a, 2, d, row.mangled); craftEvent(b, 2, d, row.mangled);
                    at<u8>(a, 0x48) = at<u8>(b, 0x48) = (u8)killed;
                    at<u8>(a, 0x49) = at<u8>(b, 0x49) = 0;
                    at<float>(a, 0x40) = at<float>(b, 0x40) = hl;
                    o(a, pt.pedA); r(b, pt.pedB);
                    c.expectF32(atc<float>(pt.pedA, 0x6AC),
                                atc<float>(pt.pedB, 0x6AC), "ProcessDamage health");
                    c.expectF32(atc<float>(pt.pedA, 0x6B4),
                                atc<float>(pt.pedB, 0x6B4), "ProcessDamage armour");
                    c.expectEq<i32>(atc<i32>(pt.pedA, 0x54C),
                                    atc<i32>(pt.pedB, 0x54C), "ProcessDamage state");
                    expectObj(c, a, b, 0x50, row.mangled);
                }
            }
            break;
        }
        case 14: case 15: { // ComputeBodyPartToRemove / ComputeHeadShot
            using Fn = bool (*)(void*, void*);
            Fn o, r;
            if (!c.pair(row.mangled, o, r)) return;
            for (int weapon = 0; weapon <= 60; weapon += 3) {
                for (int instant : {0, 1}) {
                    for (int zone : {0, 3, 9}) {
                        craftEvent(a, 2, d, row.mangled); craftEvent(b, 2, d, row.mangled);
                        at<i32>(a, 0x24) = at<i32>(b, 0x24) = weapon;
                        at<i32>(a, 0x28) = at<i32>(b, 0x28) = zone;
                        at<u8>(a, 0x49) = at<u8>(b, 0x49) = (u8)instant;
                        i32 outA = -777, outB = -777;
                        bool outBoolA = false, outBoolB = true;
                        std::srand(31337);
                        bool va = row.kind == 14 ? o(a, &outA) : o(a, &outBoolA);
                        std::srand(31337);
                        bool vb = row.kind == 14 ? r(b, &outB) : r(b, &outBoolB);
                        c.expectEq<int>(va, vb, row.mangled);
                        if (row.kind == 14)
                            c.expectEq<i32>(outA, outB, row.mangled);
                        else
                            c.expectEq<int>(outBoolA, outBoolB, row.mangled);
                    }
                }
            }
            break;
        }
        case 16: case 17: { // From / operator=
            using Fn = void* (*)(void*, const void*);
            Fn o, r;
            if (!c.pair(row.mangled, o, r)) return;
            // CEventDamage::From is void (r5 misc_2_5 return
            // orig=1 rev=0 = garbage register); only compare
            // the resulting object for it.
            const bool voidFrom =
                contains(row.mangled, "CEventDamage4From");
            alignas(16) unsigned char src[0xC0];
            for (int variant : {0, 1}) {
                craftEvent(src, variant, d, row.mangled);
                if (variant == 1) {
                    at<i32>(src, 0x24) = 25;
                    at<i32>(src, 0x28) = 3;
                }
                sent(a, 0xC0); sent(b, 0xC0);
                void* ra = o(a, src);
                void* rb = r(b, src);
                if (!voidFrom)
                    c.expectEq<int>(ra == (void*)a, rb == (void*)b,
                                    row.mangled);
                expectObj(c, a, b, row.size, row.mangled);
            }
            break;
        }
        case 18: { // BaseEventTakesPriorityOverBaseEvent
            using Fn = bool (*)(void*, const void*);
            Fn o, r;
            if (!c.pair(row.mangled, o, r)) return;
            alignas(16) unsigned char oa[0xC0], ob[0xC0];
            for (int otype : {9, 50, 999}) {
                for (int oprio : {0, 50, 100}) {
                    craftEvent(a, 1, d, row.mangled); craftEvent(b, 1, d, row.mangled);
                    craftEvent(oa, 1, d, row.mangled); craftEvent(ob, 1, d, row.mangled);
                    void* ia = fakeEventAlloc(mkCtrl(50, 50), true);
                    void* ib = fakeEventAlloc(mkCtrl(50, 50), true);
                    void* ja = fakeEventAlloc(mkCtrl(otype, oprio), true);
                    void* jb = fakeEventAlloc(mkCtrl(otype, oprio), true);
                    at<void*>(a, 0x18) = ia; at<void*>(b, 0x18) = ib;
                    at<void*>(oa, 0x18) = ja; at<void*>(ob, 0x18) = jb;
                    c.expectEq<int>(o(a, oa), r(b, ob), row.mangled);
                    deleteFake(ia); deleteFake(ib);
                    deleteFake(ja); deleteFake(jb);
                }
            }
            break;
        }
        case 19: { // CloneScriptTask
            using Fn = void* (*)(void*);
            Fn o, r;
            if (!c.pair(row.mangled, o, r)) return;
            craftEvent(a, 0, d, row.mangled); craftEvent(b, 0, d, row.mangled);
            at<void*>(a, 0x18) = nullptr; at<void*>(b, 0x18) = nullptr;
            c.check(o(a) == nullptr && r(b) == nullptr, "CloneScriptTask null");
            alignas(16) unsigned char task[0x30];
            fakeTaskInit(task, 401, false);
            at<void*>(a, 0x18) = task; at<void*>(b, 0x18) = task;
            int clo0 = g_taskClones;
            void* ca = o(a); int cloA = g_taskClones - clo0;
            clo0 = g_taskClones;
            void* cb = r(b);
            c.expectEq<int>(cloA, g_taskClones - clo0, "CloneScriptTask clones");
            c.expectEq<int>(ca ? atc<i32>(ca, 0x20) : -1,
                            cb ? atc<i32>(cb, 0x20) : -1, "CloneScriptTask type");
            if (ca) deleteFake(ca);
            if (cb) deleteFake(cb);
            break;
        }
        default:
            c.check(false, "misc kind");
            return;
        }
    }
}


void runCtors(dt::Ctx& c, const Row* rows, size_t n) {
    Dummies d; d.init();
    RefGuard rg; if (!rg.install(c)) return;
    ModelInfoGuard mg; mg.install(c);
    alignas(16) unsigned char a[0xC0], b[0xC0], src[0xC0];
    const Vec v1{1.f, 2.f, 3.f}, v2{-4.f, 5.f, -6.f};
    for (size_t i = 0; i < n; ++i) {
        const Row& row = rows[i];
        if (row.kind == 50) { // D1/D2
            using Fn = void (*)(void*);
            Fn o, r;
            if (!c.pair(row.mangled, o, r)) return;
            for (int variant : {0, 1}) {
                if (variant == 0 && unguardedCtor(row.mangled)) continue;
                craftEvent(a, variant, d, row.mangled); craftEvent(b, variant, d, row.mangled);
                void* innerA = nullptr; void* innerB = nullptr;
                void* taskA = nullptr; void* taskB = nullptr;
                if (isGroupEvent(row.mangled) && variant == 1) {
                    innerA = fakeEventAlloc(mkCtrl(50, 10), true);
                    innerB = fakeEventAlloc(mkCtrl(50, 10), true);
                    at<void*>(a, 0x18) = innerA; at<void*>(b, 0x18) = innerB;
                }
                if (isScriptCmd(row.mangled) && variant == 1) {
                    taskA = fakeTaskAlloc(200, true);
                    taskB = fakeTaskAlloc(200, true);
                    at<void*>(a, 0x18) = taskA; at<void*>(b, 0x18) = taskB;
                }
                int ed0 = g_evDeletes, td0 = g_taskDeletes;
                o(a);
                int edA = g_evDeletes - ed0, tdA = g_taskDeletes - td0;
                ed0 = g_evDeletes; td0 = g_taskDeletes;
                r(b);
                c.expectEq<int>(edA, g_evDeletes - ed0, row.mangled);
                c.expectEq<int>(tdA, g_taskDeletes - td0, row.mangled);
                if (innerA) { at<void*>(a, 0x18) = nullptr; at<void*>(b, 0x18) = nullptr; }
                if (taskA) { at<void*>(a, 0x18) = nullptr; at<void*>(b, 0x18) = nullptr; }
                expectObj(c, a, b, row.size, row.mangled);
            }
            continue;
        }
        // constructors: sentinel buffers, identical args
        for (int pass = 0; pass < 2; ++pass) {
            bool nullPtrs = pass == 1;
            if (nullPtrs && unguardedCtor(row.mangled)) continue;
            if (nullPtrs && row.kind != 1 && row.kind != 7 && row.kind != 8 &&
                row.kind != 19 && row.kind != 20 && row.kind != 21 &&
                row.kind != 25 && row.kind != 27 && row.kind != 29 &&
                row.kind != 9 && row.kind != 6 && row.kind != 10 &&
                row.kind != 11 && row.kind != 12 && row.kind != 16 &&
                row.kind != 17 && row.kind != 5)
                continue;
            sent(a, sizeof a); sent(b, sizeof b);
            void* p1 = nullPtrs ? nullptr : (void*)d.type1;
            void* p2 = nullPtrs ? nullptr : (void*)d.type1;
            void* innerA = nullptr; void* innerB = nullptr;
            void* taskA = nullptr; void* taskB = nullptr;
            auto call = [&](void* fn, void* buf, void* inner, void* task) {
                switch (row.kind) {
                case 0: ((void (*)(void*))fn)(buf); break;
                case 1: ((void (*)(void*, void*))fn)(buf, p1); break;
                case 2: ((void (*)(void*, bool))fn)(buf, true); break;
                case 3: ((void (*)(void*, float))fn)(buf, 2.5f); break;
                case 4: ((void (*)(void*, bool, int))fn)(buf, true, 7); break;
                case 5: ((void (*)(void*, bool, void*))fn)(buf, true, p1); break;
                case 6: ((void (*)(void*, void*, bool, int))fn)(buf, p1, true, 3); break;
                case 7: ((void (*)(void*, void*, void*))fn)(buf, p1, p2); break;
                case 8: ((void (*)(void*, const void*, const void*, bool))fn)(buf, p1, p2, true); break;
                case 9: ((void (*)(void*, void*, void*, unsigned char))fn)(buf, p1, p2, 1); break;
                case 10: ((void (*)(void*, int, void*))fn)(buf, 5, p1); break;
                case 11: ((void (*)(void*, void*, int))fn)(buf, p1, 4); break;
                case 12: ((void (*)(void*, void*, float))fn)(buf, p1, 9.5f); break;
                case 13: ((void (*)(void*, const Vec*))fn)(buf, &v1); break;
                case 14: ((void (*)(void*, const Vec*, float, int))fn)(buf, &v1, 3.5f, 2); break;
                case 15: ((void (*)(void*, const Vec*, const Vec*))fn)(buf, &v1, &v2); break;
                case 16: ((void (*)(void*, void*, const Vec*, int))fn)(buf, p1, &v1, 6); break;
                case 17: ((void (*)(void*, const void*, const void*, int))fn)(buf, p1, p2, 25); break;
                case 18: ((void (*)(void*, int, void*, bool))fn)(buf, 7, task, false); break;
                case 19: ((void (*)(void*, void*, void*))fn)(buf, p1, inner); break;
                case 20: ((void (*)(void*, void*, Vec, Vec, bool))fn)(buf, p1, v1, v2, false); break;
                case 21: ((void (*)(void*, void*, const Vec*, const Vec*, bool))fn)(buf, p1, &v1, &v2, true); break;
                case 22: ((void (*)(void*, unsigned short, float, const void*, const Vec*, const Vec*, int, unsigned short))fn)(buf, 3, 1.5f, p1, &v1, &v2, 4, 1); break;
                case 23: ((void (*)(void*, unsigned short, float, const void*, const Vec*, const Vec*, int, int))fn)(buf, 3, 1.5f, p1, &v1, &v2, 4, 5); break;
                case 24: ((void (*)(void*, unsigned short, float, const void*, const Vec*, const Vec*, int))fn)(buf, 3, 1.5f, p1, &v1, &v2, 4); break;
                case 25: ((void (*)(void*, void*, unsigned int, int, int, unsigned char, bool, bool))fn)(buf, p1, 12345u, 25, 3, 1, true, false); break;
                case 26: case 28: {
                    craftEvent(src, 1, d, row.mangled);
                    at<i32>(src, 0x24) = 25;
                    at<i32>(src, 0x28) = 3;
                    ((void (*)(void*, const void*))fn)(buf, src);
                    break;
                }
                case 27: ((void (*)(void*, void*, const Vec*, const Vec*, float, float, int, signed char, int, void*, bool, bool))fn)(buf, p1, &v1, &v2, 1.5f, 2.5f, 3, 1, 4, p2, true, false); break;
                case 29: ((void (*)(void*, void*, void*, int))fn)(buf, p1, p2, 25); break;
                default: break;
                }
            };
            void* fo = c.orig<void*>(row.mangled);
            void* fr = c.rev<void*>(row.mangled);
            if (!fo || !fr) { c.check(false, row.mangled); return; }
            if (row.kind == 19) {
                innerA = fakeEventAlloc(mkCtrl(50, 10), true);
                innerB = fakeEventAlloc(mkCtrl(50, 10), true);
            }
            if (row.kind == 18) {
                taskA = fakeTaskAlloc(200, true);
                taskB = fakeTaskAlloc(200, true);
            }
            call(fo, a, innerA, taskA);
            call(fr, b, innerB, taskB);
            if (innerA) { at<void*>(a, 0x18) = nullptr; at<void*>(b, 0x18) = nullptr; }
            if (taskA) { at<void*>(a, 0x18) = nullptr; at<void*>(b, 0x18) = nullptr; }
            expectObj(c, a, b, row.size, row.mangled);
            if (innerA) { deleteFake(innerA); deleteFake(innerB); }
            if (taskA) { deleteFake(taskA); deleteFake(taskB); }
        }
    }
}

void runClone(dt::Ctx& c, const Row* rows, size_t n) {
    Dummies d; d.init();
    RefGuard rg; if (!rg.install(c)) return;
    ModelInfoGuard mg; mg.install(c);
    PoolGuard pg;
    if (!pg.install(c)) return;
    using Fn = void* (*)(void*);
    alignas(16) unsigned char a[0xC0], b[0xC0];
    for (size_t i = 0; i < n; ++i) {
        const Row& row = rows[i];
        Fn o, r;
        if (!c.pair(row.mangled, o, r)) return;
        pg.po.init(16, 0); pg.pr.init(16, 0);
        // Normalise allocator padding: orig ctors leave some
        // padding bytes as the 0x5A pool pattern while rev
        // zeroes them (r4 clone 8 fails, first diff @18
        // orig=5a rev=00).  Zero storage on both sides so only
        // fields a ctor actually writes are compared.
        zero(pg.po.storage, sizeof pg.po.storage);
        zero(pg.pr.storage, sizeof pg.pr.storage);
        for (int variant : {1, 0}) {
            if (variant == 0 && unguardedCtor(row.mangled)) continue;
            if (variant == 0 && isGroupEvent(row.mangled)) continue;
            craftEvent(a, variant, d, row.mangled); craftEvent(b, variant, d, row.mangled);
            void* innerA = nullptr; void* innerB = nullptr;
            void* taskA = nullptr; void* taskB = nullptr;
            if (isGroupEvent(row.mangled)) {
                innerA = fakeEventAlloc(mkCtrl(50, 10), true);
                innerB = fakeEventAlloc(mkCtrl(50, 10), true);
                at<void*>(a, 0x18) = innerA; at<void*>(b, 0x18) = innerB;
            }
            if (isScriptCmd(row.mangled)) {
                taskA = fakeTaskAlloc(200, true);
                taskB = fakeTaskAlloc(200, true);
                at<void*>(a, 0x18) = taskA; at<void*>(b, 0x18) = taskB;
                at<i32>(a, 0x10) = at<i32>(b, 0x10) = 7;
                at<u8>(a, 0x20) = at<u8>(b, 0x20) = 0;
            }
            int ed0 = g_evDeletes, td0 = g_taskDeletes;
            void* ca = o(a);
            int edA = g_evDeletes - ed0, tdA = g_taskDeletes - td0;
            ed0 = g_evDeletes; td0 = g_taskDeletes;
            void* cb = r(b);
            c.expectEq<int>(edA, g_evDeletes - ed0, row.mangled);
            c.expectEq<int>(tdA, g_taskDeletes - td0, row.mangled);
            c.check((ca == nullptr) == (cb == nullptr), row.mangled);
            if (ca && cb) {
                c.expectEq<i64>((char*)ca - (char*)pg.po.storage,
                                (char*)cb - (char*)pg.pr.storage, row.mangled);
                alignas(16) unsigned char xa[0x58], xb[0x58];
                std::memcpy(xa, ca, 0x58); std::memcpy(xb, cb, 0x58);
                if (isGroupEvent(row.mangled) || isScriptCmd(row.mangled)) {
                    at<void*>(xa, 0x18) = nullptr;
                    at<void*>(xb, 0x18) = nullptr;
                }
                expectObj(c, xa, xb, row.size, row.mangled); // tail past size = pool pattern (r3)
            }
            pg.compare(c, row.mangled);
            if (ca) deleteFake(ca);
            if (cb) deleteFake(cb);
            pg.compare(c, row.mangled);
            if (innerA) { deleteFake(innerA); deleteFake(innerB); }
            if (taskA) { deleteFake(taskA); deleteFake(taskB); }
        }
    }
}

void runD0(dt::Ctx& c, const Row* rows, size_t n) {
    Dummies d; d.init();
    RefGuard rg; if (!rg.install(c)) return;
    ModelInfoGuard mg; mg.install(c);
    PoolGuard pg;
    if (!pg.install(c)) return;
    using Fn = void (*)(void*);
    for (size_t i = 0; i < n; ++i) {
        const Row& row = rows[i];
        Fn o, r;
        if (!c.pair(row.mangled, o, r)) return;
        for (int variant : {1, 0}) {
            if (variant == 0 && unguardedCtor(row.mangled)) continue;
            // object lives in pool slot 0 on both sides
            pg.po.init(16, 0); pg.pr.init(16, 0);
            void* sa = pg.po.storage; void* sb = pg.pr.storage;
            craftEvent(sa, variant, d, row.mangled); craftEvent(sb, variant, d, row.mangled);
            void* innerA = nullptr; void* innerB = nullptr;
            void* taskA = nullptr; void* taskB = nullptr;
            if (isGroupEvent(row.mangled) && variant == 1) {
                innerA = fakeEventAlloc(mkCtrl(50, 10), true);
                innerB = fakeEventAlloc(mkCtrl(50, 10), true);
                at<void*>(sa, 0x18) = innerA; at<void*>(sb, 0x18) = innerB;
            }
            if (isScriptCmd(row.mangled) && variant == 1) {
                taskA = fakeTaskAlloc(200, true);
                taskB = fakeTaskAlloc(200, true);
                at<void*>(sa, 0x18) = taskA; at<void*>(sb, 0x18) = taskB;
            }
            pg.po.flags[0] = pg.pr.flags[0] = 0; // occupied
            int ed0 = g_evDeletes, td0 = g_taskDeletes;
            o(sa);
            int edA = g_evDeletes - ed0, tdA = g_taskDeletes - td0;
            ed0 = g_evDeletes; td0 = g_taskDeletes;
            r(sb);
            c.expectEq<int>(edA, g_evDeletes - ed0, row.mangled);
            c.expectEq<int>(tdA, g_taskDeletes - td0, row.mangled);
            if (innerA) { at<void*>(sa, 0x18) = nullptr; at<void*>(sb, 0x18) = nullptr; }
            if (taskA) { at<void*>(sa, 0x18) = nullptr; at<void*>(sb, 0x18) = nullptr; }
            expectObj(c, sa, sb, row.size, row.mangled);
            pg.compare(c, row.mangled);
        }
    }
}

void case_calculator(dt::Ctx& c) {
    Dummies d; d.init();
    RefGuard rg; if (!rg.install(c)) return;
    TimerGuard tg; tg.install(c); tg.set(1000000);
    alignas(16) unsigned char ca[0x18], cb[0x18];
    // ctor C1/C2 + D1/D2
    using CtorFn = void (*)(void*, const void*, float, int, int, bool);
    for (const char* m :
         {"_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb",
          "_ZN28CPedDamageResponseCalculatorC2EPK7CEntityf11eWeaponType14ePedPieceTypesb"}) {
        CtorFn o, r;
        if (!c.pair(m, o, r)) return;
        sent(ca, sizeof ca); sent(cb, sizeof cb);
        o(ca, d.type1, 25.f, 25, 3, true);
        r(cb, d.type1, 25.f, 25, 3, true);
        c.expectMem(ca, cb, 0x18, m);
        sent(ca, sizeof ca); sent(cb, sizeof cb);
        o(ca, nullptr, 0.f, 0, 0, false);
        r(cb, nullptr, 0.f, 0, 0, false);
        c.expectMem(ca, cb, 0x18, m);
    }
    using VoidFn = void (*)(void*);
    for (const char* m : {"_ZN28CPedDamageResponseCalculatorD1Ev",
                          "_ZN28CPedDamageResponseCalculatorD2Ev"}) {
        VoidFn o, r;
        if (!c.pair(m, o, r)) return;
        sent(ca, sizeof ca); sent(cb, sizeof cb);
        o(ca); r(cb);
        c.expectMem(ca, cb, 0x18, m);
    }
    auto mkCalc = [&](void* buf, const void* inflictor, float raw,
                      int weapon, int zone, bool jumped) {
        zero(buf, 0x18);
        at<const void*>(buf, 0) = inflictor;
        at<float>(buf, 8) = raw;
        at<i32>(buf, 0x0C) = zone;
        at<i32>(buf, 0x10) = weapon;
        at<u8>(buf, 0x14) = jumped ? 1 : 0;
    };
    struct Resp { float health, armour; u8 killed, instant, calc, affects; };
    auto expectResp = [&](const Resp& x, const Resp& y, const char* w) {
        c.expectF32(x.health, y.health, w);
        c.expectF32(x.armour, y.armour, w);
        c.expectEq<int>(x.killed, y.killed, w);
        c.expectEq<int>(x.instant, y.instant, w);
        c.expectEq<int>(x.calc, y.calc, w);
        c.expectEq<int>(x.affects, y.affects, w);
    };
    // AccountForPedDamageStats / Armour
    {
        using Fn = void (*)(void*, void*, void*);
        Fn oS, rS, oA, rA;
        if (!c.pair("_ZN28CPedDamageResponseCalculator24AccountForPedDamageStatsEP4CPedR18CPedDamageResponse", oS, rS)) return;
        if (!c.pair("_ZN28CPedDamageResponseCalculator19AccountForPedArmourEP4CPedR18CPedDamageResponse", oA, rA)) return;
        for (int mode : {0, 2}) {
            for (float raw : {0.f, 10.f, 100.f}) {
                PedTwin pt; pt.init(d, mode);
                Resp ra{}, rb{};
                mkCalc(ca, nullptr, raw, 25, 3, false);
                mkCalc(cb, nullptr, raw, 25, 3, false);
                oS(ca, pt.pedA, &ra); rS(cb, pt.pedB, &rb);
                c.expectF32(atc<float>(ca, 8), atc<float>(cb, 8),
                            "AccountForPedDamageStats raw");
                expectResp(ra, rb, "AccountForPedDamageStats resp");
            }
        }
        for (float armour : {0.f, 5.f, 50.f}) {
            for (int weapon : {25, 53, 54}) {
                PedTwin pt; pt.init(d, 0);
                at<float>(pt.pedA, 0x6B4) = at<float>(pt.pedB, 0x6B4) = armour;
                Resp ra{}, rb{};
                ra.health = rb.health = 30.f;
                mkCalc(ca, d.type1, 30.f, weapon, 3, false);
                mkCalc(cb, d.type1, 30.f, weapon, 3, false);
                oA(ca, pt.pedA, &ra); rA(cb, pt.pedB, &rb);
                expectResp(ra, rb, "AccountForPedArmour");
                c.expectF32(atc<float>(pt.pedA, 0x6B4),
                            atc<float>(pt.pedB, 0x6B4), "AccountForPedArmour ped");
            }
        }
    }
    // ComputeWillForceDeath / IsBleedingWeapon / AdjustPedDamage
    {
        using Fn = bool (*)(void*, void*, void*);
        Fn oF, rF;
        if (!c.pair("_ZN28CPedDamageResponseCalculator21ComputeWillForceDeathEP4CPedR18CPedDamageResponse", oF, rF)) return;
        for (int weapon : {0, 4, 8, 22, 25, 37, 51, 53, 54}) {
            for (int zone : {0, 3, 9}) {
                for (int mode : {0, 3}) {
                    PedTwin pt; pt.init(d, mode);
                    Resp ra{}, rb{};
                    ra.health = rb.health = 30.f;
                    mkCalc(ca, d.type3, 30.f, weapon, zone, false);
                    mkCalc(cb, d.type3, 30.f, weapon, zone, false);
                    std::srand(777);
                    bool va = oF(ca, pt.pedA, &ra);
                    std::srand(777);
                    bool vb = rF(cb, pt.pedB, &rb);
                    c.expectEq<int>(va, vb, "ComputeWillForceDeath");
                    expectResp(ra, rb, "ComputeWillForceDeath resp");
                }
            }
        }
        using BleedFn = bool (*)(void*, void*);
        BleedFn oB, rB;
        if (!c.pair("_ZN28CPedDamageResponseCalculator16IsBleedingWeaponEP4CPed", oB, rB)) return;
        for (int weapon = 0; weapon <= 60; weapon += 2) {
            PedTwin pt; pt.init(d, 0);
            mkCalc(ca, nullptr, 10.f, weapon, 3, false);
            mkCalc(cb, nullptr, 10.f, weapon, 3, false);
            c.expectEq<int>(oB(ca, pt.pedA), rB(cb, pt.pedB), "IsBleedingWeapon");
        }
        using AdjFn = void (*)(void*, void*);
        AdjFn oAdj, rAdj;
        if (!c.pair("_ZN28CPedDamageResponseCalculator15AdjustPedDamageEP4CPed", oAdj, rAdj)) return;
        for (int weapon : {0, 25, 51}) {
            for (int mode : {0, 2}) {
                PedTwin pt; pt.init(d, mode);
                mkCalc(ca, d.type3, 40.f, weapon, 3, false);
                mkCalc(cb, d.type3, 40.f, weapon, 3, false);
                oAdj(ca, pt.pedA); rAdj(cb, pt.pedB);
                c.expectF32(atc<float>(ca, 8), atc<float>(cb, 8),
                            "AdjustPedDamage raw");
            }
        }
    }
    // ComputeWillKillPed / ComputeDamageResponse (speak=false)
    {
        using Fn = void (*)(void*, void*, void*, bool);
        Fn oK, rK, oD, rD;
        if (!c.pair("_ZN28CPedDamageResponseCalculator18ComputeWillKillPedEP4CPedR18CPedDamageResponseb", oK, rK)) return;
        if (!c.pair("_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb", oD, rD)) return;
        for (float raw : {0.f, 10.f, 60.f, 200.f}) {
            for (int weapon : {4, 25, 54}) {
                PedTwin pt; pt.init(d, 0);
                Resp ra{}, rb{};
                ra.health = rb.health = raw;
                mkCalc(ca, d.type3, raw, weapon, 3, false);
                mkCalc(cb, d.type3, raw, weapon, 3, false);
                std::srand(555);
                oK(ca, pt.pedA, &ra, false);
                std::srand(555);
                rK(cb, pt.pedB, &rb, false);
                expectResp(ra, rb, "ComputeWillKillPed");
                PedTwin pt2; pt2.init(d, 0);
                Resp rc{}, rd{};
                mkCalc(ca, d.type1, raw, weapon, 3, false);
                mkCalc(cb, d.type1, raw, weapon, 3, false);
                std::srand(555);
                oD(ca, pt2.pedA, &rc, false);
                std::srand(555);
                rD(cb, pt2.pedB, &rd, false);
                expectResp(rc, rd, "ComputeDamageResponse");
                c.expectF32(atc<float>(pt2.pedA, 0x6AC),
                            atc<float>(pt2.pedB, 0x6AC),
                            "ComputeDamageResponse health");
                c.expectF32(atc<float>(ca, 8), atc<float>(cb, 8),
                            "ComputeDamageResponse raw");
            }
        }
        // already-calculated response: early return
        PedTwin pt; pt.init(d, 0);
        Resp ra{}, rb{};
        ra.calc = rb.calc = 1;
        ra.health = rb.health = 12.f;
        mkCalc(ca, nullptr, 10.f, 25, 3, false);
        mkCalc(cb, nullptr, 10.f, 25, 3, false);
        oD(ca, pt.pedA, &ra, false);
        rD(cb, pt.pedB, &rb, false);
        expectResp(ra, rb, "ComputeDamageResponse calculated");
    }
    // CEventSource::ComputeEventSourceType
    {
        using Fn = int (*)(const void*, const void*);
        Fn o, r;
        if (!c.pair("_ZN12CEventSource22ComputeEventSourceTypeERK6CEventRK4CPed", o, r)) return;
        alignas(16) unsigned char e[0xC0];
        PedTwin pt; pt.init(d, 0);
        for (int srcMode = 0; srcMode < 4; ++srcMode) {
            Ctrl k = mkCtrl(50, 10);
            k.source = srcMode == 0 ? nullptr
                     : srcMode == 1 ? (void*)d.type1
                     : srcMode == 2 ? (void*)d.type3 : (void*)pt.pedA;
            fakeEventInit(e, k, false);
            if (srcMode == 3) at<i32>(pt.pedA, 0x720) = 0; // player source
            c.expectEq<int>(o(e, pt.pedA), r(e, pt.pedA),
                            "ComputeEventSourceType");
            if (srcMode == 3) at<i32>(pt.pedA, 0x720) = 2;
        }
    }
}
} // namespace

DT_TEST(events, events_base_pool_editable,
    "_ZN6CEventC2Ev",
    "_ZN6CEventD1Ev",
    "_ZN6CEventD2Ev",
    "_ZN6CEventnwEm",
    "_ZN6CEventdlEPv",
    "_ZNK6CEvent13GetSoundLevelEPK7CEntityRK7CVector",
    "_ZN6CEvent23CalcSoundLevelIncrementEff",
    "_ZN22CEventEditableResponseC2Ev",
    "_ZN22CEventEditableResponseD1Ev",
    "_ZN22CEventEditableResponseD2Ev",
    "_ZNK22CEventEditableResponse5CloneEv",
    "_ZNK22CEventEditableResponse19HasEditableResponseEv",
    "_ZNK22CEventEditableResponse11WillRespondEv",
    "_ZNK22CEventEditableResponse11InformGroupEP4CPed",
    "_ZNK22CEventEditableResponse22InformRespectedFriendsEP4CPed",
    "_ZNK22CEventEditableResponse22InformVehicleOccupantsEP4CPed",
    "_ZNK22CEventEditableResponse13TriggerLookAtEP4CPed",
    "_ZN22CEventEditableResponse23ComputeResponseTaskTypeEP9CPedGroup",
    "_ZN22CEventEditableResponse23ComputeResponseTaskTypeEP4CPedb") { case_base(c); }

DT_TEST(events, events_group,
    "_ZN11CEventGroupC1EP4CPed",
    "_ZN11CEventGroupC2EP4CPed",
    "_ZN11CEventGroupD1Ev",
    "_ZN11CEventGroupD2Ev",
    "_ZN11CEventGroup5FlushEb",
    "_ZN11CEventGroupD0Ev",
    "_ZN11CEventGroup3AddER6CEventb",
    "_ZN11CEventGroup6RemoveEP6CEvent",
    "_ZNK11CEventGroup14HasEventOfTypeEPK6CEvent",
    "_ZNK11CEventGroup14GetEventOfTypeEi",
    "_ZNK11CEventGroup8HasEventEPK6CEvent",
    "_ZN11CEventGroup10TickEventsEv",
    "_ZN11CEventGroup10ReorganiseEv",
    "_ZN11CEventGroup19RemoveInvalidEventsEb",
    "_ZNK11CEventGroup23GetHighestPriorityEventEv",
    "_ZNK11CEventGroup26HasScriptCommandOfTaskTypeEi") { case_group(c); }

DT_TEST(events, events_handler_history_1,
        "_ZN20CEventHandlerHistoryD1Ev",
        "_ZN20CEventHandlerHistoryD2Ev",
        "_ZN20CEventHandlerHistory5FlushEv",
        "_ZN20CEventHandlerHistory14ClearAllEventsEv",
        "_ZN20CEventHandlerHistory18RecordCurrentEventEP4CPedRK6CEvent") { case_handler_upto(c, 0); }

DT_TEST(events, events_handler_history_2,
        "_ZNK20CEventHandlerHistory19IsRespondingToEventEi",
        "_ZN20CEventHandlerHistory16StoreActiveEventEv",
        "_ZN20CEventHandlerHistory15TickStoredEventEP4CPed",
        "_ZN20CEventHandlerHistory14ClearTempEventEv",
        "_ZN20CEventHandlerHistory17ClearNonTempEventEv",
        "_ZNK20CEventHandlerHistory23GetCurrentEventPriorityEv",
        "_ZNK20CEventHandlerHistory15GetCurrentEventEv",
        "_ZNK20CEventHandlerHistory20GetStoredActiveEventEv",
        "_ZN20CEventHandlerHistory29TakesPriorityOverCurrentEventERK6CEvent",
        "_ZN13CEventHandlerC1EP4CPed",
        "_ZN13CEventHandlerC2EP4CPed",
        "_ZN13CEventHandlerD1Ev",
        "_ZN13CEventHandlerD2Ev",
        "_ZNK13CEventHandler19GetCurrentEventTypeEv",
        "_ZN13CEventHandler5FlushEv",
        "_ZN13CEventHandler16FlushImmediatelyEv") { case_handler_upto(c, 1, 1); }

DT_TEST(events, events_handler_history_3,
        "_ZN13CEventHandler16IsTemporaryEventERK6CEvent",
        "_ZNK13CEventHandler20SetEventResponseTaskERK6CEvent",
        "_ZN13CEventHandler24ComputeEventResponseTaskEP6CEventP5CTask",
        "_ZN13CEventHandler24ComputeEventResponseTaskERK4CPedRK6CEvent",
        "_ZN13CEventHandler31ComputeVehicleHitAndRunResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler39ComputeBuildingCollisionPassiveResponseEP6CEventP5CTaskS3_",
        "_ZN13CEventHandler18RecordPassiveEventERK6CEvent",
        "_ZN13CEventHandler17RecordActiveEventERK6CEvent") { case_handler_upto(c, 2, 2); }

DT_TEST(events, events_handler_history_4,
        "_ZN13CEventHandler12HandleEventsEv") { case_handler_upto(c, 3, 3); }

DT_TEST(events, events_handler_history_5,
        "_ZN13CEventHandler21IsKillTaskAppropriateEP4CPedS1_RK6CEvent") { case_handler_upto(c, 4, 4); }

DT_TEST(events, events_handler_history_5b,
        "_ZN13CEventHandler12RegisterKillEPK4CPedPK7CEntity11eWeaponTypeb") { case_handler_upto(c, 6, 6); }

DT_TEST(events, events_handler_history_6,
        "_ZN13CEventHandler34ComputePersonalityResponseToDamageEP12CEventDamageP7CEntity") { case_handler_upto(c, 5, 5); }

DT_TEST(events, events_global_inform_queues,
    "_ZN17CEventGlobalGroupD1Ev",
    "_ZN17CEventGlobalGroupD2Ev",
    "_Z19GetEventGlobalGroupv",
    "_ZN17CEventGlobalGroupC1Ev",
    "_ZN17CEventGlobalGroupC2Ev",
    "_ZN17CEventGlobalGroupD0Ev",
    "_ZN17CEventGlobalGroup14AddEventsToPedEP4CPed",
    "_ZN17CEventGlobalGroup16AddEventsToGroupEP9CPedGroup",
    "_ZN17CEventGlobalGroup13GetSoundLevelEP7CEntityR7CVector",
    "_ZN19CInformFriendsEventC1Ev",
    "_ZN19CInformFriendsEventC2Ev",
    "_ZN19CInformFriendsEventD1Ev",
    "_ZN19CInformFriendsEventD2Ev",
    "_ZN19CInformFriendsEvent5FlushEv",
    "_ZN19CInformFriendsEvent3SetEP4CPedP6CEventi",
    "_ZN19CInformFriendsEvent7ProcessEv",
    "_ZN24CInformFriendsEventQueueC1Ev",
    "_ZN24CInformFriendsEventQueueC2Ev",
    "_ZN24CInformFriendsEventQueueD1Ev",
    "_ZN24CInformFriendsEventQueueD2Ev",
    "_ZN24CInformFriendsEventQueue4InitEv",
    "_ZN24CInformFriendsEventQueue5FlushEv",
    "_ZN24CInformFriendsEventQueue3AddEP4CPedP6CEvent",
    "_ZN24CInformFriendsEventQueue7ProcessEv",
    "_ZN17CInformGroupEventC1Ev",
    "_ZN17CInformGroupEventC2Ev",
    "_ZN17CInformGroupEventD1Ev",
    "_ZN17CInformGroupEventD2Ev",
    "_ZN17CInformGroupEvent5FlushEv",
    "_ZN17CInformGroupEvent3SetEP4CPedP9CPedGroupP6CEventi",
    "_ZN17CInformGroupEvent7ProcessEv",
    "_ZN22CInformGroupEventQueueC1Ev",
    "_ZN22CInformGroupEventQueueC2Ev",
    "_ZN22CInformGroupEventQueueD1Ev",
    "_ZN22CInformGroupEventQueueD2Ev",
    "_ZN22CInformGroupEventQueue4InitEv",
    "_ZN22CInformGroupEventQueue5FlushEv",
    "_ZN22CInformGroupEventQueue3AddEP4CPedP9CPedGroupP6CEvent",
    "_ZN22CInformGroupEventQueue7ProcessEv") { case_global(c); }

DT_TEST(events, events_type_priority_lifetime_a,
    "_ZNK21CEventAcquaintancePed11GetLifeTimeEv",
    "_ZNK28CEventAcquaintancePedDislike16GetEventPriorityEv",
    "_ZNK28CEventAcquaintancePedDislike12GetEventTypeEv",
    "_ZNK25CEventAcquaintancePedHate16GetEventPriorityEv",
    "_ZNK25CEventAcquaintancePedHate12GetEventTypeEv",
    "_ZNK33CEventAcquaintancePedHateBadlyLit16GetEventPriorityEv",
    "_ZNK33CEventAcquaintancePedHateBadlyLit12GetEventTypeEv",
    "_ZNK25CEventAcquaintancePedLike16GetEventPriorityEv",
    "_ZNK25CEventAcquaintancePedLike12GetEventTypeEv",
    "_ZNK28CEventAcquaintancePedRespect16GetEventPriorityEv",
    "_ZNK28CEventAcquaintancePedRespect12GetEventTypeEv",
    "_ZNK15CEventAreaCodes16GetEventPriorityEv",
    "_ZNK15CEventAreaCodes12GetEventTypeEv",
    "_ZNK15CEventAreaCodes11GetLifeTimeEv",
    "_ZNK15CEventAttractor16GetEventPriorityEv",
    "_ZNK15CEventAttractor12GetEventTypeEv",
    "_ZNK15CEventAttractor11GetLifeTimeEv",
    "_ZNK23CEventBuildingCollision16GetEventPriorityEv",
    "_ZNK23CEventBuildingCollision12GetEventTypeEv",
    "_ZNK23CEventBuildingCollision11GetLifeTimeEv",
    "_ZNK19CEventCarUpsideDown16GetEventPriorityEv",
    "_ZNK19CEventCarUpsideDown12GetEventTypeEv",
    "_ZNK19CEventCarUpsideDown11GetLifeTimeEv",
    "_ZNK17CEventChatPartner16GetEventPriorityEv",
    "_ZNK17CEventChatPartner12GetEventTypeEv",
    "_ZNK17CEventChatPartner11GetLifeTimeEv",
    "_ZNK23CEventCopCarBeingStolen16GetEventPriorityEv",
    "_ZNK23CEventCopCarBeingStolen12GetEventTypeEv",
    "_ZNK23CEventCopCarBeingStolen11GetLifeTimeEv",
    "_ZNK23CEventCreatePartnerTask16GetEventPriorityEv",
    "_ZNK23CEventCreatePartnerTask12GetEventTypeEv",
    "_ZNK23CEventCreatePartnerTask11GetLifeTimeEv",
    "_ZNK12CEventDamage16GetEventPriorityEv",
    "_ZNK12CEventDamage12GetEventTypeEv",
    "_ZNK12CEventDamage11GetLifeTimeEv",
    "_ZNK12CEventDanger16GetEventPriorityEv",
    "_ZNK12CEventDanger12GetEventTypeEv",
    "_ZNK12CEventDanger11GetLifeTimeEv",
    "_ZNK13CEventDeadPed16GetEventPriorityEv",
    "_ZNK13CEventDeadPed12GetEventTypeEv",
    "_ZNK13CEventDeadPed11GetLifeTimeEv",
    "_ZNK11CEventDeath16GetEventPriorityEv",
    "_ZNK11CEventDeath12GetEventTypeEv",
    "_ZNK11CEventDeath11GetLifeTimeEv",
    "_ZNK25CEventDontJoinPlayerGroup16GetEventPriorityEv",
    "_ZNK25CEventDontJoinPlayerGroup12GetEventTypeEv",
    "_ZNK25CEventDontJoinPlayerGroup11GetLifeTimeEv",
    "_ZNK19CEventDraggedOutCar16GetEventPriorityEv",
    "_ZNK19CEventDraggedOutCar12GetEventTypeEv",
    "_ZNK19CEventDraggedOutCar11GetLifeTimeEv",
    "_ZNK15CEventEscalator16GetEventPriorityEv",
    "_ZNK15CEventEscalator12GetEventTypeEv",
    "_ZNK15CEventEscalator11GetLifeTimeEv",
    "_ZNK16CEventFireNearby16GetEventPriorityEv",
    "_ZNK16CEventFireNearby12GetEventTypeEv",
    "_ZNK16CEventFireNearby11GetLifeTimeEv",
    "_ZNK25CEventGotKnockedOverByCar16GetEventPriorityEv",
    "_ZNK25CEventGotKnockedOverByCar12GetEventTypeEv",
    "_ZNK25CEventGotKnockedOverByCar11GetLifeTimeEv",
    "_ZNK16CEventGroupEvent16GetEventPriorityEv",
    "_ZNK16CEventGroupEvent12GetEventTypeEv",
    "_ZNK16CEventGroupEvent11GetLifeTimeEv",
    "_ZNK16CEventGunAimedAt16GetEventPriorityEv",
    "_ZNK16CEventGunAimedAt12GetEventTypeEv",
    "_ZNK16CEventGunAimedAt11GetLifeTimeEv",
    "_ZNK13CEventGunShot16GetEventPriorityEv",
    "_ZNK13CEventGunShot12GetEventTypeEv",
    "_ZNK13CEventGunShot11GetLifeTimeEv",
    "_ZNK22CEventGunShotWhizzedBy16GetEventPriorityEv",
    "_ZNK22CEventGunShotWhizzedBy12GetEventTypeEv",
    "_ZNK22CEventGunShotWhizzedBy11GetLifeTimeEv",
    "_ZNK15CEventHealthLow16GetEventPriorityEv",
    "_ZNK15CEventHealthLow12GetEventTypeEv",
    "_ZNK15CEventHealthLow11GetLifeTimeEv",
    "_ZNK21CEventHealthReallyLow16GetEventPriorityEv",
    "_ZNK21CEventHealthReallyLow12GetEventTypeEv",
    "_ZNK21CEventHealthReallyLow11GetLifeTimeEv",
    "_ZNK23CEventHighAngerAtPlayer16GetEventPriorityEv",
    "_ZNK23CEventHighAngerAtPlayer12GetEventTypeEv",
    "_ZNK23CEventHighAngerAtPlayer11GetLifeTimeEv",
    "_ZNK22CEventHitByWaterCannon16GetEventPriorityEv",
    "_ZNK22CEventHitByWaterCannon12GetEventTypeEv",
    "_ZNK22CEventHitByWaterCannon11GetLifeTimeEv",
    "_ZNK11CEventInAir16GetEventPriorityEv",
    "_ZNK11CEventInAir12GetEventTypeEv",
    "_ZNK11CEventInAir11GetLifeTimeEv",
    "_ZNK13CEventInWater16GetEventPriorityEv",
    "_ZNK13CEventInWater12GetEventTypeEv",
    "_ZNK13CEventInWater11GetLifeTimeEv",
    "_ZNK21CEventInteriorUseInfo16GetEventPriorityEv",
    "_ZNK21CEventInteriorUseInfo12GetEventTypeEv",
    "_ZNK21CEventInteriorUseInfo11GetLifeTimeEv",
    "_ZNK18CEventKnockOffBike16GetEventPriorityEv",
    "_ZNK18CEventKnockOffBike12GetEventTypeEv",
    "_ZNK18CEventKnockOffBike11GetLifeTimeEv",
    "_ZNK30CEventLeaderEnteredCarAsDriver16GetEventPriorityEv",
    "_ZNK30CEventLeaderEnteredCarAsDriver12GetEventTypeEv",
    "_ZNK30CEventLeaderEnteredCarAsDriver11GetLifeTimeEv",
    "_ZNK21CEventLeaderEntryExit12GetEventTypeEv",
    "_ZNK21CEventLeaderEntryExit11GetLifeTimeEv",
    "_ZNK29CEventLeaderExitedCarAsDriver16GetEventPriorityEv",
    "_ZNK29CEventLeaderExitedCarAsDriver12GetEventTypeEv",
    "_ZNK29CEventLeaderExitedCarAsDriver11GetLifeTimeEv") {
  static const Row kRows[] = {
    {"_ZNK21CEventAcquaintancePed11GetLifeTimeEv", 32, 2},
    {"_ZNK28CEventAcquaintancePedDislike16GetEventPriorityEv", 48, 1},
    {"_ZNK28CEventAcquaintancePedDislike12GetEventTypeEv", 48, 0},
    {"_ZNK25CEventAcquaintancePedHate16GetEventPriorityEv", 48, 1},
    {"_ZNK25CEventAcquaintancePedHate12GetEventTypeEv", 48, 0},
    {"_ZNK33CEventAcquaintancePedHateBadlyLit16GetEventPriorityEv", 48, 1},
    {"_ZNK33CEventAcquaintancePedHateBadlyLit12GetEventTypeEv", 48, 0},
    {"_ZNK25CEventAcquaintancePedLike16GetEventPriorityEv", 48, 1},
    {"_ZNK25CEventAcquaintancePedLike12GetEventTypeEv", 48, 0},
    {"_ZNK28CEventAcquaintancePedRespect16GetEventPriorityEv", 48, 1},
    {"_ZNK28CEventAcquaintancePedRespect12GetEventTypeEv", 48, 0},
    {"_ZNK15CEventAreaCodes16GetEventPriorityEv", 24, 1},
    {"_ZNK15CEventAreaCodes12GetEventTypeEv", 24, 0},
    {"_ZNK15CEventAreaCodes11GetLifeTimeEv", 24, 2},
    {"_ZNK15CEventAttractor16GetEventPriorityEv", 48, 1},
    {"_ZNK15CEventAttractor12GetEventTypeEv", 48, 0},
    {"_ZNK15CEventAttractor11GetLifeTimeEv", 48, 2},
    {"_ZNK23CEventBuildingCollision16GetEventPriorityEv", 56, 1},
    {"_ZNK23CEventBuildingCollision12GetEventTypeEv", 56, 0},
    {"_ZNK23CEventBuildingCollision11GetLifeTimeEv", 56, 2},
    {"_ZNK19CEventCarUpsideDown16GetEventPriorityEv", 24, 1},
    {"_ZNK19CEventCarUpsideDown12GetEventTypeEv", 24, 0},
    {"_ZNK19CEventCarUpsideDown11GetLifeTimeEv", 24, 2},
    {"_ZNK17CEventChatPartner16GetEventPriorityEv", 24, 1},
    {"_ZNK17CEventChatPartner12GetEventTypeEv", 24, 0},
    {"_ZNK17CEventChatPartner11GetLifeTimeEv", 24, 2},
    {"_ZNK23CEventCopCarBeingStolen16GetEventPriorityEv", 32, 1},
    {"_ZNK23CEventCopCarBeingStolen12GetEventTypeEv", 32, 0},
    {"_ZNK23CEventCopCarBeingStolen11GetLifeTimeEv", 32, 2},
    {"_ZNK23CEventCreatePartnerTask16GetEventPriorityEv", 40, 1},
    {"_ZNK23CEventCreatePartnerTask12GetEventTypeEv", 40, 0},
    {"_ZNK23CEventCreatePartnerTask11GetLifeTimeEv", 40, 2},
    {"_ZNK12CEventDamage16GetEventPriorityEv", 80, 1},
    {"_ZNK12CEventDamage12GetEventTypeEv", 80, 0},
    {"_ZNK12CEventDamage11GetLifeTimeEv", 80, 2},
    {"_ZNK12CEventDanger16GetEventPriorityEv", 40, 1},
    {"_ZNK12CEventDanger12GetEventTypeEv", 40, 0},
    {"_ZNK12CEventDanger11GetLifeTimeEv", 40, 2},
    {"_ZNK13CEventDeadPed16GetEventPriorityEv", 40, 1},
    {"_ZNK13CEventDeadPed12GetEventTypeEv", 40, 0},
    {"_ZNK13CEventDeadPed11GetLifeTimeEv", 40, 2},
    {"_ZNK11CEventDeath16GetEventPriorityEv", 24, 1},
    {"_ZNK11CEventDeath12GetEventTypeEv", 24, 0},
    {"_ZNK11CEventDeath11GetLifeTimeEv", 24, 2},
    {"_ZNK25CEventDontJoinPlayerGroup16GetEventPriorityEv", 24, 1},
    {"_ZNK25CEventDontJoinPlayerGroup12GetEventTypeEv", 24, 0},
    {"_ZNK25CEventDontJoinPlayerGroup11GetLifeTimeEv", 24, 2},
    {"_ZNK19CEventDraggedOutCar16GetEventPriorityEv", 48, 1},
    {"_ZNK19CEventDraggedOutCar12GetEventTypeEv", 48, 0},
    {"_ZNK19CEventDraggedOutCar11GetLifeTimeEv", 48, 2},
    {"_ZNK15CEventEscalator16GetEventPriorityEv", 16, 1},
    {"_ZNK15CEventEscalator12GetEventTypeEv", 16, 0},
    {"_ZNK15CEventEscalator11GetLifeTimeEv", 16, 2},
    {"_ZNK16CEventFireNearby16GetEventPriorityEv", 32, 1},
    {"_ZNK16CEventFireNearby12GetEventTypeEv", 32, 0},
    {"_ZNK16CEventFireNearby11GetLifeTimeEv", 32, 2},
    {"_ZNK25CEventGotKnockedOverByCar16GetEventPriorityEv", 32, 1},
    {"_ZNK25CEventGotKnockedOverByCar12GetEventTypeEv", 32, 0},
    {"_ZNK25CEventGotKnockedOverByCar11GetLifeTimeEv", 32, 2},
    {"_ZNK16CEventGroupEvent16GetEventPriorityEv", 32, 1},
    {"_ZNK16CEventGroupEvent12GetEventTypeEv", 32, 0},
    {"_ZNK16CEventGroupEvent11GetLifeTimeEv", 32, 2},
    {"_ZNK16CEventGunAimedAt16GetEventPriorityEv", 32, 1},
    {"_ZNK16CEventGunAimedAt12GetEventTypeEv", 32, 0},
    {"_ZNK16CEventGunAimedAt11GetLifeTimeEv", 32, 2},
    {"_ZNK13CEventGunShot16GetEventPriorityEv", 64, 1},
    {"_ZNK13CEventGunShot12GetEventTypeEv", 64, 0},
    {"_ZNK13CEventGunShot11GetLifeTimeEv", 64, 2},
    {"_ZNK22CEventGunShotWhizzedBy16GetEventPriorityEv", 64, 1},
    {"_ZNK22CEventGunShotWhizzedBy12GetEventTypeEv", 64, 0},
    {"_ZNK22CEventGunShotWhizzedBy11GetLifeTimeEv", 64, 2},
    {"_ZNK15CEventHealthLow16GetEventPriorityEv", 24, 1},
    {"_ZNK15CEventHealthLow12GetEventTypeEv", 24, 0},
    {"_ZNK15CEventHealthLow11GetLifeTimeEv", 24, 2},
    {"_ZNK21CEventHealthReallyLow16GetEventPriorityEv", 24, 1},
    {"_ZNK21CEventHealthReallyLow12GetEventTypeEv", 24, 0},
    {"_ZNK21CEventHealthReallyLow11GetLifeTimeEv", 24, 2},
    {"_ZNK23CEventHighAngerAtPlayer16GetEventPriorityEv", 24, 1},
    {"_ZNK23CEventHighAngerAtPlayer12GetEventTypeEv", 24, 0},
    {"_ZNK23CEventHighAngerAtPlayer11GetLifeTimeEv", 24, 2},
    {"_ZNK22CEventHitByWaterCannon16GetEventPriorityEv", 40, 1},
    {"_ZNK22CEventHitByWaterCannon12GetEventTypeEv", 40, 0},
    {"_ZNK22CEventHitByWaterCannon11GetLifeTimeEv", 40, 2},
    {"_ZNK11CEventInAir16GetEventPriorityEv", 16, 1},
    {"_ZNK11CEventInAir12GetEventTypeEv", 16, 0},
    {"_ZNK11CEventInAir11GetLifeTimeEv", 16, 2},
    {"_ZNK13CEventInWater16GetEventPriorityEv", 24, 1},
    {"_ZNK13CEventInWater12GetEventTypeEv", 24, 0},
    {"_ZNK13CEventInWater11GetLifeTimeEv", 24, 2},
    {"_ZNK21CEventInteriorUseInfo16GetEventPriorityEv", 40, 1},
    {"_ZNK21CEventInteriorUseInfo12GetEventTypeEv", 40, 0},
    {"_ZNK21CEventInteriorUseInfo11GetLifeTimeEv", 40, 2},
    {"_ZNK18CEventKnockOffBike16GetEventPriorityEv", 80, 1},
    {"_ZNK18CEventKnockOffBike12GetEventTypeEv", 80, 0},
    {"_ZNK18CEventKnockOffBike11GetLifeTimeEv", 80, 2},
    {"_ZNK30CEventLeaderEnteredCarAsDriver16GetEventPriorityEv", 32, 1},
    {"_ZNK30CEventLeaderEnteredCarAsDriver12GetEventTypeEv", 32, 0},
    {"_ZNK30CEventLeaderEnteredCarAsDriver11GetLifeTimeEv", 32, 2},
    {"_ZNK21CEventLeaderEntryExit12GetEventTypeEv", 24, 0},
    {"_ZNK21CEventLeaderEntryExit11GetLifeTimeEv", 24, 2},
    {"_ZNK29CEventLeaderExitedCarAsDriver16GetEventPriorityEv", 24, 1},
    {"_ZNK29CEventLeaderExitedCarAsDriver12GetEventTypeEv", 24, 0},
    {"_ZNK29CEventLeaderExitedCarAsDriver11GetLifeTimeEv", 24, 2}};
  runTpl(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_type_priority_lifetime_b,
    "_ZNK35CEventLeaderQuitEnteringCarAsDriver16GetEventPriorityEv",
    "_ZNK35CEventLeaderQuitEnteringCarAsDriver12GetEventTypeEv",
    "_ZNK35CEventLeaderQuitEnteringCarAsDriver11GetLifeTimeEv",
    "_ZNK19CEventLeanOnVehicle16GetEventPriorityEv",
    "_ZNK19CEventLeanOnVehicle12GetEventTypeEv",
    "_ZNK19CEventLeanOnVehicle11GetLifeTimeEv",
    "_ZNK22CEventLowAngerAtPlayer16GetEventPriorityEv",
    "_ZNK22CEventLowAngerAtPlayer12GetEventTypeEv",
    "_ZNK22CEventLowAngerAtPlayer11GetLifeTimeEv",
    "_ZNK19CEventNewGangMember16GetEventPriorityEv",
    "_ZNK19CEventNewGangMember12GetEventTypeEv",
    "_ZNK19CEventNewGangMember11GetLifeTimeEv",
    "_ZNK21CEventObjectCollision16GetEventPriorityEv",
    "_ZNK21CEventObjectCollision12GetEventTypeEv",
    "_ZNK21CEventObjectCollision11GetLifeTimeEv",
    "_ZNK12CEventOnFire16GetEventPriorityEv",
    "_ZNK12CEventOnFire12GetEventTypeEv",
    "_ZNK12CEventOnFire11GetLifeTimeEv",
    "_ZNK16CEventPassObject16GetEventPriorityEv",
    "_ZNK16CEventPassObject12GetEventTypeEv",
    "_ZNK16CEventPassObject11GetLifeTimeEv",
    "_ZNK25CEventPedCollisionWithPed16GetEventPriorityEv",
    "_ZNK25CEventPedCollisionWithPed12GetEventTypeEv",
    "_ZNK25CEventPedCollisionWithPed11GetLifeTimeEv",
    "_ZNK28CEventPedCollisionWithPlayer12GetEventTypeEv",
    "_ZNK25CEventPedEnteredMyVehicle16GetEventPriorityEv",
    "_ZNK25CEventPedEnteredMyVehicle12GetEventTypeEv",
    "_ZNK25CEventPedEnteredMyVehicle11GetLifeTimeEv",
    "_ZNK16CEventPedToChase16GetEventPriorityEv",
    "_ZNK16CEventPedToChase12GetEventTypeEv",
    "_ZNK16CEventPedToChase11GetLifeTimeEv",
    "_ZNK15CEventPedToFlee16GetEventPriorityEv",
    "_ZNK15CEventPedToFlee12GetEventTypeEv",
    "_ZNK15CEventPedToFlee11GetLifeTimeEv",
    "_ZNK28CEventPlayerCollisionWithPed12GetEventTypeEv",
    "_ZNK26CEventPlayerCommandToGroup11GetLifeTimeEv",
    "_ZNK32CEventPlayerCommandToGroupAttack16GetEventPriorityEv",
    "_ZNK32CEventPlayerCommandToGroupAttack12GetEventTypeEv",
    "_ZNK32CEventPlayerCommandToGroupGather16GetEventPriorityEv",
    "_ZNK32CEventPlayerCommandToGroupGather12GetEventTypeEv",
    "_ZNK25CEventPotentialGetRunOver16GetEventPriorityEv",
    "_ZNK25CEventPotentialGetRunOver12GetEventTypeEv",
    "_ZNK25CEventPotentialGetRunOver11GetLifeTimeEv",
    "_ZNK27CEventPotentialWalkIntoFire16GetEventPriorityEv",
    "_ZNK27CEventPotentialWalkIntoFire12GetEventTypeEv",
    "_ZNK27CEventPotentialWalkIntoFire11GetLifeTimeEv",
    "_ZNK29CEventPotentialWalkIntoObject16GetEventPriorityEv",
    "_ZNK29CEventPotentialWalkIntoObject12GetEventTypeEv",
    "_ZNK29CEventPotentialWalkIntoObject11GetLifeTimeEv",
    "_ZNK26CEventPotentialWalkIntoPed16GetEventPriorityEv",
    "_ZNK26CEventPotentialWalkIntoPed12GetEventTypeEv",
    "_ZNK26CEventPotentialWalkIntoPed11GetLifeTimeEv",
    "_ZNK30CEventPotentialWalkIntoVehicle16GetEventPriorityEv",
    "_ZNK30CEventPotentialWalkIntoVehicle12GetEventTypeEv",
    "_ZNK30CEventPotentialWalkIntoVehicle11GetLifeTimeEv",
    "_ZNK13CEventRevived16GetEventPriorityEv",
    "_ZNK13CEventRevived12GetEventTypeEv",
    "_ZNK13CEventRevived11GetLifeTimeEv",
    "_ZNK19CEventScriptCommand16GetEventPriorityEv",
    "_ZNK19CEventScriptCommand12GetEventTypeEv",
    "_ZNK19CEventScriptCommand11GetLifeTimeEv",
    "_ZNK23CEventScriptedAttractor12GetEventTypeEv",
    "_ZNK13CEventSeenCop16GetEventPriorityEv",
    "_ZNK13CEventSeenCop12GetEventTypeEv",
    "_ZNK21CEventSeenPanickedPed16GetEventPriorityEv",
    "_ZNK21CEventSeenPanickedPed12GetEventTypeEv",
    "_ZNK21CEventSeenPanickedPed11GetLifeTimeEv",
    "_ZNK13CEventSexyPed16GetEventPriorityEv",
    "_ZNK13CEventSexyPed12GetEventTypeEv",
    "_ZNK13CEventSexyPed11GetLifeTimeEv",
    "_ZNK17CEventSexyVehicle16GetEventPriorityEv",
    "_ZNK17CEventSexyVehicle12GetEventTypeEv",
    "_ZNK17CEventSexyVehicle11GetLifeTimeEv",
    "_ZNK16CEventSoundQuiet16GetEventPriorityEv",
    "_ZNK16CEventSoundQuiet12GetEventTypeEv",
    "_ZNK16CEventSoundQuiet11GetLifeTimeEv",
    "_ZNK13CEventSpecial16GetEventPriorityEv",
    "_ZNK13CEventSpecial12GetEventTypeEv",
    "_ZNK13CEventSpecial11GetLifeTimeEv",
    "_ZNK16CEventStuckInAir16GetEventPriorityEv",
    "_ZNK16CEventStuckInAir12GetEventTypeEv",
    "_ZNK16CEventStuckInAir11GetLifeTimeEv",
    "_ZNK22CEventVehicleCollision16GetEventPriorityEv",
    "_ZNK22CEventVehicleCollision12GetEventTypeEv",
    "_ZNK22CEventVehicleCollision11GetLifeTimeEv",
    "_ZNK19CEventVehicleDamage16GetEventPriorityEv",
    "_ZNK19CEventVehicleDamage11GetLifeTimeEv",
    "_ZNK28CEventVehicleDamageCollision12GetEventTypeEv",
    "_ZNK25CEventVehicleDamageWeapon12GetEventTypeEv",
    "_ZNK17CEventVehicleDied16GetEventPriorityEv",
    "_ZNK17CEventVehicleDied12GetEventTypeEv",
    "_ZNK17CEventVehicleDied11GetLifeTimeEv",
    "_ZNK22CEventVehicleHitAndRun16GetEventPriorityEv",
    "_ZNK22CEventVehicleHitAndRun12GetEventTypeEv",
    "_ZNK22CEventVehicleHitAndRun11GetLifeTimeEv",
    "_ZNK19CEventVehicleOnFire16GetEventPriorityEv",
    "_ZNK19CEventVehicleOnFire12GetEventTypeEv",
    "_ZNK19CEventVehicleOnFire11GetLifeTimeEv",
    "_ZNK19CEventVehicleThreat16GetEventPriorityEv",
    "_ZNK19CEventVehicleThreat12GetEventTypeEv",
    "_ZNK19CEventVehicleThreat11GetLifeTimeEv",
    "_ZNK20CEventVehicleToSteal16GetEventPriorityEv",
    "_ZNK20CEventVehicleToSteal12GetEventTypeEv",
    "_ZNK20CEventVehicleToSteal11GetLifeTimeEv") {
  static const Row kRows[] = {
    {"_ZNK35CEventLeaderQuitEnteringCarAsDriver16GetEventPriorityEv", 16, 1},
    {"_ZNK35CEventLeaderQuitEnteringCarAsDriver12GetEventTypeEv", 16, 0},
    {"_ZNK35CEventLeaderQuitEnteringCarAsDriver11GetLifeTimeEv", 16, 2},
    {"_ZNK19CEventLeanOnVehicle16GetEventPriorityEv", 32, 1},
    {"_ZNK19CEventLeanOnVehicle12GetEventTypeEv", 32, 0},
    {"_ZNK19CEventLeanOnVehicle11GetLifeTimeEv", 32, 2},
    {"_ZNK22CEventLowAngerAtPlayer16GetEventPriorityEv", 24, 1},
    {"_ZNK22CEventLowAngerAtPlayer12GetEventTypeEv", 24, 0},
    {"_ZNK22CEventLowAngerAtPlayer11GetLifeTimeEv", 24, 2},
    {"_ZNK19CEventNewGangMember16GetEventPriorityEv", 24, 1},
    {"_ZNK19CEventNewGangMember12GetEventTypeEv", 24, 0},
    {"_ZNK19CEventNewGangMember11GetLifeTimeEv", 24, 2},
    {"_ZNK21CEventObjectCollision16GetEventPriorityEv", 56, 1},
    {"_ZNK21CEventObjectCollision12GetEventTypeEv", 56, 0},
    {"_ZNK21CEventObjectCollision11GetLifeTimeEv", 56, 2},
    {"_ZNK12CEventOnFire16GetEventPriorityEv", 16, 1},
    {"_ZNK12CEventOnFire12GetEventTypeEv", 16, 0},
    {"_ZNK12CEventOnFire11GetLifeTimeEv", 16, 2},
    {"_ZNK16CEventPassObject16GetEventPriorityEv", 32, 1},
    {"_ZNK16CEventPassObject12GetEventTypeEv", 32, 0},
    {"_ZNK16CEventPassObject11GetLifeTimeEv", 32, 2},
    {"_ZNK25CEventPedCollisionWithPed16GetEventPriorityEv", 64, 1},
    {"_ZNK25CEventPedCollisionWithPed12GetEventTypeEv", 64, 0},
    {"_ZNK25CEventPedCollisionWithPed11GetLifeTimeEv", 64, 2},
    {"_ZNK28CEventPedCollisionWithPlayer12GetEventTypeEv", 64, 0},
    {"_ZNK25CEventPedEnteredMyVehicle16GetEventPriorityEv", 48, 1},
    {"_ZNK25CEventPedEnteredMyVehicle12GetEventTypeEv", 48, 0},
    {"_ZNK25CEventPedEnteredMyVehicle11GetLifeTimeEv", 48, 2},
    {"_ZNK16CEventPedToChase16GetEventPriorityEv", 24, 1},
    {"_ZNK16CEventPedToChase12GetEventTypeEv", 24, 0},
    {"_ZNK16CEventPedToChase11GetLifeTimeEv", 24, 2},
    {"_ZNK15CEventPedToFlee16GetEventPriorityEv", 24, 1},
    {"_ZNK15CEventPedToFlee12GetEventTypeEv", 24, 0},
    {"_ZNK15CEventPedToFlee11GetLifeTimeEv", 24, 2},
    {"_ZNK28CEventPlayerCollisionWithPed12GetEventTypeEv", 64, 0},
    {"_ZNK26CEventPlayerCommandToGroup11GetLifeTimeEv", 32, 2},
    {"_ZNK32CEventPlayerCommandToGroupAttack16GetEventPriorityEv", 32, 1},
    {"_ZNK32CEventPlayerCommandToGroupAttack12GetEventTypeEv", 32, 0},
    {"_ZNK32CEventPlayerCommandToGroupGather16GetEventPriorityEv", 32, 1},
    {"_ZNK32CEventPlayerCommandToGroupGather12GetEventTypeEv", 32, 0},
    {"_ZNK25CEventPotentialGetRunOver16GetEventPriorityEv", 32, 1},
    {"_ZNK25CEventPotentialGetRunOver12GetEventTypeEv", 32, 0},
    {"_ZNK25CEventPotentialGetRunOver11GetLifeTimeEv", 32, 2},
    {"_ZNK27CEventPotentialWalkIntoFire16GetEventPriorityEv", 48, 1},
    {"_ZNK27CEventPotentialWalkIntoFire12GetEventTypeEv", 48, 0},
    {"_ZNK27CEventPotentialWalkIntoFire11GetLifeTimeEv", 48, 2},
    {"_ZNK29CEventPotentialWalkIntoObject16GetEventPriorityEv", 40, 1},
    {"_ZNK29CEventPotentialWalkIntoObject12GetEventTypeEv", 40, 0},
    {"_ZNK29CEventPotentialWalkIntoObject11GetLifeTimeEv", 40, 2},
    {"_ZNK26CEventPotentialWalkIntoPed16GetEventPriorityEv", 48, 1},
    {"_ZNK26CEventPotentialWalkIntoPed12GetEventTypeEv", 48, 0},
    {"_ZNK26CEventPotentialWalkIntoPed11GetLifeTimeEv", 48, 2},
    {"_ZNK30CEventPotentialWalkIntoVehicle16GetEventPriorityEv", 40, 1},
    {"_ZNK30CEventPotentialWalkIntoVehicle12GetEventTypeEv", 40, 0},
    {"_ZNK30CEventPotentialWalkIntoVehicle11GetLifeTimeEv", 40, 2},
    {"_ZNK13CEventRevived16GetEventPriorityEv", 16, 1},
    {"_ZNK13CEventRevived12GetEventTypeEv", 16, 0},
    {"_ZNK13CEventRevived11GetLifeTimeEv", 16, 2},
    {"_ZNK19CEventScriptCommand16GetEventPriorityEv", 40, 1},
    {"_ZNK19CEventScriptCommand12GetEventTypeEv", 40, 0},
    {"_ZNK19CEventScriptCommand11GetLifeTimeEv", 40, 2},
    {"_ZNK23CEventScriptedAttractor12GetEventTypeEv", 48, 0},
    {"_ZNK13CEventSeenCop16GetEventPriorityEv", 32, 1},
    {"_ZNK13CEventSeenCop12GetEventTypeEv", 32, 0},
    {"_ZNK21CEventSeenPanickedPed16GetEventPriorityEv", 32, 1},
    {"_ZNK21CEventSeenPanickedPed12GetEventTypeEv", 32, 0},
    {"_ZNK21CEventSeenPanickedPed11GetLifeTimeEv", 32, 2},
    {"_ZNK13CEventSexyPed16GetEventPriorityEv", 32, 1},
    {"_ZNK13CEventSexyPed12GetEventTypeEv", 32, 0},
    {"_ZNK13CEventSexyPed11GetLifeTimeEv", 32, 2},
    {"_ZNK17CEventSexyVehicle16GetEventPriorityEv", 24, 1},
    {"_ZNK17CEventSexyVehicle12GetEventTypeEv", 24, 0},
    {"_ZNK17CEventSexyVehicle11GetLifeTimeEv", 24, 2},
    {"_ZNK16CEventSoundQuiet16GetEventPriorityEv", 56, 1},
    {"_ZNK16CEventSoundQuiet12GetEventTypeEv", 56, 0},
    {"_ZNK16CEventSoundQuiet11GetLifeTimeEv", 56, 2},
    {"_ZNK13CEventSpecial16GetEventPriorityEv", 24, 1},
    {"_ZNK13CEventSpecial12GetEventTypeEv", 24, 0},
    {"_ZNK13CEventSpecial11GetLifeTimeEv", 24, 2},
    {"_ZNK16CEventStuckInAir16GetEventPriorityEv", 24, 1},
    {"_ZNK16CEventStuckInAir12GetEventTypeEv", 24, 0},
    {"_ZNK16CEventStuckInAir11GetLifeTimeEv", 24, 2},
    {"_ZNK22CEventVehicleCollision16GetEventPriorityEv", 64, 1},
    {"_ZNK22CEventVehicleCollision12GetEventTypeEv", 64, 0},
    {"_ZNK22CEventVehicleCollision11GetLifeTimeEv", 64, 2},
    {"_ZNK19CEventVehicleDamage16GetEventPriorityEv", 48, 1},
    {"_ZNK19CEventVehicleDamage11GetLifeTimeEv", 48, 2},
    {"_ZNK28CEventVehicleDamageCollision12GetEventTypeEv", 48, 0},
    {"_ZNK25CEventVehicleDamageWeapon12GetEventTypeEv", 48, 0},
    {"_ZNK17CEventVehicleDied16GetEventPriorityEv", 32, 1},
    {"_ZNK17CEventVehicleDied12GetEventTypeEv", 32, 0},
    {"_ZNK17CEventVehicleDied11GetLifeTimeEv", 32, 2},
    {"_ZNK22CEventVehicleHitAndRun16GetEventPriorityEv", 32, 1},
    {"_ZNK22CEventVehicleHitAndRun12GetEventTypeEv", 32, 0},
    {"_ZNK22CEventVehicleHitAndRun11GetLifeTimeEv", 32, 2},
    {"_ZNK19CEventVehicleOnFire16GetEventPriorityEv", 32, 1},
    {"_ZNK19CEventVehicleOnFire12GetEventTypeEv", 32, 0},
    {"_ZNK19CEventVehicleOnFire11GetLifeTimeEv", 32, 2},
    {"_ZNK19CEventVehicleThreat16GetEventPriorityEv", 32, 1},
    {"_ZNK19CEventVehicleThreat12GetEventTypeEv", 32, 0},
    {"_ZNK19CEventVehicleThreat11GetLifeTimeEv", 32, 2},
    {"_ZNK20CEventVehicleToSteal16GetEventPriorityEv", 24, 1},
    {"_ZNK20CEventVehicleToSteal12GetEventTypeEv", 24, 0},
    {"_ZNK20CEventVehicleToSteal11GetLifeTimeEv", 24, 2}};
  runTpl(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_affects_ped_group_1,
        "_ZNK30CEventLeaderEnteredCarAsDriver10AffectsPedEP4CPed",
        "_ZNK13CEventGunShot10AffectsPedEP4CPed",
        "_ZNK22CEventVehicleCollision10AffectsPedEP4CPed",
        "_ZNK25CEventPedCollisionWithPed10AffectsPedEP4CPed",
        "_ZNK21CEventObjectCollision10AffectsPedEP4CPed",
        "_ZNK23CEventBuildingCollision10AffectsPedEP4CPed",
        "_ZNK19CEventDraggedOutCar10AffectsPedEP4CPed",
        "_ZNK19CEventDraggedOutCar15AffectsPedGroupEP9CPedGroup",
        "_ZNK12CEventDamage10AffectsPedEP4CPed",
        "_ZNK12CEventDamage15AffectsPedGroupEP9CPedGroup") {
  static const Row kRows[] = {
    {"_ZNK30CEventLeaderEnteredCarAsDriver10AffectsPedEP4CPed", 32, 0},
    {"_ZNK13CEventGunShot10AffectsPedEP4CPed", 64, 0},
    {"_ZNK22CEventVehicleCollision10AffectsPedEP4CPed", 64, 0},
    {"_ZNK25CEventPedCollisionWithPed10AffectsPedEP4CPed", 64, 0},
    {"_ZNK21CEventObjectCollision10AffectsPedEP4CPed", 56, 0},
    {"_ZNK23CEventBuildingCollision10AffectsPedEP4CPed", 56, 0},
    {"_ZNK19CEventDraggedOutCar10AffectsPedEP4CPed", 48, 0},
    {"_ZNK19CEventDraggedOutCar15AffectsPedGroupEP9CPedGroup", 48, 1},
    {"_ZNK12CEventDamage10AffectsPedEP4CPed", 80, 0},
    {"_ZNK12CEventDamage15AffectsPedGroupEP9CPedGroup", 80, 1}};
  runAffects(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_affects_ped_group_2_1,
        "_ZNK11CEventDeath10AffectsPedEP4CPed",
        "_ZNK13CEventDeadPed10AffectsPedEP4CPed") {
  static const Row kRows[] = {
    {"_ZNK11CEventDeath10AffectsPedEP4CPed", 24, 0},
    {"_ZNK13CEventDeadPed10AffectsPedEP4CPed", 40, 0}};
  runAffects(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_affects_ped_group_2_2,
        "_ZNK16CEventGroupEvent10AffectsPedEP4CPed",
        "_ZNK16CEventGroupEvent15AffectsPedGroupEP9CPedGroup") {
  static const Row kRows[] = {
    {"_ZNK16CEventGroupEvent10AffectsPedEP4CPed", 32, 0},
    {"_ZNK16CEventGroupEvent15AffectsPedGroupEP9CPedGroup", 32, 1}};
  runAffects(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_affects_ped_group_2_3,
        "_ZNK25CEventPotentialGetRunOver10AffectsPedEP4CPed",
        "_ZNK30CEventPotentialWalkIntoVehicle10AffectsPedEP4CPed") {
  static const Row kRows[] = {
    {"_ZNK25CEventPotentialGetRunOver10AffectsPedEP4CPed", 32, 0},
    {"_ZNK30CEventPotentialWalkIntoVehicle10AffectsPedEP4CPed", 40, 0}};
  runAffects(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_affects_ped_group_2_4,
        "_ZNK29CEventPotentialWalkIntoObject10AffectsPedEP4CPed",
        "_ZNK26CEventPotentialWalkIntoPed10AffectsPedEP4CPed") {
  static const Row kRows[] = {
    {"_ZNK29CEventPotentialWalkIntoObject10AffectsPedEP4CPed", 40, 0},
    {"_ZNK26CEventPotentialWalkIntoPed10AffectsPedEP4CPed", 48, 0}};
  runAffects(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_affects_ped_group_2_5,
        "_ZNK25CEventPedEnteredMyVehicle10AffectsPedEP4CPed",
        "_ZNK13CEventRevived10AffectsPedEP4CPed") {
  static const Row kRows[] = {
    {"_ZNK25CEventPedEnteredMyVehicle10AffectsPedEP4CPed", 48, 0},
    {"_ZNK13CEventRevived10AffectsPedEP4CPed", 16, 0}};
  runAffects(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_affects_ped_group_3,
        "_ZNK17CEventChatPartner10AffectsPedEP4CPed",
        "_ZNK13CEventSexyPed10AffectsPedEP4CPed",
        "_ZNK17CEventSexyVehicle10AffectsPedEP4CPed",
        "_ZNK16CEventPedToChase10AffectsPedEP4CPed",
        "_ZNK15CEventPedToFlee10AffectsPedEP4CPed",
        "_ZNK15CEventAttractor10AffectsPedEP4CPed",
        "_ZNK20CEventVehicleToSteal10AffectsPedEP4CPed",
        "_ZNK21CEventAcquaintancePed15AffectsPedGroupEP9CPedGroup",
        "_ZNK21CEventAcquaintancePed10AffectsPedEP4CPed",
        "_ZNK33CEventAcquaintancePedHateBadlyLit10AffectsPedEP4CPed") {
  static const Row kRows[] = {
    {"_ZNK17CEventChatPartner10AffectsPedEP4CPed", 24, 0},
    {"_ZNK13CEventSexyPed10AffectsPedEP4CPed", 32, 0},
    {"_ZNK17CEventSexyVehicle10AffectsPedEP4CPed", 24, 0},
    {"_ZNK16CEventPedToChase10AffectsPedEP4CPed", 24, 0},
    {"_ZNK15CEventPedToFlee10AffectsPedEP4CPed", 24, 0},
    {"_ZNK15CEventAttractor10AffectsPedEP4CPed", 48, 0},
    {"_ZNK20CEventVehicleToSteal10AffectsPedEP4CPed", 24, 0},
    {"_ZNK21CEventAcquaintancePed15AffectsPedGroupEP9CPedGroup", 32, 1},
    {"_ZNK21CEventAcquaintancePed10AffectsPedEP4CPed", 32, 0},
    {"_ZNK33CEventAcquaintancePedHateBadlyLit10AffectsPedEP4CPed", 48, 0}};
  runAffects(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_affects_ped_group_4,
        "_ZNK13CEventSeenCop10AffectsPedEP4CPed",
        "_ZNK19CEventVehicleThreat10AffectsPedEP4CPed",
        "_ZNK18CEventKnockOffBike10AffectsPedEP4CPed",
        "_ZNK16CEventGunAimedAt10AffectsPedEP4CPed",
        "_ZNK19CEventScriptCommand10AffectsPedEP4CPed",
        "_ZNK11CEventInAir10AffectsPedEP4CPed",
        "_ZNK17CEventVehicleDied10AffectsPedEP4CPed",
        "_ZNK15CEventHealthLow10AffectsPedEP4CPed",
        "_ZNK21CEventHealthReallyLow10AffectsPedEP4CPed",
        "_ZNK22CEventLowAngerAtPlayer10AffectsPedEP4CPed") {
  static const Row kRows[] = {
    {"_ZNK13CEventSeenCop10AffectsPedEP4CPed", 32, 0},
    {"_ZNK19CEventVehicleThreat10AffectsPedEP4CPed", 32, 0},
    {"_ZNK18CEventKnockOffBike10AffectsPedEP4CPed", 80, 0},
    {"_ZNK16CEventGunAimedAt10AffectsPedEP4CPed", 32, 0},
    {"_ZNK19CEventScriptCommand10AffectsPedEP4CPed", 40, 0},
    {"_ZNK11CEventInAir10AffectsPedEP4CPed", 16, 0},
    {"_ZNK17CEventVehicleDied10AffectsPedEP4CPed", 32, 0},
    {"_ZNK15CEventHealthLow10AffectsPedEP4CPed", 24, 0},
    {"_ZNK21CEventHealthReallyLow10AffectsPedEP4CPed", 24, 0},
    {"_ZNK22CEventLowAngerAtPlayer10AffectsPedEP4CPed", 24, 0}};
  runAffects(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_affects_ped_group_5,
        "_ZNK23CEventHighAngerAtPlayer10AffectsPedEP4CPed",
        "_ZNK30CEventLeaderEnteredCarAsDriver15AffectsPedGroupEP9CPedGroup",
        "_ZNK29CEventLeaderExitedCarAsDriver15AffectsPedGroupEP9CPedGroup",
        "_ZNK35CEventLeaderQuitEnteringCarAsDriver15AffectsPedGroupEP9CPedGroup",
        "_ZNK12CEventOnFire10AffectsPedEP4CPed",
        "_ZNK19CEventVehicleOnFire10AffectsPedEP4CPed",
        "_ZNK31CEventPotentialWalkIntoBuilding10AffectsPedEP4CPed",
        "_ZNK22CEventHitByWaterCannon10AffectsPedEP4CPed",
        "_ZNK13CEventInWater10AffectsPedEP4CPed",
        "_ZNK16CEventStuckInAir10AffectsPedEP4CPed") {
  static const Row kRows[] = {
    {"_ZNK23CEventHighAngerAtPlayer10AffectsPedEP4CPed", 24, 0},
    {"_ZNK30CEventLeaderEnteredCarAsDriver15AffectsPedGroupEP9CPedGroup", 32, 1},
    {"_ZNK29CEventLeaderExitedCarAsDriver15AffectsPedGroupEP9CPedGroup", 24, 1},
    {"_ZNK35CEventLeaderQuitEnteringCarAsDriver15AffectsPedGroupEP9CPedGroup", 16, 1},
    {"_ZNK12CEventOnFire10AffectsPedEP4CPed", 16, 0},
    {"_ZNK19CEventVehicleOnFire10AffectsPedEP4CPed", 32, 0},
    {"_ZNK31CEventPotentialWalkIntoBuilding10AffectsPedEP4CPed", 64, 0},
    {"_ZNK22CEventHitByWaterCannon10AffectsPedEP4CPed", 40, 0},
    {"_ZNK13CEventInWater10AffectsPedEP4CPed", 24, 0},
    {"_ZNK16CEventStuckInAir10AffectsPedEP4CPed", 24, 0}};
  runAffects(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_affects_ped_group_6,
        "_ZNK23CEventCopCarBeingStolen10AffectsPedEP4CPed",
        "_ZNK19CEventVehicleDamage10AffectsPedEP4CPed",
        "_ZNK25CEventGotKnockedOverByCar10AffectsPedEP4CPed",
        "_ZNK19CEventCarUpsideDown10AffectsPedEP4CPed",
        "_ZNK27CEventPotentialWalkIntoFire10AffectsPedEP4CPed",
        "_ZNK16CEventFireNearby10AffectsPedEP4CPed",
        "_ZNK22CEventGunShotWhizzedBy10AffectsPedEP4CPed",
        "_ZNK16CEventSoundQuiet10AffectsPedEP4CPed",
        "_ZNK15CEventSoundLoud10AffectsPedEP4CPed",
        "_ZNK21CEventSeenPanickedPed10AffectsPedEP4CPed") {
  static const Row kRows[] = {
    {"_ZNK23CEventCopCarBeingStolen10AffectsPedEP4CPed", 32, 0},
    {"_ZNK19CEventVehicleDamage10AffectsPedEP4CPed", 48, 0},
    {"_ZNK25CEventGotKnockedOverByCar10AffectsPedEP4CPed", 32, 0},
    {"_ZNK19CEventCarUpsideDown10AffectsPedEP4CPed", 24, 0},
    {"_ZNK27CEventPotentialWalkIntoFire10AffectsPedEP4CPed", 48, 0},
    {"_ZNK16CEventFireNearby10AffectsPedEP4CPed", 32, 0},
    {"_ZNK22CEventGunShotWhizzedBy10AffectsPedEP4CPed", 64, 0},
    {"_ZNK16CEventSoundQuiet10AffectsPedEP4CPed", 56, 0},
    {"_ZNK15CEventSoundLoud10AffectsPedEP4CPed", 40, 0},
    {"_ZNK21CEventSeenPanickedPed10AffectsPedEP4CPed", 32, 0}};
  runAffects(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_affects_ped_group_7,
        "_ZNK15CEventAreaCodes10AffectsPedEP4CPed",
        "_ZNK21CEventLeaderEntryExit15AffectsPedGroupEP9CPedGroup",
        "_ZNK26CEventPlayerCommandToGroup15AffectsPedGroupEP9CPedGroup",
        "_ZNK32CEventPlayerCommandToGroupAttack15AffectsPedGroupEP9CPedGroup",
        "_ZNK15CEventEscalator10AffectsPedEP4CPed",
        "_ZNK12CEventDanger10AffectsPedEP4CPed",
        "_ZNK12CEventDanger15AffectsPedGroupEP9CPedGroup",
        "_ZNK6CEvent15AffectsPedGroupEP9CPedGroup",
        "_ZNK26CEventPlayerCommandToGroup10AffectsPedEP4CPed",
        "_ZNK6CEvent10AffectsPedEP4CPed") {
  static const Row kRows[] = {
    {"_ZNK15CEventAreaCodes10AffectsPedEP4CPed", 24, 0},
    {"_ZNK21CEventLeaderEntryExit15AffectsPedGroupEP9CPedGroup", 24, 1},
    {"_ZNK26CEventPlayerCommandToGroup15AffectsPedGroupEP9CPedGroup", 32, 1},
    {"_ZNK32CEventPlayerCommandToGroupAttack15AffectsPedGroupEP9CPedGroup", 32, 1},
    {"_ZNK15CEventEscalator10AffectsPedEP4CPed", 16, 0},
    {"_ZNK12CEventDanger10AffectsPedEP4CPed", 40, 0},
    {"_ZNK12CEventDanger15AffectsPedGroupEP9CPedGroup", 40, 1},
    {"_ZNK6CEvent15AffectsPedGroupEP9CPedGroup", 16, 1},
    {"_ZNK26CEventPlayerCommandToGroup10AffectsPedEP4CPed", 32, 0},
    {"_ZNK6CEvent10AffectsPedEP4CPed", 16, 0}};
  runAffects(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_affects_ped_group_8,
        "_ZNK22CEventVehicleHitAndRun10AffectsPedEP4CPed",
        "_ZNK13CEventSpecial10AffectsPedEP4CPed",
        "_ZNK29CEventLeaderExitedCarAsDriver10AffectsPedEP4CPed",
        "_ZNK23CEventCreatePartnerTask10AffectsPedEP4CPed",
        "_ZNK19CEventNewGangMember10AffectsPedEP4CPed",
        "_ZNK25CEventDontJoinPlayerGroup10AffectsPedEP4CPed",
        "_ZNK35CEventLeaderQuitEnteringCarAsDriver10AffectsPedEP4CPed",
        "_ZNK19CEventLeanOnVehicle10AffectsPedEP4CPed",
        "_ZNK16CEventPassObject10AffectsPedEP4CPed",
        "_ZNK21CEventInteriorUseInfo10AffectsPedEP4CPed") {
  static const Row kRows[] = {
    {"_ZNK22CEventVehicleHitAndRun10AffectsPedEP4CPed", 32, 0},
    {"_ZNK13CEventSpecial10AffectsPedEP4CPed", 24, 0},
    {"_ZNK29CEventLeaderExitedCarAsDriver10AffectsPedEP4CPed", 24, 0},
    {"_ZNK23CEventCreatePartnerTask10AffectsPedEP4CPed", 40, 0},
    {"_ZNK19CEventNewGangMember10AffectsPedEP4CPed", 24, 0},
    {"_ZNK25CEventDontJoinPlayerGroup10AffectsPedEP4CPed", 24, 0},
    {"_ZNK35CEventLeaderQuitEnteringCarAsDriver10AffectsPedEP4CPed", 16, 0},
    {"_ZNK19CEventLeanOnVehicle10AffectsPedEP4CPed", 32, 0},
    {"_ZNK16CEventPassObject10AffectsPedEP4CPed", 32, 0},
    {"_ZNK21CEventInteriorUseInfo10AffectsPedEP4CPed", 40, 0}};
  runAffects(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_misc_virtuals_1,
        "_ZNK6CEvent15IsCriminalEventEv",
        "_ZNK6CEvent19ReportCriminalEventEP4CPed",
        "_ZNK21CEventAcquaintancePed15GetSourceEntityEv",
        "_ZNK6CEvent18GetLocalSoundLevelEv",
        "_ZNK6CEvent24DoInformVehicleOccupantsEP4CPed",
        "_ZNK21CEventAcquaintancePed27CanBeInterruptedBySameEventEv",
        "_ZNK6CEvent15GetSourceEntityEv",
        "_ZNK30CEventLeaderEnteredCarAsDriver27CanBeInterruptedBySameEventEv",
        "_ZNK6CEvent7IsValidEP4CPed",
        "_ZNK13CEventGunShot17TakesPriorityOverERK6CEvent") {
  static const Row kRows[] = {
    {"_ZNK6CEvent15IsCriminalEventEv", 16, 4},
    {"_ZNK6CEvent19ReportCriminalEventEP4CPed", 16, 5},
    {"_ZNK21CEventAcquaintancePed15GetSourceEntityEv", 32, 1},
    {"_ZNK6CEvent18GetLocalSoundLevelEv", 16, 2},
    {"_ZNK6CEvent24DoInformVehicleOccupantsEP4CPed", 16, 7},
    {"_ZNK21CEventAcquaintancePed27CanBeInterruptedBySameEventEv", 32, 3},
    {"_ZNK6CEvent15GetSourceEntityEv", 16, 1},
    {"_ZNK30CEventLeaderEnteredCarAsDriver27CanBeInterruptedBySameEventEv", 32, 3},
    {"_ZNK6CEvent7IsValidEP4CPed", 16, 6},
    {"_ZNK13CEventGunShot17TakesPriorityOverERK6CEvent", 64, 0}};
  runMisc(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_misc_virtuals_2_1,
        "_ZNK13CEventGunShot15IsCriminalEventEv",
        "_ZNK13CEventGunShot19ReportCriminalEventEP4CPed") {
  static const Row kRows[] = {
    {"_ZNK13CEventGunShot15IsCriminalEventEv", 64, 4},
    {"_ZNK13CEventGunShot19ReportCriminalEventEP4CPed", 64, 5}};
  runMisc(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_misc_virtuals_2_2,
        "_ZNK22CEventVehicleCollision17TakesPriorityOverERK6CEvent",
        "_ZNK25CEventPedCollisionWithPed17TakesPriorityOverERK6CEvent") {
  static const Row kRows[] = {
    {"_ZNK22CEventVehicleCollision17TakesPriorityOverERK6CEvent", 64, 0},
    {"_ZNK25CEventPedCollisionWithPed17TakesPriorityOverERK6CEvent", 64, 0}};
  runMisc(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_misc_virtuals_2_3,
        "_ZNK21CEventObjectCollision17IsHeadOnCollisionERK4CPed",
        "_ZNK21CEventObjectCollision17TakesPriorityOverERK6CEvent") {
  static const Row kRows[] = {
    {"_ZNK21CEventObjectCollision17IsHeadOnCollisionERK4CPed", 56, 9},
    {"_ZNK21CEventObjectCollision17TakesPriorityOverERK6CEvent", 56, 0}};
  runMisc(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_misc_virtuals_2_4,
        "_ZNK23CEventBuildingCollision17TakesPriorityOverERK6CEvent",
        "_ZN23CEventBuildingCollision24CanTreatBuildingAsObjectERK9CBuilding") {
  static const Row kRows[] = {
    {"_ZNK23CEventBuildingCollision17TakesPriorityOverERK6CEvent", 56, 0},
    {"_ZN23CEventBuildingCollision24CanTreatBuildingAsObjectERK9CBuilding", 56, 10}};
  runMisc(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_misc_virtuals_2_5,
        "_ZNK23CEventBuildingCollision17IsHeadOnCollisionERK4CPed",
        "_ZN12CEventDamage4FromERKS_") {
  static const Row kRows[] = {
    {"_ZNK23CEventBuildingCollision17IsHeadOnCollisionERK4CPed", 56, 9},
    {"_ZN12CEventDamage4FromERKS_", 80, 16}};
  runMisc(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_misc_virtuals_3,
        "_ZN12CEventDamageaSERKS_",
        "_ZNK12CEventDamage15GetSourceEntityEv",
        "_ZNK12CEventDamage15IsCriminalEventEv",
        "_ZNK12CEventDamage19ReportCriminalEventEP4CPed",
        "_ZNK12CEventDamage24DoInformVehicleOccupantsEP4CPed",
        "_ZNK12CEventDamage17TakesPriorityOverERK6CEvent",
        "_ZN12CEventDamage16IsSameEventForAIEPS_",
        "_ZNK12CEventDamage13ProcessDamageEP4CPed",
        "_ZNK12CEventDamage23ComputeBodyPartToRemoveERi",
        "_ZNK12CEventDamage15ComputeHeadShotERb") {
  static const Row kRows[] = {
    {"_ZN12CEventDamageaSERKS_", 80, 17},
    {"_ZNK12CEventDamage15GetSourceEntityEv", 80, 1},
    {"_ZNK12CEventDamage15IsCriminalEventEv", 80, 4},
    {"_ZNK12CEventDamage19ReportCriminalEventEP4CPed", 80, 5},
    {"_ZNK12CEventDamage24DoInformVehicleOccupantsEP4CPed", 80, 7},
    {"_ZNK12CEventDamage17TakesPriorityOverERK6CEvent", 80, 0},
    {"_ZN12CEventDamage16IsSameEventForAIEPS_", 80, 12},
    {"_ZNK12CEventDamage13ProcessDamageEP4CPed", 80, 13},
    {"_ZNK12CEventDamage23ComputeBodyPartToRemoveERi", 80, 14},
    {"_ZNK12CEventDamage15ComputeHeadShotERb", 80, 15}};
  runMisc(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_misc_virtuals_4_1,
        "_ZNK16CEventGroupEvent35BaseEventTakesPriorityOverBaseEventERKS_",
        "_ZNK30CEventPotentialWalkIntoVehicle17TakesPriorityOverERK6CEvent") {
  static const Row kRows[] = {
    {"_ZNK16CEventGroupEvent35BaseEventTakesPriorityOverBaseEventERKS_", 32, 18},
    {"_ZNK30CEventPotentialWalkIntoVehicle17TakesPriorityOverERK6CEvent", 40, 0}};
  runMisc(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_misc_virtuals_4_2,
        "_ZNK29CEventPotentialWalkIntoObject17TakesPriorityOverERK6CEvent",
        "_ZNK26CEventPotentialWalkIntoPed17TakesPriorityOverERK6CEvent") {
  static const Row kRows[] = {
    {"_ZNK29CEventPotentialWalkIntoObject17TakesPriorityOverERK6CEvent", 40, 0},
    {"_ZNK26CEventPotentialWalkIntoPed17TakesPriorityOverERK6CEvent", 48, 0}};
  runMisc(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_misc_virtuals_4_3,
        "_ZN15CEventAttractor14IsEffectActiveEPK7CEntityPK9C2dEffect",
        "_ZNK21CEventAcquaintancePed17TakesPriorityOverERK6CEvent") {
  static const Row kRows[] = {
    {"_ZN15CEventAttractor14IsEffectActiveEPK7CEntityPK9C2dEffect", 48, 11},
    {"_ZNK21CEventAcquaintancePed17TakesPriorityOverERK6CEvent", 32, 0}};
  runMisc(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_misc_virtuals_4_4,
        "_ZN18CEventKnockOffBike4FromERKS_",
        "_ZN18CEventKnockOffBikeaSERKS_") {
  static const Row kRows[] = {
    {"_ZN18CEventKnockOffBike4FromERKS_", 80, 16},
    {"_ZN18CEventKnockOffBikeaSERKS_", 80, 17}};
  runMisc(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_misc_virtuals_4_5,
        "_ZNK18CEventKnockOffBike15IsCriminalEventEv",
        "_ZNK18CEventKnockOffBike19ReportCriminalEventEP4CPed") {
  static const Row kRows[] = {
    {"_ZNK18CEventKnockOffBike15IsCriminalEventEv", 80, 4},
    {"_ZNK18CEventKnockOffBike19ReportCriminalEventEP4CPed", 80, 5}};
  runMisc(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_misc_virtuals_5,
        "_ZNK16CEventGunAimedAt17TakesPriorityOverERK6CEvent",
        "_ZNK16CEventGunAimedAt15IsCriminalEventEv",
        "_ZNK16CEventGunAimedAt19ReportCriminalEventEP4CPed",
        "_ZNK19CEventScriptCommand15CloneScriptTaskEv",
        "_ZNK19CEventScriptCommand7IsValidEP4CPed",
        "_ZNK19CEventScriptCommand17TakesPriorityOverERK6CEvent",
        "_ZNK30CEventLeaderEnteredCarAsDriver17TakesPriorityOverERK6CEvent",
        "_ZNK29CEventLeaderExitedCarAsDriver17TakesPriorityOverERK6CEvent",
        "_ZNK35CEventLeaderQuitEnteringCarAsDriver17TakesPriorityOverERK6CEvent",
        "_ZNK13CEventInWater17TakesPriorityOverERK6CEvent") {
  static const Row kRows[] = {
    {"_ZNK16CEventGunAimedAt17TakesPriorityOverERK6CEvent", 32, 0},
    {"_ZNK16CEventGunAimedAt15IsCriminalEventEv", 32, 4},
    {"_ZNK16CEventGunAimedAt19ReportCriminalEventEP4CPed", 32, 5},
    {"_ZNK19CEventScriptCommand15CloneScriptTaskEv", 40, 19},
    {"_ZNK19CEventScriptCommand7IsValidEP4CPed", 40, 6},
    {"_ZNK19CEventScriptCommand17TakesPriorityOverERK6CEvent", 40, 0},
    {"_ZNK30CEventLeaderEnteredCarAsDriver17TakesPriorityOverERK6CEvent", 32, 0},
    {"_ZNK29CEventLeaderExitedCarAsDriver17TakesPriorityOverERK6CEvent", 24, 0},
    {"_ZNK35CEventLeaderQuitEnteringCarAsDriver17TakesPriorityOverERK6CEvent", 16, 0},
    {"_ZNK13CEventInWater17TakesPriorityOverERK6CEvent", 24, 0}};
  runMisc(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_misc_virtuals_6,
        "_ZNK16CEventStuckInAir17TakesPriorityOverERK6CEvent",
        "_ZNK21CEventInteriorUseInfo7IsValidEP4CPed",
        "_ZNK17CEventSignalAtPed7IsValidEP4CPed",
        "_ZNK19CEventLeanOnVehicle7IsValidEP4CPed",
        "_ZNK16CEventPassObject7IsValidEP4CPed",
        "_ZNK19CEventVehicleDamage15GetSourceEntityEv",
        "_ZNK19CEventVehicleDamage15IsCriminalEventEv",
        "_ZNK19CEventVehicleDamage19ReportCriminalEventEP4CPed",
        "_ZNK25CEventGotKnockedOverByCar15GetSourceEntityEv",
        "_ZNK16CEventFireNearby17TakesPriorityOverERK6CEvent") {
  static const Row kRows[] = {
    {"_ZNK16CEventStuckInAir17TakesPriorityOverERK6CEvent", 24, 0},
    {"_ZNK21CEventInteriorUseInfo7IsValidEP4CPed", 40, 6},
    {"_ZNK17CEventSignalAtPed7IsValidEP4CPed", 32, 6},
    {"_ZNK19CEventLeanOnVehicle7IsValidEP4CPed", 32, 6},
    {"_ZNK16CEventPassObject7IsValidEP4CPed", 32, 6},
    {"_ZNK19CEventVehicleDamage15GetSourceEntityEv", 48, 1},
    {"_ZNK19CEventVehicleDamage15IsCriminalEventEv", 48, 4},
    {"_ZNK19CEventVehicleDamage19ReportCriminalEventEP4CPed", 48, 5},
    {"_ZNK25CEventGotKnockedOverByCar15GetSourceEntityEv", 32, 1},
    {"_ZNK16CEventFireNearby17TakesPriorityOverERK6CEvent", 32, 0}};
  runMisc(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_misc_virtuals_7,
        "_ZNK15CEventAreaCodes17TakesPriorityOverERK6CEvent",
        "_ZNK21CEventLeaderEntryExit17TakesPriorityOverERK6CEvent",
        "_ZNK26CEventPlayerCommandToGroup17TakesPriorityOverERK6CEvent",
        "_ZNK15CEventEscalator17TakesPriorityOverERK6CEvent",
        "_ZNK12CEventDanger15GetSourceEntityEv",
        "_ZNK6CEvent17TakesPriorityOverERKS_",
        "_ZNK6CEvent27CanBeInterruptedBySameEventEv",
        "_ZNK6CEvent19HasEditableResponseEv",
        "_ZNK23CEventBuildingCollision27CanBeInterruptedBySameEventEv",
        "_ZNK21CEventLeaderEntryExit27CanBeInterruptedBySameEventEv") {
  static const Row kRows[] = {
    {"_ZNK15CEventAreaCodes17TakesPriorityOverERK6CEvent", 24, 0},
    {"_ZNK21CEventLeaderEntryExit17TakesPriorityOverERK6CEvent", 24, 0},
    {"_ZNK26CEventPlayerCommandToGroup17TakesPriorityOverERK6CEvent", 32, 0},
    {"_ZNK15CEventEscalator17TakesPriorityOverERK6CEvent", 16, 0},
    {"_ZNK12CEventDanger15GetSourceEntityEv", 40, 1},
    {"_ZNK6CEvent17TakesPriorityOverERKS_", 16, 0},
    {"_ZNK6CEvent27CanBeInterruptedBySameEventEv", 16, 3},
    {"_ZNK6CEvent19HasEditableResponseEv", 16, 8},
    {"_ZNK23CEventBuildingCollision27CanBeInterruptedBySameEventEv", 56, 3},
    {"_ZNK21CEventLeaderEntryExit27CanBeInterruptedBySameEventEv", 24, 3}};
  runMisc(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_misc_virtuals_8,
        "_ZNK26CEventPlayerCommandToGroup15GetSourceEntityEv",
        "_ZNK13CEventGunShot15GetSourceEntityEv",
        "_ZNK13CEventGunShot18GetLocalSoundLevelEv",
        "_ZNK13CEventGunShot27CanBeInterruptedBySameEventEv",
        "_ZNK19CEventDraggedOutCar15GetSourceEntityEv",
        "_ZNK19CEventDraggedOutCar18GetLocalSoundLevelEv",
        "_ZNK12CEventDamage18GetLocalSoundLevelEv",
        "_ZNK12CEventDamage27CanBeInterruptedBySameEventEv",
        "_ZNK13CEventDeadPed15GetSourceEntityEv",
        "_ZNK13CEventDeadPed18GetLocalSoundLevelEv") {
  static const Row kRows[] = {
    {"_ZNK26CEventPlayerCommandToGroup15GetSourceEntityEv", 32, 1},
    {"_ZNK13CEventGunShot15GetSourceEntityEv", 64, 1},
    {"_ZNK13CEventGunShot18GetLocalSoundLevelEv", 64, 2},
    {"_ZNK13CEventGunShot27CanBeInterruptedBySameEventEv", 64, 3},
    {"_ZNK19CEventDraggedOutCar15GetSourceEntityEv", 48, 1},
    {"_ZNK19CEventDraggedOutCar18GetLocalSoundLevelEv", 48, 2},
    {"_ZNK12CEventDamage18GetLocalSoundLevelEv", 80, 2},
    {"_ZNK12CEventDamage27CanBeInterruptedBySameEventEv", 80, 3},
    {"_ZNK13CEventDeadPed15GetSourceEntityEv", 40, 1},
    {"_ZNK13CEventDeadPed18GetLocalSoundLevelEv", 40, 2}};
  runMisc(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_misc_virtuals_9,
        "_ZNK16CEventGroupEvent18GetLocalSoundLevelEv",
        "_ZNK25CEventPotentialGetRunOver15GetSourceEntityEv",
        "_ZNK25CEventPotentialGetRunOver18GetLocalSoundLevelEv",
        "_ZNK26CEventPotentialWalkIntoPed15GetSourceEntityEv",
        "_ZNK22CEventVehicleHitAndRun15IsCriminalEventEv",
        "_ZNK22CEventVehicleHitAndRun19ReportCriminalEventEP4CPed",
        "_ZNK22CEventVehicleHitAndRun18GetLocalSoundLevelEv",
        "_ZNK25CEventPedEnteredMyVehicle15GetSourceEntityEv",
        "_ZNK25CEventPedEnteredMyVehicle18GetLocalSoundLevelEv",
        "_ZNK13CEventSexyPed15GetSourceEntityEv") {
  static const Row kRows[] = {
    {"_ZNK16CEventGroupEvent18GetLocalSoundLevelEv", 32, 2},
    {"_ZNK25CEventPotentialGetRunOver15GetSourceEntityEv", 32, 1},
    {"_ZNK25CEventPotentialGetRunOver18GetLocalSoundLevelEv", 32, 2},
    {"_ZNK26CEventPotentialWalkIntoPed15GetSourceEntityEv", 48, 1},
    {"_ZNK22CEventVehicleHitAndRun15IsCriminalEventEv", 32, 4},
    {"_ZNK22CEventVehicleHitAndRun19ReportCriminalEventEP4CPed", 32, 5},
    {"_ZNK22CEventVehicleHitAndRun18GetLocalSoundLevelEv", 32, 2},
    {"_ZNK25CEventPedEnteredMyVehicle15GetSourceEntityEv", 48, 1},
    {"_ZNK25CEventPedEnteredMyVehicle18GetLocalSoundLevelEv", 48, 2},
    {"_ZNK13CEventSexyPed15GetSourceEntityEv", 32, 1}};
  runMisc(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_misc_virtuals_10,
        "_ZNK18CEventKnockOffBike18GetLocalSoundLevelEv",
        "_ZNK16CEventGunAimedAt15GetSourceEntityEv",
        "_ZNK19CEventVehicleOnFire18GetLocalSoundLevelEv",
        "_ZNK22CEventHitByWaterCannon18GetLocalSoundLevelEv",
        "_ZNK16CEventStuckInAir27CanBeInterruptedBySameEventEv",
        "_ZNK19CEventVehicleDamage18GetLocalSoundLevelEv",
        "_ZNK25CEventGotKnockedOverByCar18GetLocalSoundLevelEv",
        "_ZNK22CEventGunShotWhizzedBy27CanBeInterruptedBySameEventEv",
        "_ZNK21CEventSeenPanickedPed15GetSourceEntityEv",
        "_ZNK16CEventSoundQuiet15GetSourceEntityEv") {
  static const Row kRows[] = {
    {"_ZNK18CEventKnockOffBike18GetLocalSoundLevelEv", 80, 2},
    {"_ZNK16CEventGunAimedAt15GetSourceEntityEv", 32, 1},
    {"_ZNK19CEventVehicleOnFire18GetLocalSoundLevelEv", 32, 2},
    {"_ZNK22CEventHitByWaterCannon18GetLocalSoundLevelEv", 40, 2},
    {"_ZNK16CEventStuckInAir27CanBeInterruptedBySameEventEv", 24, 3},
    {"_ZNK19CEventVehicleDamage18GetLocalSoundLevelEv", 48, 2},
    {"_ZNK25CEventGotKnockedOverByCar18GetLocalSoundLevelEv", 32, 2},
    {"_ZNK22CEventGunShotWhizzedBy27CanBeInterruptedBySameEventEv", 64, 3},
    {"_ZNK21CEventSeenPanickedPed15GetSourceEntityEv", 32, 1},
    {"_ZNK16CEventSoundQuiet15GetSourceEntityEv", 56, 1}};
  runMisc(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_misc_virtuals_11,
        "_ZNK16CEventSoundQuiet18GetLocalSoundLevelEv",
        "_ZNK16CEventSoundQuiet27CanBeInterruptedBySameEventEv",
        "_ZNK33CEventAcquaintancePedHateBadlyLit27CanBeInterruptedBySameEventEv",
        "_ZNK12CEventOnFire18GetLocalSoundLevelEv") {
  static const Row kRows[] = {
    {"_ZNK16CEventSoundQuiet18GetLocalSoundLevelEv", 56, 2},
    {"_ZNK16CEventSoundQuiet27CanBeInterruptedBySameEventEv", 56, 3},
    {"_ZNK33CEventAcquaintancePedHateBadlyLit27CanBeInterruptedBySameEventEv", 48, 3},
    {"_ZNK12CEventOnFire18GetLocalSoundLevelEv", 16, 2}};
  runMisc(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_ctors_dtors,
    "_ZN30CEventLeaderEnteredCarAsDriverD2Ev",
    "_ZN13CEventGunShotC1EP7CEntity7CVectorS2_b",
    "_ZN13CEventGunShotC2EP7CEntity7CVectorS2_b",
    "_ZN13CEventGunShotD1Ev",
    "_ZN13CEventGunShotD2Ev",
    "_ZN22CEventGunShotWhizzedByD1Ev",
    "_ZN22CEventGunShotWhizzedByD2Ev",
    "_ZN22CEventVehicleCollisionC1EtfPK8CVehicleRK7CVectorS5_it",
    "_ZN22CEventVehicleCollisionC2EtfPK8CVehicleRK7CVectorS5_it",
    "_ZN22CEventVehicleCollisionD1Ev",
    "_ZN22CEventVehicleCollisionD2Ev",
    "_ZN25CEventPedCollisionWithPedC1EtfPK4CPedRK7CVectorS5_ii",
    "_ZN25CEventPedCollisionWithPedC2EtfPK4CPedRK7CVectorS5_ii",
    "_ZN25CEventPedCollisionWithPedD1Ev",
    "_ZN25CEventPedCollisionWithPedD2Ev",
    "_ZN21CEventObjectCollisionC1EtfPK7CObjectRK7CVectorS5_i",
    "_ZN21CEventObjectCollisionC2EtfPK7CObjectRK7CVectorS5_i",
    "_ZN21CEventObjectCollisionD1Ev",
    "_ZN21CEventObjectCollisionD2Ev",
    "_ZN23CEventBuildingCollisionC1EtfPK9CBuildingRK7CVectorS5_i",
    "_ZN23CEventBuildingCollisionC2EtfPK9CBuildingRK7CVectorS5_i",
    "_ZN19CEventDraggedOutCarC1EPK8CVehiclePK4CPedb",
    "_ZN19CEventDraggedOutCarC2EPK8CVehiclePK4CPedb",
    "_ZN19CEventDraggedOutCarD1Ev",
    "_ZN19CEventDraggedOutCarD2Ev",
    "_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb",
    "_ZN12CEventDamageC2EP7CEntityj11eWeaponType14ePedPieceTypeshbb",
    "_ZN12CEventDamageD1Ev",
    "_ZN12CEventDamageD2Ev",
    "_ZN12CEventDamageC1ERKS_",
    "_ZN12CEventDamageC2ERKS_",
    "_ZN11CEventDeathC1Eb",
    "_ZN11CEventDeathC2Eb",
    "_ZN11CEventDeathC1Ebi",
    "_ZN11CEventDeathC2Ebi",
    "_ZN13CEventDeadPedC1EP4CPedbi",
    "_ZN13CEventDeadPedC2EP4CPedbi",
    "_ZN13CEventDeadPedD1Ev",
    "_ZN13CEventDeadPedD2Ev",
    "_ZN16CEventGroupEventC1EP4CPedP6CEvent",
    "_ZN16CEventGroupEventC2EP4CPedP6CEvent",
    "_ZN16CEventGroupEventD1Ev",
    "_ZN16CEventGroupEventD2Ev",
    "_ZN25CEventPotentialGetRunOverC1EP8CVehicle",
    "_ZN25CEventPotentialGetRunOverC2EP8CVehicle",
    "_ZN25CEventPotentialGetRunOverD1Ev",
    "_ZN25CEventPotentialGetRunOverD2Ev",
    "_ZN30CEventPotentialWalkIntoVehicleC1EP8CVehiclei",
    "_ZN30CEventPotentialWalkIntoVehicleC2EP8CVehiclei",
    "_ZN30CEventPotentialWalkIntoVehicleD1Ev",
    "_ZN30CEventPotentialWalkIntoVehicleD2Ev",
    "_ZN29CEventPotentialWalkIntoObjectC1EP7CObjecti",
    "_ZN29CEventPotentialWalkIntoObjectC2EP7CObjecti",
    "_ZN29CEventPotentialWalkIntoObjectD1Ev",
    "_ZN29CEventPotentialWalkIntoObjectD2Ev",
    "_ZN26CEventPotentialWalkIntoPedC1EP4CPedRK7CVectori",
    "_ZN26CEventPotentialWalkIntoPedC2EP4CPedRK7CVectori",
    "_ZN26CEventPotentialWalkIntoPedD1Ev",
    "_ZN26CEventPotentialWalkIntoPedD2Ev",
    "_ZN22CEventVehicleHitAndRunC1EP4CPedP8CVehicle",
    "_ZN22CEventVehicleHitAndRunC2EP4CPedP8CVehicle",
    "_ZN22CEventVehicleHitAndRunD1Ev",
    "_ZN22CEventVehicleHitAndRunD2Ev",
    "_ZN25CEventPedEnteredMyVehicleC1EPK4CPedPK8CVehiclei",
    "_ZN25CEventPedEnteredMyVehicleC2EPK4CPedPK8CVehiclei",
    "_ZN25CEventPedEnteredMyVehicleD1Ev",
    "_ZN25CEventPedEnteredMyVehicleD2Ev",
    "_ZN13CEventRevivedC1Ev",
    "_ZN13CEventRevivedC2Ev",
    "_ZN17CEventChatPartnerC1EbP4CPed",
    "_ZN17CEventChatPartnerC2EbP4CPed",
    "_ZN17CEventChatPartnerD1Ev",
    "_ZN17CEventChatPartnerD2Ev",
    "_ZN13CEventSexyPedC1EP4CPed",
    "_ZN13CEventSexyPedC2EP4CPed",
    "_ZN13CEventSexyPedD1Ev",
    "_ZN13CEventSexyPedD2Ev",
    "_ZN17CEventSexyVehicleC1EP8CVehicle",
    "_ZN17CEventSexyVehicleC2EP8CVehicle",
    "_ZN17CEventSexyVehicleD1Ev",
    "_ZN17CEventSexyVehicleD2Ev",
    "_ZN16CEventPedToChaseC1EP4CPed",
    "_ZN16CEventPedToChaseC2EP4CPed",
    "_ZN16CEventPedToChaseD1Ev",
    "_ZN16CEventPedToChaseD2Ev",
    "_ZN15CEventPedToFleeC1EP4CPed",
    "_ZN15CEventPedToFleeC2EP4CPed",
    "_ZN15CEventPedToFleeD1Ev",
    "_ZN15CEventPedToFleeD2Ev",
    "_ZN15CEventAttractorC1EP9C2dEffectP7CEntityh",
    "_ZN15CEventAttractorC2EP9C2dEffectP7CEntityh",
    "_ZN15CEventAttractorD1Ev",
    "_ZN15CEventAttractorD2Ev",
    "_ZN20CEventVehicleToStealC1EP8CVehicle",
    "_ZN20CEventVehicleToStealC2EP8CVehicle",
    "_ZN20CEventVehicleToStealD1Ev",
    "_ZN20CEventVehicleToStealD2Ev",
    "_ZN21CEventAcquaintancePedC2EP4CPed",
    "_ZN19CEventVehicleThreatC1EP8CVehicle",
    "_ZN19CEventVehicleThreatC2EP8CVehicle",
    "_ZN19CEventVehicleThreatD1Ev",
    "_ZN19CEventVehicleThreatD2Ev",
    "_ZN18CEventKnockOffBikeC1Ev",
    "_ZN18CEventKnockOffBikeC2Ev",
    "_ZN18CEventKnockOffBikeC1EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb",
    "_ZN18CEventKnockOffBikeC2EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb",
    "_ZN18CEventKnockOffBikeC1ERKS_",
    "_ZN18CEventKnockOffBikeC2ERKS_",
    "_ZN18CEventKnockOffBikeD1Ev",
    "_ZN18CEventKnockOffBikeD2Ev",
    "_ZN16CEventGunAimedAtC1EP4CPed",
    "_ZN16CEventGunAimedAtC2EP4CPed",
    "_ZN16CEventGunAimedAtD1Ev",
    "_ZN16CEventGunAimedAtD2Ev",
    "_ZN19CEventScriptCommandC1EiP5CTaskb",
    "_ZN19CEventScriptCommandC2EiP5CTaskb",
    "_ZN19CEventScriptCommandD1Ev",
    "_ZN19CEventScriptCommandD2Ev",
    "_ZN11CEventInAirC1Ev",
    "_ZN11CEventInAirC2Ev",
    "_ZN17CEventVehicleDiedC1EP8CVehicle",
    "_ZN17CEventVehicleDiedC2EP8CVehicle",
    "_ZN17CEventVehicleDiedD1Ev",
    "_ZN17CEventVehicleDiedD2Ev",
    "_ZN19CEventVehicleOnFireC1EP8CVehicle",
    "_ZN19CEventVehicleOnFireC2EP8CVehicle",
    "_ZN19CEventVehicleOnFireD1Ev",
    "_ZN19CEventVehicleOnFireD2Ev",
    "_ZN22CEventHitByWaterCannonC1ERK7CVectorS2_",
    "_ZN22CEventHitByWaterCannonC2ERK7CVectorS2_",
    "_ZN13CEventInWaterC1Ef",
    "_ZN13CEventInWaterC2Ef",
    "_ZN16CEventStuckInAirC1EP4CPed",
    "_ZN16CEventStuckInAirC2EP4CPed",
    "_ZN16CEventStuckInAirD1Ev",
    "_ZN16CEventStuckInAirD2Ev",
    "_ZN23CEventCopCarBeingStolenC1EP4CPedP8CVehicle",
    "_ZN23CEventCopCarBeingStolenC2EP4CPedP8CVehicle",
    "_ZN23CEventCopCarBeingStolenD1Ev",
    "_ZN23CEventCopCarBeingStolenD2Ev",
    "_ZN19CEventVehicleDamageC2EP8CVehicleP7CEntity11eWeaponType",
    "_ZN19CEventVehicleDamageD1Ev",
    "_ZN19CEventVehicleDamageD2Ev",
    "_ZN13CEventSpecialC1Ev",
    "_ZN13CEventSpecialC2Ev",
    "_ZN25CEventGotKnockedOverByCarC1EP8CVehicle",
    "_ZN25CEventGotKnockedOverByCarC2EP8CVehicle",
    "_ZN25CEventGotKnockedOverByCarD1Ev",
    "_ZN25CEventGotKnockedOverByCarD2Ev",
    "_ZN19CEventCarUpsideDownC1EP8CVehicle",
    "_ZN19CEventCarUpsideDownC2EP8CVehicle",
    "_ZN19CEventCarUpsideDownD1Ev",
    "_ZN19CEventCarUpsideDownD2Ev",
    "_ZN27CEventPotentialWalkIntoFireC1ERK7CVectorfi",
    "_ZN27CEventPotentialWalkIntoFireC2ERK7CVectorfi",
    "_ZN16CEventFireNearbyC1ERK7CVector",
    "_ZN16CEventFireNearbyC2ERK7CVector",
    "_ZN22CEventGunShotWhizzedByC1EP7CEntityRK7CVectorS4_b",
    "_ZN22CEventGunShotWhizzedByC2EP7CEntityRK7CVectorS4_b",
    "_ZN21CEventSeenPanickedPedC1EP4CPed",
    "_ZN21CEventSeenPanickedPedC2EP4CPed",
    "_ZN21CEventSeenPanickedPedD1Ev",
    "_ZN21CEventSeenPanickedPedD2Ev",
    "_ZN15CEventAreaCodesC1EP4CPed",
    "_ZN15CEventAreaCodesC2EP4CPed",
    "_ZN26CEventPlayerCommandToGroupC2EiP4CPed",
    "_ZN12CEventDangerC1EP7CEntityf",
    "_ZN12CEventDangerC2EP7CEntityf",
    "_ZN12CEventDangerD1Ev",
    "_ZN12CEventDangerD2Ev",
    "_ZN21CEventAcquaintancePedD1Ev",
    "_ZN21CEventAcquaintancePedD2Ev",
    "_ZN23CEventBuildingCollisionD1Ev",
    "_ZN23CEventBuildingCollisionD2Ev",
    "_ZN15CEventAreaCodesD1Ev",
    "_ZN15CEventAreaCodesD2Ev",
    "_ZN26CEventPlayerCommandToGroupD1Ev",
    "_ZN26CEventPlayerCommandToGroupD2Ev",
    "_ZN11CEventDeathD1Ev",
    "_ZN11CEventDeathD2Ev",
    "_ZN11CEventInAirD1Ev",
    "_ZN11CEventInAirD2Ev",
    "_ZN13CEventInWaterD1Ev",
    "_ZN13CEventInWaterD2Ev",
    "_ZN13CEventRevivedD1Ev",
    "_ZN13CEventRevivedD2Ev",
    "_ZN13CEventSpecialD1Ev",
    "_ZN13CEventSpecialD2Ev",
    "_ZN16CEventFireNearbyD1Ev",
    "_ZN16CEventFireNearbyD2Ev",
    "_ZN22CEventHitByWaterCannonD1Ev",
    "_ZN22CEventHitByWaterCannonD2Ev",
    "_ZN27CEventPotentialWalkIntoFireD1Ev",
    "_ZN27CEventPotentialWalkIntoFireD2Ev",
    "_ZN16CEventSoundQuietD2Ev",
    "_ZN23CEventCreatePartnerTaskD2Ev",
    "_ZN25CEventDontJoinPlayerGroupD2Ev",
    "_ZN19CEventNewGangMemberD2Ev",
    "_ZN16CEventPassObjectD2Ev",
    "_ZN19CEventLeanOnVehicleD2Ev") {
  static const Row kRows[] = {
    {"_ZN30CEventLeaderEnteredCarAsDriverD2Ev", 32, 50},
    {"_ZN13CEventGunShotC1EP7CEntity7CVectorS2_b", 64, 20},
    {"_ZN13CEventGunShotC2EP7CEntity7CVectorS2_b", 64, 20},
    {"_ZN13CEventGunShotD1Ev", 64, 50},
    {"_ZN13CEventGunShotD2Ev", 64, 50},
    {"_ZN22CEventGunShotWhizzedByD1Ev", 64, 50},
    {"_ZN22CEventGunShotWhizzedByD2Ev", 64, 50},
    {"_ZN22CEventVehicleCollisionC1EtfPK8CVehicleRK7CVectorS5_it", 64, 22},
    {"_ZN22CEventVehicleCollisionC2EtfPK8CVehicleRK7CVectorS5_it", 64, 22},
    {"_ZN22CEventVehicleCollisionD1Ev", 64, 50},
    {"_ZN22CEventVehicleCollisionD2Ev", 64, 50},
    {"_ZN25CEventPedCollisionWithPedC1EtfPK4CPedRK7CVectorS5_ii", 64, 23},
    {"_ZN25CEventPedCollisionWithPedC2EtfPK4CPedRK7CVectorS5_ii", 64, 23},
    {"_ZN25CEventPedCollisionWithPedD1Ev", 64, 50},
    {"_ZN25CEventPedCollisionWithPedD2Ev", 64, 50},
    {"_ZN21CEventObjectCollisionC1EtfPK7CObjectRK7CVectorS5_i", 56, 24},
    {"_ZN21CEventObjectCollisionC2EtfPK7CObjectRK7CVectorS5_i", 56, 24},
    {"_ZN21CEventObjectCollisionD1Ev", 56, 50},
    {"_ZN21CEventObjectCollisionD2Ev", 56, 50},
    {"_ZN23CEventBuildingCollisionC1EtfPK9CBuildingRK7CVectorS5_i", 56, 24},
    {"_ZN23CEventBuildingCollisionC2EtfPK9CBuildingRK7CVectorS5_i", 56, 24},
    {"_ZN19CEventDraggedOutCarC1EPK8CVehiclePK4CPedb", 48, 8},
    {"_ZN19CEventDraggedOutCarC2EPK8CVehiclePK4CPedb", 48, 8},
    {"_ZN19CEventDraggedOutCarD1Ev", 48, 50},
    {"_ZN19CEventDraggedOutCarD2Ev", 48, 50},
    {"_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb", 80, 25},
    {"_ZN12CEventDamageC2EP7CEntityj11eWeaponType14ePedPieceTypeshbb", 80, 25},
    {"_ZN12CEventDamageD1Ev", 80, 50},
    {"_ZN12CEventDamageD2Ev", 80, 50},
    {"_ZN12CEventDamageC1ERKS_", 80, 26},
    {"_ZN12CEventDamageC2ERKS_", 80, 26},
    {"_ZN11CEventDeathC1Eb", 24, 2},
    {"_ZN11CEventDeathC2Eb", 24, 2},
    {"_ZN11CEventDeathC1Ebi", 24, 4},
    {"_ZN11CEventDeathC2Ebi", 24, 4},
    {"_ZN13CEventDeadPedC1EP4CPedbi", 40, 6},
    {"_ZN13CEventDeadPedC2EP4CPedbi", 40, 6},
    {"_ZN13CEventDeadPedD1Ev", 40, 50},
    {"_ZN13CEventDeadPedD2Ev", 40, 50},
    {"_ZN16CEventGroupEventC1EP4CPedP6CEvent", 32, 19},
    {"_ZN16CEventGroupEventC2EP4CPedP6CEvent", 32, 19},
    {"_ZN16CEventGroupEventD1Ev", 32, 50},
    {"_ZN16CEventGroupEventD2Ev", 32, 50},
    {"_ZN25CEventPotentialGetRunOverC1EP8CVehicle", 32, 1},
    {"_ZN25CEventPotentialGetRunOverC2EP8CVehicle", 32, 1},
    {"_ZN25CEventPotentialGetRunOverD1Ev", 32, 50},
    {"_ZN25CEventPotentialGetRunOverD2Ev", 32, 50},
    {"_ZN30CEventPotentialWalkIntoVehicleC1EP8CVehiclei", 40, 11},
    {"_ZN30CEventPotentialWalkIntoVehicleC2EP8CVehiclei", 40, 11},
    {"_ZN30CEventPotentialWalkIntoVehicleD1Ev", 40, 50},
    {"_ZN30CEventPotentialWalkIntoVehicleD2Ev", 40, 50},
    {"_ZN29CEventPotentialWalkIntoObjectC1EP7CObjecti", 40, 11},
    {"_ZN29CEventPotentialWalkIntoObjectC2EP7CObjecti", 40, 11},
    {"_ZN29CEventPotentialWalkIntoObjectD1Ev", 40, 50},
    {"_ZN29CEventPotentialWalkIntoObjectD2Ev", 40, 50},
    {"_ZN26CEventPotentialWalkIntoPedC1EP4CPedRK7CVectori", 48, 16},
    {"_ZN26CEventPotentialWalkIntoPedC2EP4CPedRK7CVectori", 48, 16},
    {"_ZN26CEventPotentialWalkIntoPedD1Ev", 48, 50},
    {"_ZN26CEventPotentialWalkIntoPedD2Ev", 48, 50},
    {"_ZN22CEventVehicleHitAndRunC1EP4CPedP8CVehicle", 32, 7},
    {"_ZN22CEventVehicleHitAndRunC2EP4CPedP8CVehicle", 32, 7},
    {"_ZN22CEventVehicleHitAndRunD1Ev", 32, 50},
    {"_ZN22CEventVehicleHitAndRunD2Ev", 32, 50},
    {"_ZN25CEventPedEnteredMyVehicleC1EPK4CPedPK8CVehiclei", 48, 17},
    {"_ZN25CEventPedEnteredMyVehicleC2EPK4CPedPK8CVehiclei", 48, 17},
    {"_ZN25CEventPedEnteredMyVehicleD1Ev", 48, 50},
    {"_ZN25CEventPedEnteredMyVehicleD2Ev", 48, 50},
    {"_ZN13CEventRevivedC1Ev", 16, 0},
    {"_ZN13CEventRevivedC2Ev", 16, 0},
    {"_ZN17CEventChatPartnerC1EbP4CPed", 24, 5},
    {"_ZN17CEventChatPartnerC2EbP4CPed", 24, 5},
    {"_ZN17CEventChatPartnerD1Ev", 24, 50},
    {"_ZN17CEventChatPartnerD2Ev", 24, 50},
    {"_ZN13CEventSexyPedC1EP4CPed", 32, 1},
    {"_ZN13CEventSexyPedC2EP4CPed", 32, 1},
    {"_ZN13CEventSexyPedD1Ev", 32, 50},
    {"_ZN13CEventSexyPedD2Ev", 32, 50},
    {"_ZN17CEventSexyVehicleC1EP8CVehicle", 24, 1},
    {"_ZN17CEventSexyVehicleC2EP8CVehicle", 24, 1},
    {"_ZN17CEventSexyVehicleD1Ev", 24, 50},
    {"_ZN17CEventSexyVehicleD2Ev", 24, 50},
    {"_ZN16CEventPedToChaseC1EP4CPed", 24, 1},
    {"_ZN16CEventPedToChaseC2EP4CPed", 24, 1},
    {"_ZN16CEventPedToChaseD1Ev", 24, 50},
    {"_ZN16CEventPedToChaseD2Ev", 24, 50},
    {"_ZN15CEventPedToFleeC1EP4CPed", 24, 1},
    {"_ZN15CEventPedToFleeC2EP4CPed", 24, 1},
    {"_ZN15CEventPedToFleeD1Ev", 24, 50},
    {"_ZN15CEventPedToFleeD2Ev", 24, 50},
    {"_ZN15CEventAttractorC1EP9C2dEffectP7CEntityh", 48, 9},
    {"_ZN15CEventAttractorC2EP9C2dEffectP7CEntityh", 48, 9},
    {"_ZN15CEventAttractorD1Ev", 48, 50},
    {"_ZN15CEventAttractorD2Ev", 48, 50},
    {"_ZN20CEventVehicleToStealC1EP8CVehicle", 24, 1},
    {"_ZN20CEventVehicleToStealC2EP8CVehicle", 24, 1},
    {"_ZN20CEventVehicleToStealD1Ev", 24, 50},
    {"_ZN20CEventVehicleToStealD2Ev", 24, 50},
    {"_ZN21CEventAcquaintancePedC2EP4CPed", 32, 1},
    {"_ZN19CEventVehicleThreatC1EP8CVehicle", 32, 1},
    {"_ZN19CEventVehicleThreatC2EP8CVehicle", 32, 1},
    {"_ZN19CEventVehicleThreatD1Ev", 32, 50},
    {"_ZN19CEventVehicleThreatD2Ev", 32, 50},
    {"_ZN18CEventKnockOffBikeC1Ev", 80, 0},
    {"_ZN18CEventKnockOffBikeC2Ev", 80, 0},
    {"_ZN18CEventKnockOffBikeC1EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb", 80, 27},
    {"_ZN18CEventKnockOffBikeC2EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb", 80, 27},
    {"_ZN18CEventKnockOffBikeC1ERKS_", 80, 28},
    {"_ZN18CEventKnockOffBikeC2ERKS_", 80, 28},
    {"_ZN18CEventKnockOffBikeD1Ev", 80, 50},
    {"_ZN18CEventKnockOffBikeD2Ev", 80, 50},
    {"_ZN16CEventGunAimedAtC1EP4CPed", 32, 1},
    {"_ZN16CEventGunAimedAtC2EP4CPed", 32, 1},
    {"_ZN16CEventGunAimedAtD1Ev", 32, 50},
    {"_ZN16CEventGunAimedAtD2Ev", 32, 50},
    {"_ZN19CEventScriptCommandC1EiP5CTaskb", 40, 18},
    {"_ZN19CEventScriptCommandC2EiP5CTaskb", 40, 18},
    {"_ZN19CEventScriptCommandD1Ev", 40, 50},
    {"_ZN19CEventScriptCommandD2Ev", 40, 50},
    {"_ZN11CEventInAirC1Ev", 16, 0},
    {"_ZN11CEventInAirC2Ev", 16, 0},
    {"_ZN17CEventVehicleDiedC1EP8CVehicle", 32, 1},
    {"_ZN17CEventVehicleDiedC2EP8CVehicle", 32, 1},
    {"_ZN17CEventVehicleDiedD1Ev", 32, 50},
    {"_ZN17CEventVehicleDiedD2Ev", 32, 50},
    {"_ZN19CEventVehicleOnFireC1EP8CVehicle", 32, 1},
    {"_ZN19CEventVehicleOnFireC2EP8CVehicle", 32, 1},
    {"_ZN19CEventVehicleOnFireD1Ev", 32, 50},
    {"_ZN19CEventVehicleOnFireD2Ev", 32, 50},
    {"_ZN22CEventHitByWaterCannonC1ERK7CVectorS2_", 40, 15},
    {"_ZN22CEventHitByWaterCannonC2ERK7CVectorS2_", 40, 15},
    {"_ZN13CEventInWaterC1Ef", 24, 3},
    {"_ZN13CEventInWaterC2Ef", 24, 3},
    {"_ZN16CEventStuckInAirC1EP4CPed", 24, 1},
    {"_ZN16CEventStuckInAirC2EP4CPed", 24, 1},
    {"_ZN16CEventStuckInAirD1Ev", 24, 50},
    {"_ZN16CEventStuckInAirD2Ev", 24, 50},
    {"_ZN23CEventCopCarBeingStolenC1EP4CPedP8CVehicle", 32, 7},
    {"_ZN23CEventCopCarBeingStolenC2EP4CPedP8CVehicle", 32, 7},
    {"_ZN23CEventCopCarBeingStolenD1Ev", 32, 50},
    {"_ZN23CEventCopCarBeingStolenD2Ev", 32, 50},
    {"_ZN19CEventVehicleDamageC2EP8CVehicleP7CEntity11eWeaponType", 48, 29},
    {"_ZN19CEventVehicleDamageD1Ev", 48, 50},
    {"_ZN19CEventVehicleDamageD2Ev", 48, 50},
    {"_ZN13CEventSpecialC1Ev", 24, 0},
    {"_ZN13CEventSpecialC2Ev", 24, 0},
    {"_ZN25CEventGotKnockedOverByCarC1EP8CVehicle", 32, 1},
    {"_ZN25CEventGotKnockedOverByCarC2EP8CVehicle", 32, 1},
    {"_ZN25CEventGotKnockedOverByCarD1Ev", 32, 50},
    {"_ZN25CEventGotKnockedOverByCarD2Ev", 32, 50},
    {"_ZN19CEventCarUpsideDownC1EP8CVehicle", 24, 1},
    {"_ZN19CEventCarUpsideDownC2EP8CVehicle", 24, 1},
    {"_ZN19CEventCarUpsideDownD1Ev", 24, 50},
    {"_ZN19CEventCarUpsideDownD2Ev", 24, 50},
    {"_ZN27CEventPotentialWalkIntoFireC1ERK7CVectorfi", 48, 14},
    {"_ZN27CEventPotentialWalkIntoFireC2ERK7CVectorfi", 48, 14},
    {"_ZN16CEventFireNearbyC1ERK7CVector", 32, 13},
    {"_ZN16CEventFireNearbyC2ERK7CVector", 32, 13},
    {"_ZN22CEventGunShotWhizzedByC1EP7CEntityRK7CVectorS4_b", 64, 21},
    {"_ZN22CEventGunShotWhizzedByC2EP7CEntityRK7CVectorS4_b", 64, 21},
    {"_ZN21CEventSeenPanickedPedC1EP4CPed", 32, 1},
    {"_ZN21CEventSeenPanickedPedC2EP4CPed", 32, 1},
    {"_ZN21CEventSeenPanickedPedD1Ev", 32, 50},
    {"_ZN21CEventSeenPanickedPedD2Ev", 32, 50},
    {"_ZN15CEventAreaCodesC1EP4CPed", 24, 1},
    {"_ZN15CEventAreaCodesC2EP4CPed", 24, 1},
    {"_ZN26CEventPlayerCommandToGroupC2EiP4CPed", 32, 10},
    {"_ZN12CEventDangerC1EP7CEntityf", 40, 12},
    {"_ZN12CEventDangerC2EP7CEntityf", 40, 12},
    {"_ZN12CEventDangerD1Ev", 40, 50},
    {"_ZN12CEventDangerD2Ev", 40, 50},
    {"_ZN21CEventAcquaintancePedD1Ev", 32, 50},
    {"_ZN21CEventAcquaintancePedD2Ev", 32, 50},
    {"_ZN23CEventBuildingCollisionD1Ev", 56, 50},
    {"_ZN23CEventBuildingCollisionD2Ev", 56, 50},
    {"_ZN15CEventAreaCodesD1Ev", 24, 50},
    {"_ZN15CEventAreaCodesD2Ev", 24, 50},
    {"_ZN26CEventPlayerCommandToGroupD1Ev", 32, 50},
    {"_ZN26CEventPlayerCommandToGroupD2Ev", 32, 50},
    {"_ZN11CEventDeathD1Ev", 24, 50},
    {"_ZN11CEventDeathD2Ev", 24, 50},
    {"_ZN11CEventInAirD1Ev", 16, 50},
    {"_ZN11CEventInAirD2Ev", 16, 50},
    {"_ZN13CEventInWaterD1Ev", 24, 50},
    {"_ZN13CEventInWaterD2Ev", 24, 50},
    {"_ZN13CEventRevivedD1Ev", 16, 50},
    {"_ZN13CEventRevivedD2Ev", 16, 50},
    {"_ZN13CEventSpecialD1Ev", 24, 50},
    {"_ZN13CEventSpecialD2Ev", 24, 50},
    {"_ZN16CEventFireNearbyD1Ev", 32, 50},
    {"_ZN16CEventFireNearbyD2Ev", 32, 50},
    {"_ZN22CEventHitByWaterCannonD1Ev", 40, 50},
    {"_ZN22CEventHitByWaterCannonD2Ev", 40, 50},
    {"_ZN27CEventPotentialWalkIntoFireD1Ev", 48, 50},
    {"_ZN27CEventPotentialWalkIntoFireD2Ev", 48, 50},
    {"_ZN16CEventSoundQuietD2Ev", 56, 50},
    {"_ZN23CEventCreatePartnerTaskD2Ev", 40, 50},
    {"_ZN25CEventDontJoinPlayerGroupD2Ev", 24, 50},
    {"_ZN19CEventNewGangMemberD2Ev", 24, 50},
    {"_ZN16CEventPassObjectD2Ev", 32, 50},
    {"_ZN19CEventLeanOnVehicleD2Ev", 32, 50}};
  runCtors(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_clone,
    "_ZNK25CEventAcquaintancePedHate13CloneEditableEv",
    "_ZNK30CEventLeaderEnteredCarAsDriver13CloneEditableEv",
    "_ZNK12CEventDamage13CloneEditableEv",
    "_ZNK19CEventScriptCommand5CloneEv",
    "_ZNK13CEventSeenCop13CloneEditableEv",
    "_ZNK21CEventLeaderEntryExit5CloneEv",
    "_ZNK13CEventGunShot13CloneEditableEv",
    "_ZNK22CEventVehicleCollision5CloneEv",
    "_ZNK25CEventPedCollisionWithPed5CloneEv",
    "_ZNK21CEventObjectCollision5CloneEv",
    "_ZNK23CEventBuildingCollision5CloneEv",
    "_ZNK19CEventDraggedOutCar13CloneEditableEv",
    "_ZNK11CEventDeath5CloneEv",
    "_ZNK13CEventDeadPed13CloneEditableEv",
    "_ZNK16CEventGroupEvent5CloneEv",
    "_ZNK25CEventPotentialGetRunOver13CloneEditableEv",
    "_ZNK30CEventPotentialWalkIntoVehicle13CloneEditableEv",
    "_ZNK29CEventPotentialWalkIntoObject13CloneEditableEv",
    "_ZNK26CEventPotentialWalkIntoPed13CloneEditableEv",
    "_ZNK22CEventVehicleHitAndRun5CloneEv",
    "_ZNK25CEventPedEnteredMyVehicle13CloneEditableEv",
    "_ZNK13CEventRevived5CloneEv",
    "_ZNK17CEventChatPartner5CloneEv",
    "_ZNK13CEventSexyPed13CloneEditableEv",
    "_ZNK17CEventSexyVehicle5CloneEv",
    "_ZNK16CEventPedToChase5CloneEv",
    "_ZNK15CEventPedToFlee5CloneEv",
    "_ZNK15CEventAttractor13CloneEditableEv",
    "_ZNK20CEventVehicleToSteal5CloneEv",
    "_ZNK19CEventVehicleThreat13CloneEditableEv",
    "_ZNK18CEventKnockOffBike5CloneEv",
    "_ZNK16CEventGunAimedAt13CloneEditableEv",
    "_ZNK11CEventInAir5CloneEv",
    "_ZNK17CEventVehicleDied5CloneEv",
    "_ZNK19CEventVehicleOnFire13CloneEditableEv",
    "_ZNK22CEventHitByWaterCannon5CloneEv",
    "_ZNK13CEventInWater5CloneEv",
    "_ZNK16CEventStuckInAir5CloneEv",
    "_ZNK23CEventCopCarBeingStolen5CloneEv",
    "_ZNK13CEventSpecial13CloneEditableEv",
    "_ZNK25CEventGotKnockedOverByCar13CloneEditableEv",
    "_ZNK19CEventCarUpsideDown5CloneEv",
    "_ZNK27CEventPotentialWalkIntoFire13CloneEditableEv",
    "_ZNK16CEventFireNearby13CloneEditableEv",
    "_ZNK22CEventGunShotWhizzedBy13CloneEditableEv",
    "_ZNK21CEventSeenPanickedPed13CloneEditableEv",
    "_ZNK15CEventAreaCodes5CloneEv",
    "_ZNK12CEventDanger13CloneEditableEv",
    "_ZNK29CEventLeaderExitedCarAsDriver13CloneEditableEv",
    "_ZNK16CEventSoundQuiet13CloneEditableEv",
    "_ZNK23CEventCreatePartnerTask5CloneEv",
    "_ZNK32CEventPlayerCommandToGroupAttack13CloneEditableEv",
    "_ZNK28CEventAcquaintancePedRespect13CloneEditableEv",
    "_ZNK25CEventAcquaintancePedLike13CloneEditableEv",
    "_ZNK28CEventAcquaintancePedDislike13CloneEditableEv",
    "_ZNK33CEventAcquaintancePedHateBadlyLit13CloneEditableEv",
    "_ZNK15CEventHealthLow13CloneEditableEv",
    "_ZNK21CEventHealthReallyLow13CloneEditableEv",
    "_ZNK22CEventLowAngerAtPlayer13CloneEditableEv",
    "_ZNK23CEventHighAngerAtPlayer13CloneEditableEv",
    "_ZNK12CEventOnFire5CloneEv",
    "_ZNK15CEventEscalator5CloneEv",
    "_ZNK23CEventScriptedAttractor13CloneEditableEv",
    "_ZNK28CEventPlayerCollisionWithPed5CloneEv",
    "_ZNK28CEventPedCollisionWithPlayer5CloneEv",
    "_ZNK19CEventNewGangMember5CloneEv",
    "_ZNK25CEventDontJoinPlayerGroup5CloneEv",
    "_ZNK32CEventPlayerCommandToGroupGather13CloneEditableEv",
    "_ZNK25CEventVehicleDamageWeapon13CloneEditableEv",
    "_ZNK35CEventLeaderQuitEnteringCarAsDriver5CloneEv",
    "_ZNK19CEventLeanOnVehicle5CloneEv",
    "_ZNK16CEventPassObject5CloneEv",
    "_ZNK21CEventInteriorUseInfo5CloneEv",
    "_ZNK28CEventVehicleDamageCollision13CloneEditableEv") {
  static const Row kRows[] = {
    {"_ZNK25CEventAcquaintancePedHate13CloneEditableEv", 48, 1},
    {"_ZNK30CEventLeaderEnteredCarAsDriver13CloneEditableEv", 32, 1},
    {"_ZNK12CEventDamage13CloneEditableEv", 80, 1},
    {"_ZNK19CEventScriptCommand5CloneEv", 40, 0},
    {"_ZNK13CEventSeenCop13CloneEditableEv", 32, 1},
    {"_ZNK21CEventLeaderEntryExit5CloneEv", 24, 0},
    {"_ZNK13CEventGunShot13CloneEditableEv", 64, 1},
    {"_ZNK22CEventVehicleCollision5CloneEv", 64, 0},
    {"_ZNK25CEventPedCollisionWithPed5CloneEv", 64, 0},
    {"_ZNK21CEventObjectCollision5CloneEv", 56, 0},
    {"_ZNK23CEventBuildingCollision5CloneEv", 56, 0},
    {"_ZNK19CEventDraggedOutCar13CloneEditableEv", 48, 1},
    {"_ZNK11CEventDeath5CloneEv", 24, 0},
    {"_ZNK13CEventDeadPed13CloneEditableEv", 40, 1},
    {"_ZNK16CEventGroupEvent5CloneEv", 32, 0},
    {"_ZNK25CEventPotentialGetRunOver13CloneEditableEv", 32, 1},
    {"_ZNK30CEventPotentialWalkIntoVehicle13CloneEditableEv", 40, 1},
    {"_ZNK29CEventPotentialWalkIntoObject13CloneEditableEv", 40, 1},
    {"_ZNK26CEventPotentialWalkIntoPed13CloneEditableEv", 48, 1},
    {"_ZNK22CEventVehicleHitAndRun5CloneEv", 32, 0},
    {"_ZNK25CEventPedEnteredMyVehicle13CloneEditableEv", 48, 1},
    {"_ZNK13CEventRevived5CloneEv", 16, 0},
    {"_ZNK17CEventChatPartner5CloneEv", 24, 0},
    {"_ZNK13CEventSexyPed13CloneEditableEv", 32, 1},
    {"_ZNK17CEventSexyVehicle5CloneEv", 24, 0},
    {"_ZNK16CEventPedToChase5CloneEv", 24, 0},
    {"_ZNK15CEventPedToFlee5CloneEv", 24, 0},
    {"_ZNK15CEventAttractor13CloneEditableEv", 48, 1},
    {"_ZNK20CEventVehicleToSteal5CloneEv", 24, 0},
    {"_ZNK19CEventVehicleThreat13CloneEditableEv", 32, 1},
    {"_ZNK18CEventKnockOffBike5CloneEv", 80, 0},
    {"_ZNK16CEventGunAimedAt13CloneEditableEv", 32, 1},
    {"_ZNK11CEventInAir5CloneEv", 16, 0},
    {"_ZNK17CEventVehicleDied5CloneEv", 32, 0},
    {"_ZNK19CEventVehicleOnFire13CloneEditableEv", 32, 1},
    {"_ZNK22CEventHitByWaterCannon5CloneEv", 40, 0},
    {"_ZNK13CEventInWater5CloneEv", 24, 0},
    {"_ZNK16CEventStuckInAir5CloneEv", 24, 0},
    {"_ZNK23CEventCopCarBeingStolen5CloneEv", 32, 0},
    {"_ZNK13CEventSpecial13CloneEditableEv", 24, 1},
    {"_ZNK25CEventGotKnockedOverByCar13CloneEditableEv", 32, 1},
    {"_ZNK19CEventCarUpsideDown5CloneEv", 24, 0},
    {"_ZNK27CEventPotentialWalkIntoFire13CloneEditableEv", 48, 1},
    {"_ZNK16CEventFireNearby13CloneEditableEv", 32, 1},
    {"_ZNK22CEventGunShotWhizzedBy13CloneEditableEv", 64, 1},
    {"_ZNK21CEventSeenPanickedPed13CloneEditableEv", 32, 1},
    {"_ZNK15CEventAreaCodes5CloneEv", 24, 0},
    {"_ZNK12CEventDanger13CloneEditableEv", 40, 1},
    {"_ZNK29CEventLeaderExitedCarAsDriver13CloneEditableEv", 24, 1},
    {"_ZNK16CEventSoundQuiet13CloneEditableEv", 56, 1},
    {"_ZNK23CEventCreatePartnerTask5CloneEv", 40, 0},
    {"_ZNK32CEventPlayerCommandToGroupAttack13CloneEditableEv", 32, 1},
    {"_ZNK28CEventAcquaintancePedRespect13CloneEditableEv", 48, 1},
    {"_ZNK25CEventAcquaintancePedLike13CloneEditableEv", 48, 1},
    {"_ZNK28CEventAcquaintancePedDislike13CloneEditableEv", 48, 1},
    {"_ZNK33CEventAcquaintancePedHateBadlyLit13CloneEditableEv", 48, 1},
    {"_ZNK15CEventHealthLow13CloneEditableEv", 24, 1},
    {"_ZNK21CEventHealthReallyLow13CloneEditableEv", 24, 1},
    {"_ZNK22CEventLowAngerAtPlayer13CloneEditableEv", 24, 1},
    {"_ZNK23CEventHighAngerAtPlayer13CloneEditableEv", 24, 1},
    {"_ZNK12CEventOnFire5CloneEv", 16, 0},
    {"_ZNK15CEventEscalator5CloneEv", 16, 0},
    {"_ZNK23CEventScriptedAttractor13CloneEditableEv", 48, 1},
    {"_ZNK28CEventPlayerCollisionWithPed5CloneEv", 64, 0},
    {"_ZNK28CEventPedCollisionWithPlayer5CloneEv", 64, 0},
    {"_ZNK19CEventNewGangMember5CloneEv", 24, 0},
    {"_ZNK25CEventDontJoinPlayerGroup5CloneEv", 24, 0},
    {"_ZNK32CEventPlayerCommandToGroupGather13CloneEditableEv", 32, 1},
    {"_ZNK25CEventVehicleDamageWeapon13CloneEditableEv", 48, 1},
    {"_ZNK35CEventLeaderQuitEnteringCarAsDriver5CloneEv", 16, 0},
    {"_ZNK19CEventLeanOnVehicle5CloneEv", 32, 0},
    {"_ZNK16CEventPassObject5CloneEv", 32, 0},
    {"_ZNK21CEventInteriorUseInfo5CloneEv", 40, 0},
    {"_ZNK28CEventVehicleDamageCollision13CloneEditableEv", 48, 1}};
  runClone(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_d0_1,
        "_ZN25CEventAcquaintancePedHateD0Ev",
        "_ZN30CEventLeaderEnteredCarAsDriverD0Ev",
        "_ZN13CEventGunShotD0Ev",
        "_ZN22CEventVehicleCollisionD0Ev",
        "_ZN25CEventPedCollisionWithPedD0Ev",
        "_ZN21CEventObjectCollisionD0Ev",
        "_ZN23CEventBuildingCollisionD0Ev",
        "_ZN19CEventDraggedOutCarD0Ev",
        "_ZN12CEventDamageD0Ev",
        "_ZN11CEventDeathD0Ev") {
  static const Row kRows[] = {
    {"_ZN25CEventAcquaintancePedHateD0Ev", 48, 0},
    {"_ZN30CEventLeaderEnteredCarAsDriverD0Ev", 32, 0},
    {"_ZN13CEventGunShotD0Ev", 64, 0},
    {"_ZN22CEventVehicleCollisionD0Ev", 64, 0},
    {"_ZN25CEventPedCollisionWithPedD0Ev", 64, 0},
    {"_ZN21CEventObjectCollisionD0Ev", 56, 0},
    {"_ZN23CEventBuildingCollisionD0Ev", 56, 0},
    {"_ZN19CEventDraggedOutCarD0Ev", 48, 0},
    {"_ZN12CEventDamageD0Ev", 80, 0},
    {"_ZN11CEventDeathD0Ev", 24, 0}};
  runD0(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_d0_2,
        "_ZN13CEventDeadPedD0Ev",
        "_ZN16CEventGroupEventD0Ev",
        "_ZN25CEventPotentialGetRunOverD0Ev",
        "_ZN30CEventPotentialWalkIntoVehicleD0Ev",
        "_ZN29CEventPotentialWalkIntoObjectD0Ev",
        "_ZN26CEventPotentialWalkIntoPedD0Ev",
        "_ZN22CEventVehicleHitAndRunD0Ev",
        "_ZN25CEventPedEnteredMyVehicleD0Ev",
        "_ZN13CEventRevivedD0Ev",
        "_ZN17CEventChatPartnerD0Ev") {
  static const Row kRows[] = {
    {"_ZN13CEventDeadPedD0Ev", 40, 0},
    {"_ZN16CEventGroupEventD0Ev", 32, 0},
    {"_ZN25CEventPotentialGetRunOverD0Ev", 32, 0},
    {"_ZN30CEventPotentialWalkIntoVehicleD0Ev", 40, 0},
    {"_ZN29CEventPotentialWalkIntoObjectD0Ev", 40, 0},
    {"_ZN26CEventPotentialWalkIntoPedD0Ev", 48, 0},
    {"_ZN22CEventVehicleHitAndRunD0Ev", 32, 0},
    {"_ZN25CEventPedEnteredMyVehicleD0Ev", 48, 0},
    {"_ZN13CEventRevivedD0Ev", 16, 0},
    {"_ZN17CEventChatPartnerD0Ev", 24, 0}};
  runD0(c, kRows, sizeof kRows / sizeof kRows[0]);
}

// Abstract/intermediate D0s are a bare brk #1 in the original
// (TERAMATI: CEventAcquaintancePed 0x448160, CEventVehicleDamage
// 0x44AE08, CEventPlayerCommandToGroup 0x44BDA4) and are NOT
// tested/credited; they stay reversed.  They caused the r4
// d0_3/d0_4/d0_5 crashes.
DT_TEST(events, events_d0_3,
        "_ZN13CEventSexyPedD0Ev",
        "_ZN17CEventSexyVehicleD0Ev",
        "_ZN16CEventPedToChaseD0Ev",
        "_ZN15CEventPedToFleeD0Ev",
        "_ZN15CEventAttractorD0Ev",
        "_ZN20CEventVehicleToStealD0Ev",
        "_ZN19CEventVehicleThreatD0Ev",
        "_ZN18CEventKnockOffBikeD0Ev",
        "_ZN16CEventGunAimedAtD0Ev") {
  static const Row kRows[] = {
    {"_ZN13CEventSexyPedD0Ev", 32, 0},
    {"_ZN17CEventSexyVehicleD0Ev", 24, 0},
    {"_ZN16CEventPedToChaseD0Ev", 24, 0},
    {"_ZN15CEventPedToFleeD0Ev", 24, 0},
    {"_ZN15CEventAttractorD0Ev", 48, 0},
    {"_ZN20CEventVehicleToStealD0Ev", 24, 0},
    {"_ZN19CEventVehicleThreatD0Ev", 32, 0},
    {"_ZN18CEventKnockOffBikeD0Ev", 80, 0},
    {"_ZN16CEventGunAimedAtD0Ev", 32, 0}};
  runD0(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_d0_4,
        "_ZN19CEventScriptCommandD0Ev",
        "_ZN11CEventInAirD0Ev",
        "_ZN17CEventVehicleDiedD0Ev",
        "_ZN19CEventVehicleOnFireD0Ev",
        "_ZN22CEventHitByWaterCannonD0Ev",
        "_ZN13CEventInWaterD0Ev",
        "_ZN16CEventStuckInAirD0Ev",
        "_ZN23CEventCopCarBeingStolenD0Ev",
        "_ZN13CEventSpecialD0Ev") {
  static const Row kRows[] = {
    {"_ZN19CEventScriptCommandD0Ev", 40, 0},
    {"_ZN11CEventInAirD0Ev", 16, 0},
    {"_ZN17CEventVehicleDiedD0Ev", 32, 0},
    {"_ZN19CEventVehicleOnFireD0Ev", 32, 0},
    {"_ZN22CEventHitByWaterCannonD0Ev", 40, 0},
    {"_ZN13CEventInWaterD0Ev", 24, 0},
    {"_ZN16CEventStuckInAirD0Ev", 24, 0},
    {"_ZN23CEventCopCarBeingStolenD0Ev", 32, 0},
    {"_ZN13CEventSpecialD0Ev", 24, 0}};
  runD0(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_d0_5,
        "_ZN25CEventGotKnockedOverByCarD0Ev",
        "_ZN19CEventCarUpsideDownD0Ev",
        "_ZN27CEventPotentialWalkIntoFireD0Ev",
        "_ZN16CEventFireNearbyD0Ev",
        "_ZN22CEventGunShotWhizzedByD0Ev",
        "_ZN21CEventSeenPanickedPedD0Ev",
        "_ZN15CEventAreaCodesD0Ev",
        "_ZN12CEventDangerD0Ev",
        "_ZN13CEventSeenCopD0Ev") {
  static const Row kRows[] = {
    {"_ZN25CEventGotKnockedOverByCarD0Ev", 32, 0},
    {"_ZN19CEventCarUpsideDownD0Ev", 24, 0},
    {"_ZN27CEventPotentialWalkIntoFireD0Ev", 48, 0},
    {"_ZN16CEventFireNearbyD0Ev", 32, 0},
    {"_ZN22CEventGunShotWhizzedByD0Ev", 64, 0},
    {"_ZN21CEventSeenPanickedPedD0Ev", 32, 0},
    {"_ZN15CEventAreaCodesD0Ev", 24, 0},
    {"_ZN12CEventDangerD0Ev", 40, 0},
    {"_ZN13CEventSeenCopD0Ev", 32, 0}};
  runD0(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_d0_6,
        "_ZN21CEventLeaderEntryExitD0Ev",
        "_ZN29CEventLeaderExitedCarAsDriverD0Ev",
        "_ZN16CEventSoundQuietD0Ev",
        "_ZN23CEventCreatePartnerTaskD0Ev",
        "_ZN32CEventPlayerCommandToGroupAttackD0Ev",
        "_ZN28CEventAcquaintancePedRespectD0Ev",
        "_ZN25CEventAcquaintancePedLikeD0Ev",
        "_ZN28CEventAcquaintancePedDislikeD0Ev",
        "_ZN33CEventAcquaintancePedHateBadlyLitD0Ev",
        "_ZN15CEventHealthLowD0Ev") {
  static const Row kRows[] = {
    {"_ZN21CEventLeaderEntryExitD0Ev", 24, 0},
    {"_ZN29CEventLeaderExitedCarAsDriverD0Ev", 24, 0},
    {"_ZN16CEventSoundQuietD0Ev", 56, 0},
    {"_ZN23CEventCreatePartnerTaskD0Ev", 40, 0},
    {"_ZN32CEventPlayerCommandToGroupAttackD0Ev", 32, 0},
    {"_ZN28CEventAcquaintancePedRespectD0Ev", 48, 0},
    {"_ZN25CEventAcquaintancePedLikeD0Ev", 48, 0},
    {"_ZN28CEventAcquaintancePedDislikeD0Ev", 48, 0},
    {"_ZN33CEventAcquaintancePedHateBadlyLitD0Ev", 48, 0},
    {"_ZN15CEventHealthLowD0Ev", 24, 0}};
  runD0(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_d0_7,
        "_ZN21CEventHealthReallyLowD0Ev",
        "_ZN22CEventLowAngerAtPlayerD0Ev",
        "_ZN23CEventHighAngerAtPlayerD0Ev",
        "_ZN12CEventOnFireD0Ev",
        "_ZN15CEventEscalatorD0Ev",
        "_ZN23CEventScriptedAttractorD0Ev",
        "_ZN28CEventPlayerCollisionWithPedD0Ev",
        "_ZN28CEventPedCollisionWithPlayerD0Ev",
        "_ZN19CEventNewGangMemberD0Ev",
        "_ZN25CEventDontJoinPlayerGroupD0Ev") {
  static const Row kRows[] = {
    {"_ZN21CEventHealthReallyLowD0Ev", 24, 0},
    {"_ZN22CEventLowAngerAtPlayerD0Ev", 24, 0},
    {"_ZN23CEventHighAngerAtPlayerD0Ev", 24, 0},
    {"_ZN12CEventOnFireD0Ev", 16, 0},
    {"_ZN15CEventEscalatorD0Ev", 16, 0},
    {"_ZN23CEventScriptedAttractorD0Ev", 48, 0},
    {"_ZN28CEventPlayerCollisionWithPedD0Ev", 64, 0},
    {"_ZN28CEventPedCollisionWithPlayerD0Ev", 64, 0},
    {"_ZN19CEventNewGangMemberD0Ev", 24, 0},
    {"_ZN25CEventDontJoinPlayerGroupD0Ev", 24, 0}};
  runD0(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_d0_8,
        "_ZN32CEventPlayerCommandToGroupGatherD0Ev",
        "_ZN25CEventVehicleDamageWeaponD0Ev",
        "_ZN35CEventLeaderQuitEnteringCarAsDriverD0Ev",
        "_ZN19CEventLeanOnVehicleD0Ev",
        "_ZN16CEventPassObjectD0Ev",
        "_ZN21CEventInteriorUseInfoD0Ev",
        "_ZN28CEventVehicleDamageCollisionD0Ev") {
  static const Row kRows[] = {
    {"_ZN32CEventPlayerCommandToGroupGatherD0Ev", 32, 0},
    {"_ZN25CEventVehicleDamageWeaponD0Ev", 48, 0},
    {"_ZN35CEventLeaderQuitEnteringCarAsDriverD0Ev", 16, 0},
    {"_ZN19CEventLeanOnVehicleD0Ev", 32, 0},
    {"_ZN16CEventPassObjectD0Ev", 32, 0},
    {"_ZN21CEventInteriorUseInfoD0Ev", 40, 0},
    {"_ZN28CEventVehicleDamageCollisionD0Ev", 48, 0}};
  runD0(c, kRows, sizeof kRows / sizeof kRows[0]);
}

DT_TEST(events, events_damage_calculator_source,
    "_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb",
    "_ZN28CPedDamageResponseCalculatorC2EPK7CEntityf11eWeaponType14ePedPieceTypesb",
    "_ZN28CPedDamageResponseCalculatorD1Ev",
    "_ZN28CPedDamageResponseCalculatorD2Ev",
    "_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb",
    "_ZN28CPedDamageResponseCalculator24AccountForPedDamageStatsEP4CPedR18CPedDamageResponse",
    "_ZN28CPedDamageResponseCalculator19AccountForPedArmourEP4CPedR18CPedDamageResponse",
    "_ZN28CPedDamageResponseCalculator18ComputeWillKillPedEP4CPedR18CPedDamageResponseb",
    "_ZN28CPedDamageResponseCalculator16IsBleedingWeaponEP4CPed",
    "_ZN28CPedDamageResponseCalculator15AdjustPedDamageEP4CPed",
    "_ZN28CPedDamageResponseCalculator21ComputeWillForceDeathEP4CPedR18CPedDamageResponse",
    "_ZN12CEventSource22ComputeEventSourceTypeERK6CEventRK4CPed") { case_calculator(c); }
