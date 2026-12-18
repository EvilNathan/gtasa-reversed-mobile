// Differential A/B wave 21: proposal bisa-A/B expansion, sisa
// sesudah wave19 + wave20.
//
// Accounting at HEAD b3406e8 (verified 12,636/18,265; ledger/
// functions-arm64.csv + status-overrides.csv agree on status):
// existing native/tests/*.cpp name 14,825 unique symbols in
// DT_TEST lists (gen_includes.py regex), 2,189 of them covered
// but not yet verified. This file adds direct A/B cases for
// 78 symbols that are in NO existing DT_TEST list (strict
// dedupe against every existing test file and within this
// file, rechecked after assembly), all status `reversed` in
// the ledger, taken only from the bisa-A/B / kelas-A /
// langsung / penuh classification of the proposal drafts
// (device-test/proposals/, classification in the sibling .md).
// Unlike wave19/20, which mostly integrated draft case bodies,
// most bodies here are NEW: the draft .cpp files covered only
// a subset of their own .md langsung classification (TODO
// comments, skeleton check(true), or claims trimmed because
// no body called them), so these cases were written against
// the reversed source bodies + draft fixtures/helpers.
//
//   hudui 03/05/08/09 screen+widget D0 sisa   16 simbol (4 case)
//   pedvehicle/07-attractors-intelligence     10 simbol (2 case)
//   library2/10-fx-sisa                        2 simbol (2 case)
//   saveloadetc/10-cweapon-ai (CPathFind)      5 simbol (1 case)
//   worldaudio/02-world-interior               2 simbol (1 case)
//   coremath/g03-ccam                          3 simbol (2 case)
//   coremath/g06-ccamera                       3 simbol (2 case)
//   worldaudio/03-world-postfx-sprite         32 simbol (4 case)
//   coremath/g05-cworld (CIdleCam target)      5 simbol (1 case)
//   total diklaim di file ini                 78 simbol (19 case)
//   semuanya belum ter-cover & belum verified
//
// Per slice: hudui 16, pedvehicle 10, library2 2, saveloadetc 5,
// worldaudio 34, coremath 11.
//
// Parsial/gate/tidak-bisa entries do NOT enter any DT_TEST
// list here. Dropped with reasons (sisa klaim draft yang belum
// ter-cover, 277 simbol di 75 case, hampir semuanya parsial/
// gate/skeleton): jpeg internal B-parsial, mpg123 parsial,
// openal-alc/effect/source parsial + ReleaseALBuffers
// tidak-bisa, png simplified P, nv parsial/tidak (termasuk
// sentinel divergen NvAPKSize/NvAPKClose), fx 42 Load
// bersyarat probe file + render parsial, g04 filemgr P-file,
// gameanim02/08 D0 parsial, gameanim07 parsial, platform06
// placeholder, saveloadetc06/09 guard parsial + save10 weapon
// guard, save07 ManageDummy, wa05 BulletTraces::Render
// parsial, wa07 time parsial, wa10 kelas P. Every claimed
// symbol below is actually called in its case body (literal
// mangled name in the body, rechecked after assembly); no
// check(true) skeleton oracles.
//
// Sisa A/B langsung TIDAK habis: scan tabel klasifikasi .md
// menemukan >=517 simbol langsung belum ter-cover sebelum
// file ini (renderware core-pipe-driver/pipes-custom/rq-texdb/
// rwstuff-visibility, worldaudio wa01/wa03 sisa/wa06,
// coremath g05 LOS/misc, dll.); wave21 mengambil 78 yang
// fixture-nya sudah ada di draft. Sisa langsung besar itu
// untuk wave berikutnya, bukan parsial.
//
// Each section is wrapped in its own wave21_* namespace so
// draft anonymous-namespace helpers cannot collide in this
// single TU; case names are w21_* (unique vs existing files).
// BELUM TERBUKTI: not built or run on device yet; a passing
// case raises exactly its listed symbols to verified, nothing
// here is verified by being written.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <climits>
#include <cmath>
#include <csetjmp>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fcntl.h>
#include <functional>
#include <initializer_list>
#include <limits>
#include <map>
#include <memory>
#include <pthread.h>
#include <string>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <tuple>
#include <unistd.h>
#include <utility>
#include <vector>
#include <string.h>

#undef P
#undef PAIR
#undef DPAIR
// ==================================================================
// hudui D0 sisa (03/05/08/09): 16 simbol baru (4 case).
// Klasifikasi A/bisa di .md masing-masing; absen dari wave15
// generic empty-state (fixture bukan heap) dan tidak diklaim
// wave19/20. Pola: SelectScreen D0 test_hud_core2
// case_menu_select (malloc + vtable sisi sendiri + items
// kosong), diperkuat varian items terisi: item palsu dengan
// vtable perekam adapter (slot D0) membuktikan loop delete
// SelectScreen::~SelectScreen, selected.dataPtr malloc bebas,
// arrowTex null. MainMenuScreen = FlowScreen (items MenuItem
// itemTex null). CWidgetHelpText: m_pInstance + slot statik
// CWidget dibersihkan. Selection D0 = bare operator delete
// (oracle lemah, preseden hud_core2; md kelas A).
// ==================================================================
namespace wave21_hudui_d0 {
namespace {
template <typename T> void put(void* p, size_t off, T v) {
    std::memcpy(static_cast<uint8_t*>(p) + off, &v, sizeof(T));
}
template <typename T> T get(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const uint8_t*>(p) + off, sizeof(T));
    return v;
}
int g_itemDeletes = 0;
void itemDtorStub(void*) { ++g_itemDeletes; }
void* g_itemVtable[4] = {(void*)&itemDtorStub, (void*)&itemDtorStub,
                         (void*)&itemDtorStub, (void*)&itemDtorStub};

struct Spec {
    const char* mangled;
    const char* vtable; // nullptr = jangan seed vptr
    size_t size;
    int kind; // 0 select, 1 flow, 2 widget-help, 3 selection,
              // 4 keyboard-controls
};
void seedObject(dt::Ctx& c, uint8_t* obj, const Spec& sp, bool origSide,
                bool filled) {
    std::memset(obj, 0, sp.size);
    if (sp.vtable) {
        void* vt = origSide ? c.origFn(sp.vtable) : c.revFn(sp.vtable);
        c.check(vt != nullptr, sp.vtable);
        if (vt) put<void*>(obj, 0, (char*)vt + 0x10);
    }
    if (sp.kind == 0 || sp.kind == 4) {
        // SelectScreen: items OSArray +0x20, selected +0x30.
        if (filled) {
            void** items = (void**)std::malloc(3 * sizeof(void*));
            for (int i = 0; i < 3; ++i) {
                uint8_t* item = (uint8_t*)std::malloc(0x28);
                std::memset(item, 0, 0x28);
                put<void*>(item, 0, g_itemVtable);
                items[i] = item;
            }
            put<uint32_t>(obj, 0x20, 3);
            put<uint32_t>(obj, 0x24, 3);
            put<void*>(obj, 0x28, items);
            float* sel = (float*)std::malloc(2 * sizeof(float));
            sel[0] = 1.5f; sel[1] = -2.5f;
            put<uint32_t>(obj, 0x30, 2);
            put<uint32_t>(obj, 0x34, 2);
            put<void*>(obj, 0x38, sel);
        }
        if (sp.kind == 4 && filled) {
            // m_MappingStructs OSArray +0x48, stride 0x218,
            // whitelist OSArray di +0x208 tiap struct.
            uint8_t* structs = (uint8_t*)std::calloc(2, 0x218);
            for (int i = 0; i < 2; ++i) {
                int32_t* wl = (int32_t*)std::malloc(4 * sizeof(int32_t));
                for (int j = 0; j < 4; ++j) wl[j] = i * 10 + j;
                put<uint32_t>(structs + i * 0x218, 0x208, 4);
                put<uint32_t>(structs + i * 0x218, 0x20C, 4);
                put<void*>(structs + i * 0x218, 0x210, wl);
            }
            put<uint32_t>(obj, 0x48, 2);
            put<uint32_t>(obj, 0x4C, 2);
            put<void*>(obj, 0x50, structs);
        }
    } else if (sp.kind == 1 && filled) {
        // FlowScreen items OSArray<MenuItem> +0x58, stride 0x18,
        // itemTex +0x00 null.
        uint8_t* items = (uint8_t*)std::calloc(2, 0x18);
        put<uint32_t>(obj, 0x58, 2);
        put<uint32_t>(obj, 0x5C, 2);
        put<void*>(obj, 0x60, items);
    }
}
void runSpecs(dt::Ctx& c, const Spec* specs, int n) {
    using D0Fn = void (*)(void*);
    for (int i = 0; i < n; ++i) {
        const Spec& sp = specs[i];
        D0Fn o, r;
        if (!c.pair(sp.mangled, o, r)) return;
        for (int filled = 0; filled < 2; ++filled) {
            uint8_t* a = (uint8_t*)std::malloc(sp.size);
            uint8_t* b = (uint8_t*)std::malloc(sp.size);
            seedObject(c, a, sp, true, filled != 0);
            seedObject(c, b, sp, false, filled != 0);
            // CWidgetHelpText: m_pInstance + slot statik CWidget.
            uint8_t *instO = nullptr, *instR = nullptr;
            uint8_t *slotO[4] = {}, *slotR[4] = {};
            if (sp.kind == 2) {
                if (!c.pair<uint8_t*>(
                        "_ZN15CWidgetHelpText11m_pInstanceE", instO,
                        instR))
                    return;
                put<void*>(instO, 0, a);
                put<void*>(instR, 0, b);
                const char* slotNames[4] = {
                    "_ZN7CWidget21m_pInitialTouchWidgetE",
                    "_ZN7CWidget17m_pReleasedWidgetE",
                    "_ZN7CWidget15m_pSwipedWidgetE",
                    "_ZN7CWidget18m_pPinchZoomWidgetE"};
                for (int s = 0; s < 4; ++s) {
                    if (!c.pair<uint8_t*>(slotNames[s], slotO[s],
                                          slotR[s]))
                        return;
                    int cnt = s == 3 ? 1 : 4;
                    for (int j = 0; j < cnt; ++j) {
                        put<void*>(slotO[s], j * 8,
                                   j == 1 ? (void*)a : nullptr);
                        put<void*>(slotR[s], j * 8,
                                   j == 1 ? (void*)b : nullptr);
                    }
                }
            }
            g_itemDeletes = 0;
            o(a);
            int delO = g_itemDeletes;
            g_itemDeletes = 0;
            r(b);
            int delR = g_itemDeletes;
            c.expectEq(delO, delR, "D0 item delete loop");
            if (filled && sp.kind == 0) c.expectEq(delO, 3, "3 items");
            if (filled && sp.kind == 4) c.expectEq(delO, 3, "3 items kb");
            if (sp.kind == 2) {
                c.check(get<void*>(instO, 0) == nullptr &&
                            get<void*>(instR, 0) == nullptr,
                        "HelpText m_pInstance cleared");
                for (int s = 0; s < 4; ++s) {
                    int cnt = s == 3 ? 1 : 4;
                    for (int j = 0; j < cnt; ++j)
                        c.check(get<void*>(slotO[s], j * 8) == nullptr &&
                                    get<void*>(slotR[s], j * 8) ==
                                        nullptr,
                                "CWidget static slot cleared");
                }
            }
        }
    }
}
} // namespace

DT_TEST(hudui, w21_screen_d0_a,
        "_ZN14LanguageScreenD0Ev", "_ZN11StatsScreenD0Ev",
        "_ZN11YesNoScreenD0Ev", "_ZN8OkScreenD0Ev") {
    static const Spec specs[] = {
        {"_ZN14LanguageScreenD0Ev", "_ZTV14LanguageScreen", 0x60, 0},
        {"_ZN11StatsScreenD0Ev", "_ZTV11StatsScreen", 0x58, 0},
        {"_ZN11YesNoScreenD0Ev", "_ZTV11YesNoScreen", 0x80, 0},
        {"_ZN8OkScreenD0Ev", "_ZTV8OkScreen", 0x78, 0},
    };
    runSpecs(c, specs, 4);
}
DT_TEST(hudui, w21_screen_d0_b,
        "_ZN11AudioScreenD0Ev", "_ZN10LoadScreenD0Ev",
        "_ZN13DisplayScreenD0Ev", "_ZN14DownloadScreenD0Ev") {
    static const Spec specs[] = {
        {"_ZN11AudioScreenD0Ev", "_ZTV11AudioScreen", 0x60, 0},
        {"_ZN10LoadScreenD0Ev", "_ZTV10LoadScreen", 0x60, 0},
        {"_ZN13DisplayScreenD0Ev", "_ZTV13DisplayScreen", 0x60, 0},
        {"_ZN14DownloadScreenD0Ev", "_ZTV14DownloadScreen", 0x68, 0},
    };
    runSpecs(c, specs, 4);
}
DT_TEST(hudui, w21_screen_d0_c,
        "_ZN10SaveScreenD0Ev", "_ZN12DeleteScreenD0Ev",
        "_ZN15CloudWaitScreenD0Ev", "_ZN14MainMenuScreenD0Ev") {
    static const Spec specs[] = {
        {"_ZN10SaveScreenD0Ev", "_ZTV10SaveScreen", 0x68, 0},
        {"_ZN12DeleteScreenD0Ev", "_ZTV12DeleteScreen", 0x60, 0},
        {"_ZN15CloudWaitScreenD0Ev", "_ZTV15CloudWaitScreen", 0x80, 0},
        {"_ZN14MainMenuScreenD0Ev", "_ZTV14MainMenuScreen", 0x78, 1},
    };
    runSpecs(c, specs, 4);
}
DT_TEST(hudui, w21_widget_selection_d0,
        "_ZN15CWidgetHelpTextD0Ev",
        "_ZN22KeyboardControlsScreenD0Ev",
        "_ZN10LoadScreen19LoadScreenSelectionD0Ev",
        "_ZN12DeleteScreen21DeleteScreenSelectionD0Ev") {
    static const Spec specs[] = {
        {"_ZN15CWidgetHelpTextD0Ev", "_ZTV15CWidgetHelpText", 0x20D8, 2},
        {"_ZN22KeyboardControlsScreenD0Ev",
         "_ZTV22KeyboardControlsScreen", 0x2B0, 4},
        {"_ZN10LoadScreen19LoadScreenSelectionD0Ev", nullptr, 0x18, 3},
        {"_ZN12DeleteScreen21DeleteScreenSelectionD0Ev", nullptr, 0x18,
         3},
    };
    runSpecs(c, specs, 4);
}
} // namespace wave21_hudui_d0

#undef P
#undef PAIR
#undef DPAIR
// ==================================================================
// pedvehicle/07-attractors-intelligence: 10 simbol baru (2 case).
// D0 subclass CPedAttractor klasifikasi bisa di .md (self = slot
// pool khusus + entity/array seperti D2); draft hanya mengklaim
// D2/operator new/delete. Helper FakePool/RefGuard dari draft.
// ==================================================================
namespace wave21_ped07 {
namespace {

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;
using i16 = int16_t;
using i32 = int32_t;

template <typename T> void put(void* base, size_t off, T v) {
    std::memcpy(static_cast<u8*>(base) + off, &v, sizeof(T));
}
template <typename T> T get(const void* base, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const u8*>(base) + off, sizeof(T));
    return v;
}
void fillPat(void* p, size_t n, unsigned seed = 0xA7) {
    auto* b = static_cast<u8*>(p);
    for (size_t i = 0; i < n; ++i)
        b[i] = static_cast<u8>(seed + i * 37 + (i >> 3));
}
bool ptrLike(u64 v) {
    v &= 0x00FFFFFFFFFFFFFFULL;
    return (v & 7) == 0 && v > 0x100000 && v < 0x800000000000ULL;
}
// Bandingkan dua buffer; qword yang sama-sama mirip pointer tapi
// beda alamat (vptr orig/rev, pointer fixture/pool per-side)
// disamakan. Konsekuensi: perbedaan pointer-ke-global pada lane
// seperti itu tidak tertangkap — fungsi yang menulis pointer
// semacam itu dicek terpisah lewat field eksplisit di bawah.
void expectNorm(dt::Ctx& c, const void* a, const void* b, size_t n,
                const char* what) {
    alignas(8) static u8 na[0x1000], nb[0x1000];
    std::memcpy(na, a, n);
    std::memcpy(nb, b, n);
    for (size_t i = 0; i + 8 <= n; i += 8) {
        u64 x = get<u64>(na, i), y = get<u64>(nb, i);
        if (x != y && ptrLike(x) && ptrLike(y))
            put<u64>(na, i, 0), put<u64>(nb, i, 0);
    }
    c.expectMem(na, nb, n, what);
}

// ---- Fake task recording -------------------------------------
// Vtable slot: 1 deleting-dtor, 3 GetSubTask (+0x08),
// 4 IsSimpleTask, 5 GetTaskType, 7 MakeAbortable, 9 ProcessPed.
// Konfigurasi adapter di +0x30 (type), +0x34 (simple),
// +0x35 (abort return), +0x36 (process return), +0x38 (delete
// count), +0x3C (abort priority terakhir). +0x10 bebas untuk
// moveState go-to, +0x20 untuk slot wait — jangan ditimpa.
struct FakeTask {
    alignas(8) u8 buf[0x40];
};
int g_abortCalls = 0;
void fakeDelete(void* t) { put<i32>(t, 0x38, get<i32>(t, 0x38) + 1); }
void* fakeSubTask(void* t) { return get<void*>(t, 0x08); }
bool fakeSimple(void* t) { return get<u8>(t, 0x34) != 0; }
i32 fakeType(void* t) { return get<i32>(t, 0x30); }
bool fakeAbort(void* t, void*, i32 prio, void*) {
    ++g_abortCalls;
    put<i32>(t, 0x3C, prio);
    return get<u8>(t, 0x35) != 0;
}
bool fakeProcess(void* t, void*) { return get<u8>(t, 0x36) != 0; }
long fakeZero(void*) { return 0; }
void* g_fakeTaskVtable[16];
struct FakeTaskVtableInit {
    FakeTaskVtableInit() {
        for (auto*& s : g_fakeTaskVtable)
            s = reinterpret_cast<void*>(&fakeZero);
        g_fakeTaskVtable[1] = reinterpret_cast<void*>(&fakeDelete);
        g_fakeTaskVtable[3] = reinterpret_cast<void*>(&fakeSubTask);
        g_fakeTaskVtable[4] = reinterpret_cast<void*>(&fakeSimple);
        g_fakeTaskVtable[5] = reinterpret_cast<void*>(&fakeType);
        g_fakeTaskVtable[7] = reinterpret_cast<void*>(&fakeAbort);
        g_fakeTaskVtable[9] = reinterpret_cast<void*>(&fakeProcess);
    }
} g_fakeTaskVtableInit;

void initTask(FakeTask& t, i32 type, bool simple = true,
              void* sub = nullptr) {
    std::memset(t.buf, 0, sizeof t.buf);
    put<void*>(t.buf, 0x00, g_fakeTaskVtable);
    put<void*>(t.buf, 0x08, sub);
    put<i32>(t.buf, 0x30, type);
    put<u8>(t.buf, 0x34, simple ? 1 : 0);
    put<u8>(t.buf, 0x35, 1);
    put<u8>(t.buf, 0x36, 1);
}

// ---- Pool palsu (layout CPool: storage/flags/size/freeIndex) -
struct Pool {
    void* storage;
    u8* flags;
    i32 size;
    i32 freeIndex;
    u8 owns, deal, pad[6];
};
static_assert(sizeof(Pool) == 0x20, "pool layout");
template <int kStride, int kSlots = 16> struct FakePool {
    alignas(16) u8 storage[kSlots * kStride];
    u8 flags[64];
    Pool pool{};
    void** slot = nullptr;
    void* saved = nullptr;
    void reset(int occupied) {
        fillPat(storage, sizeof storage, 0x51);
        for (int i = 0; i < 64; ++i)
            flags[i] = static_cast<u8>(0x80 | (i * 11 & 0x7F));
        for (int i = 0; i < occupied; ++i)
            flags[i] = 1;
        pool.storage = storage;
        pool.flags = flags;
        pool.size = kSlots;
        pool.freeIndex = occupied;
    }
    bool install(dt::Ctx& c, const char* sym, bool origSide) {
        slot = origSide ? c.orig<void**>(sym) : c.rev<void**>(sym);
        if (!slot) {
            c.check(false, sym);
            return false;
        }
        saved = *slot;
        *slot = &pool;
        return true;
    }
    void restore() {
        if (slot)
            *slot = saved;
        slot = nullptr;
    }
    u8* at(int i) { return storage + i * kStride; }
    int indexOf(const void* p) const {
        auto d = static_cast<const u8*>(p) - storage;
        return (d >= 0 && d < (int)sizeof storage) ? int(d / kStride) : -1;
    }
};

// RefGuard: CReferences::pEmptyList rantai node palsu per sisi.
struct RefGuard {
    struct Node { void* next; void* ref; };
    Node nodesO[64], nodesR[64];
    void** slotO = nullptr, **slotR = nullptr;
    void* savedO = nullptr, *savedR = nullptr;
    static void link(Node* n) {
        for (int i = 0; i < 64; ++i) {
            n[i].next = i + 1 < 64 ? (void*)&n[i + 1] : nullptr;
            n[i].ref = nullptr;
        }
    }
    bool install(dt::Ctx& c) {
        slotO = c.orig<void**>("_ZN11CReferences10pEmptyListE");
        slotR = c.rev<void**>("_ZN11CReferences10pEmptyListE");
        if (!slotO || !slotR) {
            c.check(false, "pEmptyList");
            return false;
        }
        savedO = *slotO;
        savedR = *slotR;
        link(nodesO);
        link(nodesR);
        *slotO = nodesO;
        *slotR = nodesR;
        return true;
    }
    void restore() {
        if (slotO) *slotO = savedO;
        if (slotR) *slotR = savedR;
    }
};

// SArray header {numAlloced, numEntries, dataPtr} di offset.
void seedSArray(void* base, size_t off, u32 alloced, u32 entries,
                void* data) {
    put<u32>(base, off, alloced);
    put<u32>(base, off + 4, entries);
    put<void*>(base, off + 8, data);
}

// Global SArray per sisi (ms_tasks / ms_displacements): seed
// header ke buffer adapter, pulihkan header lama sesudahnya.
struct GlobalSArray {
    u8* o = nullptr, *r = nullptr;
    u8 savedO[0x10], savedR[0x10];
    bool resolve(dt::Ctx& c, const char* sym) {
        o = c.orig<u8*>(sym);
        r = c.rev<u8*>(sym);
        if (!o || !r) {
            c.check(false, sym);
            return false;
        }
        std::memcpy(savedO, o, 0x10);
        std::memcpy(savedR, r, 0x10);
        return true;
    }
    void seed(void* dataO, void* dataR, u32 alloced, u32 entries) {
        seedSArray(o, 0, alloced, entries, dataO);
        seedSArray(r, 0, alloced, entries, dataR);
    }
    void restore() {
        if (o) std::memcpy(o, savedO, 0x10);
        if (r) std::memcpy(r, savedR, 0x10);
    }
};

// Attractor fixture 0xD0. Array antre/pair buffer per sisi.
struct Attractor {
    alignas(8) u8 buf[0xD0];
    void* attractArr[8];
    void* arrivedArr[8];
    alignas(8) u8 pairs[8 * 0x20];
    void build(void* vptr, void* effect, void* entity) {
        fillPat(buf, sizeof buf, 0xA7);
        put<void*>(buf, 0x00, vptr);
        put<void*>(buf, 0x08, effect);
        put<void*>(buf, 0x10, entity);
        seedSArray(buf, 0x18, 8, 0, attractArr);
        seedSArray(buf, 0x28, 8, 0, arrivedArr);
        seedSArray(buf, 0x38, 8, 0, pairs);
        put<i32>(buf, 0x48, 5);        // maxNoOfPeds
        put<float>(buf, 0x4C, 1.0f);   // spacing
        put<float>(buf, 0x50, 30000.f);
        put<float>(buf, 0x54, 3000.f);
        put<float>(buf, 0x58, 0.2f);
        put<float>(buf, 0x5C, 0.1f);
        put<float>(buf, 0x60, 0.1f);    // deltaPos
        put<float>(buf, 0x64, 0.1f);    // deltaHeading
        put<float>(buf, 0x68, 100.f);   // m_vPos
        put<float>(buf, 0x6C, 200.f);
        put<float>(buf, 0x70, 10.f);
        put<float>(buf, 0x74, 0.f);     // queueDir
        put<float>(buf, 0x78, 1.f);
        put<float>(buf, 0x7C, 0.f);
        put<float>(buf, 0x80, 1.f);     // useDir
        put<float>(buf, 0x84, 0.f);
        put<float>(buf, 0x88, 0.f);
        put<i32>(buf, 0x8C, 4);        // moveState
        std::memset(buf + 0x90, 0, 64);
    }
    void setQueue(bool arrived, void* const* peds, u32 n) {
        void** arr = arrived ? arrivedArr : attractArr;
        for (u32 i = 0; i < n; ++i)
            arr[i] = peds[i];
        put<u32>(buf, arrived ? 0x2C : 0x1C, n);
    }
    void setPair(u32 i, void* ped, void* task, i32 slot, i32 match,
                 bool used) {
        u8* p = pairs + i * 0x20;
        std::memset(p, 0, 0x20);
        put<void*>(p, 0x00, ped);
        put<void*>(p, 0x08, task);
        put<i32>(p, 0x10, slot);
        put<i32>(p, 0x14, match);
        put<u8>(p, 0x18, used ? 1 : 0);
        put<u32>(buf, 0x3C, i + 1);
    }
};

// Effect 0x40 bersama (identity sama kedua sisi).
void buildEffect(u8* e, u8 subtype) {
    std::memset(e, 0, 0x40);
    put<float>(e, 0x00, 1.f);   // m_posn
    put<float>(e, 0x04, 2.f);
    put<float>(e, 0x08, 3.f);
    e[0x0C] = 3;                // attractor
    put<float>(e, 0x10, 0.f);   // queueDir
    put<float>(e, 0x14, 1.f);
    put<float>(e, 0x18, 0.f);
    put<float>(e, 0x1C, 1.f);   // useDir
    put<float>(e, 0x20, 0.f);
    put<float>(e, 0x24, 0.f);
    put<float>(e, 0x28, 0.f);   // forwardDir
    put<float>(e, 0x2C, 0.f);
    put<float>(e, 0x30, 1.f);
    e[0x34] = subtype;
    std::memcpy(e + 0x38, "TESTSCR", 8); // tanpa '%'
}
// CMatrix 0x50 bersama: rotasi Z 90 derajat + translasi.
void buildMatrix(u8* m) {
    std::memset(m, 0, 0x50);
    put<float>(m, 0x00, 0.f);  put<float>(m, 0x04, 1.f);  // right
    put<float>(m, 0x10, -1.f); put<float>(m, 0x14, 0.f);  // up
    put<float>(m, 0x28, 1.f);                             // forward z
    put<float>(m, 0x30, 10.f);                            // tx
    put<float>(m, 0x34, 20.f);
    put<float>(m, 0x38, 30.f);
}

alignas(8) u8 g_fakePeds[6][0x40];
void* pedPtr(int i) { return i < 0 ? nullptr : (void*)g_fakePeds[i]; }

} // namespace

DT_TEST(pedvehicle07, w21_attr_d0_a,
        "_ZN20CPedShelterAttractorD0Ev", "_ZN16CPedAtmAttractorD0Ev",
        "_ZN17CPedSeatAttractorD0Ev", "_ZN17CPedStopAttractorD0Ev",
        "_ZN18CPedPizzaAttractorD0Ev") {
    static const char* kSyms[] = {
        "_ZN20CPedShelterAttractorD0Ev", "_ZN16CPedAtmAttractorD0Ev",
        "_ZN17CPedSeatAttractorD0Ev", "_ZN17CPedStopAttractorD0Ev",
        "_ZN18CPedPizzaAttractorD0Ev"};
    for (const char* sym : kSyms) {
        void (*oD0)(void*), (*rD0)(void*);
        if (!c.pair(sym, oD0, rD0)) return;
        for (int trial = 0; trial < 2; ++trial) {
            FakePool<0xEC> poolO, poolR;
            poolO.reset(4);
            poolR.reset(4);
            poolO.pool.freeIndex = poolR.pool.freeIndex = 9;
            if (!poolO.install(c, "_ZN6CPools20ms_pPedAttractorPoolE",
                               true))
                return;
            if (!poolR.install(c, "_ZN6CPools20ms_pPedAttractorPoolE",
                               false))
                return;
            RefGuard refs;
            if (!refs.install(c)) return;
            alignas(8) u8 entO[0x60], entR[0x60];
            u8* objs[2] = {poolO.at(3), poolR.at(3)};
            u8* ents[2] = {entO, entR};
            for (int s = 0; s < 2; ++s) {
                std::memset(objs[s], 0, 0xD0);
                std::memset(ents[s], 0, 0x60);
                ents[s][0x5A] = 4; // object: reference diambil
                if (trial) {
                    put<void*>(objs[s], 0x10, ents[s]); // m_pEntity
                    // RegisterReference manual: node dari RefGuard
                    // tidak dipakai di sini; pReferences di-seed
                    // node palsu agar CleanUpOldReference melepas.
                    static RefGuard::Node node[2];
                    node[s].next = nullptr;
                    node[s].ref = &objs[s];
                    // ref harus menunjuk field m_pEntity objek:
                    node[s].ref = objs[s] + 0x10;
                    put<void*>(ents[s], 0x38, &node[s]);
                    // 3 SArray dataPtr malloc (attract/arrived/pairs)
                    put<void*>(objs[s], 0x20, std::malloc(16));
                    put<void*>(objs[s], 0x30, std::malloc(16));
                    put<void*>(objs[s], 0x40, std::malloc(16));
                }
            }
            oD0(objs[0]);
            rD0(objs[1]);
            c.expectMem(poolO.flags, poolR.flags, 16,
                        "attr D0 pool flags");
            c.check((poolO.flags[3] & 0x80) != 0, "slot freed");
            c.expectEq<int>(poolO.pool.freeIndex, poolR.pool.freeIndex,
                            "attr D0 freeIndex");
            c.expectEq<int>(poolO.pool.freeIndex, 3, "freeIndex=slot");
            if (trial)
                c.check(get<void*>(entO, 0x38) == nullptr &&
                            get<void*>(entR, 0x38) == nullptr,
                        "D0 cleans reference");
            refs.restore();
            poolO.restore();
            poolR.restore();
        }
    }
}
DT_TEST(pedvehicle07, w21_attr_d0_b,
        "_ZN26CPedTriggerScriptAttractorD0Ev",
        "_ZN19CPedLookAtAttractorD0Ev",
        "_ZN21CPedScriptedAttractorD0Ev",
        "_ZN17CPedParkAttractorD0Ev",
        "_ZN17CPedStepAttractorD0Ev") {
    static const char* kSyms[] = {
        "_ZN26CPedTriggerScriptAttractorD0Ev",
        "_ZN19CPedLookAtAttractorD0Ev",
        "_ZN21CPedScriptedAttractorD0Ev",
        "_ZN17CPedParkAttractorD0Ev",
        "_ZN17CPedStepAttractorD0Ev"};
    for (const char* sym : kSyms) {
        void (*oD0)(void*), (*rD0)(void*);
        if (!c.pair(sym, oD0, rD0)) return;
        FakePool<0xEC> poolO, poolR;
        poolO.reset(6);
        poolR.reset(6);
        poolO.pool.freeIndex = poolR.pool.freeIndex = 12;
        if (!poolO.install(c, "_ZN6CPools20ms_pPedAttractorPoolE", true))
            return;
        if (!poolR.install(c, "_ZN6CPools20ms_pPedAttractorPoolE", false))
            return;
        RefGuard refs;
        if (!refs.install(c)) return;
        u8* objs[2] = {poolO.at(5), poolR.at(5)};
        for (int s = 0; s < 2; ++s) {
            std::memset(objs[s], 0, 0xD0);
            put<void*>(objs[s], 0x20, std::malloc(8));
            put<void*>(objs[s], 0x30, std::malloc(8));
            put<void*>(objs[s], 0x40, std::malloc(8));
        }
        oD0(objs[0]);
        rD0(objs[1]);
        c.expectMem(poolO.flags, poolR.flags, 16, "attr D0 pool flags b");
        c.expectEq<int>(poolO.pool.freeIndex, 5, "freeIndex=slot b");
        c.expectEq<int>(poolO.pool.freeIndex, poolR.pool.freeIndex,
                        "attr D0 freeIndex b");
        refs.restore();
        poolO.restore();
        poolR.restore();
    }
}
} // namespace wave21_ped07

#undef P
#undef PAIR
#undef DPAIR
// ==================================================================
// library2/10-fx-sisa: 2 simbol baru (2 case). Hanya kelompok
// "Bisa (3) tanpa prasyarat baru" di .md yang belum ter-cover:
// FxInfoSelfLit_c::Load (bare ret, seluruh badannya) +
// FxManager_c::FreeUpParticle (body draft apa adanya). 42 Load
// bersyarat probe file + render parsial TIDAK diambil.
// ==================================================================
namespace wave21_fx10 {
namespace {

void putU8(unsigned char* p, size_t off, uint8_t v) { p[off] = v; }
void putI32(unsigned char* p, size_t off, int32_t v) {
    std::memcpy(p + off, &v, 4);
}
void putPtr(unsigned char* p, size_t off, const void* v) {
    std::memcpy(p + off, &v, 8);
}
template <typename T> T getAt(const unsigned char* p, size_t off) {
    T v; std::memcpy(&v, p + off, sizeof(T)); return v;
}

// Arena pool per sisi (pola wave5, 256KiB).
alignas(16) unsigned char g_arena[2][0x40000];
alignas(16) unsigned char g_scratch[2][0x2000];

struct Seed {
    unsigned char* man[2] = {nullptr, nullptr}; // g_fxMan orig/rev
    unsigned char* fx[2] = {nullptr, nullptr};  // g_fx orig/rev
    uintptr_t origBase = 0;
    bool ok = false;
    bool init(dt::Ctx& c) {
        if (ok) return true;
        void* anchor = c.origFn("_ZN11FxManager_cC1Ev"); // 0x43DBA4
        if (!anchor) { c.check(false, "fx10 anchor"); return false; }
        origBase = reinterpret_cast<uintptr_t>(anchor) - 0x43DBA4;
        man[0] = reinterpret_cast<unsigned char*>(origBase + 0xA06380);
        fx[0] = reinterpret_cast<unsigned char*>(origBase + 0xA062A8);
        man[1] = static_cast<unsigned char*>(c.revFn("g_fxMan"));
        fx[1] = static_cast<unsigned char*>(c.revFn("g_fx"));
        if (!man[1] || !fx[1]) { c.check(false, "fx10 rev globals"); return false; }
        ok = true;
        return true;
    }
    // Nolkan manager+fx, pasang arena pool (m_pMem 0x100, m_size
    // 0x108, m_currByte 0x10C — pola wave5 seed()).
    void seed() {
        for (int s = 0; s < 2; ++s) {
            std::memset(man[s], 0, 0x118);
            std::memset(fx[s], 0, 0xA8);
            std::memset(g_arena[s], 0, sizeof g_arena[s]);
            std::memset(g_scratch[s], 0, sizeof g_scratch[s]);
            putPtr(man[s], 0x100, g_arena[s]);
            putI32(man[s], 0x108, (int32_t)sizeof g_arena[s]);
            putI32(man[s], 0x10C, 0);
        }
    }
    uint32_t poolUsed(int s) const { return getAt<uint32_t>(man[s], 0x10C); }
};
Seed g_seed;

// ---- file sintetis ---------------------------------------------------
// Adapter menulis file yang sama, lalu membuka lewat OpenFile bebas
// (_Z8OpenFilePKcS0_, sudah verified; tidak diklaim di sini) per sisi.
// CFileMgr::OpenFile: nama tanpa ':' diberi prefix ms_dirName; seed
// ms_dirName="" + fileDataArea=0 (OSFDA_Storage) kedua sisi.
// RISIKO BELUM TERBUKTI: OS_FileOpen orig mungkin memberi prefix root
// storage sendiri / menolak path absolut / butuh Initialise (ZIP).
// Probe mencoba dua varian nama dan mencatat eksplisit mana yang jalan.
} // namespace
DT_TEST(fx10, w21_fx_free_up_particle,
        "_ZN11FxManager_c14FreeUpParticleEv") {
    using Fn = void (*)(void*);
    Fn o, r;
    if (!c.pair("_ZN11FxManager_c14FreeUpParticleEv", o, r)) return;
    if (!g_seed.init(c)) return;
    for (int trial = 0; trial < 8; ++trial) {
        g_seed.seed(); // SEBELUM bangun graf: seed menolkan scratch
        // Bangun graf identik per sisi di scratch masing-masing.
        unsigned char* sys[2][2];
        unsigned char* prt[2];
        for (int s = 0; s < 2; ++s) {
            unsigned char* base = g_scratch[s];
            std::memset(base, 0, 0x1000);
            unsigned char* bp = base;              // FxSystemBP 0x38
            unsigned char* prim = base + 0x100;    // FxEmitterBP 0x78
            unsigned char** primPtrs =
                reinterpret_cast<unsigned char**>(base + 0x200);
            prt[s] = base + 0x300;                 // FxEmitterPrt 0x48
            sys[s][0] = base + 0x400;              // FxSystem 0x148
            sys[s][1] = base + 0x600;
            bp[0x23] = 1;                          // m_numFxPrimBPs
            putPtr(bp, 0x28, primPtrs);
            primPtrs[0] = prim;
            // prim m_particleList di +0x40: head/tail/count.
            putPtr(prim, 0x40, prt[s]);
            putPtr(prim, 0x48, prt[s]);
            putI32(prim, 0x50, 1);
            putPtr(prt[s], 0x30, sys[s][1]);       // m_fxSysPtr
            putPtr(sys[s][0], 0x10, bp);           // m_bpPtr
            putPtr(sys[s][1], 0x10, bp);
            sys[s][0][0x7A] = 0x20;                // mustCreatePrts
        }
        for (int s = 0; s < 2; ++s) {
            // g_fxMan.m_fxSystemList di +0x18 (head 0x18, tail 0x20,
            // count 0x28); m_emitterParticleList di +0x38.
            putPtr(sys[s][0], 0x08, sys[s][1]);    // m_next
            putPtr(sys[s][1], 0x00, sys[s][0]);    // m_prev
            putPtr(g_seed.man[s], 0x18, sys[s][0]);
            putPtr(g_seed.man[s], 0x20, sys[s][1]);
            putI32(g_seed.man[s], 0x28, 2);
        }
        std::srand(1234 + trial);
        o(g_seed.man[0]);
        std::srand(1234 + trial);
        r(g_seed.man[1]);
        // Partikel terlepas dari prim dan masuk pool global kedua sisi.
        for (int s = 0; s < 2; ++s) {
            c.expectEq<int32_t>(
                getAt<int32_t>(g_scratch[s] + 0x100, 0x50), 0,
                "FreeUpParticle prim list empty");
            c.expectEq<int32_t>(
                getAt<int32_t>(g_seed.man[s], 0x48), 1,
                "FreeUpParticle returned to pool");
        }
    }
}
DT_TEST(fx10, w21_fx_selflit_load,
        "_ZN15FxInfoSelfLit_c4LoadEyi") {
    using Fn = void (*)(void*, unsigned long long, int);
    Fn o, r;
    if (!c.pair("_ZN15FxInfoSelfLit_c4LoadEyi", o, r)) return;
    alignas(16) static uint8_t a[0x30], b[0x30];
    for (int i = 0; i < 0x30; ++i) a[i] = b[i] = (uint8_t)(0xA5 + i * 37);
    for (unsigned long long h : {0ULL, 1ULL, 0xDEADBEEFULL})
        for (int ver : {0, 1, 104, 105, -1}) {
            o(a, h, ver);
            r(b, h, ver);
            c.expectMem(a, b, 0x30, "SelfLit Load bare ret untouched");
        }
}
} // namespace wave21_fx10

#undef P
#undef PAIR
#undef DPAIR
// ==================================================================
// saveloadetc/10-cweapon-ai: 5 simbol baru (1 case). CPathFind
// kelas A di .md; case draft pathfind_ai_saveload tidak diambil
// wave20 (draft utuh dibuang, Save/Load sudah ter-cover di file
// lain). Di sini hanya 5 simbol A, klaim Save/Load + body-nya
// dibuang. Helper FakePaths draft apa adanya.
// ==================================================================
namespace wave21_save10 {
namespace {

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using i16 = int16_t;
using i32 = int32_t;

struct Vec { float x, y, z; };       // CVector, HFA by value
struct Vec2 { float x, y; };         // CVector2D
struct NodeAddr { u16 region, index; }; // CNodeAddress, empty=0xFFFF

template <typename T> void put(void* base, size_t off, T v) {
    std::memcpy(static_cast<u8*>(base) + off, &v, sizeof(T));
}
template <typename T> T get(const void* base, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const u8*>(base) + off, sizeof(T));
    return v;
}
void fillPat(u8* p, size_t n, u32 seed = 0x1234567u) {
    u32 x = seed;
    for (size_t i = 0; i < n; ++i) {
        x = x * 1664525u + 1013904223u;
        p[i] = static_cast<u8>(x >> 24);
    }
}
#define PAIR(mangled, o, r) \
    if (!c.pair(mangled, o, r)) return
template <typename T>
bool pairData(dt::Ctx& c, const char* mangled, T*& o, T*& r) {
    return c.pair<T*>(mangled, o, r);
}

// ---- shared fixtures -------------------------------------------------

// aWeaponInfo[80] x 0x70, seeded identically both sides. Extends the
// verified seedWeaponInfo (test_hud_weapons.cpp) with the fields this
// group reads: ranges, accuracy, fire offset, damage, aim index.
bool seedWeaponInfo(dt::Ctx& c) {
    u8 *oInfo, *rInfo;
    if (!pairData(c, "aWeaponInfo", oInfo, rInfo)) return false;
    const size_t kBytes = 80 * 0x70;
    fillPat(oInfo, kBytes, 0x9EA90u);
    fillPat(rInfo, kBytes, 0x9EA90u);
    for (int i = 0; i < 80; ++i)
        for (u8* base : {oInfo, rInfo}) {
            u8* s = base + i * 0x70;
            put<i32>(s, 0x00, i % 6);        // m_eFireType
            put<float>(s, 0x04, 10.f + i);   // m_fTargetRange
            put<float>(s, 0x08, 20.f + i);   // m_fWeaponRange
            put<i32>(s, 0x0C, -1);           // m_modelId (no AddRef)
            put<i32>(s, 0x10, -1);           // m_modelId2
            put<i16>(s, 0x20, (i16)((i * 37) % 500 - 100)); // m_nAmmo
            put<i16>(s, 0x22, (i16)(5 + i % 40));           // m_nDamage
            put<Vec>(s, 0x24, {0.1f * i, 0.5f, 0.2f});      // fireOffset
            put<float>(s, 0x38, 1.f + 0.1f * (i % 9));      // accuracy
            put<i16>(s, 0x6C, (i16)(i % 21));               // aimOffsetIdx
        }
    return true;
}

// Fake entity: matrix 0x48 (right/up/at/pos rows) + body. m_info type
// byte at +0x5A (2 vehicle, 3 ped, 1 building, 4 object), pos simple
// +0x08, m_pMat +0x18, modelIndex int16 +0x32.
struct FakeEnt {
    alignas(16) u8 mat[0x48];
    alignas(16) u8 body[0xC68]; // vehicle-pool stride, covers ped 0x9C8
    void init(u8 type, Vec pos, i16 model = 400) {
        std::memset(mat, 0, sizeof mat);
        std::memset(body, 0, sizeof body);
        put<Vec>(mat, 0x00, {1, 0, 0});
        put<Vec>(mat, 0x10, {0, 1, 0});
        put<Vec>(mat, 0x20, {0, 0, 1});
        put<Vec>(mat, 0x30, pos);
        put<Vec>(body, 0x08, pos);
        put<void*>(body, 0x18, mat);
        put<i16>(body, 0x32, model);
        put<u8>(body, 0x5A, type);
    }
    void* p() { return body; }
};
// Compare bodies with pointer lanes (m_pMat/driver/passengers/target/
// attached) zeroed on copies -- never memcmp raw pointers across sides.
void expectBody(dt::Ctx& c, FakeEnt& a, FakeEnt& b, const char* what) {
    static u8 ca[0xC68], cb[0xC68];
    std::memcpy(ca, a.body, sizeof ca);
    std::memcpy(cb, b.body, sizeof cb);
    for (size_t off : {0x18u, 0x150u, 0x540u, 0x550u, 0x5A0u, 0x5A8u,
                       0x5B0u, 0x5B8u, 0x5C0u, 0x5C8u, 0x5D0u, 0x5D8u,
                       0x5E0u, 0x708u, 0x8E0u}) {
        std::memset(ca + off, 0, 8);
        std::memset(cb + off, 0, 8);
    }
    c.expectMem(ca, cb, sizeof ca, what);
    c.expectMem(a.mat, b.mat, sizeof a.mat, what);
}

// Fake model-info array both sides: entry -> info{m_pColModel+0x30 ->
// col{rear+0x04, halfWidth+0x0C, front+0x10, radius+0x24}}.
struct FakeModelInfos {
    static constexpr int kCount = 1024;
    alignas(16) u8 info[0xA0];
    alignas(16) u8 col[0x38];
    void* ptrs[kCount];
    void init(float rear, float halfW, float front, float radius) {
        std::memset(info, 0, sizeof info);
        std::memset(col, 0, sizeof col);
        put<void*>(info, 0x30, col);
        put<float>(col, 0x04, rear);
        put<float>(col, 0x0C, halfW);
        put<float>(col, 0x10, front);
        put<float>(col, 0x24, radius);
        for (int i = 0; i < kCount; ++i) ptrs[i] = info;
    }
};
bool seedModelInfos(dt::Ctx& c, FakeModelInfos& a, FakeModelInfos& b) {
    void **oPtrs, **rPtrs;
    if (!pairData(c, "_ZN10CModelInfo16ms_modelInfoPtrsE", oPtrs, rPtrs))
        return false;
    // Array itself is per-side storage; point every entry at the
    // side's own fake info (contents identical).
    for (int i = 0; i < FakeModelInfos::kCount; ++i) {
        oPtrs[i] = a.info;
        rPtrs[i] = b.info;
    }
    return true;
}

// TheCamera both sides: activeCam+0x5F=0, mode int16+0x186,
// front+0x2E0, source+0x2EC (absolute offsets, Weapon.cpp TERAMATI).
bool seedCamera(dt::Ctx& c, i16 mode, Vec front, Vec source) {
    u8 *oCam, *rCam;
    if (!pairData(c, "TheCamera", oCam, rCam)) return false;
    for (u8* cam : {oCam, rCam}) {
        put<u8>(cam, 0x5F, 0);
        put<i16>(cam, 0x186, mode);
        put<Vec>(cam, 0x2E0, front);
        put<Vec>(cam, 0x2EC, source);
        put<Vec>(cam, 0x08, source); // entity simple pos
        put<void*>(cam, 0x18, nullptr);
    }
    return true;
}
bool seedTimer(dt::Ctx& c, u32 ms, u32 prevMs, float step) {
    u32 *oMs, *rMs, *oPrev, *rPrev;
    float *oStep, *rStep;
    if (!pairData(c, "_ZN6CTimer25m_snTimeInMillisecondsE", oMs, rMs))
        return false;
    if (!pairData(c, "_ZN6CTimer33m_snPreviousTimeInMillisecondsE",
                  oPrev, rPrev))
        return false;
    if (!pairData(c, "_ZN6CTimer12ms_fTimeStepE", oStep, rStep))
        return false;
    *oMs = *rMs = ms;
    *oPrev = *rPrev = prevMs;
    *oStep = *rStep = step;
    return true;
}

// Synthetic path graph, one region (3) used, rest null. Node 0x28:
// coors int16*8 +0x10, IndexAdjacentNodes +0x18, Address +0x1A,
// Width +0x1E, NumberAdjNodes nibble +0x20. Link 0xE: coors +0x00,
// Node1 +0x04, DirXb/DirYb +0x08/09, Width +0x0A, lanes +0x0B.
// Adjacency arrays carry slack for AddDynamicLink (+12 scan).
struct FakePaths {
    static constexpr int kRegion = 3;
    static constexpr int kNodes = 16;
    static constexpr int kAdj = 64;
    alignas(16) u8 nodes[kNodes * 0x28];
    alignas(16) u8 links[kNodes * 0xE];
    NodeAddr adj[kAdj];
    u8 adjDist[kAdj];
    u8 adjFlags[kAdj];
    u16 adjLinks[kAdj];
    void init() {
        std::memset(nodes, 0, sizeof nodes);
        std::memset(links, 0, sizeof links);
        for (int i = 0; i < kAdj; ++i) {
            adj[i] = {0xFFFF, 0xFFFF};
            adjDist[i] = 0;
            adjFlags[i] = 0;
            adjLinks[i] = 0xFFFF;
        }
        for (int i = 0; i < kNodes; ++i) {
            u8* n = nodes + i * 0x28;
            // grid 10 units apart, z rises with i (ghost-height test)
            put<i16>(n, 0x10, (i16)((i % 4) * 80));
            put<i16>(n, 0x12, (i16)((i / 4) * 80));
            put<i16>(n, 0x14, (i16)(i * 8));
            put<i16>(n, 0x18, (i16)(i * 2)); // IndexAdjacentNodes
            put<NodeAddr>(n, 0x1A, {(u16)kRegion, (u16)i});
            put<u8>(n, 0x1E, 4);             // Width
            put<u8>(n, 0x20, 2);             // NumberAdjNodes=2
            // neighbours: next and prev in ring
            adj[i * 2] = {(u16)kRegion, (u16)((i + 1) % kNodes)};
            adj[i * 2 + 1] = {(u16)kRegion,
                              (u16)((i + kNodes - 1) % kNodes)};
            adjDist[i * 2] = 10;
            adjDist[i * 2 + 1] = 10;
            adjFlags[i * 2] = (u8)(i & 3);   // bit0 crosses, bit1 light
            adjFlags[i * 2 + 1] = (u8)((i + 1) & 3);
            adjLinks[i * 2] = (u16)((kRegion << 10) | i);
            adjLinks[i * 2 + 1] = (u16)((kRegion << 10) | ((i + 1) % kNodes));
            u8* l = links + i * 0xE;
            put<i16>(l, 0x00, (i16)((i % 4) * 80 + 40));
            put<i16>(l, 0x02, (i16)((i / 4) * 80));
            put<NodeAddr>(l, 0x04, {(u16)kRegion, (u16)i});
            put<int8_t>(l, 0x08, 100);       // DirXb
            put<int8_t>(l, 0x09, 0);         // DirYb
            put<u8>(l, 0x0A, 4);             // Width
            put<u8>(l, 0x0B, 0x09);          // lanes to/fro = 1/1
        }
    }
    // Write into a CPathFind instance (0x4CA8) at DWARF offsets.
    void install(u8* pf) {
        std::memset(pf, 0, 0x4CA8);
        put<void*>(pf, 0x1008 + kRegion * 8, nodes);        // pNodes
        put<void*>(pf, 0x1248 + kRegion * 8, links);        // pLinks
        put<void*>(pf, 0x1488 + kRegion * 8, adj);          // pAdjacentNodes
        put<void*>(pf, 0x16C8 + kRegion * 8, adjDist);      // ..Dist
        put<void*>(pf, 0x1908 + kRegion * 8, adjFlags);     // ..Flags
        put<void*>(pf, 0x1B48 + kRegion * 8, adjLinks);     // pAdjacentLinks
        put<i32>(pf, 0x1FC8 + kRegion * 4, kNodes);         // NumNodes
        put<i32>(pf, 0x20E8 + kRegion * 4, kNodes);         // NumCar
        put<i32>(pf, 0x2448 + kRegion * 4, kNodes * 2);     // NumAdjOnList
        for (int k = 0; k < 16; ++k) { // Old/NewAdjNodeIndex = -1
            put<i32>(pf, 0x2568 + (kRegion * 16 + k) * 4, -1);
            put<i32>(pf, 0x3568 + (kRegion * 16 + k) * 4, -1);
        }
    }
};
// Seed ThePaths orig+rev (global-quirk functions + CCarCtrl readers).
// Read-only graph may be shared; mutating cases pass separate graphs.
bool seedThePaths(dt::Ctx& c, FakePaths& a, FakePaths& b) {
    u8 *oPf, *rPf;
    if (!pairData(c, "ThePaths", oPf, rPf)) return false;
    a.install(oPf);
    b.install(rPf);
    return true;
}

} // namespace
DT_TEST(weapon_ai, w21_pathfind_ai,
        "_ZN9CPathFind22These2NodesAreAdjacentE12CNodeAddressS0_",
        "_ZN9CPathFind22TestForPedTrafficLightE12CNodeAddressS0_",
        "_ZN9CPathFind15TestCrossesRoadE12CNodeAddressS0_",
        "_ZN9CPathFind36AddDynamicLinkBetween2Nodes_For1NodeE12CNodeAddressS0_",
        "_ZN9CPathFind20FindLinkBetweenNodesE12CNodeAddressS0_") {
    using AdjFn = bool (*)(void*, NodeAddr, NodeAddr);
    using LinkFn = u16 (*)(void*, NodeAddr, NodeAddr);
    using AddFn = void (*)(void*, NodeAddr, NodeAddr);
    AdjFn oAdj, rAdj, oLight, rLight, oCross, rCross;
    LinkFn oLink, rLink;
    AddFn oAdd, rAdd;

    PAIR("_ZN9CPathFind22These2NodesAreAdjacentE12CNodeAddressS0_",
         oAdj, rAdj);
    PAIR("_ZN9CPathFind22TestForPedTrafficLightE12CNodeAddressS0_",
         oLight, rLight);
    PAIR("_ZN9CPathFind15TestCrossesRoadE12CNodeAddressS0_",
         oCross, rCross);
    PAIR("_ZN9CPathFind36AddDynamicLinkBetween2Nodes_For1NodeE12CNodeAddressS0_",
         oAdd, rAdd);
    PAIR("_ZN9CPathFind20FindLinkBetweenNodesE12CNodeAddressS0_",
         oLink, rLink);

    static FakePaths pathsO, pathsR;
    pathsO.init();
    pathsR.init();
    if (!seedThePaths(c, pathsO, pathsR)) return;
    // Local instances for this-based functions.
    alignas(16) static u8 pfO[0x4CA8], pfR[0x4CA8];
    pathsO.install(pfO);
    pathsR.install(pfR);

    for (int i = 0; i < 16; ++i)
        for (int j = 0; j < 16; ++j) {
            NodeAddr a{3, (u16)i}, b{3, (u16)j};
            // Adjacent/FindLink read ThePaths global (quirk): this
            // dummy proves the point if integrator zeroes pf first.
            c.expectEq<int>(oAdj(pfO, a, b), rAdj(pfR, a, b),
                            "These2NodesAreAdjacent");
            c.expectEq<int>(oLight(pfO, a, b), rLight(pfR, a, b),
                            "TestForPedTrafficLight");
            c.expectEq<int>(oCross(pfO, a, b), rCross(pfR, a, b),
                            "TestCrossesRoad");
            // FindLinkBetweenNodes: unbounded scan -- only call
            // when b is a neighbour of a (ring graph: j=i+1 or i-1).
            if (j == (i + 1) % 16 || j == (i + 15) % 16)
                c.expectEq<int>(oLink(pfO, a, b), rLink(pfR, a, b),
                                "FindLinkBetweenNodes");
        }

    // AddDynamicLink_For1Node mutates: fresh graph per side/iter.
    for (int iter = 0; iter < 50; ++iter) {
        pathsO.init();
        pathsR.init();
        pathsO.install(pfO);
        pathsR.install(pfR);
        NodeAddr a{3, (u16)c.irand(0, 15)};
        NodeAddr b{3, (u16)c.irand(0, 15)};
        oAdd(pfO, a, b);
        rAdd(pfR, a, b);
        c.expectMem(pathsO.nodes, pathsR.nodes, sizeof pathsO.nodes,
                    "AddDynamicLink nodes");
        c.expectMem(pathsO.adj, pathsR.adj, sizeof pathsO.adj,
                    "AddDynamicLink adjacency");
        c.expectMem(pathsO.adjDist, pathsR.adjDist,
                    sizeof pathsO.adjDist, "AddDynamicLink dist");
        c.expectMem(pathsO.adjFlags, pathsR.adjFlags,
                    sizeof pathsO.adjFlags, "AddDynamicLink flags");
        // Old/NewAdjNodeIndex regions of the instance (pointer lanes
        // elsewhere in pf differ, so compare only these + counts).
        c.expectMem(pfO + 0x2568, pfR + 0x2568, 0x2000,
                    "AddDynamicLink old/new index");
    }
}
} // namespace wave21_save10

#undef P
#undef PAIR
#undef DPAIR
// ==================================================================
// worldaudio/02-world-interior: 2 simbol baru (1 case).
// FurnitureGroup_c::AddFurniture + ::Exit kelas L di .md tapi
// body draft furniture_add tidak memanggilnya (TODO); wave19
// trim keduanya. Fixture sama persis draft.
// ==================================================================
namespace wave21_wa02 {
namespace {

struct Vec3 { float x, y, z; };

template <typename T> void put(void* base, size_t off, T v) {
    std::memcpy(static_cast<uint8_t*>(base) + off, &v, sizeof(T));
}
template <typename T> T get(const void* base, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const uint8_t*>(base) + off, sizeof(T));
    return v;
}
void poison(std::vector<uint8_t>& a, std::vector<uint8_t>& b,
            uint8_t seed = 0xA5) {
    for (size_t i = 0; i < a.size(); ++i)
        a[i] = b[i] = static_cast<uint8_t>(seed + i * 37);
}
// Global per sisi: orig = simbol apa adanya, rev = rev_<simbol>
// (revFn menambahkan prefix). Kembalikan false + catat bila hilang.
bool gpair(dt::Ctx& c, const char* sym, size_t n, uint8_t*& o,
           uint8_t*& r) {
    o = c.orig<uint8_t*>(sym);
    r = c.rev<uint8_t*>(sym);
    if (!o || !r) {
        c.check(false, sym);
        return false;
    }
    (void)n;
    return true;
}
void gpoison(uint8_t* o, uint8_t* r, size_t n, uint8_t seed = 0x5A) {
    for (size_t i = 0; i < n; ++i)
        o[i] = r[i] = static_cast<uint8_t>(seed + i * 37);
}

// List_c/ListItem_c (FxList): head/tail/count; prev/next.
struct ListHead { void* head; void* tail; int32_t count; uint8_t pad[4]; };
void linkList(uint8_t* list, std::vector<uint8_t>& items, size_t stride,
              int n) {
    // AddItem prepends in game code; adapter links head->...->tail
    // in items[0..n) order, which is all the walks observe.
    put<void*>(list, 0x00, n ? items.data() : nullptr);
    put<void*>(list, 0x08,
               n ? items.data() + (n - 1) * stride : nullptr);
    put<int32_t>(list, 0x10, n);
    for (int i = 0; i < n; ++i) {
        uint8_t* it = items.data() + i * stride;
        put<void*>(it, 0x00, i ? items.data() + (i - 1) * stride : nullptr);
        put<void*>(it, 0x08,
                   i + 1 < n ? items.data() + (i + 1) * stride : nullptr);
    }
}

} // namespace
DT_TEST(worldaudio, w21_furniture_group,
        "_ZN16FurnitureGroup_c12AddFurnitureEitshhh",
        "_ZN16FurnitureGroup_c4ExitEv") {
    uint8_t *storeO, *storeR, *currO, *currR, *ptrsO, *ptrsR;
    if (!gpair(c, "g_furnitureStore", 256 * 0x20, storeO, storeR) ||
        !gpair(c, "g_currFurnitureId", 2, currO, currR) ||
        !gpair(c, "_ZN10CModelInfo16ms_modelInfoPtrsE", 512 * 8, ptrsO,
               ptrsR))
        return;
    alignas(16) static uint8_t info[0x80], col[0x40];
    std::memset(info, 0, sizeof info);
    std::memset(col, 0, sizeof col);
    put<float>(col, 0x00, -1.0f); put<float>(col, 0x04, -2.0f);
    put<float>(col, 0x0C, 1.25f); put<float>(col, 0x10, 0.49f);
    put<void*>(info, 0x30, col);
    put<void*>(ptrsO, 321 * 8, info);
    put<void*>(ptrsR, 321 * 8, info);

    using AddFn = uint8_t (*)(void*, int32_t, uint16_t, int16_t,
                              uint8_t, uint8_t, uint8_t);
    using ExitFn = void (*)(void*);
    AddFn oAdd, rAdd;
    ExitFn oExit, rExit;
    if (!c.pair("_ZN16FurnitureGroup_c12AddFurnitureEitshhh", oAdd,
                rAdd) ||
        !c.pair("_ZN16FurnitureGroup_c4ExitEv", oExit, rExit))
        return;

    // Grup: 3 subgroup id 5,7,5 (dua cocok: quirk tanpa break).
    std::vector<uint8_t> grpO(0x18, 0), grpR(0x18, 0);
    std::vector<uint8_t> subsO(3 * 0x38, 0), subsR(3 * 0x38, 0);
    const int ids[3] = {5, 7, 5};
    for (int s = 0; s < 2; ++s) {
        std::vector<uint8_t>& subs = s ? subsR : subsO;
        std::vector<uint8_t>& grp = s ? grpR : grpO;
        linkList(grp.data(), subs, 0x38, 3);
        for (int i = 0; i < 3; ++i) {
            put<int32_t>(subs.data() + i * 0x38, 0x10, ids[i]);
            subs[i * 0x38 + 0x30] = 1; // onWindowTile
            subs[i * 0x38 + 0x32] = (uint8_t)(i == 2); // stealable
        }
    }
    gpoison(storeO, storeR, 256 * 0x20);
    put<uint16_t>(currO, 0, 0);
    put<uint16_t>(currR, 0, 0);
    // Tidak cocok: selalu 1, tak berubah.
    c.expectEq((int)oAdd(grpO.data(), 99, 321, 1, 10, 90, 3),
               (int)rAdd(grpR.data(), 99, 321, 1, 10, 90, 3),
               "Group AddFurniture no-match ret");
    c.expectEq((int)get<uint16_t>(currO, 0), 0, "no-match no slot");
    // Cocok dua subgroup.
    c.expectEq((int)oAdd(grpO.data(), 5, 321, 42, 10, 90, 3),
               (int)rAdd(grpR.data(), 5, 321, 42, 10, 90, 3),
               "Group AddFurniture ret");
    c.expectEq((int)get<uint16_t>(currO, 0),
               (int)get<uint16_t>(currR, 0), "curr after group add");
    c.expectEq((int)get<uint16_t>(currO, 0), 2, "two slots used");
    for (int slot = 0; slot < 2; ++slot)
        c.expectMem(storeO + slot * 0x20 + 0x10,
                    storeR + slot * 0x20 + 0x10, 0x10,
                    "group furniture slot fields");
    for (int i = 0; i < 3; ++i)
        c.expectEq(get<int32_t>(subsO.data() + i * 0x38, 0x28),
                   get<int32_t>(subsR.data() + i * 0x38, 0x28),
                   "subgroup furniture count");
    c.expectEq(get<int32_t>(subsO.data(), 0x28), 1, "sub0 count");
    c.expectEq(get<int32_t>(subsO.data() + 0x38, 0x28), 0, "sub1 count");
    c.expectEq(get<int32_t>(subsO.data() + 2 * 0x38, 0x28), 1,
               "sub2 count");
    // Exit: semua list dikosongkan, counter pool tidak mundur.
    oExit(grpO.data());
    rExit(grpR.data());
    for (int s = 0; s < 2; ++s) {
        std::vector<uint8_t>& grp = s ? grpR : grpO;
        std::vector<uint8_t>& subs = s ? subsR : subsO;
        c.check(get<void*>(grp.data(), 0) == nullptr &&
                    get<void*>(grp.data(), 8) == nullptr &&
                    get<int32_t>(grp.data(), 0x10) == 0,
                "Exit clears subgroup list");
        for (int i = 0; i < 3; ++i)
            c.check(get<void*>(subs.data() + i * 0x38, 0x18) ==
                            nullptr &&
                        get<int32_t>(subs.data() + i * 0x38, 0x28) == 0,
                    "Exit clears furniture list");
    }
    c.expectEq((int)get<uint16_t>(currO, 0), 2, "Exit keeps pool id");
    // Exit grup kosong: no-op.
    oExit(grpO.data());
    rExit(grpR.data());
}
} // namespace wave21_wa02

#undef P
#undef PAIR
#undef DPAIR
// ==================================================================
// coremath/g03-ccam: 3 simbol baru (2 case). Langsung di .md,
// belum ter-cover sesudah wave19/20. Helper draft g03.
// ==================================================================
namespace wave21_g03 {
namespace {

struct Vec { float x, y, z; }; // CVector 0xC
static_assert(sizeof(Vec) == 0xC, "Vec layout");

// CCam 0x228 (Camera.h VALIDATE_SIZE); offset field yang dipakai:
// Mode 0x0E, m_fAlphaSpeedOverOneFrame 0x28,
// m_fBetaSpeedOverOneFrame 0x2C, m_fFovSpeedOverOneFrame 0x50,
// Alpha 0x84, FOV 0x8C, Beta 0x94, m_fCamBumpedHorz 0xF0,
// m_fCamBumpedVert 0xF4, m_nCamBumpedTime 0xF8,
// m_cvecSourceSpeedOverOneFrame 0xFC, ...Target 0x108, ...Up 0x114,
// Front 0x168, Source 0x174, Up 0x18C, CamTargetEntity 0x1F8.
constexpr size_t kCamSize = 0x228;
constexpr size_t kOffMode = 0x0E;
constexpr size_t kOffAlphaSpd = 0x28;
constexpr size_t kOffBetaSpd = 0x2C;
constexpr size_t kOffFovSpd = 0x50;
constexpr size_t kOffFOV = 0x8C;
constexpr size_t kOffBumpH = 0xF0;
constexpr size_t kOffBumpV = 0xF4;
constexpr size_t kOffBumpT = 0xF8;
constexpr size_t kOffSrcSpd = 0xFC;
constexpr size_t kOffFront = 0x168;
constexpr size_t kOffSource = 0x174;
constexpr size_t kOffUp = 0x18C;
constexpr size_t kOffTargetEnt = 0x1F8;
// CCamera: m_bJust_Switched 0x30, m_bUseNearClipScript 0x37.
constexpr size_t kOffJustSwitched = 0x30;
constexpr size_t kOffUseNearClip = 0x37;

using Bytes = std::vector<uint8_t>;

Bytes sentinelBytes(size_t n, uint32_t seed = 0x5A5A1234u) {
    Bytes b(n);
    uint32_t s = seed;
    for (size_t i = 0; i < n; ++i) {
        s = s * 1664525u + 1013904223u;
        b[i] = static_cast<uint8_t>(s >> 24);
    }
    return b;
}
template <typename T> void put(Bytes& b, size_t off, T v) {
    std::memcpy(b.data() + off, &v, sizeof(T));
}
template <typename T> T get(const Bytes& b, size_t off) {
    T v;
    std::memcpy(&v, b.data() + off, sizeof(T));
    return v;
}
template <typename T> void putp(void* p, size_t off, T v) {
    std::memcpy(static_cast<char*>(p) + off, &v, sizeof(T));
}
template <typename T> T getp(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + off, sizeof(T));
    return v;
}
template <typename T>
bool dataPair(dt::Ctx& c, const char* mangled, T*& o, T*& r) {
    return c.pair<T*>(mangled, o, r);
}

Vec randVec(dt::Ctx& c, float lo = -10.f, float hi = 10.f) {
    return Vec{c.frand(lo, hi), c.frand(lo, hi), c.frand(lo, hi)};
}

// Fake CPlaceable/CEntity: vtable 0x00 (tak disentuh jalur ini),
// m_transform.m_translate 0x08, m_heading 0x14, m_pMat 0x18.
// Buffer besar karena field ped/vehicle dibaca sampai +0x8DC.
Bytes fakeEntity(const Vec& pos, bool withMatrix, Bytes& matrixOut) {
    Bytes e = sentinelBytes(0x1000, 0xE1717u);
    put<Vec>(e, 0x08, pos);
    put<float>(e, 0x14, 0.f);
    if (withMatrix) {
        matrixOut = sentinelBytes(0x50, 0xAA77u); // CMatrix 0x50
        // tx/ty/tz di f[12..14] = 0x30/0x34/0x38; basis identitas.
        for (int i = 0; i < 16; ++i)
            put<float>(matrixOut, i * 4, 0.f);
        put<float>(matrixOut, 0x00, 1.f);
        put<float>(matrixOut, 0x14, 1.f);
        put<float>(matrixOut, 0x28, 1.f);
        put<Vec>(matrixOut, 0x30, pos);
        put<void*>(e, 0x18, matrixOut.data());
    } else {
        put<void*>(e, 0x18, nullptr);
    }
    return e;
}

} // namespace
DT_TEST(coremath, w21_ccam_init, "_ZN4CCam4InitEv") {
    void (*oInit)(void*), (*rInit)(void*);
    if (!c.pair("_ZN4CCam4InitEv", oInit, rInit)) return;
    uint8_t **padSlotO, **padSlotR, *timerO, *timerR, *camO, *camR,
        *idleO, *idleR;
    if (!dataPair(c, "currentPad", padSlotO, padSlotR) ||
        !dataPair(c, "_ZN6CTimer22m_snTimeInMillisecondsE", timerO,
                  timerR) ||
        !dataPair(c, "TheCamera", camO, camR) ||
        !dataPair(c, "gIdleCam", idleO, idleR))
        return;
    alignas(16) static uint8_t padO[0x200], padR[0x200];
    uint8_t* savedPadO = *padSlotO;
    uint8_t* savedPadR = *padSlotR;
    for (uint32_t ms : {0u, 123456u, 0xFFFFFFFFu}) {
        Bytes a = sentinelBytes(kCamSize), b = sentinelBytes(kCamSize);
        std::memset(padO, 0x5A, sizeof padO);
        std::memset(padR, 0x5A, sizeof padR);
        *padSlotO = padO;
        *padSlotR = padR;
        putp<uint32_t>(timerO, 0, ms);
        putp<uint32_t>(timerR, 0, ms);
        Bytes camSeed = sentinelBytes(0xDB0, 0xCA11u);
        std::memcpy(camO, camSeed.data(), 0xDB0);
        std::memcpy(camR, camSeed.data(), 0xDB0);
        Bytes idleSeed = sentinelBytes(0xA8, 0x1D1Eu);
        std::memcpy(idleO, idleSeed.data(), 0xA8);
        std::memcpy(idleR, idleSeed.data(), 0xA8);
        oInit(a.data());
        rInit(b.data());
        c.expectMem(a.data(), b.data(), kCamSize, "CCam::Init buffer");
        c.expectMem(idleO, idleR, 0xA8, "CCam::Init gIdleCam");
        c.expectMem(camO, camR, 0xDB0, "CCam::Init TheCamera");
        c.expectEq(getp<uint32_t>(padO, 0x134),
                   getp<uint32_t>(padR, 0x134), "Init pad time");
        c.expectEq(getp<uint32_t>(padO, 0x134), ms, "Init pad = timer");
    }
    *padSlotO = savedPadO;
    *padSlotR = savedPadR;
}

DT_TEST(coremath, w21_ccam_twoplayer,
        "_ZN4CCam32Process_Cam_TwoPlayer_CalcSourceEfP7CVectorS1_S1_",
        "_ZN4CCam43Process_Cam_TwoPlayer_Separate_Cars_TopDownEv") {
    using CalcFn = void (*)(void*, float, Vec*, Vec*, Vec*);
    using TopFn = void (*)(void*);
    CalcFn oCalc, rCalc;
    TopFn oTop, rTop;
    if (!c.pair("_ZN4CCam32Process_Cam_TwoPlayer_CalcSourceEfP7CVectorS1_S1_",
                oCalc, rCalc) ||
        !c.pair("_ZN4CCam43Process_Cam_TwoPlayer_Separate_Cars_TopDownEv",
                oTop, rTop))
        return;
    uint8_t *playersO, *playersR, *stepO, *stepR;
    if (!dataPair(c, "_ZN6CWorld7PlayersE", playersO, playersR) ||
        !dataPair(c, "_ZN6CTimer12ms_fTimeStepE", stepO, stepR))
        return;
    // Ped palsu bersama (read-only di jalur ini), vehicle +0x708.
    alignas(16) static uint8_t ped[2][0x800], veh[2][0x100];
    auto seedPlayers = [&](const Vec& p0, const Vec& p1, bool car0,
                           bool car1) {
        const Vec ps[2] = {p0, p1};
        const bool cars[2] = {car0, car1};
        for (int i = 0; i < 2; ++i) {
            std::memset(ped[i], 0, 0x800);
            std::memset(veh[i], 0, 0x100);
            putp<Vec>(ped[i], 0x08, ps[i]);
            putp<Vec>(veh[i], 0x08,
                      Vec{ps[i].x + 3.f, ps[i].y - 2.f, ps[i].z + 1.f});
            putp<void*>(ped[i], 0x708, cars[i] ? (void*)veh[i] : nullptr);
            putp<void*>(playersO, i * 0x1D8, ped[i]);
            putp<void*>(playersR, i * 0x1D8, ped[i]);
        }
    };
    const Vec posCases[][2] = {
        {{0, 0, 0}, {10, 0, 0}},
        {{-5, 3, 1}, {7, -4, 2}},
        {{100, 100, 10}, {100, 100, 10}}, // degenerate Normalise
        {{0, 0, 0}, {0.5f, 0.25f, 0}},
    };
    for (auto& pc : posCases)
        for (float alpha : {-1.2f, 0.f, 0.4f, 1.4f})
            for (float beta : {-3.f, 0.f, 0.7f, 3.1f}) {
                seedPlayers(pc[0], pc[1], false, false);
                Bytes a = sentinelBytes(kCamSize),
                      b = sentinelBytes(kCamSize);
                put<float>(a, 0x84, alpha);
                put<float>(b, 0x84, alpha);
                Vec srcO{9, 9, 9}, srcR{9, 9, 9}, frO{9, 9, 9},
                    frR{9, 9, 9}, tgO{9, 9, 9}, tgR{9, 9, 9};
                oCalc(a.data(), beta, &srcO, &frO, &tgO);
                rCalc(b.data(), beta, &srcR, &frR, &tgR);
                c.expectMem(&srcO, &srcR, 12, "CalcSource source");
                c.expectMem(&frO, &frR, 12, "CalcSource front");
                c.expectMem(&tgO, &tgR, 12, "CalcSource target");
            }
    for (int cars = 0; cars < 4; ++cars)
        for (float mult : {0.1f, 0.45f, 0.75f, 1.0f, 2.0f})
            for (float step : {0.f, 0.5f, 1.f, 4.f}) {
                seedPlayers(Vec{0, 0, 0}, Vec{20, 6, 2}, cars & 1,
                            cars & 2);
                putp<float>(stepO, 0, step);
                putp<float>(stepR, 0, step);
                Bytes a = sentinelBytes(kCamSize),
                      b = sentinelBytes(kCamSize);
                put<float>(a, 0xB0, mult);
                put<float>(b, 0xB0, mult);
                oTop(a.data());
                rTop(b.data());
                c.expectMem(a.data(), b.data(), kCamSize,
                            "TopDown buffer");
            }
}
} // namespace wave21_g03

#undef P
#undef PAIR
#undef DPAIR
// ==================================================================
// coremath/g06-ccamera: 3 simbol baru (2 case). Restore /
// RestoreWithJumpCut / UpdateTargetEntity langsung di .md resep
// §4, belum ter-cover. Ped/vehicle palsu BERSAMA kedua sisi
// (binding FindPlayerVehicle orig/rev tidak diasumsikan);
// Players kedua sisi menunjuk buffer yang sama, target
// dibandingkan sebagai relasi. Node reference adapter untuk
// RegisterReference/CleanUpOldReference.
// ==================================================================
namespace wave21_g06 {
namespace {

using Bytes = std::vector<uint8_t>;
struct Vec3 { float x, y, z; };
struct Rect4 { float left, top, right, bottom; };
struct Vec2 { float x, y; };

Bytes pat(size_t n, uint32_t seed = 0x1234567u) {
    Bytes b(n);
    uint32_t s = seed;
    for (size_t i = 0; i < n; ++i) {
        s = s * 1664525u + 1013904223u;
        b[i] = static_cast<uint8_t>(s >> 24);
    }
    return b;
}
template <typename T> T get(const Bytes& b, size_t off) {
    T v;
    std::memcpy(&v, b.data() + off, sizeof(T));
    return v;
}
template <typename T> void put(Bytes& b, size_t off, T v) {
    std::memcpy(b.data() + off, &v, sizeof(T));
}
template <typename T> T& at(void* p, size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + off);
}

// Data symbol per sisi; nullptr di sisi rev = simbol bersama
// original (tidak terdefinisi di libdtrev) -> pakai pointer orig
// untuk kedua sisi dan reseed di antara panggilan. Tidak mencatat
// failure (beda dengan c.pair) karena ketiadaan rev_ di sini adalah
// fakta linkage yang harus ditangani, bukan kegagalan A/B.
template <typename T>
bool dataBoth(dt::Ctx& c, const char* mangled, T*& o, T*& r,
              bool& shared) {
    o = c.orig<T*>(mangled);
    r = c.rev<T*>(mangled);
    shared = (r == nullptr);
    if (shared) r = o;
    if (!o) {
        c.check(false, mangled);
        return false;
    }
    return true;
}

// Bandingkan buffer dengan mask rentang byte (vtable/pointer/pad).
void cmpMask(dt::Ctx& c, Bytes a, Bytes b, const char* what,
             std::initializer_list<std::pair<size_t, size_t>> masks = {}) {
    for (auto m : masks) {
        if (m.first + m.second <= a.size()) {
            std::memset(a.data() + m.first, 0, m.second);
            std::memset(b.data() + m.first, 0, m.second);
        }
    }
    c.expectMem(a.data(), b.data(), a.size(), what);
}

const float kNaN = std::numeric_limits<float>::quiet_NaN();
const float kInf = std::numeric_limits<float>::infinity();

// ------------------------------------------------------------ CTimer
struct TimerSeed {
    float *stepO, *stepR;         // ms_fTimeStep
    float *stepNcO, *stepNcR;     // ms_fTimeStepNonClipped
    uint32_t *msO, *msR;          // m_snTimeInMilliseconds
    uint32_t *frameO, *frameR;    // m_FrameCounter
};
bool resolveTimer(dt::Ctx& c, TimerSeed& t) {
    bool sh;
    return dataBoth(c, "_ZN6CTimer12ms_fTimeStepE", t.stepO, t.stepR, sh) &&
           dataBoth(c, "_ZN6CTimer22ms_fTimeStepNonClippedE",
                    t.stepNcO, t.stepNcR, sh) &&
           dataBoth(c, "_ZN6CTimer22m_snTimeInMillisecondsE",
                    t.msO, t.msR, sh) &&
           dataBoth(c, "_ZN6CTimer14m_FrameCounterE",
                    t.frameO, t.frameR, sh);
}
void seedTimer(const TimerSeed& t, float step, float stepNc,
               uint32_t ms, uint32_t frame) {
    *t.stepO = *t.stepR = step;
    *t.stepNcO = *t.stepNcR = stepNc;
    *t.msO = *t.msR = ms;
    *t.frameO = *t.frameR = frame;
}

// ------------------------------------------------------- fake entity
// CEntity: m_pMat +0x18, m_nFlags +0x28 (bUsesCollision bit0),
// m_nModelIndex +0x32, pReferences +0x38, m_iplIndex +0x4A,
// m_info +0x5A (nType bit0..2, nStatus bit3..7).
// Trik building: type==1 && !(u16@0x2A & 0x440) && ipl==0 membuat
// RegisterReference no-op kedua sisi (Entity.cpp TERAMATI), jadi
// TakeControl dkk. tidak menyentuh pool reference sama sekali.
Bytes fakeEntity(uint8_t type, int16_t model = 0) {
    Bytes e = pat(0x800, 77);
    put<void*>(e, 0x18, nullptr);        // m_pMat
    put<uint32_t>(e, 0x28, 0);          // m_nFlags
    put<int16_t>(e, 0x32, model);
    put<void*>(e, 0x38, nullptr);        // pReferences
    put<uint8_t>(e, 0x4A, 0);           // m_iplIndex
    put<uint8_t>(e, 0x5A, type & 7);    // m_info
    return e;
}

} // namespace
namespace {
// Fixture bersama g06.
struct CamFix {
    uint8_t *playersO, *playersR, *focusO, *focusR;
    uint8_t **emptyO, **emptyR;
    alignas(16) uint8_t ped[2][0x800];
    alignas(16) uint8_t veh[2][0x800];
    alignas(16) uint8_t oldEnt[0x100];
    alignas(16) uint8_t intel[0x100];
    alignas(16) uint8_t task[0x40];
    struct Node { void* next; void* ref; };
    Node nodes[64];
    Node oldNode[2];
    void* taskVtable[8];
    int taskType = 0;
    bool init(dt::Ctx& c) {
        bool sh;
        if (!dataBoth(c, "_ZN6CWorld7PlayersE", playersO, playersR, sh) ||
            !dataBoth(c, "_ZN6CWorld13PlayerInFocusE", focusO, focusR,
                      sh) ||
            !dataBoth(c, "_ZN11CReferences10pEmptyListE", emptyO, emptyR,
                      sh))
            return false;
        for (auto*& s : taskVtable) s = nullptr;
        taskVtable[3] = (void*)+[](void*) -> void* { return nullptr; };
        return true;
    }
    void seedRefs() {
        for (int i = 0; i < 64; ++i) {
            nodes[i].next = i + 1 < 64 ? (void*)&nodes[i + 1] : nullptr;
            nodes[i].ref = nullptr;
        }
        *emptyO = (uint8_t*)&nodes[0];
        *emptyR = (uint8_t*)&nodes[0];
    }
    // pedState, vehicle per ped (index kendaraan -1 = tak ada,
    // 0/1 = veh[i]), flag inCar +0x585, pemain2 ada/tidak.
    void seed(int pedState, int vehIdx0, int vehIdx1, bool inCar0,
              bool inCar1, bool player2) {
        for (int i = 0; i < 2; ++i) {
            std::memset(ped[i], 0, 0x800);
            std::memset(veh[i], 0, 0x800);
            ped[i][0x5A] = 3; // type ped
            veh[i][0x5A] = 2; // type vehicle
            // velocity kendaraan +0x68 (bike check)
            float vel = 1.0f;
            std::memcpy(veh[i] + 0x68, &vel, 4);
        }
        int32_t st = pedState;
        std::memcpy(ped[0] + 0x54C, &st, 4);
        std::memcpy(ped[1] + 0x54C, &st, 4);
        void* v0 = vehIdx0 >= 0 ? (void*)veh[vehIdx0] : nullptr;
        void* v1 = vehIdx1 >= 0 ? (void*)veh[vehIdx1] : nullptr;
        std::memcpy(ped[0] + 0x708, &v0, 8);
        std::memcpy(ped[1] + 0x708, &v1, 8);
        ped[0][0x585] = inCar0 ? 1 : 0;
        ped[1][0x585] = inCar1 ? 1 : 0;
        // intel + task manager (manager = intel+8, m_tasks[0] +0x10)
        std::memset(intel, 0, sizeof intel);
        std::memset(task, 0, sizeof task);
        void* intelPtr = intel;
        std::memcpy(ped[0] + 0x538, &intelPtr, 8);
        void* taskPtr = task;
        std::memcpy(intel + 0x10, &taskPtr, 8);
        taskVtable[5] = (void*)+[](void* t) -> int32_t {
            return *(int32_t*)((uint8_t*)t + 0x30);
        };
        void* vt = taskVtable;
        std::memcpy(task, &vt, 8);
        std::memcpy(task + 0x30, &taskType, 4);
        // Players kedua sisi -> buffer bersama; fokus 0.
        for (uint8_t* pl : {playersO, playersR}) {
            void* p0 = ped[0];
            void* p1 = player2 ? (void*)ped[1] : nullptr;
            std::memcpy(pl, &p0, 8);
            std::memcpy(pl + 0x1D8, &p1, 8);
        }
        int32_t foc = 0;
        std::memcpy(focusO, &foc, 4);
        std::memcpy(focusR, &foc, 4);
        std::memset(oldEnt, 0, sizeof oldEnt);
        oldEnt[0x5A] = 4;
    }
    // Kamera sentinel + target lama ber-reference + attached lama.
    Bytes camSeed(int side, bool withOld, bool coop, bool shooting) {
        Bytes cam = pat(0xDB0, 0xCAFEu);
        cam[0x49] = coop ? 1 : 0;
        cam[0x4A] = shooting ? 1 : 0;
        int16_t modes[4] = {41, 42, 43, 44};
        std::memcpy(cam.data() + 0x4C, modes, 8);
        void* tgt = withOld ? (void*)oldEnt : nullptr;
        std::memcpy(cam.data() + 0x938, &tgt, 8);
        std::memcpy(cam.data() + 0x940, &tgt, 8); // pAttachedEntity
        if (withOld) {
            oldNode[side].next = nullptr;
            oldNode[side].ref = cam.data() + 0x938;
            void* nd = &oldNode[side];
            std::memcpy(oldEnt + 0x38, &nd, 8);
        } else {
            void* nd = nullptr;
            std::memcpy(oldEnt + 0x38, &nd, 8);
        }
        return cam;
    }
};
void cmpCam(dt::Ctx& c, Bytes& a, Bytes& b, const char* what) {
    cmpMask(c, a, b, what, {{0x938, 8}, {0x940, 8}});
    c.check(get<void*>(a, 0x938) == get<void*>(b, 0x938),
            "pTargetEntity relation");
    c.check(get<void*>(a, 0x940) == get<void*>(b, 0x940),
            "pAttachedEntity relation");
}
} // namespace

DT_TEST(coremath, w21_ccamera_restore,
        "_ZN7CCamera7RestoreEv", "_ZN7CCamera18RestoreWithJumpCutEv") {
    using Fn = void (*)(void*);
    Fn oRes, rRes, oJump, rJump;
    if (!c.pair("_ZN7CCamera7RestoreEv", oRes, rRes) ||
        !c.pair("_ZN7CCamera18RestoreWithJumpCutEv", oJump, rJump))
        return;
    static CamFix fix;
    if (!fix.init(c)) return;
    struct Trial { int state, v0, v1; bool in0, in1, coop, shoot; };
    const Trial trials[] = {
        {0, -1, -1, false, false, false, false},
        {0, 0, -1, true, false, false, false},
        {53, 0, -1, true, false, false, false},
        {57, -1, -1, false, false, false, false},
        {59, 0, -1, true, false, false, false},
        {61, 0, -1, true, false, false, false},
        {0, 0, 1, true, true, true, false},  // separate cars
        {0, 0, 0, true, true, true, true},   // same car shooting
        {0, 0, 0, true, true, true, false},  // same car no shooting
        {0, 0, -1, true, false, true, false},// not both in car
        {0, -1, -1, false, false, true, false},
    };
    for (const Trial& t : trials) {
        for (int jump = 0; jump < 2; ++jump) {
            fix.seed(t.state, t.v0, t.v1, t.in0, t.in1, true);
            Bytes a = fix.camSeed(0, true, t.coop, t.shoot);
            fix.seedRefs();
            (jump ? oJump : oRes)(a.data());
            fix.seed(t.state, t.v0, t.v1, t.in0, t.in1, true);
            Bytes b = fix.camSeed(1, true, t.coop, t.shoot);
            fix.seedRefs();
            (jump ? rJump : rRes)(b.data());
            cmpCam(c, a, b, jump ? "RestoreWithJumpCut" : "Restore");
        }
    }
}

DT_TEST(coremath, w21_ccamera_update_target,
        "_ZN7CCamera18UpdateTargetEntityEv") {
    using Fn = void (*)(void*);
    Fn oFn, rFn;
    if (!c.pair("_ZN7CCamera18UpdateTargetEntityEv", oFn, rFn)) return;
    static CamFix fix;
    if (!fix.init(c)) return;
    struct Trial {
        int who, obbe, state, v0;
        bool looking, train, player2;
        uint8_t trans;
        int taskType;
        bool targetVeh; // pTargetEntity awal = veh[0]
    };
    const Trial trials[] = {
        // gate tertutup, target ada, bukan train -> return awal
        {0, 30, 0, 0, false, false, false, 0, 0, true},
        // looking + trans 0, tanpa vehicle -> target ped
        {0, 30, 0, -1, true, false, false, 0, 0, false},
        // vehicle, non-coop, task 1022 -> target ped
        {0, 30, 0, 0, true, false, false, 0, 1022, false},
        // vehicle, non-coop, task lain -> target vehicle
        {0, 30, 0, 0, true, false, false, 0, 7, false},
        // vehicle, coop -> target vehicle (task dilewati)
        {0, 30, 0, 0, true, false, true, 0, 1022, false},
        // obbe 7 + state 63 + tanpa vehicle -> target ped return
        {2, 7, 63, -1, false, false, false, 1, 0, true},
        // obbe 8 + state 63 + vehicle -> retarget vehicle
        {2, 8, 63, 0, false, false, false, 0, 7, false},
        // train flag membuka gate walau tak looking
        {0, 30, 0, -1, false, true, false, 1, 0, true},
        // target vehicle bergerak -> m_bPlayerWasOnBike
        {0, 30, 0, -1, false, false, false, 0, 0, true},
    };
    for (const Trial& t : trials) {
        Bytes outs[2];
        for (int side = 0; side < 2; ++side) {
            fix.taskType = t.taskType;
            fix.seed(t.state, t.v0, -1, t.v0 >= 0, false, t.player2);
            Bytes cam = fix.camSeed(side, false, false, false);
            cam[0x31] = t.looking ? 1 : 0;   // m_bLookingAtPlayer
            cam[0x3A] = t.train ? 1 : 0;     // m_bTargetJustBeenOnTrain
            cam[0x5E] = t.trans;              // m_uiTransitionState
            int32_t who = t.who, obbe = t.obbe;
            std::memcpy(cam.data() + 0xB4, &who, 4);
            std::memcpy(cam.data() + 0xC60, &obbe, 4);
            void* tgt = t.targetVeh ? (void*)fix.veh[0] : nullptr;
            std::memcpy(cam.data() + 0x938, &tgt, 8);
            void* nd = nullptr;
            std::memcpy(fix.veh[0] + 0x38, &nd, 8);
            fix.seedRefs();
            (side ? rFn : oFn)(cam.data());
            outs[side] = cam;
        }
        cmpCam(c, outs[0], outs[1], "UpdateTargetEntity");
    }
}
} // namespace wave21_g06

#undef P
#undef PAIR
#undef DPAIR
// ==================================================================
// worldaudio/03-world-postfx-sprite: 32 simbol baru (4 case).
// Ekspansi TODO draft: CSprite2d Draw* overloads + CPostEffects
// filter/init yang klasifikasi langsung di .md, belum ter-cover
// sesudah wave18 (case draft) + wave19/20. Helper recorder draft
// apa adanya. SpeedFX/Radiosity/UnderWaterRipple/HeatHazeFX/Fog/
// Render ditunda (fixture lebih berat), bukan parsial.
// ==================================================================
namespace wave21_wa03 {

namespace {

// ---- ABI mirrors (layouts TERAMATI, see proposal .md) ----------
struct Vertex { // RwOpenGLVertex 0x1C
    float x, y, z, rhw;
    uint8_t r, g, b, a;
    float s, t;
};
static_assert(sizeof(Vertex) == 0x1C, "vertex");
struct Rect { float left, top, right, bottom; };   // CRect
struct RGBA { uint8_t r, g, b, a; ~RGBA() {} };    // CRGBA, x8 ret
struct Vec3 { float x, y, z; };                    // CVector/RwV3d

template <typename T> void put(void* p, size_t off, T v) {
    std::memcpy(static_cast<uint8_t*>(p) + off, &v, sizeof(T));
}
template <typename T> T get(const void* p, size_t off) {
    T v; std::memcpy(&v, static_cast<const uint8_t*>(p) + off, sizeof(T));
    return v;
}
void fillPat(void* p, size_t n, unsigned seed) {
    auto* b = static_cast<uint8_t*>(p);
    for (size_t i = 0; i < n; ++i)
        b[i] = static_cast<uint8_t>(seed + i * 37 + (i >> 3));
}

// ---- recording log ----------------------------------------------
struct LogEnt {
    int32_t id;          // 1000+state=Set, 2000+state=Get,
                         // 3000=Im2DPrim, 3001=Im2DIndexed,
                         // 3002=Im2DTriangle, 4000=camBegin,
                         // 4001=camEnd, 5000+slot=stdFunc
    intptr_t a, b, c, d;
    std::vector<uint8_t> verts;    // snapshot, count in b
    std::vector<uint16_t> indices;
};
std::vector<LogEnt> g_log;
int32_t g_getValue = 0;  // value RenderStateGet stub writes

int32_t stubStateSet(int32_t state, void* value) {
    g_log.push_back({1000 + state, (intptr_t)value, 0, 0, 0, {}, {}});
    return 1;
}
int32_t stubStateGet(int32_t state, void* value) {
    g_log.push_back({2000 + state, 0, 0, 0, 0, {}, {}});
    if (value) *static_cast<int32_t*>(value) = g_getValue + state;
    return 1;
}
void snapVerts(LogEnt& e, const void* verts, int32_t count) {
    if (verts && count > 0 && count <= 8192) {
        const auto* p = static_cast<const uint8_t*>(verts);
        e.verts.assign(p, p + (size_t)count * sizeof(Vertex));
    }
}
int32_t stubIm2DPrim(int32_t type, void* verts, int32_t count) {
    LogEnt e{3000, type, count, 0, 0, {}, {}};
    snapVerts(e, verts, count);
    g_log.push_back(std::move(e));
    return 1;
}
int32_t stubIm2DIndexed(int32_t type, void* verts, int32_t count,
                        uint16_t* indices, int32_t numIndices) {
    LogEnt e{3001, type, count, numIndices, 0, {}, {}};
    snapVerts(e, verts, count);
    if (indices && numIndices > 0 && numIndices <= 16384)
        e.indices.assign(indices, indices + numIndices);
    g_log.push_back(std::move(e));
    return 1;
}
int32_t stubIm2DTri(void* verts, int32_t n, int32_t a, int32_t b,
                    int32_t c) {
    LogEnt e{3002, n, a, b, c, {}, {}};
    snapVerts(e, verts, n);
    g_log.push_back(std::move(e));
    return 1;
}
void* stubCamBegin(void* cam) {
    g_log.push_back({4000, (intptr_t)cam, 0, 0, 0, {}, {}});
    return cam;
}
void* stubCamEnd(void* cam) {
    g_log.push_back({4001, (intptr_t)cam, 0, 0, 0, {}, {}});
    return cam;
}
// stdFunc generic + rasterCreate (slot 4) + rasterLock (slot 15,
// eng+0xF8: writes pixel pointer to *a). Pixel buffers are
// per-side so glyph copies can be compared after the call.
alignas(16) uint8_t g_pixelsO[0x40000];
alignas(16) uint8_t g_pixelsR[0x40000];
int g_side = 0;  // set by runSide before each replay
template <int N>
int32_t stubStd(void* a, void* b, void* c, void* d) {
    g_log.push_back({5000 + N, (intptr_t)a, (intptr_t)b,
                     (intptr_t)c, (intptr_t)d, {}, {}});
    if (N == 4 && b) {  // rasterCreate: fill like test_rw2
        auto* r = static_cast<uint8_t*>(b);
        int32_t flags = (int32_t)(intptr_t)c;
        int32_t w = get<int32_t>(r, 0x18), h = get<int32_t>(r, 0x1C);
        int32_t depth = get<int32_t>(r, 0x20);
        put<int32_t>(r, 0x24, w * ((depth + 7) / 8));  // stride
        r[0x2C] = (uint8_t)(flags & 0xFF);
        put<uint16_t>(r, 0x2E, (uint16_t)((flags >> 8) & 0xFFFF));
        put<int32_t>(r, 0x30, w);
        put<int32_t>(r, 0x34, h);
    }
    if (N == 15 && a)  // rasterLock
        *static_cast<void**>(a) = g_side ? g_pixelsR : g_pixelsO;
    return 1;
}
using StdFn = int32_t (*)(void*, void*, void*, void*);
StdFn stdFor(int i) {
    static StdFn t[] = {
        stubStd<0>, stubStd<1>, stubStd<2>, stubStd<3>, stubStd<4>,
        stubStd<5>, stubStd<6>, stubStd<7>, stubStd<8>, stubStd<9>,
        stubStd<10>, stubStd<11>, stubStd<12>, stubStd<13>,
        stubStd<14>, stubStd<15>, stubStd<16>, stubStd<17>,
        stubStd<18>, stubStd<19>, stubStd<20>, stubStd<21>,
        stubStd<22>, stubStd<23>, stubStd<24>, stubStd<25>,
        stubStd<26>, stubStd<27>, stubStd<28>};
    return t[i % 29];
}

// Compare logs; pointer args (a for state-set raster/texture)
// are normalised by the caller seeding identical fake pointers,
// so raw compare is intended. Vertex snapshots use float tol.
void expectLog(dt::Ctx& c, const std::vector<LogEnt>& o,
               const std::vector<LogEnt>& r, const char* what) {
    c.expectEq((int64_t)o.size(), (int64_t)r.size(), what);
    size_t n = o.size() < r.size() ? o.size() : r.size();
    for (size_t i = 0; i < n; ++i) {
        c.expectEq(o[i].id, r[i].id, what);
        c.expectEq((int64_t)o[i].a, (int64_t)r[i].a, what);
        c.expectEq((int64_t)o[i].b, (int64_t)r[i].b, what);
        c.expectEq((int64_t)o[i].c, (int64_t)r[i].c, what);
        if (o[i].verts.size() == r[i].verts.size() &&
            !o[i].verts.empty())
            c.expectMem(o[i].verts.data(), r[i].verts.data(),
                        o[i].verts.size(), what);
        else
            c.expectEq((int64_t)o[i].verts.size(),
                       (int64_t)r[i].verts.size(), what);
        c.check(o[i].indices == r[i].indices, what);
    }
}

// ---- per-side fake engine + Scene/RsGlobal ----------------------
// RwCamera layout: frame +0x08, beginUpdate +0x30, endUpdate
// +0x38, frameBuffer +0x80, viewWindow +0x90, nearPlane +0xA8,
// farPlane +0xAC (RwCamera.h). Scene.camera at Scene+0x08.
// RsGlobal maximumWidth +0x08, maximumHeight +0x0C.
alignas(16) uint8_t g_camFrame[0x80];
alignas(16) uint8_t g_camera[0x200];
alignas(16) uint8_t g_camRaster[0x48];   // RwRaster: w+0x18 h+0x1C
                                         // depth+0x20 stride+0x24
struct Side {
    dt::Ctx* c;
    bool rev;
    uint8_t* eng;
    template <typename T> T fn(const char* m) const {
        T f = rev ? c->rev<T>(m) : c->orig<T>(m);
        if (!f) c->check(false, m);
        return f;
    }
    uint8_t* sym(const char* m) const {
        return rev ? c->rev<uint8_t*>(m) : c->orig<uint8_t*>(m);
    }
};
bool setupEngine(dt::Ctx& c, Side& o, Side& r) {
    alignas(16) static uint8_t oBlock[0x1000], rBlock[0x1000];
    void** oEng = static_cast<void**>(c.origFn("RwEngineInstance"));
    void** rEng = static_cast<void**>(c.revFn("RwEngineInstance"));
    if (!oEng || !rEng) { c.check(false, "RwEngineInstance"); return false; }
    o = {&c, false, oBlock};
    r = {&c, true, rBlock};
    // Shared fake camera/raster (same pointers both sides).
    std::memset(g_camera, 0, sizeof g_camera);
    std::memset(g_camFrame, 0, sizeof g_camFrame);
    put<float>(g_camFrame, 0x20, 1.0f);  // identity modelling
    put<float>(g_camFrame, 0x34, 1.0f);
    put<float>(g_camFrame, 0x48, 1.0f);
    put<void*>(g_camera, 0x08, g_camFrame);
    put<void*>(g_camera, 0x30, (void*)&stubCamBegin);
    put<void*>(g_camera, 0x38, (void*)&stubCamEnd);
    put<void*>(g_camera, 0x80, g_camRaster);
    put<float>(g_camera, 0x90, 1.0f);
    put<float>(g_camera, 0x94, 1.0f);
    put<float>(g_camera, 0xA8, 0.3f);    // nearPlane
    put<float>(g_camera, 0xAC, 1000.0f); // farPlane
    std::memset(g_camRaster, 0, sizeof g_camRaster);
    put<int32_t>(g_camRaster, 0x18, 1920);
    put<int32_t>(g_camRaster, 0x1C, 1080);
    put<int32_t>(g_camRaster, 0x20, 32);
    put<int32_t>(g_camRaster, 0x24, 1920 * 4);
    for (Side* sp : {&o, &r}) {
        Side& s = *sp;
        std::memset(s.eng, 0, 0x1000);
        put<void*>(s.eng, 0x00, g_camera);       // curCamera
        put<float>(s.eng, 0x18, 1.0f);           // gamma
        put<float>(s.eng, 0x28, 0.0f);           // zBufferNear
        put<float>(s.eng, 0x2C, 1.0f);           // zBufferFar
        put<void*>(s.eng, 0x30, (void*)&stubStateSet);
        put<void*>(s.eng, 0x38, (void*)&stubStateGet);
        put<void*>(s.eng, 0x40, (void*)&stubIm2DTri);   // line slot
        put<void*>(s.eng, 0x48, (void*)&stubIm2DTri);   // triangle
        put<void*>(s.eng, 0x50, (void*)&stubIm2DPrim);
        put<void*>(s.eng, 0x58, (void*)&stubIm2DIndexed);
        for (int i = 0; i < 29; ++i)
            put<void*>(s.eng, 0x80 + 8 * i, (void*)stdFor(i));
        put<void*>(s.eng, 0x168, s.eng + 0x168);  // dirtyFrameList
        put<void*>(s.eng, 0x170, s.eng + 0x168);
        put<void*>(s.eng, 0x1D0 + 0x10, (void*)&std::strcpy);
        put<void*>(s.eng, 0x1D0 + 0x50, (void*)&std::strlen);
        put<void*>(s.eng, 0x248, (void*)&std::malloc);
        put<void*>(s.eng, 0x250, (void*)&std::free);
        put<void*>(s.eng, 0x258, (void*)&std::realloc);
        put<void*>(s.eng, 0x260, (void*)&std::calloc);
        put<void*>(s.eng, 0x268,
                   (void*)s.sym("_Z20_rwFreeListAllocRealP10RwFreeList"));
        put<void*>(s.eng, 0x270,
                   (void*)s.sym("_Z19_rwFreeListFreeRealP10RwFreeListPv"));
        put<int32_t>(s.eng, 0x284, 0x100000);
        *(s.rev ? rEng : oEng) = s.eng;
        using MemOpen = int32_t (*)(const void*);
        using Open = void* (*)(void*, int32_t, int32_t);
        s.fn<MemOpen>("_Z13_rwMemoryOpenPK17RwMemoryFunctions")(nullptr);
        s.fn<Open>("_Z12_rwErrorOpenPvii")(s.eng, 0x400, 8);
        s.fn<Open>("_Z13_rwVectorOpenPvii")(s.eng, 0x410, 0x30);
        s.fn<Open>("_Z13_rwMatrixOpenPvii")(s.eng, 0x440, 0x28);
        s.fn<int32_t (*)()>("_Z13_rwStringOpenv")();
        s.fn<int32_t (*)()>("_Z21_rwPluginRegistryOpenv")();
        // Scene.camera + RsGlobal, identical both sides.
        if (uint8_t* scene = s.sym("Scene"))
            put<void*>(scene, 0x08, g_camera);
        if (uint8_t* rs = s.sym("RsGlobal")) {
            put<int32_t>(rs, 0x08, 1920);
            put<int32_t>(rs, 0x0C, 1080);
        }
    }
    return true;
}

// Identical-bytes statics pair (seed + compare).
struct G { uint8_t* o = nullptr; uint8_t* r = nullptr; size_t n = 0; };
bool gpair(dt::Ctx& c, const Side& o, const Side& r,
           const char* mangled, size_t n, G& g) {
    g.o = o.sym(mangled);
    g.r = r.sym(mangled);
    g.n = n;
    if (!g.o || !g.r) c.check(false, mangled);
    return g.o && g.r;
}
std::string statName(const char* cls, const char* member) {
    char buf[256];
    std::snprintf(buf, sizeof buf, "_ZN%zu%s%zu%sE",
                  std::strlen(cls), cls, std::strlen(member), member);
    return buf;
}
bool gpairStat(dt::Ctx& c, const Side& o, const Side& r,
               const char* cls, const char* member, size_t n,
               G& g, std::string& hold) {
    hold = statName(cls, member);
    return gpair(c, o, r, hold.c_str(), n, g);
}
void gseed(G& g, unsigned seed) {
    if (!g.o || !g.r) return;
    fillPat(g.o, g.n, seed);
    std::memcpy(g.r, g.o, g.n);
}
void gzero(G& g) {
    if (g.o) std::memset(g.o, 0, g.n);
    if (g.r) std::memset(g.r, 0, g.n);
}
template <typename T> void gput(G& g, size_t off, T v) {
    if (g.o) put<T>(g.o, off, v);
    if (g.r) put<T>(g.r, off, v);
}
void gcmp(dt::Ctx& c, G& g, const char* what) {
    if (g.o && g.r) c.expectMem(g.o, g.r, g.n, what);
}

// Replay helper: run body(side) on orig then rev with fresh log
// and same srand; compare logs. Body returns observable bytes.
template <typename F>
void replay(dt::Ctx& c, const Side& o, const Side& r, F&& body,
            const char* what) {
    g_side = 0; g_log.clear(); std::srand(0xC0FFEE);
    auto outO = body(o);
    auto logO = g_log;
    g_side = 1; g_log.clear(); std::srand(0xC0FFEE);
    auto outR = body(r);
    expectLog(c, logO, g_log, what);
    c.check(outO == outR, what);
}

} // namespace

// ---- 1. empty / constant bodies ---------------------------------
// CMBlur 5x bare ret, CSprite Initialise/Draw3DSprite,
// CPlayerSkin Begin/End, CCustomRoadsignMgr DebugDraw (empty)
namespace {
struct SpriteSeed {
    G verts, nearZ, recip, nextV, nextI, temp, indices;
    std::string h[5];
    bool init(dt::Ctx& c, const Side& o, const Side& r) {
        return gpairStat(c, o, r, "CSprite2d", "maVertices", 8 * 0x1C,
                         verts, h[0]) &&
               gpairStat(c, o, r, "CSprite2d", "NearScreenZ", 4, nearZ,
                         h[1]) &&
               gpairStat(c, o, r, "CSprite2d", "RecipNearClip", 4,
                         recip, h[2]) &&
               gpairStat(c, o, r, "CSprite2d", "nextBufferVertex", 4,
                         nextV, h[3]) &&
               gpairStat(c, o, r, "CSprite2d", "nextBufferIndex", 4,
                         nextI, h[4]) &&
               gpair(c, o, r, "TempVertexBuffer", 0x20000, temp) &&
               gpair(c, o, r, "TempBufferRenderIndexList", 0x2000,
                     indices);
    }
    void seed(int32_t nv = 0, int32_t ni = 0) {
        gseed(verts, 3);
        gput<float>(nearZ, 0, 0.0f);
        gput<float>(recip, 0, 1.0f / 0.3f);
        gput<int32_t>(nextV, 0, nv);
        gput<int32_t>(nextI, 0, ni);
        gseed(temp, 5);
        gseed(indices, 6);
    }
    void cmp(dt::Ctx& c, const char* what) {
        gcmp(c, verts, what);
        gcmp(c, nearZ, what);
        gcmp(c, recip, what);
        gcmp(c, nextV, what);
        gcmp(c, nextI, what);
        c.expectMem(temp.o + 0x12000, temp.r + 0x12000, 0x1000, what);
        c.expectMem(indices.o, indices.r, 0x200, what);
    }
};
// Texture palsu bersama raster; objek per sisi.
alignas(16) uint8_t g_tex[0x68];
alignas(16) uint8_t g_raster[0x48];
alignas(8) uint8_t g_objO[8], g_objR[8];
void seedTexture() {
    std::memset(g_tex, 0, sizeof g_tex);
    std::memset(g_raster, 0, sizeof g_raster);
    put<int32_t>(g_raster, 0x18, 256);
    put<int32_t>(g_raster, 0x1C, 128);
    put<int32_t>(g_raster, 0x20, 32);
    put<void*>(g_tex, 0x00, g_raster);
    fillPat(g_tex + 0x08, 0x60, 9);
    put<void*>(g_objO, 0, g_tex);
    put<void*>(g_objR, 0, g_tex);
}
void* objFor(const Side& s) { return s.rev ? g_objR : g_objO; }
} // namespace

DT_TEST(world_postfx, w21_sprite_draw_a,
        "_ZN9CSprite2d15SetAddressingUVE20RwTextureAddressModeS0_",
        "_ZN9CSprite2d12InitPerFrameEv",
        "_ZN9CSprite2d18RenderVertexBufferEv",
        "_ZN9CSprite2d4DrawEffffRK5CRGBA",
        "_ZN9CSprite2d14SetRenderStateEv",
        "_ZN9CSprite2d12DrawTriangleEPfS0_RK5CRGBA",
        "_ZN9CSprite2d22DrawWithBilinearOffsetERK5CRectRK5CRGBA",
        "_ZN9CSprite2d4DrawERK5CRectRK5CRGBAffffffff",
        "_ZN9CSprite2d4DrawERK5CRectRK5CRGBAS5_S5_S5_",
        "_ZN9CSprite2d11DrawRotatedER5CRectfRK5CRGBA") {
    Side o, r;
    if (!setupEngine(c, o, r)) return;
    SpriteSeed ss;
    if (!ss.init(c, o, r)) return;
    seedTexture();
    Rect rect{10, 20, 110, 220};
    RGBA col{255, 128, 0, 200}, c2{0, 255, 0, 255}, c3{0, 0, 255, 128},
        c4{9, 8, 7, 6};
    // SetAddressingUV: texture bersama, snapshot per sisi.
    for (int32_t mu : {0, 1, 2, 3})
        for (int32_t mv : {0, 3}) {
            uint8_t snapO[0x68], snapR[0x68];
            seedTexture();
            std::memcpy(snapO, g_tex, 0x68);
            using AddrFn = void* (*)(void*, int32_t, int32_t);
            void* retO = o.fn<AddrFn>(
                "_ZN9CSprite2d15SetAddressingUVE20RwTextureAddressModeS0_")(
                g_objO, mu, mv);
            std::memcpy(snapO, g_tex, 0x68);
            seedTexture();
            void* retR = r.fn<AddrFn>(
                "_ZN9CSprite2d15SetAddressingUVE20RwTextureAddressModeS0_")(
                g_objR, mu, mv);
            std::memcpy(snapR, g_tex, 0x68);
            c.check(retO == g_tex && retR == g_tex, "SetAddressingUV ret");
            c.expectMem(snapO, snapR, 0x68, "SetAddressingUV texture");
        }
    seedTexture();
    ss.seed(8, 12); // RenderVertexBuffer terisi + InitPerFrame reset
    auto run = [&](const Side& s) {
        void* obj = objFor(s);
        s.fn<void (*)()>("_ZN9CSprite2d18RenderVertexBufferEv")();
        s.fn<void (*)()>("_ZN9CSprite2d12InitPerFrameEv")();
        using Draw4 = void (*)(void*, float, float, float, float,
                               const RGBA*);
        s.fn<Draw4>("_ZN9CSprite2d4DrawEffffRK5CRGBA")(obj, 5, 6, 50,
                                                       60, &col);
        s.fn<void (*)(void*)>("_ZN9CSprite2d14SetRenderStateEv")(obj);
        float screen[6] = {0, 0, 100, 0, 50, 80};
        float uv[6] = {0, 0, 1, 0, 0.5f, 1};
        using TriFn = void (*)(void*, float*, float*, const RGBA*);
        s.fn<TriFn>("_ZN9CSprite2d12DrawTriangleEPfS0_RK5CRGBA")(
            obj, screen, uv, &col);
        using RectFn = void (*)(void*, const Rect*, const RGBA*);
        s.fn<RectFn>("_ZN9CSprite2d22DrawWithBilinearOffsetERK5CRectRK5CRGBA")(
            obj, &rect, &col);
        using DrawUV = void (*)(void*, const Rect*, const RGBA*, float,
                                float, float, float, float, float,
                                float, float);
        s.fn<DrawUV>("_ZN9CSprite2d4DrawERK5CRectRK5CRGBAffffffff")(
            obj, &rect, &col, 0, 0, 1, 0, 0, 1, 1, 1);
        using Draw4C = void (*)(void*, const Rect*, const RGBA*,
                                const RGBA*, const RGBA*, const RGBA*);
        s.fn<Draw4C>("_ZN9CSprite2d4DrawERK5CRectRK5CRGBAS5_S5_S5_")(
            obj, &rect, &col, &c2, &c3, &c4);
        Rect rr = rect;
        using RotFn = void (*)(void*, Rect*, float, const RGBA*);
        s.fn<RotFn>("_ZN9CSprite2d11DrawRotatedER5CRectfRK5CRGBA")(
            obj, &rr, 0.7f, &col);
        return std::vector<uint8_t>{};
    };
    replay(c, o, r, run, "sprite draw a");
    ss.cmp(c, "sprite draw a statics");
    // RenderVertexBuffer kosong.
    ss.seed(0, 0);
    replay(c, o, r,
           [&](const Side& s) {
               s.fn<void (*)()>(
                   "_ZN9CSprite2d18RenderVertexBufferEv")();
               return std::vector<uint8_t>{};
           },
           "render vertex buffer empty");
    ss.cmp(c, "render empty statics");
}

DT_TEST(world_postfx, w21_sprite_draw_b,
        "_ZN9CSprite2d11DrawRotatedERK9CVector2DfffffffffRK5CRGBA",
        "_ZN9CSprite2d4DrawEffffffffRK5CRGBA",
        "_ZN9CSprite2d13Draw2DPolygonEffffffffRK5CRGBA",
        "_ZN9CSprite2d12DrawBarChartEffthfahh5CRGBAS0_",
        "_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA",
        "_ZN9CSprite2d10DrawTxRectERK5CRectRK5CRGBA",
        "_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_",
        "_ZN9CSprite2d11DrawRectXLUERK5CRectRK5CRGBAS5_S5_S5_",
        "_ZN9CSprite2d11DrawAnyRectEffffffffRK5CRGBAS2_S2_S2_",
        "_ZN9CSprite2d20DrawCircleAtNearClipERK9CVector2DfRK5CRGBAi") {
    Side o, r;
    if (!setupEngine(c, o, r)) return;
    SpriteSeed ss;
    if (!ss.init(c, o, r)) return;
    seedTexture();
    ss.seed();
    Rect rect{10, 20, 110, 220};
    RGBA col{255, 128, 0, 200}, c2{0, 255, 0, 255}, c3{0, 0, 255, 128},
        c4{9, 8, 7, 6};
    float centre[2] = {320, 240};
    auto run = [&](const Side& s) {
        void* obj = objFor(s);
        using Rot2 = void (*)(void*, const float*, float, float, float,
                              float, float, float, float, float, float,
                              const RGBA*);
        s.fn<Rot2>(
            "_ZN9CSprite2d11DrawRotatedERK9CVector2DfffffffffRK5CRGBA")(
            obj, centre, 0, 0, 100, 0, 0, 50, 100, 50, 1.1f, &col);
        using Draw8 = void (*)(void*, float, float, float, float, float,
                               float, float, float, const RGBA*);
        s.fn<Draw8>("_ZN9CSprite2d4DrawEffffffffRK5CRGBA")(
            obj, 0, 0, 100, 0, 0, 50, 100, 50, &col);
        using PolyFn = void (*)(float, float, float, float, float,
                                float, float, float, const RGBA*);
        s.fn<PolyFn>("_ZN9CSprite2d13Draw2DPolygonEffffffffRK5CRGBA")(
            0, 0, 100, 0, 0, 50, 100, 50, &col);
        using BarFn = void (*)(float, float, uint16_t, uint8_t, float,
                               int8_t, uint8_t, uint8_t, uint32_t,
                               uint32_t);
        // drawPercentage=0: tidak masuk CFont::PrintString.
        for (float pct : {-5.f, 0.f, 37.5f, 100.f, 250.f})
            for (int8_t add : {(int8_t)-2, (int8_t)0, (int8_t)3})
                s.fn<BarFn>(
                    "_ZN9CSprite2d12DrawBarChartEffthfahh5CRGBAS0_")(
                    10, 20, 120, 12, pct, add, 0, 1, 0xFF112233u,
                    0x80445566u);
        using RectS = void (*)(const Rect*, const RGBA*);
        s.fn<RectS>("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBA")(&rect,
                                                                &col);
        s.fn<RectS>("_ZN9CSprite2d10DrawTxRectERK5CRectRK5CRGBA")(&rect,
                                                                  &col);
        using Rect4C = void (*)(const Rect*, const RGBA*, const RGBA*,
                                const RGBA*, const RGBA*);
        s.fn<Rect4C>("_ZN9CSprite2d8DrawRectERK5CRectRK5CRGBAS5_S5_S5_")(
            &rect, &col, &c2, &c3, &c4);
        s.fn<Rect4C>(
            "_ZN9CSprite2d11DrawRectXLUERK5CRectRK5CRGBAS5_S5_S5_")(
            &rect, &col, &c2, &c3, &c4);
        using AnyFn = void (*)(float, float, float, float, float, float,
                               float, float, const RGBA*, const RGBA*,
                               const RGBA*, const RGBA*);
        s.fn<AnyFn>(
            "_ZN9CSprite2d11DrawAnyRectEffffffffRK5CRGBAS2_S2_S2_")(
            0, 0, 100, 0, 0, 50, 100, 50, &col, &c2, &c3, &c4);
        using CircFn = void (*)(const float*, float, const RGBA*,
                                int32_t);
        for (int32_t type : {1, 3, 4, 7, 12, 36, 360})
            s.fn<CircFn>(
                "_ZN9CSprite2d20DrawCircleAtNearClipERK9CVector2DfRK5CRGBAi")(
                centre, 40.f, &col, type);
        return std::vector<uint8_t>{};
    };
    replay(c, o, r, run, "sprite draw b");
    ss.cmp(c, "sprite draw b statics");
}

namespace {
struct PostSeed {
    G imf, front, rain, step, cctvCol, nvCount, irRadius, inCut,
        visionBal, dnParam, rainEnable;
    G hhType, hhLast, hhIntensity, hhShift, hhSpeedMin, hhSpeedMax,
        hhScanX, hhScanY, hhRenderX, hhRenderY;
    std::string h[24];
    alignas(16) uint8_t frontRaster[0x48];
    bool init(dt::Ctx& c, const Side& o, const Side& r) {
        int i = 0;
        auto P = [&](const char* member, size_t n, G& g) {
            return gpairStat(c, o, r, "CPostEffects", member, n, g,
                             h[i++]);
        };
        bool ok = P("ms_imf", 0x160, imf) &&
                  P("pRasterFrontBuffer", 8, front) &&
                  P("m_CCTVcol", 4, cctvCol) &&
                  P("m_fNightVisionSwitchOnFXCount", 4, nvCount) &&
                  P("m_fInfraredVisionFilterRadius", 4, irRadius) &&
                  P("m_bInCutscene", 1, inCut) &&
                  P("m_VisionFXDayNightBalance", 4, visionBal) &&
                  P("m_bRainEnable", 1, rainEnable) &&
                  P("m_HeatHazeFXType", 4, hhType) &&
                  P("m_HeatHazeFXTypeLast", 4, hhLast) &&
                  P("m_HeatHazeFXIntensity", 4, hhIntensity) &&
                  P("m_HeatHazeFXRandomShift", 4, hhShift) &&
                  P("m_HeatHazeFXSpeedMin", 4, hhSpeedMin) &&
                  P("m_HeatHazeFXSpeedMax", 4, hhSpeedMax) &&
                  P("m_HeatHazeFXScanSizeX", 4, hhScanX) &&
                  P("m_HeatHazeFXScanSizeY", 4, hhScanY) &&
                  P("m_HeatHazeFXRenderSizeX", 4, hhRenderX) &&
                  P("m_HeatHazeFXRenderSizeY", 4, hhRenderY) &&
                  gpair(c, o, r, "_ZN8CWeather4RainE", 4, rain) &&
                  gpair(c, o, r, "_ZN6CTimer12ms_fTimeStepE", 4, step) &&
                  gpair(c, o, r,
                        "_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE",
                        4, dnParam);
        if (!ok) return false;
        std::memset(frontRaster, 0, sizeof frontRaster);
        put<int32_t>(frontRaster, 0x18, 1920);
        put<int32_t>(frontRaster, 0x1C, 1080);
        put<int32_t>(frontRaster, 0x20, 32);
        put<int32_t>(frontRaster, 0x24, 1920 * 4);
        return true;
    }
    void seed() {
        gseed(imf, 21);
        // imf field yang dibaca filter: draw buffer + UV + ukuran.
        gput<void*>(imf, 0x08, frontRaster);
        gput<int32_t>(imf, 0x10, 1920);
        gput<int32_t>(imf, 0x14, 1080);
        gput<float>(imf, 0x18, 0.0f);
        gput<float>(imf, 0x1C, 0.0f);
        gput<float>(imf, 0x20, 1.0f);
        gput<float>(imf, 0x24, 1.0f);
        gput<void*>(front, 0, frontRaster);
        gput<uint32_t>(cctvCol, 0, 0xFF336699u);
        gput<float>(nvCount, 0, 3.5f);
        gput<float>(irRadius, 0, 0.003f);
        gput<uint8_t>(inCut, 0, 0);
        gput<float>(visionBal, 0, 0.75f);
        gput<float>(dnParam, 0, 0.25f);
        gput<float>(rain, 0, 0.5f);
        gput<float>(step, 0, 1.0f);
    }
    void cmp(dt::Ctx& c, const char* what) {
        gcmp(c, imf, what);
        gcmp(c, nvCount, what);
        gcmp(c, dnParam, what);
        gcmp(c, rainEnable, what);
    }
};
} // namespace

DT_TEST(world_postfx, w21_postfx_states,
        "_ZN12CPostEffects14HeatHazeFXInitEv",
        "_ZN12CPostEffects6UpdateEv",
        "_ZN12CPostEffects36DoScreenModeDependentInitializationsEv",
        "_ZN12CPostEffects30ImmediateModeRenderStatesStoreEv",
        "_ZN12CPostEffects28ImmediateModeRenderStatesSetEv",
        "_ZN12CPostEffects32ImmediateModeRenderStatesReStoreEv",
        "_ZN12CPostEffects31FilterFX_RestoreDayNightBalanceEv") {
    Side o, r;
    if (!setupEngine(c, o, r)) return;
    PostSeed ps;
    if (!ps.init(c, o, r)) return;
    // HeatHazeFXInit sweep type (hpX/hpY/hpS TU statik tidak
    // dibandingkan langsung; srand sama di replay).
    for (int32_t type = 0; type <= 4; ++type) {
        ps.seed();
        gput<int32_t>(ps.hhType, 0, type);
        gput<int32_t>(ps.hhLast, 0, -1);
        replay(c, o, r,
               [&](const Side& s) {
                   s.fn<void (*)()>(
                       "_ZN12CPostEffects14HeatHazeFXInitEv")();
                   return std::vector<uint8_t>{};
               },
               "HeatHazeFXInit");
        gcmp(c, ps.hhLast, "hh type last");
        gcmp(c, ps.hhIntensity, "hh intensity");
        gcmp(c, ps.hhShift, "hh shift");
        gcmp(c, ps.hhSpeedMin, "hh speed min");
        gcmp(c, ps.hhSpeedMax, "hh speed max");
        gcmp(c, ps.hhScanX, "hh scan x");
        gcmp(c, ps.hhScanY, "hh scan y");
        gcmp(c, ps.hhRenderX, "hh render x");
        gcmp(c, ps.hhRenderY, "hh render y");
    }
    // type == last: early return.
    ps.seed();
    gput<int32_t>(ps.hhType, 0, 2);
    gput<int32_t>(ps.hhLast, 0, 2);
    replay(c, o, r,
           [&](const Side& s) {
               s.fn<void (*)()>("_ZN12CPostEffects14HeatHazeFXInitEv")();
               return std::vector<uint8_t>{};
           },
           "HeatHazeFXInit early");
    // Update + DoScreenMode + IM states + RestoreDayNight.
    for (float rain : {0.f, 0.5f, -1.f}) {
        ps.seed();
        gput<float>(ps.rain, 0, rain);
        gput<int32_t>(ps.hhType, 0, 1);
        gput<int32_t>(ps.hhLast, 0, -1);
        g_getValue = 100;
        replay(c, o, r,
               [&](const Side& s) {
                   s.fn<void (*)()>("_ZN12CPostEffects6UpdateEv")();
                   s.fn<void (*)()>(
                       "_ZN12CPostEffects36DoScreenModeDependentInitializationsEv")();
                   s.fn<void (*)()>(
                       "_ZN12CPostEffects30ImmediateModeRenderStatesStoreEv")();
                   s.fn<void (*)()>(
                       "_ZN12CPostEffects28ImmediateModeRenderStatesSetEv")();
                   s.fn<void (*)()>(
                       "_ZN12CPostEffects32ImmediateModeRenderStatesReStoreEv")();
                   // Setup (sudah ter-cover): store DN lalu restore.
                   s.fn<void (*)()>(
                       "_ZN12CPostEffects35FilterFX_StoreAndSetDayNightBalanceEv")();
                   s.fn<void (*)()>(
                       "_ZN12CPostEffects31FilterFX_RestoreDayNightBalanceEv")();
                   return std::vector<uint8_t>{};
               },
               "postfx states");
        ps.cmp(c, "postfx states statics");
    }
    // RestoreDayNight dalam cutscene: no-op.
    ps.seed();
    gput<uint8_t>(ps.inCut, 0, 1);
    replay(c, o, r,
           [&](const Side& s) {
               s.fn<void (*)()>(
                   "_ZN12CPostEffects31FilterFX_RestoreDayNightBalanceEv")();
               return std::vector<uint8_t>{};
           },
           "restore DN cutscene");
    ps.cmp(c, "restore DN cutscene statics");
}

DT_TEST(world_postfx, w21_postfx_filters,
        "_ZN12CPostEffects14DarknessFilterEi",
        "_ZN12CPostEffects11NightVisionE6RwRGBA",
        "_ZN12CPostEffects14InfraredVisionE6RwRGBAS0_",
        "_ZN12CPostEffects4CCTVEv",
        "_ZN12CPostEffects19SetFilterMainColourEP8RwRaster6RwRGBA") {
    Side o, r;
    if (!setupEngine(c, o, r)) return;
    PostSeed ps;
    if (!ps.init(c, o, r)) return;
    for (float nv : {0.f, 0.5f, 3.5f}) {
        ps.seed();
        gput<float>(ps.nvCount, 0, nv);
        g_getValue = 7;
        replay(c, o, r,
               [&](const Side& s) {
                   using DarkFn = void (*)(int32_t);
                   s.fn<DarkFn>("_ZN12CPostEffects14DarknessFilterEi")(
                       170);
                   s.fn<DarkFn>("_ZN12CPostEffects14DarknessFilterEi")(
                       0);
                   using ColFn = void (*)(uint32_t);
                   s.fn<ColFn>("_ZN12CPostEffects11NightVisionE6RwRGBA")(
                       0xFF112233u);
                   using Col2Fn = void (*)(uint32_t, uint32_t);
                   s.fn<Col2Fn>(
                       "_ZN12CPostEffects14InfraredVisionE6RwRGBAS0_")(
                       0xFF112233u, 0x80445566u);
                   s.fn<void (*)()>("_ZN12CPostEffects4CCTVEv")();
                   using SetColFn = void (*)(void*, uint32_t);
                   s.fn<SetColFn>(
                       "_ZN12CPostEffects19SetFilterMainColourEP8RwRaster6RwRGBA")(
                       ps.frontRaster, 0xFFAABBCCu);
                   return std::vector<uint8_t>{};
               },
               "postfx filters");
        ps.cmp(c, "postfx filters statics");
    }
}
} // namespace wave21_wa03

#undef P
#undef PAIR
#undef DPAIR
// ==================================================================
// coremath/g05-cworld: 5 simbol baru (1 case). CIdleCam target
// kelas A di .md; draft g05_idle_target hanya skeleton
// check(true) sehingga wave19 trim kelimanya. Body nyata di
// sini: sektor kosong (LOS clear), node reference adapter,
// Players/timer seed kedua sisi.
// ==================================================================
namespace wave21_g05 {
namespace {

// ------------------------------------------------------------- helpers
template <typename T> void put(uint8_t* b, size_t off, T v) {
    std::memcpy(b + off, &v, sizeof(T));
}
template <typename T> T get(const uint8_t* b, size_t off) {
    T v;
    std::memcpy(&v, b + off, sizeof(T));
    return v;
}
struct Vec3 { float x, y, z; };
struct G { uint8_t* o = nullptr; uint8_t* r = nullptr; size_t n = 0; };

bool gpair(dt::Ctx& c, const char* mangled, size_t n, G& g) {
    g.n = n;
    return c.pair<uint8_t*>(mangled, g.o, g.r);
}
void gseed(G& g, uint8_t pat = 0) {
    std::memset(g.o, pat, g.n);
    std::memset(g.r, pat, g.n);
}
template <typename T> void gput(G& g, size_t off, T v) {
    put<T>(g.o, off, v);
    put<T>(g.r, off, v);
}
void gcmp(dt::Ctx& c, G& g, const char* what) {
    c.expectMem(g.o, g.r, g.n, what);
}
// exact compare (integer state): expectMem float tolerance must not hide it
void gcmpExact(dt::Ctx& c, G& g, const char* what) {
    c.check(std::memcmp(g.o, g.r, g.n) == 0, what);
}

// recording vtable: slot hits prove dispatch, not callee bodies
int slotHits[64];
template <int N> void recStub(void*) { ++slotHits[N]; }
void* recVtable[64];
void initRecVtable() {
    static bool done = false;
    if (done) return;
    done = true;
    // filled by integrator macro expansion per slot; draft: common slots
    for (auto& s : recVtable) s = reinterpret_cast<void*>(&recStub<63>);
    recVtable[1] = reinterpret_cast<void*>(&recStub<1>);   // deleting dtor
    recVtable[2] = reinterpret_cast<void*>(&recStub<2>);   // Add
    recVtable[3] = reinterpret_cast<void*>(&recStub<3>);   // Add(CRect)
    recVtable[4] = reinterpret_cast<void*>(&recStub<4>);   // Remove
    recVtable[5] = reinterpret_cast<void*>(&recStub<5>);   // SetIsStatic
    recVtable[15] = reinterpret_cast<void*>(&recStub<15>); // Teleport
    recVtable[41] = reinterpret_cast<void*>(&recStub<41>); // vehicle refs
    recVtable[44] = reinterpret_cast<void*>(&recStub<44>); // tyre spheres
    recVtable[57] = reinterpret_cast<void*>(&recStub<57>);
}

// fake entity pair (F1). Buffer >= vehicle stride; matrix pair identity.
struct FakeEnt {
    alignas(16) uint8_t buf[2][0xC68];
    alignas(16) uint8_t mat[2][0x50];
    alignas(16) uint8_t modelInfo[2][0x60];
    alignas(16) uint8_t colModel[2][0x38];
    alignas(16) uint8_t colData[2][0x58];
    alignas(16) uint8_t colBox[2][0x1C]; // CColBox: min,max,surface...
    void reset(int side, uint8_t type, Vec3 pos) {
        initRecVtable();
        std::memset(buf[side], 0, sizeof buf[side]);
        std::memset(mat[side], 0, sizeof mat[side]);
        std::memset(modelInfo[side], 0, sizeof modelInfo[side]);
        std::memset(colModel[side], 0, sizeof colModel[side]);
        std::memset(colData[side], 0, sizeof colData[side]);
        std::memset(colBox[side], 0, sizeof colBox[side]);
        put<void*>(buf[side], 0x00, recVtable);
        put<float>(buf[side], 0x08, pos.x);
        put<float>(buf[side], 0x0C, pos.y);
        put<float>(buf[side], 0x10, pos.z);
        put<void*>(buf[side], 0x18, mat[side]); // m_pMat (null = AllocateMatrix)
        put<uint32_t>(buf[side], 0x28, 1u);     // bUsesCollision
        put<int16_t>(buf[side], 0x32, 411);     // model index (door slot)
        put<uint8_t>(buf[side], 0x5A, type);    // m_info type, status 0
        // matrix identity + translation = pos
        put<float>(mat[side], 0x00, 1.f);
        put<float>(mat[side], 0x14, 1.f);
        put<float>(mat[side], 0x28, 1.f);
        put<float>(mat[side], 0x30, pos.x);
        put<float>(mat[side], 0x34, pos.y);
        put<float>(mat[side], 0x38, pos.z);
        // col model: bound box/sphere +-1, one box in colData
        put<float>(colModel[side], 0x00, -1.f);
        put<float>(colModel[side], 0x04, -1.f);
        put<float>(colModel[side], 0x08, -1.f);
        put<float>(colModel[side], 0x0C, 1.f);
        put<float>(colModel[side], 0x10, 1.f);
        put<float>(colModel[side], 0x14, 1.f);
        put<float>(colModel[side], 0x24, 2.f); // bound radius
        put<void*>(colModel[side], 0x30, colData[side]);
        put<int16_t>(colData[side], 0x02, 1);  // nBoxes
        put<void*>(colData[side], 0x10, colBox[side]);
        put<float>(colBox[side], 0x00, -1.f);
        put<float>(colBox[side], 0x04, -1.f);
        put<float>(colBox[side], 0x08, -1.f);
        put<float>(colBox[side], 0x0C, 1.f);
        put<float>(colBox[side], 0x10, 1.f);
        put<float>(colBox[side], 0x14, 1.f);
        put<void*>(modelInfo[side], 0x30, colModel[side]);
    }
};

// seed Players[0].pPed etc. both sides (FindPlayerPed derefs unchecked)
bool seedPlayer(dt::Ctx& c, void* pedO, void* pedR) {
    G players, focus;
    if (!gpair(c, "_ZN6CWorld7PlayersE", 0x1D8 * 2, players)) return false;
    if (!gpair(c, "_ZN6CWorld13PlayerInFocusE", 1, focus)) return false;
    gseed(players);
    put<void*>(players.o, 0x00, pedO);
    put<void*>(players.r, 0x00, pedR);
    gseed(focus);
    return true;
}

bool seedTimer(dt::Ctx& c, uint32_t ms, float step) {
    G t, s;
    if (!gpair(c, "_ZN6CTimer22m_snTimeInMillisecondsE", 4, t)) return false;
    if (!gpair(c, "_ZN6CTimer12ms_fTimeStepE", 4, s)) return false;
    gput<uint32_t>(t, 0, ms);
    gput<float>(s, 0, step);
    return true;
}

} // namespace

// ================================================================ CPools
namespace {
struct IdleFix {
    alignas(16) uint8_t idle[2][0xA8];
    alignas(16) uint8_t cam[2][0x228];
    FakeEnt target, player, old;
    struct Node { void* next; void* ref; };
    Node nodes[2][64];
    Node oldNode[2];
    G sectors, repeat, lod, ignore, empty;
    bool init(dt::Ctx& c) {
        if (!gpair(c, "_ZN6CWorld11ms_aSectorsE", 0x38400, sectors) ||
            !gpair(c, "_ZN6CWorld17ms_aRepeatSectorsE", 0x1800, repeat) ||
            !gpair(c, "_ZN6CWorld15ms_aLodPtrListsE", 0x1C20, lod) ||
            !gpair(c, "_ZN6CWorld13pIgnoreEntityE", 8, ignore) ||
            !gpair(c, "_ZN11CReferences10pEmptyListE", 8, empty))
            return false;
        gseed(sectors);
        gseed(repeat);
        gseed(lod);
        return true;
    }
    // targetPos/pedField/state per trial; oldTarget: pTarget awal.
    void seed(Vec3 targetPos, int32_t pedField, bool oldTarget,
              uint32_t now) {
        target.reset(0, 3, targetPos);
        target.reset(1, 3, targetPos);
        player.reset(0, 3, Vec3{1, 2, 3});
        player.reset(1, 3, Vec3{1, 2, 3});
        old.reset(0, 4, Vec3{9, 9, 9});
        old.reset(1, 4, Vec3{9, 9, 9});
        for (int s = 0; s < 2; ++s) {
            put<int32_t>(target.buf[s], 0x720, pedField);
            for (int i = 0; i < 0xA8; ++i)
                idle[s][i] = (uint8_t)(0xA5 + i * 37);
            for (int i = 0; i < 0x228; ++i)
                cam[s][i] = (uint8_t)(0x5A + i * 29);
            // pCam Source/Front/FOV
            put<Vec3>(cam[s], 0x174, Vec3{0, 0, 0});
            put<Vec3>(cam[s], 0x168, Vec3{0, 1, 0});
            put<float>(cam[s], 0x8C, 70.f);
            put<void*>(idle[s], 0xA0, cam[s]); // pCam
            put<Vec3>(idle[s], 0x1C, Vec3{5, 5, 5}); // lastIdlePos
            put<float>(idle[s], 0x18, 2000.f);  // slerpDuration
            put<float>(idle[s], 0x28, 1.f);     // slerpTime
            put<float>(idle[s], 0x38, 0.f);     // timeLastTargetSelected
            put<float>(idle[s], 0x48, 2.f);     // distTooClose
            put<float>(idle[s], 0x4C, 10.f);    // distStartFOVZoom
            put<float>(idle[s], 0x50, 50.f);    // distTooFar
            put<int32_t>(idle[s], 0x54, 5);     // reject
            put<int32_t>(idle[s], 0x58, 0);     // counter
            put<int32_t>(idle[s], 0x5C, 3);     // zoomState
            put<float>(idle[s], 0x6C, 30.f);    // zoomNearest
            put<float>(idle[s], 0x70, 70.f);    // zoomFarthest
            put<float>(idle[s], 0x74, 70.f);    // curFOV
            put<float>(idle[s], 0x78, 1000.f);  // durationFOVZoom
            idle[s][0x7C] = 0;                  // bForceAZoomOut
            idle[s][0x7D] = 0;                  // bHasZoomedIn
            put<float>(idle[s], 0x80, 5000.f);  // timeBeforeNewZoomIn
            put<float>(idle[s], 0x84, -10000.f);// timeLastZoomIn
            void* tgt = oldTarget ? (void*)old.buf[s] : nullptr;
            put<void*>(idle[s], 0x00, tgt);
            if (oldTarget) {
                oldNode[s].next = nullptr;
                oldNode[s].ref = idle[s];
                put<void*>(old.buf[s], 0x38, &oldNode[s]);
            }
            for (int i = 0; i < 64; ++i) {
                nodes[s][i].next =
                    i + 1 < 64 ? (void*)&nodes[s][i + 1] : nullptr;
                nodes[s][i].ref = nullptr;
            }
        }
        put<void*>(empty.o, 0, &nodes[0][0]);
        put<void*>(empty.r, 0, &nodes[1][0]);
        put<void*>(ignore.o, 0, (void*)0x1234);
        put<void*>(ignore.r, 0, (void*)0x1234);
        (void)now;
    }
    void cmp(dt::Ctx& c, const char* what) {
        uint8_t a[0xA8], b[0xA8];
        std::memcpy(a, idle[0], 0xA8);
        std::memcpy(b, idle[1], 0xA8);
        std::memset(a, 0, 8);
        std::memset(b, 0, 8);
        std::memset(a + 0xA0, 0, 8);
        std::memset(b + 0xA0, 0, 8);
        c.expectMem(a, b, 0xA8, what);
        c.expectMem(cam[0], cam[1], 0x228, what);
        c.check(get<void*>(ignore.o, 0) == (void*)0x1234 &&
                    get<void*>(ignore.r, 0) == (void*)0x1234,
                "pIgnoreEntity restored");
    }
    int targetRel(int s) {
        void* t = get<void*>(idle[s], 0);
        if (!t) return 0;
        if (t == target.buf[s]) return 1;
        if (t == player.buf[s]) return 2;
        if (t == old.buf[s]) return 3;
        return 9;
    }
};
} // namespace

DT_TEST(coremath, w21_idle_target,
        "_ZN8CIdleCam9SetTargetEP7CEntity",
        "_ZN8CIdleCam15SetTargetPlayerEv",
        "_ZN8CIdleCam13IsTargetValidEP7CEntity",
        "_ZN8CIdleCam12ProcessSlerpEPfS0_",
        "_ZN8CIdleCam14ProcessFOVZoomEf") {
    using SetFn = void (*)(void*, void*);
    using VoidFn = void (*)(void*);
    using ValidFn = bool (*)(void*, void*);
    using SlerpFn = float (*)(void*, float*, float*);
    using ZoomFn = void (*)(void*, float);
    SetFn oSet, rSet;
    VoidFn oSetP, rSetP;
    ValidFn oValid, rValid;
    SlerpFn oSlerp, rSlerp;
    ZoomFn oZoom, rZoom;
    if (!c.pair("_ZN8CIdleCam9SetTargetEP7CEntity", oSet, rSet) ||
        !c.pair("_ZN8CIdleCam15SetTargetPlayerEv", oSetP, rSetP) ||
        !c.pair("_ZN8CIdleCam13IsTargetValidEP7CEntity", oValid,
                rValid) ||
        !c.pair("_ZN8CIdleCam12ProcessSlerpEPfS0_", oSlerp, rSlerp) ||
        !c.pair("_ZN8CIdleCam14ProcessFOVZoomEf", oZoom, rZoom))
        return;
    static IdleFix fix;
    if (!fix.init(c)) return;

    // SetTarget: old null / old ada / target null.
    for (int trial = 0; trial < 3; ++trial) {
        if (!seedTimer(c, 12345, 1.f)) return;
        fix.seed(Vec3{20, 0, 0}, 0, trial != 0, 12345);
        if (!seedPlayer(c, fix.player.buf[0], fix.player.buf[1]))
            return;
        oSet(fix.idle[0], trial == 2 ? nullptr : fix.target.buf[0]);
        rSet(fix.idle[1], trial == 2 ? nullptr : fix.target.buf[1]);
        fix.cmp(c, "SetTarget");
        c.expectEq(fix.targetRel(0), fix.targetRel(1),
                   "SetTarget relation");
    }
    // SetTargetPlayer.
    if (!seedTimer(c, 777, 1.f)) return;
    fix.seed(Vec3{20, 0, 0}, 0, true, 777);
    if (!seedPlayer(c, fix.player.buf[0], fix.player.buf[1])) return;
    oSetP(fix.idle[0]);
    rSetP(fix.idle[1]);
    fix.cmp(c, "SetTargetPlayer");
    c.expectEq(fix.targetRel(0), 2, "SetTargetPlayer target");
    c.check(fix.idle[0][0x7C] == 1 && fix.idle[1][0x7C] == 1,
            "bForceAZoomOut set");

    // IsTargetValid sweep.
    struct VTrial { Vec3 pos; float slerp; int which; };
    const VTrial vtrials[] = {
        {{20, 0, 0}, 1.f, 0},   // LOS clear (sektor kosong)
        {{20, 0, 0}, 0.5f, 0}, // slerp<1
        {{1, 0, 0}, 1.f, 0},   // terlalu dekat
        {{100, 0, 0}, 1.f, 0}, // terlalu jauh
        {{20, 0, 0}, 1.f, 1},  // player
        {{20, 0, 0}, 1.f, 2},  // null
    };
    for (const VTrial& t : vtrials) {
        if (!seedTimer(c, 1000, 1.f)) return;
        fix.seed(t.pos, 5, false, 1000);
        if (!seedPlayer(c, fix.player.buf[0], fix.player.buf[1]))
            return;
        for (int s = 0; s < 2; ++s)
            put<float>(fix.idle[s], 0x28, t.slerp);
        void* a = t.which == 0 ? fix.target.buf[0]
                  : t.which == 1 ? fix.player.buf[0] : nullptr;
        void* b = t.which == 0 ? fix.target.buf[1]
                  : t.which == 1 ? fix.player.buf[1] : nullptr;
        c.expectEq((int)oValid(fix.idle[0], a),
                   (int)rValid(fix.idle[1], b), "IsTargetValid");
        fix.cmp(c, "IsTargetValid state");
    }

    // ProcessSlerp sweep (counter reject -> lastIdlePos).
    for (int32_t counter : {0, 4, 5, 9})
        for (uint32_t now : {0u, 500u, 1000u, 2000u, 5000u}) {
            if (!seedTimer(c, now, 1.f)) return;
            fix.seed(Vec3{20, 10, 2}, 0x16, false, now);
            if (!seedPlayer(c, fix.player.buf[0], fix.player.buf[1]))
                return;
            for (int s = 0; s < 2; ++s) {
                put<void*>(fix.idle[s], 0, fix.target.buf[s]);
                put<Vec3>(fix.idle[s], 0x08, Vec3{-10, 5, 1});
                put<int32_t>(fix.idle[s], 0x58, counter);
            }
            float rxO = 9, rzO = 9, rxR = 9, rzR = 9;
            float tO = oSlerp(fix.idle[0], &rxO, &rzO);
            float tR = rSlerp(fix.idle[1], &rxR, &rzR);
            c.expectMem(&tO, &tR, 4, "ProcessSlerp t");
            c.expectMem(&rxO, &rxR, 4, "ProcessSlerp rotX");
            c.expectMem(&rzO, &rzR, 4, "ProcessSlerp rotZ");
            fix.cmp(c, "ProcessSlerp state");
        }

    // ProcessFOVZoom sweep state x slerp x jarak x pedField.
    for (int32_t state = 0; state <= 3; ++state)
        for (float slerp : {0.5f, 1.f})
            for (int variant = 0; variant < 4; ++variant) {
                if (!seedTimer(c, 20000, 1.f)) return;
                Vec3 pos = variant == 0 ? Vec3{20, 0, 0}
                           : variant == 1 ? Vec3{5, 0, 0}
                                          : Vec3{20, 0, 0};
                int32_t field = variant == 2 ? 5 : 0;
                fix.seed(pos, field, false, 20000);
                if (!seedPlayer(c, fix.player.buf[0],
                                fix.player.buf[1]))
                    return;
                for (int s = 0; s < 2; ++s) {
                    if (variant != 3)
                        put<void*>(fix.idle[s], 0, fix.target.buf[s]);
                    put<int32_t>(fix.idle[s], 0x5C, state);
                    put<float>(fix.idle[s], 0x60, 70.f); // zoomFrom
                    put<float>(fix.idle[s], 0x64, 30.f); // zoomTo
                    put<float>(fix.idle[s], 0x68, 19500.f);
                    put<float>(fix.idle[s], 0x74,
                               state == 2 ? 30.f : 55.f);
                    put<float>(fix.cam[s], 0x8C,
                               state == 2 ? 30.f : 55.f);
                    if (variant == 1)
                        fix.idle[s][0x7C] = 1; // force zoom out
                }
                oZoom(fix.idle[0], slerp);
                rZoom(fix.idle[1], slerp);
                fix.cmp(c, "ProcessFOVZoom");
                c.expectMem(fix.cam[0] + 0x8C, fix.idle[0] + 0x74, 4,
                            "pCam FOV == curFOV");
            }
}
} // namespace wave21_g05
