// Batch62 slice DORMAN/UNCLAIMED — varian split untuk 33 simbol
// reversed grup dorman (events/models) yang case gabungannya di
// test_wave25.cpp crash sejak pertama rerun (batch59-61, TERAMATI
// hasil ~/workspace/gtasa-results/2026-12-22-batch61/{events,models}
// .jsonl: events_compute_simple crash 23 simbol, models_max_
// passengers crash 1, models_material_atomic_cb crash 9; grup
// dorman lain tasks/core15/wave15/wave23/ped_wave13 semua pass dan
// semua simbol terklaimnya sudah verified, jadi tidak ada frontier
// di sana). 29 simbol tak terklaim batch61 tetap TANPA klaim di
// sini: plafon klaim tetap 18.236/18.265, alasan per simbol di
// device-test/proposals/batch61/unclaimed.md. Rincian slice ini:
// device-test/proposals/batch62/dorman.md.
//
// Akar crash case lama (TERAMATI source, BELUM TERBUKTI rerun):
//  1. models_max_passengers: GetMaximumNumberOfPassengersFrom
//     NumberOfDoors itu STATIC (VehicleModelInfo.h:400), adapter
//     lama memanggilnya Fn(void*, i32) dengan this=info, jadi sisi
//     asli membaca modelId dari bit rendah pointer info dan
//     mengindeks ms_modelInfoPtrs liar. Varian di sini Fn(i32).
//  2. events_compute_simple: dummy bersama di-seed nol (entity
//     type 0), jadi ctor task yang RegisterReference(dummy)
//     masuk jalur scavenge CReferences yang menderef pool ped/
//     vehicle/object null (pola yang sama didokumentasikan
//     test_events.cpp: dummy type-1 + RefGuard pEmptyList).
//     Varian di sini: dummy type-1, RefGuard kedua sisi, intel
//     dengan fake task type-200, ms_modelInfoPtrs[1234] dummy,
//     global SmartFlee lengkap, dan split 1 case per simbol agar
//     crash tersisa terisolasi ke simbolnya, bukan 23 sekaligus.
//  3. models_material_atomic_cb: MoveObjectsCB -> RpAtomicSetFrame
//     -> _rwObjectHasFrameSetFrame meng-unlink/menaut lFrame
//     (atomic+0x10) ke objectList frame (+0xA0); fixture lama
//     atomic+frame nol semua, link null dideref. Varian di sini:
//     parent null (unlink dilewati) + objectList head self-linked
//     per sisi, dibandingkan sebagai relasi, bukan alamat mentah.
//
// Pensiun veto: 3 case crash lama di test_wave25.cpp
// (events_compute_simple, models_max_passengers,
// models_material_atomic_cb) HARUS dihapus koordinator sebelum
// apply --veto; selama masih ada, crash-nya memveto 33 simbol ini
// walau varian split di sini pass. File ini tidak mengedit
// test_wave25.cpp (kepemilikan campuran) — instruksi persisnya di
// proposal batch62/dorman.md.
#include "../framework.h"
#include <cstdlib>

namespace b62_dorman {

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using i8 = int8_t;
using i16 = int16_t;
using i32 = int32_t;
using i64 = int64_t;

template <size_t N> struct Buf {
    alignas(16) u8 b[N];
    void zero() { std::memset(b, 0, N); }
};
template <typename T> void put(void* base, size_t off, T v) {
    std::memcpy(static_cast<u8*>(base) + off, &v, sizeof(T));
}
template <typename T> T get(const void* base, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const u8*>(base) + off, sizeof(T));
    return v;
}

// ---- dummy bersama (alamat sama kedua sisi) ----
// Entity type-1 (building) di +0x5A: RegisterReference early-return
// (test_events.cpp TERAMATI), plus RefGuard di bawah untuk jalur
// yang tetap mengambil node referensi.
Buf<0x1000> g_dummy;
Buf<0x40> g_matrix;
Buf<0x60> g_modelInfo;
Buf<0x60> g_colModel;
Buf<0x600> g_dummyIntel;
Buf<0x30> g_dummyTask200;
Buf<0x100> g_dummyStats;
Buf<0x100> g_dummyPlayerData;
int modelInfoRet0(void*) { return 0; }
void* g_modelInfoVt[16];
void* g_taskVt[12];
int taskType200(void*) { return 200; }
void* taskSubNull(void*) { return nullptr; }
bool taskSimpleTrue(void*) { return true; }
void taskNoop(void*) {}

void initShared() {
    g_dummy.zero();
    g_matrix.zero();
    put<float>(g_matrix.b, 0x10, 0.f);
    put<float>(g_matrix.b, 0x14, -1.f);
    put<float>(g_matrix.b, 0x30, 10.f);
    put<float>(g_matrix.b, 0x34, 20.f);
    put<float>(g_matrix.b, 0x38, 1.f);
    put<float>(g_dummy.b, 0x08, 10.f);
    put<float>(g_dummy.b, 0x0C, 20.f);
    put<float>(g_dummy.b, 0x10, 1.f);
    put<void*>(g_dummy.b, 0x18, g_matrix.b);
    put<i16>(g_dummy.b, 0x32, 1234); // model index
    g_dummy.b[0x5A] = 1;             // entity type building
    put<float>(g_dummy.b, 0x6AC, 100.f);
    put<i32>(g_dummy.b, 0x720, 2);   // pedType civilian
    g_dummyIntel.zero();
    g_dummyTask200.zero();
    g_dummyStats.zero();
    g_dummyPlayerData.zero();
    for (int i = 0; i < 12; ++i)
        g_taskVt[i] = reinterpret_cast<void*>(&taskNoop);
    g_taskVt[3] = reinterpret_cast<void*>(&taskSubNull);
    g_taskVt[4] = reinterpret_cast<void*>(&taskSimpleTrue);
    g_taskVt[5] = reinterpret_cast<void*>(&taskType200);
    put<void*>(g_dummyTask200.b, 0x00, g_taskVt);
    put<i32>(g_dummyTask200.b, 0x20, 200);
    put<void*>(g_dummyIntel.b, 0x00, g_dummy.b);
    put<void*>(g_dummyIntel.b, 0x08, g_dummyTask200.b);
    put<void*>(g_dummy.b, 0x538, g_dummyIntel.b);
    put<void*>(g_dummy.b, 0x540, g_dummyPlayerData.b);
    put<void*>(g_dummy.b, 0x728, g_dummyStats.b);
    g_colModel.zero();
    const float bounds[6] = {-2.f, -3.f, -1.f, 2.f, 3.f, 1.f};
    std::memcpy(g_colModel.b, bounds, sizeof bounds);
    put<float>(g_colModel.b, 0x24, 1.5f);
    g_modelInfo.zero();
    for (int i = 0; i < 16; ++i)
        g_modelInfoVt[i] = reinterpret_cast<void*>(&modelInfoRet0);
    put<void*>(g_modelInfo.b, 0x00, g_modelInfoVt);
    put<void*>(g_modelInfo.b, 0x30, g_colModel.b);
    for (int i = 0; i < 12; ++i)
        g_taskVt[i] = reinterpret_cast<void*>(&taskNoop);
    g_taskVt[3] = reinterpret_cast<void*>(&taskSubNull);
    g_taskVt[4] = reinterpret_cast<void*>(&taskSimpleTrue);
    g_taskVt[5] = reinterpret_cast<void*>(&taskType200);
}

// Fake CReferences::pEmptyList kedua sisi (pola RefGuard
// test_events.cpp): tanpa ini RegisterReference non-building
// men-scavenge pool null.
struct RefGuard {
    struct Node { void* next; void* ref; };
    static Node nodesOrig[512];
    static Node nodesRev[512];
    void** origSlot = nullptr;
    void** revSlot = nullptr;
    void* oldOrig = nullptr;
    void* oldRev = nullptr;
    static void link(Node* nodes) {
        for (int i = 0; i < 512; ++i) {
            nodes[i].next = i + 1 < 512 ? (void*)&nodes[i + 1] : nullptr;
            nodes[i].ref = nullptr;
        }
    }
    bool install(dt::Ctx& c) {
        origSlot = c.orig<void**>("_ZN11CReferences10pEmptyListE");
        revSlot = c.rev<void**>("_ZN11CReferences10pEmptyListE");
        if (!origSlot || !revSlot) {
            c.check(false, "pEmptyList");
            return false;
        }
        oldOrig = *origSlot;
        oldRev = *revSlot;
        link(nodesOrig);
        link(nodesRev);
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

// ms_modelInfoPtrs[1234] -> dummy model info kedua sisi.
struct ModelInfoGuard {
    void** arrO = nullptr;
    void** arrR = nullptr;
    void* oldO = nullptr;
    void* oldR = nullptr;
    bool install(dt::Ctx& c) {
        arrO = c.orig<void**>("_ZN10CModelInfo16ms_modelInfoPtrsE");
        arrR = c.rev<void**>("_ZN10CModelInfo16ms_modelInfoPtrsE");
        if (!arrO || !arrR) {
            c.check(false, "ms_modelInfoPtrs");
            return false;
        }
        oldO = arrO[1234];
        oldR = arrR[1234];
        arrO[1234] = g_modelInfo.b;
        arrR[1234] = g_modelInfo.b;
        return true;
    }
    ~ModelInfoGuard() {
        if (arrO) arrO[1234] = oldO;
        if (arrR) arrR[1234] = oldR;
    }
};

// ================= events: Compute*Response split =================

struct PoolHead {
    void* objects;
    u8* byteMap;
    i32 size;
    i32 freeIndex;
    u8 pad[8];
};
static_assert(sizeof(PoolHead) == 0x20, "pool head");

struct FakeTaskPool {
    static constexpr int kSlots = 16;
    static constexpr int kStride = 0xA8;
    alignas(16) u8 storage[kSlots * kStride];
    u8 flags[64];
    PoolHead head{};
    void** slot = nullptr;
    void* saved = nullptr;
    bool install(dt::Ctx& c, bool origSide) {
        slot = origSide ? c.orig<void**>("_ZN6CPools12ms_pTaskPoolE")
                        : c.rev<void**>("_ZN6CPools12ms_pTaskPoolE");
        if (!slot) {
            c.check(false, "ms_pTaskPool");
            return false;
        }
        saved = *slot;
        *slot = &head;
        return true;
    }
    void reset() {
        std::memset(storage, 0xA5, sizeof storage);
        for (int i = 0; i < 64; ++i)
            flags[i] = static_cast<u8>(0x80 | (i & 0x7F));
        head.objects = storage;
        head.byteMap = flags;
        head.size = kSlots;
        head.freeIndex = 0;
        std::memset(head.pad, 0x3C, sizeof head.pad);
    }
    long offsetOf(const void* p) const {
        if (!p) return -1;
        long d = static_cast<long>(static_cast<const u8*>(p) - storage);
        return (d >= 0 && d < (long)sizeof storage) ? d : -2;
    }
    ~FakeTaskPool() {
        if (slot) *slot = saved;
    }
};

struct Side {
    Buf<0x60> handler;
    Buf<0x1000> ped;
    Buf<0x600> intel;
    Buf<0x30> task200;
    Buf<0xC0> event;
    FakeTaskPool pool;
};

// mode: penyesuaian field event per keluarga fungsi.
enum Mode {
    kPlain,        // ptr +0x10/+0x18/+0x20 = dummy
    kDeath,        // i32 +0x10 scalar
    kInterior,     // i32 +0x20, u8 +0x24 scalar
    kSignal,       // i32 +0x18, u8 +0x1C scalar
    kPass,         // u8 +0x18 scalar
    kCreatePartner // i32 +0x10 = type skenario, ptr +0x18 dummy
};

void seedSide(Side& s, i16 taskType, int variant, Mode mode,
              i32 partnerType) {
    s.handler.zero();
    s.ped.zero();
    s.intel.zero();
    s.task200.zero();
    s.event.zero();
    s.pool.reset();
    put<void*>(s.handler.b, 0x00, s.ped.b);
    for (size_t off : {0x38u, 0x40u, 0x48u, 0x50u, 0x58u})
        put<void*>(s.handler.b, off, g_dummy.b); // sentinel
    // Ped seperti makeDummy test_events.cpp.
    put<float>(s.ped.b, 0x08, 10.f);
    put<float>(s.ped.b, 0x0C, 20.f);
    put<float>(s.ped.b, 0x10, 1.f);
    put<void*>(s.ped.b, 0x18, g_matrix.b);
    put<i16>(s.ped.b, 0x32, 1234);
    s.ped.b[0x5A] = 3; // ped
    put<void*>(s.ped.b, 0x538, s.intel.b);
    put<float>(s.ped.b, 0x6AC, 100.f);
    put<i32>(s.ped.b, 0x720, 2);
    put<void*>(s.ped.b, 0x540, g_dummyPlayerData.b);
    put<void*>(s.ped.b, 0x728, g_dummyStats.b);
    // Intel: task manager di +0x08, m_tasks[0] fake type-200;
    // slot lain null (FindTaskByType/GetTaskSecondary aman).
    put<void*>(s.intel.b, 0x00, s.ped.b);
    put<void*>(s.task200.b, 0x00, g_taskVt);
    put<i32>(s.task200.b, 0x20, 200);
    put<void*>(s.intel.b, 0x08, s.task200.b);
    // Event: vtable palsu slot 11 (+0x58) GetSourceEntity -> dummy.
    static void* fakeVt[32];
    for (int i = 0; i < 32; ++i) fakeVt[i] = nullptr;
    fakeVt[0x58 / 8] = reinterpret_cast<void*>(
        +[](void*) -> void* { return g_dummy.b; });
    put<void*>(s.event.b, 0x00, fakeVt);
    s.event.b[0x0D] = 1;
    put<i16>(s.event.b, 0x0E, taskType);
    put<void*>(s.event.b, 0x10, g_dummy.b);
    put<void*>(s.event.b, 0x18, g_dummy.b);
    put<void*>(s.event.b, 0x20, g_dummy.b);
    put<float>(s.event.b, 0x24, 1.f);
    put<float>(s.event.b, 0x28, 2.f);
    put<float>(s.event.b, 0x2C, 3.f);
    put<i32>(s.event.b, 0x30, 0x11223344);
    switch (mode) {
    case kDeath:
        put<i32>(s.event.b, 0x10, 12345);
        break;
    case kInterior:
        put<i32>(s.event.b, 0x20, 7);
        s.event.b[0x24] = 1;
        break;
    case kSignal:
        put<i32>(s.event.b, 0x18, 5);
        s.event.b[0x1C] = 1;
        break;
    case kPass:
        put<void*>(s.event.b, 0x18, nullptr);
        s.event.b[0x18] = 1;
        break;
    case kCreatePartner:
        put<i32>(s.event.b, 0x10, partnerType);
        s.event.b[0x20] = 1;  // u8 arg
        put<float>(s.event.b, 0x24, 0.5f);
        break;
    case kPlain:
        break;
    }
    if (variant == 1) {
        put<u32>(s.ped.b, 0x584, 1u << 8); // bInVehicle
        put<void*>(s.ped.b, 0x708, g_dummy.b);
        put<i32>(s.ped.b, 0x720, 0); // player
        put<float>(s.ped.b, 0x6AC, 55.f);
    } else if (variant == 2 && mode == kPlain) {
        put<void*>(s.event.b, 0x10, nullptr);
        put<void*>(s.event.b, 0x18, nullptr);
    }
}

bool pointerLike(uintptr_t v) { return v >= 0x10000 && v < (1ull << 48); }

void compareSides(dt::Ctx& c, Side& a, Side& b, const char* what) {
    for (size_t off : {0x38u, 0x40u, 0x48u, 0x50u, 0x58u}) {
        long oa = a.pool.offsetOf(get<void*>(a.handler.b, off));
        long ob = b.pool.offsetOf(get<void*>(b.handler.b, off));
        c.expectEq<long>(oa, ob, what);
    }
    c.expectMem(a.pool.flags, b.pool.flags, sizeof a.pool.flags, what);
    c.expectEq<i32>(a.pool.head.freeIndex, b.pool.head.freeIndex, what);
    // Isi pool: lane qword yang beda tapi sama-sama pointer-like
    // dinormalisasi (vtable task, string nama, pointer sub-task
    // antar-pool beda alamat sah); lane skalar dibandingkan persis.
    static u8 copyA[sizeof a.pool.storage];
    static u8 copyB[sizeof b.pool.storage];
    std::memcpy(copyA, a.pool.storage, sizeof copyA);
    std::memcpy(copyB, b.pool.storage, sizeof copyB);
    for (size_t off = 0; off + 8 <= sizeof copyA; off += 8) {
        uintptr_t va = get<uintptr_t>(copyA, off);
        uintptr_t vb = get<uintptr_t>(copyB, off);
        if (va != vb && pointerLike(va) && pointerLike(vb)) {
            put<uintptr_t>(copyA, off, 0);
            put<uintptr_t>(copyB, off, 0);
        }
    }
    c.expectMem(copyA, copyB, sizeof copyA, what);
    static u8 pedA[0x1000], pedB[0x1000];
    std::memcpy(pedA, a.ped.b, sizeof pedA);
    std::memcpy(pedB, b.ped.b, sizeof pedB);
    std::memset(pedA + 0x538, 0, 8);
    std::memset(pedB + 0x538, 0, 8);
    c.expectMem(pedA, pedB, sizeof pedA, what);
}

void runCompute(dt::Ctx& c, const char* mangled, const char* name,
                i16 activeType, Mode mode) {
    using Fn = void (*)(void*, void*, void*, void*);
    Fn o, r;
    if (!c.pair(mangled, o, r)) return;
    initShared();
    RefGuard rg;
    if (!rg.install(c)) return;
    ModelInfoGuard mg;
    if (!mg.install(c)) return;
    // Global timer + SmartFlee lengkap kedua sisi, restore sesudah.
    struct Glob { const char* m; u32 bits; };
    const Glob globs[] = {
        {"_ZN6CTimer22m_snTimeInMillisecondsE", 100000u},
        {"_ZN27CTaskComplexSmartFleeEntity16ms_fSafeDistanceE",
         0x41700000u}, // 15.0f
        {"_ZN27CTaskComplexSmartFleeEntity12ms_iFleeTimeE", 1000u},
        {"_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE",
         1000u},
        {"_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE",
         0x40000000u}, // 2.0f
    };
    u32* slots[5][2];
    u32 saved[5][2];
    for (int i = 0; i < 5; ++i) {
        slots[i][0] = c.orig<u32*>(globs[i].m);
        slots[i][1] = c.rev<u32*>(globs[i].m);
        if (!slots[i][0] || !slots[i][1]) {
            c.check(false, globs[i].m);
            return;
        }
        saved[i][0] = *slots[i][0];
        saved[i][1] = *slots[i][1];
        *slots[i][0] = *slots[i][1] = globs[i].bits;
    }
    Side a, b;
    if (a.pool.install(c, true) && b.pool.install(c, false)) {
        const i16 types[] = {200, activeType, 0x38F, 999};
        const i32 partnerTypes[] = {0, 3, 7};
        for (i16 taskType : types) {
            if (taskType < 0) continue;
            for (i32 partnerType : partnerTypes) {
                if (mode != kCreatePartner && partnerType != 0) continue;
                for (int variant = 0; variant < 3; ++variant) {
                    seedSide(a, taskType, variant, mode, partnerType);
                    seedSide(b, taskType, variant, mode, partnerType);
                    std::srand(4242);
                    o(a.handler.b, a.event.b, nullptr, nullptr);
                    std::srand(4242);
                    r(b.handler.b, b.event.b, nullptr, nullptr);
                    compareSides(c, a, b, name);
                }
            }
        }
    }
    for (int i = 0; i < 5; ++i) {
        *slots[i][0] = saved[i][0];
        *slots[i][1] = saved[i][1];
    }
}

} // namespace b62_dorman

DT_TEST(events, b62_ev_area_codes,
        "_ZN13CEventHandler24ComputeAreaCodesResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler24ComputeAreaCodesResponseEP6CEventP5CTaskS3_",
                           "b62_ev_area_codes", -1, b62_dorman::kPlain);
}

DT_TEST(events, b62_ev_car_upside_down,
        "_ZN13CEventHandler28ComputeCarUpsideDownResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler28ComputeCarUpsideDownResponseEP6CEventP5CTaskS3_",
                           "b62_ev_car_upside_down", -1, b62_dorman::kPlain);
}

DT_TEST(events, b62_ev_chat_partner,
        "_ZN13CEventHandler26ComputeChatPartnerResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler26ComputeChatPartnerResponseEP6CEventP5CTaskS3_",
                           "b62_ev_chat_partner", -1, b62_dorman::kPlain);
}

DT_TEST(events, b62_ev_create_partner,
        "_ZN13CEventHandler32ComputeCreatePartnerTaskResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler32ComputeCreatePartnerTaskResponseEP6CEventP5CTaskS3_",
                           "b62_ev_create_partner", -1, b62_dorman::kCreatePartner);
}

DT_TEST(events, b62_ev_death,
        "_ZN13CEventHandler20ComputeDeathResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler20ComputeDeathResponseEP6CEventP5CTaskS3_",
                           "b62_ev_death", -1, b62_dorman::kDeath);
}

DT_TEST(events, b62_ev_dont_join,
        "_ZN13CEventHandler28ComputeDontJoinGroupResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler28ComputeDontJoinGroupResponseEP6CEventP5CTaskS3_",
                           "b62_ev_dont_join", -1, b62_dorman::kPlain);
}

DT_TEST(events, b62_ev_fire_nearby,
        "_ZN13CEventHandler25ComputeFireNearbyResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler25ComputeFireNearbyResponseEP6CEventP5CTaskS3_",
                           "b62_ev_fire_nearby", 0x25C, b62_dorman::kPlain);
}

DT_TEST(events, b62_ev_in_water,
        "_ZN13CEventHandler22ComputeInWaterResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler22ComputeInWaterResponseEP6CEventP5CTaskS3_",
                           "b62_ev_in_water", -1, b62_dorman::kPlain);
}

DT_TEST(events, b62_ev_interior_use,
        "_ZN13CEventHandler30ComputeInteriorUseInfoResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler30ComputeInteriorUseInfoResponseEP6CEventP5CTaskS3_",
                           "b62_ev_interior_use", -1, b62_dorman::kInterior);
}

DT_TEST(events, b62_ev_low_health,
        "_ZN13CEventHandler24ComputeLowHealthResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler24ComputeLowHealthResponseEP6CEventP5CTaskS3_",
                           "b62_ev_low_health", 0x201, b62_dorman::kPlain);
}

DT_TEST(events, b62_ev_on_escalator,
        "_ZN13CEventHandler26ComputeOnEscalatorResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler26ComputeOnEscalatorResponseEP6CEventP5CTaskS3_",
                           "b62_ev_on_escalator", -1, b62_dorman::kPlain);
}

DT_TEST(events, b62_ev_on_fire,
        "_ZN13CEventHandler21ComputeOnFireResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler21ComputeOnFireResponseEP6CEventP5CTaskS3_",
                           "b62_ev_on_fire", -1, b62_dorman::kPlain);
}

DT_TEST(events, b62_ev_pass_object,
        "_ZN13CEventHandler25ComputePassObjectResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler25ComputePassObjectResponseEP6CEventP5CTaskS3_",
                           "b62_ev_pass_object", -1, b62_dorman::kPass);
}

DT_TEST(events, b62_ev_ped_sound_quiet,
        "_ZN13CEventHandler28ComputePedSoundQuietResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler28ComputePedSoundQuietResponseEP6CEventP5CTaskS3_",
                           "b62_ev_ped_sound_quiet", 0x3A7, b62_dorman::kPlain);
}

DT_TEST(events, b62_ev_ped_threat_badly_lit,
        "_ZN13CEventHandler32ComputePedThreatBadlyLitResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler32ComputePedThreatBadlyLitResponseEP6CEventP5CTaskS3_",
                           "b62_ev_ped_threat_badly_lit", 0x3A7, b62_dorman::kPlain);
}

DT_TEST(events, b62_ev_ped_to_chase,
        "_ZN13CEventHandler25ComputePedToChaseResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler25ComputePedToChaseResponseEP6CEventP5CTaskS3_",
                           "b62_ev_ped_to_chase", -1, b62_dorman::kPlain);
}

DT_TEST(events, b62_ev_player_wanted,
        "_ZN13CEventHandler32ComputePlayerWantedLevelResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler32ComputePlayerWantedLevelResponseEP6CEventP5CTaskS3_",
                           "b62_ev_player_wanted", -1, b62_dorman::kPlain);
}

DT_TEST(events, b62_ev_really_low_health,
        "_ZN13CEventHandler30ComputeReallyLowHealthResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler30ComputeReallyLowHealthResponseEP6CEventP5CTaskS3_",
                           "b62_ev_really_low_health", 0x201, b62_dorman::kPlain);
}

DT_TEST(events, b62_ev_seen_cop,
        "_ZN13CEventHandler22ComputeSeenCopResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler22ComputeSeenCopResponseEP6CEventP5CTaskS3_",
                           "b62_ev_seen_cop", 0x3E8, b62_dorman::kPlain);
}

DT_TEST(events, b62_ev_sexy_ped,
        "_ZN13CEventHandler22ComputeSexyPedResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler22ComputeSexyPedResponseEP6CEventP5CTaskS3_",
                           "b62_ev_sexy_ped", 0x4BC, b62_dorman::kPlain);
}

DT_TEST(events, b62_ev_signal_at_ped,
        "_ZN13CEventHandler26ComputeSignalAtPedResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler26ComputeSignalAtPedResponseEP6CEventP5CTaskS3_",
                           "b62_ev_signal_at_ped", -1, b62_dorman::kSignal);
}

DT_TEST(events, b62_ev_vehicle_died,
        "_ZN13CEventHandler26ComputeVehicleDiedResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler26ComputeVehicleDiedResponseEP6CEventP5CTaskS3_",
                           "b62_ev_vehicle_died", -1, b62_dorman::kPlain);
}

DT_TEST(events, b62_ev_vehicle_to_steal,
        "_ZN13CEventHandler29ComputeVehicleToStealResponseEP6CEventP5CTaskS3_") {
    b62_dorman::runCompute(c, "_ZN13CEventHandler29ComputeVehicleToStealResponseEP6CEventP5CTaskS3_",
                           "b62_ev_vehicle_to_steal", -1, b62_dorman::kPlain);
}

// ================= models split =================
namespace b62_dorman {
namespace {
// CVehicleModelInfo: vehType 0x6C, handlingId 0x7A, numDoors 0x7C,
// structure 0x90; structure m_positions[4] (FRONTSEAT) +0x30.
constexpr size_t kVehType = 0x6C, kHandlingId = 0x7A;
constexpr size_t kNumDoors = 0x7C, kStructure = 0x90;

void seedAtomic(Buf<0x100>& at, u16 id, u8 objFlags) {
    at.zero();
    at.b[0x02] = objFlags;
    put<u16>(at.b, 0x82, id); // plugin offset 0x80 + id +0x02
}
bool seedPluginOffset(dt::Ctx& c, i32*& offO, i32*& offR, i32& savedO,
                      i32& savedR) {
    offO = c.orig<i32*>("_ZN18CVisibilityPlugins21ms_atomicPluginOffsetE");
    offR = c.rev<i32*>("_ZN18CVisibilityPlugins21ms_atomicPluginOffsetE");
    if (!offO || !offR) {
        c.check(false, "ms_atomicPluginOffset");
        return false;
    }
    savedO = *offO;
    savedR = *offR;
    *offO = *offR = 0x80;
    return true;
}
} // namespace
} // namespace b62_dorman

// STATIC: satu argumen modelId saja (akar crash adapter lama).
DT_TEST(models, b62_models_max_passengers,
        "_ZN17CVehicleModelInfo45GetMaximumNumberOfPassengersFromNumberOfDoorsEi") {
    using namespace b62_dorman;
    using Fn = i32 (*)(i32);
    Fn o, r;
    if (!c.pair("_ZN17CVehicleModelInfo45GetMaximumNumberOfPassengersFromNumberOfDoorsEi",
                o, r))
        return;
    void** modelO = c.orig<void**>("_ZN10CModelInfo16ms_modelInfoPtrsE");
    void** modelR = c.rev<void**>("_ZN10CModelInfo16ms_modelInfoPtrsE");
    u8* handlingO = c.orig<u8*>("mod_HandlingManager");
    u8* handlingR = c.rev<u8*>("mod_HandlingManager");
    if (!modelO || !modelR || !handlingO || !handlingR) {
        c.check(false, "passengers globals");
        return;
    }
    struct Scen {
        i32 modelId, vehType;
        i8 doors;
        u8 handlingByte;
        float frontX, frontY, frontZ;
    };
    const Scen scens[] = {
        {400, 5, 4, 0, 0, 0, 0}, {400, 11, 4, 0, 0, 0, 0},
        {425, 0, 4, 0, 0, 0, 0}, {407, 0, 4, 2, 0, 0, 0},
        {508, 0, 4, 0, 0, 0, 0}, {431, 0, 4, 0, 0, 0, 0},
        {437, 0, 2, 0, 0, 0, 0}, {400, 0, 4, 0, 0, 0, 0},
        {400, 0, 0, 0, 1.f, 0, 0}, {400, 0, 0, 2, 0, 1.f, 0},
        {441, 0, 0, 0, 0, 0, 0}, {564, 2, 0, 0, 0, 0, 1.f},
        {400, 0, 1, 2, 0, 0, 0}, {400, 9, 0, 0, 0, 0, 0},
    };
    for (const Scen& s : scens) {
        Buf<0xA0> infoA, infoB;
        Buf<0x360> structA, structB;
        infoA.zero(); infoB.zero(); structA.zero(); structB.zero();
        for (int side = 0; side < 2; ++side) {
            u8* info = side ? infoB.b : infoA.b;
            u8* st = side ? structB.b : structA.b;
            put<i32>(info, kVehType, s.vehType);
            put<i16>(info, kHandlingId, 3);
            info[kNumDoors] = (u8)s.doors;
            put<void*>(info, kStructure, st);
            put<float>(st, 0x30, s.frontX);
            put<float>(st, 0x34, s.frontY);
            put<float>(st, 0x38, s.frontZ);
        }
        void* savedO = modelO[s.modelId];
        void* savedR = modelR[s.modelId];
        modelO[s.modelId] = infoA.b;
        modelR[s.modelId] = infoB.b;
        size_t hOff = 3 * 0xE0 + 0xE0 + 1;
        u8 savedHO = handlingO[hOff], savedHR = handlingR[hOff];
        handlingO[hOff] = handlingR[hOff] = s.handlingByte;
        i32 ov = o(s.modelId);
        i32 rv = r(s.modelId);
        c.expectEq<i32>(ov, rv, "GetMaximumNumberOfPassengers");
        modelO[s.modelId] = savedO;
        modelR[s.modelId] = savedR;
        handlingO[hOff] = savedHO;
        handlingR[hOff] = savedHR;
    }
}

DT_TEST(models, b62_models_atomic_flag_cb,
        "_ZN17CVehicleModelInfo17ClearAtomicFlagCBEP8RwObjectPv",
        "_ZN17CVehicleModelInfo15SetAtomicFlagCBEP8RwObjectPv") {
    using namespace b62_dorman;
    using CbFn = void* (*)(void*, void*);
    CbFn oClear, rClear, oSet, rSet;
    if (!c.pair("_ZN17CVehicleModelInfo17ClearAtomicFlagCBEP8RwObjectPv",
                oClear, rClear) ||
        !c.pair("_ZN17CVehicleModelInfo15SetAtomicFlagCBEP8RwObjectPv",
                oSet, rSet))
        return;
    i32 *offO, *offR, savedO, savedR;
    if (!seedPluginOffset(c, offO, offR, savedO, savedR)) return;
    for (u16 id : {0, 1, 2, 3, 0x2000, 0xFFFF}) {
        for (uintptr_t flag : {0u, 2u, 0x2000u, 0xFFFFu}) {
            Buf<0x100> a, b;
            seedAtomic(a, id, 0x5A);
            seedAtomic(b, id, 0x5A);
            void* data = reinterpret_cast<void*>(flag);
            c.check(oSet(a.b, data) == a.b, "SetAtomicFlagCB ret A");
            c.check(rSet(b.b, data) == b.b, "SetAtomicFlagCB ret B");
            c.expectMem(a.b, b.b, sizeof a.b, "SetAtomicFlagCB");
            c.check(oClear(a.b, data) == a.b, "ClearAtomicFlagCB ret A");
            c.check(rClear(b.b, data) == b.b, "ClearAtomicFlagCB ret B");
            c.expectMem(a.b, b.b, sizeof a.b, "ClearAtomicFlagCB");
        }
    }
    *offO = savedO;
    *offR = savedR;
}

DT_TEST(models, b62_models_hide_ok_cb,
        "_ZN17CVehicleModelInfo25HideAllComponentsAtomicCBEP8RpAtomicPv",
        "_Z23GetOkAndDamagedAtomicCBP8RwObjectPv") {
    using namespace b62_dorman;
    using CbFn = void* (*)(void*, void*);
    CbFn oHide, rHide, oOk, rOk;
    if (!c.pair("_ZN17CVehicleModelInfo25HideAllComponentsAtomicCBEP8RpAtomicPv",
                oHide, rHide) ||
        !c.pair("_Z23GetOkAndDamagedAtomicCBP8RwObjectPv", oOk, rOk))
        return;
    i32 *offO, *offR, savedO, savedR;
    if (!seedPluginOffset(c, offO, offR, savedO, savedR)) return;
    for (u16 id : {0, 1, 2, 3, 0x2000, 0xFFFF}) {
        for (uintptr_t mask : {0u, 1u, 2u, 0x2000u, 0xFFFFu}) {
            Buf<0x100> a, b;
            seedAtomic(a, id, 0x5A);
            seedAtomic(b, id, 0x5A);
            void* d = reinterpret_cast<void*>(mask);
            c.check(oHide(a.b, d) == a.b, "HideAll ret A");
            c.check(rHide(b.b, d) == b.b, "HideAll ret B");
            c.expectMem(a.b, b.b, sizeof a.b, "HideAllComponentsAtomicCB");
        }
        Buf<0x100> a, b;
        seedAtomic(a, id, 0);
        seedAtomic(b, id, 0);
        void* outA[2] = {nullptr, nullptr};
        void* outB[2] = {nullptr, nullptr};
        c.check(oOk(a.b, outA) == a.b, "GetOk ret A");
        c.check(rOk(b.b, outB) == b.b, "GetOk ret B");
        c.check((outA[0] == a.b) == (outB[0] == b.b), "GetOk slot0");
        c.check((outA[1] == a.b) == (outB[1] == b.b), "GetOk slot1");
        c.expectMem(a.b, b.b, sizeof a.b, "GetOkAndDamagedAtomicCB");
    }
    *offO = savedO;
    *offR = savedR;
}

// MoveObjectsCB: frame objectList head (+0xA0) self-linked per sisi,
// atomic parent (+0x08) null agar unlink lama dilewati; lFrame
// atomic (+0x10) sesudahnya menaut ke head frame masing-masing.
DT_TEST(models, b62_models_move_objects_cb,
        "_ZN17CVehicleModelInfo13MoveObjectsCBEP8RwObjectPv") {
    using namespace b62_dorman;
    using CbFn = void* (*)(void*, void*);
    CbFn oMove, rMove;
    if (!c.pair("_ZN17CVehicleModelInfo13MoveObjectsCBEP8RwObjectPv",
                oMove, rMove))
        return;
    for (int iter = 0; iter < 3; ++iter) {
        Buf<0x100> a, b;
        Buf<0xC8> frameA, frameB;
        seedAtomic(a, 7, 0);
        seedAtomic(b, 7, 0);
        frameA.zero();
        frameB.zero();
        // RwLinkList head: next/prev menunjuk dirinya (list kosong).
        put<void*>(frameA.b, 0xA0, frameA.b + 0xA0);
        put<void*>(frameA.b, 0xA8, frameA.b + 0xA0);
        put<void*>(frameB.b, 0xA0, frameB.b + 0xA0);
        put<void*>(frameB.b, 0xA8, frameB.b + 0xA0);
        c.check(oMove(a.b, frameA.b) == a.b, "MoveObjectsCB ret A");
        c.check(rMove(b.b, frameB.b) == b.b, "MoveObjectsCB ret B");
        c.check(get<void*>(a.b, 0x08) == frameA.b, "MoveObjects frame A");
        c.check(get<void*>(b.b, 0x08) == frameB.b, "MoveObjects frame B");
        // Relasi link: lFrame.next/prev dan head.next/prev menunjuk
        // pasangan yang sama di tiap sisi (alamat mentah beda sisi).
        c.check((get<void*>(a.b, 0x10) == frameA.b + 0xA0) ==
                    (get<void*>(b.b, 0x10) == frameB.b + 0xA0),
                "MoveObjects lFrame.next relasi");
        c.check((get<void*>(a.b, 0x18) == frameA.b + 0xA0) ==
                    (get<void*>(b.b, 0x18) == frameB.b + 0xA0),
                "MoveObjects lFrame.prev relasi");
        c.check((get<void*>(frameA.b, 0xA0) == a.b + 0x10) ==
                    (get<void*>(frameB.b, 0xA0) == b.b + 0x10),
                "MoveObjects head.next relasi");
        c.check((get<void*>(frameA.b, 0xA8) == a.b + 0x10) ==
                    (get<void*>(frameB.b, 0xA8) == b.b + 0x10),
                "MoveObjects head.prev relasi");
        c.expectEq<int>(a.b[0x02], b.b[0x02], "MoveObjects objFlags");
        c.expectEq<int>(a.b[0x03], b.b[0x03], "MoveObjects privFlags");
    }
}

DT_TEST(models, b62_models_alpha_cb,
        "_ZN17CVehicleModelInfo18HasAlphaMaterialCBEP10RpMaterialPv",
        "_Z19RemoveWindowAlphaCBP10RpMaterialPv") {
    using namespace b62_dorman;
    using CbFn = void* (*)(void*, void*);
    CbFn oAlpha, rAlpha, oRemove, rRemove;
    if (!c.pair("_ZN17CVehicleModelInfo18HasAlphaMaterialCBEP10RpMaterialPv",
                oAlpha, rAlpha) ||
        !c.pair("_Z19RemoveWindowAlphaCBP10RpMaterialPv", oRemove, rRemove))
        return;
    struct Stored { void* ptr; uint64_t size; uint64_t value; };
    for (u32 color : {0xFF112233u, 0x00112233u, 0x7F000000u, 0u}) {
        Buf<0x40> a, b;
        a.zero(); b.zero();
        put<u32>(a.b, 0x08, color);
        put<u32>(b.b, 0x08, color);
        u8 hasA = 0, hasB = 0;
        void* ra = oAlpha(a.b, &hasA);
        void* rb = rAlpha(b.b, &hasB);
        c.expectEq<int>(hasA, hasB, "HasAlpha flag");
        c.check((ra == nullptr) == (rb == nullptr), "HasAlpha ret null");
        c.check((ra == a.b) == (rb == b.b), "HasAlpha ret self");
        Stored storeA[2]{}, storeB[2]{};
        Stored* cursorA = storeA;
        Stored* cursorB = storeB;
        c.check(oRemove(a.b, &cursorA) == a.b, "RemoveWindowAlpha ret A");
        c.check(rRemove(b.b, &cursorB) == b.b, "RemoveWindowAlpha ret B");
        c.expectMem(a.b, b.b, sizeof a.b, "RemoveWindowAlpha material");
        c.expectEq<long>(cursorA - storeA, cursorB - storeB,
                         "RemoveWindowAlpha cursor");
        if (cursorA > storeA && cursorB > storeB) {
            c.check(storeA[0].ptr == a.b + 0x08, "stored ptr A");
            c.check(storeB[0].ptr == b.b + 0x08, "stored ptr B");
            c.check(storeA[0].size == storeB[0].size, "stored size");
            c.check(storeA[0].value == storeB[0].value, "stored value");
        }
    }
}

DT_TEST(models, b62_models_render_pipe_light,
        "_ZN17CVehicleModelInfo20SetRenderPipelinesCBEP8RpAtomicPv",
        "_ZN17CVehicleModelInfo15SetupLightFlagsEP8CVehicle") {
    using namespace b62_dorman;
    using CbFn = void* (*)(void*, void*);
    using LightFn = void (*)(void*);
    CbFn oPipe, rPipe;
    LightFn oLight, rLight;
    if (!c.pair("_ZN17CVehicleModelInfo20SetRenderPipelinesCBEP8RpAtomicPv",
                oPipe, rPipe) ||
        !c.pair("_ZN17CVehicleModelInfo15SetupLightFlagsEP8CVehicle",
                oLight, rLight))
        return;
    u8* lightsO = c.orig<u8*>("_ZN17CVehicleModelInfo11ms_lightsOnE");
    u8* lightsR = c.rev<u8*>("_ZN17CVehicleModelInfo11ms_lightsOnE");
    if (!lightsO || !lightsR) {
        c.check(false, "ms_lightsOn");
        return;
    }
    u8 savedO[4], savedR[4];
    std::memcpy(savedO, lightsO, 4);
    std::memcpy(savedR, lightsR, 4);
    Buf<0x100> a, b;
    seedAtomic(a, 7, 0);
    seedAtomic(b, 7, 0);
    c.check(oPipe(a.b, nullptr) == a.b, "SetRenderPipelinesCB A");
    c.check(rPipe(b.b, nullptr) == b.b, "SetRenderPipelinesCB B");
    c.expectMem(a.b, b.b, sizeof a.b, "SetRenderPipelinesCB utuh");
    for (int v = 0; v < 256; ++v) {
        Buf<0x730> veh;
        veh.zero();
        veh.b[0x720] = (u8)v;
        std::memset(lightsO, 0xEE, 4);
        std::memset(lightsR, 0xEE, 4);
        oLight(veh.b);
        rLight(veh.b);
        c.expectMem(lightsO, lightsR, 4, "SetupLightFlags");
    }
    std::memcpy(lightsO, savedO, 4);
    std::memcpy(lightsR, savedR, 4);
}
