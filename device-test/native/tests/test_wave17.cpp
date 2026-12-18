// Differential A/B wave 17: proposal bisa-A/B expansion.
//
// Accounting at HEAD 0ee1050 (verified 11,669/18,265, reversed
// 6,596): existing native/tests/*.cpp name 13486 unique symbols in
// DT_TEST lists (tools/gen_includes.py regex). This file adds
// direct A/B cases for 354 symbols that are in NO existing
// DT_TEST list (strict dedupe against every existing test file,
// rechecked after assembly), all status `reversed` in the
// ledger, taken only from the bisa-A/B-langsung / tier-A /
// kelas-A / langsung classification of these proposal drafts
// (device-test/proposals/, classification in the sibling .md):
//
//   worldaudio/01-world-streaming        28 (tier A subset)
//   worldaudio/04-world-shadows-weather  41
//   worldaudio/05-world-markers-fx       25
//   platform/01-ccarctrl                 29 (kelas A)
//   library2/02-game-service-billing     20 (langsung)
//   pedvehicle/04-water-train            39 (of 59 bisa; 20
//        already DT_TEST-covered in 3 cases, dropped whole)
//   gameanim/09-core-misc-cdstream       47
//   saveloadetc/09-collision-store       37
//   gameanim/07-bug-network-jni          47
//   gameanim/08-widgets-routes-render    41
//   total                               354 symbols, 77 cases
//
// Parsial and tidak-bisa entries do NOT enter this file: parsial
// guard cases present in the drafts were removed whole (listed
// per section below), #if 0 parsial blocks were dropped, and no
// parsial/tidak-bisa symbol is named in any DT_TEST list here.
// Three draft mangled names had wrong length prefixes and were
// corrected to the ledger spelling (RpGeometry2dEffectCopy
// _ZL22..., CShadowCamera::GetRwRenderTexture ...18...,
// CCarCtrl::GetAIHeliToFlyInDirection ...25...); the corrected
// spellings are used in both DT_TEST lists and pair() calls.
//
// Each proposal draft is wrapped in its own wave17_* namespace
// so the drafts' anonymous-namespace helpers (put/get/G/Vec3/...)
// cannot collide in this single TU; DT_TEST cases keep their
// original group/case names (extern "C" dtcase_<name> symbols).
// Cases stay grouped as drafted (<= ~16 symbols); per-entry
// splitting is a triage step after the first device run, as in
// wave 16. BELUM TERBUKTI: not built or run on device yet; a
// passing case raises exactly its listed symbols to verified,
// nothing here is verified by being written.
#include "../framework.h"

#include <climits>
#include <cmath>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <string>
#include <tuple>
#include <utility>
#include <vector>
#include <pthread.h>
#include <unistd.h>

// ==================================================================
// worldaudio/01-world-streaming: subset tier A (28 dari 65 A;
// 58 B parsial + 4 C tidak-bisa di .md TIDAK masuk). Seed semua
// static kelas di kedua sisi; pointer dibandingkan sbg indeks.
// ==================================================================
namespace wave17_wa01_streaming {

namespace {

// ---- ABI mirror (offset dari VALIDATE_* di source/) ------------------
// CStreamingInfo 0x14: next+0 prev+2 nextModelOnCd+4 flags+6 image+7
// cdPosn+8 cdSize+0xC status+0x10. Indeks int16 relatif ms_pArrayBase.
constexpr int kInfoSize = 0x14;
constexpr int kTotalModels = 26316; // sentinel di 26312..26315
constexpr int kStartLoaded = 26312, kEndLoaded = 26313;
constexpr int kStartRequested = 26314, kEndRequested = 26315;
// status: 0 NOT_LOADED 1 LOADED 2 REQUESTED 3 READING 4 FINISHING
// flags: 1 keep 2 gameReq 4 missionReq 8 priority 16 dontRemove 32 nofade

struct G { void* o; void* r; size_t n; };
G gpair(dt::Ctx& c, const char* mangled, size_t n) {
    G g{c.origFn(mangled), c.revFn(mangled), n};
    c.check(g.o && g.r, mangled);
    return g;
}
bool gok(const G& g) { return g.o && g.r; }
void gzero(const G& g) {
    if (g.o) std::memset(g.o, 0, g.n);
    if (g.r) std::memset(g.r, 0, g.n);
}
template <typename T> void gput(const G& g, size_t off, T v) {
    if (g.o) std::memcpy((char*)g.o + off, &v, sizeof v);
    if (g.r) std::memcpy((char*)g.r + off, &v, sizeof v);
}
// Pointer lane: tiap sisi menunjuk objeknya sendiri.
void gputPtr(const G& g, size_t off, void* po, void* pr) {
    if (g.o) std::memcpy((char*)g.o + off, &po, 8);
    if (g.r) std::memcpy((char*)g.r + off, &pr, 8);
}
void gcmp(dt::Ctx& c, const G& g, const char* what) {
    if (gok(g)) c.expectMem(g.o, g.r, g.n, what);
}
char* infoAt(void* base, int idx) { return (char*)base + idx * kInfoSize; }
void infoPut(void* base, int idx, size_t off, int16_t v) {
    std::memcpy(infoAt(base, idx) + off, &v, 2);
}
void infoPut32(void* base, int idx, size_t off, int32_t v) {
    std::memcpy(infoAt(base, idx) + off, &v, 4);
}

// Fixture F1 inti: array info penuh + sentinel + ms_pArrayBase +
// head/tail + ms_files.m_lsn + counter. Panggil ulang sebelum TIAP
// skenario agar state identik di kedua sisi.
struct F1 {
    G info, files, numReq, numPrio, arrayBase, startLoaded, endLoaded,
      startReq, endReq, disable, memUsed, memAvail;
    bool ok = false;
};
F1 seedF1(dt::Ctx& c) {
    F1 f;
    f.info = gpair(c, "_ZN10CStreaming16ms_aInfoForModelE",
                   (size_t)kTotalModels * kInfoSize);
    f.files = gpair(c, "_ZN10CStreaming8ms_filesE", 8 * 0x30);
    f.numReq = gpair(c, "_ZN10CStreaming21ms_numModelsRequestedE", 4);
    f.numPrio = gpair(c, "_ZN10CStreaming22ms_numPriorityRequestsE", 4);
    f.arrayBase = gpair(c, "_ZN14CStreamingInfo13ms_pArrayBaseE", 8);
    f.startLoaded = gpair(c, "_ZN10CStreaming20ms_startLoadedListE", 8);
    f.endLoaded = gpair(c, "_ZN10CStreaming18ms_endLoadedListE", 8);
    f.startReq = gpair(c, "_ZN10CStreaming23ms_startRequestedListE", 8);
    f.endReq = gpair(c, "_ZN10CStreaming21ms_endRequestedListE", 8);
    f.disable = gpair(c, "_ZN10CStreaming19ms_disableStreamingE", 1);
    f.memUsed = gpair(c, "_ZN10CStreaming14ms_memoryUsedE", 4);
    f.memAvail = gpair(c, "_ZN10CStreaming19ms_memoryAvailableE", 4);
    f.ok = gok(f.info) && gok(f.files) && gok(f.arrayBase);
    if (!f.ok) return f;
    gzero(f.info); gzero(f.files);
    for (void* base : {f.info.o, f.info.r}) {
        for (int i = 0; i < kTotalModels; ++i) {
            infoPut(base, i, 0x00, -1); // next
            infoPut(base, i, 0x02, -1); // prev
            infoPut(base, i, 0x04, -1); // nextModelOnCd
        }
        // Sentinel: start<->end saling link (AddToList deref GetNext()).
        infoPut(base, kStartLoaded, 0x00, (int16_t)kEndLoaded);
        infoPut(base, kEndLoaded, 0x02, (int16_t)kStartLoaded);
        infoPut(base, kStartRequested, 0x00, (int16_t)kEndRequested);
        infoPut(base, kEndRequested, 0x02, (int16_t)kStartRequested);
    }
    gputPtr(f.arrayBase, 0, f.info.o, f.info.r);
    gputPtr(f.startLoaded, 0, infoAt(f.info.o, kStartLoaded),
            infoAt(f.info.r, kStartLoaded));
    gputPtr(f.endLoaded, 0, infoAt(f.info.o, kEndLoaded),
            infoAt(f.info.r, kEndLoaded));
    gputPtr(f.startReq, 0, infoAt(f.info.o, kStartRequested),
            infoAt(f.info.r, kStartRequested));
    gputPtr(f.endReq, 0, infoAt(f.info.o, kEndRequested),
            infoAt(f.info.r, kEndRequested));
    for (int i = 0; i < 8; ++i) // ms_files[i].m_lsn @ +0x2C, stride 0x30
        gput<int32_t>(f.files, i * 0x30 + 0x2C, 1000 * (i + 1));
    gput<int32_t>(f.numReq, 0, 0);
    gput<int32_t>(f.numPrio, 0, 0);
    gput<uint8_t>(f.disable, 0, 0);
    gput<int32_t>(f.memUsed, 0, 0);
    gput<int32_t>(f.memAvail, 0, 64 * 1024 * 1024);
    return f;
}
// Urutan indeks list dari sentinel start (tanpa sentinel), maks 64.
int listOrder(void* base, int start, int end, int* out) {
    int n = 0;
    int16_t cur;
    std::memcpy(&cur, infoAt(base, start) + 0x00, 2);
    while (cur != end && cur >= 0 && n < 64) {
        out[n++] = cur;
        std::memcpy(&cur, infoAt(base, cur) + 0x00, 2);
    }
    return n;
}
void cmpList(dt::Ctx& c, const F1& f, int start, int end,
             const char* what) {
    int a[64], b[64];
    int na = listOrder(f.info.o, start, end, a);
    int nb = listOrder(f.info.r, start, end, b);
    c.check(na == nb && std::memcmp(a, b, na * 4) == 0, what);
}
void cmpInfoEntries(dt::Ctx& c, const F1& f, const int* idx, int n,
                    const char* what) {
    for (int i = 0; i < n; ++i)
        c.expectMem(infoAt(f.info.o, idx[i]), infoAt(f.info.r, idx[i]),
                    kInfoSize, what);
}

// Modelinfo palsu: vtable slot 5 GetModelType, slot 15 GetAnimFileIndex
// (urutan virtual CBaseModelInfo). Nilai dibaca dari global adapter yang
// sama untuk kedua sisi. m_numRefs+0x22, m_txdIndex+0x24.
int g_fakeModelType = 1; // MODEL_INFO_ATOMIC
int64_t g_fakeAnimFile = -1;
uint8_t fakeGetModelType(void*) { return (uint8_t)g_fakeModelType; }
int64_t fakeGetAnimFile(void*) { return g_fakeAnimFile; }
void* g_fakeVtable[24] = {};
alignas(16) char g_fakeModelInfo[0x100];
void seedFakeModelInfo() {
    std::memset(g_fakeModelInfo, 0, sizeof g_fakeModelInfo);
    for (auto& s : g_fakeVtable) s = nullptr;
    g_fakeVtable[5] = (void*)&fakeGetModelType;
    g_fakeVtable[15] = (void*)&fakeGetAnimFile;
    void* vt = g_fakeVtable;
    std::memcpy(g_fakeModelInfo, &vt, 8);
    int16_t txd = -1;
    std::memcpy(g_fakeModelInfo + 0x24, &txd, 2);
}

} // namespace

// --- CStreamingInfo list + GetCdPosn ----------------------------------
DT_TEST(ws01, info_list,
        "_ZN14CStreamingInfo9AddToListEPS_",
        "_ZN14CStreamingInfo14RemoveFromListEv",
        "_ZN14CStreamingInfo9GetCdPosnEv") {
    using AddFn = void (*)(void*, void*);
    using RmFn = void (*)(void*);
    using PosFn = int32_t (*)(void*);
    AddFn oAdd, rAdd; RmFn oRm, rRm; PosFn oPos, rPos;
    if (!c.pair("_ZN14CStreamingInfo9AddToListEPS_", oAdd, rAdd)) return;
    if (!c.pair("_ZN14CStreamingInfo14RemoveFromListEv", oRm, rRm)) return;
    if (!c.pair("_ZN14CStreamingInfo9GetCdPosnEv", oPos, rPos)) return;
    const int idx[] = {10, 11, 12, kStartLoaded, kEndLoaded};
    for (int trial = 0; trial < 8; ++trial) {
        F1 f = seedF1(c);
        if (!f.ok) return;
        // Sisip 10,11,12 sesudah sentinel loaded (urutan terbalik).
        for (int m : {10, 11, 12}) {
            oAdd(infoAt(f.info.o, m), infoAt(f.info.o, kStartLoaded));
            rAdd(infoAt(f.info.r, m), infoAt(f.info.r, kStartLoaded));
        }
        cmpList(c, f, kStartLoaded, kEndLoaded, "loaded order");
        cmpInfoEntries(c, f, idx, 5, "info after add");
        oRm(infoAt(f.info.o, 11));
        rRm(infoAt(f.info.r, 11));
        cmpList(c, f, kStartLoaded, kEndLoaded, "loaded after remove");
        cmpInfoEntries(c, f, idx, 5, "info after remove");
        // GetCdPosn: image 0..7, cdPosn acak termasuk negatif.
        int img = c.irand(0, 7);
        int32_t cd = c.irand(-5000, 500000);
        for (void* base : {f.info.o, f.info.r}) {
            infoAt(base, 10)[0x07] = (char)img;
            infoPut32(base, 10, 0x08, cd);
        }
        c.expectEq(oPos(infoAt(f.info.o, 10)),
                   rPos(infoAt(f.info.r, 10)), "GetCdPosn");
    }
}

// --- CompareRequest / SortRequests ------------------------------------
DT_TEST(ws01, sort_requests,
        "_Z14CompareRequestPKvS0_",
        "_Z12SortRequestsPP14CStreamingInfoS1_") {
    using CmpFn = int (*)(const void*, const void*);
    using SortFn = void (*)(void**, void**);
    CmpFn oCmp, rCmp; SortFn oSort, rSort;
    if (!c.pair("_Z14CompareRequestPKvS0_", oCmp, rCmp)) return;
    if (!c.pair("_Z12SortRequestsPP14CStreamingInfoS1_", oSort, rSort))
        return;
    // File-global sorted/numberOfEntries/hasSortError: orig harus
    // ter-resolve (dynsym) atau SortRequests tak boleh dipanggil.
    G sorted = gpair(c, "sorted", 8);
    G numEnt = gpair(c, "numberOfEntries", 4);
    G hasErr = gpair(c, "hasSortError", 1);
    if (!gok(sorted) || !gok(numEnt) || !gok(hasErr)) return;
    for (int trial = 0; trial < 16; ++trial) {
        F1 f = seedF1(c);
        if (!f.ok) return;
        const int models[] = {100, 101, 102, 103, 104, 105};
        const int n = 6;
        void* arrO[6]; void* arrR[6];
        for (int i = 0; i < n; ++i) {
            int m = models[i];
            // Posn CD acak; trial genap paksa duplikat (comparator
            // mengembalikan +1 utk sama, bukan 0 — qsort libc sama).
            int32_t cd = (trial % 2 == 0 && i >= 4)
                             ? 7000 : c.irand(0, 20000);
            for (void* base : {f.info.o, f.info.r}) {
                infoAt(base, m)[0x06] = (i == 0) ? 8 : 0; // priority
                infoAt(base, m)[0x07] = (char)(i % 2);    // image
                infoPut32(base, m, 0x08, cd);
                infoPut32(base, m, 0x0C, 4);
                infoPut32(base, m, 0x10, 2); // REQUESTED
            }
            arrO[i] = infoAt(f.info.o, m);
            arrR[i] = infoAt(f.info.r, m);
        }
        // CompareRequest langsung pada pasangan pertama.
        c.expectEq(oCmp(&arrO[1], &arrO[2]), rCmp(&arrR[1], &arrR[2]),
                   "CompareRequest");
        void* sortedO[16]; void* sortedR[16];
        gputPtr(sorted, 0, sortedO, sortedR);
        gput<int32_t>(numEnt, 0, 0);
        gput<uint8_t>(hasErr, 0, 0);
        oSort(arrO, arrO + n);
        rSort(arrR, arrR + n);
        // Urutan hasil sebagai indeks model.
        for (int i = 0; i < n; ++i) {
            int io = (int)(((char*)arrO[i] - (char*)f.info.o) / kInfoSize);
            int ir = (int)(((char*)arrR[i] - (char*)f.info.r) / kInfoSize);
            c.expectEq(io, ir, "SortRequests order");
        }
        gcmp(c, numEnt, "numberOfEntries");
        gcmp(c, hasErr, "hasSortError");
    }
}

// --- Inti request: RequestModel/Purge/GetNextFileOnCd/RequestFile/
//     CarIsCandateForRemoval -------------------------------------------
DT_TEST(ws01, request_core,
        "_ZN10CStreaming12RequestModelEii",
        "_ZN10CStreaming16PurgeRequestListEv",
        "_ZN10CStreaming15GetNextFileOnCdEib",
        "_ZN10CStreaming11RequestFileEiiiii",
        "_ZN10CStreaming22CarIsCandateForRemovalEi") {
    using ReqFn = void (*)(int, int);
    using PurgeFn = int (*)();
    using NextFn = int (*)(int, bool);
    using FileFn = void (*)(int, int, int, int, int);
    using CandFn = bool (*)(int);
    ReqFn oReq, rReq; PurgeFn oPurge, rPurge; NextFn oNext, rNext;
    FileFn oFile, rFile; CandFn oCand, rCand;
    if (!c.pair("_ZN10CStreaming12RequestModelEii", oReq, rReq)) return;
    if (!c.pair("_ZN10CStreaming16PurgeRequestListEv", oPurge, rPurge))
        return;
    if (!c.pair("_ZN10CStreaming15GetNextFileOnCdEib", oNext, rNext))
        return;
    if (!c.pair("_ZN10CStreaming11RequestFileEiiiii", oFile, rFile))
        return;
    if (!c.pair("_ZN10CStreaming22CarIsCandateForRemovalEi", oCand,
                rCand))
        return;
    // ms_modelInfoPtrs[20000]: semua ke modelinfo palsu yang sama;
    // snapshot/restore buffer palsu di antara sisi (m_numRefs dsb).
    G ptrs = gpair(c, "_ZN10CModelInfo16ms_modelInfoPtrsE", 20000 * 8);
    if (!gok(ptrs)) return;
    seedFakeModelInfo();
    char saved[sizeof g_fakeModelInfo];
    auto fillPtrs = [&] {
        for (int i = 0; i < 20000; ++i) {
            void* p = g_fakeModelInfo;
            std::memcpy((char*)ptrs.o + i * 8, &p, 8);
            std::memcpy((char*)ptrs.r + i * 8, &p, 8);
        }
    };
    const int watch[] = {400, 401, 402, 20010, 25260,
                         kStartRequested, kEndRequested};
    for (int trial = 0; trial < 12; ++trial) {
        F1 f = seedF1(c);
        if (!f.ok) return;
        fillPtrs();
        g_fakeAnimFile = -1;
        g_fakeModelType = 1;
        // Request DFF (anim -1), TXD, IPL; flags bervariasi.
        const struct { int model, flags; } reqs[] = {
            {400, 0}, {401, 8}, {402, 2}, {20010, 0}, {25260, 4}};
        for (auto q : reqs) {
            seedFakeModelInfo();
            std::memcpy(saved, g_fakeModelInfo, sizeof saved);
            oReq(q.model, q.flags);
            char afterO[sizeof saved];
            std::memcpy(afterO, g_fakeModelInfo, sizeof saved);
            std::memcpy(g_fakeModelInfo, saved, sizeof saved);
            rReq(q.model, q.flags);
            c.expectMem(afterO, g_fakeModelInfo, sizeof saved,
                        "modelinfo after RequestModel");
        }
        cmpList(c, f, kStartRequested, kEndRequested, "requested order");
        cmpInfoEntries(c, f, watch, 7, "info after requests");
        gcmp(c, f.numReq, "numModelsRequested");
        gcmp(c, f.numPrio, "numPriorityRequests");
        // GetNextFileOnCd dari posn 0 dan posn tengah.
        c.expectEq(oNext(0, false), rNext(0, false), "GetNextFileOnCd 0");
        c.expectEq(oNext(1500, true), rNext(1500, true),
                   "GetNextFileOnCd mid");
        // RequestFile: ganti posn/size model 400 (status REQUESTED).
        oFile(400, 0, 4242, 99, 0);
        rFile(400, 0, 4242, 99, 0);
        cmpInfoEntries(c, f, watch, 7, "info after RequestFile");
        // CarIsCandateForRemoval: refs 0 vs >0.
        seedFakeModelInfo();
        c.check(oCand(400) == rCand(400), "CarIsCandate refs0");
        int16_t refs = 3;
        std::memcpy(g_fakeModelInfo + 0x22, &refs, 2);
        c.check(oCand(400) == rCand(400), "CarIsCandate refs3");
        // Purge: semua REQUESTED tanpa keep/game/mission terbuang.
        c.expectEq(oPurge(), rPurge(), "PurgeRequestList return");
        cmpList(c, f, kStartRequested, kEndRequested, "requested purge");
        cmpInfoEntries(c, f, watch, 7, "info after purge");
        gcmp(c, f.numReq, "numReq after purge");
    }
}

// --- CDraw + CWorldScan ------------------------------------------------
DT_TEST(ws01, draw_worldscan,
        "_ZN5CDraw6SetFOVEfb",
        "_ZN5CDraw20CalculateAspectRatioEv",
        "_ZN10CWorldScan9ScanWorldEP5RwV2diPFviiE",
        "_ZN10CWorldScan23SetExtraRectangleToScanEffff") {
    using FovFn = void (*)(float, bool);
    using AspectFn = float (*)();
    using ScanFn = void (*)(float*, int, void (*)(int, int));
    using ExtraFn = void (*)(float, float, float, float);
    FovFn oFov, rFov; AspectFn oAsp, rAsp; ScanFn oScan, rScan;
    ExtraFn oExtra, rExtra;
    if (!c.pair("_ZN5CDraw6SetFOVEfb", oFov, rFov)) return;
    if (!c.pair("_ZN5CDraw20CalculateAspectRatioEv", oAsp, rAsp)) return;
    if (!c.pair("_ZN10CWorldScan9ScanWorldEP5RwV2diPFviiE", oScan, rScan))
        return;
    if (!c.pair("_ZN10CWorldScan23SetExtraRectangleToScanEffff", oExtra,
                rExtra))
        return;
    G aspect = gpair(c, "_ZN5CDraw15ms_fAspectRatioE", 4);
    G fov = gpair(c, "_ZN5CDraw7ms_fFOVE", 4);
    G numExtra = gpair(c, "_ZN10CWorldScan14NumExtraBlocksE", 4);
    G extraX = gpair(c, "_ZN10CWorldScan12ExtraBlocksXE", 16);
    G extraY = gpair(c, "_ZN10CWorldScan12ExtraBlocksYE", 16);
    if (!gok(aspect) || !gok(fov)) return;
    for (int trial = 0; trial < 16; ++trial) {
        float a = 1.0f + 0.25f * (trial % 5);
        gput<float>(aspect, 0, a);
        gput<float>(fov, 0, 45.0f);
        float want = 30.0f + trial;
        oFov(want, trial & 1);
        rFov(want, trial & 1);
        gcmp(c, fov, "ms_fFOV");
        // OS_ScreenGetWidth/Height eksternal bersama: layar sama.
        c.expectF32(oAsp(), rAsp(), "CalculateAspectRatio");
        gcmp(c, aspect, "ms_fAspectRatio");
    }
    // ScanWorld: callback recorder di-reset per sisi; points disalin
    // per sisi (diurutkan/didedupe in-place). <=5 titik distinct,
    // total extra <=4 (tanpa bounds check di aslinya).
    static int rec[512][2];
    static int recN;
    auto cb = [](int x, int y) {
        if (recN < 512) { rec[recN][0] = x; rec[recN][1] = y; ++recN; }
    };
    const float polys[][10] = {
        {0, 0, 3, 0, 3, 3, 0, 3, 0, 0},          // duplikat penutup
        {-2.5f, -1.5f, 2.5f, -1.5f, 0, 4, 0, 0, 0, 0},
        {10, 10, 13, 10, 13, 14, 10, 14, 11, 12},
    };
    const int counts[] = {5, 3, 5};
    for (int t = 0; t < 3; ++t) {
        if (gok(numExtra)) gput<int32_t>(numExtra, 0, 0);
        if (gok(extraX)) gzero(extraX);
        if (gok(extraY)) gzero(extraY);
        // Extra rect kecil (2x1=2 blok) sebelum scan.
        oExtra(20.2f, 21.8f, 20.2f, 20.8f);
        // Simpan state extra sisi orig, nolkan, jalankan sisi rev
        // dengan input sama, lalu bandingkan sisa queue.
        int32_t nO = 0; int32_t xO[4] = {}, yO[4] = {};
        if (gok(numExtra)) std::memcpy(&nO, numExtra.o, 4);
        if (gok(extraX)) std::memcpy(xO, extraX.o, 16);
        if (gok(extraY)) std::memcpy(yO, extraY.o, 16);
        if (gok(numExtra)) gput<int32_t>(numExtra, 0, 0);
        rExtra(20.2f, 21.8f, 20.2f, 20.8f);
        if (gok(numExtra)) {
            int32_t nR; std::memcpy(&nR, numExtra.r, 4);
            c.expectEq(nO, nR, "NumExtraBlocks");
            c.expectMem(xO, extraX.r, 16, "ExtraBlocksX");
            c.expectMem(yO, extraY.r, 16, "ExtraBlocksY");
            // Pulihkan queue orig untuk ScanWorld sisi orig.
            std::memcpy(numExtra.o, &nO, 4);
            std::memcpy(extraX.o, xO, 16);
            std::memcpy(extraY.o, yO, 16);
        }
        float ptsO[10], ptsR[10];
        std::memcpy(ptsO, polys[t], sizeof ptsO);
        std::memcpy(ptsR, polys[t], sizeof ptsR);
        recN = 0;
        oScan(ptsO, counts[t], cb);
        int recO[512][2]; int nO2 = recN;
        std::memcpy(recO, rec, sizeof recO);
        recN = 0;
        rScan(ptsR, counts[t], cb);
        c.expectEq(nO2, recN, "ScanWorld callback count");
        c.expectMem(recO, rec, nO2 * 8, "ScanWorld callback order");
        c.expectMem(ptsO, ptsR, sizeof ptsO, "ScanWorld points mutated");
        if (gok(numExtra)) gcmp(c, numExtra, "NumExtraBlocks after scan");
    }
}

// --- Effect2d trivial: SwapEndianness x5 + StreamWrite/GetSize --------
DT_TEST(ws01, effect2d_trivial,
        "_Z14SwapEndiannessI22LightAttrFileStructureEvPT_",
        "_Z14SwapEndiannessI25OldLightAttrFileStructureEvPT_",
        "_Z14SwapEndiannessI25ParticleAttrFileStructureEvPT_",
        "_Z14SwapEndiannessI25RoadsignAttrFileStructureEvPT_",
        "_Z14SwapEndiannessI25PedQueueAttrFileStructureEvPT_",
        "_ZL29RpGeometry2dEffectStreamWriteP8RwStreamiPKvii",
        "_ZL31RpGeometry2dEffectStreamGetSizePKvii") {
    using SwapFn = void (*)(void*);
    using WriteFn = void* (*)(void*, int, const void*, int, int);
    using SizeFn = int (*)(const void*, int, int);
    const char* swaps[] = {
        "_Z14SwapEndiannessI22LightAttrFileStructureEvPT_",
        "_Z14SwapEndiannessI25OldLightAttrFileStructureEvPT_",
        "_Z14SwapEndiannessI25ParticleAttrFileStructureEvPT_",
        "_Z14SwapEndiannessI25RoadsignAttrFileStructureEvPT_",
        "_Z14SwapEndiannessI25PedQueueAttrFileStructureEvPT_",
    };
    for (const char* m : swaps) {
        SwapFn o, r;
        if (!c.pair(m, o, r)) continue;
        alignas(16) char bufO[256], bufR[256];
        for (int i = 0; i < 256; ++i) bufO[i] = bufR[i] = (char)(i * 37);
        o(bufO);
        r(bufR);
        c.expectMem(bufO, bufR, 256, m); // bare ret: tak berubah
    }
    WriteFn oW, rW; SizeFn oS, rS;
    if (c.pair("_ZL29RpGeometry2dEffectStreamWriteP8RwStreamiPKvii", oW,
               rW)) {
        alignas(16) char stream[64] = {}, geom[64] = {};
        c.check(oW(stream, 7, geom, 0, 0) == stream, "StreamWrite orig");
        c.check(rW(stream, 7, geom, 0, 0) == stream, "StreamWrite rev");
    }
    if (c.pair("_ZL31RpGeometry2dEffectStreamGetSizePKvii", oS, rS)) {
        alignas(16) char geom[64] = {};
        c.expectEq(oS(geom, 0, 0), rS(geom, 0, 0), "StreamGetSize");
    }
}

// --- RW callback trivial ----------------------------------------------
DT_TEST(ws01, rw_callbacks,
        "_ZL29RpGeometry2dEffectConstructorPvii",
        "_ZL22RpGeometry2dEffectCopyPvPKvii",
        "_Z14MarkerAtomicCBP8RpAtomicPv",
        "_ZL18SetMaterialAlphaCBP10RpMaterialPv",
        "_ZL15SetTextureMatCBP10RpMaterialPv") {
    using CtorFn = void* (*)(void*, int, int);
    using CopyFn = void* (*)(void*, const void*, int, int);
    using MarkFn = void* (*)(void*, void*);
    using MatFn = void* (*)(void*, void*);
    CtorFn oCtor, rCtor; CopyFn oCopy, rCopy; MarkFn oMark, rMark;
    MatFn oAlpha, rAlpha, oTex, rTex;
    bool haveCtor = c.pair("_ZL29RpGeometry2dEffectConstructorPvii",
                           oCtor, rCtor);
    bool haveCopy = c.pair("_ZL22RpGeometry2dEffectCopyPvPKvii", oCopy,
                           rCopy);
    if (haveCtor || haveCopy) {
        // Slot plugin di geometry+offset; offset harus sama dua sisi.
        // Bila simbol tak ter-resolve di salah satu sisi, klaim ctor/
        // copy gugur (jangan panggil dengan offset sampah).
        G off = gpair(c, "g2dEffectPluginOffset", 4);
        if (gok(off)) {
            gput<int32_t>(off, 0, 0x40);
            alignas(16) char geomO[256], geomR[256];
            std::memset(geomO, 0xA5, sizeof geomO);
            std::memset(geomR, 0xA5, sizeof geomR);
            if (haveCtor) {
                c.check(oCtor(geomO, 0, 0) == geomO, "2dCtor ret orig");
                c.check(rCtor(geomR, 0, 0) == geomR, "2dCtor ret rev");
                c.expectMem(geomO, geomR, sizeof geomO, "2dCtor geom");
            }
            if (haveCopy) {
                alignas(16) char src[256];
                std::memset(src, 0x5A, sizeof src);
                c.check(oCopy(geomO, src, 0, 0) == geomO, "2dCopy ret");
                c.check(rCopy(geomR, src, 0, 0) == geomR, "2dCopy ret");
                c.expectMem(geomO, geomR, sizeof geomO, "2dCopy geom");
            }
        }
    }
    if (c.pair("_Z14MarkerAtomicCBP8RpAtomicPv", oMark, rMark)) {
        alignas(16) char atomic[64] = {};
        void* outO = nullptr; void* outR = nullptr;
        c.check(oMark(atomic, &outO) == atomic && outO == atomic,
                "MarkerAtomicCB orig");
        c.check(rMark(atomic, &outR) == atomic && outR == atomic,
                "MarkerAtomicCB rev");
    }
    if (c.pair("_ZL18SetMaterialAlphaCBP10RpMaterialPv", oAlpha, rAlpha)) {
        alignas(16) char matO[64], matR[64];
        std::memset(matO, 0, sizeof matO);
        std::memset(matR, 0, sizeof matR);
        void* data = (void*)(uintptr_t)0xAB;
        c.check(oAlpha(matO, data) == matO, "SetMaterialAlpha ret");
        c.check(rAlpha(matR, data) == matR, "SetMaterialAlpha ret");
        c.expectMem(matO, matR, sizeof matO, "SetMaterialAlpha mat");
    }
    if (c.pair("_ZL15SetTextureMatCBP10RpMaterialPv", oTex, rTex)) {
        // material.texture@+0x00 null -> RpMaterialSetTexture hanya
        // refCount++ texture baru + pasang pointer. Buffer texture
        // di-snapshot/restore antar sisi (offset refCount tak ditebak).
        alignas(16) char matO[64] = {}, matR[64] = {}, tex[256] = {};
        char texSaved[sizeof tex];
        std::memcpy(texSaved, tex, sizeof tex);
        c.check(oTex(matO, tex) == matO, "SetTextureMat ret orig");
        char texAfterO[sizeof tex];
        std::memcpy(texAfterO, tex, sizeof tex);
        std::memcpy(tex, texSaved, sizeof tex);
        c.check(rTex(matR, tex) == matR, "SetTextureMat ret rev");
        c.expectMem(matO, matR, sizeof matO, "SetTextureMat mat");
        c.expectMem(texAfterO, tex, sizeof tex, "SetTextureMat tex");
    }
}

// --- CalcScreenCoors ---------------------------------------------------
DT_TEST(ws01, calc_screen,
        "_Z15CalcScreenCoorsRK7CVectorPS_PfS3_",
        "_Z15CalcScreenCoorsRK7CVectorPS_") {
    using Calc4 = bool (*)(const float*, float*, float*, float*);
    using Calc2 = bool (*)(const float*, float*);
    Calc4 o4, r4; Calc2 o2, r2;
    if (!c.pair("_Z15CalcScreenCoorsRK7CVectorPS_PfS3_", o4, r4)) return;
    if (!c.pair("_Z15CalcScreenCoorsRK7CVectorPS_", o2, r2)) return;
    // TheCamera.m_viewMatrix @ +0xA10 (CMatrix 0x50: basis+pos).
    // Seed identitas; RsGlobal.maximumWidth/Height @ +0x08/+0x0C.
    G cam = gpair(c, "TheCamera", 0xA60);
    G rs = gpair(c, "RsGlobal", 0x10);
    G fov = gpair(c, "_ZN5CDraw7ms_fFOVE", 4);
    if (!gok(cam) || !gok(rs) || !gok(fov)) return;
    auto seedCam = [&](float tx, float ty, float tz) {
        gzero(cam);
        for (void* base : {cam.o, cam.r}) {
            float* m = (float*)((char*)base + 0xA10);
            m[0] = 1; m[5] = 1; m[10] = 1;      // xx yy zz
            m[12] = tx; m[13] = ty; m[14] = tz; // pos
        }
        gput<int32_t>(rs, 0x08, 1920);
        gput<int32_t>(rs, 0x0C, 1080);
        gput<float>(fov, 0, 45.0f);
    };
    const float pts[][3] = {{0, 10, 0}, {5, 20, 2}, {-3, 8, -1},
                            {0, -10, 0}, {0, 0.5f, 0}, {100, 200, 50}};
    for (auto& p : pts) {
        seedCam(0, 0, 0);
        float outO[3] = {}, outR[3] = {}, sxO = 0, syO = 0, sxR = 0,
              syR = 0;
        bool bo = o4(p, outO, &sxO, &syO);
        bool br = r4(p, outR, &sxR, &syR);
        c.check(bo == br, "CalcScreenCoors4 bool");
        c.expectMem(outO, outR, 12, "CalcScreenCoors4 out");
        c.expectF32(sxO, sxR, "CalcScreenCoors4 scaleX");
        c.expectF32(syO, syR, "CalcScreenCoors4 scaleY");
        float o2v[3] = {}, r2v[3] = {};
        c.check(o2(p, o2v) == r2(p, r2v), "CalcScreenCoors2 bool");
        c.expectMem(o2v, r2v, 12, "CalcScreenCoors2 out");
    }
    // Kamera bergeser + alias pScaleX==pScaleY.
    seedCam(10, -5, 3);
    const float p[3] = {12, 30, 4};
    float outO[3] = {}, outR[3] = {}, sO = 0, sR = 0;
    c.check(o4(p, outO, &sO, &sO) == r4(p, outR, &sR, &sR),
            "CalcScreenCoors alias bool");
    c.expectMem(outO, outR, 12, "CalcScreenCoors alias out");
    c.expectF32(sO, sR, "CalcScreenCoors alias scale");
}

} // namespace wave17_wa01_streaming

// ==================================================================
// worldaudio/04-world-shadows-weather: 41 bisa-langsung
// (50 parsial di .md TIDAK masuk). TempVertexBuffer/gp*Tex
// global original bersama; static kelas di-seed kedua sisi.
// ==================================================================
namespace wave17_wa04_shadows_weather {

namespace {

struct Vec3 { float x, y, z; };

template <typename T> void put(void* base, size_t off, T v) {
    *reinterpret_cast<T*>(static_cast<uint8_t*>(base) + off) = v;
}
template <typename T> T get(const void* base, size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8_t*>(base) + off);
}

// Pasangan statics orig/rev dengan ukuran sama.
struct GPair {
    uint8_t* o = nullptr;
    uint8_t* r = nullptr;
    size_t n = 0;
    bool ok() const { return o && r; }
};
bool pairStat(dt::Ctx& c, const char* mangled, size_t n, GPair& g) {
    g.o = c.orig<uint8_t*>(mangled);
    g.r = c.rev<uint8_t*>(mangled);
    g.n = n;
    if (!g.ok()) c.check(false, mangled);
    return g.ok();
}
void seedBoth(GPair& g, const void* bytes) {
    if (!g.ok()) return;
    std::memcpy(g.o, bytes, g.n);
    std::memcpy(g.r, bytes, g.n);
}
void seedBothFill(GPair& g, uint8_t v) {
    if (!g.ok()) return;
    std::memset(g.o, v, g.n);
    std::memset(g.r, v, g.n);
}
template <typename T> void putBoth(GPair& g, size_t off, T v) {
    if (!g.ok()) return;
    put<T>(g.o, off, v);
    put<T>(g.r, off, v);
}
void cmpBoth(dt::Ctx& c, GPair& g, const char* what) {
    if (g.ok()) c.expectMem(g.o, g.r, g.n, what);
}

// Pola sentinel deterministik (lane float besar agar tidak lolos
// toleransi expectMem bila tertimpa sebagian).
std::vector<uint8_t> pattern(size_t n, uint32_t seed = 0x40490FDB) {
    std::vector<uint8_t> b(n);
    for (size_t i = 0; i + 4 <= n; i += 4) {
        uint32_t w = seed + static_cast<uint32_t>(i * 2654435761u);
        std::memcpy(b.data() + i, &w, 4);
    }
    return b;
}

bool seedTimerMs(dt::Ctx& c, uint32_t ms) {
    GPair g;
    if (!pairStat(c, "_ZN6CTimer22m_snTimeInMillisecondsE", 4, g))
        return false;
    putBoth<uint32_t>(g, 0, ms);
    return true;
}

} // namespace

// ------------------------------------------------------------------
// Bare-ret / kosong: CPlaneBanner x4, CPlaneBanners x4,
// CShadows::StoreShadowForTree, CShadows::PrintDebugPoly,
// CWeather::AddHeatHaze, CWeather::AddStreamAfterRain (12 simbol).
// Sentinel instance tidak boleh berubah; argumen tidak di-deref.
// ------------------------------------------------------------------
DT_TEST(worldaudio, wa04_empty_noops,
        "_ZN12CPlaneBanner4InitEv",
        "_ZN12CPlaneBanner6RenderEv",
        "_ZN12CPlaneBanner6UpdateEv",
        "_ZN12CPlaneBanner13RegisterPointE7CVector",
        "_ZN13CPlaneBanners4InitEv",
        "_ZN13CPlaneBanners6RenderEv",
        "_ZN13CPlaneBanners6UpdateEv",
        "_ZN13CPlaneBanners13RegisterPointE7CVectorj",
        "_ZN8CShadows18StoreShadowForTreeEP7CEntity",
        "_ZN8CShadows14PrintDebugPolyEP7CVectorS1_S1_",
        "_ZN8CWeather11AddHeatHazeEv",
        "_ZN8CWeather18AddStreamAfterRainEv") {
    using ThisFn = void (*)(void*);
    using ThisVecFn = void (*)(void*, Vec3);
    using VecFn = void (*)(Vec3);
    using VecIdxFn = void (*)(Vec3, uint32_t);
    using PtrFn = void (*)(void*);
    using Ptr3Fn = void (*)(Vec3*, Vec3*, Vec3*);
    using VoidFn = void (*)();
    ThisFn oB[3], rB[3];
    const char* kBanner[3] = {"_ZN12CPlaneBanner4InitEv",
                              "_ZN12CPlaneBanner6RenderEv",
                              "_ZN12CPlaneBanner6UpdateEv"};
    for (int i = 0; i < 3; ++i)
        if (!c.pair(kBanner[i], oB[i], rB[i])) return;
    ThisVecFn oBR, rBR;
    if (!c.pair("_ZN12CPlaneBanner13RegisterPointE7CVector", oBR, rBR))
        return;
    VoidFn oS[3], rS[3];
    const char* kBanners[3] = {"_ZN13CPlaneBanners4InitEv",
                               "_ZN13CPlaneBanners6RenderEv",
                               "_ZN13CPlaneBanners6UpdateEv"};
    for (int i = 0; i < 3; ++i)
        if (!c.pair(kBanners[i], oS[i], rS[i])) return;
    VecIdxFn oSR, rSR;
    if (!c.pair("_ZN13CPlaneBanners13RegisterPointE7CVectorj", oSR, rSR))
        return;
    PtrFn oTree, rTree;
    if (!c.pair("_ZN8CShadows18StoreShadowForTreeEP7CEntity", oTree,
                rTree))
        return;
    Ptr3Fn oDbg, rDbg;
    if (!c.pair("_ZN8CShadows14PrintDebugPolyEP7CVectorS1_S1_", oDbg,
                rDbg))
        return;
    VoidFn oHeat, rHeat, oStream, rStream;
    if (!c.pair("_ZN8CWeather11AddHeatHazeEv", oHeat, rHeat)) return;
    if (!c.pair("_ZN8CWeather18AddStreamAfterRainEv", oStream, rStream))
        return;

    for (int iter = 0; iter < 50; ++iter) {
        auto sent = pattern(0x60, 0x3F800000u + iter);
        uint8_t a[0x60], b[0x60];
        std::memcpy(a, sent.data(), 0x60);
        std::memcpy(b, sent.data(), 0x60);
        Vec3 p{c.frand(-3000, 3000), c.frand(-3000, 3000),
               c.frand(-100, 1000)};
        for (int i = 0; i < 3; ++i) { oB[i](a); rB[i](b); }
        oBR(a, p); rBR(b, p);
        c.expectMem(a, b, 0x60, "CPlaneBanner sentinel");
        c.expectMem(a, sent.data(), 0x60, "CPlaneBanner unchanged");
        for (int i = 0; i < 3; ++i) { oS[i](); rS[i](); }
        oSR(p, static_cast<uint32_t>(iter)); // indeks liar: diabaikan
        rSR(p, static_cast<uint32_t>(iter));
        oTree(nullptr); rTree(nullptr);
        oTree(a); rTree(b);
        Vec3 v1 = p, v2 = p, v3 = p;
        oDbg(&v1, &v2, &v3); rDbg(&v1, &v2, &v3);
        oHeat(); rHeat(); oStream(); rStream();
    }
}

// ------------------------------------------------------------------
// CPlaneTrail::Init/RegisterPoint + CPlaneTrails::Init/RegisterPoint.
// Instance 0x100 (aPoints @0, aTimeWhenAdded @0xC0); timer dua sisi.
// ------------------------------------------------------------------
DT_TEST(worldaudio, wa04_plane_trail_state,
        "_ZN11CPlaneTrail4InitEv",
        "_ZN11CPlaneTrail13RegisterPointE7CVector",
        "_ZN12CPlaneTrails4InitEv",
        "_ZN12CPlaneTrails13RegisterPointE7CVectorj") {
    using ThisFn = void (*)(void*);
    using ThisVecFn = void (*)(void*, Vec3);
    using VoidFn = void (*)();
    using VecIdxFn = void (*)(Vec3, uint32_t);
    ThisFn oInit, rInit;
    ThisVecFn oReg, rReg;
    VoidFn oTInit, rTInit;
    VecIdxFn oTReg, rTReg;
    if (!c.pair("_ZN11CPlaneTrail4InitEv", oInit, rInit)) return;
    if (!c.pair("_ZN11CPlaneTrail13RegisterPointE7CVector", oReg, rReg))
        return;
    if (!c.pair("_ZN12CPlaneTrails4InitEv", oTInit, rTInit)) return;
    if (!c.pair("_ZN12CPlaneTrails13RegisterPointE7CVectorj", oTReg,
                rTReg))
        return;

    auto sent = pattern(0x100);
    uint8_t a[0x100], b[0x100];
    std::memcpy(a, sent.data(), 0x100);
    std::memcpy(b, sent.data(), 0x100);
    oInit(a); rInit(b);
    c.expectMem(a, b, 0x100, "CPlaneTrail::Init");
    // aPoints basi, hanya aTimeWhenAdded nol.
    c.expectMem(a, sent.data(), 0xC0, "CPlaneTrail::Init points stale");

    // Urutan: isi, ganti di tempat (<2001ms, timestamp tak refresh),
    // geser (>=2001ms), wrap timer.
    const uint32_t times[] = {10000, 10500, 11999, 12000, 12001,
                              0xFFFFFFF0u, 5u, 5000u};
    for (uint32_t t : times) {
        if (!seedTimerMs(c, t)) return;
        Vec3 p{c.frand(-3000, 3000), c.frand(-3000, 3000),
               c.frand(0, 800)};
        oReg(a, p); rReg(b, p);
        c.expectMem(a, b, 0x100, "CPlaneTrail::RegisterPoint");
    }

    GPair arr;
    if (!pairStat(c, "_ZN12CPlaneTrails6aArrayE", 3 * 0x100, arr))
        return;
    auto sentArr = pattern(3 * 0x100, 0x40000000u);
    seedBoth(arr, sentArr.data());
    oTInit(); rTInit();
    cmpBoth(c, arr, "CPlaneTrails::Init");
    for (uint32_t trail = 0; trail < 3; ++trail) {
        if (!seedTimerMs(c, 20000 + trail * 3000)) return;
        Vec3 p{100.f * trail, -50.f * trail, 550.f};
        oTReg(p, trail); rTReg(p, trail);
        cmpBoth(c, arr, "CPlaneTrails::RegisterPoint");
    }
}

// ------------------------------------------------------------------
// CWeather::ForceWeather/ForceWeatherNow/ReleaseWeather (readback
// statics dua sisi) + UpdateInTunnelness (flags/kamera/timeStep).
// ------------------------------------------------------------------
DT_TEST(worldaudio, wa04_weather_force_tunnel,
        "_ZN8CWeather12ForceWeatherEs",
        "_ZN8CWeather15ForceWeatherNowEs",
        "_ZN8CWeather14ReleaseWeatherEv",
        "_ZN8CWeather18UpdateInTunnelnessEv") {
    using ShortFn = void (*)(int16_t);
    using VoidFn = void (*)();
    ShortFn oForce, rForce, oNow, rNow;
    VoidFn oRel, rRel, oTun, rTun;
    if (!c.pair("_ZN8CWeather12ForceWeatherEs", oForce, rForce)) return;
    if (!c.pair("_ZN8CWeather15ForceWeatherNowEs", oNow, rNow)) return;
    if (!c.pair("_ZN8CWeather14ReleaseWeatherEv", oRel, rRel)) return;
    if (!c.pair("_ZN8CWeather18UpdateInTunnelnessEv", oTun, rTun))
        return;

    GPair forced, oldT, newT, tunnel;
    if (!pairStat(c, "_ZN8CWeather17ForcedWeatherTypeE", 2, forced) ||
        !pairStat(c, "_ZN8CWeather14OldWeatherTypeE", 2, oldT) ||
        !pairStat(c, "_ZN8CWeather14NewWeatherTypeE", 2, newT) ||
        !pairStat(c, "_ZN8CWeather12InTunnelnessE", 4, tunnel))
        return;
    auto cmpWeather = [&](const char* what) {
        cmpBoth(c, forced, what);
        cmpBoth(c, oldT, what);
        cmpBoth(c, newT, what);
    };
    for (int16_t t : {-32768, -2, -1, 0, 1, 8, 16, 19, 22, 32767}) {
        putBoth<int16_t>(forced, 0, 1234);
        putBoth<int16_t>(oldT, 0, 5);
        putBoth<int16_t>(newT, 0, 6);
        oForce(t); rForce(t);
        cmpWeather("ForceWeather");
        oNow(t); rNow(t);
        cmpWeather("ForceWeatherNow");
        oRel(); rRel();
        cmpWeather("ReleaseWeather");
    }

    GPair flags, step;
    if (!pairStat(c, "_ZN10CCullZones19CurrentFlags_CameraE", 8, flags) ||
        !pairStat(c, "_ZN6CTimer12ms_fTimeStepE", 4, step))
        return;
    uint8_t* camO = c.orig<uint8_t*>("TheCamera");
    uint8_t* camR = c.rev<uint8_t*>("TheCamera");
    if (!camO || !camR) { c.check(false, "TheCamera"); return; }
    // Kamera: matrix null (@0x18), posisi @0x08, heading @0x14.
    auto seedCam = [&](Vec3 pos, float heading) {
        for (uint8_t* cam : {camO, camR}) {
            std::memset(cam, 0, 0x20);
            put<Vec3>(cam, 0x08, pos);
            put<float>(cam, 0x14, heading);
        }
    };
    for (float heading : {0.f, 0.7f, -2.1f, 3.14159f}) {
        for (uint8_t flag : {0x00, 0x20, 0xFF}) {
            seedBothFill(flags, 0);
            putBoth<uint8_t>(flags, 1, flag);
            putBoth<float>(step, 0, 1.0f);
            putBoth<float>(tunnel, 0, 0.5f);
            seedCam({85.f, -1020.f, 10.f}, heading); // dekat TunnelEnd1
            oTun(); rTun();
            cmpBoth(c, tunnel, "UpdateInTunnelness");
        }
    }
}

// ------------------------------------------------------------------
// CShadows::AddPermanentShadow + StoreShadowToBeRendered x2.
// Tabel 48 slot x 0x40 dua sisi; pTex = fake texture yang sama.
// ------------------------------------------------------------------
DT_TEST(worldaudio, wa04_shadows_store,
        "_ZN8CShadows18AddPermanentShadowEhP9RwTextureP7CVectorffffshhhfjf",
        "_ZN8CShadows23StoreShadowToBeRenderedEhP7CVectorffffshhh",
        "_ZN8CShadows23StoreShadowToBeRenderedEhP9RwTextureP7CVectorffffshhhfbfP15CRealTimeShadowb") {
    using AddFn = void (*)(uint8_t, void*, Vec3*, float, float, float,
                           float, int16_t, uint8_t, uint8_t, uint8_t,
                           float, uint32_t, float);
    using Store1Fn = void (*)(uint8_t, Vec3*, float, float, float, float,
                              int16_t, uint8_t, uint8_t, uint8_t);
    using Store2Fn = void (*)(uint8_t, void*, Vec3*, float, float, float,
                              float, int16_t, uint8_t, uint8_t, uint8_t,
                              float, bool, float, void*, bool);
    AddFn oAdd, rAdd;
    Store1Fn oS1, rS1;
    Store2Fn oS2, rS2;
    if (!c.pair("_ZN8CShadows18AddPermanentShadowEhP9RwTextureP7CVectorffffshhhfjf",
                oAdd, rAdd))
        return;
    if (!c.pair("_ZN8CShadows23StoreShadowToBeRenderedEhP7CVectorffffshhh",
                oS1, rS1))
        return;
    if (!c.pair("_ZN8CShadows23StoreShadowToBeRenderedEhP9RwTextureP7CVectorffffshhhfbfP15CRealTimeShadowb",
                oS2, rS2))
        return;

    GPair perm, stored, count;
    if (!pairStat(c, "_ZN8CShadows17aPermanentShadowsE", 48 * 0x40,
                  perm) ||
        !pairStat(c, "_ZN8CShadows15asShadowsStoredE", 48 * 0x40,
                  stored) ||
        !pairStat(c, "_ZN8CShadows25ShadowsStoredToBeRenderedE", 2,
                  count))
        return;
    alignas(16) static uint8_t fakeTex[0x80];
    alignas(16) static uint8_t fakeRaster[0x40];
    std::memset(fakeTex, 0, sizeof fakeTex);
    std::memset(fakeRaster, 0, sizeof fakeRaster);
    put<void*>(fakeTex, 0x00, fakeRaster);
    put<int32_t>(fakeTex, 0x64, 1000000); // refCount
    // gp*Tex shared original: seed sekali untuk dua sisi.
    for (const char* name :
         {"gpShadowCarTex", "gpShadowPedTex", "gpShadowExplosionTex",
          "gpShadowHeliTex", "gpShadowHeadLightsTex", "gpBloodPoolTex"})
        if (void** slot = c.orig<void**>(name)) *slot = fakeTex;

    if (!seedTimerMs(c, 777000)) return;
    Vec3 pos{10.f, -20.f, 3.f};
    // Slot kosong pertama.
    seedBothFill(perm, 0);
    oAdd(4, fakeTex, &pos, 1, 2, 3, 4, 200, 10, 20, 30, 1.5f, 5000,
         2.0f);
    rAdd(4, fakeTex, &pos, 1, 2, 3, 4, 200, 10, 20, 30, 1.5f, 5000,
         2.0f);
    cmpBoth(c, perm, "AddPermanentShadow empty slot");
    // Tabel penuh, kandidat kecil tertua menang.
    seedBothFill(perm, 0);
    for (int i = 0; i < 48; ++i) {
        putBoth<uint8_t>(perm, i * 0x40 + 0x3A, 1);      // Type
        putBoth<float>(perm, i * 0x40 + 0x0C, 2.0f);     // ForwardX besar
        putBoth<uint32_t>(perm, i * 0x40 + 0x24, 1000 + i);
    }
    putBoth<float>(perm, 7 * 0x40 + 0x0C, 0.1f); // slot 7 kecil
    putBoth<float>(perm, 7 * 0x40 + 0x14, 0.1f);
    putBoth<uint32_t>(perm, 7 * 0x40 + 0x24, 50); // tertua
    oAdd(8, fakeTex, &pos, 0, 0, 0, 0, 100, 1, 2, 3, 1, 100, 1);
    rAdd(8, fakeTex, &pos, 0, 0, 0, 0, 100, 1, 2, 3, 1, 100, 1);
    cmpBoth(c, perm, "AddPermanentShadow full candidate");
    // Tabel penuh tanpa kandidat: quirk slot = aPermanentShadows[47].Type.
    seedBothFill(perm, 0);
    for (int i = 0; i < 48; ++i) {
        putBoth<uint8_t>(perm, i * 0x40 + 0x3A, 1);
        putBoth<float>(perm, i * 0x40 + 0x0C, 2.0f);
    }
    oAdd(6, fakeTex, &pos, 0, 0, 0, 0, 100, 1, 2, 3, 1, 100, 1);
    rAdd(6, fakeTex, &pos, 0, 0, 0, 0, 100, 1, 2, 3, 1, 100, 1);
    cmpBoth(c, perm, "AddPermanentShadow full quirk");

    // StoreShadowToBeRendered: semua type + batas tabel.
    for (uint8_t type : {0, 1, 2, 3, 4, 5, 6, 7, 255}) {
        auto sent = pattern(48 * 0x40, 0x3F000000u);
        seedBoth(stored, sent.data());
        putBoth<uint16_t>(count, 0, 0);
        oS1(type, &pos, 1, 2, 3, 4, 180, 9, 8, 7);
        // Counter/tabel sisi orig sudah berubah; seed ulang untuk rev
        // lalu bandingkan hasil akhir dua sisi.
        std::vector<uint8_t> snapO(stored.o, stored.o + stored.n);
        uint16_t cntO = get<uint16_t>(count.o, 0);
        seedBoth(stored, sent.data());
        putBoth<uint16_t>(count, 0, 0);
        rS1(type, &pos, 1, 2, 3, 4, 180, 9, 8, 7);
        c.expectMem(snapO.data(), stored.r, stored.n,
                    "StoreShadowToBeRendered type");
        c.expectEq(cntO, get<uint16_t>(count.r, 0),
                   "StoreShadowToBeRendered count");
    }
    for (uint16_t cnt : {47, 48, 100}) {
        auto sent = pattern(48 * 0x40, 0x3E000000u);
        seedBoth(stored, sent.data());
        putBoth<uint16_t>(count, 0, cnt);
        oS2(3, fakeTex, &pos, 1, 2, 3, 4, 90, 1, 2, 3, 2.5f, true,
            4.0f, nullptr, true);
        std::vector<uint8_t> snapO(stored.o, stored.o + stored.n);
        uint16_t cntO = get<uint16_t>(count.o, 0);
        seedBoth(stored, sent.data());
        putBoth<uint16_t>(count, 0, cnt);
        rS2(3, fakeTex, &pos, 1, 2, 3, 4, 90, 1, 2, 3, 2.5f, true,
            4.0f, nullptr, true);
        c.expectMem(snapO.data(), stored.r, stored.n,
                    "StoreShadowToBeRendered tex");
        c.expectEq(cntO, get<uint16_t>(count.r, 0),
                   "StoreShadowToBeRendered tex count");
    }
}

// ------------------------------------------------------------------
// CStaticShadow::Free, CShadowCamera ctor/getter/RasterBlur,
// CRealTimeShadow ctor/GetShadowCamera, CRealTimeShadowManager
// ctor/CamDistComp/ReturnRealTimeShadow (13 simbol).
// ------------------------------------------------------------------
DT_TEST(worldaudio, wa04_ctor_getters_free,
        "_ZN13CStaticShadow4FreeEv",
        "_ZN13CShadowCameraC1Ev",
        "_ZN13CShadowCameraC2Ev",
        "_ZN13CShadowCamera17GetRwRenderRasterEv",
        "_ZN13CShadowCamera18GetRwRenderTextureEv",
        "_ZN13CShadowCamera10RasterBlurEP8RwRasteri",
        "_ZN15CRealTimeShadowC1Ev",
        "_ZN15CRealTimeShadowC2Ev",
        "_ZN15CRealTimeShadow15GetShadowCameraEv",
        "_ZN22CRealTimeShadowManagerC1Ev",
        "_ZN22CRealTimeShadowManagerC2Ev",
        "_ZN22CRealTimeShadowManager11CamDistCompEPKvS1_",
        "_ZN22CRealTimeShadowManager20ReturnRealTimeShadowEP15CRealTimeShadow") {
    using ThisFn = void (*)(void*);
    using PtrThisFn = void* (*)(void*);
    using BlurFn = void* (*)(void*, void*, int32_t);
    using CmpFn = int32_t (*)(const void*, const void*);
    using RetFn = void (*)(void*, void*);

    // --- CStaticShadow::Free: rantai bunch ternormalisasi ---
    {
        ThisFn oFree, rFree;
        if (!c.pair("_ZN13CStaticShadow4FreeEv", oFree, rFree)) return;
        GPair empty;
        if (!pairStat(c, "_ZN8CShadows15pEmptyBunchListE", 8, empty))
            return;
        // Bunch 0x70, pNext @0x58. Rantai sisi A: 0->1->2, head lama 3.
        alignas(16) static uint8_t bunchA[4][0x70], bunchB[4][0x70];
        auto setup = [](uint8_t (*bunch)[0x70], uint8_t* inst) {
            std::memset(bunch, 0xA5, 4 * 0x70);
            put<void*>(bunch[0], 0x58, bunch[1]);
            put<void*>(bunch[1], 0x58, bunch[2]);
            put<void*>(bunch[2], 0x58, nullptr);
            put<void*>(bunch[3], 0x58, nullptr);
            auto sent = pattern(0x50, 0x41000000u);
            std::memcpy(inst, sent.data(), 0x50);
            put<uint64_t>(inst, 0x00, 0x1122334455667788ull); // ID
            put<void*>(inst, 0x08, bunch[0]);                 // pFirstBunch
        };
        uint8_t instA[0x50], instB[0x50];
        setup(bunchA, instA);
        setup(bunchB, instB);
        put<void*>(empty.o, 0, bunchA[3]);
        put<void*>(empty.r, 0, bunchB[3]);
        oFree(instA); rFree(instB);
        c.expectEq(get<uint64_t>(instA, 0), uint64_t{0}, "Free ID");
        c.expectEq(get<uint64_t>(instB, 0), uint64_t{0}, "Free ID rev");
        c.check(get<void*>(instA, 8) == nullptr &&
                    get<void*>(instB, 8) == nullptr,
                "Free pFirstBunch null");
        // Field lain basi: bandingkan di luar ID/pFirstBunch.
        c.expectMem(instA + 0x10, instB + 0x10, 0x40, "Free stale fields");
        // Urutan rantai: head=0, 0->1, 1->2, 2->3 (head lama).
        c.check(get<void*>(empty.o, 0) == bunchA[0] &&
                    get<void*>(empty.r, 0) == bunchB[0],
                "Free head");
        c.check(get<void*>(bunchA[2], 0x58) == bunchA[3] &&
                    get<void*>(bunchB[2], 0x58) == bunchB[3],
                "Free tail splice");
        // Null: hanya ID/pFirstBunch dibersihkan, head tak berubah.
        setup(bunchA, instA);
        setup(bunchB, instB);
        put<void*>(instA, 8, nullptr);
        put<void*>(instB, 8, nullptr);
        put<void*>(empty.o, 0, bunchA[3]);
        put<void*>(empty.r, 0, bunchB[3]);
        oFree(instA); rFree(instB);
        c.check(get<void*>(empty.o, 0) == bunchA[3] &&
                    get<void*>(empty.r, 0) == bunchB[3],
                "Free null head unchanged");
    }

    // --- CShadowCamera ctor/getter/RasterBlur ---
    {
        const char* kCtor[2] = {"_ZN13CShadowCameraC1Ev",
                                "_ZN13CShadowCameraC2Ev"};
        for (const char* name : kCtor) {
            ThisFn o, r;
            if (!c.pair(name, o, r)) return;
            auto sent = pattern(0x10);
            uint8_t a[0x10], b[0x10];
            std::memcpy(a, sent.data(), 0x10);
            std::memcpy(b, sent.data(), 0x10);
            o(a); r(b);
            c.expectMem(a, b, 0x10, "CShadowCamera ctor");
        }
        PtrThisFn oGR, rGR, oGT, rGT;
        BlurFn oBlur, rBlur;
        if (!c.pair("_ZN13CShadowCamera17GetRwRenderRasterEv", oGR, rGR) ||
            !c.pair("_ZN13CShadowCamera18GetRwRenderTextureEv", oGT,
                    rGT) ||
            !c.pair("_ZN13CShadowCamera10RasterBlurEP8RwRasteri", oBlur,
                    rBlur))
            return;
        alignas(16) static uint8_t fakeCam[0x100], fakeRaster[0x40],
            fakeTex[0x80];
        std::memset(fakeCam, 0, sizeof fakeCam);
        put<void*>(fakeCam, 0x80, fakeRaster); // camera raster
        uint8_t self[0x10] = {};
        put<void*>(self, 0x00, fakeCam);
        put<void*>(self, 0x08, fakeTex);
        c.check(oGR(self) == fakeRaster && rGR(self) == fakeRaster,
                "GetRwRenderRaster");
        c.check(oGT(self) == fakeTex && rGT(self) == fakeTex,
                "GetRwRenderTexture");
        c.check(oBlur(self, fakeRaster, 3) == fakeRaster &&
                    rBlur(self, fakeRaster, 3) == fakeRaster,
                "RasterBlur with camera");
        uint8_t selfNull[0x10] = {};
        c.check(oBlur(selfNull, fakeRaster, 3) == nullptr &&
                    rBlur(selfNull, fakeRaster, 3) == nullptr,
                "RasterBlur null camera");
    }

    // --- CRealTimeShadow ctor/GetShadowCamera ---
    {
        const char* kCtor[2] = {"_ZN15CRealTimeShadowC1Ev",
                                "_ZN15CRealTimeShadowC2Ev"};
        for (const char* name : kCtor) {
            ThisFn o, r;
            if (!c.pair(name, o, r)) return;
            auto sent = pattern(0x50, 0x42000000u);
            uint8_t a[0x50], b[0x50];
            std::memcpy(a, sent.data(), 0x50);
            std::memcpy(b, sent.data(), 0x50);
            o(a); r(b);
            // Hanya field terdefinisi; sphere @0x30.. tak disentuh.
            for (size_t off : {0x00, 0x08, 0x10, 0x18, 0x1C, 0x20, 0x24,
                               0x28})
                c.expectMem(a + off, b + off, off == 0x08 ? 2 : 4,
                            "CRealTimeShadow ctor field");
            c.expectMem(a + 0x30, sent.data() + 0x30, 0x20,
                        "CRealTimeShadow spheres untouched");
        }
        PtrThisFn o, r;
        if (!c.pair("_ZN15CRealTimeShadow15GetShadowCameraEv", o, r))
            return;
        uint8_t self[0x50] = {};
        alignas(16) static uint8_t fakeShadowCam[0x10];
        put<void*>(self, 0x10, fakeShadowCam);
        c.check(o(self) == fakeShadowCam && r(self) == fakeShadowCam,
                "GetShadowCamera");
    }

    // --- CRealTimeShadowManager ctor/CamDistComp/Return ---
    {
        const char* kCtor[2] = {"_ZN22CRealTimeShadowManagerC1Ev",
                                "_ZN22CRealTimeShadowManagerC2Ev"};
        for (const char* name : kCtor) {
            ThisFn o, r;
            if (!c.pair(name, o, r)) return;
            auto sent = pattern(0x170, 0x43000000u);
            std::vector<uint8_t> a(0x170), b(0x170);
            std::memcpy(a.data(), sent.data(), 0x170);
            std::memcpy(b.data(), sent.data(), 0x170);
            o(a.data()); r(b.data());
            c.expectMem(a.data(), b.data(), 0x170,
                        "CRealTimeShadowManager ctor");
        }
        CmpFn oCmp, rCmp;
        if (!c.pair("_ZN22CRealTimeShadowManager11CamDistCompEPKvS1_",
                    oCmp, rCmp))
            return;
        uint8_t* camO = c.orig<uint8_t*>("TheCamera");
        uint8_t* camR = c.rev<uint8_t*>("TheCamera");
        if (!camO || !camR) { c.check(false, "TheCamera"); return; }
        for (uint8_t* cam : {camO, camR}) {
            std::memset(cam, 0, 0x20);
            put<Vec3>(cam, 0x08, {0.f, 0.f, 0.f});
        }
        alignas(16) static uint8_t physA[0x200], physB[0x200];
        alignas(16) static uint8_t shA[0x50], shB[0x50];
        auto setupPhys = [](uint8_t* phys, uint8_t* sh, Vec3 pos) {
            std::memset(phys, 0, 0x200);
            std::memset(sh, 0, 0x50);
            put<Vec3>(phys, 0x08, pos); // matrix null @0x18
            put<void*>(sh, 0x00, phys); // m_pPhysical
        };
        struct Case { bool aNull, bNull; Vec3 pa, pb; };
        const Case cases[] = {
            {true, true, {}, {}},
            {true, false, {}, {10, 0, 0}},
            {false, true, {10, 0, 0}, {}},
            {false, false, {3, 4, 0}, {10, 0, 0}},  // A lebih dekat
            {false, false, {10, 0, 0}, {3, 4, 0}},  // B lebih dekat
            {false, false, {5, 0, 0}, {-5, 0, 0}},  // sama jauh
        };
        for (const Case& cs : cases) {
            setupPhys(physA, shA, cs.pa);
            setupPhys(physB, shB, cs.pb);
            if (cs.aNull) put<void*>(shA, 0, nullptr);
            if (cs.bNull) put<void*>(shB, 0, nullptr);
            void* pa = shA;
            void* pb = shB;
            c.expectEq(oCmp(&pa, &pb), rCmp(&pa, &pb), "CamDistComp");
        }
        RetFn oRet, rRet;
        if (!c.pair("_ZN22CRealTimeShadowManager20ReturnRealTimeShadowEP15CRealTimeShadow",
                    oRet, rRet))
            return;
        for (uint8_t init : {0, 1}) {
            alignas(16) static uint8_t mgr[0x170];
            std::memset(mgr, 0, sizeof mgr);
            mgr[0] = init;
            setupPhys(physA, shA, {1, 2, 3});
            put<void*>(physA, 0x190, shA); // m_pRealTimeShadow
            // Dua sisi memakai objek yang sama bergantian: reset
            // di antara pemanggilan, hasil akhir harus sama.
            oRet(mgr, shA);
            bool oCleared = get<void*>(physA, 0x190) == nullptr &&
                            get<void*>(shA, 0) == nullptr;
            setupPhys(physA, shA, {1, 2, 3});
            put<void*>(physA, 0x190, shA);
            rRet(mgr, shA);
            bool rCleared = get<void*>(physA, 0x190) == nullptr &&
                            get<void*>(shA, 0) == nullptr;
            c.check(oCleared == rCleared, "ReturnRealTimeShadow");
            c.check(oCleared == (init != 0),
                    "ReturnRealTimeShadow initialised gate");
        }
    }
}

// ------------------------------------------------------------------
// CBirds::Init/Shutdown/HandleGunShot + CClouds::Update/SetUpOneSkyPoly.
// ------------------------------------------------------------------
DT_TEST(worldaudio, wa04_birds_clouds_state,
        "_ZN6CBirds4InitEv",
        "_ZN6CBirds8ShutdownEv",
        "_ZN6CBirds13HandleGunShotEPK7CVectorS2_",
        "_ZN7CClouds6UpdateEv",
        "_ZN7CClouds15SetUpOneSkyPolyE7CVectorS0_S0_S0_hhhhhh") {
    using VoidFn = void (*)();
    using ShotFn = void (*)(const Vec3*, const Vec3*);
    using SkyFn = void (*)(Vec3, Vec3, Vec3, Vec3, uint8_t, uint8_t,
                           uint8_t, uint8_t, uint8_t, uint8_t);
    VoidFn oBInit, rBInit, oBShut, rBShut, oCUpd, rCUpd;
    ShotFn oShot, rShot;
    SkyFn oSky, rSky;
    if (!c.pair("_ZN6CBirds4InitEv", oBInit, rBInit) ||
        !c.pair("_ZN6CBirds8ShutdownEv", oBShut, rBShut) ||
        !c.pair("_ZN6CBirds13HandleGunShotEPK7CVectorS2_", oShot, rShot) ||
        !c.pair("_ZN7CClouds6UpdateEv", oCUpd, rCUpd) ||
        !c.pair("_ZN7CClouds15SetUpOneSkyPolyE7CVectorS0_S0_S0_hhhhhh",
                oSky, rSky))
        return;

    GPair birds, num, shotFlag, shotAt;
    if (!pairStat(c, "_ZN6CBirds6aBirdsE", 6 * 0x44, birds) ||
        !pairStat(c, "_ZN6CBirds13NumberOfBirdsE", 4, num) ||
        !pairStat(c, "_ZN6CBirds16bHasBirdBeenShotE", 1, shotFlag) ||
        !pairStat(c, "_ZN6CBirds10BirdShotAtE", 12, shotAt))
        return;
    auto seedBirds = [&]() {
        auto sent = pattern(6 * 0x44, 0x44000000u);
        seedBoth(birds, sent.data());
        for (int i = 0; i < 6; ++i) {
            putBoth<Vec3>(birds, i * 0x44 + 0x00,
                          {10.f * i, 0.f, 20.f}); // Coors
            putBoth<uint8_t>(birds, i * 0x44 + 0x3F, 1); // bActive
        }
        putBoth<int32_t>(num, 0, 6);
        putBoth<uint8_t>(shotFlag, 0, 1);
        putBoth<Vec3>(shotAt, 0, {1, 2, 3});
    };
    auto cmpBirds = [&](const char* what) {
        cmpBoth(c, birds, what);
        cmpBoth(c, num, what);
        cmpBoth(c, shotFlag, what);
        cmpBoth(c, shotAt, what);
    };
    seedBirds(); oBInit(); rBInit(); cmpBirds("CBirds::Init");
    seedBirds(); oBShut(); rBShut(); cmpBirds("CBirds::Shutdown");
    // Tembakan melewati burung 2 (20,0,20) radius 0.5; yang lain jauh.
    seedBirds();
    putBoth<uint8_t>(shotFlag, 0, 0);
    Vec3 from{20.f, -10.f, 20.f}, to{20.f, 10.f, 20.f};
    oShot(&from, &to);
    std::vector<uint8_t> snapBirds(birds.o, birds.o + birds.n);
    int32_t snapNum = get<int32_t>(num.o, 0);
    uint8_t snapFlag = get<uint8_t>(shotFlag.o, 0);
    Vec3 snapAt = get<Vec3>(shotAt.o, 0);
    seedBirds();
    putBoth<uint8_t>(shotFlag, 0, 0);
    rShot(&from, &to);
    c.expectMem(snapBirds.data(), birds.r, birds.n, "HandleGunShot birds");
    c.expectEq(snapNum, get<int32_t>(num.r, 0), "HandleGunShot num");
    c.expectEq(snapFlag, get<uint8_t>(shotFlag.r, 0),
               "HandleGunShot flag");
    c.expectMem(&snapAt, shotAt.r, 12, "HandleGunShot at");

    // CClouds::Update
    GPair rot, irot, wind, step;
    if (!pairStat(c, "_ZN7CClouds13CloudRotationE", 4, rot) ||
        !pairStat(c, "_ZN7CClouds18IndividualRotationE", 4, irot) ||
        !pairStat(c, "_ZN8CWeather4WindE", 4, wind) ||
        !pairStat(c, "_ZN6CTimer12ms_fTimeStepE", 4, step))
        return;
    uint8_t* camO = c.orig<uint8_t*>("TheCamera");
    uint8_t* camR = c.rev<uint8_t*>("TheCamera");
    if (!camO || !camR) { c.check(false, "TheCamera"); return; }
    for (float orient : {0.f, 0.85f, -1.2f, 3.0f}) {
        putBoth<float>(rot, 0, 0.25f);
        putBoth<uint32_t>(irot, 0, 123456);
        putBoth<float>(wind, 0, 0.7f);
        putBoth<float>(step, 0, 1.5f);
        put<float>(camO, 0x154, orient);
        put<float>(camR, 0x154, orient);
        oCUpd(); rCUpd();
        cmpBoth(c, rot, "CClouds::Update rotation");
        cmpBoth(c, irot, "CClouds::Update individual");
    }

    // CClouds::SetUpOneSkyPoly: Temp shared snapshot/restore.
    uint8_t* tempBuf = c.orig<uint8_t*>("TempVertexBuffer");
    uint16_t* tempIdx = c.orig<uint16_t*>("TempBufferRenderIndexList");
    int32_t* cntI = c.orig<int32_t*>("TempBufferIndicesStored");
    int32_t* cntV = c.orig<int32_t*>("TempBufferVerticesStored");
    if (!tempBuf || !tempIdx || !cntI || !cntV) {
        c.check(false, "Temp buffers");
        return;
    }
    Vec3 v1{1, 2, 3}, v2{4, 5, 6}, v3{7, 8, 9}, v4{10, 11, 12};
    auto runSky = [&](SkyFn fn, int32_t baseI, int32_t baseV) {
        std::memset(tempBuf, 0xA5, 0x2000);
        std::memset(tempIdx, 0xA5, 0x200);
        *cntI = baseI;
        *cntV = baseV;
        fn(v1, v2, v3, v4, 10, 20, 30, 40, 50, 60);
        std::vector<uint8_t> verts(tempBuf, tempBuf + 0x2000);
        std::vector<uint8_t> idx(reinterpret_cast<uint8_t*>(tempIdx),
                                 reinterpret_cast<uint8_t*>(tempIdx) +
                                     0x200);
        return std::make_pair(std::make_pair(verts, idx),
                              std::make_pair(*cntI, *cntV));
    };
    for (auto base : {std::pair<int32_t, int32_t>{0, 0}, {6, 4},
                      {100, 50}}) {
        auto outO = runSky(oSky, base.first, base.second);
        auto outR = runSky(rSky, base.first, base.second);
        c.expectMem(outO.first.first.data(), outR.first.first.data(),
                    0x2000, "SetUpOneSkyPoly verts");
        c.expectMem(outO.first.second.data(), outR.first.second.data(),
                    0x200, "SetUpOneSkyPoly indices");
        c.expectEq(outO.second.first, outR.second.first,
                   "SetUpOneSkyPoly cntI");
        c.expectEq(outO.second.second, outR.second.second,
                   "SetUpOneSkyPoly cntV");
    }
}

} // namespace wave17_wa04_shadows_weather

// ==================================================================
// worldaudio/05-world-markers-fx: 25 dari 26 BISA (40 parsial +
// 3 tidak-bisa TIDAK masuk; contoh parsial CBulletTraces::Render
// di #if 0 draft dibuang). Cabang sub-call ter-gate per .md
// (LOS asli, flush RenderBuffer, audio Service aktif) tidak
// diklaim melebihi logika utama yang dijalankan case.
// ==================================================================
namespace wave17_wa05_markers_fx {

namespace {

struct Vec3 { float x, y, z; };

template <typename T> void put(void* p, size_t off, T v) {
    std::memcpy(static_cast<uint8_t*>(p) + off, &v, sizeof(T));
}
template <typename T> T get(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const uint8_t*>(p) + off, sizeof(T));
    return v;
}
void fillPat(void* p, size_t n, unsigned seed) {
    auto* b = static_cast<uint8_t*>(p);
    for (size_t i = 0; i < n; ++i)
        b[i] = static_cast<uint8_t>(seed + i * 37 + (i >> 3));
}

// One static, both libraries (same shape as platform_world G).
struct G {
    uint8_t* o = nullptr;
    uint8_t* r = nullptr;
    size_t n = 0;
    bool ok() const { return o && r; }
};
bool gpair(dt::Ctx& c, const char* mangled, size_t n, G& g) {
    g.o = c.orig<uint8_t*>(mangled);
    g.r = c.rev<uint8_t*>(mangled);
    g.n = n;
    if (!g.ok()) c.check(false, mangled);
    return g.ok();
}
std::string statMangled(const char* cls, const char* member) {
    char buf[256];
    std::snprintf(buf, sizeof buf, "_ZN%zu%s%zu%sE",
                  std::strlen(cls), cls, std::strlen(member), member);
    return buf;
}
bool gpairStat(dt::Ctx& c, const char* cls, const char* member,
               size_t n, G& g, std::string& hold) {
    hold = statMangled(cls, member);
    return gpair(c, hold.c_str(), n, g);
}
void gseed(G& g, unsigned seed) {
    if (!g.ok()) return;
    fillPat(g.o, g.n, seed);
    std::memcpy(g.r, g.o, g.n);
}
void gzero(G& g) {
    if (!g.ok()) return;
    std::memset(g.o, 0, g.n);
    std::memset(g.r, 0, g.n);
}
void gsync(G& g) { // preserve original .data values on both sides
    if (g.ok()) std::memcpy(g.r, g.o, g.n);
}
void gcmp(dt::Ctx& c, G& g, const char* what) {
    if (g.ok()) c.expectMem(g.o, g.r, g.n, what);
}
template <typename T> void gput(G& g, size_t off, T v) {
    if (!g.ok()) return;
    put<T>(g.o, off, v);
    put<T>(g.r, off, v);
}

// ---- shared live-state seeding ------------------------------------
// TheCamera (plain symbol, both sides): simple transform pos at
// +0x08, matrix ptr +0x18 (null -> use +0x08), ActiveCam +0x5F,
// LODDistMultiplier +0xF4, distanceToWater +0xE8. Only the first
// 0x100 bytes are touched here; frustum/viewMatrix seeding for
// F3 render cases goes to +0xA60/+0xB50 (see .md section 4).
bool seedCamera(dt::Ctx& c, Vec3 pos, G& cam) {
    if (!gpair(c, "TheCamera", 0x100, cam)) return false;
    gzero(cam);
    gput<Vec3>(cam, 0x08, pos);
    gput<void*>(cam, 0x18, nullptr);
    gput<float>(cam, 0xF4, 1.0f); // LODDistMultiplier
    return true;
}
bool seedTimer(dt::Ctx& c, float step, uint32_t ms,
               uint32_t frame) {
    G g;
    if (!gpair(c, "_ZN6CTimer12ms_fTimeStepE", 4, g)) return false;
    gput<float>(g, 0, step);
    if (!gpair(c, "_ZN6CTimer22m_snTimeInMillisecondsE", 4, g))
        return false;
    gput<uint32_t>(g, 0, ms);
    if (!gpair(c, "_ZN6CTimer14m_FrameCounterE", 4, g)) return false;
    gput<uint32_t>(g, 0, frame);
    return true;
}
// Fake player ped for FindPlayerPed/Coors/CentreOfWorld:
// CWorld::Players[0].pPed (+0x00) -> per-side ped buffer, position
// in simple transform +0x08, m_pMat +0x18 null, moveSpeed +0x68,
// m_pWeaponClump +0x650 (AddWeaponStreak). Buffers are static so
// they outlive the call; contents identical, addresses differ.
bool seedPlayer(dt::Ctx& c, Vec3 pos) {
    alignas(16) static uint8_t pedO[0x700];
    alignas(16) static uint8_t pedR[0x700];
    for (uint8_t* ped : {pedO, pedR}) {
        std::memset(ped, 0, 0x700);
        put<Vec3>(ped, 0x08, pos);
    }
    G players;
    if (!gpair(c, "_ZN6CWorld7PlayersE", 0x10, players))
        return false;
    put<void*>(players.o, 0x00, pedO);
    put<void*>(players.r, 0x00, pedR);
    return true;
}

// ---- F1: fake Im3D pipeline recorder (skeleton, PARSIAL cases) ----
// Layouts TERAMATI: rwImmediGlobals 0xE8 at engine+globalsOffset
// (transformPipeline +0x00, renderPipelines +0x08 triList/triFan/
// triStrip/lineList/polyLine/pointList, curPool +0x70);
// rwIm3DPool 0x78 (numElements +0x00 u16, elements +0x08,
// stride +0x10, stash +0x18); stash 0x60 (flags +0x00, ltm +0x08,
// pipeline +0x40, primType +0x48, indices +0x50, numIndices +0x58).
// RxPipelineNode.nodeDef +0x00, nodeBody at nodeDef+0x08.
// BELUM TERBUKTI: RxPipeline embeddedPacketState offset — allocate
// 0x100 zeroed and verify against P2Core.h at integration time.
struct Im3DCall {
    bool isTransform;
    uint16_t numElements;
    uint32_t primType;
    uint32_t numIndices;
    uint32_t flags;
    std::vector<uint8_t> vertices; // snapshot, stride 0x24
    std::vector<uint16_t> indices;
};
std::vector<Im3DCall> g_im3dCalls;
int32_t g_im3dReturn = 1; // 0 exercises transform-failure branch

extern "C" int32_t wmf_im3dNodeBody(void* /*node*/,
                                    const void* param) {
    // RxPipelineNodeParam: dataParam +0x00, heap +0x08. Transform
    // passes &curPool, render passes &curPool.stash; the adapter
    // tells them apart by the globals base recorded at setup.
    const void* data = get<const void*>(param, 0x00);
    Im3DCall call{};
    // Heuristic filled in at integration: compare data against the
    // two known curPool addresses (orig/rev engine blocks).
    call.isTransform = get<uint32_t>(data, 0x10) == 0x24 &&
                       get<const void*>(data, 0x08) != nullptr;
    if (call.isTransform) {
        call.numElements = get<uint16_t>(data, 0x00);
        call.flags = get<uint32_t>(data, 0x18); // stash.flags
        const uint8_t* verts = get<const uint8_t*>(data, 0x08);
        if (verts && call.numElements)
            call.vertices.assign(
                verts, verts + call.numElements * 0x24);
    } else {
        call.primType = get<uint32_t>(data, 0x48);
        call.numIndices = get<uint32_t>(data, 0x58);
        const uint16_t* idx = get<const uint16_t*>(data, 0x50);
        if (idx && call.numIndices && call.numIndices < 0x10000)
            call.indices.assign(idx, idx + call.numIndices);
    }
    g_im3dCalls.push_back(std::move(call));
    return g_im3dReturn;
}

// Per side: engine block, _rwIm3DModule.globalsOffset -> 0x400,
// zeroed globals, one fake pipeline in every slot, _rxHeapGlobal
// -> zeroed heap (dirty +0x28 == 0 so heapReset is a no-op).
// Requires pwSetupRwEngineFull-equivalent first (memory/vector/
// matrix modules) when the claimed code also uses RwMatrix/V3d.
bool setupIm3DRecorder(dt::Ctx& c) {
    alignas(16) static uint8_t engine[2][0x800];
    alignas(16) static uint8_t pipeline[0x100];
    alignas(16) static uint8_t node[0x50];
    alignas(16) static uint8_t nodeDef[0x78];
    alignas(16) static uint8_t heap[0x30];
    std::memset(pipeline, 0, sizeof pipeline);
    std::memset(node, 0, sizeof node);
    std::memset(nodeDef, 0, sizeof nodeDef);
    std::memset(heap, 0, sizeof heap);
    put<void*>(nodeDef, 0x08,
               reinterpret_cast<void*>(&wmf_im3dNodeBody));
    put<void*>(node, 0x00, nodeDef);
    // RxPipeline.nodes offset: VERIFY in P2Core.h before use.
    put<void*>(pipeline, 0x00, node);
    for (int side = 0; side < 2; ++side) {
        auto fn = [&](const char* s) {
            return side ? c.revFn(s) : c.origFn(s);
        };
        void** eng = static_cast<void**>(fn("RwEngineInstance"));
        int32_t* module =
            static_cast<int32_t*>(fn("_rwIm3DModule"));
        void** heapSlot =
            static_cast<void**>(fn("_rxHeapGlobal"));
        if (!eng || !module || !heapSlot) {
            c.check(false, "im3d recorder symbols");
            return false;
        }
        std::memset(engine[side], 0, 0x800);
        *eng = engine[side];
        *module = 0x400; // globalsOffset
        *heapSlot = heap;
        uint8_t* globals = engine[side] + 0x400;
        for (size_t off = 0; off < 0x70; off += 8)
            put<void*>(globals, off, pipeline);
    }
    g_im3dCalls.clear();
    return true;
}
// Compare recorder output of an orig run vs a rev run: snapshot
// g_im3dCalls between the two calls, then compare call-by-call
// (vertex bytes via expectMem float tolerance).
void expectIm3DEqual(dt::Ctx& c, const std::vector<Im3DCall>& a,
                     const std::vector<Im3DCall>& b,
                     const char* what) {
    c.expectEq((long long)a.size(), (long long)b.size(), what);
    size_t n = a.size() < b.size() ? a.size() : b.size();
    for (size_t i = 0; i < n; ++i) {
        c.check(a[i].isTransform == b[i].isTransform, what);
        c.expectEq((long long)a[i].numElements,
                   (long long)b[i].numElements, what);
        c.expectEq((long long)a[i].primType,
                   (long long)b[i].primType, what);
        c.expectEq((long long)a[i].numIndices,
                   (long long)b[i].numIndices, what);
        if (a[i].vertices.size() == b[i].vertices.size() &&
            !a[i].vertices.empty())
            c.expectMem(a[i].vertices.data(), b[i].vertices.data(),
                        a[i].vertices.size(), what);
        else
            c.check(a[i].vertices.size() == b[i].vertices.size(),
                    what);
        c.check(a[i].indices == b[i].indices, what);
    }
}

using VoidFn = void (*)();

} // namespace

// ---- CWaterLevel (3 BISA) -----------------------------------------
DT_TEST(worldaudio, wmf_waterlevel,
        "_ZN11CWaterLevel26FindNearestWaterAndItsFlowEv",
        "_ZN11CWaterLevel14SetCameraRangeEv",
        "_ZN11CWaterLevel9SyncWaterEv") {
    using Fn = void (*)();
    Fn oFind, rFind, oRange, rRange, oSync, rSync;
    if (!c.pair("_ZN11CWaterLevel26FindNearestWaterAndItsFlowEv",
                oFind, rFind) ||
        !c.pair("_ZN11CWaterLevel14SetCameraRangeEv", oRange,
                rRange) ||
        !c.pair("_ZN11CWaterLevel9SyncWaterEv", oSync, rSync))
        return;
    G cam;
    if (!seedCamera(c, {100.0f, -50.0f, 3.0f}, cam) ||
        !seedTimer(c, 1.0f, 123456, 7))
        return;
    // DETAILEDWATERDIST is a plain .data int (init 48); gsync it.
    G dist, quads, verts, numQuads, flowX, flowY, offset;
    std::string hold;
    if (!gpair(c, "DETAILEDWATERDIST", 4, dist)) return;
    gsync(dist);
    // m_aQuads[301] x 0xA, m_aVertices[1021] x 0x14 (WaterLevel.h).
    if (!gpairStat(c, "CWaterLevel", "m_aQuads", 301 * 0xA, quads,
                   hold) ||
        !gpairStat(c, "CWaterLevel", "m_aVertices", 1021 * 0x14,
                   verts, hold) ||
        !gpairStat(c, "CWaterLevel", "m_nNumOfWaterQuads", 4,
                   numQuads, hold) ||
        !gpairStat(c, "CWaterLevel", "m_CurrentDesiredFlowX", 4,
                   flowX, hold) ||
        !gpairStat(c, "CWaterLevel", "m_CurrentDesiredFlowY", 4,
                   flowY, hold) ||
        !gpairStat(c, "CWaterLevel", "m_nWaterTimeOffset", 4,
                   offset, hold))
        return;
    // Two quads: one waveless near, one with waves farther; vertex
    // layout CWaterVertex 0x14: m_X/m_Y (int16 grid?) + CRenPar —
    // VERIFY field offsets in WaterLevel.h at integration; the
    // pattern seed below only guarantees identical inputs, the
    // structured cases must poke real fields.
    gseed(quads, 11);
    gseed(verts, 23);
    gput<int32_t>(numQuads, 0, 2);
    oFind(); rFind();
    gcmp(c, flowX, "desiredFlowX");
    gcmp(c, flowY, "desiredFlowY");
    c.expectMem(cam.o + 0xE8, cam.r + 0xE8, 8, "distanceToWater");
    // Camera outside +-3000: zeroes flow + distance.
    gput<Vec3>(cam, 0x08, {4000.0f, 0.0f, 0.0f});
    oFind(); rFind();
    gcmp(c, flowX, "desiredFlowX outside");
    c.expectMem(cam.o + 0xE8, cam.r + 0xE8, 8, "dist outside");
    // SetCameraRange + SyncWater.
    gput<Vec3>(cam, 0x08, {100.3f, -50.7f, 0.0f});
    oRange(); rRange();
    for (const char* name : {"CameraRangeMinX", "CameraRangeMaxX",
                             "CameraRangeMinY", "CameraRangeMaxY"}) {
        G g;
        if (gpair(c, name, 4, g)) gcmp(c, g, name);
    }
    oSync(); rSync();
    gcmp(c, offset, "waterTimeOffset");
}

// ---- CRegisteredCorona::Update + CCoronas::Update (BISA) ----------
DT_TEST(worldaudio, wmf_coronas_update,
        "_ZN17CRegisteredCorona6UpdateEv",
        "_ZN8CCoronas6UpdateEv") {
    using UpdFn = void (*)(void*);
    UpdFn oUpd, rUpd;
    VoidFn oAll, rAll;
    if (!c.pair("_ZN17CRegisteredCorona6UpdateEv", oUpd, rUpd) ||
        !c.pair("_ZN8CCoronas6UpdateEv", oAll, rAll))
        return;
    G cam;
    if (!seedCamera(c, {0.0f, 0.0f, 10.0f}, cam) ||
        !seedTimer(c, 2.0f, 1000, 3))
        return;
    G num, screen, blocked, change, aCoronas;
    std::string hold;
    if (!gpairStat(c, "CCoronas", "NumCoronas", 4, num, hold) ||
        !gpairStat(c, "CCoronas", "ScreenMult", 4, screen, hold) ||
        !gpairStat(c, "CCoronas", "SunBlockedByClouds", 1, blocked,
                   hold) ||
        !gpairStat(c, "CCoronas", "bChangeBrightnessImmediately", 4,
                   change, hold) ||
        !gpairStat(c, "CCoronas", "aCoronas", 64 * 0x50, aCoronas,
                   hold))
        return;
    // Instance cases: fade in, fade out (OffScreen), snap quirk
    // (bChangeBrightnessImmediately==0), kill at faded==0,
    // attached-but-null entity, sun id=2 ScreenMult sink.
    // CRegisteredCorona 0x50: Coordinates +0x00, Identifier +0x10,
    // FadeSpeed +0x34, Intensity +0x3B, FadedIntensity +0x3C,
    // RegisteredThisFrame +0x3D, LOSCheck/OffScreen byte +0x40
    // bits 0/1, JustCreated +0x41, flags +0x42 (OnlyFromBelow
    // bit1, bIsAttachedToEntity bit4), pEntityAttachedTo +0x48.
    struct Case { uint8_t intensity, faded, flags40, flags42;
                  uint64_t id; int32_t changeImm; };
    const Case cases[] = {
        {200, 50, 0x00, 0x00, 7, 3},   // fade in
        {200, 50, 0x00, 0x00, 7, 0},   // snap to Intensity
        {0, 30, 0x02, 0x00, 7, 3},     // OffScreen fade out
        {0, 1, 0x02, 0x00, 7, 3},      // dies, NumCoronas--
        {255, 100, 0x00, 0x00, 2, 3},  // sun ScreenMult
        {255, 100, 0x01, 0x00, 2, 3},  // LOSCheck+sun blocked
        {100, 100, 0x00, 0x10, 9, 3},  // attached, entity null
        {100, 100, 0x00, 0x02, 9, 3},  // OnlyFromBelow, cam above
    };
    for (const Case& tc : cases) {
        alignas(16) uint8_t instO[0x50], instR[0x50];
        for (uint8_t* inst : {instO, instR}) {
            std::memset(inst, 0, 0x50);
            put<Vec3>(inst, 0x00, {5.0f, 5.0f, 0.0f});
            put<uint64_t>(inst, 0x10, tc.id);
            put<float>(inst, 0x34, 10.0f); // FadeSpeed
            inst[0x3B] = tc.intensity;
            inst[0x3C] = tc.faded;
            inst[0x3D] = 1; // RegisteredThisFrame
            inst[0x40] = tc.flags40;
            inst[0x42] = tc.flags42;
        }
        gput<int32_t>(num, 0, 5);
        gput<float>(screen, 0, 0.9f);
        gput<uint8_t>(blocked, 0, 1);
        gput<int32_t>(change, 0, tc.changeImm);
        oUpd(instO);
        // Restore shared statics mutated by orig before rev run:
        // snapshot approach — re-seed to the same start values.
        int32_t numAfterO = get<int32_t>(num.o, 0);
        float screenAfterO = get<float>(screen.o, 0);
        gput<int32_t>(num, 0, 5);
        // num.r was also written? No: orig writes orig statics,
        // rev writes rev statics; gput above reset both, so
        // compare against saved orig results instead.
        gput<float>(screen, 0, 0.9f);
        rUpd(instR);
        c.expectMem(instO, instR, 0x50, "registered corona");
        c.expectEq(numAfterO, get<int32_t>(num.r, 0), "NumCoronas");
        c.expectF32(screenAfterO, get<float>(screen.r, 0),
                    "ScreenMult");
    }
    // CCoronas::Update over the seeded array. LastCamLook is a
    // file-local static per side: warm up with one identical call
    // on both sides first so both hold the same value, then seed
    // the array and compare the second call.
    gzero(aCoronas);
    gput<float>(screen, 0, 0.5f);
    gput<int32_t>(change, 0, 2);
    oAll(); rAll();
    gseed(aCoronas, 7);
    for (int i = 0; i < 64; i += 7) { // a few live identifiers
        gput<uint64_t>(aCoronas, i * 0x50 + 0x10, (uint64_t)i + 1);
        gput<uint8_t>(aCoronas, i * 0x50 + 0x3B, 180);
        gput<uint8_t>(aCoronas, i * 0x50 + 0x3C, 20);
        gput<float>(aCoronas, i * 0x50 + 0x34, 5.0f);
        gput<uint8_t>(aCoronas, i * 0x50 + 0x40, 0);
        gput<void*>(aCoronas, i * 0x50 + 0x48, nullptr);
    }
    gput<float>(screen, 0, 0.5f);
    gput<int32_t>(change, 0, 2);
    gput<int32_t>(num, 0, 10);
    oAll(); rAll();
    gcmp(c, aCoronas, "aCoronas after Update");
    gcmp(c, screen, "ScreenMult after Update");
    gcmp(c, change, "bChangeBrightnessImmediately");
}

// ---- CMovingThings Init/Shutdown/Render (BISA) --------------------
DT_TEST(worldaudio, wmf_moving_things,
        "_ZN13CMovingThings4InitEv",
        "_ZN13CMovingThings8ShutdownEv",
        "_ZN13CMovingThings6RenderEv") {
    VoidFn oInit, rInit, oShut, rShut, oRender, rRender;
    if (!c.pair("_ZN13CMovingThings4InitEv", oInit, rInit) ||
        !c.pair("_ZN13CMovingThings8ShutdownEv", oShut, rShut) ||
        !c.pair("_ZN13CMovingThings6RenderEv", oRender, rRender))
        return;
    G trails, escalators, cache, cacheRes, nextCache;
    std::string hold;
    // CPlaneTrail 0x100 x3 (aTimeWhenAdded +0xC0), CEscalator
    // 0x208 x32 (bUsed +0x80, bActive +0x81, counts +0x84..,
    // pSteps +0xB8). Point-light cache: aCachedMapReads 32x0xC,
    // aCachedMapReadResults 32x4, NextCachedValue.
    if (!gpairStat(c, "CPlaneTrails", "aArray", 3 * 0x100, trails,
                   hold) ||
        !gpairStat(c, "CEscalators", "aArray", 32 * 0x208,
                   escalators, hold) ||
        !gpairStat(c, "CPointLights", "aCachedMapReads", 32 * 0xC,
                   cache, hold) ||
        !gpairStat(c, "CPointLights", "aCachedMapReadResults",
                   32 * 4, cacheRes, hold) ||
        !gpairStat(c, "CPointLights", "NextCachedValue", 4,
                   nextCache, hold))
        return;
    gseed(trails, 3);
    gseed(cache, 5);
    gseed(cacheRes, 6);
    gput<int32_t>(nextCache, 0, 9);
    oInit(); rInit();
    gcmp(c, trails, "plane trails after Init"); // times zeroed
    gcmp(c, cache, "pointlight cache after Init");
    gcmp(c, nextCache, "NextCachedValue after Init");
    // Shutdown: active escalators with null steps (counts stale),
    // inactive-but-used, untouched. Step-object branch (vtable
    // deleting dtor + CWorld::Remove) is PARSIAL, not seeded here.
    gzero(escalators);
    for (int i = 0; i < 32; i += 3) {
        size_t base = i * 0x208;
        gput<uint8_t>(escalators, base + 0x80, 1); // bUsed
        gput<uint8_t>(escalators, base + 0x81, 1); // bActive
        gput<int32_t>(escalators, base + 0x84, 4);
        gput<int32_t>(escalators, base + 0x88, 1);
        gput<int32_t>(escalators, base + 0x8C, 1);
    }
    oShut(); rShut();
    gcmp(c, escalators, "escalators after Shutdown");
    oRender(); rRender(); // empty body; state must not change
    gcmp(c, escalators, "escalators after Render");
}

// ---- CSkidmarks::Update + CBulletTraces::Update (BISA) ------------
DT_TEST(worldaudio, wmf_skid_bullet_update,
        "_ZN10CSkidmarks6UpdateEv",
        "_ZN13CBulletTraces6UpdateEv") {
    VoidFn oSkid, rSkid, oBullet, rBullet;
    if (!c.pair("_ZN10CSkidmarks6UpdateEv", oSkid, rSkid) ||
        !c.pair("_ZN13CBulletTraces6UpdateEv", oBullet, rBullet))
        return;
    if (!seedTimer(c, 1.0f, 100000, 1)) return;
    G skids, traces;
    std::string hold;
    // CActiveSkidmark 0x158: FadeOutTime +0x148, RemoveTime
    // +0x14C, NumPoints +0x154, Status +0x156 (EMPTY/INACTIVE/
    // ACTIVE — verify enum values in Skidmarks.h), bUpdated +0x157.
    if (!gpairStat(c, "CSkidmarks", "aSkidmarks", 32 * 0x158,
                   skids, hold) ||
        !gpairStat(c, "CBulletTraces", "aTraces", 16 * 0x2C,
                   traces, hold))
        return;
    gzero(skids);
    for (int i = 0; i < 32; ++i) {
        size_t b = i * 0x158;
        gput<uint8_t>(skids, b + 0x156, (uint8_t)(i % 3));
        gput<uint8_t>(skids, b + 0x157, (uint8_t)(i & 1));
        gput<int16_t>(skids, b + 0x154, (int16_t)(i % 12));
        gput<uint32_t>(skids, b + 0x148, 90000 + i * 1000);
        gput<uint32_t>(skids, b + 0x14C, 95000 + i * 1000);
    }
    oSkid(); rSkid();
    gcmp(c, skids, "aSkidmarks after Update");
    // CBulletTrace 0x2C: bIsUsed +0x18 (raw byte), TimeCreated
    // +0x1C, LifeTime +0x20.
    gzero(traces);
    for (int i = 0; i < 16; ++i) {
        size_t b = i * 0x2C;
        gput<uint8_t>(traces, b + 0x18, (uint8_t)(i % 3));
        gput<uint32_t>(traces, b + 0x1C, 100000 - i * 100);
        gput<uint32_t>(traces, b + 0x20, (uint32_t)(i * 137));
    }
    oBullet(); rBullet();
    gcmp(c, traces, "aTraces after Update");
}

// ---- CBrightLights Init/RegisterOne (BISA) ------------------------
DT_TEST(worldaudio, wmf_bright_lights,
        "_ZN13CBrightLights4InitEv",
        "_ZN13CBrightLights11RegisterOneE7CVectorS0_S0_S0_hhhh") {
    VoidFn oInit, rInit;
    using RegFn = void (*)(Vec3, Vec3, Vec3, Vec3, uint8_t,
                           uint8_t, uint8_t, uint8_t);
    RegFn oReg, rReg;
    if (!c.pair("_ZN13CBrightLights4InitEv", oInit, rInit) ||
        !c.pair("_ZN13CBrightLights11RegisterOneE7CVectorS0_S0_S0_"
                "hhhh", oReg, rReg))
        return;
    G cam, lights, num;
    std::string hold;
    if (!seedCamera(c, {0.0f, 0.0f, 0.0f}, cam) ||
        !gpairStat(c, "CBrightLights", "aBrightLights", 32 * 0x38,
                   lights, hold) ||
        !gpairStat(c, "CBrightLights", "NumBrightLights", 4, num,
                   hold))
        return;
    gput<int32_t>(num, 0, 17);
    oInit(); rInit();
    gcmp(c, num, "NumBrightLights after Init");
    gseed(lights, 9);
    const Vec3 up{0, 0, 1}, side{1, 0, 0}, front{0, 1, 0};
    auto both = [&](Vec3 pos, uint8_t type) {
        oReg(pos, up, side, front, type, 255, 128, 0);
        rReg(pos, up, side, front, type, 255, 128, 0);
        gcmp(c, lights, "aBrightLights");
        gcmp(c, num, "NumBrightLights");
    };
    both({10, 0, 0}, 0);    // type 0 rejected
    both({10, 0, 0}, 3);    // accepted
    both({100, 0, 0}, 3);   // dist>60: DistToCam still written
    both({NAN, 0, 0}, 3);   // NaN dist passes the reject (quirk)
    gput<int32_t>(num, 0, 32);
    both({5, 0, 0}, 3);     // full
}

// ---- CCheckpoints Update/PlaceMarker (BISA, fake player) ----------
DT_TEST(worldaudio, wmf_checkpoints,
        "_ZN12CCheckpoints6UpdateEv",
        "_ZN12CCheckpoints11PlaceMarkerEjtR7CVectorS1_fhhhhtfs") {
    VoidFn oUpd, rUpd;
    using PlaceFn = void* (*)(uint32_t, uint16_t, Vec3&, Vec3&,
                              float, uint8_t, uint8_t, uint8_t,
                              uint8_t, uint16_t, float, int16_t);
    PlaceFn oPlace, rPlace;
    if (!c.pair("_ZN12CCheckpoints6UpdateEv", oUpd, rUpd) ||
        !c.pair("_ZN12CCheckpoints11PlaceMarkerEjtR7CVectorS1_"
                "fhhhhtfs", oPlace, rPlace))
        return;
    if (!seedPlayer(c, {100.0f, 100.0f, 10.0f})) return;
    G array, numActive;
    std::string hold;
    // CCheckpoint 0x38: m_nType +0x00, m_bIsUsed +0x02,
    // m_rotFlag +0x03, m_nIdentifier +0x04, m_pos +0x10,
    // m_pointDir +0x1C, m_fSize +0x2C, m_fCameraRange +0x30,
    // m_multiSize +0x34.
    if (!gpairStat(c, "CCheckpoints", "m_aCheckPtArray", 32 * 0x38,
                   array, hold) ||
        !gpairStat(c, "CCheckpoints", "NumActiveCPts", 4, numActive,
                   hold))
        return;
    gzero(array);
    const uint16_t types[] = {5, 6, 7, 8, 0, 257};
    for (int i = 0; i < 32; ++i) {
        size_t b = i * 0x38;
        gput<uint16_t>(array, b + 0x00, types[i % 6]);
        gput<uint8_t>(array, b + 0x02, 1);
        gput<uint8_t>(array, b + 0x03, (uint8_t)(i & 1));
        gput<Vec3>(array, b + 0x10,
                   {100.0f + (i % 5), 100.0f, 9.0f + (i % 3)});
        gput<Vec3>(array, b + 0x1C, {1.0f, 2.0f, 3.0f});
        gput<float>(array, b + 0x2C, 4.0f);
        gput<float>(array, b + 0x34, (i % 7 - 3) * 0.2f);
    }
    oUpd(); rUpd();
    gcmp(c, array, "checkpoints after Update");
    // PlaceMarker: fresh slot, existing id (near-player type
    // conversion), eviction when full. Return = slot offset.
    auto place = [&](uint32_t id, uint16_t type, Vec3 pos) {
        Vec3 pO = pos, pR = pos;
        Vec3 toO{pos.x + 10, pos.y, pos.z};
        Vec3 toR = toO;
        void* a = oPlace(id, type, pO, toO, 3.0f, 255, 0, 0, 200,
                         1024, 0.25f, 5);
        void* b = rPlace(id, type, pR, toR, 3.0f, 255, 0, 0, 200,
                         1024, 0.25f, 5);
        long long offA = a ? (uint8_t*)a - array.o : -1;
        long long offB = b ? (uint8_t*)b - array.r : -1;
        c.expectEq(offA, offB, "PlaceMarker slot offset");
        gcmp(c, array, "checkpoints after PlaceMarker");
    };
    gzero(array);
    for (int i = 0; i < 32; ++i)
        gput<uint16_t>(array, i * 0x38, 257);
    place(42, 3, {101.0f, 100.0f, 10.0f}); // near: 3 -> 6
    place(42, 7, {130.0f, 100.0f, 10.0f}); // existing, far
    place(43, 0, {200.0f, 100.0f, 10.0f});
}

// ---- C3dMarker Z-coordinate + AtomicCB (BISA) ---------------------
DT_TEST(worldaudio, wmf_marker_z_atomiccb,
        "_ZN9C3dMarker21IsZCoordinateUpToDateEv",
        "_ZN9C3dMarker27SetZCoordinateIfNotUpToDateEf",
        "_ZN10C3dMarkers20User3dMarkerAtomicCBEP8RpAtomicPv") {
    using IsFn = bool (*)(void*);
    using SetFn = void (*)(void*, float);
    using CbFn = void* (*)(void*, void*);
    IsFn oIs, rIs;
    SetFn oSet, rSet;
    CbFn oCb, rCb;
    if (!c.pair("_ZN9C3dMarker21IsZCoordinateUpToDateEv", oIs, rIs) ||
        !c.pair("_ZN9C3dMarker27SetZCoordinateIfNotUpToDateEf",
                oSet, rSet) ||
        !c.pair("_ZN10C3dMarkers20User3dMarkerAtomicCBEP8RpAtomicPv",
                oCb, rCb))
        return;
    // C3dMarker 0xB8: m_mat +0x00 (CMatrix tx/ty/tz +0x30/34/38),
    // m_LastMapReadX +0x9C, m_LastMapReadY +0x9E.
    const struct { float tx, ty; int16_t lx, ly; } cases[] = {
        {10.9f, -3.2f, 10, -3}, {-1.5f, 2.5f, -1, 2},
        {10.0f, 10.0f, 11, 10}, {65546.0f, 0.0f, 10, 0},
    };
    for (auto tc : cases) {
        alignas(16) uint8_t instO[0xB8], instR[0xB8];
        for (uint8_t* inst : {instO, instR}) {
            std::memset(inst, 0, 0xB8);
            put<float>(inst, 0x30, tc.tx);
            put<float>(inst, 0x34, tc.ty);
            put<float>(inst, 0x38, 7.0f);
            put<int16_t>(inst, 0x9C, tc.lx);
            put<int16_t>(inst, 0x9E, tc.ly);
        }
        c.expectEq((long long)oIs(instO), (long long)rIs(instR),
                   "IsZCoordinateUpToDate");
        oSet(instO, 42.0f);
        rSet(instR, 42.0f);
        c.expectMem(instO, instR, 0xB8, "SetZCoordinateIfNotUpToDate");
    }
    // AtomicCB: atomic+0x30 geometry, geometry+0x28 material list,
    // material+0x08 colour := m_user3dMarkerColor; returns null.
    G colour;
    std::string hold;
    if (!gpairStat(c, "C3dMarkers", "m_user3dMarkerColor", 4,
                   colour, hold))
        return;
    gput<uint32_t>(colour, 0, 0xAABBCCDDu);
    alignas(16) uint8_t atomicO[0x80], atomicR[0x80];
    alignas(16) uint8_t geomO[0x40], geomR[0x40];
    alignas(16) uint8_t matO[0x20], matR[0x20];
    void* listO[1] = {matO};
    void* listR[1] = {matR};
    for (int side = 0; side < 2; ++side) {
        uint8_t* atomic = side ? atomicR : atomicO;
        uint8_t* geom = side ? geomR : geomO;
        std::memset(atomic, 0, 0x80);
        std::memset(geom, 0, 0x40);
        std::memset(side ? matR : matO, 0, 0x20);
        put<void*>(atomic, 0x30, geom);
        put<void*>(geom, 0x28, side ? (void*)listR : (void*)listO);
    }
    c.check(oCb(atomicO, nullptr) == nullptr, "AtomicCB ret orig");
    c.check(rCb(atomicR, nullptr) == nullptr, "AtomicCB ret rev");
    c.expectMem(matO, matR, 0x20, "material colour");
}

// ---- RenderBuffer Clear/Start/Stop (BISA; flush = F1) ------------
DT_TEST(worldaudio, wmf_render_buffer,
        "_ZN12RenderBuffer17ClearRenderBufferEv",
        "_ZN12RenderBuffer12StartStoringEiiPPtPP18RxObjSpace3DVertex",
        "_ZN12RenderBuffer11StopStoringEv") {
    VoidFn oClear, rClear, oStop, rStop;
    using StartFn = void (*)(int32_t, int32_t, uint16_t**,
                             void**);
    StartFn oStart, rStart;
    if (!c.pair("_ZN12RenderBuffer17ClearRenderBufferEv", oClear,
                rClear) ||
        !c.pair("_ZN12RenderBuffer12StartStoringEiiPPtPP"
                "18RxObjSpace3DVertex", oStart, rStart) ||
        !c.pair("_ZN12RenderBuffer11StopStoringEv", oStop, rStop))
        return;
    G idxStored, vertStored, idxList, vertBuf, idxToBe, vertToBe;
    std::string hold;
    // TempVertexBuffer: 0x800 vertices x 0x24; index list 0x1000.
    if (!gpair(c, "TempBufferIndicesStored", 4, idxStored) ||
        !gpair(c, "TempBufferVerticesStored", 4, vertStored) ||
        !gpair(c, "TempBufferRenderIndexList", 0x1000 * 2,
               idxList) ||
        !gpair(c, "TempVertexBuffer", 0x800 * 0x24, vertBuf) ||
        !gpairStat(c, "RenderBuffer", "IndicesToBeStored", 4,
                   idxToBe, hold) ||
        !gpairStat(c, "RenderBuffer", "VerticesToBeStored", 4,
                   vertToBe, hold))
        return;
    gput<int32_t>(idxStored, 0, 100);
    gput<int32_t>(vertStored, 0, 50);
    gput<int32_t>(idxToBe, 0, 9);
    oClear(); rClear();
    gcmp(c, idxStored, "indices cleared");
    gcmp(c, vertStored, "vertices cleared");
    gcmp(c, idxToBe, "IndicesToBeStored untouched by Clear");
    // StartStoring under capacity: pointer offsets + remembered
    // sizes. Flush branch (>=0x1000 idx / >=0x800 vert) needs F1.
    gput<int32_t>(idxStored, 0, 10);
    gput<int32_t>(vertStored, 0, 4);
    uint16_t *pIdxO = nullptr, *pIdxR = nullptr;
    void *pVertO = nullptr, *pVertR = nullptr;
    oStart(6, 4, &pIdxO, &pVertO);
    rStart(6, 4, &pIdxR, &pVertR);
    c.expectEq((long long)((uint8_t*)pIdxO - idxList.o),
               (long long)((uint8_t*)pIdxR - idxList.r),
               "StartStoring index offset");
    c.expectEq((long long)((uint8_t*)pVertO - vertBuf.o),
               (long long)((uint8_t*)pVertR - vertBuf.r),
               "StartStoring vertex offset");
    gcmp(c, idxToBe, "IndicesToBeStored");
    gcmp(c, vertToBe, "VerticesToBeStored");
    // StopStoring: indices offset by vertex base, counters advance
    // (also for IndicesToBeStored <= 0, quirk).
    gseed(idxList, 13);
    gput<int32_t>(idxStored, 0, 10);
    gput<int32_t>(vertStored, 0, 4);
    gput<int32_t>(idxToBe, 0, 6);
    gput<int32_t>(vertToBe, 0, 4);
    oStop(); rStop();
    gcmp(c, idxList, "index list after StopStoring");
    gcmp(c, idxStored, "indices stored after Stop");
    gcmp(c, vertStored, "vertices stored after Stop");
}

// ---- CWaterCannon(s) Init/NewInput/OncePerFrame/UpdateOne/Update --
DT_TEST(worldaudio, wmf_water_cannons,
        "_ZN12CWaterCannon4InitEv",
        "_ZN12CWaterCannon15Update_NewInputEP7CVectorS1_",
        "_ZN12CWaterCannon19Update_OncePerFrameEs",
        "_ZN13CWaterCannons9UpdateOneEjP7CVectorS1_",
        "_ZN13CWaterCannons6UpdateEv") {
    using InitFn = void (*)(void*);
    using NewFn = void (*)(void*, Vec3*, Vec3*);
    using OnceFn = void (*)(void*, int16_t);
    using OneFn = void (*)(uint32_t, Vec3*, Vec3*);
    InitFn oInit, rInit;
    NewFn oNew, rNew;
    OnceFn oOnce, rOnce;
    OneFn oOne, rOne;
    VoidFn oUpd, rUpd;
    if (!c.pair("_ZN12CWaterCannon4InitEv", oInit, rInit) ||
        !c.pair("_ZN12CWaterCannon15Update_NewInputEP7CVectorS1_",
                oNew, rNew) ||
        !c.pair("_ZN12CWaterCannon19Update_OncePerFrameEs", oOnce,
                rOnce) ||
        !c.pair("_ZN13CWaterCannons9UpdateOneEjP7CVectorS1_", oOne,
                rOne) ||
        !c.pair("_ZN13CWaterCannons6UpdateEv", oUpd, rUpd))
        return;
    // frameCounter chosen so (frame+index)&3 != 0 for index 0:
    // PushPeds branch gated off (F4). gFireManager zeroed so
    // ExtinguishPointWithWater sees no active fires.
    if (!seedTimer(c, 1.0f, 5000, 1)) return;
    G fire;
    if (gpair(c, "gFireManager", 0x100, fire)) gzero(fire);
    // CWaterCannon 0x3F8: ID +0x00?, PointClosestToOrigin,
    // LastTimeElementStored, aPoints +0x0C, aSpeed +0x18C,
    // aPointsUsed +0x30C, audio entity +0x330 (0xC8). VERIFY the
    // head offsets in WaterCannon.h at integration.
    alignas(16) uint8_t cannonO[0x3F8], cannonR[0x3F8];
    std::memset(cannonO, 0xAB, sizeof cannonO);
    std::memset(cannonR, 0xAB, sizeof cannonR);
    oInit(cannonO);
    rInit(cannonR);
    // Exclude audio m_pGameEntity pointer (first field of the
    // +0x330 storage, points at the cannon itself per side).
    c.expectMem(cannonO, cannonR, 0x330, "cannon after Init");
    c.expectMem(cannonO + 0x338, cannonR + 0x338, 0x3F8 - 0x338,
                "audio entity after Init");
    Vec3 pos{1, 2, 3}, speed{0.1f, 0.2f, 0.3f};
    oNew(cannonO, &pos, &speed);
    rNew(cannonR, &pos, &speed);
    c.expectMem(cannonO, cannonR, 0x330, "cannon after NewInput");
    oOnce(cannonO, 0);
    rOnce(cannonR, 0);
    c.expectMem(cannonO, cannonR, 0x330, "cannon after OncePerFrame");
    // CWaterCannons::aCannons[3] statics: match / free-slot /
    // full / id==0, then Update with audio uninitialised.
    G cannons;
    std::string hold;
    if (!gpairStat(c, "CWaterCannons", "aCannons", 3 * 0x3F8,
                   cannons, hold))
        return;
    gzero(cannons);
    auto one = [&](uint32_t id) {
        Vec3 p{4, 5, 6}, s{0, 0, 1};
        oOne(id, &p, &s);
        rOne(id, &p, &s);
        // Pointer field inside each audio entity excluded by
        // comparing per-cannon head + tail like Init above.
        for (int i = 0; i < 3; ++i) {
            size_t b = i * 0x3F8;
            c.expectMem(cannons.o + b, cannons.r + b, 0x330,
                        "aCannons head");
            c.expectMem(cannons.o + b + 0x338,
                        cannons.r + b + 0x338, 0x3F8 - 0x338,
                        "aCannons audio");
        }
    };
    one(77);  // free slot 0: Init then ID=77
    one(77);  // match
    one(78);  // free slot 1
    one(0);   // quirk: matches first free cannon, no Init
    oUpd(); rUpd();
    for (int i = 0; i < 3; ++i)
        c.expectMem(cannons.o + i * 0x3F8, cannons.r + i * 0x3F8,
                    0x330, "aCannons after Update");
}

// ---- PARSIAL example with F1: CBulletTraces::Render ---------------
// Shows the recorder pattern; claim only once F1 is integrated and
// the vertex snapshot comparison is in place.

} // namespace wave17_wa05_markers_fx

// ==================================================================
// platform/01-ccarctrl: kelas A 29 (51 B parsial + 8 C
// tidak-bisa TIDAK masuk; daftar mangled B/C di ekor draft
// dibuang). Fake vehicle/pool + global di-seed kedua sisi.
// ==================================================================
namespace wave17_platform01_carctrl {

namespace {

// ---- util byte-buffer (sama seperti test_platform_world) ----
template <typename T> void put(void* p, size_t off, T v) {
    std::memcpy(static_cast<uint8_t*>(p) + off, &v, sizeof(T));
}
template <typename T> T get(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const uint8_t*>(p) + off, sizeof(T));
    return v;
}
struct Vec3 { float x, y, z; };

// Pasangan global orig/rev.
struct G {
    uint8_t* o = nullptr;
    uint8_t* r = nullptr;
    size_t n = 0;
    bool ok() const { return o && r; }
};
bool gpair(dt::Ctx& c, const char* mangled, size_t n, G& g) {
    g.o = c.orig<uint8_t*>(mangled);
    g.r = c.rev<uint8_t*>(mangled);
    g.n = n;
    if (!g.ok()) c.check(false, mangled);
    return g.ok();
}
template <typename T> void gput(G& g, size_t off, T v) {
    if (!g.ok()) return;
    put<T>(g.o, off, v);
    put<T>(g.r, off, v);
}

// ---- recording vtable: virtual yang tak boleh jalan di fake ----
// Slot penting: 1 DeleteVehicle, 5 SetIsStatic, 15 Teleport,
// 54 tinggi-di-atas-tanah. Semua slot mengembalikan 0 / 0.0f dan
// mencatat hitungan; reset per sisi, bandingkan hitungan.
int g_vtCalls[128];
long fakeVirtual(void*) { return 0; }
void* g_vtable[128];
struct VtableInit {
    VtableInit() {
        for (auto& s : g_vtable)
            s = reinterpret_cast<void*>(&fakeVirtual);
    }
} g_vtableInit;
// TODO(integrator): slot yang mengembalikan float (54) butuh stub
// asm fmov s0,wzr seperti dt_pw_stub_zero; fakeVirtual di atas
// hanya benar untuk return integer/void. Fungsi kelas A di bawah
// tidak memanggil slot54; DragCarToPoint (B) memanggilnya.

// ---- F1: fake vehicle pair ----
constexpr size_t kVehSize = 0xC68; // stride pool, >= CPlane 0xC68
struct FakeVeh {
    alignas(16) uint8_t buf[kVehSize];
    alignas(16) uint8_t mat[0x48];
    void seed(float x, float y, float z, float heading, int iter) {
        std::memset(buf, 0, sizeof buf);
        std::memset(mat, 0, sizeof mat);
        // matrix: forward = (-sin, cos) di xy/yy (ForwardVector),
        // right di xx/yx, up zz=1, translasi tx/ty/tz +0x30..
        float s = std::sin(heading), co = std::cos(heading);
        put<float>(mat, 0x00, co);  put<float>(mat, 0x04, s);
        put<float>(mat, 0x10, -s);  put<float>(mat, 0x14, co);
        put<float>(mat, 0x28, 1.0f);
        put<float>(mat, 0x30, x); put<float>(mat, 0x34, y);
        put<float>(mat, 0x38, z);
        put<void*>(buf, 0x00, g_vtable);
        put<float>(buf, 0x08, x); put<float>(buf, 0x0C, y);
        put<float>(buf, 0x10, z);              // simple transform
        put<void*>(buf, 0x18, mat);            // m_pMat
        put<uint16_t>(buf, 0x30, 100 + iter);  // RandomSeed
        put<int16_t>(buf, 0x32, 411);          // m_nModelIndex
        buf[0x5A] = 2 | (3 << 3);              // type vehicle, status 3
        put<float>(buf, 0x68, 0.1f);           // MoveSpeed
        put<float>(buf, 0x6C, 0.2f);
        // AutoPilot +0x4C0: node/link kosong, mode/mission 0
        put<uint16_t>(buf, 0x4C0, 0xFFFF);
        put<uint16_t>(buf, 0x4C4, 0xFFFF);
        put<uint16_t>(buf, 0x4C8, 0xFFFF);
        put<uint16_t>(buf, 0x4D4, 0xFFFF);
        put<uint16_t>(buf, 0x4D6, 0xFFFF);
        put<float>(buf, 0x4F8, 1.0f);          // SpeedMultiplier
        buf[0x500] = 13;                       // CruiseSpeed
        put<Vec3>(buf, 0x51C, Vec3{x + 30.0f, y + 40.0f, z});
        put<uint16_t>(buf, 0x59E, 0);          // ForcedRandomSeed
        buf[0x610] = 1;                        // createdBy random
        put<float>(buf, 0xB88, -1.0f);         // heli fixed-orient gate
        put<float>(buf, 0xBEC, z + 50.0f);     // heli desired height
        put<float>(buf, 0xBF4, 0.5f);          // plane desired heading
    }
};
// Bandingkan buffer+matrix; lane pointer dinormalisasi ke 0 dulu
// di salinan (m_pMat+0x18, driver+0x5A0, passengers+0x5A8..,
// pTargetEntity+0x550, pReferences+0x38).
void expectVeh(dt::Ctx& c, FakeVeh& a, FakeVeh& b, const char* what) {
    alignas(16) static uint8_t ca[kVehSize], cb[kVehSize];
    std::memcpy(ca, a.buf, kVehSize);
    std::memcpy(cb, b.buf, kVehSize);
    for (size_t off : {0x00u, 0x18u, 0x38u, 0x550u, 0x5A0u})
        put<void*>(ca, off, nullptr), put<void*>(cb, off, nullptr);
    c.expectMem(ca, cb, kVehSize, what);
    c.expectMem(a.mat, b.mat, sizeof a.mat, what);
}

// Fake model-info/col untuk semua model 0..4095 kedua sisi
// (preseden wave14; pwFakeModelInfos hanya 512 entri, kurang
// untuk model kendaraan 400..611).
alignas(16) uint8_t g_modelInfo[0x80];
alignas(16) uint8_t g_colModel[0x40];
void seedModelInfos(dt::Ctx& c) {
    std::memset(g_modelInfo, 0, sizeof g_modelInfo);
    std::memset(g_colModel, 0, sizeof g_colModel);
    // col bounds: minX+0x00 minY+0x04 maxX+0x0C maxY+0x10 radius+0x24
    put<float>(g_colModel, 0x00, -1.0f);
    put<float>(g_colModel, 0x04, -2.2f);
    put<float>(g_colModel, 0x0C, 1.0f);
    put<float>(g_colModel, 0x10, 2.2f);
    put<float>(g_colModel, 0x24, 2.5f);
    put<void*>(g_modelInfo, 0x30, g_colModel); // m_pColModel
    put<int32_t>(g_modelInfo, 0x6C, 0);        // m_vehicleType CAR
    G ptrs;
    if (!gpair(c, "_ZN10CModelInfo16ms_modelInfoPtrsE", 4096 * 8, ptrs))
        return;
    for (int i = 0; i < 4096; ++i) {
        put<void*>(ptrs.o, i * 8, g_modelInfo);
        put<void*>(ptrs.r, i * 8, g_modelInfo);
    }
    // TODO(integrator): simpan & restore isi lama ms_modelInfoPtrs
    // seperti Guards wave14; draft ini menimpa untuk satu case
    // forked-child saja.
}

// pwSeedPlayer dari test_platform_world (ped (120,220,10)).
void seedPlayer(dt::Ctx& c, int32_t wantedLevel) {
    alignas(16) static uint8_t ped[0x900];
    alignas(16) static uint8_t mat[0x48];
    alignas(16) static uint8_t playerData[0x40];
    alignas(16) static uint8_t wanted[0x40];
    alignas(16) static uint8_t intel[0x100];
    std::memset(ped, 0, sizeof ped);
    std::memset(mat, 0, sizeof mat);
    std::memset(playerData, 0, sizeof playerData);
    std::memset(wanted, 0, sizeof wanted);
    std::memset(intel, 0, sizeof intel);
    put<float>(mat, 0x00, 1.0f); put<float>(mat, 0x14, 1.0f);
    put<float>(mat, 0x28, 1.0f);
    put<float>(mat, 0x30, 120.0f); put<float>(mat, 0x34, 220.0f);
    put<float>(mat, 0x38, 10.0f);
    put<void*>(ped, 0x18, mat);
    put<float>(ped, 0x08, 120.0f); put<float>(ped, 0x0C, 220.0f);
    put<float>(ped, 0x10, 10.0f);
    ped[0x5A] = 3 | (3 << 3); // type ped
    put<void*>(ped, 0x538, intel);
    put<void*>(ped, 0x540, playerData);
    put<void*>(playerData, 0x00, wanted);
    put<int32_t>(wanted, 0x2C, wantedLevel);
    G players, focus;
    if (gpair(c, "_ZN6CWorld7PlayersE", 0x1D8 * 2, players)) {
        put<void*>(players.o, 0x00, ped);
        put<void*>(players.r, 0x00, ped);
        put<void*>(players.o, 0x08, wanted);
        put<void*>(players.r, 0x08, wanted);
        put<void*>(players.o, 0x1D8, nullptr);
        put<void*>(players.r, 0x1D8, nullptr);
    }
    if (gpair(c, "_ZN6CWorld13PlayerInFocusE", 1, focus))
        gput<uint8_t>(focus, 0, 0);
}

void seedTimer(dt::Ctx& c, uint32_t nowMs) {
    G t, prev, frame, step, scan;
    if (gpair(c, "_ZN6CTimer22m_snTimeInMillisecondsE", 4, t))
        gput<uint32_t>(t, 0, nowMs);
    if (gpair(c, "_ZN6CTimer30m_snPreviousTimeInMillisecondsE", 4, prev))
        gput<uint32_t>(prev, 0, nowMs);
    if (gpair(c, "_ZN6CTimer14m_FrameCounterE", 4, frame))
        gput<uint32_t>(frame, 0, 1000);
    if (gpair(c, "_ZN6CTimer12ms_fTimeStepE", 4, step))
        gput<float>(step, 0, 1.0f);
    if (gpair(c, "_ZN6CWorld19ms_nCurrentScanCodeE", 2, scan))
        gput<uint16_t>(scan, 0, 7);
}

void seedCommon(dt::Ctx& c, int32_t wantedLevel = 0) {
    seedModelInfos(c);
    seedPlayer(c, wantedLevel);
    seedTimer(c, 800000);
}

// ---- F2: daftar sektor buatan ----
struct PtrNode { void* item; PtrNode* next; };
struct FakeList {
    PtrNode nodes[8];
    void* head = nullptr; // CPtrList = head pointer saja
    void build(void** items, int n) {
        head = n ? static_cast<void*>(&nodes[0]) : nullptr;
        for (int i = 0; i < n; ++i) {
            nodes[i].item = items[i];
            nodes[i].next = i + 1 < n ? &nodes[i + 1] : nullptr;
        }
    }
};
void seedSectorEntity(FakeVeh& e, float x, float y, float z,
                      uint8_t type, bool flagBit0) {
    e.seed(x, y, z, 0.0f, 0);
    e.buf[0x5A] = type | (3 << 3);
    e.buf[0x28] = flagBit0 ? 1 : 0;      // gerbang sektor
    put<uint16_t>(e.buf, 0x48, 1);       // scan code != 7
}

// ---- F-pool read-only (IsPoliceVehicleInPursuit) ----
struct Pool {
    void* storage; unsigned char* flags; int size; int freeIndex;
    unsigned char owns, deal, pad[6];
};
static_assert(sizeof(Pool) == 0x20, "pool layout");
struct FakeVehPool {
    alignas(16) uint8_t storage[8 * kVehSize];
    unsigned char flags[64];
    Pool pool{};
    void** slot = nullptr;
    void* saved = nullptr;
    uint8_t* veh(int i) { return storage + i * kVehSize; }
    void reset() {
        std::memset(storage, 0, sizeof storage);
        for (int i = 0; i < 64; ++i) flags[i] = 0x80 | (i & 0x7F);
        pool = Pool{storage, flags, 8, 8, 0, 0, {}};
    }
    bool install(dt::Ctx& c, bool origSide) {
        const char* sym = "_ZN6CPools15ms_pVehiclePoolE";
        slot = origSide ? c.orig<void**>(sym) : c.rev<void**>(sym);
        if (!slot) { c.check(false, sym); return false; }
        saved = *slot;
        *slot = &pool;
        return true;
    }
    void restore() { if (slot) *slot = saved; slot = nullptr; }
};

// Out-param steer/gas/brake/handbrake, di-seed sentinel.
struct Pedals {
    float steer = -9, gas = -9, brake = -9;
    bool hand = true;
};
void expectPedals(dt::Ctx& c, const Pedals& a, const Pedals& b,
                  const char* what) {
    c.expectF32(a.steer, b.steer, what);
    c.expectF32(a.gas, b.gas, what);
    c.expectF32(a.brake, b.brake, what);
    c.expectEq(a.hand, b.hand, what);
}

} // namespace

// =================================================================
// Case 1: ChoosePoliceCarModel + IsPoliceVehicleInPursuit
// =================================================================
DT_TEST(platform, car_ctrl_a_1,
        "_ZN8CCarCtrl20ChoosePoliceCarModelEj",
        "_ZN8CCarCtrl24IsPoliceVehicleInPursuitEi") {
    seedCommon(c);
    // CStreamingInfo stride 0x14, m_status+0x10, 1=loaded.
    // Seed status model 280..530 kedua sisi (cop/swat/fbi/army/
    // bike 523) + CTheZones::m_CurrLevel; simpan-restore rentang.
    // TODO(integrator): gGenerateCopsOnBikes belum dipetakan
    // namanya; GetDefaultCopCarModel membacanya untuk flags==0.
    G info, level;
    bool haveInfo = gpair(c, "_ZN10CStreaming15ms_aInfoForModelE",
                          26316 * 0x14, info);
    if (gpair(c, "_ZN9CTheZones11m_CurrLevelE", 4, level))
        gput<int32_t>(level, 0, 1);
    if (haveInfo)
        for (int m = 280; m <= 530; ++m) {
            info.o[m * 0x14 + 0x10] = 1;
            info.r[m * 0x14 + 0x10] = 1;
        }
    using ChooseFn = int32_t (*)(uint32_t);
    ChooseFn fo, fr;
    if (c.pair("_ZN8CCarCtrl20ChoosePoliceCarModelEj", fo, fr))
        for (int32_t wanted : {0, 2, 4, 6}) {
            seedPlayer(c, wanted);
            for (uint32_t noBikes : {0u, 1u}) {
                std::srand(4242 + wanted);
                int32_t a = fo(noBikes);
                std::srand(4242 + wanted);
                int32_t b = fr(noBikes);
                c.expectEq(a, b, "ChoosePoliceCarModel");
            }
        }
    // IsPoliceVehicleInPursuit di atas F-pool read-only.
    using PursuitFn = bool (*)(int32_t);
    PursuitFn po, pr;
    if (c.pair("_ZN8CCarCtrl24IsPoliceVehicleInPursuitEi", po, pr)) {
        FakeVehPool poolO, poolR;
        poolO.reset(); poolR.reset();
        // slot0: law-enforcer (flags+0x568 bit0), DrivingMode 2,
        // dekat player (120,220,10); slot1: mode 0; slot2 kosong.
        for (FakeVehPool* p : {&poolO, &poolR}) {
            p->flags[0] = 1; p->flags[1] = 1;
            for (int i = 0; i < 2; ++i) {
                uint8_t* v = p->veh(i);
                put<float>(v, 0x08, 130.0f);
                put<float>(v, 0x0C, 220.0f);
                put<float>(v, 0x10, 10.0f);
                put<uint64_t>(v, 0x568, 1);
            }
            p->veh(0)[0x4EA] = 2;
            p->veh(1)[0x4EA] = 0;
        }
        if (poolO.install(c, true) && poolR.install(c, false)) {
            for (int32_t dist : {0, 5, 20, 1000})
                c.expectEq(po(dist), pr(dist),
                           "IsPoliceVehicleInPursuit");
        }
        poolO.restore(); poolR.restore();
    }
}

// =================================================================
// Case 2: sector-list Slow/Weave (F2)
// =================================================================
DT_TEST(platform, car_ctrl_a_2,
        "_ZN8CCarCtrl28SlowCarDownForCarsSectorListER8CPtrListP8CVehicleffffPff",
        "_ZN8CCarCtrl31SlowCarDownForObjectsSectorListER8CPtrListP8CVehicleffffPff",
        "_ZN8CCarCtrl26WeaveThroughCarsSectorListER8CPtrListP8CVehicleP9CPhysicalffffPfS6_",
        "_ZN8CCarCtrl26WeaveThroughPedsSectorListER8CPtrListP8CVehicleP9CPhysicalffffPfS6_",
        "_ZN8CCarCtrl29WeaveThroughObjectsSectorListER8CPtrListP8CVehicleffffPfS4_") {
    seedCommon(c);
    // MI roadblock globals kedua sisi.
    for (auto [sym, val] : {std::pair{"MI_ROADWORKBARRIER1", 1228},
                            {"MI_ROADBLOCKFUCKEDCAR1", 1229},
                            {"MI_ROADBLOCKFUCKEDCAR2", 1230}}) {
        G g;
        if (gpair(c, sym, 2, g)) gput<uint16_t>(g, 0, val);
        // TODO(integrator): nilai MI_* asli dari nm libGTASA;
        // yang penting kedua sisi sama + model entitas cocok.
    }
    using SlowFn = void (*)(void*, void*, float, float, float,
                            float, float*, float);
    using WeaveFn = void (*)(void*, void*, void*, float, float,
                             float, float, float*, float*);
    using WeaveObjFn = void (*)(void*, void*, float, float, float,
                                float, float*, float*);
    SlowFn slowCarsO, slowCarsR, slowObjO, slowObjR;
    WeaveFn weaveCarsO, weaveCarsR, weavePedsO, weavePedsR;
    WeaveObjFn weaveObjO, weaveObjR;
    bool ok = c.pair("_ZN8CCarCtrl28SlowCarDownForCarsSectorListER8CPtrListP8CVehicleffffPff", slowCarsO, slowCarsR);
    ok = c.pair("_ZN8CCarCtrl31SlowCarDownForObjectsSectorListER8CPtrListP8CVehicleffffPff", slowObjO, slowObjR) && ok;
    ok = c.pair("_ZN8CCarCtrl26WeaveThroughCarsSectorListER8CPtrListP8CVehicleP9CPhysicalffffPfS6_", weaveCarsO, weaveCarsR) && ok;
    ok = c.pair("_ZN8CCarCtrl26WeaveThroughPedsSectorListER8CPtrListP8CVehicleP9CPhysicalffffPfS6_", weavePedsO, weavePedsR) && ok;
    ok = c.pair("_ZN8CCarCtrl29WeaveThroughObjectsSectorListER8CPtrListP8CVehicleffffPfS4_", weaveObjO, weaveObjR) && ok;
    if (!ok) return;
    for (int iter = 0; iter < 20; ++iter) {
        FakeVeh vehO, vehR, entO[3], entR[3];
        vehO.seed(0, 0, 10, 0.3f, iter);
        vehR.seed(0, 0, 10, 0.3f, iter);
        // ent0 di dalam box depan, ent1 di luar box, ent2 = self-ish
        seedSectorEntity(entO[0], 5, 8, 10, 2, true);
        seedSectorEntity(entR[0], 5, 8, 10, 2, true);
        seedSectorEntity(entO[1], 500, 500, 10, 3, true);
        seedSectorEntity(entR[1], 500, 500, 10, 3, true);
        seedSectorEntity(entO[2], -3, 6, 10, 4, false);
        seedSectorEntity(entR[2], -3, 6, 10, 4, false);
        put<int16_t>(entO[2].buf, 0x32, 1228);
        put<int16_t>(entR[2].buf, 0x32, 1228);
        void* itemsO[3] = {entO[0].buf, entO[1].buf, entO[2].buf};
        void* itemsR[3] = {entR[0].buf, entR[1].buf, entR[2].buf};
        FakeList listO, listR;
        listO.build(itemsO, 3);
        listR.build(itemsR, 3);
        // scan-code di-reset tiap panggilan agar entitas tak
        // ter-skip panggilan berikutnya.
        auto resetScan = [&] {
            for (int i = 0; i < 3; ++i) {
                put<uint16_t>(entO[i].buf, 0x48, 1);
                put<uint16_t>(entR[i].buf, 0x48, 1);
            }
        };
        float speedO = 20, speedR = 20;
        resetScan();
        slowCarsO(&listO.head, vehO.buf, -14, -14, 14, 14, &speedO, 20);
        slowCarsR(&listR.head, vehR.buf, -14, -14, 14, 14, &speedR, 20);
        c.expectF32(speedO, speedR, "SlowCarDownForCarsSectorList");
        speedO = speedR = 20;
        resetScan();
        slowObjO(&listO.head, vehO.buf, -14, -14, 14, 14, &speedO, 20);
        slowObjR(&listR.head, vehR.buf, -14, -14, 14, 14, &speedR, 20);
        c.expectF32(speedO, speedR, "SlowCarDownForObjectsSectorList");
        float lO = -0.4f, rO = 0.4f, lR = -0.4f, rR = 0.4f;
        resetScan();
        weaveCarsO(&listO.head, vehO.buf, nullptr, -14, -14, 14, 14, &lO, &rO);
        weaveCarsR(&listR.head, vehR.buf, nullptr, -14, -14, 14, 14, &lR, &rR);
        c.expectF32(lO, lR, "WeaveThroughCarsSectorList L");
        c.expectF32(rO, rR, "WeaveThroughCarsSectorList R");
        lO = lR = -0.4f; rO = rR = 0.4f;
        resetScan();
        weavePedsO(&listO.head, vehO.buf, nullptr, -14, -14, 14, 14, &lO, &rO);
        weavePedsR(&listR.head, vehR.buf, nullptr, -14, -14, 14, 14, &lR, &rR);
        c.expectF32(lO, lR, "WeaveThroughPedsSectorList L");
        c.expectF32(rO, rR, "WeaveThroughPedsSectorList R");
        lO = lR = -0.4f; rO = rR = 0.4f;
        resetScan();
        weaveObjO(&listO.head, vehO.buf, -14, -14, 14, 14, &lO, &rO);
        weaveObjR(&listR.head, vehR.buf, -14, -14, 14, 14, &lR, &rR);
        c.expectF32(lO, lR, "WeaveThroughObjectsSectorList L");
        c.expectF32(rO, rR, "WeaveThroughObjectsSectorList R");
        expectVeh(c, vehO, vehR, "sector-list veh");
    }
}

// =================================================================
// Case 3: WeaveFor* + TriggerDogFightMoves
// =================================================================
DT_TEST(platform, car_ctrl_a_3,
        "_ZN8CCarCtrl16WeaveForOtherCarEP7CEntityP8CVehiclePfS4_",
        "_ZN8CCarCtrl11WeaveForPedEP7CEntityP8CVehiclePfS4_",
        "_ZN8CCarCtrl14WeaveForObjectEP7CEntityP8CVehiclePfS4_",
        "_ZN8CCarCtrl20TriggerDogFightMovesEP8CVehicleS1_") {
    seedCommon(c);
    using WeaveForFn = void (*)(void*, void*, float*, float*);
    using DogFn = void (*)(void*, void*);
    WeaveForFn wo, wr, po, pr, oo, orr;
    DogFn dfo, dfr;
    bool ok = c.pair("_ZN8CCarCtrl16WeaveForOtherCarEP7CEntityP8CVehiclePfS4_", wo, wr);
    ok = c.pair("_ZN8CCarCtrl11WeaveForPedEP7CEntityP8CVehiclePfS4_", po, pr) && ok;
    ok = c.pair("_ZN8CCarCtrl14WeaveForObjectEP7CEntityP8CVehiclePfS4_", oo, orr) && ok;
    ok = c.pair("_ZN8CCarCtrl20TriggerDogFightMovesEP8CVehicleS1_", dfo, dfr) && ok;
    if (!ok) return;
    for (int iter = 0; iter < 30; ++iter) {
        FakeVeh vehO, vehR, entO, entR;
        float hx = c.frand(-50, 50), hy = c.frand(-50, 50);
        vehO.seed(0, 0, 10, 0.2f, iter);
        vehR.seed(0, 0, 10, 0.2f, iter);
        entO.seed(hx, hy, 10, 1.0f, iter);
        entR.seed(hx, hy, 10, 1.0f, iter);
        for (auto [fo, fr, what] :
             {std::tuple{wo, wr, "WeaveForOtherCar"},
              {po, pr, "WeaveForPed"},
              {oo, orr, "WeaveForObject"}}) {
            float lO = -0.4f, rO = 0.4f, lR = -0.4f, rR = 0.4f;
            fo(entO.buf, vehO.buf, &lO, &rO);
            fr(entR.buf, vehR.buf, &lR, &rR);
            c.expectF32(lO, lR, what);
            c.expectF32(rO, rR, what);
        }
        std::srand(777 + iter);
        dfo(vehO.buf, entO.buf);
        std::srand(777 + iter);
        dfr(vehR.buf, entR.buf);
        expectVeh(c, vehO, vehR, "WeaveFor/DogFight veh");
    }
}

// =================================================================
// Case 4: steer darat/laut kelas A (out-param pedal)
// =================================================================
DT_TEST(platform, car_ctrl_a_4,
        "_ZN8CCarCtrl45SteerAICarWithPhysicsTryingToBlockTarget_StopEP8CVehicleffffPfS2_S2_Pb",
        "_ZN8CCarCtrl38SteerAIBoatWithPhysicsHeadingForTargetEP8CVehicleffPfS2_S2_",
        "_ZN8CCarCtrl37SteerAIBoatWithPhysicsAttackingPlayerEP8CVehiclePfS2_S2_Pb",
        "_ZN8CCarCtrl36SteerAIBoatWithPhysicsCirclingPlayerEP8CVehiclePfS2_S2_Pb",
        "_ZN8CCarCtrl38SteerAICarBlockingPlayerForwardAndBackEP8CVehiclePfS2_S2_Pb",
        "_ZN8CCarCtrl27SteerAICarParkPerpendicularEP8CVehiclePfS2_S2_Pb",
        "_ZN8CCarCtrl22SteerAICarParkParallelEP8CVehiclePfS2_S2_Pb") {
    seedCommon(c);
    using BlockStopFn = void (*)(void*, float, float, float, float,
                                 float*, float*, float*, bool*);
    using BoatHeadFn = void (*)(void*, float, float, float*,
                                float*, float*);
    using PedalFn = void (*)(void*, float*, float*, float*, bool*);
    BlockStopFn bso, bsr;
    BoatHeadFn bho, bhr;
    PedalFn bao, bar, bco, bcr, blo, blr, ppo, ppr, pao, par;
    bool ok = c.pair("_ZN8CCarCtrl45SteerAICarWithPhysicsTryingToBlockTarget_StopEP8CVehicleffffPfS2_S2_Pb", bso, bsr);
    ok = c.pair("_ZN8CCarCtrl38SteerAIBoatWithPhysicsHeadingForTargetEP8CVehicleffPfS2_S2_", bho, bhr) && ok;
    ok = c.pair("_ZN8CCarCtrl37SteerAIBoatWithPhysicsAttackingPlayerEP8CVehiclePfS2_S2_Pb", bao, bar) && ok;
    ok = c.pair("_ZN8CCarCtrl36SteerAIBoatWithPhysicsCirclingPlayerEP8CVehiclePfS2_S2_Pb", bco, bcr) && ok;
    ok = c.pair("_ZN8CCarCtrl38SteerAICarBlockingPlayerForwardAndBackEP8CVehiclePfS2_S2_Pb", blo, blr) && ok;
    ok = c.pair("_ZN8CCarCtrl27SteerAICarParkPerpendicularEP8CVehiclePfS2_S2_Pb", ppo, ppr) && ok;
    ok = c.pair("_ZN8CCarCtrl22SteerAICarParkParallelEP8CVehiclePfS2_S2_Pb", pao, par) && ok;
    if (!ok) return;
    for (int iter = 0; iter < 30; ++iter) {
        FakeVeh vehO, vehR;
        float tx = c.frand(-80, 80), ty = c.frand(-80, 80);
        vehO.seed(0, 0, 10, 0.4f, iter);
        vehR.seed(0, 0, 10, 0.4f, iter);
        // target parkir dekat untuk sebagian iterasi (cabang sampai)
        if (iter % 3 == 0) {
            put<Vec3>(vehO.buf, 0x51C, Vec3{0.5f, 0.5f, 10});
            put<Vec3>(vehR.buf, 0x51C, Vec3{0.5f, 0.5f, 10});
        }
        Pedals po, pr;
        bso(vehO.buf, tx, ty, 1, 2, &po.steer, &po.gas, &po.brake, &po.hand);
        bsr(vehR.buf, tx, ty, 1, 2, &pr.steer, &pr.gas, &pr.brake, &pr.hand);
        expectPedals(c, po, pr, "BlockTarget_Stop");
        po = pr = Pedals{};
        bho(vehO.buf, tx, ty, &po.steer, &po.gas, &po.brake);
        bhr(vehR.buf, tx, ty, &pr.steer, &pr.gas, &pr.brake);
        expectPedals(c, po, pr, "BoatHeadingForTarget");
        for (auto [fo, fr, what] :
             {std::tuple{bao, bar, "BoatAttackingPlayer"},
              {bco, bcr, "BoatCirclingPlayer"},
              {blo, blr, "BlockingPlayerForwardAndBack"},
              {ppo, ppr, "ParkPerpendicular"},
              {pao, par, "ParkParallel"}}) {
            po = pr = Pedals{};
            fo(vehO.buf, &po.steer, &po.gas, &po.brake, &po.hand);
            fr(vehR.buf, &pr.steer, &pr.gas, &pr.brake, &pr.hand);
            expectPedals(c, po, pr, what);
        }
        expectVeh(c, vehO, vehR, "steer ground veh");
    }
}

// =================================================================
// Case 5: heli kelas A (tulis field kontrol)
// =================================================================
DT_TEST(platform, car_ctrl_a_5,
        "_ZN8CCarCtrl29SteerAIHeliTowardsTargetCoorsEP11CAutomobile",
        "_ZN8CCarCtrl25SteerAIHeliToCrashAndBurnEP11CAutomobile",
        "_ZN8CCarCtrl25GetAIHeliToFlyInDirectionEP11CAutomobile",
        "_ZN8CCarCtrl25SteerAIHeliToFollowEntityEP11CAutomobile",
        "_ZN8CCarCtrl23SteerAIHeliAsPoliceHeliEP11CAutomobile",
        "_ZN8CCarCtrl31SteerAIHeliFlyingAwayFromPlayerEP11CAutomobile") {
    seedCommon(c);
    using VehFn = void (*)(void*);
    VehFn f[6][2];
    const char* syms[6] = {
        "_ZN8CCarCtrl29SteerAIHeliTowardsTargetCoorsEP11CAutomobile",
        "_ZN8CCarCtrl25SteerAIHeliToCrashAndBurnEP11CAutomobile",
        "_ZN8CCarCtrl25GetAIHeliToFlyInDirectionEP11CAutomobile",
        "_ZN8CCarCtrl25SteerAIHeliToFollowEntityEP11CAutomobile",
        "_ZN8CCarCtrl23SteerAIHeliAsPoliceHeliEP11CAutomobile",
        "_ZN8CCarCtrl31SteerAIHeliFlyingAwayFromPlayerEP11CAutomobile"};
    for (int i = 0; i < 6; ++i)
        if (!c.pair(syms[i], f[i][0], f[i][1])) return;
    for (int iter = 0; iter < 30; ++iter) {
        FakeVeh vehO, vehR, tgtO, tgtR;
        vehO.seed(0, 0, 60, 0.7f, iter);
        vehR.seed(0, 0, 60, 0.7f, iter);
        tgtO.seed(90, 120, 10, 0, iter);
        tgtR.seed(90, 120, 10, 0, iter);
        put<void*>(vehO.buf, 0x550, tgtO.buf);
        put<void*>(vehR.buf, 0x550, tgtR.buf);
        if (iter % 2) { // cabang fixed-orientation
            put<float>(vehO.buf, 0xB88, 1.2f);
            put<float>(vehR.buf, 0xB88, 1.2f);
        }
        for (int i = 0; i < 6; ++i) {
            std::srand(99 + iter);
            f[i][0](vehO.buf);
            std::srand(99 + iter);
            f[i][1](vehR.buf);
            expectVeh(c, vehO, vehR, syms[i]);
        }
    }
}

// =================================================================
// Case 6: heli/plane sisa kelas A
// =================================================================
DT_TEST(platform, car_ctrl_a_6,
        "_ZN8CCarCtrl17SteerAIHeliToLandEP11CAutomobile",
        "_ZN8CCarCtrl29SteerAIHeliToKeepEntityInViewEP11CAutomobile",
        "_ZN8CCarCtrl26SteerAIPlaneToCrashAndBurnEP11CAutomobile",
        "_ZN8CCarCtrl34FlyAIHeliToTarget_FixedOrientationEP5CHelif7CVectorb",
        "_ZN8CCarCtrl27FlyAIHeliInCertainDirectionEP5CHeliffb") {
    seedCommon(c);
    using VehFn = void (*)(void*);
    using FlyFixedFn = void (*)(void*, float, Vec3, bool);
    using FlyDirFn = void (*)(void*, float, float, bool);
    VehFn landO, landR, keepO, keepR, crashO, crashR;
    FlyFixedFn ffo, ffr;
    FlyDirFn fdo, fdr;
    bool ok = c.pair("_ZN8CCarCtrl17SteerAIHeliToLandEP11CAutomobile", landO, landR);
    ok = c.pair("_ZN8CCarCtrl29SteerAIHeliToKeepEntityInViewEP11CAutomobile", keepO, keepR) && ok;
    ok = c.pair("_ZN8CCarCtrl26SteerAIPlaneToCrashAndBurnEP11CAutomobile", crashO, crashR) && ok;
    ok = c.pair("_ZN8CCarCtrl34FlyAIHeliToTarget_FixedOrientationEP5CHelif7CVectorb", ffo, ffr) && ok;
    ok = c.pair("_ZN8CCarCtrl27FlyAIHeliInCertainDirectionEP5CHeliffb", fdo, fdr) && ok;
    if (!ok) return;
    for (int iter = 0; iter < 30; ++iter) {
        FakeVeh vehO, vehR, tgtO, tgtR;
        vehO.seed(10, 20, 80, -0.5f, iter);
        vehR.seed(10, 20, 80, -0.5f, iter);
        tgtO.seed(60, 90, 15, 0, iter);
        tgtR.seed(60, 90, 15, 0, iter);
        put<void*>(vehO.buf, 0x550, tgtO.buf);
        put<void*>(vehR.buf, 0x550, tgtR.buf);
        for (auto [fo, fr, what] :
             {std::tuple{landO, landR, "SteerAIHeliToLand"},
              {keepO, keepR, "SteerAIHeliToKeepEntityInView"},
              {crashO, crashR, "SteerAIPlaneToCrashAndBurn"}}) {
            std::srand(31337 + iter);
            fo(vehO.buf);
            std::srand(31337 + iter);
            fr(vehR.buf);
            expectVeh(c, vehO, vehR, what);
        }
        Vec3 target{70.0f, 110.0f, 40.0f};
        ffo(vehO.buf, 0.9f, target, iter % 2 == 0);
        ffr(vehR.buf, 0.9f, target, iter % 2 == 0);
        expectVeh(c, vehO, vehR, "FlyAIHeliToTarget_FixedOrientation");
        fdo(vehO.buf, -1.1f, 250.0f, true);
        fdr(vehR.buf, -1.1f, 250.0f, true);
        expectVeh(c, vehO, vehR, "FlyAIHeliInCertainDirection");
    }
}

} // namespace wave17_platform01_carctrl

// ==================================================================
// library2/02-game-service-billing: 20 kelas langsung
// (26 parsial + 53 tidak/JNI TIDAK masuk; case guard parsial
// tanpa klaim di draft dibuang seluruhnya).
// ==================================================================
namespace wave17_library2_gs_billing {

namespace {

using i32 = int32_t;
using u8 = unsigned char;

struct AchItem {
    char* id;
    bool unlocked;
    char pad_[3];
    i32 cur;
    i32 tot;
    char pad2_[4];
};
static_assert(sizeof(AchItem) == 0x18, "ach layout");

struct LbQuery {
    i32 queryId;
    i32 count;
    float* scores;
    char** names;
};
static_assert(sizeof(LbQuery) == 0x18, "lb layout");

struct Queries {
    i32 capacity;
    i32 count;
    void** data;
};
static_assert(sizeof(Queries) == 0x10, "queries layout");

struct PurchaseId {
    const char* id;
};
struct BillingItem {
    PurchaseId* id;
    bool purchased;
    bool hasEvent;
    char pad_[2];
    i32 eventType;
};
static_assert(sizeof(BillingItem) == 0x10, "billing layout");

template <typename T>
T* glob(dt::Ctx& c, bool origSide, const char* name) {
    return static_cast<T*>(origSide ? c.origFn(name) : c.revFn(name));
}

// Global seed wajib ada kedua sisi; kalau tidak, catat fail berlabel
// (integrator cek dynsym lib yang dimuat) dan hentikan case.
bool needGlobals(dt::Ctx& c, const char* const* names, int n) {
    for (int i = 0; i < n; ++i) {
        if (!c.origFn(names[i]) || !c.revFn(names[i])) {
            c.check(false, names[i]);
            return false;
        }
    }
    return true;
}

using VoidFn = void (*)();
using BoolStrFn = bool (*)(const char*);
using IntStrFn = int (*)(const char*);

void initGameService(dt::Ctx& c) {
    VoidFn o, r;
    if (c.pair("_Z19AND_GameServiceInitv", o, r)) {
        o();
        r();
    }
}
void initBilling(dt::Ctx& c) {
    VoidFn o, r;
    if (c.pair("_Z15AND_BillingInitv", o, r)) {
        o();
        r();
    }
}

// Seed items/numItems satu sisi; array malloc (BillingShutdown free),
// PurchaseId milik adapter dan hidup selama case.
struct BillingSeed {
    PurchaseId ids[3] = {{"sku_a"}, {"sku_b"}, {"sku_c"}};
    BillingItem* items = nullptr;
};
void seedBilling(dt::Ctx& c, bool origSide, BillingSeed& s) {
    s.items = static_cast<BillingItem*>(
        std::malloc(sizeof(BillingItem) * 3));
    for (int i = 0; i < 3; ++i) {
        s.items[i].id = &s.ids[i];
        s.items[i].purchased = (i == 1);
        s.items[i].hasEvent = false;
        s.items[i].eventType = 2;
    }
    *glob<BillingItem*>(c, origSide, "items") = s.items;
    *glob<i32>(c, origSide, "numItems") = 3;
}

} // namespace

// ---------------------------------------------------------------- init
DT_TEST(library2, gs_billing_init,
        "_Z15AND_BillingInitv",
        "_Z19AND_GameServiceInitv",
        "_Z26OS_BillingRestorePurchasesv",
        "_Z19AND_ResolveConflictPhiS_i",
        "_Z18WarGameServiceInitP7_JNIEnv") {
    const char* names[] = {"billingMutex", "gameServiceMutex"};
    if (!needGlobals(c, names, 2)) return;
    initBilling(c);
    initGameService(c);
    for (bool side : {true, false}) {
        for (const char* m : names) {
            void* mutex = *glob<void*>(c, side, m);
            c.check(mutex != nullptr, m);
            if (!mutex) continue;
            // Recursive: lock dua kali dari thread sama harus lolos.
            auto* pm = static_cast<pthread_mutex_t*>(mutex);
            c.expectEq(pthread_mutex_lock(pm), 0, "mutex lock 1");
            c.expectEq(pthread_mutex_lock(pm), 0, "mutex lock 2 recursive");
            c.expectEq(pthread_mutex_unlock(pm), 0, "mutex unlock 1");
            c.expectEq(pthread_mutex_unlock(pm), 0, "mutex unlock 2");
        }
    }
    // Stub kosong: hanya bukti jalan tanpa crash kedua sisi.
    VoidFn oRestore, rRestore;
    if (!c.pair("_Z26OS_BillingRestorePurchasesv", oRestore, rRestore))
        return;
    oRestore();
    rRestore();
    using ResolveFn = void (*)(u8*, int, u8*, int);
    ResolveFn oResolve, rResolve;
    if (!c.pair("_Z19AND_ResolveConflictPhiS_i", oResolve, rResolve))
        return;
    u8 buf[4] = {1, 2, 3, 4};
    oResolve(buf, 4, buf, 4);
    rResolve(buf, 4, buf, 4);
    using WarInitFn = void (*)(void*);
    WarInitFn oWarInit, rWarInit;
    if (!c.pair("_Z18WarGameServiceInitP7_JNIEnv", oWarInit, rWarInit))
        return;
    oWarInit(nullptr);
    rWarInit(nullptr);
    c.check(true, "empty stubs ran");
}

// ------------------------------------------------------- achievement cache
DT_TEST(library2, achievement_cache,
        "_Z24AND_OnAchievementsLoadediPPKcPbPiS3_",
        "_Z29AND_GameServiceGetAchievementPKc",
        "_Z36LIB_GameServiceIsAchievementUnlockedPKc",
        "_Z41LIB_GameServiceGetAchievementCurrentStepsPKc",
        "_Z39LIB_GameServiceGetAchievementTotalStepsPKc",
        "_Z24AND_ClearAchievementDatab") {
    initGameService(c);
    using LoadedFn = void (*)(int, const char**, bool*, int*, int*);
    using GetFn = AchItem* (*)(const char*);
    using ClearFn = void (*)(bool);
    LoadedFn oLoaded, rLoaded;
    GetFn oGet, rGet;
    BoolStrFn oUnlocked, rUnlocked;
    IntStrFn oCur, rCur, oTot, rTot;
    ClearFn oClear, rClear;
    if (!c.pair("_Z24AND_OnAchievementsLoadediPPKcPbPiS3_", oLoaded,
                rLoaded))
        return;
    if (!c.pair("_Z29AND_GameServiceGetAchievementPKc", oGet, rGet))
        return;
    if (!c.pair("_Z36LIB_GameServiceIsAchievementUnlockedPKc", oUnlocked,
                rUnlocked))
        return;
    if (!c.pair("_Z41LIB_GameServiceGetAchievementCurrentStepsPKc", oCur,
                rCur))
        return;
    if (!c.pair("_Z39LIB_GameServiceGetAchievementTotalStepsPKc", oTot,
                rTot))
        return;
    if (!c.pair("_Z24AND_ClearAchievementDatab", oClear, rClear)) return;

    const char* ids[] = {"ach_a", "ach_b", "ach_c"};
    bool unlocked[] = {true, false, true};
    int cur[] = {5, 0, 10};
    int tot[] = {5, 3, 10};
    oLoaded(3, ids, unlocked, cur, tot);
    rLoaded(3, ids, unlocked, cur, tot);
    for (const char* id : {"ach_a", "ach_b", "ach_c", "missing", ""}) {
        c.expectEq(oUnlocked(id), rUnlocked(id), "IsAchievementUnlocked");
        c.expectEq(oCur(id), rCur(id), "GetAchievementCurrentSteps");
        c.expectEq(oTot(id), rTot(id), "GetAchievementTotalSteps");
        AchItem* a = oGet(id);
        AchItem* b = rGet(id);
        c.check((a == nullptr) == (b == nullptr), "GetAchievement null");
        if (a && b) {
            c.check(std::strcmp(a->id, b->id) == 0, "GetAchievement id");
            c.expectEq(a->unlocked, b->unlocked, "GetAchievement unlocked");
            c.expectEq(a->cur, b->cur, "GetAchievement cur");
            c.expectEq(a->tot, b->tot, "GetAchievement tot");
        }
    }
    // Replace seluruh cache, lalu count 0.
    const char* one[] = {"ach_z"};
    bool un1[] = {false};
    int cur1[] = {1}, tot1[] = {2};
    oLoaded(1, one, un1, cur1, tot1);
    rLoaded(1, one, un1, cur1, tot1);
    c.expectEq(oCur("ach_a"), rCur("ach_a"), "replaced cache miss");
    c.expectEq(oCur("ach_z"), rCur("ach_z"), "replaced cache hit");
    oLoaded(0, ids, unlocked, cur, tot);
    rLoaded(0, ids, unlocked, cur, tot);
    c.expectEq(oCur("ach_z"), rCur("ach_z"), "count 0 cache");
    // Clear tanpa lock dan dengan lock (seed ulang di antaranya).
    oLoaded(3, ids, unlocked, cur, tot);
    rLoaded(3, ids, unlocked, cur, tot);
    oClear(false);
    rClear(false);
    c.expectEq(oUnlocked("ach_a"), rUnlocked("ach_a"), "clear no-lock");
    oLoaded(3, ids, unlocked, cur, tot);
    rLoaded(3, ids, unlocked, cur, tot);
    oClear(true);
    rClear(true);
    c.expectEq(oCur("ach_b"), rCur("ach_b"), "clear with lock");
    c.check(oGet("ach_b") == nullptr && rGet("ach_b") == nullptr,
            "clear empties cache");
}

// ------------------------------------------------------- leaderboard queue
DT_TEST(library2, leaderboard_queue,
        "_Z22AND_OnLeaderboardQueryiiPfPPKc",
        "_Z28LIB_LeaderboardQueryFinishediRP18LeaderboardQuerySt") {
    const char* names[] = {"queries"};
    if (!needGlobals(c, names, 1)) return;
    initGameService(c);
    using OnQueryFn = void (*)(int, int, float*, const char**);
    using FinishedFn = bool (*)(int, LbQuery*&);
    OnQueryFn oOn, rOn;
    FinishedFn oFin, rFin;
    if (!c.pair("_Z22AND_OnLeaderboardQueryiiPfPPKc", oOn, rOn)) return;
    if (!c.pair("_Z28LIB_LeaderboardQueryFinishediRP18LeaderboardQuerySt",
                oFin, rFin))
        return;
    float scores[] = {10.5f, -3.25f, 0.0f};
    const char* lbNames[] = {"alice", "bob", "cid"};
    oOn(7, 3, scores, lbNames);
    rOn(7, 3, scores, lbNames);
    oOn(8, 0, scores, lbNames); // count<1: arrays null
    rOn(8, 0, scores, lbNames);
    Queries* qo = glob<Queries>(c, true, "queries");
    Queries* qr = glob<Queries>(c, false, "queries");
    c.expectEq(qo->count, qr->count, "queries count after push");
    c.expectEq(qo->capacity, qr->capacity, "queries capacity growth");

    LbQuery* outO = nullptr;
    LbQuery* outR = nullptr;
    c.expectEq(oFin(99, outO), rFin(99, outR), "finished miss ret");
    c.check(outO == nullptr && outR == nullptr, "finished miss out");
    c.expectEq(oFin(7, outO), rFin(7, outR), "finished hit ret");
    if (outO && outR) {
        c.expectEq(outO->queryId, outR->queryId, "copy queryId quirk 0");
        c.expectEq(outO->count, outR->count, "copy count");
        c.expectMem(outO->scores, outR->scores, 3 * sizeof(float),
                    "copy scores");
        for (int i = 0; i < 3; ++i)
            c.check(std::strcmp(outO->names[i], outR->names[i]) == 0,
                    "copy names");
    }
    // count<1: entry terhapus, true, *out tak disentuh.
    LbQuery sentinel{};
    outO = &sentinel;
    outR = &sentinel;
    c.expectEq(oFin(8, outO), rFin(8, outR), "finished count0 ret");
    c.check(outO == &sentinel && outR == &sentinel,
            "finished count0 out untouched");
    c.expectEq(qo->count, qr->count, "queries count after removal");
    c.expectEq(oFin(7, outO), rFin(7, outR), "finished twice miss");
}

// --------------------------------------------------------- conflict handler
namespace {
struct ConflictRec {
    int calls = 0;
    int localSize = -1;
    int serverSize = -1;
    unsigned char local[8] = {};
    unsigned char server[8] = {};
};
ConflictRec g_rec;
void conflictHandler(u8* local, int localSize, u8* server, int serverSize,
                     u8** resolved, int* resolvedSize) {
    ++g_rec.calls;
    g_rec.localSize = localSize;
    g_rec.serverSize = serverSize;
    std::memcpy(g_rec.local, local, localSize < 8 ? localSize : 8);
    std::memcpy(g_rec.server, server, serverSize < 8 ? serverSize : 8);
    *resolved = local;
    *resolvedSize = localSize;
}
} // namespace

DT_TEST(library2, conflict_handler,
        "_Z33LIB_GameServiceSetConflictHandlerPFvPhiS_iPS_PiE",
        "_Z19AND_OnStateConflictPhiS_iPS_Pi") {
    using Handler = void (*)(u8*, int, u8*, int, u8**, int*);
    using SetFn = void (*)(Handler);
    using OnFn = void (*)(u8*, int, u8*, int, u8**, int*);
    SetFn oSet, rSet;
    OnFn oOn, rOn;
    if (!c.pair("_Z33LIB_GameServiceSetConflictHandlerPFvPhiS_iPS_PiE",
                oSet, rSet))
        return;
    if (!c.pair("_Z19AND_OnStateConflictPhiS_iPS_Pi", oOn, rOn)) return;
    u8 local[] = {1, 2, 3};
    u8 server[] = {9, 8, 7, 6};
    ConflictRec recO, recR;
    u8 *resO = nullptr, *resR = nullptr;
    int resSizeO = -1, resSizeR = -1;
    oSet(&conflictHandler);
    g_rec = ConflictRec{};
    oOn(local, 3, server, 4, &resO, &resSizeO);
    recO = g_rec;
    rSet(&conflictHandler);
    g_rec = ConflictRec{};
    rOn(local, 3, server, 4, &resR, &resSizeR);
    recR = g_rec;
    c.expectEq(recO.calls, recR.calls, "handler calls");
    c.expectEq(recO.localSize, recR.localSize, "handler localSize");
    c.expectEq(recO.serverSize, recR.serverSize, "handler serverSize");
    c.expectMem(recO.local, recR.local, 3, "handler local bytes");
    c.expectMem(recO.server, recR.server, 4, "handler server bytes");
    c.check(resO == local && resR == local, "resolved passthrough");
    c.expectEq(resSizeO, resSizeR, "resolved size");
}

// ------------------------------------------------------------- billing cache
DT_TEST(library2, billing_cache,
        "_Z18AND_BillingGetItemPKc",
        "_Z13AND_SkuChangePKci",
        "_Z21OS_BillingIsPurchasedPKc") {
    const char* names[] = {"items", "numItems", "billingMutex"};
    if (!needGlobals(c, names, 3)) return;
    initBilling(c);
    BillingSeed seedO, seedR;
    seedBilling(c, true, seedO);
    seedBilling(c, false, seedR);
    using GetItemFn = BillingItem* (*)(const char*);
    using SkuFn = void (*)(const char*, int);
    GetItemFn oGet, rGet;
    SkuFn oSku, rSku;
    BoolStrFn oPurchased, rPurchased;
    if (!c.pair("_Z18AND_BillingGetItemPKc", oGet, rGet)) return;
    if (!c.pair("_Z13AND_SkuChangePKci", oSku, rSku)) return;
    if (!c.pair("_Z21OS_BillingIsPurchasedPKc", oPurchased, rPurchased))
        return;
    for (const char* id : {"sku_a", "sku_b", "sku_c", "missing", ""}) {
        BillingItem* a = oGet(id);
        BillingItem* b = rGet(id);
        c.check((a == nullptr) == (b == nullptr), "BillingGetItem null");
        if (a && b) {
            c.expectEq(a - seedO.items, b - seedR.items,
                       "BillingGetItem index");
            c.expectEq(a->purchased, b->purchased, "item purchased");
            c.expectEq(a->eventType, b->eventType, "item eventType");
        }
        c.expectEq(oPurchased(id), rPurchased(id), "BillingIsPurchased");
    }
    oSku("sku_a", 0);
    rSku("sku_a", 0);
    oSku("missing", 1); // no-op
    rSku("missing", 1);
    oSku("sku_c", 4);
    rSku("sku_c", 4);
    for (int i = 0; i < 3; ++i) {
        c.expectEq(seedO.items[i].hasEvent, seedR.items[i].hasEvent,
                   "SkuChange hasEvent");
        c.expectEq(seedO.items[i].eventType, seedR.items[i].eventType,
                   "SkuChange eventType");
    }
}

// ---------------------------------------------------------------- shutdowns
DT_TEST(library2, gs_shutdown,
        "_Z23AND_GameServiceShutdownv") {
    const char* names[] = {"billingMutex", "gameServiceMutex",
                           "achievements", "achievementCount"};
    if (!needGlobals(c, names, 4)) return;
    initBilling(c);
    initGameService(c);
    // Seed cache agar clear-nya teramati.
    using LoadedFn = void (*)(int, const char**, bool*, int*, int*);
    LoadedFn oLoaded, rLoaded;
    if (!c.pair("_Z24AND_OnAchievementsLoadediPPKcPbPiS3_", oLoaded,
                rLoaded))
        return;
    const char* ids[] = {"ach_a"};
    bool unlocked[] = {true};
    int cur[] = {1}, tot[] = {1};
    oLoaded(1, ids, unlocked, cur, tot);
    rLoaded(1, ids, unlocked, cur, tot);
    void* billingO = *glob<void*>(c, true, "billingMutex");
    void* billingR = *glob<void*>(c, false, "billingMutex");
    VoidFn oShutdown, rShutdown;
    if (!c.pair("_Z23AND_GameServiceShutdownv", oShutdown, rShutdown))
        return;
    oShutdown();
    rShutdown();
    // Quirk: billingMutex dihancurkan tapi pointer tak di-null;
    // gameServiceMutex tak disentuh. Jangan sentuh billing sesudah ini.
    c.check(*glob<void*>(c, true, "billingMutex") == billingO,
            "gs shutdown billingMutex dangling orig");
    c.check(*glob<void*>(c, false, "billingMutex") == billingR,
            "gs shutdown billingMutex dangling rev");
    c.check(*glob<void*>(c, true, "achievements") == nullptr &&
                *glob<void*>(c, false, "achievements") == nullptr,
            "gs shutdown cache cleared");
    c.expectEq(*glob<i32>(c, true, "achievementCount"),
               *glob<i32>(c, false, "achievementCount"),
               "gs shutdown achievementCount");
}

DT_TEST(library2, billing_shutdown,
        "_Z19AND_BillingShutdownv") {
    const char* names[] = {"items", "numItems", "billingMutex"};
    if (!needGlobals(c, names, 3)) return;
    initBilling(c);
    BillingSeed seedO, seedR;
    seedBilling(c, true, seedO);
    seedBilling(c, false, seedR);
    VoidFn oShutdown, rShutdown;
    if (!c.pair("_Z19AND_BillingShutdownv", oShutdown, rShutdown))
        return;
    oShutdown(); // free items seedO
    rShutdown(); // free items seedR
    for (bool side : {true, false}) {
        c.check(*glob<void*>(c, side, "items") == nullptr,
                "billing shutdown items null");
        c.expectEq(*glob<i32>(c, side, "numItems"), 0,
                   "billing shutdown numItems");
        c.check(*glob<void*>(c, side, "billingMutex") == nullptr,
                "billing shutdown mutex null");
    }
}

} // namespace wave17_library2_gs_billing

// ==================================================================
// pedvehicle/04-water-train: kategori bisa-A/B 59, tetapi 20
// sudah ter-cover DT_TEST existing dalam 3 case -> ketiga case
// itu dibuang seluruhnya, tersisa 39 klaim baru dalam 7 case.
// Parsial/tidak-bisa TIDAK masuk; cabang flush render-buffer
// parsial di luar draft. Ejaan global TheCamera (_ZN7CCamera
// 9TheCameraE vs _Z9TheCamera) BELUM TERBUKTI: draft mencoba
// kedua ejaan per sisi dan gagal tercatat bila tidak ketemu.
// ==================================================================
namespace wave17_pedveh04_water_train {

namespace {

// ----------------------------------------------------------------
// ABI mirrors (layout dari header source, VALIDATE_* di sana).
// ----------------------------------------------------------------
struct Vec3 { float x, y, z; };
struct Vec2 { float x, y; };
// CRenPar 0x10: z/big/small/flowX/flowY/pad[2]; by-value di
// register s + 1 lane int (flow+pad) -- struct 16 byte ini
// persis ABI-nya (HFA tidak berlaku, ada int8 di ekor).
struct RenPar {
    float z, big, small;
    int8_t flowX, flowY;
    uint8_t pad[2];
};
static_assert(sizeof(RenPar) == 0x10, "CRenPar");
// CWaterVertex 0x14, CWaterQuad 0xA, CWaterTriangle 0x8.
struct WaterVertex {
    int16_t x, y;
    RenPar p;
};
static_assert(sizeof(WaterVertex) == 0x14, "CWaterVertex");
struct WaterQuad { int16_t idx[4]; uint16_t flags; };
struct WaterTriangle { int16_t idx[3]; uint16_t flags; };
static_assert(sizeof(WaterQuad) == 0xA, "CWaterQuad");
static_assert(sizeof(WaterTriangle) == 0x8, "CWaterTriangle");
// CTrainDoor 0x18 (TrainDoor.h).
struct TrainDoor {
    float fMaxTrans, fMinTrans;
    uint8_t bPositive, doorState, nAxes, pad;
    float trans, prevTrans, transVel;
};
static_assert(sizeof(TrainDoor) == 0x18, "CTrainDoor");
// CTrainNode 0xA (Train.h): coor x8, LengthFromStart = len*3.
struct TrainNode {
    int16_t x, y, z;
    uint16_t lengthFromStart;
    uint8_t lighting;
    uint8_t lightingCalculated;
};
static_assert(sizeof(TrainNode) == 0xA, "CTrainNode");
// TempVertex stride 0x24 (WaterLevel.cpp): pos/normal/colour/uv.
struct TempVertex {
    float x, y, z, nx, ny, nz;
    uint32_t colour;
    float u, v;
};
static_assert(sizeof(TempVertex) == 0x24, "TempVertex");

template <typename T> void put(unsigned char* p, size_t off, T v) {
    std::memcpy(p + off, &v, sizeof(T));
}
template <typename T> T get(const unsigned char* p, size_t off) {
    T v;
    std::memcpy(&v, p + off, sizeof(T));
    return v;
}
void fillPat(unsigned char* p, size_t n, unsigned seed) {
    for (size_t i = 0; i < n; ++i)
        p[i] = static_cast<unsigned char>(seed + i * 37 + (i >> 3));
}

// Satu global dua-salinan: po = original, pr = rev_.
struct Glob {
    unsigned char* po = nullptr;
    unsigned char* pr = nullptr;
    size_t size = 0;
    bool resolve(dt::Ctx& c, const char* sym, size_t n) {
        po = c.orig<unsigned char*>(sym);
        pr = c.rev<unsigned char*>(sym);
        size = n;
        if (!po || !pr) {
            c.check(false, sym);
            return false;
        }
        return true;
    }
    // Seed kedua salinan dari pola yang sama.
    void seed(const void* data) {
        std::memcpy(po, data, size);
        std::memcpy(pr, data, size);
    }
    void seedZero() {
        std::memset(po, 0, size);
        std::memset(pr, 0, size);
    }
    // Seed pola deterministik yang sama ke kedua salinan.
    void seedPat(unsigned seed) {
        fillPat(po, size, seed);
        fillPat(pr, size, seed);
    }
    void expectSame(dt::Ctx& c, const char* what) const {
        c.expectMem(po, pr, size, what);
    }
};

// Global bersama satu salinan (extern tanpa definisi
// reversed) tidak memakai struct khusus: seed sekali,
// pulihkan sesudahnya, hanya untuk global yang dibaca
// fungsi yang diuji (currArea/WindClipped/Players).
// Buffer render yang dulu dikira bersama ternyata dua
// salinan; lihat RenderShared di bawah.

// TheCamera dua ejaan (lihat header draft).
bool resolveCamera(dt::Ctx& c, unsigned char*& po,
                   unsigned char*& pr) {
    po = c.orig<unsigned char*>("_ZN7CCamera9TheCameraE");
    if (!po) po = c.orig<unsigned char*>("_Z9TheCamera");
    pr = c.rev<unsigned char*>("_ZN7CCamera9TheCameraE");
    if (!pr) pr = c.rev<unsigned char*>("_Z9TheCamera");
    if (!po || !pr || po == pr) {
        c.check(false, "TheCamera resolve");
        return false;
    }
    return true;
}
// Seed kamera: m_pMat (+0x18) null -> pos di +0x8;
// m_sphereMapRadius +0x96C (Camera.h) untuk IsSphereVisible
// jalur radius; DistanceToWater +0xE8 dibiarkan pola.
void seedCamera(unsigned char* cam, float x, float y, float z,
                float sphereRadius) {
    std::memset(cam, 0, 0xDB0);
    put<Vec3>(cam, 0x8, Vec3{x, y, z});
    put<float>(cam, 0x96C, sphereRadius);
}

// ----------------------------------------------------------------
// State CWaterLevel dua sisi.
// ----------------------------------------------------------------
struct WaterSide {
    Glob numTri, numQuad, numVert, triangles, quads, vertices;
    Glob blocks, blockList, listElems, numOutside, outsideX, outsideY;
    Glob flowX, flowY, desiredFlowX, desiredFlowY;
    Glob configuration, timeOffset, waterFog, msWaterFog;
    bool resolve(dt::Ctx& c) {
        bool ok = true;
        ok = numTri.resolve(c, "_ZN11CWaterLevel22m_nNumOfWaterTrianglesE", 4) && ok;
        ok = numQuad.resolve(c, "_ZN11CWaterLevel18m_nNumOfWaterQuadsE", 4) && ok;
        ok = numVert.resolve(c, "_ZN11CWaterLevel21m_nNumOfWaterVerticesE", 4) && ok;
        ok = triangles.resolve(c, "_ZN11CWaterLevel12m_aTrianglesE", 6 * 0x8) && ok;
        ok = quads.resolve(c, "_ZN11CWaterLevel8m_aQuadsE", 301 * 0xA) && ok;
        ok = vertices.resolve(c, "_ZN11CWaterLevel11m_aVerticesE", 1021 * 0x14) && ok;
        ok = blocks.resolve(c, "_ZN11CWaterLevel30m_QuadsAndTrianglesInEachBlockE", 12 * 12 * 2) && ok;
        ok = blockList.resolve(c, "_ZN11CWaterLevel23m_QuadsAndTrianglesListE", 700 * 2) && ok;
        ok = listElems.resolve(c, "_ZN11CWaterLevel33m_ElementsOnQuadsAndTrianglesListE", 4) && ok;
        ok = numOutside.resolve(c, "_ZN11CWaterLevel35m_NumBlocksOutsideWorldToBeRenderedE", 4) && ok;
        ok = outsideX.resolve(c, "_ZN11CWaterLevel33m_BlocksToBeRenderedOutsideWorldXE", 70 * 2) && ok;
        ok = outsideY.resolve(c, "_ZN11CWaterLevel33m_BlocksToBeRenderedOutsideWorldYE", 70 * 2) && ok;
        ok = flowX.resolve(c, "_ZN11CWaterLevel14m_CurrentFlowXE", 4) && ok;
        ok = flowY.resolve(c, "_ZN11CWaterLevel14m_CurrentFlowYE", 4) && ok;
        ok = desiredFlowX.resolve(c, "_ZN11CWaterLevel21m_CurrentDesiredFlowXE", 4) && ok;
        ok = desiredFlowY.resolve(c, "_ZN11CWaterLevel21m_CurrentDesiredFlowYE", 4) && ok;
        ok = configuration.resolve(c, "_ZN11CWaterLevel21m_nWaterConfigurationE", 4) && ok;
        ok = timeOffset.resolve(c, "_ZN11CWaterLevel18m_nWaterTimeOffsetE", 4) && ok;
        ok = waterFog.resolve(c, "_ZN11CWaterLevel11m_bWaterFogE", 1) && ok;
        ok = msWaterFog.resolve(c, "_ZN11CWaterLevel11ms_WaterFogE", 0x348) && ok;
        return ok;
    }
    // Tabel kosong + pola di ekor array supaya tulis liar
    // ketahuan. m_bWaterFog=1 (init .data), konfigurasi 0.
    void seedEmpty() {
        numTri.seedZero(); numQuad.seedZero(); numVert.seedZero();
        unsigned char pat[1021 * 0x14];
        fillPat(pat, sizeof pat, 0x31);
        vertices.seed(pat);
        fillPat(pat, 301 * 0xA, 0x57);
        quads.seed(pat);
        fillPat(pat, 6 * 0x8, 0x71);
        triangles.seed(pat);
        blocks.seedZero(); blockList.seedZero(); listElems.seedZero();
        numOutside.seedZero(); outsideX.seedZero(); outsideY.seedZero();
        flowX.seedZero(); flowY.seedZero();
        desiredFlowX.seedZero(); desiredFlowY.seedZero();
        configuration.seedZero(); timeOffset.seedZero();
        const uint8_t fog = 1;
        waterFog.seed(&fog);
        msWaterFog.seedZero();
    }
    void expectSame(dt::Ctx& c, const char* what) const {
        numTri.expectSame(c, what); numQuad.expectSame(c, what);
        numVert.expectSame(c, what);
        // Hanya entri terpakai + 2 ekor pola; bandingkan penuh
        // tetap murah (< 24 KB) dan menangkap tulis liar.
        vertices.expectSame(c, what);
        quads.expectSame(c, what);
        triangles.expectSame(c, what);
        blocks.expectSame(c, what);
        blockList.expectSame(c, what);
        listElems.expectSame(c, what);
        numOutside.expectSame(c, what);
        outsideX.expectSame(c, what);
        outsideY.expectSame(c, what);
        msWaterFog.expectSame(c, what);
    }
};

// CTimer + CWeather dua salinan (gelombang).
struct WaveGlobals {
    Glob timeMs, wavyness, sunGlare;
    bool resolve(dt::Ctx& c) {
        bool ok = true;
        ok = timeMs.resolve(c, "_ZN6CTimer22m_snTimeInMillisecondsE", 4) && ok;
        ok = wavyness.resolve(c, "_ZN8CWeather8WavynessE", 4) && ok;
        ok = sunGlare.resolve(c, "_ZN8CWeather8SunGlareE", 4) && ok;
        return ok;
    }
    void seed(uint32_t t, float wavy, float glare) {
        timeMs.seed(&t);
        wavyness.seed(&wavy);
        sunGlare.seed(&glare);
    }
};

// Buffer render + global render: DUA salinan (batch20).
// Dulu struct ini SharedGlob orig-saja dengan pola
// seed->orig->snapshot->seed ulang->rev, berdasar asumsi rev
// mengikat salinan original. Asumsi itu basi: source
// WaterLevel.cpp kini mendefinisikan storage asm-label untuk
// semua global ini, jadi libdtrev punya rev_<nama> sendiri
// (TERAMATI nm libdtrev.so: rev_TempVertexBuffer dkk) dan
// panggilan rev tidak pernah menyentuh buffer original --
// snapshot orig sesudah rev hanya mengukur seed. Pola benar
// sama seperti Glob lain: seed kedua salinan identik, orig
// menulis salinan orig, rev menulis salinan rev, bandingkan
// kedua salinan langsung. Global yang BENAR-BENAR bersama
// (extern tanpa definisi reversed: gpWaterTex/gpSeaBedTex/
// gpWaterWakeTex, CGame::currArea, CWeather::WindClipped,
// CWorld::Players/PlayerInFocus) hanya dibaca fungsi yang
// diuji di sini (flush render tidak terpicu: counter dijaga
// jauh di bawah ambang), jadi di-seed sekali + dipulihkan.
struct RenderShared {
    Glob tempVerts, tempIndices, vertsStored, indicesStored;
    Glob colourR, colourG, colourB, colourIndex;
    Glob waterColor, waterColorDebug, alphaMain;
    Glob shiftU, shiftV, shiftSecondU, shiftSecondV;
    Glob shiftHighU, shiftHighV, splitBigPolys;
    Glob curShiftU, curShiftV, curShiftSecondU, curShiftSecondV;
    Glob detailedDist;
    // CameraRangeMinX/MaxX/MinY/MaxY adalah 4 simbol terpisah.
    Glob rangeMinX, rangeMaxX, rangeMinY, rangeMaxY;
    Glob vecNormal;
    bool resolve(dt::Ctx& c) {
        bool ok = true;
        // Kapasitas buffer: counter flush di 0x7FC/0xFF9, jadi
        // banding 0x800 vertex / 0x1000 index cukup untuk
        // semua input draft (dijaga kecil).
        ok = tempVerts.resolve(c, "TempVertexBuffer", 0x800 * 0x24) && ok;
        ok = tempIndices.resolve(c, "TempBufferRenderIndexList", 0x1000 * 2) && ok;
        ok = vertsStored.resolve(c, "TempBufferVerticesStored", 4) && ok;
        ok = indicesStored.resolve(c, "TempBufferIndicesStored", 4) && ok;
        ok = colourR.resolve(c, "TempColourBufferR", 0x800) && ok;
        ok = colourG.resolve(c, "TempColourBufferG", 0x800) && ok;
        ok = colourB.resolve(c, "TempColourBufferB", 0x800) && ok;
        ok = colourIndex.resolve(c, "TempColourBufferIndex", 4) && ok;
        ok = waterColor.resolve(c, "WaterColor", 4) && ok;
        ok = waterColorDebug.resolve(c, "WaterColorDebug", 4) && ok;
        ok = alphaMain.resolve(c, "AlphaMain", 4) && ok;
        ok = shiftU.resolve(c, "TextureShiftU", 4) && ok;
        ok = shiftV.resolve(c, "TextureShiftV", 4) && ok;
        ok = shiftSecondU.resolve(c, "TextureShiftSecondU", 4) && ok;
        ok = shiftSecondV.resolve(c, "TextureShiftSecondV", 4) && ok;
        ok = shiftHighU.resolve(c, "TextureShiftHighLightU", 4) && ok;
        ok = shiftHighV.resolve(c, "TextureShiftHighLightV", 4) && ok;
        ok = curShiftU.resolve(c, "CurrentTextureShiftU", 4) && ok;
        ok = curShiftV.resolve(c, "CurrentTextureShiftV", 4) && ok;
        ok = curShiftSecondU.resolve(c, "CurrentTextureShiftSecondU", 4) && ok;
        ok = curShiftSecondV.resolve(c, "CurrentTextureShiftSecondV", 4) && ok;
        ok = splitBigPolys.resolve(c, "bSplitBigPolys", 1) && ok;
        ok = detailedDist.resolve(c, "DETAILEDWATERDIST", 4) && ok;
        ok = rangeMinX.resolve(c, "CameraRangeMinX", 4) && ok;
        ok = rangeMaxX.resolve(c, "CameraRangeMaxX", 4) && ok;
        ok = rangeMinY.resolve(c, "CameraRangeMinY", 4) && ok;
        ok = rangeMaxY.resolve(c, "CameraRangeMaxY", 4) && ok;
        ok = vecNormal.resolve(c, "VecForWaterNormalCalculation", 12) && ok;
        return ok;
    }
    // Seed deterministik kedua salinan; normal stale di
    // TempVertex ikut pola (TU tidak pernah menulis normal,
    // jadi pola harus sama di kedua salinan).
    void seed(int32_t rangeMin, int32_t rangeMax, bool splitBig) {
        tempVerts.seedPat(0x23);
        tempIndices.seedPat(0x45);
        const int32_t zero = 0;
        vertsStored.seed(&zero);
        indicesStored.seed(&zero);
        colourR.seedPat(0x11);
        colourG.seedPat(0x22);
        colourB.seedPat(0x33);
        colourIndex.seed(&zero);
        const uint32_t wc = 0xFF804020u, wcd = 0xFF102030u;
        waterColor.seed(&wc);
        waterColorDebug.seed(&wcd);
        const int32_t alpha = 160;
        alphaMain.seed(&alpha);
        const float shifts[8] = {0.125f, 0.25f, 0.375f, 0.5f,
                                 0.625f, 0.75f, 0.5f, 0.5f};
        shiftU.seed(&shifts[0]);
        shiftV.seed(&shifts[1]);
        shiftSecondU.seed(&shifts[2]);
        shiftSecondV.seed(&shifts[3]);
        shiftHighU.seed(&shifts[4]);
        shiftHighV.seed(&shifts[5]);
        // Current* init .data 0.5 di kedua salinan; di-seed
        // eksplisit agar skenario berurutan tidak basi.
        curShiftU.seed(&shifts[6]);
        curShiftV.seed(&shifts[6]);
        curShiftSecondU.seed(&shifts[7]);
        curShiftSecondV.seed(&shifts[7]);
        const uint8_t split = splitBig ? 1 : 0;
        splitBigPolys.seed(&split);
        const int32_t dist = 48;
        detailedDist.seed(&dist);
        rangeMinX.seed(&rangeMin);
        rangeMaxX.seed(&rangeMax);
        rangeMinY.seed(&rangeMin);
        rangeMaxY.seed(&rangeMax);
        const Vec3 vn{9.f, 9.f, 9.f};
        vecNormal.seed(&vn);
    }
    void expectSame(dt::Ctx& c, const char* what) const {
        tempVerts.expectSame(c, what);
        tempIndices.expectSame(c, what);
        vertsStored.expectSame(c, what);
        indicesStored.expectSame(c, what);
        colourR.expectSame(c, what);
        colourG.expectSame(c, what);
        colourB.expectSame(c, what);
        colourIndex.expectSame(c, what);
        waterColor.expectSame(c, what);
        alphaMain.expectSame(c, what);
        shiftU.expectSame(c, what);
        shiftV.expectSame(c, what);
        shiftSecondU.expectSame(c, what);
        shiftSecondV.expectSame(c, what);
        shiftHighU.expectSame(c, what);
        shiftHighV.expectSame(c, what);
        curShiftU.expectSame(c, what);
        curShiftV.expectSame(c, what);
        curShiftSecondU.expectSame(c, what);
        curShiftSecondV.expectSame(c, what);
        splitBigPolys.expectSame(c, what);
        detailedDist.expectSame(c, what);
        rangeMinX.expectSame(c, what);
        rangeMaxX.expectSame(c, what);
        rangeMinY.expectSame(c, what);
        rangeMaxY.expectSame(c, what);
        vecNormal.expectSame(c, what);
    }
};

RenPar rp(float z, float big, float small, int flowX = 0,
          int flowY = 0) {
    RenPar r{z, big, small, static_cast<int8_t>(flowX),
             static_cast<int8_t>(flowY), {0x5A, 0xC3}};
    return r;
}

} // namespace

// ----------------------------------------------------------------
// Batch20 split (antrean7 next-queue batch19, a2 §3 langkah
// 1-2): 7 case berkelompok pedvehicle_water_train (39 klaim)
// dipecah jadi 39 case per-simbol, klaim yang sama persis,
// seed/orakel yang sama per fungsi. Satu crash kini hanya
// menggagalkan simbolnya sendiri (tiap case fork terpisah),
// dan pass tidak lagi menaikkan simbol yang tidak dipanggil
// case itu. Ketergantungan antar-fungsi klaim dihilangkan:
// Fill/Mark/BlockHit tidak lagi dibangun lewat AddVertex/
// Quad/Triangle/AddToList, melainkan seed tabel langsung
// (seedPolyTables/seedMarkBlocks) yang meniru keadaan hasil
// urutan lama termasuk entri manual AddToList untuk Fill.
// Panggilan internal fungsi yang diuji (Quad->AddVertex,
// BlockHit->Mark, dispatch->high-detail/flat/split,
// GetWaterLevel->NoWaves/gelombang) tetap bagian fungsi itu.
// Global dua-salinan di-seed identik kedua sisi; global
// bersama satu salinan (currArea/WindClipped/Players) hanya
// dibaca di sini: seed sekali, pulihkan sesudahnya.
// ----------------------------------------------------------------
namespace {

// Tabel poli sintetis langsung: quad0 normal z0..3, quad1
// interior z1000, quad2 invisible, quad3 limited-depth;
// tri0 normal, tri1 interior, tri2 invisible.
void seedPolyTables(WaterSide& w) {
    w.seedEmpty();
    const WaterVertex verts[12] = {
        {-1000, -1000, rp(0.f, 1.f, 0.5f)},
        {-500, -1000, rp(1.f, 1.f, 0.5f)},
        {-1000, -500, rp(2.f, 1.f, 0.5f)},
        {-500, -500, rp(3.f, 1.f, 0.5f)},
        {0, 0, rp(0.f, 2.f, 1.f)},
        {400, 0, rp(1.f, 2.f, 1.f)},
        {0, 400, rp(2.f, 2.f, 1.f)},
        {-2500, 2000, rp(1000.f, 1.f, 1.f)},
        {-2000, 2000, rp(1000.f, 1.f, 1.f)},
        {-2500, 2500, rp(1000.f, 1.f, 1.f)},
        {-2000, 2500, rp(1000.f, 1.f, 1.f)},
        {500, 500, rp(0.f, 1.f, 1.f)},
    };
    std::memcpy(w.vertices.po, verts, sizeof verts);
    std::memcpy(w.vertices.pr, verts, sizeof verts);
    const WaterQuad quads[4] = {
        {{0, 1, 2, 3}, 0x0},
        {{7, 8, 9, 10}, 0x0},
        {{0, 1, 2, 3}, 0x2}, // invisible
        {{4, 5, 6, 11}, 0x4}, // limited-depth
    };
    std::memcpy(w.quads.po, quads, sizeof quads);
    std::memcpy(w.quads.pr, quads, sizeof quads);
    const WaterTriangle tris[3] = {
        {{4, 5, 6}, 0x0},
        {{7, 8, 9}, 0x0},
        {{4, 5, 6}, 0x2}, // invisible
    };
    std::memcpy(w.triangles.po, tris, sizeof tris);
    std::memcpy(w.triangles.pr, tris, sizeof tris);
    const int32_t nq = 4, nt = 3, nv = 12;
    w.numQuad.seed(&nq);
    w.numTri.seed(&nt);
    w.numVert.seed(&nv);
}

void setBlockBoth(WaterSide& w, int bx, int by, uint16_t v) {
    put<uint16_t>(w.blocks.po, (bx * 12 + by) * 2, v);
    put<uint16_t>(w.blocks.pr, (bx * 12 + by) * 2, v);
}

// Keadaan blok untuk Mark/BlockHit: tag3 list campuran
// quad/tri normal+interior, tag1 invisible, tag2 invisible,
// tag1 interior.
void seedMarkBlocks(WaterSide& w) {
    seedPolyTables(w);
    setBlockBoth(w, 6, 6, 0xC000); // tag3 list @0
    const uint16_t list[5] = {0x4000, 0x8000, 0x4001, 0x8001, 0};
    std::memcpy(w.blockList.po, list, sizeof list);
    std::memcpy(w.blockList.pr, list, sizeof list);
    const int32_t elems = 5;
    w.listElems.seed(&elems);
    setBlockBoth(w, 4, 4, 0x4002); // tag1 quad2 invisible
    setBlockBoth(w, 0, 0, 0x8002); // tag2 tri2 invisible
    setBlockBoth(w, 11, 11, 0x4001); // tag1 quad1 interior
}

// Keadaan sebelum Fill pada urutan lama: entri manual hasil
// AddToList A(6,6,0,1) A(6,6,1,2) A(6,6,2,1) A(0,0,3,2),
// ditiru langsung agar Fill tetap menguji append ke
// tag1/tag3 yang sudah ada tanpa memanggil AddToList.
void seedFillPreState(WaterSide& w) {
    seedPolyTables(w);
    setBlockBoth(w, 6, 6, 0xC000);
    const uint16_t list[4] = {0x4000, 0x8001, 0x4002, 0};
    std::memcpy(w.blockList.po, list, sizeof list);
    std::memcpy(w.blockList.pr, list, sizeof list);
    const int32_t elems = 4;
    w.listElems.seed(&elems);
    setBlockBoth(w, 0, 0, 0x8003);
}

// Tabel query lama persis: 1 quad + 1 triangle, blok
// (4,4)=quad0, (6,6)=triangle0, (5,5)=list[quad0,tri0].
void seedQueryTables(WaterSide& w, WaveGlobals& g) {
    w.seedEmpty();
    const WaterVertex verts[7] = {
        {-1000, -1000, rp(0.f, 1.f, 0.5f)},
        {-500, -1000, rp(1.f, 1.f, 0.5f)},
        {-1000, -500, rp(2.f, 1.f, 0.5f)},
        {-500, -500, rp(3.f, 1.f, 0.5f)},
        {0, 0, rp(0.f, 2.f, 1.f)},
        {400, 0, rp(1.f, 2.f, 1.f)},
        {0, 400, rp(2.f, 2.f, 1.f)},
    };
    std::memcpy(w.vertices.po, verts, sizeof verts);
    std::memcpy(w.vertices.pr, verts, sizeof verts);
    const WaterQuad quad{{0, 1, 2, 3}, 0x4};
    const WaterTriangle tri{{4, 5, 6}, 0x0};
    std::memcpy(w.quads.po, &quad, sizeof quad);
    std::memcpy(w.quads.pr, &quad, sizeof quad);
    std::memcpy(w.triangles.po, &tri, sizeof tri);
    std::memcpy(w.triangles.pr, &tri, sizeof tri);
    const int32_t one = 1, seven = 7;
    w.numQuad.seed(&one);
    w.numTri.seed(&one);
    w.numVert.seed(&seven);
    setBlockBoth(w, 4, 4, 0x4000);
    setBlockBoth(w, 6, 6, 0x8000);
    setBlockBoth(w, 5, 5, 0xC000);
    const uint16_t list[3] = {0x4000, 0x8000, 0};
    std::memcpy(w.blockList.po, list, sizeof list);
    std::memcpy(w.blockList.pr, list, sizeof list);
    const int32_t elems = 3;
    w.listElems.seed(&elems);
    g.seed(12345, 1.0f, 0.5f);
}

const float kQueryPts[][3] = {
    {-750.f, -750.f, 0.f}, {-1000.f, -1000.f, 0.f},
    {-500.f, -500.f, 0.f}, {-499.f, -750.f, 0.f},
    {-750.f, -750.f, 100.f}, {-750.f, -750.f, -100.f},
    {100.f, 100.f, 0.f}, {300.f, 300.f, 0.f},
    {0.f, 0.f, 0.f}, {400.f, 0.f, 0.f},
    {4000.f, 0.f, 0.f}, {-4000.f, -4000.f, 0.f},
    {250.f, -250.f, 0.f}, // blok list (5,5), di luar poly
};

// Sapuan gelombang lama: waktu/wavyness sama, urutan frand
// sama per case (rng per case mulai dari seed yang sama),
// hanya panggilan fungsi yang diklaim yang dijalankan.
template <typename F>
void waveSweep(dt::Ctx& c, WaterSide& w, WaveGlobals& g, F&& fn) {
    const uint32_t times[] = {0, 1, 2999, 3000, 4999, 5000,
                              123456, 0xFFFFFFFFu};
    for (uint32_t t : times) {
        for (float wavy : {0.f, 0.5f, 1.f, 2.5f}) {
            w.seedEmpty();
            const uint32_t offset = t / 3;
            w.timeOffset.seed(&offset);
            g.seed(t, wavy, 0.75f);
            for (int i = 0; i < 40; ++i) {
                const float x = c.frand(-3000.f, 3000.f);
                const float y = c.frand(-3000.f, 3000.f);
                const float big = c.frand(0.f, 2.f);
                const float small = c.frand(0.f, 2.f);
                fn(x, y, big, small, i);
            }
        }
    }
}

} // namespace

// ----------------------------------------------------------------
// CTrainDoor per-simbol: murni self 0x18, tanpa global.
// Edge wajib sama seperti case gabungan lama: tie
// |max|==|min|, NaN limit, ratio negatif/0/0.5/1/>1/NaN,
// IsInUse tepat di ambang 0.002f, state=1 bertahan sesudah
// Open(0) (quirk TrainDoor.cpp).
// ----------------------------------------------------------------
namespace {
const float kDoorLimits[][2] = {
    {1.25f, 0.0f}, {-1.25f, 0.25f}, {0.25f, -1.25f},
    {0.5f, -0.5f}, {0.0f, 0.0f}, {0.3f, 0.1f},
    // NaN diisi di badan case (bukan konstanta statis).
    {1.0f, 0.25f}, {1.0f, 1.0f}, {-0.0f, 0.0f},
};
template <typename F>
void doorSweep(F&& fn) {
    const float nan = std::nanf("");
    float limits[9][2];
    std::memcpy(limits, kDoorLimits, sizeof limits);
    limits[6][0] = nan;
    limits[7][1] = nan;
    for (auto& lim : limits) {
        for (float trans : {-1.25f, -0.5f, 0.f, 0.25f, 0.75f,
                            1.25f, nan}) {
            TrainDoor a{lim[0], lim[1], 1, 0, 2, 0xA5,
                        trans, trans - 0.002f, 0.125f};
            TrainDoor b = a;
            fn(a, b);
        }
    }
}
} // namespace

DT_TEST(pedvehicle_water_train, train_door_is_closed,
        "_ZNK10CTrainDoor8IsClosedEv") {
    using Fn = bool (*)(const TrainDoor*);
    Fn o, r;
    if (!c.pair("_ZNK10CTrainDoor8IsClosedEv", o, r)) return;
    doorSweep([&](TrainDoor& a, TrainDoor& b) {
        c.expectEq(o(&a), r(&b), "IsClosed");
        c.expectMem(&a, &b, sizeof a, "door self");
    });
}

DT_TEST(pedvehicle_water_train, train_door_ret_closed,
        "_ZNK10CTrainDoor24RetTranslationWhenClosedEv") {
    using Fn = float (*)(const TrainDoor*);
    Fn o, r;
    if (!c.pair("_ZNK10CTrainDoor24RetTranslationWhenClosedEv", o, r))
        return;
    doorSweep([&](TrainDoor& a, TrainDoor& b) {
        c.expectF32(o(&a), r(&b), "RetClosed");
        c.expectMem(&a, &b, sizeof a, "door self");
    });
}

DT_TEST(pedvehicle_water_train, train_door_is_fully_open,
        "_ZNK10CTrainDoor11IsFullyOpenEv") {
    using Fn = bool (*)(const TrainDoor*);
    Fn o, r;
    if (!c.pair("_ZNK10CTrainDoor11IsFullyOpenEv", o, r)) return;
    doorSweep([&](TrainDoor& a, TrainDoor& b) {
        c.expectEq(o(&a), r(&b), "IsFullyOpen");
        c.expectMem(&a, &b, sizeof a, "door self");
    });
}

DT_TEST(pedvehicle_water_train, train_door_ret_open,
        "_ZNK10CTrainDoor22RetTranslationWhenOpenEv") {
    using Fn = float (*)(const TrainDoor*);
    Fn o, r;
    if (!c.pair("_ZNK10CTrainDoor22RetTranslationWhenOpenEv", o, r))
        return;
    doorSweep([&](TrainDoor& a, TrainDoor& b) {
        c.expectF32(o(&a), r(&b), "RetOpen");
        c.expectMem(&a, &b, sizeof a, "door self");
    });
}

DT_TEST(pedvehicle_water_train, train_door_is_in_use,
        "_ZN10CTrainDoor7IsInUseEv") {
    using Fn = bool (*)(TrainDoor*);
    Fn o, r;
    if (!c.pair("_ZN10CTrainDoor7IsInUseEv", o, r)) return;
    doorSweep([&](TrainDoor& a, TrainDoor& b) {
        c.expectEq(o(&a), r(&b), "IsInUse");
        c.expectMem(&a, &b, sizeof a, "door self");
    });
    for (int i = 0; i < 2000; ++i) {
        TrainDoor a{c.frand(-2.f, 2.f), c.frand(-2.f, 2.f), 0, 0,
                    0, 0x3C, c.frand(-2.f, 2.f),
                    c.frand(-2.f, 2.f), c.frand(-1.f, 1.f)};
        TrainDoor b = a;
        (void)c.frand(-0.5f, 1.5f); // jaga urutan rng lama
        c.expectEq(o(&a), r(&b), "IsInUse random");
        c.expectMem(&a, &b, sizeof a, "door random self");
    }
}

DT_TEST(pedvehicle_water_train, train_door_open,
        "_ZN10CTrainDoor4OpenEf") {
    using Fn = void (*)(TrainDoor*, float);
    Fn o, r;
    if (!c.pair("_ZN10CTrainDoor4OpenEf", o, r)) return;
    const float nan = std::nanf("");
    const float ratios[] = {-1.f, -0.0f, 0.f, 0.25f, 0.5f,
                            0.999f, 1.f, 2.f, nan};
    doorSweep([&](TrainDoor& a, TrainDoor& b) {
        for (float ratio : ratios) {
            TrainDoor x = a, y = b;
            x.doorState = 1; // uji state bertahan
            y.doorState = 1;
            o(&x, ratio);
            r(&y, ratio);
            c.expectMem(&x, &y, sizeof x, "Open");
        }
    });
    for (int i = 0; i < 2000; ++i) {
        TrainDoor a{c.frand(-2.f, 2.f), c.frand(-2.f, 2.f), 0, 0,
                    0, 0x3C, c.frand(-2.f, 2.f),
                    c.frand(-2.f, 2.f), c.frand(-1.f, 1.f)};
        TrainDoor b = a;
        const float ratio = c.frand(-0.5f, 1.5f);
        o(&a, ratio);
        r(&b, ratio);
        c.expectMem(&a, &b, sizeof a, "Open random");
    }
}

// ----------------------------------------------------------------
// CWaterLevel bangun tabel per-simbol. Statik tabel dua
// salinan: seed identik, urutan panggilan fungsi itu saja
// di sisi orig lalu sisi rev, bandingkan seluruh statik.
// ----------------------------------------------------------------
DT_TEST(pedvehicle_water_train, water_build_add_vertex,
        "_ZN11CWaterLevel19AddWaterLevelVertexEii7CRenPar") {
    using Fn = int32_t (*)(int32_t, int32_t, RenPar);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel19AddWaterLevelVertexEii7CRenPar",
                o, r))
        return;
    WaterSide w;
    if (!w.resolve(c)) return;
    auto seq = [](Fn V, int32_t* rets) {
        int n = 0;
        // Normal, duplikat (x,y,z sama), beda z, tepi dunia
        // +-2999/3000/lebih (clamp+flatten).
        rets[n++] = V(-1000, -1000, rp(0.f, 1.f, 0.5f, 8, -8));
        rets[n++] = V(-1000, -1000, rp(0.f, 2.f, 2.f));
        rets[n++] = V(-1000, -1000, rp(3.f, 1.f, 0.5f));
        rets[n++] = V(2999, -2999, rp(1.f, 1.f, 1.f));
        rets[n++] = V(3000, 3000, rp(1.f, 1.f, 1.f));
        rets[n++] = V(5000, -5000, rp(9.f, 9.f, 9.f, 64, 64));
        return n;
    };
    w.seedEmpty();
    int32_t retsO[8], retsR[8];
    const int nO = seq(o, retsO);
    const int nR = seq(r, retsR);
    c.expectEq(nO, nR, "AddVertex count");
    c.expectMem(retsO, retsR, sizeof(int32_t) * nO, "AddVertex rets");
    w.expectSame(c, "water_build vertex statics");
    // Return eksplisit pada tabel segar (urutan lama).
    w.seedEmpty();
    c.expectEq(o(10, 20, rp(1.f, 1.f, 1.f)),
               r(10, 20, rp(1.f, 1.f, 1.f)), "AddVertex ret");
    c.expectEq(o(10, 20, rp(1.f, 2.f, 2.f)),
               r(10, 20, rp(1.f, 2.f, 2.f)), "AddVertex dup ret");
    w.expectSame(c, "water_build vertex");
}

DT_TEST(pedvehicle_water_train, water_build_add_quad,
        "_ZN11CWaterLevel17AddWaterLevelQuadEii7CRenPariiS0_iiS0_iiS0_j") {
    using Fn = void (*)(int32_t, int32_t, RenPar, int32_t, int32_t,
                        RenPar, int32_t, int32_t, RenPar, int32_t,
                        int32_t, RenPar, uint32_t);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel17AddWaterLevelQuadEii7CRenPariiS0_iiS0_iiS0_j",
                o, r))
        return;
    WaterSide w;
    if (!w.resolve(c)) return;
    auto seq = [](Fn Q) {
        // Normal, terbalik urutan, degenerat (X sama / Y sama
        // -> return), flag 0/1/2/3, interior z1000.
        Q(-1000, -1000, rp(0.f, 1.f, .5f), -500, -1000, rp(1.f, 1.f, .5f),
          -1000, -500, rp(2.f, 1.f, .5f), -500, -500, rp(3.f, 1.f, .5f), 1);
        Q(500, 500, rp(0.f, 0.f, 0.f), 0, 500, rp(0.f, 0.f, 0.f),
          500, 0, rp(0.f, 0.f, 0.f), 0, 0, rp(0.f, 0.f, 0.f), 0);
        Q(100, 0, rp(0.f, 1.f, 1.f), 100, 100, rp(0.f, 1.f, 1.f),
          100, 200, rp(0.f, 1.f, 1.f), 100, 300, rp(0.f, 1.f, 1.f), 3);
        Q(0, 100, rp(0.f, 1.f, 1.f), 100, 100, rp(0.f, 1.f, 1.f),
          200, 100, rp(0.f, 1.f, 1.f), 300, 100, rp(0.f, 1.f, 1.f), 2);
        Q(-2500, 2000, rp(1000.f, 1.f, 1.f), -2000, 2000, rp(1000.f, 1.f, 1.f),
          -2500, 2500, rp(1000.f, 1.f, 1.f), -2000, 2500, rp(1000.f, 1.f, 1.f), 1);
    };
    w.seedEmpty();
    seq(o);
    seq(r);
    w.expectSame(c, "water_build quad statics");
}

DT_TEST(pedvehicle_water_train, water_build_add_triangle,
        "_ZN11CWaterLevel21AddWaterLevelTriangleEii7CRenPariiS0_iiS0_j") {
    using Fn = void (*)(int32_t, int32_t, RenPar, int32_t, int32_t,
                        RenPar, int32_t, int32_t, RenPar, uint32_t);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel21AddWaterLevelTriangleEii7CRenPariiS0_iiS0_j",
                o, r))
        return;
    WaterSide w;
    if (!w.resolve(c)) return;
    auto seq = [](Fn T) {
        // Pasangan Y sama di tiap posisi + degenerat.
        T(0, 0, rp(0.f, 1.f, .5f), 400, 0, rp(1.f, 1.f, .5f),
          0, 400, rp(2.f, 1.f, .5f), 1);
        T(400, 400, rp(0.f, 1.f, .5f), 800, 800, rp(1.f, 1.f, .5f),
          400, 800, rp(2.f, 1.f, .5f), 2);
        T(0, 0, rp(0.f, 1.f, .5f), 0, 400, rp(1.f, 1.f, .5f),
          0, 800, rp(2.f, 1.f, .5f), 1);
    };
    w.seedEmpty();
    seq(o);
    seq(r);
    w.expectSame(c, "water_build triangle statics");
}

DT_TEST(pedvehicle_water_train, water_build_add_to_list,
        "_ZN11CWaterLevel26AddToQuadsAndTrianglesListEiiij") {
    using Fn = void (*)(int32_t, int32_t, int32_t, uint32_t);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel26AddToQuadsAndTrianglesListEiiij",
                o, r))
        return;
    WaterSide w;
    if (!w.resolve(c)) return;
    auto seq = [](Fn A) {
        // Tag 0 -> 1 -> list -> append (urutan lama persis).
        A(6, 6, 0, 1);
        A(6, 6, 1, 2);
        A(6, 6, 2, 1);
        A(0, 0, 3, 2);
    };
    w.seedEmpty();
    seq(o);
    seq(r);
    w.expectSame(c, "water_build add-to-list statics");
}

DT_TEST(pedvehicle_water_train, water_build_fill_list,
        "_ZN11CWaterLevel25FillQuadsAndTrianglesListEv") {
    using Fn = void (*)();
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel25FillQuadsAndTrianglesListEv", o, r))
        return;
    WaterSide w;
    if (!w.resolve(c)) return;
    // Tabel poli + entri manual langsung (seedFillPreState),
    // bukan dibangun lewat fungsi klaim lain.
    seedFillPreState(w);
    o();
    r();
    w.expectSame(c, "water_build fill statics");
}

DT_TEST(pedvehicle_water_train, water_build_mark,
        "_ZN11CWaterLevel29MarkQuadsAndPolysToBeRenderedEiib") {
    using Fn = void (*)(int32_t, int32_t, bool);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel29MarkQuadsAndPolysToBeRenderedEiib",
                o, r))
        return;
    WaterSide w;
    if (!w.resolve(c)) return;
    auto seq = [](Fn M) {
        M(6, 6, false);
        M(6, 6, true);
        M(0, 0, false);
        M(11, 11, false);
        M(4, 4, true);
        M(5, 5, false); // blok kosong tag0
    };
    seedMarkBlocks(w);
    seq(o);
    seq(r);
    w.expectSame(c, "water_build mark statics");
}

DT_TEST(pedvehicle_water_train, water_build_block_hit,
        "_ZN11CWaterLevel8BlockHitEii") {
    using Fn = void (*)(int32_t, int32_t);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel8BlockHitEii", o, r)) return;
    WaterSide w;
    if (!w.resolve(c)) return;
    // currArea bersama satu salinan, hanya dibaca BlockHit:
    // seed sekali per area, pulihkan sesudahnya.
    int32_t* currArea = c.orig<int32_t*>("_ZN5CGame8currAreaE");
    if (!currArea) { c.check(false, "currArea"); return; }
    const int32_t savedArea = *currArea;
    auto seq = [](Fn B) {
        B(6, 6);
        B(-1, 6);
        B(12, 12);
        B(0, -3);
        B(11, 11);
    };
    for (int32_t area : {0, 1}) {
        seedMarkBlocks(w);
        *currArea = area;
        seq(o);
        seq(r);
        w.expectSame(c, "water_build block-hit statics");
    }
    *currArea = savedArea;
}

// ----------------------------------------------------------------
// Gelombang per-simbol: CTimer/CWeather/m_nWaterTimeOffset
// dua salinan, waktu dibekukan identik, *pfResult
// terakumulasi (seed awal bukan nol), normal null+non-null.
// ----------------------------------------------------------------
DT_TEST(pedvehicle_water_train, water_waves_add_float,
        "_ZN11CWaterLevel15AddWaveToResultEffPfffP7CVector") {
    using Fn = void (*)(float, float, float*, float, float, Vec3*);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel15AddWaveToResultEffPfffP7CVector",
                o, r))
        return;
    WaterSide w;
    WaveGlobals g;
    if (!w.resolve(c) || !g.resolve(c)) return;
    waveSweep(c, w, g, [&](float x, float y, float big, float small,
                           int i) {
        float ra = 1.25f, rb = 1.25f;
        Vec3 na{9.f, 9.f, 9.f}, nb = na;
        o(x, y, &ra, big, small, (i & 1) ? &na : nullptr);
        r(x, y, &rb, big, small, (i & 1) ? &nb : nullptr);
        c.expectF32(ra, rb, "AddWave float");
        c.expectMem(&na, &nb, sizeof na, "AddWave normal");
    });
}

DT_TEST(pedvehicle_water_train, water_waves_calc_only,
        "_ZN11CWaterLevel31CalculateWavesOnlyForCoordinateEiiffPf") {
    using Fn = void (*)(int32_t, int32_t, float, float, float*);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel31CalculateWavesOnlyForCoordinateEiiffPf",
                o, r))
        return;
    WaterSide w;
    WaveGlobals g;
    if (!w.resolve(c) || !g.resolve(c)) return;
    waveSweep(c, w, g, [&](float x, float y, float big, float small,
                           int) {
        float ra = -0.5f, rb = -0.5f;
        o(static_cast<int32_t>(x), static_cast<int32_t>(y), big,
          small, &ra);
        r(static_cast<int32_t>(x), static_cast<int32_t>(y), big,
          small, &rb);
        c.expectF32(ra, rb, "CalcOnly");
    });
}

DT_TEST(pedvehicle_water_train, water_waves_add_int,
        "_ZN11CWaterLevel15AddWaveToResultEiiPfff") {
    using Fn = void (*)(int32_t, int32_t, float*, float, float);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel15AddWaveToResultEiiPfff", o, r))
        return;
    WaterSide w;
    WaveGlobals g;
    if (!w.resolve(c) || !g.resolve(c)) return;
    waveSweep(c, w, g, [&](float x, float y, float big, float small,
                           int) {
        float ra = 2.5f, rb = 2.5f;
        o(static_cast<int32_t>(x), static_cast<int32_t>(y), &ra, big,
          small);
        r(static_cast<int32_t>(x), static_cast<int32_t>(y), &rb, big,
          small);
        c.expectF32(ra, rb, "AddWave int");
    });
}

DT_TEST(pedvehicle_water_train, water_waves_calc,
        "_ZN11CWaterLevel27CalculateWavesForCoordinateEiiffPfS0_S0_P7CVector") {
    using Fn = void (*)(int32_t, int32_t, float, float, float*,
                        float*, float*, Vec3*);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel27CalculateWavesForCoordinateEiiffPfS0_S0_P7CVector",
                o, r))
        return;
    WaterSide w;
    WaveGlobals g;
    if (!w.resolve(c) || !g.resolve(c)) return;
    waveSweep(c, w, g, [&](float x, float y, float big, float small,
                           int) {
        float ra = 0.f, rb = 0.f;
        float aa = 9.f, ab = 9.f, ba = 9.f, bb = 9.f;
        Vec3 na{9.f, 9.f, 9.f}, nb = na;
        o(static_cast<int32_t>(x), static_cast<int32_t>(y), big,
          small, &ra, &aa, &ba, &na);
        r(static_cast<int32_t>(x), static_cast<int32_t>(y), big,
          small, &rb, &ab, &bb, &nb);
        c.expectF32(ra, rb, "Calc result");
        c.expectF32(aa, ab, "Calc pfA");
        c.expectF32(ba, bb, "Calc pfB");
        c.expectMem(&na, &nb, sizeof na, "Calc normal");
    });
}

// ----------------------------------------------------------------
// Query level per-simbol: tabel sintetis identik kedua sisi
// (seedQueryTables). Titik di dalam/luar/tepi, z di atas
// +20, di bawah -6 flag limited-depth, pfBigWaves null
// (quirk TestQuad return dini), blok luar dunia.
// ----------------------------------------------------------------
DT_TEST(pedvehicle_water_train, water_query_test_quad,
        "_ZN11CWaterLevel23TestQuadToGetWaterLevelEP10CWaterQuadfffPfS2_S2_") {
    using Fn = bool (*)(WaterQuad*, float, float, float, float*,
                        float*, float*);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel23TestQuadToGetWaterLevelEP10CWaterQuadfffPfS2_S2_",
                o, r))
        return;
    WaterSide w;
    WaveGlobals g;
    if (!w.resolve(c) || !g.resolve(c)) return;
    seedQueryTables(w, g);
    for (auto& p : kQueryPts) {
        float la = 9.f, lb = 9.f, ba = 9.f, bb = 9.f, sa = 9.f,
              sb = 9.f;
        const bool ra = o(reinterpret_cast<WaterQuad*>(w.quads.po),
                          p[0], p[1], p[2], &la, &ba, &sa);
        const bool rb = r(reinterpret_cast<WaterQuad*>(w.quads.pr),
                          p[0], p[1], p[2], &lb, &bb, &sb);
        c.expectEq(ra, rb, "TestQuad ret");
        c.expectF32(la, lb, "TestQuad level");
        c.expectF32(ba, bb, "TestQuad big");
        c.expectF32(sa, sb, "TestQuad small");
        la = lb = 9.f;
        const bool na = o(reinterpret_cast<WaterQuad*>(w.quads.po),
                          p[0], p[1], p[2], &la, nullptr, nullptr);
        const bool nb = r(reinterpret_cast<WaterQuad*>(w.quads.pr),
                          p[0], p[1], p[2], &lb, nullptr, nullptr);
        c.expectEq(na, nb, "TestQuad null ret");
        c.expectF32(la, lb, "TestQuad null level");
    }
    w.expectSame(c, "water_query test-quad statics untouched");
}

DT_TEST(pedvehicle_water_train, water_query_test_triangle,
        "_ZN11CWaterLevel27TestTriangleToGetWaterLevelEP14CWaterTrianglefffPfS2_S2_") {
    using Fn = bool (*)(WaterTriangle*, float, float, float, float*,
                        float*, float*);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel27TestTriangleToGetWaterLevelEP14CWaterTrianglefffPfS2_S2_",
                o, r))
        return;
    WaterSide w;
    WaveGlobals g;
    if (!w.resolve(c) || !g.resolve(c)) return;
    seedQueryTables(w, g);
    for (auto& p : kQueryPts) {
        float la = 9.f, lb = 9.f, ba = 9.f, bb = 9.f, sa = 9.f,
              sb = 9.f;
        const bool ra =
            o(reinterpret_cast<WaterTriangle*>(w.triangles.po), p[0],
              p[1], p[2], &la, &ba, &sa);
        const bool rb =
            r(reinterpret_cast<WaterTriangle*>(w.triangles.pr), p[0],
              p[1], p[2], &lb, &bb, &sb);
        c.expectEq(ra, rb, "TestTri ret");
        c.expectF32(la, lb, "TestTri level");
        c.expectF32(ba, bb, "TestTri big");
        c.expectF32(sa, sb, "TestTri small");
    }
    w.expectSame(c, "water_query test-tri statics untouched");
}

DT_TEST(pedvehicle_water_train, water_query_no_waves,
        "_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_") {
    using Fn = bool (*)(float, float, float, float*, float*, float*);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_",
                o, r))
        return;
    WaterSide w;
    WaveGlobals g;
    if (!w.resolve(c) || !g.resolve(c)) return;
    seedQueryTables(w, g);
    for (auto& p : kQueryPts) {
        float la = 9.f, lb = 9.f, ba = 9.f, bb = 9.f, sa = 9.f,
              sb = 9.f;
        const bool ra = o(p[0], p[1], p[2], &la, &ba, &sa);
        const bool rb = r(p[0], p[1], p[2], &lb, &bb, &sb);
        c.expectEq(ra, rb, "NoWaves ret");
        c.expectF32(la, lb, "NoWaves level");
        c.expectF32(ba, bb, "NoWaves big");
        c.expectF32(sa, sb, "NoWaves small");
    }
    w.expectSame(c, "water_query no-waves statics untouched");
}

DT_TEST(pedvehicle_water_train, water_query_get_level,
        "_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector") {
    using Fn = bool (*)(float, float, float, float*, bool, Vec3*);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel13GetWaterLevelEfffPfbP7CVector",
                o, r))
        return;
    WaterSide w;
    WaveGlobals g;
    if (!w.resolve(c) || !g.resolve(c)) return;
    seedQueryTables(w, g);
    for (auto& p : kQueryPts) {
        for (bool touching : {false, true}) {
            float la = 9.f, lb = 9.f;
            Vec3 na{9.f, 9.f, 9.f}, nb = na;
            const bool ra = o(p[0], p[1], p[2], &la, touching, &na);
            const bool rb = r(p[0], p[1], p[2], &lb, touching, &nb);
            c.expectEq(ra, rb, "GetWaterLevel ret");
            c.expectF32(la, lb, "GetWaterLevel level");
            c.expectMem(&na, &nb, sizeof na, "GetWaterLevel normal");
        }
    }
    w.expectSame(c, "water_query get-level statics untouched");
}

DT_TEST(pedvehicle_water_train, water_query_test_line,
        "_ZN11CWaterLevel20TestLineAgainstWaterE7CVectorS0_PS0_") {
    using Fn = bool (*)(Vec3, Vec3, Vec3*);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel20TestLineAgainstWaterE7CVectorS0_PS0_",
                o, r))
        return;
    WaterSide w;
    WaveGlobals g;
    if (!w.resolve(c) || !g.resolve(c)) return;
    seedQueryTables(w, g);
    // Garis: menembus quad, di atas saja, di bawah saja,
    // luar dunia, horizontal z sama (t = |a.z|/0).
    const Vec3 lines[][2] = {
        {{-750.f, -750.f, 10.f}, {-750.f, -750.f, -10.f}},
        {{-750.f, -750.f, 10.f}, {-750.f, -750.f, 20.f}},
        {{-750.f, -750.f, -10.f}, {-750.f, -750.f, -20.f}},
        {{4000.f, 0.f, 10.f}, {4000.f, 0.f, -10.f}},
        {{-1000.f, -1000.f, 5.f}, {-500.f, -500.f, -5.f}},
        {{100.f, 100.f, 5.f}, {100.f, 100.f, -5.f}},
    };
    for (auto& ln : lines) {
        Vec3 oa{9.f, 9.f, 9.f}, ob = oa;
        const bool ra = o(ln[0], ln[1], &oa);
        const bool rb = r(ln[0], ln[1], &ob);
        c.expectEq(ra, rb, "TestLine ret");
        c.expectMem(&oa, &ob, sizeof oa, "TestLine out");
    }
    w.expectSame(c, "water_query test-line statics untouched");
}

// ----------------------------------------------------------------
// Render per-simbol: buffer/global render dua salinan
// (RenderShared), seed identik, panggilan fungsi itu saja
// sisi orig lalu rev, bandingkan kedua salinan. Input
// kecil, counter jauh dari ambang flush (gpWaterTex bersama
// tidak disentuh). WindClipped/Players bersama hanya dibaca.
// ----------------------------------------------------------------
namespace {

template <typename F>
void renderBufferRun(dt::Ctx& c, F&& run, const char* what) {
    RenderShared rs;
    WaveGlobals g;
    WaterSide w;
    if (!rs.resolve(c) || !g.resolve(c) || !w.resolve(c)) return;
    float* wind = c.orig<float*>("_ZN8CWeather11WindClippedE");
    if (!wind) { c.check(false, "WindClipped"); return; }
    const float savedWind = *wind;
    *wind = 0.5f;
    w.seedEmpty();
    g.seed(777, 1.0f, 0.5f);
    rs.seed(-10000, 10000, true);
    run(true);
    run(false);
    rs.expectSame(c, what);
    *wind = savedWind;
}

template <typename F>
void renderDispatchRun(dt::Ctx& c, F&& run, const char* what) {
    RenderShared rs;
    WaveGlobals g;
    WaterSide w;
    unsigned char *camO, *camR;
    if (!rs.resolve(c) || !g.resolve(c) || !w.resolve(c)) return;
    if (!resolveCamera(c, camO, camR)) return;
    // RenderWaterRectangle cabang luar memanggil SetUpWaterFog:
    // FindPlayerCoors original bersama; Players original
    // dikosongkan -> player (0,0,0). Simpan + pulihkan.
    unsigned char* players = c.orig<unsigned char*>("_ZN6CWorld7PlayersE");
    unsigned char* focus = c.orig<unsigned char*>("_ZN6CWorld13PlayerInFocusE");
    if (!players || !focus) { c.check(false, "Players"); return; }
    unsigned char savedPlayers[0x400];
    std::memcpy(savedPlayers, players, sizeof savedPlayers);
    const unsigned char savedFocus = *focus;
    std::memset(players, 0, sizeof savedPlayers);
    *focus = 0;
    w.seedEmpty();
    g.seed(4242, 1.0f, 0.5f);
    // Kamera di origin, sphere radius besar = selalu visible.
    seedCamera(camO, 0.f, 0.f, 10.f, 1e9f);
    seedCamera(camR, 0.f, 0.f, 10.f, 1e9f);
    // Skenario rentang: lebar (high-detail/flat) dan sempit
    // (dispatch terpotong tepi + luar -> flat/fog).
    for (int scenario = 0; scenario < 2; ++scenario) {
        const int32_t lo = scenario ? -10 : -10000;
        const int32_t hi = scenario ? 30 : 10000;
        // ms_WaterFog dua salinan; gWaterFogIndex file-local
        // tiap sisi maju seiring karena urutan panggilan sama.
        w.msWaterFog.seedZero();
        rs.seed(lo, hi, true);
        run(true);
        run(false);
        rs.expectSame(c, what);
        w.msWaterFog.expectSame(c, "dispatch ms_WaterFog");
    }
    std::memcpy(players, savedPlayers, sizeof savedPlayers);
    *focus = savedFocus;
}

template <typename F>
void renderDetailRun(dt::Ctx& c, F&& run, const char* what) {
    RenderShared rs;
    WaveGlobals g;
    WaterSide w;
    unsigned char *camO, *camR;
    if (!rs.resolve(c) || !g.resolve(c) || !w.resolve(c)) return;
    if (!resolveCamera(c, camO, camR)) return;
    w.seedEmpty();
    g.seed(999, 1.0f, 0.5f);
    // Visible (radius raksasa, kamera dekat -> fade penuh),
    // invisible (radius kecil, kamera jauh), fade parsial
    // (kamera di 0.9*DETAILEDWATERDIST dari origin).
    const float cams[][4] = {
        {0.f, 0.f, 10.f, 1e9f},
        {2000.f, 2000.f, 10.f, 1.f},
        {43.2f, 0.f, 10.f, 1e9f},
    };
    for (auto& cam : cams) {
        seedCamera(camO, cam[0], cam[1], cam[2], cam[3]);
        seedCamera(camR, cam[0], cam[1], cam[2], cam[3]);
        w.msWaterFog.seedZero();
        rs.seed(-10000, 10000, true);
        run(true);
        run(false);
        rs.expectSame(c, what);
        w.msWaterFog.expectSame(c, "detail ms_WaterFog");
    }
}

} // namespace

DT_TEST(pedvehicle_water_train, water_render_buffer_seabed,
        "_ZN11CWaterLevel19RenderSeaBedSegmentEiiffff") {
    using Fn = void (*)(int32_t, int32_t, float, float, float, float);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel19RenderSeaBedSegmentEiiffff", o, r))
        return;
    renderBufferRun(c, [&](bool origSide) {
        Fn SB = origSide ? o : r;
        SB(0, 0, 0.f, 1.f, 0.f, 1.f);
        SB(11, 3, 0.04f, 0.5f, 0.25f, 1.f);
        SB(-2, 14, 0.f, 1.f, 0.f, 1.f); // blok luar dunia
    }, "water_render_buffer seabed");
}

DT_TEST(pedvehicle_water_train, water_render_buffer_detailed_seabed,
        "_ZN11CWaterLevel27RenderDetailedSeaBedSegmentEiiffff") {
    using Fn = void (*)(int32_t, int32_t, float, float, float, float);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel27RenderDetailedSeaBedSegmentEiiffff",
                o, r))
        return;
    renderBufferRun(c, [&](bool origSide) {
        Fn DSB = origSide ? o : r;
        DSB(6, 6, 0.f, 0.2f, 0.f, 0.2f); // nx/ny kecil
        DSB(6, 6, 0.f, 1.f, 0.f, 0.04f);
    }, "water_render_buffer detailed-seabed");
}

DT_TEST(pedvehicle_water_train, water_render_buffer_flat_tri,
        "_ZN11CWaterLevel32RenderFlatWaterTriangle_OneLayerEii7CRenPariiS0_iiS0_i") {
    using Fn = void (*)(int32_t, int32_t, RenPar, int32_t, int32_t,
                        RenPar, int32_t, int32_t, RenPar, int32_t);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel32RenderFlatWaterTriangle_OneLayerEii7CRenPariiS0_iiS0_i",
                o, r))
        return;
    renderBufferRun(c, [&](bool origSide) {
        Fn FT = origSide ? o : r;
        FT(0, 0, rp(0.f, 1.f, .5f), 100, 0, rp(1.f, 1.f, .5f),
           0, 100, rp(2.f, 1.f, .5f), 0);
        FT(0, 100, rp(0.f, 1.f, .5f), 100, 100, rp(1.f, 1.f, .5f),
           0, 0, rp(2.f, 1.f, .5f), 1);
        // Layer selain 0/1 tidak diuji: scale/shift nol di
        // reversed, uninitialised di original (UB).
    }, "water_render_buffer flat-tri");
}

DT_TEST(pedvehicle_water_train, water_render_buffer_flat_rect,
        "_ZN11CWaterLevel33RenderFlatWaterRectangle_OneLayerEiiii7CRenParS0_S0_S0_i") {
    using Fn = void (*)(int32_t, int32_t, int32_t, int32_t, RenPar,
                        RenPar, RenPar, RenPar, int32_t);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel33RenderFlatWaterRectangle_OneLayerEiiii7CRenParS0_S0_S0_i",
                o, r))
        return;
    renderBufferRun(c, [&](bool origSide) {
        Fn FR = origSide ? o : r;
        FR(-100, 100, -100, 100, rp(0.f, 1.f, .5f), rp(1.f, 1.f, .5f),
           rp(2.f, 1.f, .5f), rp(3.f, 1.f, .5f), 0);
        FR(-100, 100, 100, -100, rp(0.f, 1.f, .5f), rp(1.f, 1.f, .5f),
           rp(2.f, 1.f, .5f), rp(3.f, 1.f, .5f), 1);
    }, "water_render_buffer flat-rect");
}

DT_TEST(pedvehicle_water_train, water_render_buffer_wake,
        "_ZN11CWaterLevel17RenderWakeSegmentER9CVector2DS1_S1_S1_RfS2_S2_S2_S2_") {
    using Fn = void (*)(Vec2*, Vec2*, Vec2*, Vec2*, float*, float*,
                        float*, float*, float*);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel17RenderWakeSegmentER9CVector2DS1_S1_S1_RfS2_S2_S2_S2_",
                o, r))
        return;
    renderBufferRun(c, [&](bool origSide) {
        Fn W = origSide ? o : r;
        Vec2 a{0.f, 0.f}, b{10.f, 0.f}, cc{10.f, 20.f}, d{0.f, 20.f};
        float unused1 = 9.f, unused2 = 9.f;
        float alphaPrev = 80.f, alpha = 120.f, zBase = 0.25f;
        W(&a, &b, &cc, &d, &unused1, &unused2, &alphaPrev, &alpha,
          &zBase);
        // Argumen by-ref tidak boleh berubah (selain buffer).
        c.check(a.x == 0.f && alpha == 120.f && zBase == 0.25f,
                "wake args untouched");
    }, "water_render_buffer wake");
}

// Dispatch + split per-simbol: CameraRange dua salinan
// menentukan cabang (di dalam rentang -> high-detail,
// terpotong tepi -> split, di luar -> flat).
DT_TEST(pedvehicle_water_train, water_render_dispatch_triangle,
        "_ZN11CWaterLevel19RenderWaterTriangleEii7CRenPariiS0_iiS0_") {
    using Fn = void (*)(int32_t, int32_t, RenPar, int32_t, int32_t,
                        RenPar, int32_t, int32_t, RenPar);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel19RenderWaterTriangleEii7CRenPariiS0_iiS0_",
                o, r))
        return;
    renderDispatchRun(c, [&](bool origSide) {
        Fn RT = origSide ? o : r;
        RT(0, 0, rp(0.f, 1.f, .5f), 40, 0, rp(1.f, 1.f, .5f),
           0, 40, rp(2.f, 1.f, .5f));
    }, "water_render_dispatch triangle");
}

DT_TEST(pedvehicle_water_train, water_render_dispatch_rectangle,
        "_ZN11CWaterLevel20RenderWaterRectangleEiiii7CRenParS0_S0_S0_") {
    using Fn = void (*)(int32_t, int32_t, int32_t, int32_t, RenPar,
                        RenPar, RenPar, RenPar);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel20RenderWaterRectangleEiiii7CRenParS0_S0_S0_",
                o, r))
        return;
    renderDispatchRun(c, [&](bool origSide) {
        Fn RR = origSide ? o : r;
        RR(0, 40, 0, 40, rp(0.f, 1.f, .5f), rp(1.f, 1.f, .5f),
           rp(2.f, 1.f, .5f), rp(3.f, 1.f, .5f));
    }, "water_render_dispatch rectangle");
}

DT_TEST(pedvehicle_water_train, water_render_dispatch_split_tri_x,
        "_ZN11CWaterLevel28SplitWaterTriangleAlongXLineEiii7CRenPariiS0_iiS0_") {
    using Fn = void (*)(int32_t, int32_t, int32_t, RenPar, int32_t,
                        int32_t, RenPar, int32_t, int32_t, RenPar);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel28SplitWaterTriangleAlongXLineEiii7CRenPariiS0_iiS0_",
                o, r))
        return;
    renderDispatchRun(c, [&](bool origSide) {
        Fn SX = origSide ? o : r;
        SX(20, 0, 0, rp(0.f, 1.f, .5f), 40, 0, rp(1.f, 1.f, .5f),
           0, 40, rp(2.f, 1.f, .5f));
        SX(20, 0, 0, rp(0.f, 1.f, .5f), 40, 0, rp(1.f, 1.f, .5f),
           40, 40, rp(2.f, 1.f, .5f));
    }, "water_render_dispatch split-tri-x");
}

DT_TEST(pedvehicle_water_train, water_render_dispatch_split_tri_y,
        "_ZN11CWaterLevel28SplitWaterTriangleAlongYLineEiii7CRenPariiS0_iiS0_") {
    using Fn = void (*)(int32_t, int32_t, int32_t, RenPar, int32_t,
                        int32_t, RenPar, int32_t, int32_t, RenPar);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel28SplitWaterTriangleAlongYLineEiii7CRenPariiS0_iiS0_",
                o, r))
        return;
    renderDispatchRun(c, [&](bool origSide) {
        Fn SY = origSide ? o : r;
        SY(20, 0, 0, rp(0.f, 1.f, .5f), 40, 0, rp(1.f, 1.f, .5f),
           0, 40, rp(2.f, 1.f, .5f));
        SY(20, 0, 40, rp(0.f, 1.f, .5f), 40, 40, rp(1.f, 1.f, .5f),
           0, 0, rp(2.f, 1.f, .5f));
        SY(20, 0, 0, rp(0.f, 1.f, .5f), 40, 0, rp(1.f, 1.f, .5f),
           40, 40, rp(2.f, 1.f, .5f));
    }, "water_render_dispatch split-tri-y");
}

DT_TEST(pedvehicle_water_train, water_render_dispatch_split_rect_x,
        "_ZN11CWaterLevel29SplitWaterRectangleAlongXLineEiiiii7CRenParS0_S0_S0_") {
    using Fn = void (*)(int32_t, int32_t, int32_t, int32_t, int32_t,
                        RenPar, RenPar, RenPar, RenPar);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel29SplitWaterRectangleAlongXLineEiiiii7CRenParS0_S0_S0_",
                o, r))
        return;
    renderDispatchRun(c, [&](bool origSide) {
        Fn SRX = origSide ? o : r;
        SRX(20, 0, 40, 0, 40, rp(0.f, 1.f, .5f), rp(1.f, 1.f, .5f),
            rp(2.f, 1.f, .5f), rp(3.f, 1.f, .5f));
    }, "water_render_dispatch split-rect-x");
}

DT_TEST(pedvehicle_water_train, water_render_dispatch_split_rect_y,
        "_ZN11CWaterLevel29SplitWaterRectangleAlongYLineEiiiii7CRenParS0_S0_S0_") {
    using Fn = void (*)(int32_t, int32_t, int32_t, int32_t, int32_t,
                        RenPar, RenPar, RenPar, RenPar);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel29SplitWaterRectangleAlongYLineEiiiii7CRenParS0_S0_S0_",
                o, r))
        return;
    renderDispatchRun(c, [&](bool origSide) {
        Fn SRY = origSide ? o : r;
        SRY(20, 0, 40, 0, 40, rp(0.f, 1.f, .5f), rp(1.f, 1.f, .5f),
            rp(2.f, 1.f, .5f), rp(3.f, 1.f, .5f));
    }, "water_render_dispatch split-rect-y");
}

DT_TEST(pedvehicle_water_train, water_render_dispatch_flat_tri,
        "_ZN11CWaterLevel23RenderFlatWaterTriangleEii7CRenPariiS0_iiS0_") {
    using Fn = void (*)(int32_t, int32_t, RenPar, int32_t, int32_t,
                        RenPar, int32_t, int32_t, RenPar);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel23RenderFlatWaterTriangleEii7CRenPariiS0_iiS0_",
                o, r))
        return;
    renderDispatchRun(c, [&](bool origSide) {
        Fn FT = origSide ? o : r;
        // Kecil (tanpa split) + lebar >=169 (split X).
        FT(0, 0, rp(0.f, 1.f, .5f), 100, 0, rp(1.f, 1.f, .5f),
           0, 100, rp(2.f, 1.f, .5f));
        FT(0, 0, rp(0.f, 1.f, .5f), 400, 0, rp(1.f, 1.f, .5f),
           0, 100, rp(2.f, 1.f, .5f));
    }, "water_render_dispatch flat-tri");
}

DT_TEST(pedvehicle_water_train, water_render_dispatch_flat_rect,
        "_ZN11CWaterLevel24RenderFlatWaterRectangleEiiii7CRenParS0_S0_S0_") {
    using Fn = void (*)(int32_t, int32_t, int32_t, int32_t, RenPar,
                        RenPar, RenPar, RenPar);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel24RenderFlatWaterRectangleEiiii7CRenParS0_S0_S0_",
                o, r))
        return;
    renderDispatchRun(c, [&](bool origSide) {
        Fn FR = origSide ? o : r;
        FR(0, 100, 0, 100, rp(0.f, 1.f, .5f), rp(1.f, 1.f, .5f),
           rp(2.f, 1.f, .5f), rp(3.f, 1.f, .5f));
        FR(0, 400, 0, 100, rp(0.f, 1.f, .5f), rp(1.f, 1.f, .5f),
           rp(2.f, 1.f, .5f), rp(3.f, 1.f, .5f));
        FR(0, 100, 0, 400, rp(0.f, 1.f, .5f), rp(1.f, 1.f, .5f),
           rp(2.f, 1.f, .5f), rp(3.f, 1.f, .5f));
    }, "water_render_dispatch flat-rect");
}

// High-detail langsung per-simbol: visible/invisible
// (sphere radius), layer 0/1/2 segitiga, layer 0/1
// rectangle, n kecil/0/negatif.
DT_TEST(pedvehicle_water_train, water_render_detail_triangle,
        "_ZN11CWaterLevel29RenderHighDetailWaterTriangleEii7CRenPariiS0_iiS0_") {
    using Fn = void (*)(int32_t, int32_t, RenPar, int32_t, int32_t,
                        RenPar, int32_t, int32_t, RenPar);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel29RenderHighDetailWaterTriangleEii7CRenPariiS0_iiS0_",
                o, r))
        return;
    renderDetailRun(c, [&](bool origSide) {
        Fn T = origSide ? o : r;
        T(0, 0, rp(0.f, 1.f, .5f), 40, 0, rp(1.f, 1.f, .5f),
          0, 40, rp(2.f, 1.f, .5f));
        T(0, 0, rp(0.f, 1.f, .5f), 40, 0, rp(1.f, 1.f, .5f),
          40, 40, rp(2.f, 1.f, .5f));
    }, "water_render_detail triangle");
}

DT_TEST(pedvehicle_water_train, water_render_detail_rectangle,
        "_ZN11CWaterLevel30RenderHighDetailWaterRectangleEiiii7CRenParS0_S0_S0_") {
    using Fn = void (*)(int32_t, int32_t, int32_t, int32_t, RenPar,
                        RenPar, RenPar, RenPar);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel30RenderHighDetailWaterRectangleEiiii7CRenParS0_S0_S0_",
                o, r))
        return;
    renderDetailRun(c, [&](bool origSide) {
        Fn R = origSide ? o : r;
        R(0, 40, 0, 40, rp(0.f, 1.f, .5f), rp(1.f, 1.f, .5f),
          rp(2.f, 1.f, .5f), rp(3.f, 1.f, .5f));
        R(0, 40, 40, 0, rp(0.f, 1.f, .5f), rp(1.f, 1.f, .5f),
          rp(2.f, 1.f, .5f), rp(3.f, 1.f, .5f));
    }, "water_render_detail rectangle");
}

DT_TEST(pedvehicle_water_train, water_render_detail_tri_layer,
        "_ZN11CWaterLevel38RenderHighDetailWaterTriangle_OneLayerEii7CRenPariiS0_iiS0_iiii") {
    using Fn = void (*)(int32_t, int32_t, RenPar, int32_t, int32_t,
                        RenPar, int32_t, int32_t, RenPar, int32_t,
                        int32_t, int32_t, int32_t);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel38RenderHighDetailWaterTriangle_OneLayerEii7CRenPariiS0_iiS0_iiii",
                o, r))
        return;
    renderDetailRun(c, [&](bool origSide) {
        Fn TL = origSide ? o : r;
        for (int32_t layer : {0, 1, 2}) {
            TL(0, 0, rp(0.f, 1.f, .5f), 40, 0, rp(1.f, 1.f, .5f),
               0, 40, rp(2.f, 1.f, .5f), layer, 0, 0, 4);
        }
        TL(0, 0, rp(0.f, 1.f, .5f), 40, 0, rp(1.f, 1.f, .5f),
           0, 40, rp(2.f, 1.f, .5f), 0, 0, 0, 0); // n=0
        TL(0, 0, rp(0.f, 1.f, .5f), 40, 0, rp(1.f, 1.f, .5f),
           0, 40, rp(2.f, 1.f, .5f), 0, 0, 0, -1); // n<0 return
    }, "water_render_detail tri-layer");
}

DT_TEST(pedvehicle_water_train, water_render_detail_rect_layer,
        "_ZN11CWaterLevel39RenderHighDetailWaterRectangle_OneLayerEiiii7CRenParS0_S0_S0_iiiii") {
    using Fn = void (*)(int32_t, int32_t, int32_t, int32_t, RenPar,
                        RenPar, RenPar, RenPar, int32_t, int32_t,
                        int32_t, int32_t, int32_t);
    Fn o, r;
    if (!c.pair("_ZN11CWaterLevel39RenderHighDetailWaterRectangle_OneLayerEiiii7CRenParS0_S0_S0_iiiii",
                o, r))
        return;
    renderDetailRun(c, [&](bool origSide) {
        Fn RL = origSide ? o : r;
        for (int32_t layer : {0, 1}) {
            RL(0, 40, 0, 40, rp(0.f, 1.f, .5f), rp(1.f, 1.f, .5f),
               rp(2.f, 1.f, .5f), rp(3.f, 1.f, .5f), layer, 0, 0,
               4, 3);
        }
        RL(0, 40, 0, 40, rp(0.f, 1.f, .5f), rp(1.f, 1.f, .5f),
           rp(2.f, 1.f, .5f), rp(3.f, 1.f, .5f), 0, 0, 0, 0, 0);
    }, "water_render_detail rect-layer");
}

// ----------------------------------------------------------------
// CTrain rantai/pintu/stasiun: self = buffer 0x8B8 pola,
// field relevan di offset Train.h (CurrentNode 0x758,
// LinearSpeed 0x75C, PositionOnTrack 0x760, flags 0x770,
// TrainType 0x778, DoorState 0x780, pLinkedToForward 0x790,
// pLinkedToBackward 0x798, Door[6] 0x7A0 stride 0x18,
// AutoPilot.CruiseSpeed 0x4C0+0x40, pos m_transform 0x8
// dengan m_pMat 0x18 = null, m_nModelIndex 0x32,
// m_vecMoveSpeed 0x68, m_lightingFromCollision 0x188).
// Return pointer dibandingkan sebagai indeks rantai, bukan
// alamat mentah.
// ----------------------------------------------------------------
namespace {
struct FakeTrain {
    alignas(16) unsigned char buf[0x8B8];
    void seed(unsigned seed) {
        fillPat(buf, sizeof buf, seed);
        put<void*>(buf, 0x18, nullptr); // m_pMat
        put<Vec3>(buf, 0x8, Vec3{0.f, 0.f, 0.f});
        put<void*>(buf, 0x790, nullptr);
        put<void*>(buf, 0x798, nullptr);
    }
};
void linkChain(FakeTrain* t, int n) {
    for (int i = 0; i < n; ++i) {
        put<void*>(t[i].buf, 0x790,
                   i ? static_cast<void*>(t[i - 1].buf) : nullptr);
        put<void*>(t[i].buf, 0x798,
                   i + 1 < n ? static_cast<void*>(t[i + 1].buf)
                             : nullptr);
    }
}
int chainIndex(FakeTrain* t, int n, const void* p) {
    if (!p) return -1;
    for (int i = 0; i < n; ++i)
        if (p == t[i].buf) return i;
    return -2; // pointer asing = kegagalan nyata
}
} // namespace

} // namespace wave17_pedveh04_water_train

// ==================================================================
// gameanim/09-core-misc-cdstream: A/B langsung 47 (13 parsial
// + 1 tidak-bisa CdStreamThread TIDAK masuk; blok #if 0 draft
// dibuang). Syarat subset CMemoryMgr/OALBase: static _ZL heap
// + OS_MutexCreate berfungsi tanpa init platform; bila syarat
// gagal di perangkat, subset itu turun parsial (check resolve
// terpisah di draft, kegagalan tercatat bukan crash diam).
// ==================================================================
namespace wave17_gameanim09_cdstream {

namespace {

template <typename T> T load(const unsigned char* p, size_t off) {
    T v; std::memcpy(&v, p + off, sizeof v); return v;
}
template <typename T> void store(unsigned char* p, size_t off, T v) {
    std::memcpy(p + off, &v, sizeof v);
}
void fillPat(unsigned char* p, size_t n, unsigned seed) {
    for (size_t i = 0; i < n; ++i)
        p[i] = static_cast<unsigned char>(seed + i * 37 + (i >> 3));
}
// Global per sisi: alamat data symbol orig/rev (nullptr = tercatat).
struct Glob {
    unsigned char* o = nullptr;
    unsigned char* r = nullptr;
    bool ok = false;
};
Glob globPair(dt::Ctx& c, const char* sym, bool required = true) {
    Glob g;
    g.o = c.orig<unsigned char*>(sym);
    g.r = c.rev<unsigned char*>(sym);
    g.ok = g.o && g.r;
    if (!g.ok && required) c.check(false, sym);
    return g;
}
// Snapshot/seed/restore satu global utuh per sisi.
struct GlobSeed {
    Glob g; size_t n = 0;
    unsigned char savedO[0x400]; unsigned char savedR[0x400];
    bool init(dt::Ctx& c, const char* sym, size_t bytes) {
        g = globPair(c, sym); n = bytes;
        if (!g.ok || n > sizeof savedO) return false;
        std::memcpy(savedO, g.o, n); std::memcpy(savedR, g.r, n);
        return true;
    }
    void seed(const void* data) {
        std::memcpy(g.o, data, n); std::memcpy(g.r, data, n);
    }
    void zero() { std::memset(g.o, 0, n); std::memset(g.r, 0, n); }
    void restore() {
        if (g.ok) { std::memcpy(g.o, savedO, n); std::memcpy(g.r, savedR, n); }
    }
    void expectSame(dt::Ctx& c, const char* what) {
        c.expectMem(g.o, g.r, n, what);
    }
};

// Fake CPool 0x20 (Pools.h), pola wave13/14.
struct Pool {
    void* storage; unsigned char* flags; int size; int freeIndex;
    unsigned char owns; unsigned char deal; unsigned char pad[6];
};
static_assert(sizeof(Pool) == 0x20, "pool layout");
template <int kStride, int kSlots = 16>
struct FakePool {
    alignas(16) unsigned char storage[kSlots * kStride];
    unsigned char flags[64];
    Pool pool{};
    void** slot = nullptr; void* saved = nullptr;
    void reset(unsigned seed, int freeIndex = 1) {
        fillPat(storage, sizeof storage, seed);
        for (int i = 0; i < 64; ++i)
            flags[i] = static_cast<unsigned char>(0x80 | (i * 11 & 0x7F));
        pool.storage = storage; pool.flags = flags;
        pool.size = kSlots; pool.freeIndex = freeIndex;
        pool.owns = 0x5A; pool.deal = 0xA5;
        std::memset(pool.pad, 0x3C, sizeof pool.pad);
    }
    bool install(dt::Ctx& c, const char* sym, bool origSide) {
        slot = origSide ? c.orig<void**>(sym) : c.rev<void**>(sym);
        if (!slot) { c.check(false, sym); return false; }
        saved = *slot; *slot = &pool; return true;
    }
    void restore() { if (slot) *slot = saved; slot = nullptr; }
    long offsetOf(const void* p) const {
        if (!p) return -1;
        const auto base = reinterpret_cast<uintptr_t>(storage);
        const auto v = reinterpret_cast<uintptr_t>(p);
        return (v >= base && v < base + sizeof storage)
                   ? static_cast<long>(v - base) : -2;
    }
};
template <int kStride>
void expectPoolSame(dt::Ctx& c, FakePool<kStride>& a,
                    FakePool<kStride>& b, const char* what) {
    c.expectMem(a.flags, b.flags, 64, what);
    c.expectEq(a.pool.freeIndex, b.pool.freeIndex, what);
    c.expectEq(a.pool.size, b.pool.size, what);
}

} // namespace

// ---- Queue trio + Suspend/Resume: murni -------------------------
DT_TEST(gameanim, cdstream_queue,
        "_Z10AddToQueueP5Queuei",
        "_Z15GetFirstInQueueP5Queue",
        "_Z18RemoveFirstInQueueP5Queue",
        "_Z15CdStreamSuspendv",
        "_Z14CdStreamResumev") {
    struct Queue { int* pMem; int first; int last; int size; int pad; };
    static_assert(sizeof(Queue) == 0x18, "Queue layout");
    using AddFn = void (*)(Queue*, int);
    using GetFn = int (*)(Queue*);
    using RemFn = void (*)(Queue*);
    using VoidFn = void (*)();
    AddFn oAdd, rAdd; GetFn oGet, rGet; RemFn oRem, rRem;
    VoidFn oSus, rSus, oRes, rRes;
    if (!c.pair("_Z10AddToQueueP5Queuei", oAdd, rAdd)) return;
    if (!c.pair("_Z15GetFirstInQueueP5Queue", oGet, rGet)) return;
    if (!c.pair("_Z18RemoveFirstInQueueP5Queue", oRem, rRem)) return;
    if (!c.pair("_Z15CdStreamSuspendv", oSus, rSus)) return;
    if (!c.pair("_Z14CdStreamResumev", oRes, rRes)) return;
    oSus(); rSus(); oRes(); rRes(); // badan kosong, tanpa state
    for (int size : {1, 2, 5, 8}) {
        int memO[8], memR[8];
        std::memset(memO, 0x5A, sizeof memO);
        std::memset(memR, 0x5A, sizeof memR);
        Queue qo{memO, 0, 0, size, 0x1234}, qr{memR, 0, 0, size, 0x1234};
        auto same = [&](const char* w) {
            c.expectMem(memO, memR, sizeof memO, w);
            c.expectEq(qo.first, qr.first, w);
            c.expectEq(qo.last, qr.last, w);
            c.expectEq(qo.size, qr.size, w);
            c.expectEq(qo.pad, qr.pad, w);
        };
        c.expectEq(oGet(&qo), rGet(&qr), "queue empty get");
        oRem(&qo); rRem(&qr); same("queue empty remove");
        // Isi melewati wrap + overwrite penuh (tanpa full-check).
        for (int i = 0; i < size * 2 + 1; ++i) {
            int v = (i == 0) ? INT32_MIN : i * 7 - 3;
            oAdd(&qo, v); rAdd(&qr, v); same("queue add");
            c.expectEq(oGet(&qo), rGet(&qr), "queue get");
        }
        for (int i = 0; i < size + 2; ++i) {
            oRem(&qo); rRem(&qr); same("queue remove");
            c.expectEq(oGet(&qo), rGet(&qr), "queue get2");
        }
    }
}

// ---- CdStreamGetLastPosn + GetStatus: seed statik ---------------
DT_TEST(gameanim, cdstream_status,
        "_Z19CdStreamGetLastPosnv",
        "_Z17CdStreamGetStatusi") {
    using LastFn = int (*)();
    using StatusFn = int (*)(int);
    LastFn oLast, rLast; StatusFn oSt, rSt;
    if (!c.pair("_Z19CdStreamGetLastPosnv", oLast, rLast)) return;
    if (!c.pair("_Z17CdStreamGetStatusi", oSt, rSt)) return;
    GlobSeed lastPosn;
    if (!lastPosn.init(c, "_ZL12lastPosnRead", 4)) return;
    for (int v : {0, -1, 123456, INT32_MAX}) {
        lastPosn.seed(&v);
        c.expectEq(oLast(), rLast(), "GetLastPosn");
    }
    lastPosn.restore();
    // gpReadInfo -> array CdStreamReadInfo 0x30 per sisi.
    Glob gp = globPair(c, "_ZL10gpReadInfo");
    if (!gp.ok) return;
    alignas(16) unsigned char infoO[4 * 0x30], infoR[4 * 0x30];
    void* savedO = load<void*>(gp.o, 0);
    void* savedR = load<void*>(gp.r, 0);
    store<void*>(gp.o, 0, infoO); store<void*>(gp.r, 0, infoR);
    struct Case { unsigned char loading; unsigned size; int error; };
    for (auto cs : {Case{1, 0, 0}, Case{1, 5, 9}, Case{0, 5, 0},
                    Case{0, 0, 0xFE}, Case{0, 0, 0}, Case{0, 0, -7}}) {
        std::memset(infoO, 0, sizeof infoO);
        std::memset(infoR, 0, sizeof infoR);
        for (auto* info : {infoO, infoR}) {
            store<unsigned>(info + 2 * 0x30, 0x04, cs.size);
            store<unsigned char>(info + 2 * 0x30, 0x12, cs.loading);
            store<int>(info + 2 * 0x30, 0x14, cs.error);
        }
        c.expectEq(oSt(2), rSt(2), "GetStatus");
        c.expectMem(infoO, infoR, sizeof infoO, "GetStatus info");
    }
    store<void*>(gp.o, 0, savedO); store<void*>(gp.r, 0, savedR);
}

// ---- CKeyArray (selain Load) + CData::Unload --------------------
DT_TEST(gameanim, keyarray_data,
        "_ZN9CKeyArray12BinarySearchEjP9CKeyEntryss",
        "_ZN9CKeyArray6UpdateEPt",
        "_ZN9CKeyArray6SearchEPKcPh",
        "_ZN9CKeyArray6UnloadEv",
        "_ZN5CData6UnloadEv") {
    struct KeyEntry { unsigned short* pData; unsigned hash; unsigned pad; };
    static_assert(sizeof(KeyEntry) == 0x10, "CKeyEntry");
    struct KeyArray { KeyEntry* pBuffer; unsigned count; unsigned pad; };
    struct Data { unsigned short* pBuffer; int count; unsigned pad; };
    using BinFn = KeyEntry* (*)(KeyArray*, unsigned, KeyEntry*, short, short);
    using UpdFn = void (*)(KeyArray*, unsigned short*);
    using SearchFn = unsigned short* (*)(KeyArray*, const char*, unsigned char*);
    using UnloadFn = void (*)(void*);
    using HashFn = unsigned (*)(const char*);
    BinFn oBin, rBin; UpdFn oUpd, rUpd; SearchFn oSea, rSea;
    UnloadFn oUnK, rUnK, oUnD, rUnD; HashFn oHash;
    if (!c.pair("_ZN9CKeyArray12BinarySearchEjP9CKeyEntryss", oBin, rBin)) return;
    if (!c.pair("_ZN9CKeyArray6UpdateEPt", oUpd, rUpd)) return;
    if (!c.pair("_ZN9CKeyArray6SearchEPKcPh", oSea, rSea)) return;
    if (!c.pair("_ZN9CKeyArray6UnloadEv", oUnK, rUnK)) return;
    if (!c.pair("_ZN5CData6UnloadEv", oUnD, rUnD)) return;
    oHash = c.orig<HashFn>("_ZN7CKeyGen15GetUppercaseKeyEPKc");
    if (!oHash) { c.check(false, "GetUppercaseKey"); return; }

    // BinarySearch: entries terurut, self diabaikan.
    KeyEntry entries[16];
    for (int i = 0; i < 16; ++i)
        entries[i] = {reinterpret_cast<unsigned short*>(
                          static_cast<uintptr_t>(0x1000 + i * 0x40)),
                      static_cast<unsigned>(100 + i * 10), 0};
    auto binCase = [&](unsigned hash, short lo, short hi) {
        KeyEntry* a = oBin(nullptr, hash, entries, lo, hi);
        KeyEntry* b = rBin(nullptr, hash, entries, lo, hi);
        c.expectEq(a ? a - entries : -1, b ? b - entries : -1, "BinarySearch");
    };
    binCase(100, 0, 15); binCase(250, 0, 15); binCase(170, 0, 15);
    binCase(99, 0, 15); binCase(251, 0, 15); binCase(105, 0, 15);
    binCase(100, 0, -1); binCase(100, 0, 0); binCase(110, 0, 0);
    binCase(170, 3, 9); binCase(100, 3, 9);

    // Update: byte-add base ke pData.
    unsigned short baseBuf[64];
    for (unsigned count : {0u, 1u, 5u}) {
        KeyEntry a[5], b[5];
        for (int i = 0; i < 5; ++i) {
            auto* p = reinterpret_cast<unsigned short*>(
                static_cast<uintptr_t>(i * 0x20));
            a[i] = {p, static_cast<unsigned>(i), 0};
            b[i] = a[i];
        }
        KeyArray ka{count ? a : nullptr, count, 0};
        KeyArray kb{count ? b : nullptr, count, 0};
        oUpd(&ka, baseBuf); rUpd(&kb, baseBuf);
        c.expectMem(a, b, sizeof a, "KeyArray Update");
    }

    // Search: susun entries dari hash kata dikenal.
    const char* words[] = {"ALPHA", "BRAVO", "CHARLIE", "DELTA",
                           "ECHO", "FOXTROT", "GOLF", "HOTEL"};
    KeyEntry sorted[8];
    for (int i = 0; i < 8; ++i)
        sorted[i] = {reinterpret_cast<unsigned short*>(
                         static_cast<uintptr_t>(0x2000 + i * 0x80)),
                     oHash(words[i]), 0};
    // Urutkan by hash (insertion sederhana).
    for (int i = 1; i < 8; ++i)
        for (int j = i; j > 0 && sorted[j].hash < sorted[j - 1].hash; --j) {
            KeyEntry t = sorted[j]; sorted[j] = sorted[j - 1]; sorted[j - 1] = t;
        }
    KeyArray self{sorted, 8, 0};
    for (const char* w : {"ALPHA", "HOTEL", "DELTA", "ZZZZZ", ""}) {
        unsigned char fa = 0xAA, fb = 0xAA;
        auto* a = oSea(&self, w, &fa);
        auto* b = rSea(&self, w, &fb);
        c.expectEq(fa, fb, "Search found");
        c.expectEq(reinterpret_cast<uintptr_t>(a),
                   reinterpret_cast<uintptr_t>(b), "Search pData");
    }
    {   // Count > 32768: hi terpotong int16, miss tanpa deref.
        static KeyEntry big[40000];
        for (int i = 0; i < 40000; ++i)
            big[i] = {nullptr, static_cast<unsigned>(i), 0};
        KeyArray bigSelf{big, 40000, 0};
        unsigned char fa = 0xAA, fb = 0xAA;
        auto* a = oSea(&bigSelf, "ALPHA", &fa);
        auto* b = rSea(&bigSelf, "ALPHA", &fb);
        c.expectEq(fa, fb, "Search count>32768 found");
        c.check(a == b, "Search count>32768 pData");
    }

    // Unload x2: buffer new[] per sisi + null path + double.
    for (int side = 0; side < 2; ++side) {
        KeyArray ka{new KeyEntry[4], 4, 0x77};
        (side ? rUnK : oUnK)(&ka);
        c.check(ka.pBuffer == nullptr && ka.count == 0, "KeyArray Unload");
        (side ? rUnK : oUnK)(&ka);
        Data d{new unsigned short[9], 9, 0x77};
        (side ? rUnD : oUnD)(&d);
        c.check(d.pBuffer == nullptr && d.count == 0, "CData Unload");
        Data dn{nullptr, 123, 0};
        (side ? rUnD : oUnD)(&dn);
        c.check(dn.pBuffer == nullptr && dn.count == 0, "CData Unload null");
    }
}

// ---- CPools Get* + pool operator new/delete ---------------------
DT_TEST(gameanim, pools_get,
        "_ZN6CPools6GetPedEi",
        "_ZN6CPools10GetVehicleEi",
        "_ZN6CPools9GetObjectEi") {
    using GetFn = void* (*)(int);
    struct Spec { const char* sym; const char* poolSym; int stride; };
    // Stride beda per pool: tangani via lambda template terpisah.
    auto run = [&](auto& poolO, auto& poolR, const char* sym,
                   const char* poolSym) {
        GetFn oGet, rGet;
        if (!c.pair(sym, oGet, rGet)) return;
        poolO.reset(3); poolR.reset(3);
        // Slot 2,5 terisi dengan flag dikenal; sisanya free.
        for (auto* flags : {poolO.flags, poolR.flags}) {
            flags[2] = 0x2A; flags[5] = 0x7F; flags[15] = 0x00;
        }
        if (!poolO.install(c, poolSym, true)) return;
        if (!poolR.install(c, poolSym, false)) { poolO.restore(); return; }
        for (int ref : {(2 << 8) | 0x2A, (2 << 8) | 0x2B, (5 << 8) | 0x7F,
                        (15 << 8) | 0x00, (0 << 8) | 0x80, -1, -256,
                        (40 << 8) | poolO.flags[40]}) {
            void* a = oGet(ref); void* b = rGet(ref);
            c.expectEq(poolO.offsetOf(a), poolR.offsetOf(b), sym);
            c.check((a == nullptr) == (b == nullptr), sym);
        }
        poolO.restore(); poolR.restore();
    };
    FakePool<0x9C8> pedO, pedR;
    FakePool<0xC68> vehO, vehR;
    FakePool<0x220> objO, objR;
    run(pedO, pedR, "_ZN6CPools6GetPedEi", "_ZN6CPools11ms_pPedPoolE");
    run(vehO, vehR, "_ZN6CPools10GetVehicleEi",
        "_ZN6CPools15ms_pVehiclePoolE");
    run(objO, objR, "_ZN6CPools9GetObjectEi",
        "_ZN6CPools14ms_pObjectPoolE");
}

DT_TEST(gameanim, pool_new_delete,
        "_ZN6CDummynwEm",
        "_ZN6CDummydlEPv",
        "_ZN14CEntryInfoNodenwEm",
        "_ZN14CEntryInfoNodedlEPv",
        "_ZN18CPtrNodeSingleLinknwEm",
        "_ZN18CPtrNodeSingleLinkdlEPv",
        "_ZN18CPtrNodeDoubleLinknwEm",
        "_ZN18CPtrNodeDoubleLinkdlEPv") {
    using NewFn = void* (*)(size_t);
    using DelFn = void (*)(void*);
    auto run = [&](auto& poolO, auto& poolR, const char* newSym,
                   const char* delSym, const char* poolSym) {
        NewFn oNew, rNew; DelFn oDel, rDel;
        if (!c.pair(newSym, oNew, rNew)) return;
        if (!c.pair(delSym, oDel, rDel)) return;
        for (int freeIndex : {1, 0, 14, 15}) {
            poolO.reset(9, freeIndex); poolR.reset(9, freeIndex);
            // Sebagian slot terisi; slot 3 generation 0x7F (wrap).
            for (auto* flags : {poolO.flags, poolR.flags}) {
                flags[0] = 0x01; flags[2] = 0x02; flags[3] = 0xFF;
            }
            if (!poolO.install(c, poolSym, true)) return;
            if (!poolR.install(c, poolSym, false)) { poolO.restore(); return; }
            void* gotO[20]; void* gotR[20]; int n = 0;
            for (int i = 0; i < 20; ++i) { // sampai penuh -> nullptr
                size_t sz = (i == 0) ? 0 : (i == 1) ? 9999 : 16;
                gotO[n] = oNew(sz); gotR[n] = rNew(sz);
                c.expectEq(poolO.offsetOf(gotO[n]), poolR.offsetOf(gotR[n]),
                           newSym);
                c.check((gotO[n] == nullptr) == (gotR[n] == nullptr), newSym);
                expectPoolSame(c, poolO, poolR, newSym);
                ++n;
                if (!gotO[n - 1]) break;
            }
            // Delete hasil alokasi + slot sudah-free + urutan acak.
            for (int i = n - 1; i >= 0; --i) {
                if (gotO[i]) { oDel(gotO[i]); rDel(gotR[i]); }
                expectPoolSame(c, poolO, poolR, delSym);
            }
            oDel(poolO.storage); rDel(poolR.storage); // slot 0 (terisi)
            expectPoolSame(c, poolO, poolR, delSym);
            poolO.restore(); poolR.restore();
        }
    };
    FakePool<0x60> dummyO, dummyR;
    FakePool<0x28> entryO, entryR;
    FakePool<0x10> singleO, singleR;
    FakePool<0x18> dblO, dblR;
    run(dummyO, dummyR, "_ZN6CDummynwEm", "_ZN6CDummydlEPv",
        "_ZN6CPools13ms_pDummyPoolE");
    run(entryO, entryR, "_ZN14CEntryInfoNodenwEm",
        "_ZN14CEntryInfoNodedlEPv", "_ZN6CPools21ms_pEntryInfoNodePoolE");
    run(singleO, singleR, "_ZN18CPtrNodeSingleLinknwEm",
        "_ZN18CPtrNodeSingleLinkdlEPv",
        "_ZN6CPools25ms_pPtrNodeSingleLinkPoolE");
    run(dblO, dblR, "_ZN18CPtrNodeDoubleLinknwEm",
        "_ZN18CPtrNodeDoubleLinkdlEPv",
        "_ZN6CPools25ms_pPtrNodeDoubleLinkPoolE");
}

// ---- CMemoryMgr 4: seed heap statik + m_id/m_idStack ------------
DT_TEST(gameanim, memory_mgr,
        "_ZN10CMemoryMgr21SetRestrictMemoryMoveEb",
        "_ZN10CMemoryMgr19GetLargestFreeBlockEv",
        "_ZN10CMemoryMgr9PushMemIdEi",
        "_ZN10CMemoryMgr8PopMemIdEv") {
    using SetFn = void (*)(bool);
    using LargestFn = unsigned (*)();
    using PushFn = void (*)(int);
    using PopFn = void (*)();
    SetFn oSet, rSet; LargestFn oBig, rBig;
    PushFn oPush, rPush; PopFn oPop, rPop;
    if (!c.pair("_ZN10CMemoryMgr21SetRestrictMemoryMoveEb", oSet, rSet)) return;
    if (!c.pair("_ZN10CMemoryMgr19GetLargestFreeBlockEv", oBig, rBig)) return;
    if (!c.pair("_ZN10CMemoryMgr9PushMemIdEi", oPush, rPush)) return;
    if (!c.pair("_ZN10CMemoryMgr8PopMemIdEv", oPop, rPop)) return;
    GlobSeed mainHeap, smallHeap, idStack, curId;
    if (!mainHeap.init(c, "_ZL9gMainHeap", 0x78)) return;
    if (!smallHeap.init(c, "_ZL10gSmallHeap", 0x78)) return;
    if (!idStack.init(c, "_ZN10CMemoryMgr9m_idStackE", 0x44)) return;
    if (!curId.init(c, "_ZN10CMemoryMgr4m_idE", 4)) return;
    auto seedAll = [&]() {
        unsigned char heap[0x78]; fillPat(heap, sizeof heap, 21);
        mainHeap.seed(heap); smallHeap.seed(heap);
        unsigned char stack[0x44] = {};
        idStack.seed(stack);
        int zero = 0; curId.seed(&zero);
    };
    auto lanesSame = [&](const char* w) {
        // Lane heap yang disentuh: restrict+0x68, id+0x70.
        for (auto* hs : {&mainHeap, &smallHeap}) {
            c.expectEq(load<unsigned char>(hs->g.o, 0x68),
                       load<unsigned char>(hs->g.r, 0x68), w);
            c.expectEq(load<int>(hs->g.o, 0x70), load<int>(hs->g.r, 0x70), w);
        }
        idStack.expectSame(c, w); curId.expectSame(c, w);
    };
    seedAll(); oSet(true); rSet(true); lanesSame("SetRestrict true");
    seedAll(); oSet(false); rSet(false); lanesSame("SetRestrict false");
    seedAll();
    for (int id : {1, 7, -3, 100, 0, 42}) {
        oPush(id); rPush(id); lanesSame("PushMemId");
    }
    for (int i = 0; i < 6; ++i) { oPop(); rPop(); lanesSame("PopMemId"); }
    // GetLargestFreeBlock: lane +0x58 -> buffer berisi u32 dikenal.
    for (unsigned v : {0u, 0x12345678u, 0xFFFFFFFFu}) {
        seedAll();
        unsigned bufO = v, bufR = v;
        store<void*>(mainHeap.g.o, 0x58, &bufO);
        store<void*>(mainHeap.g.r, 0x58, &bufR);
        c.expectEq(oBig(), rBig(), "GetLargestFreeBlock");
    }
    mainHeap.restore(); smallHeap.restore();
    idStack.restore(); curId.restore();
}

// ---- OALSource ctor + OALBase D2/D0/Release ---------------------
DT_TEST(gameanim, oal_base_source,
        "_ZN9OALSourceC1Ev",
        "_ZN9OALSourceC2Ev",
        "_ZN7OALBase7ReleaseEv",
        "_ZN7OALBaseD2Ev",
        "_ZN7OALBaseD0Ev") {
    using CtorFn = void (*)(void*);
    using VoidFn = void (*)(void*);
    CtorFn oC1, rC1, oC2, rC2; VoidFn oRel, rRel, oD2, rD2, oD0, rD0;
    if (!c.pair("_ZN9OALSourceC1Ev", oC1, rC1)) return;
    if (!c.pair("_ZN9OALSourceC2Ev", oC2, rC2)) return;
    if (!c.pair("_ZN7OALBase7ReleaseEv", oRel, rRel)) return;
    if (!c.pair("_ZN7OALBaseD2Ev", oD2, rD2)) return;
    if (!c.pair("_ZN7OALBaseD0Ev", oD0, rD0)) return;
    GlobSeed living;
    if (!living.init(c, "_ZN7OALBase11livingCountE", 4)) return;
    auto expectMaskedVptr = [&](unsigned char* a, unsigned char* b,
                                size_t n, const char* w) {
        c.check(load<void*>(a, 0) != nullptr, w);
        c.check(load<void*>(b, 0) != nullptr, w);
        std::memset(a, 0, 8); std::memset(b, 0, 8);
        c.expectMem(a, b, n, w);
    };
    for (auto [oCtor, rCtor] : {std::pair{oC1, rC1}, std::pair{oC2, rC2}}) {
        unsigned start = 41; living.seed(&start);
        alignas(16) unsigned char a[0x40], b[0x40];
        fillPat(a, sizeof a, 5); fillPat(b, sizeof b, 5);
        oCtor(a);
        c.expectEq(load<unsigned>(living.g.o, 0), 42u, "ctor living orig");
        rCtor(b);
        c.expectEq(load<unsigned>(living.g.r, 0), 42u, "ctor living rev");
        expectMaskedVptr(a, b, 0x40, "OALSource ctor");
    }
    {   // D2: --livingCount (termasuk underflow 0 -> 0xFFFFFFFF).
        for (unsigned start : {3u, 0u}) {
            living.seed(&start);
            alignas(16) unsigned char a[0x10], b[0x10];
            fillPat(a, sizeof a, 6); fillPat(b, sizeof b, 6);
            oD2(a); rD2(b);
            living.expectSame(c, "OALBase D2 living");
            expectMaskedVptr(a, b, 0x10, "OALBase D2");
        }
    }
    {   // D0: self malloc per sisi.
        unsigned start = 9; living.seed(&start);
        void* a = std::malloc(0x10); void* b = std::malloc(0x10);
        std::memset(a, 0x5A, 0x10); std::memset(b, 0x5A, 0x10);
        oD0(a); rD0(b); // membebaskan a/b
        living.expectSame(c, "OALBase D0 living");
    }
    {   // Release tanpa trash: 3->2, 0->wrap. Tanpa mutex.
        for (unsigned rc : {3u, 2u, 0u}) {
            alignas(16) unsigned char a[0x10] = {}, b[0x10] = {};
            store<unsigned>(a, 8, rc); store<unsigned>(b, 8, rc);
            oRel(a); rRel(b);
            c.expectMem(a, b, 0x10, "Release no-trash");
        }
    }
    living.restore();
    // Jalur trash (1->0) butuh trashMutex asli: lihat #if 0 di bawah.
}

// ---- CAudioEngine::DoesAmbienceTrackOverrideRadio ---------------
DT_TEST(gameanim, audio_engine_ambience,
        "_ZN12CAudioEngine30DoesAmbienceTrackOverrideRadioEv") {
    using Fn = unsigned char (*)(void*);
    Fn oFn, rFn;
    if (!c.pair("_ZN12CAudioEngine30DoesAmbienceTrackOverrideRadioEv",
                oFn, rFn)) return;
    GlobSeed mgr;
    if (!mgr.init(c, "AEAmbienceTrackManager", 0x38)) return;
    unsigned char self[0x40] = {};
    for (unsigned char v : {0, 1, 0x7F, 0xFF}) {
        unsigned char buf[0x38] = {}; buf[0] = v;
        mgr.seed(buf);
        c.expectEq(oFn(self), rFn(self), "DoesAmbienceTrackOverrideRadio");
    }
    mgr.restore();
}

// ---- CPopCycle 3 -------------------------------------------------
DT_TEST(gameanim, popcycle,
        "_ZN9CPopCycle25PickGangToCreateMembersOfEv",
        "_ZN9CPopCycle30IsPedAppropriateForCurrentZoneEi",
        "_ZN9CPopCycle12IsPedInGroupEii") {
    using PickFn = int (*)();
    using ApproFn = bool (*)(int);
    using InGroupFn = bool (*)(int, int);
    PickFn oPick, rPick; ApproFn oAppro, rAppro; InGroupFn oIn, rIn;
    if (!c.pair("_ZN9CPopCycle25PickGangToCreateMembersOfEv", oPick, rPick)) return;
    if (!c.pair("_ZN9CPopCycle30IsPedAppropriateForCurrentZoneEi", oAppro, rAppro)) return;
    if (!c.pair("_ZN9CPopCycle12IsPedInGroupEii", oIn, rIn)) return;

    GlobSeed zonePtr, numGangsPeds, timeIdx, timeWeek, percTable;
    GlobSeed cheats, numGang, translation, numInGroup, pedGroups;
    GlobSeed worldZone, modelPtrs;
    if (!zonePtr.init(c, "_ZN9CPopCycle15m_pCurrZoneInfoE", 8)) return;
    if (!numGangsPeds.init(c, "_ZN9CPopCycle15m_NumGangs_PedsE", 4)) return;
    if (!timeIdx.init(c, "_ZN9CPopCycle19m_nCurrentTimeIndexE", 4)) return;
    if (!timeWeek.init(c, "_ZN9CPopCycle20m_nCurrentTimeOfWeekE", 4)) return;
    // Tabel 0x21C0 > buffer snapshot GlobSeed: seed slice saja di bawah.
    Glob perc = globPair(c, "_ZN9CPopCycle16m_nPercTypeGroupE");
    if (!perc.ok) return;
    if (!cheats.init(c, "_ZN6CCheat15m_aCheatsActiveE", 0x40)) return;
    if (!numGang.init(c, "_ZN11CPopulation11ms_nNumGangE", 40)) return;
    if (!translation.init(c, "_ZN11CPopulation18m_TranslationArrayE", 0x18C)) return;
    if (!numInGroup.init(c, "_ZN11CPopulation17m_nNumPedsInGroupE", 0x72)) return;
    // m_PedGroups 0x95A > 0x400: seed manual per sisi.
    Glob groups = globPair(c, "_ZN11CPopulation11m_PedGroupsE");
    if (!groups.ok) return;
    if (!worldZone.init(c, "_ZN11CPopulation16CurrentWorldZoneE", 4)) return;
    Glob modelInfo = globPair(c, "_ZN10CModelInfo16ms_modelInfoPtrsE");
    if (!modelInfo.ok) return;

    alignas(16) unsigned char zone[0x11];
    auto seedZone = [&](std::initializer_list<int> strengths,
                        unsigned char raceByte, unsigned char zoneType) {
        std::memset(zone, 0, sizeof zone);
        int i = 0;
        for (int s : strengths) zone[i++] = static_cast<unsigned char>(s);
        zone[0x0F] = zoneType; zone[0x10] = raceByte;
        void* p = zone; zonePtr.seed(&p);
    };
    auto seedFloat = [&](GlobSeed& g, float v) { g.seed(&v); };
    auto seedInt = [&](GlobSeed& g, int v) { g.seed(&v); };

    // PickGang: cheat off.
    cheats.zero(); numGang.zero();
    seedFloat(numGangsPeds, 10.0f);
    seedZone({0,0,0,0,0,0,0,0,0,0}, 0, 0);
    c.expectEq(oPick(), rPick(), "PickGang none");
    seedZone({0,0,50,0,0,0,0,0,0,0}, 0, 0);
    c.expectEq(oPick(), rPick(), "PickGang dominant");
    seedZone({10,10,10,10,10,10,10,10,10,10}, 0, 0);
    c.expectEq(oPick(), rPick(), "PickGang tie");
    {   // NumGang menekan gang terkuat.
        int ng[10] = {9,0,0,0,0,0,0,0,0,0};
        numGang.seed(ng);
        seedZone({50,40,0,0,0,0,0,0,0,0}, 0, 0);
        c.expectEq(oPick(), rPick(), "PickGang pressed");
        numGang.zero();
    }
    seedFloat(numGangsPeds, 0.5f);
    seedZone({5,5,5,0,0,0,0,0,0,0}, 0, 0);
    c.expectEq(oPick(), rPick(), "PickGang small denom");
    {   // Cheat on: rand di-reseed per sisi.
        unsigned char ch[0x40] = {}; ch[0x33] = 1; cheats.seed(ch);
        for (unsigned s : {1u, 12345u, 999u}) {
            std::srand(s); int a = oPick();
            std::srand(s); int b = rPick();
            c.expectEq(a, b, "PickGang cheat");
        }
        cheats.zero();
    }

    // IsPedInGroup + IsPedAppropriate: grup kecil ter-seed.
    // translation[group*3+col], pedGroups[group*21+k] u16,
    // numInGroup[group] i16.
    auto seedGroups = [&]() {
        int tr[99] = {}; short cnt[57] = {};
        for (int i = 0; i < 33; ++i) { tr[i*3] = i; tr[i*3+1] = i; tr[i*3+2] = i; }
        tr[5*3+1] = 7; // group 5 kolom 1 -> grup fisik 7
        cnt[5] = 3; cnt[7] = 2; cnt[9] = 1;
        translation.seed(tr);
        unsigned char cntBuf[0x72] = {};
        std::memcpy(cntBuf, cnt, sizeof cnt);
        numInGroup.seed(cntBuf);
        for (auto* base : {groups.o, groups.r}) {
            std::memset(base, 0, 0x95A);
            auto put = [&](int grp, int k, unsigned short model) {
                store<unsigned short>(base, (grp * 21 + k) * 2, model);
            };
            put(5, 0, 101); put(5, 1, 102); put(5, 2, 103);
            put(7, 0, 201); put(7, 1, 202);
            put(9, 0, 301);
        }
    };
    seedGroups();
    for (auto [model, grp] : {std::pair{101,5}, {103,5}, {201,5},
                              {999,5}, {301,9}, {101,9}, {101,0}}) {
        c.expectEq(oIn(model, grp), rIn(model, grp), "IsPedInGroup");
    }
    // Appropriate: time/week/zoneType slice percTypeGroup.
    seedInt(timeIdx, 3); seedInt(timeWeek, 1); seedInt(worldZone, 0);
    seedZone({0,0,0,0,0,0,0,0,0,0}, 0x0F, 4); // zoneType 4
    // Offset slice: ((3*2+1)*20+4)*18 = 2592.
    const size_t sliceOff = ((3 * 2 + 1) * 20 + 4) * 18;
    unsigned char savedSliceO[18], savedSliceR[18];
    std::memcpy(savedSliceO, perc.o + sliceOff, 18);
    std::memcpy(savedSliceR, perc.r + sliceOff, 18);
    alignas(16) unsigned char modelBuf[0x80] = {};
    void* savedSlotO = load<void*>(modelInfo.o, 101 * 8);
    void* savedSlotR = load<void*>(modelInfo.r, 101 * 8);
    store<void*>(modelInfo.o, 101 * 8, modelBuf);
    store<void*>(modelInfo.r, 101 * 8, modelBuf);
    auto setPerc = [&](int idx, unsigned char v) {
        std::memset(perc.o + sliceOff, 0, 18);
        std::memset(perc.r + sliceOff, 0, 18);
        if (idx >= 0) perc.o[sliceOff + idx] = perc.r[sliceOff + idx] = v;
    };
    modelBuf[0x6A] = 0; // race any
    setPerc(-1, 0);
    c.expectEq(oAppro(101), rAppro(101), "Appropriate perc none");
    setPerc(5, 10); // grup tipe 5 -> translation[5*3+0]=5 berisi 101
    c.expectEq(oAppro(101), rAppro(101), "Appropriate hit");
    modelBuf[0x6A] = 2; // race 2 -> bit1; zone raceByte 0x0F cocok
    c.expectEq(oAppro(101), rAppro(101), "Appropriate race ok");
    seedZone({0,0,0,0,0,0,0,0,0,0}, 0x01, 4); // raceByte bit0 saja
    c.expectEq(oAppro(101), rAppro(101), "Appropriate race no");
    std::memcpy(perc.o + sliceOff, savedSliceO, 18);
    std::memcpy(perc.r + sliceOff, savedSliceR, 18);
    store<void*>(modelInfo.o, 101 * 8, savedSlotO);
    store<void*>(modelInfo.r, 101 * 8, savedSlotR);
    zonePtr.restore(); numGangsPeds.restore(); timeIdx.restore();
    timeWeek.restore(); cheats.restore(); numGang.restore();
    translation.restore(); numInGroup.restore(); worldZone.restore();
    // m_PedGroups tidak di-restore utuh (0x95A); integrator: snapshot
    // penuh bila case lain di child sama bergantung padanya.
}

// ---- CGarage / CGarages / CRoadBlocks ----------------------------
DT_TEST(gameanim, garage_roadblocks,
        "_ZN7CGarage36CountCarsWithCenterPointWithinGarageEP7CEntity",
        "_ZN8CGarages19FindDoorHeightForMIEj",
        "_ZN11CRoadBlocks20GetRoadBlockNodeInfoE12CNodeAddressRfR7CVector") {
    using CountFn = int (*)(void*, void*);
    using DoorFn = float (*)(unsigned);
    struct Vec { float x, y, z; };
    using RoadFn = bool (*)(unsigned, float*, Vec*);
    CountFn oCount, rCount; DoorFn oDoor, rDoor; RoadFn oRoad, rRoad;
    if (!c.pair("_ZN7CGarage36CountCarsWithCenterPointWithinGarageEP7CEntity",
                oCount, rCount)) return;
    if (!c.pair("_ZN8CGarages19FindDoorHeightForMIEj", oDoor, rDoor)) return;
    if (!c.pair("_ZN11CRoadBlocks20GetRoadBlockNodeInfoE12CNodeAddressRfR7CVector",
                oRoad, rRoad)) return;

    // CGarage packed 0xF4: Base(0,4,8) Delta1(0xC,0x10)
    // Delta2(0x14,0x18) Ceiling 0x1C DeltaLen 0x20/0x24.
    auto seedGarage = [](unsigned char* g) {
        std::memset(g, 0, 0xF4);
        store<float>(g, 0x00, 0); store<float>(g, 0x04, 0);
        store<float>(g, 0x08, 0);
        store<float>(g, 0x0C, 1); store<float>(g, 0x10, 0);
        store<float>(g, 0x14, 0); store<float>(g, 0x18, 1);
        store<float>(g, 0x1C, 5);
        store<float>(g, 0x20, 10); store<float>(g, 0x24, 8);
    };
    {
        FakePool<0xC68> vehO, vehR;
        vehO.reset(4); vehR.reset(4);
        alignas(16) unsigned char matO[0x40] = {}, matR[0x40] = {};
        auto seedSlot = [&](FakePool<0xC68>& p, int slot, bool occupied,
                            Vec pos, bool useMatrix, unsigned char* mat) {
            p.flags[slot] = occupied ? 0x11 : 0x91;
            unsigned char* s = p.storage + slot * 0xC68;
            std::memset(s, 0, 0x60);
            if (useMatrix) {
                store<void*>(s, 0x18, mat);
                store<Vec>(mat, 0x30, pos);
            } else {
                store<void*>(s, 0x18, nullptr);
                store<Vec>(s, 0x08, pos);
            }
        };
        for (int side = 0; side < 2; ++side) {
            auto& p = side ? vehR : vehO;
            auto* mat = side ? matR : matO;
            seedSlot(p, 0, true, {5, 4, 2}, false, mat);   // dalam
            seedSlot(p, 1, true, {20, 4, 2}, false, mat);  // luar x
            seedSlot(p, 2, true, {10, 8, 5}, false, mat);  // tepi
            seedSlot(p, 3, false, {5, 4, 2}, false, mat);  // free
            seedSlot(p, 4, true, {1, 1, 1}, true, mat);    // matrix, dalam
            seedSlot(p, 5, true, {5, 4, 9}, false, mat);   // di atas ceiling
        }
        if (!vehO.install(c, "_ZN6CPools15ms_pVehiclePoolE", true)) return;
        if (!vehR.install(c, "_ZN6CPools15ms_pVehiclePoolE", false)) {
            vehO.restore(); return;
        }
        alignas(16) unsigned char gO[0xF4], gR[0xF4];
        seedGarage(gO); seedGarage(gR);
        c.expectEq(oCount(gO, nullptr), rCount(gR, nullptr), "CountCars");
        // Arg = slot 0 sendiri -> dikecualikan.
        c.expectEq(oCount(gO, vehO.storage), rCount(gR, vehR.storage),
                   "CountCars exclude self");
        vehO.restore(); vehR.restore();
    }
    {   // FindDoorHeightForMI: modelInfo+0x30 -> col, +0x14 - +0x8 - 0.1
        Glob modelInfo = globPair(c, "_ZN10CModelInfo16ms_modelInfoPtrsE");
        if (!modelInfo.ok) return;
        alignas(16) unsigned char col[0x40] = {}, mi[0x40] = {};
        store<float>(col, 0x08, -1.25f); store<float>(col, 0x14, 2.75f);
        store<void*>(mi, 0x30, col);
        for (unsigned idx : {0u, 411u, 19999u}) {
            void* sO = load<void*>(modelInfo.o, idx * 8);
            void* sR = load<void*>(modelInfo.r, idx * 8);
            store<void*>(modelInfo.o, idx * 8, mi);
            store<void*>(modelInfo.r, idx * 8, mi);
            c.expectF32(oDoor(idx), rDoor(idx), "FindDoorHeightForMI");
            store<void*>(modelInfo.o, idx * 8, sO);
            store<void*>(modelInfo.r, idx * 8, sR);
        }
    }
    {   // GetRoadBlockNodeInfo: seed lane ThePaths region 3/4/5.
        Glob paths = globPair(c, "ThePaths");
        if (!paths.ok) return;
        alignas(16) unsigned char nodes[4 * 0x28] = {};
        alignas(16) unsigned char linksA[4 * 0xE] = {};
        alignas(16) unsigned char linksB[4 * 0xE] = {};
        unsigned short adj[8] = {};
        // Node index 1: IndexAdjacentNodes=2; adj[2]->region4 idx1,
        // adj[3]->region5 idx2.
        store<short>(nodes + 1 * 0x28, 0x18, 2);
        adj[2] = static_cast<unsigned short>((4 << 10) | 1);
        adj[3] = static_cast<unsigned short>((5 << 10) | 2);
        auto seedLink = [](unsigned char* base, int idx, short x, short y,
                           unsigned char lanesByte) {
            store<short>(base + idx * 0xE, 0x00, x);
            store<short>(base + idx * 0xE, 0x02, y);
            base[idx * 0xE + 0x0B] = lanesByte;
        };
        struct Saved { void* v[2][3]; };
        Saved saved;
        const size_t laneOff[3] = {0x1008, 0x1248, 0x1B48};
        const int regions[3] = {3, 4, 5};
        for (int side = 0; side < 2; ++side) {
            unsigned char* base = side ? paths.r : paths.o;
            for (int i = 0; i < 3; ++i)
                saved.v[side][i] =
                    load<void*>(base, laneOff[i] + regions[i] * 8);
            store<void*>(base, 0x1008 + 3 * 8, nodes);
            store<void*>(base, 0x1008 + 4 * 8, nodes);
            store<void*>(base, 0x1008 + 5 * 8, nodes);
            store<void*>(base, 0x1248 + 4 * 8, linksA);
            store<void*>(base, 0x1248 + 5 * 8, linksB);
            store<void*>(base, 0x1B48 + 3 * 8, adj);
        }
        const unsigned nodeAddr = 3 | (1u << 16); // Region|Index<<16
        auto roadCase = [&](const char* w) {
            float wO = -777, wR = -777;
            Vec vO{-9, -9, -9}, vR{-9, -9, -9};
            bool a = oRoad(nodeAddr, &wO, &vO);
            bool b = rRoad(nodeAddr, &wR, &vR);
            c.expectEq(a, b, w);
            c.expectF32(wO, wR, w);
            c.expectMem(&vO, &vR, sizeof(Vec), w);
        };
        // lanes: link1 2+1=3, link2 1+1=2 -> width 5+15=20.
        seedLink(linksA, 1, 80, 160, static_cast<unsigned char>(2 | (1 << 3)));
        seedLink(linksB, 2, 240, 80, static_cast<unsigned char>(1 | (1 << 3)));
        roadCase("RoadBlock wider1");
        // Seri 2 vs 2 -> Link2 menang (width sama, vec sama).
        seedLink(linksA, 1, 80, 160, static_cast<unsigned char>(1 | (1 << 3)));
        roadCase("RoadBlock tie");
        // Delta nol -> Normalise vektor nol.
        seedLink(linksB, 2, 80, 160, static_cast<unsigned char>(3 | (3 << 3)));
        roadCase("RoadBlock zero delta");
        // Region link2 null -> false, out sentinel utuh.
        for (int side = 0; side < 2; ++side)
            store<void*>((side ? paths.r : paths.o), 0x1008 + 5 * 8, nullptr);
        roadCase("RoadBlock link2 region null");
        for (int side = 0; side < 2; ++side) {
            unsigned char* base = side ? paths.r : paths.o;
            for (int i = 0; i < 3; ++i)
                store<void*>(base, laneOff[i] + regions[i] * 8, saved.v[side][i]);
            // Lane lain yang disentuh (pNodes 4/5, pLinks 4/5,
            // pAdjacentLinks 3) dikembalikan dari saved bila sama
            // region; integrator lengkapi restore penuh 72 slot.
        }
    }
}

// ---- CStore 8 bare-ret -------------------------------------------
DT_TEST(gameanim, cstore_bare_ret,
        "_ZN6CStoreI16CAtomicModelInfoLi14000EED2Ev",
        "_ZN6CStoreI22CDamageAtomicModelInfoLi70EED2Ev",
        "_ZN6CStoreI19CLodAtomicModelInfoLi1EED2Ev",
        "_ZN6CStoreI14CTimeModelInfoLi169EED2Ev",
        "_ZN6CStoreI17CLodTimeModelInfoLi1EED2Ev",
        "_ZN6CStoreI16CWeaponModelInfoLi51EED2Ev",
        "_ZN6CStoreI15CClumpModelInfoLi92EED2Ev",
        "_ZN6CStoreI17CVehicleModelInfoLi212EED2Ev") {
    using DtorFn = void (*)(void*);
    const char* syms[] = {
        "_ZN6CStoreI16CAtomicModelInfoLi14000EED2Ev",
        "_ZN6CStoreI22CDamageAtomicModelInfoLi70EED2Ev",
        "_ZN6CStoreI19CLodAtomicModelInfoLi1EED2Ev",
        "_ZN6CStoreI14CTimeModelInfoLi169EED2Ev",
        "_ZN6CStoreI17CLodTimeModelInfoLi1EED2Ev",
        "_ZN6CStoreI16CWeaponModelInfoLi51EED2Ev",
        "_ZN6CStoreI15CClumpModelInfoLi92EED2Ev",
        "_ZN6CStoreI17CVehicleModelInfoLi212EED2Ev",
    };
    alignas(16) unsigned char buf[0x100];
    for (const char* sym : syms) {
        DtorFn oFn, rFn;
        if (!c.pair(sym, oFn, rFn)) continue;
        oFn(nullptr); rFn(nullptr); // bare ret, this tak di-deref
        fillPat(buf, sizeof buf, 7);
        unsigned char before[sizeof buf];
        std::memcpy(before, buf, sizeof buf);
        oFn(buf); rFn(buf);
        c.expectMem(buf, before, sizeof buf, sym);
    }
}

// =================================================================
// PARSIAL — tidak didaftarkan. Aktifkan per case sesudah diag
// perangkat; daftarkan simbol hanya bila bukti dianggap cukup.
// =================================================================

} // namespace wave17_gameanim09_cdstream

// ==================================================================
// saveloadetc/09-collision-store: bisa A/B penuh 37 mangled
// (36 fungsi unik + alias C1/C2 CCollisionData). Case guard
// parsial colstore_parsial_guards (7 simbol) dibuang seluruh-
// nya; LoadCol(int,const char*) parsial memang absen di draft.
// ==================================================================
namespace wave17_saveload09_colstore {

namespace {

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using u64 = uint64_t;
using i8 = int8_t;
using i16 = int16_t;
using i32 = int32_t;

struct Vec { float x, y, z; };                 // CVector 0x0C
struct Rect { float left, top, right, bottom; }; // CRect 0x10
struct ColDef {                                // 0x2C (ColStore.h:31)
    Rect bb; char name[18];
    i16 firstModel, lastModel, refCount;
    u8 loaded, required, inMemoryAlways, interior;
};
struct IplDef {                                // 0x34 (ColAccel.h)
    Rect bb; char name[18];
    i16 firstBuilding, lastBuilding, firstDummy, lastDummy, staticIplIndex;
    u8 interior, loaded, required, ignore, ignoreWhenDeleted, largeIpl;
    u8 pad[2];
};
static_assert(sizeof(Rect) == 0x10 && sizeof(ColDef) == 0x2C &&
              sizeof(IplDef) == 0x34, "col layouts");

template <typename T> void put(void* b, size_t off, T v) {
    std::memcpy(static_cast<u8*>(b) + off, &v, sizeof(T));
}
template <typename T> T get(const void* b, size_t off) {
    T v; std::memcpy(&v, static_cast<const u8*>(b) + off, sizeof(T));
    return v;
}
template <typename T> T filled(u8 v) {
    T t; std::memset(&t, v, sizeof(T)); return t;
}
Vec rv(dt::Ctx& c, float lo = -100.f, float hi = 100.f) {
    return {c.frand(lo, hi), c.frand(lo, hi), c.frand(lo, hi)};
}

#define PAIR(mangled, o, r) if (!c.pair(mangled, o, r)) return

// Resolve a data symbol on one side (0 = orig, 1 = rev).
template <typename T> T* gslot(dt::Ctx& c, int side, const char* m) {
    return side ? c.rev<T*>(m) : c.orig<T*>(m);
}

// ------------------------------------------------------------------
// Per-side fake state. Buffers are static (too large for the stack);
// reset() re-seeds identical bytes on both sides before each sequence.
// ------------------------------------------------------------------
struct Side {
    // CColStore pool: 255 ColDef + flag bytes (hardcoded 255 loops).
    alignas(16) u8 poolObj[0x20];
    ColDef defs[255];
    u8 defFlags[255];
    // Quad tree: root node (0x40) + node pool (0x40 stride) +
    // ptr-node pool (0x10 stride, CPtrNodeSingleLink).
    alignas(16) u8 quadRoot[0x40];
    alignas(16) u8 quadPoolObj[0x20];
    alignas(16) u8 quadNodes[64 * 0x40];
    u8 quadFlags[64];
    alignas(16) u8 ptrPoolObj[0x20];
    alignas(16) u8 ptrNodes[256 * 0x10];
    u8 ptrFlags[256];
    int ptrUsed = 0;
    // CColModel pool (0x38 stride).
    alignas(16) u8 colModelPoolObj[0x20];
    alignas(16) u8 colModels[64 * 0x38];
    u8 colModelFlags[64];
    // Dummy CBaseModelInfo objects (0x48 covers m_lodDistance 0x38).
    alignas(16) u8 modelInfo[16][0x48];
    // CColAccel arrays.
    alignas(16) u8 colItems[64 * 0x30];    // CColAccelItem
    alignas(16) u8 iplItems[64 * 0x14];    // CIplAccelItem
    i32 sectionSize[64];
    IplDef iplDefs[256];
    alignas(16) u8 colBounds[256 * 0x18];  // CColDefAccelItem
    // Dummy entities (0x60 covers numLodChildren 0x58).
    alignas(16) u8 entities[8][0x60];

    void poolInit(u8* obj, void* storage, u8* flags, i32 size,
                  i32 firstFree) {
        std::memset(obj, 0, 0x20);
        put<void*>(obj, 0x00, storage);
        put<void*>(obj, 0x08, flags);
        put<i32>(obj, 0x10, size);
        put<i32>(obj, 0x14, firstFree);
        put<u8>(obj, 0x18, 0); // ownsAllocations: static buffers
        std::memset(flags, 0x80, size); // all free, generation 0
    }
    void reset() {
        std::memset(defs, 0x5A, sizeof defs);
        poolInit(poolObj, defs, defFlags, 255, 0);
        std::memset(quadRoot, 0, sizeof quadRoot);
        put<Rect>(quadRoot, 0x00, {-3000.f, 3000.f, 3000.f, -3000.f});
        put<void*>(quadRoot, 0x10, nullptr); // m_DataItems head
        put<i32>(quadRoot, 0x38, 0);         // depth 0: flat list root
        std::memset(quadNodes, 0x5A, sizeof quadNodes);
        poolInit(quadPoolObj, quadNodes, quadFlags, 64, -1);
        std::memset(ptrNodes, 0, sizeof ptrNodes);
        poolInit(ptrPoolObj, ptrNodes, ptrFlags, 256, -1);
        ptrUsed = 0;
        std::memset(colModels, 0x5A, sizeof colModels);
        poolInit(colModelPoolObj, colModels, colModelFlags, 64, 0);
        std::memset(modelInfo, 0, sizeof modelInfo);
        std::memset(colItems, 0x5A, sizeof colItems);
        std::memset(iplItems, 0x5A, sizeof iplItems);
        std::memset(sectionSize, 0x5A, sizeof sectionSize);
        std::memset(iplDefs, 0x5A, sizeof iplDefs);
        std::memset(colBounds, 0x5A, sizeof colBounds);
        std::memset(entities, 0, sizeof entities);
    }
    // Mark slot used with a fully specified ColDef.
    void useDef(int slot, ColDef d) {
        defs[slot] = d;
        defFlags[slot] = 0x01; // used, generation 1
    }
    // Prepend def to the flat root list with a pool ptr-node, exactly
    // as CQuadTreeNode::AddItem at depth 0 would leave it.
    void treeAdd(void* item) {
        u8* node = ptrNodes + ptrUsed * 0x10;
        ptrFlags[ptrUsed] = 0x01;
        ++ptrUsed;
        put<void*>(node, 0x00, item);
        put<void*>(node, 0x08, get<void*>(quadRoot, 0x10));
        put<void*>(quadRoot, 0x10, node);
    }
    // Slot indices of root list items, in list order (-1 = foreign).
    int treeItems(int* out, int maxOut) const {
        int n = 0;
        for (u8* node = get<u8*>(quadRoot, 0x10); node && n < maxOut;
             node = get<u8*>(node, 0x08)) {
            const ColDef* d = get<const ColDef*>(node, 0x00);
            out[n++] = (d >= defs && d < defs + 255)
                           ? int(d - defs) : -1;
        }
        return n;
    }
};
Side g_side[2];

// Fake CBaseModelInfo vtable: slot 5 GetModelType -> 1 (atomic),
// slot 6 GetTimeInfo -> nullptr (SetColModel dereferences it when
// owns=true); everything else returns 0/nullptr.
void* fakeRetNull(void*) { return nullptr; }
i32 fakeRetOne(void*) { return 1; }
void* g_fakeVtable[16] = {
    (void*)fakeRetNull, (void*)fakeRetNull, (void*)fakeRetNull,
    (void*)fakeRetNull, (void*)fakeRetNull, (void*)fakeRetOne,
    (void*)fakeRetNull, (void*)fakeRetNull, (void*)fakeRetNull,
    (void*)fakeRetNull, (void*)fakeRetNull, (void*)fakeRetNull,
    (void*)fakeRetNull, (void*)fakeRetNull, (void*)fakeRetNull,
    (void*)fakeRetNull,
};
void initModelInfo(Side& s, int idx, u16 flags, void* colModel,
                   float lodDist = 100.f, u32 hash = 0) {
    u8* m = s.modelInfo[idx];
    std::memset(m, 0, 0x48);
    put<void*>(m, 0x00, g_fakeVtable);
    put<u32>(m, 0x08, hash);          // m_hashKey
    put<u16>(m, 0x2C, flags);         // m_flags (0x80 = owns col model)
    put<void*>(m, 0x30, colModel);    // m_pColModel
    put<float>(m, 0x38, lodDist);     // m_lodDistance
}

// Install per-side globals; returns false (recorded) if a slot is
// missing on either side. Saved originals are restored by ~Guard.
struct Guard {
    struct Saved { void** slot; void* old; };
    Saved saved[64];
    int nSaved = 0;
    bool ok = true;
    void set(dt::Ctx& c, int side, const char* m, void* value) {
        void** slot = gslot<void*>(c, side, m);
        if (!slot) { c.check(false, m); ok = false; return; }
        if (nSaved < 64) saved[nSaved++] = {slot, *slot};
        *slot = value;
    }
    void setI32(dt::Ctx& c, int side, const char* m, i32 value) {
        i32* slot = gslot<i32>(c, side, m);
        if (!slot) { c.check(false, m); ok = false; return; }
        if (nSavedI32 < 32) savedI32[nSavedI32++] = {slot, *slot};
        *slot = value;
    }
    // Object/array globals (ms_colModelCache, ms_aInfoForModel,
    // TheCamera, ...): the symbol address IS the object; seed bytes
    // in place and restore the saved copy afterwards.
    struct SavedBytes { u8* addr; u8 buf[0x68]; size_t n; };
    SavedBytes savedBytes[8];
    int nSavedBytes = 0;
    void seedBytes(dt::Ctx& c, int side, const char* m, const void* src,
                   size_t n) {
        u8* addr = gslot<u8>(c, side, m);
        if (!addr || n > 0x68) { c.check(false, m); ok = false; return; }
        if (nSavedBytes < 8) {
            SavedBytes& s = savedBytes[nSavedBytes++];
            s.addr = addr; s.n = n;
            std::memcpy(s.buf, addr, n);
        }
        std::memcpy(addr, src, n);
    }
    u8* bytesAddr(dt::Ctx& c, int side, const char* m) {
        u8* addr = gslot<u8>(c, side, m);
        if (!addr) { c.check(false, m); ok = false; }
        return addr;
    }
    struct SavedI32 { i32* slot; i32 old; };
    SavedI32 savedI32[32];
    int nSavedI32 = 0;
    ~Guard() {
        for (int i = nSaved - 1; i >= 0; --i) *saved[i].slot = saved[i].old;
        for (int i = nSavedI32 - 1; i >= 0; --i)
            *savedI32[i].slot = savedI32[i].old;
        for (int i = nSavedBytes - 1; i >= 0; --i)
            std::memcpy(savedBytes[i].addr, savedBytes[i].buf,
                        savedBytes[i].n);
    }
};

bool installStore(dt::Ctx& c, Guard& g) {
    for (int side = 0; side < 2; ++side) {
        Side& s = g_side[side];
        g.set(c, side, "_ZN9CColStore11ms_pColPoolE", s.poolObj);
        g.set(c, side, "_ZN9CColStore12ms_pQuadTreeE", s.quadRoot);
        g.set(c, side, "_ZN13CQuadTreeNode20ms_pQuadTreeNodePoolE",
              s.quadPoolObj);
        g.set(c, side, "_ZN6CPools25ms_pPtrNodeSingleLinkPoolE",
              s.ptrPoolObj);
        g.set(c, side, "_ZN6CPools16ms_pColModelPoolE",
              s.colModelPoolObj);
    }
    return g.ok;
}

// Point ms_modelInfoPtrs[base..base+count) at the side's dummies.
bool installModelInfos(dt::Ctx& c, Guard& g, int base, int count) {
    for (int side = 0; side < 2; ++side) {
        void** arr = gslot<void*>(c, side,
                                  "_ZN10CModelInfo16ms_modelInfoPtrsE");
        if (!arr) { c.check(false, "ms_modelInfoPtrs"); return false; }
        for (int i = 0; i < count; ++i) {
            if (g.nSaved < 64)
                g.saved[g.nSaved++] = {&arr[base + i], arr[base + i]};
            arr[base + i] = g_side[side].modelInfo[i];
        }
    }
    return true;
}

void expectDefs(dt::Ctx& c, const char* what) {
    c.expectMem(g_side[0].defs, g_side[1].defs, sizeof g_side[0].defs,
                what);
    c.expectMem(g_side[0].defFlags, g_side[1].defFlags, 255, what);
    c.expectEq<i32>(get<i32>(g_side[0].poolObj, 0x14),
                    get<i32>(g_side[1].poolObj, 0x14), what);
}
void expectTree(dt::Ctx& c, const char* what) {
    int a[300], b[300];
    int na = g_side[0].treeItems(a, 300);
    int nb = g_side[1].treeItems(b, 300);
    c.expectEq<i32>(na, nb, what);
    if (na == nb) c.expectMem(a, b, na * sizeof(int), what);
    c.expectMem(g_side[0].ptrFlags, g_side[1].ptrFlags, 256, what);
}

ColDef makeDef(Rect bb, i16 first, i16 last, i16 ref, u8 loaded,
               u8 required, u8 always, u8 interior) {
    ColDef d = filled<ColDef>(0x5A);
    d.bb = bb; d.firstModel = first; d.lastModel = last;
    d.refCount = ref; d.loaded = loaded; d.required = required;
    d.inMemoryAlways = always; d.interior = interior;
    return d;
}

// ------------------------------------------------------------------
// CCollisionData (0x58): counts 0x00..0x06, flag byte 0x07, sphere
// 0x08, box 0x10, line/disk 0x18, triVerts 0x20, tris 0x28, planes
// 0x30, shadTriCount 0x38, shadVertCount 0x3C, shadVerts 0x40,
// shadTris 0x48, modelSec 0x50. CColTriangle 0x10 (3xi32 + surf +
// lighting). CColTrianglePlane 0x14.
// ------------------------------------------------------------------
void setDataCounts(u8* d, i16 spheres, i16 boxes, i16 tris, i8 lines,
                   u8 flags) {
    put<i16>(d, 0x00, spheres); put<i16>(d, 0x02, boxes);
    put<i16>(d, 0x04, tris); put<i8>(d, 0x06, lines);
    put<u8>(d, 0x07, flags);
}
void makeTris(u8* tris, const i32 idx[][3], int n, dt::Ctx& c) {
    for (int i = 0; i < n; ++i) {
        put<i32>(tris + i * 0x10, 0x00, idx[i][0]);
        put<i32>(tris + i * 0x10, 0x04, idx[i][1]);
        put<i32>(tris + i * 0x10, 0x08, idx[i][2]);
        put<u8>(tris + i * 0x10, 0x0C, u8(c.irand(0, 255)));
        put<u8>(tris + i * 0x10, 0x0D, u8(c.irand(0, 255)));
        put<u8>(tris + i * 0x10, 0x0E, 0xA5);
        put<u8>(tris + i * 0x10, 0x0F, 0xA5);
    }
}

} // namespace

DT_TEST(collision, collision_data_pure,
        "_ZN14CCollisionDataC1Ev",
        "_ZN14CCollisionDataC2Ev",
        "_ZN14CCollisionData23CalculateTrianglePlanesEv",
        "_ZNK14CCollisionData16GetTrianglePointER7CVectori",
        "_ZNK14CCollisionData20GetShadTrianglePointER7CVectori",
        "_ZN14CCollisionData20RemoveTrianglePlanesEv",
        "_ZN14CCollisionData10SetLinkPtrEP5CLinkIPS_E",
        "_ZN14CCollisionData10GetLinkPtrEv",
        "_ZNK14CCollisionData12GetNoVectorsEv",
        "_ZNK14CCollisionData16GetNoShadVectorsEv") {
    using VoidFn = void (*)(void*);
    using PointFn = void (*)(const void*, Vec*, i32);
    using LinkFn = void* (*)(void*);
    using SetLinkFn = void (*)(void*, void*);
    using CountFn = i32 (*)(const void*);

    // ctor C1/C2 on sentinel buffers: counts/pointers zeroed, flag
    // byte low 3 bits cleared, upper bits preserved (and #0xf8).
    for (const char* m : {"_ZN14CCollisionDataC1Ev",
                          "_ZN14CCollisionDataC2Ev"}) {
        VoidFn o, r; PAIR(m, o, r);
        for (u8 pat : {u8(0x00), u8(0xFF), u8(0xA5)}) {
            alignas(16) u8 a[0x58], b[0x58];
            std::memset(a, pat, sizeof a); std::memset(b, pat, sizeof b);
            o(a); r(b);
            c.expectMem(a, b, sizeof a, m);
        }
    }

    // GetTrianglePoint / GetShadTrianglePoint / GetNo*Vectors.
    {
        PointFn oP, rP, oS, rS; CountFn oN, rN, oNS, rNS;
        PAIR("_ZNK14CCollisionData16GetTrianglePointER7CVectori", oP, rP);
        PAIR("_ZNK14CCollisionData20GetShadTrianglePointER7CVectori",
             oS, rS);
        PAIR("_ZNK14CCollisionData12GetNoVectorsEv", oN, rN);
        PAIR("_ZNK14CCollisionData16GetNoShadVectorsEv", oNS, rNS);
        for (int iter = 0; iter < 200; ++iter) {
            Vec verts[8], shad[8];
            for (auto& v : verts) v = rv(c);
            for (auto& v : shad) v = rv(c);
            i32 idx[4][3], sidx[3][3];
            for (auto& t : idx)
                for (auto& i : t) i = c.irand(-2, 7);
            for (auto& t : sidx)
                for (auto& i : t) i = c.irand(0, 7);
            alignas(16) u8 tris[4 * 0x10], stris[3 * 0x10];
            makeTris(tris, idx, 4, c); makeTris(stris, sidx, 3, c);
            // Rebuild identical tri bytes for both sides is unneeded:
            // the arrays are read-only inputs, shared.
            alignas(16) u8 a[0x58], b[0x58];
            std::memset(a, 0xA5, sizeof a); std::memset(b, 0xA5, sizeof b);
            for (u8* d : {a, b}) {
                setDataCounts(d, 0, 0, 4, 0, 0x04);
                put<void*>(d, 0x20, verts);
                put<void*>(d, 0x28, tris);
                put<i32>(d, 0x38, 3);
                put<void*>(d, 0x40, shad);
                put<void*>(d, 0x48, stris);
            }
            for (int i = 0; i < 8; ++i) {
                Vec oa = filled<Vec>(0xA5), ra = filled<Vec>(0xA5);
                oP(a, &oa, i); rP(b, &ra, i);
                c.expectMem(&oa, &ra, sizeof(Vec), "GetTrianglePoint");
                Vec ob = filled<Vec>(0x5A), rb = filled<Vec>(0x5A);
                oS(a, &ob, i); rS(b, &rb, i);
                c.expectMem(&ob, &rb, sizeof(Vec), "GetShadTrianglePoint");
            }
            c.expectEq<i32>(oN(a), rN(b), "GetNoVectors");
            c.expectEq<i32>(oNS(a), rNS(b), "GetNoShadVectors");
        }
        // No triangles -> 1, arrays never dereferenced (null ok);
        // negative count likewise. Negative indices only.
        for (i16 n : {i16(0), i16(-1), i16(-32768)}) {
            alignas(16) u8 a[0x58], b[0x58];
            std::memset(a, 0, sizeof a); std::memset(b, 0, sizeof b);
            setDataCounts(a, 0, 0, n, 0, 0);
            setDataCounts(b, 0, 0, n, 0, 0);
            put<i32>(a, 0x38, n); put<i32>(b, 0x38, n);
            c.expectEq<i32>(oN(a), rN(b), "GetNoVectors empty");
            c.expectEq<i32>(oNS(a), rNS(b), "GetNoShadVectors empty");
        }
    }

    // CalculateTrianglePlanes: allocates (n+1) planes, Set()s each;
    // spare slot is heap garbage -> masked. Old plane pointer leaks
    // in the original, so start from nullptr on both sides.
    {
        VoidFn o, r;
        PAIR("_ZN14CCollisionData23CalculateTrianglePlanesEv", o, r);
        for (int iter = 0; iter < 100; ++iter) {
            const int n = c.irand(0, 6);
            Vec verts[16];
            for (auto& v : verts) v = rv(c, -10.f, 10.f);
            if (iter % 10 == 0 && n > 0) verts[1] = verts[0]; // degenerate
            i32 idx[6][3];
            for (int i = 0; i < n; ++i)
                for (int k = 0; k < 3; ++k) idx[i][k] = c.irand(0, 15);
            alignas(16) u8 tris[6 * 0x10];
            makeTris(tris, idx, n, c);
            alignas(16) u8 a[0x58], b[0x58];
            std::memset(a, 0xA5, sizeof a); std::memset(b, 0xA5, sizeof b);
            for (u8* d : {a, b}) {
                setDataCounts(d, 0, 0, i16(n), 0, 0);
                put<void*>(d, 0x20, verts);
                put<void*>(d, 0x28, tris);
                put<void*>(d, 0x30, nullptr);
            }
            o(a); r(b);
            u8* pa = get<u8*>(a, 0x30);
            u8* pb = get<u8*>(b, 0x30);
            c.check((pa != nullptr) == (pb != nullptr),
                    "CalculateTrianglePlanes alloc");
            if (pa && pb && n > 0)
                c.expectMem(pa, pb, n * 0x14, "triangle planes");
            std::free(pa); std::free(pb); // CMemoryMgr::Free == free
        }
    }

    // RemoveTrianglePlanes / SetLinkPtr / GetLinkPtr. Link slot at
    // align8(n*0x14) in the plane array; neither null-checks it.
    {
        VoidFn oRm, rRm; SetLinkFn oSet, rSet; LinkFn oGet, rGet;
        PAIR("_ZN14CCollisionData20RemoveTrianglePlanesEv", oRm, rRm);
        PAIR("_ZN14CCollisionData10SetLinkPtrEP5CLinkIPS_E", oSet, rSet);
        PAIR("_ZN14CCollisionData10GetLinkPtrEv", oGet, rGet);
        for (i16 n : {i16(0), i16(1), i16(2), i16(3), i16(7), i16(48)}) {
            const size_t bytes = ((size_t(n) * 0x14 + 7) & ~size_t(7)) + 8;
            u8* pa = static_cast<u8*>(std::malloc(bytes));
            u8* pb = static_cast<u8*>(std::malloc(bytes));
            std::memset(pa, 0xA5, bytes); std::memset(pb, 0xA5, bytes);
            alignas(16) u8 a[0x58], b[0x58];
            std::memset(a, 0, sizeof a); std::memset(b, 0, sizeof b);
            setDataCounts(a, 0, 0, n, 0, 0);
            setDataCounts(b, 0, 0, n, 0, 0);
            put<void*>(a, 0x30, pa); put<void*>(b, 0x30, pb);
            void* link = reinterpret_cast<void*>(uintptr_t(0x12345000));
            oSet(a, link); rSet(b, link);
            c.expectMem(pa, pb, bytes, "SetLinkPtr");
            c.check(oGet(a) == link && rGet(b) == link, "GetLinkPtr");
            oSet(a, nullptr); rSet(b, nullptr);
            c.check(oGet(a) == nullptr && rGet(b) == nullptr,
                    "GetLinkPtr null");
            oRm(a); rRm(b); // frees pa/pb
            c.check(get<void*>(a, 0x30) == nullptr &&
                    get<void*>(b, 0x30) == nullptr,
                    "RemoveTrianglePlanes nulls");
            oRm(a); rRm(b); // nullptr: FreeIf no-op
        }
    }
}

namespace {

// Build a CCollisionData + owned arrays (malloc, so CMemoryMgr::Free
// in either library can free them). Element sizes: sphere 0x14,
// box 0x1C, line 0x20, disk 0x24, tri 0x10, plane 0x14, vec 0x0C.
struct DataFixture {
    alignas(16) u8 d[0x58];
    void init(dt::Ctx& c, i16 spheres, i16 boxes, i16 tris, i8 lines,
              bool disks, bool shadow, i32 shadTris) {
        std::memset(d, 0xA5, sizeof d);
        setDataCounts(d, spheres, boxes, tris, lines,
                      u8((disks ? 1 : 0) | 0x02 | (shadow ? 4 : 0)));
        auto alloc = [&](size_t off, size_t bytes) {
            void* p = bytes ? std::malloc(bytes) : nullptr;
            if (p) std::memset(p, 0xA5, bytes);
            put<void*>(d, off, p);
            return static_cast<u8*>(p);
        };
        u8* sp = alloc(0x08, size_t(spheres > 0 ? spheres : 0) * 0x14);
        for (int i = 0; i < spheres; ++i) { // centre + radius + data
            put<Vec>(sp + i * 0x14, 0x00, rv(c));
            put<float>(sp + i * 0x14, 0x0C, c.frand(0.f, 5.f));
        }
        u8* bx = alloc(0x10, size_t(boxes > 0 ? boxes : 0) * 0x1C);
        for (int i = 0; i < boxes; ++i) {
            put<Vec>(bx + i * 0x1C, 0x00, rv(c, -10.f, 0.f));
            put<Vec>(bx + i * 0x1C, 0x0C, rv(c, 0.f, 10.f));
        }
        alloc(0x18, size_t(lines > 0 ? lines : 0) *
                        (disks ? 0x24 : 0x20));
        // Vertices: max tri index is 5 below, so 6+ vectors.
        u8* verts = alloc(0x20, tris > 0 ? 8 * 0x0C : 0);
        for (int i = 0; i < 8 && verts; ++i)
            put<Vec>(verts, i * 0x0C, rv(c, -10.f, 10.f));
        u8* tr = alloc(0x28, size_t(tris > 0 ? tris : 0) * 0x10);
        for (int i = 0; i < tris; ++i) {
            i32 idx[1][3] = {{i % 6, (i + 1) % 6, (i + 2) % 6}};
            makeTris(tr + i * 0x10, idx, 1, c);
        }
        put<void*>(d, 0x30, nullptr); // planes: set by caller if wanted
        put<i32>(d, 0x38, shadTris);
        put<i32>(d, 0x3C, 0x11223344); // shadVertCount sentinel
        u8* sv = alloc(0x40, shadTris > 0 ? 8 * 0x0C : 0);
        for (int i = 0; i < 8 && sv; ++i)
            put<Vec>(sv, i * 0x0C, rv(c, -10.f, 10.f));
        u8* st = alloc(0x48, size_t(shadTris > 0 ? shadTris : 0) * 0x10);
        for (int i = 0; i < shadTris; ++i) {
            i32 idx[1][3] = {{i % 6, (i + 2) % 6, (i + 4) % 6}};
            makeTris(st + i * 0x10, idx, 1, c);
        }
        put<void*>(d, 0x50, reinterpret_cast<void*>(uintptr_t(0x777000)));
    }
    void freeArrays() {
        for (size_t off : {0x08, 0x10, 0x18, 0x20, 0x28, 0x30, 0x40,
                           0x48}) {
            std::free(get<void*>(d, off));
            put<void*>(d, off, nullptr);
        }
    }
};
// Compare two data headers with pointers normalised to null/non-null
// plus array contents. Sphere tail byte (+0x13) is masked when the
// destination was reallocated (heap garbage; Copy writes 0x13 bytes).
void expectData(dt::Ctx& c, const u8* a, const u8* b, const char* what) {
    alignas(16) u8 x[0x58], y[0x58];
    std::memcpy(x, a, 0x58); std::memcpy(y, b, 0x58);
    for (size_t off : {0x08, 0x10, 0x18, 0x20, 0x28, 0x30, 0x40, 0x48,
                       0x50}) {
        void* pa = get<void*>(x, off);
        void* pb = get<void*>(y, off);
        c.check((pa != nullptr) == (pb != nullptr), what);
        put<void*>(x, off, pa ? reinterpret_cast<void*>(uintptr_t(1))
                              : nullptr);
        put<void*>(y, off, pb ? reinterpret_cast<void*>(uintptr_t(1))
                              : nullptr);
    }
    c.expectMem(x, y, 0x58, what);
    auto cmpArr = [&](size_t off, size_t bytes) {
        const void* pa = get<const void*>(a, off);
        const void* pb = get<const void*>(b, off);
        if (pa && pb && bytes) c.expectMem(pa, pb, bytes, what);
    };
    const i16 ns = get<i16>(a, 0x00), nb = get<i16>(a, 0x02);
    const i16 nt = get<i16>(a, 0x04);
    const i8 nl = get<i8>(a, 0x06);
    const bool disks = get<u8>(a, 0x07) & 1;
    if (ns > 0) { // mask sphere tail bytes
        const u8* pa = get<const u8*>(a, 0x08);
        const u8* pb = get<const u8*>(b, 0x08);
        if (pa && pb)
            for (int i = 0; i < ns; ++i)
                c.expectMem(pa + i * 0x14, pb + i * 0x14, 0x13, what);
    }
    cmpArr(0x10, size_t(nb > 0 ? nb : 0) * 0x1C);
    cmpArr(0x18, size_t(nl > 0 ? nl : 0) * (disks ? 0x24 : 0x20));
    cmpArr(0x28, size_t(nt > 0 ? nt : 0) * 0x10);
    const i32 nst = get<i32>(a, 0x38);
    cmpArr(0x48, size_t(nst > 0 ? nst : 0) * 0x10);
    // Vertex arrays are sized (maxIndex+1); fixtures use index <= 5.
    if (nt > 0) cmpArr(0x20, 6 * 0x0C);
    if (nst > 0 && (get<u8>(a, 0x07) & 4)) cmpArr(0x40, 6 * 0x0C);
}

} // namespace

DT_TEST(collision, collision_data_copy_remove,
        "_ZN14CCollisionData22RemoveCollisionVolumesEv",
        "_ZN14CCollisionData4CopyERKS_") {
    using CopyFn = void* (*)(void*, const void*);
    using VoidFn = void (*)(void*);
    CopyFn oCopy, rCopy; VoidFn oRm, rRm;
    PAIR("_ZN14CCollisionData4CopyERKS_", oCopy, rCopy);
    PAIR("_ZN14CCollisionData22RemoveCollisionVolumesEv", oRm, rRm);

    // Copy: dst pre-seeded per side (equal counts = reuse, differing
    // = realloc, zero source = free+null), src shared read-only.
    // Excluded quirks: tri index >= 0xFFFF (vertex count wraps to a
    // dangling pointer in the original) and negative counts.
    struct Shape { i16 s, b, t; i8 l; bool disks, shadow; i32 st; };
    const Shape srcShapes[] = {
        {0, 0, 0, 0, false, false, 0}, {3, 2, 4, 2, false, true, 3},
        {1, 0, 1, 3, true, false, 0},  {0, 5, 0, 0, false, true, 2},
        {2, 2, 6, 1, true, true, 1},
    };
    const Shape dstShapes[] = {
        {0, 0, 0, 0, false, false, 0}, {3, 2, 4, 2, false, true, 3},
        {5, 1, 2, 4, true, false, 5},  {1, 1, 1, 1, false, false, 1},
    };
    for (const auto& ss : srcShapes) {
        DataFixture src;
        src.init(c, ss.s, ss.b, ss.t, ss.l, ss.disks, ss.shadow, ss.st);
        for (const auto& ds : dstShapes) {
            DataFixture da, db;
            // Identical dst bytes: build once, clone header, but the
            // arrays must be separate allocations per side. Rebuild
            // with the same rng state would differ; instead copy the
            // array contents after building db from da's shape.
            da.init(c, ds.s, ds.b, ds.t, ds.l, ds.disks, ds.shadow,
                    ds.st);
            db.init(c, ds.s, ds.b, ds.t, ds.l, ds.disks, ds.shadow,
                    ds.st);
            for (size_t off : {0x08, 0x10, 0x18, 0x20, 0x28, 0x40,
                               0x48}) {
                void* pa = get<void*>(da.d, off);
                void* pb = get<void*>(db.d, off);
                // sizes are shape-derived and equal on both sides
                if (pa && pb) {
                    size_t bytes = 0;
                    if (off == 0x08) bytes = size_t(ds.s > 0 ? ds.s : 0) * 0x14;
                    if (off == 0x10) bytes = size_t(ds.b > 0 ? ds.b : 0) * 0x1C;
                    if (off == 0x18) bytes = size_t(ds.l > 0 ? ds.l : 0) * (ds.disks ? 0x24 : 0x20);
                    if (off == 0x20 || off == 0x40) bytes = 8 * 0x0C;
                    if (off == 0x28) bytes = size_t(ds.t > 0 ? ds.t : 0) * 0x10;
                    if (off == 0x48) bytes = size_t(ds.st > 0 ? ds.st : 0) * 0x10;
                    if (bytes) std::memcpy(pb, pa, bytes);
                }
            }
            std::memcpy(db.d, da.d, 0x08); // counts/flags identical
            // plane array + modelSec must be untouched by Copy
            void* planeA = std::malloc(0x40);
            void* planeB = std::malloc(0x40);
            std::memset(planeA, 0xA5, 0x40);
            std::memset(planeB, 0xA5, 0x40);
            put<void*>(da.d, 0x30, planeA);
            put<void*>(db.d, 0x30, planeB);
            void* ra = oCopy(da.d, src.d);
            void* rb = rCopy(db.d, src.d);
            c.check(ra == da.d && rb == db.d, "Copy returns this");
            expectData(c, da.d, db.d, "CCollisionData::Copy");
            c.expectMem(planeA, planeB, 0x40, "Copy leaves planes");
            da.freeArrays(); db.freeArrays();
        }
        src.freeArrays();
    }

    // RemoveCollisionVolumes: frees volume arrays, then
    // CCollision::RemoveTrianglePlanes(this) unlinks the plane link
    // into ms_colModelCache's free list. Seed a fake cache (0x68:
    // used head/tail 0x00/0x18, free head/tail 0x30/0x48, store
    // 0x60; CLink 0x18 item/prev/next) on BOTH sides.
    {
        Guard g;
        // ms_colModelCache is an OBJECT global: seed its bytes in
        // place on each side (sentinel pointers must address that
        // side's own cache object).
        u8* cache[2] = {g.bytesAddr(c, 0,
                                     "_ZN10CCollision16ms_colModelCacheE"),
                        g.bytesAddr(c, 1,
                                     "_ZN10CCollision16ms_colModelCacheE")};
        alignas(16) static u8 linkNode[2][0x18];
        for (int side = 0; side < 2; ++side) {
            if (!cache[side]) return;
            alignas(16) u8 tmpl[0x68];
            std::memset(tmpl, 0, sizeof tmpl);
            put<void*>(tmpl, 0x00 + 0x10, cache[side] + 0x18);
            put<void*>(tmpl, 0x18 + 0x08, cache[side] + 0x00);
            put<void*>(tmpl, 0x30 + 0x10, cache[side] + 0x48);
            put<void*>(tmpl, 0x48 + 0x08, cache[side] + 0x30);
            g.seedBytes(c, side, "_ZN10CCollision16ms_colModelCacheE",
                        tmpl, 0x68);
            std::memset(linkNode[side], 0, 0x18);
        }
        if (!g.ok) return;
        for (int withPlanes = 0; withPlanes < 2; ++withPlanes) {
            DataFixture da, db;
            da.init(c, 2, 1, 3, 2, false, true, 2);
            db.init(c, 2, 1, 3, 2, false, true, 2);
            // identical scalar header (arrays differ, contents equal
            // enough: only counts/flags/pointers-nullness compared)
            std::memcpy(db.d, da.d, 0x08);
            put<i32>(db.d, 0x38, get<i32>(da.d, 0x38));
            put<i32>(db.d, 0x3C, get<i32>(da.d, 0x3C));
            DataFixture* fx[2] = {&da, &db};
            for (int side = 0; side < 2; ++side) {
                if (withPlanes) {
                    // 3 tris -> link slot at align8(3*0x14)=0x40
                    u8* planes = static_cast<u8*>(std::malloc(0x48));
                    std::memset(planes, 0xA5, 0x48);
                    put<void*>(planes, 0x40, linkNode[side]);
                    put<void*>(fx[side]->d, 0x30, planes);
                    // link currently in used list between sentinels
                    put<void*>(linkNode[side], 0x00, fx[side]->d);
                    put<void*>(linkNode[side], 0x08, cache[side]);
                    put<void*>(linkNode[side], 0x10, cache[side] + 0x18);
                    put<void*>(cache[side], 0x10, linkNode[side]);
                    put<void*>(cache[side] + 0x18, 0x08,
                               linkNode[side]);
                } else {
                    put<void*>(fx[side]->d, 0x30, nullptr);
                }
            }
            oRm(da.d); rRm(db.d);
            expectData(c, da.d, db.d, "RemoveCollisionVolumes");
            // shadow counts / modelSec / flag byte left as-is is
            // covered by expectData's header compare. Cache: free
            // head now points at the link (normalised), used list
            // back to sentinels.
            for (int side = 0; side < 2; ++side) {
                void* usedNext = get<void*>(cache[side], 0x10);
                c.check(usedNext == cache[side] + 0x18,
                        "cache used list restored");
                if (withPlanes) {
                    c.check(get<void*>(cache[side], 0x30 + 0x10) ==
                                linkNode[side],
                            "cache free head is link");
                    c.check(get<void*>(linkNode[side], 0x08) ==
                                cache[side] + 0x30,
                            "link prev is free head");
                }
            }
            da.freeArrays(); db.freeArrays(); // planes already freed
        }
    }
}

DT_TEST(collision, colstore_slots,
        "_ZN9CColStore10AddColSlotEPKc",
        "_ZN9CColStore13RemoveColSlotEi",
        "_ZN9CColStore9RemoveColEi",
        "_ZN9CColStore11FindColSlotEPKc",
        "_ZN9CColStore6AddRefEi",
        "_ZN9CColStore9RemoveRefEi",
        "_ZN9CColStore14GetBoundingBoxEi",
        "_ZN9CColStore17IncludeModelIndexEii") {
    using AddSlotFn = i32 (*)(const char*);
    using SlotFn = void (*)(i32);
    using IncludeFn = void (*)(i32, i32);
    using BBoxFn = Rect* (*)(i32);
    AddSlotFn oAdd, rAdd, oFind, rFind;
    SlotFn oRmSlot, rRmSlot, oRm, rRm, oAddRef, rAddRef, oRmRef, rRmRef;
    IncludeFn oInc, rInc; BBoxFn oBB, rBB;
    PAIR("_ZN9CColStore10AddColSlotEPKc", oAdd, rAdd);
    PAIR("_ZN9CColStore13RemoveColSlotEi", oRmSlot, rRmSlot);
    PAIR("_ZN9CColStore9RemoveColEi", oRm, rRm);
    PAIR("_ZN9CColStore11FindColSlotEPKc", oFind, rFind);
    PAIR("_ZN9CColStore6AddRefEi", oAddRef, rAddRef);
    PAIR("_ZN9CColStore9RemoveRefEi", oRmRef, rRmRef);
    PAIR("_ZN9CColStore14GetBoundingBoxEi", oBB, rBB);
    PAIR("_ZN9CColStore17IncludeModelIndexEii", oInc, rInc);

    Guard g;
    g_side[0].reset(); g_side[1].reset();
    if (!installStore(c, g)) return;
    if (!installModelInfos(c, g, 100, 8)) return;

    // FindColSlot: stub in this build, always -1, name never read.
    const char* findNames[] = {"generic", "", "procobj", nullptr};
    for (const char* name : findNames)
        c.expectEq<i32>(oFind(name), rFind(name), "FindColSlot");

    // AddColSlot: name inspected (proc*/interior prefixes, case
    // insensitive) but NOT stored -- sentinel name bytes must
    // survive. Pool scan/generation quirks compared via flags +
    // firstFree. Full pool dereferences the null slot: excluded.
    const char* names[] = {
        "generic", "procobj", "PROC_INT", "proc_int2x", "proc",
        "int_la", "int_la2", "INT_SF", "int_veg", "int_cont",
        "gen_int1", "gen_intb", "savehous", "props", "props2",
        "props3", "levelmap", "stadint", "stadintx", "", "x",
    };
    for (const char* name : names) {
        i32 a = oAdd(name), b = rAdd(name);
        c.expectEq<i32>(a, b, "AddColSlot index");
        expectDefs(c, "AddColSlot defs");
    }
    // Slots are now 1..21 used (scan starts after firstFree).

    // AddRef/RemoveRef: direct slot access, int16 wrap, free slots
    // included (no validity check).
    for (int slot : {1, 2, 21, 100, 254}) {
        for (int side = 0; side < 2; ++side)
            g_side[side].defs[slot].refCount = 32767;
        oAddRef(slot); rAddRef(slot);
        oAddRef(slot); rAddRef(slot);
        oRmRef(slot); rRmRef(slot);
        expectDefs(c, "AddRef/RemoveRef wrap");
    }

    // GetBoundingBox: valid slot -> &def.bb (offset compared);
    // free slot -> nullptr (address 0, never dereferenced).
    for (int slot : {1, 5, 21, 22, 254}) {
        Rect* a = oBB(slot);
        Rect* b = rBB(slot);
        i32 oa = a ? i32(reinterpret_cast<ColDef*>(a) - g_side[0].defs)
                   : -1;
        i32 ob = b ? i32(reinterpret_cast<ColDef*>(b) - g_side[1].defs)
                   : -1;
        c.expectEq<i32>(oa, ob, "GetBoundingBox slot");
        if (a && b) c.expectMem(a, b, sizeof(Rect), "GetBoundingBox");
    }

    // IncludeModelIndex: expands [first,last], int16 truncation.
    // Free slot dereferences nullptr in the original: excluded.
    for (auto [slot, model] : {std::pair{1, 100}, {1, 50}, {1, 70000},
                               {2, -5}, {3, 32767}, {3, 32768}}) {
        oInc(slot, model); rInc(slot, model);
        expectDefs(c, "IncludeModelIndex");
    }

    // RemoveCol / RemoveColSlot: unload models in [first,last] whose
    // col model is owned (flags & 0x80) and level == slot.
    // Model infos 100..107; col models are pool slots with
    // m_level at +0x28, m_pColData at +0x30 (null = nothing to free).
    for (int iter = 0; iter < 2; ++iter) {
        for (int side = 0; side < 2; ++side) {
            Side& s = g_side[side];
            s.reset();
            for (int i = 0; i < 8; ++i) {
                u8* cm = s.colModels + i * 0x38;
                std::memset(cm, 0xA5, 0x38);
                put<u8>(cm, 0x28, u8(i % 3 == 0 ? 7 : 9)); // level
                put<u8>(cm, 0x29, 0); // flags: not single-alloc
                put<void*>(cm, 0x30, nullptr);
                s.colModelFlags[i] = 0x01;
                initModelInfo(s, i, i % 2 ? 0x80 : 0x00, cm);
            }
            // slot 7 loaded, models 100..107; slot 8 not loaded
            s.useDef(7, makeDef({-10, 10, 10, -10}, 100, 107, 0,
                                1, 0, 0, 0));
            s.useDef(8, makeDef({-10, 10, 10, -10}, 100, 107, 0,
                                0, 0, 0, 0));
            s.treeAdd(&s.defs[7]);
            s.treeAdd(&s.defs[8]);
        }
        if (!installStore(c, g)) return;
        if (iter == 0) { oRm(7); rRm(7); }
        else { oRmSlot(7); rRmSlot(7); }
        expectDefs(c, iter ? "RemoveColSlot" : "RemoveCol");
        expectTree(c, "RemoveCol tree");
        c.expectMem(g_side[0].modelInfo, g_side[1].modelInfo,
                    sizeof g_side[0].modelInfo, "RemoveCol modelInfo");
        // col model headers: m_pColData nulled only where unloaded;
        // compare with pointer words normalised by expectData-style
        // masking is overkill -- data was null, headers untouched
        // except RemoveCollisionVolumes' null store.
        c.expectMem(g_side[0].colModels, g_side[1].colModels,
                    8 * 0x38, "RemoveCol colModels");
    }
    // RemoveColSlot on a not-loaded slot: tree delete + pool delete
    // only. (Free-slot RemoveColSlot writes before the flag map via
    // PoolDelete(nullptr): excluded, see .md.)
    oRmSlot(8); rRmSlot(8);
    expectDefs(c, "RemoveColSlot not loaded");
    expectTree(c, "RemoveColSlot not loaded tree");
}

DT_TEST(collision, colstore_initialise_shutdown,
        "_ZN9CColStore10InitialiseEv",
        "_ZN9CColStore8ShutdownEv") {
    using VoidFn = void (*)();
    VoidFn oInit, rInit, oShut, rShut;
    PAIR("_ZN9CColStore10InitialiseEv", oInit, rInit);
    PAIR("_ZN9CColStore8ShutdownEv", oShut, rShut);

    Guard g;
    g_side[0].reset(); g_side[1].reset();
    if (!installStore(c, g)) return;
    // Initialise with ms_pColPool == nullptr: creates the 255 pool,
    // AddColSlot("generic"), new CQuadTreeNode(rect, 3) from the
    // quad pool. Name bytes of slot 1 are heap garbage (name is
    // never stored): masked. m_onlyBB is not reset (not compared).
    for (int side = 0; side < 2; ++side)
        g.set(c, side, "_ZN9CColStore11ms_pColPoolE", nullptr);
    oInit(); rInit();
    void* pool[2]; void* tree[2];
    for (int side = 0; side < 2; ++side) {
        pool[side] = *gslot<void*>(c, side, "_ZN9CColStore11ms_pColPoolE");
        tree[side] = *gslot<void*>(c, side, "_ZN9CColStore12ms_pQuadTreeE");
        c.check(pool[side] != nullptr && tree[side] != nullptr,
                "Initialise globals");
    }
    if (pool[0] && pool[1]) {
        ColDef* defsA = get<ColDef*>(pool[0], 0x00);
        ColDef* defsB = get<ColDef*>(pool[1], 0x00);
        u8* flagsA = get<u8*>(pool[0], 0x08);
        u8* flagsB = get<u8*>(pool[1], 0x08);
        c.expectEq<i32>(get<i32>(pool[0], 0x10), get<i32>(pool[1], 0x10),
                        "Initialise pool size");
        c.expectEq<i32>(get<i32>(pool[0], 0x14), get<i32>(pool[1], 0x14),
                        "Initialise firstFree");
        c.expectMem(flagsA, flagsB, 255, "Initialise flags");
        alignas(16) ColDef da, db;
        std::memcpy(&da, &defsA[1], sizeof da);
        std::memcpy(&db, &defsB[1], sizeof db);
        std::memset(da.name, 0, sizeof da.name);
        std::memset(db.name, 0, sizeof db.name);
        c.expectMem(&da, &db, sizeof da, "Initialise generic slot");
    }
    if (tree[0] && tree[1]) {
        // root: rect, empty list, null children, depth 3; pad at
        // 0x3C is uninitialised in the original: masked.
        alignas(16) u8 ta[0x40], tb[0x40];
        std::memcpy(ta, tree[0], 0x40); std::memcpy(tb, tree[1], 0x40);
        for (u8* t : {ta, tb}) {
            put<void*>(t, 0x10, nullptr);
            for (int i = 0; i < 4; ++i)
                put<void*>(t, 0x18 + i * 8, nullptr);
            put<i32>(t, 0x3C, 0);
        }
        // children/list pointers were null already; compare rest
        c.expectMem(ta, tb, 0x40, "Initialise quad root");
        c.expectMem(g_side[0].quadFlags, g_side[1].quadFlags, 64,
                    "Initialise quad pool flags");
    }
    // Second Initialise: pool exists, so only AddColSlot + a fresh
    // quad root (old root leaks in the original).
    oInit(); rInit();
    // Shutdown: RemoveColSlot every valid slot, free pool + tree,
    // globals nulled. Quad dtor Flushes item lists (empty here).
    oShut(); rShut();
    for (int side = 0; side < 2; ++side) {
        c.check(*gslot<void*>(c, side, "_ZN9CColStore11ms_pColPoolE") ==
                    nullptr,
                "Shutdown pool null");
        c.check(*gslot<void*>(c, side, "_ZN9CColStore12ms_pQuadTreeE") ==
                    nullptr,
                "Shutdown tree null");
    }
    c.expectMem(g_side[0].quadFlags, g_side[1].quadFlags, 64,
                "Shutdown quad pool flags");
    c.expectMem(g_side[0].ptrFlags, g_side[1].ptrFlags, 256,
                "Shutdown ptr pool flags");
}

namespace {

// CStreaming seeding for col slots (model = slot + 25000, info
// stride 0x14: next 0x00, prev 0x02, nextOnCd 0x04, flags 0x06,
// image 0x07, cdPosn 0x08, cdSize 0x0C, status 0x10). List
// sentinels are the last 4 array entries (Init2 TERAMATI:
// startLoaded/endLoaded/startRequested/endRequested at
// total-4..total-1, total 26316). Only entries 24990..25260 and
// the sentinels are saved/seeded/compared; the rest of the array
// is untouched by col-slot operations.
struct StreamingGuard {
    static constexpr int kTotal = 26316;
    u8* info[2] = {};
    alignas(16) u8 saved[2][(25261 - 24990) * 0x14];
    alignas(16) u8 savedSent[2][4 * 0x14];
    bool ok = false;
    bool install(dt::Ctx& c, Guard& g) {
        for (int side = 0; side < 2; ++side) {
            info[side] = g.bytesAddr(
                c, side, "_ZN10CStreaming16ms_aInfoForModelE");
            if (!info[side]) return false;
            std::memcpy(saved[side], info[side] + 24990 * 0x14,
                        sizeof saved[side]);
            std::memcpy(savedSent[side],
                        info[side] + (kTotal - 4) * 0x14,
                        sizeof savedSent[side]);
            std::memset(info[side] + 24990 * 0x14, 0,
                        sizeof saved[side]);
            for (int i = 24990; i < 25261; ++i) {
                put<i16>(info[side] + i * 0x14, 0x00, -1);
                put<i16>(info[side] + i * 0x14, 0x02, -1);
            }
            for (int s = 0; s < 4; ++s) {
                u8* e = info[side] + (kTotal - 4 + s) * 0x14;
                std::memset(e, 0, 0x14);
                put<i16>(e, 0x00, i16(kTotal - 4 + (s | 1)));
                put<i16>(e, 0x02, i16(kTotal - 4 + (s & ~1)));
            }
            g.set(c, side, "_ZN14CStreamingInfo13ms_pArrayBaseE",
                  info[side]);
            g.set(c, side, "_ZN10CStreaming19ms_pStartLoadedListE",
                  info[side] + (kTotal - 4) * 0x14);
            g.set(c, side, "_ZN10CStreaming17ms_pEndLoadedListE",
                  info[side] + (kTotal - 3) * 0x14);
            g.set(c, side, "_ZN10CStreaming22ms_pStartRequestedListE",
                  info[side] + (kTotal - 2) * 0x14);
            g.set(c, side, "_ZN10CStreaming20ms_pEndRequestedListE",
                  info[side] + (kTotal - 1) * 0x14);
            g.setI32(c, side, "_ZN10CStreaming21ms_numModelsRequestedE",
                     0);
            g.setI32(c, side, "_ZN10CStreaming22ms_numPriorityRequestsE",
                     0);
            // ms_disableStreaming is a bool object global.
            u8 zero = 0;
            g.seedBytes(c, side,
                        "_ZN10CStreaming19ms_disableStreamingE", &zero, 1);
        }
        ok = g.ok;
        return ok;
    }
    void setStatus(int model, u8 status, u8 flags = 0) {
        for (int side = 0; side < 2; ++side) {
            put<u8>(info[side] + model * 0x14, 0x10, status);
            put<u8>(info[side] + model * 0x14, 0x06, flags);
        }
    }
    void expectSame(dt::Ctx& c, const char* what) {
        c.expectMem(info[0] + 24990 * 0x14, info[1] + 24990 * 0x14,
                    sizeof saved[0], what);
        c.expectMem(info[0] + (kTotal - 4) * 0x14,
                    info[1] + (kTotal - 4) * 0x14,
                    sizeof savedSent[0], what);
    }
    ~StreamingGuard() {
        for (int side = 0; side < 2; ++side) {
            if (!info[side]) continue;
            std::memcpy(info[side] + 24990 * 0x14, saved[side],
                        sizeof saved[side]);
            std::memcpy(info[side] + (kTotal - 4) * 0x14,
                        savedSent[side], sizeof savedSent[side]);
        }
    }
};

void seedRequiredScene() {
    // Slots with varied bb / interior / loaded / required; all in
    // the flat root list (depth 0), so ForAllMatching visits each
    // exactly once regardless of point.
    const Rect boxes[] = {
        {-100, 100, 100, -100},   // contains origin, shrunk too
        {50, 300, 400, 50},       // NE quadrant
        {-400, -50, -50, -400},   // SW, interior
        {-1000, 1000, 1000, -1000}, // huge, interior
        {200, 200, 210, 190},     // tiny: shrunk box empty
    };
    for (int side = 0; side < 2; ++side) {
        Side& s = g_side[side];
        s.reset();
        for (int i = 0; i < 5; ++i) {
            s.useDef(i + 1, makeDef(boxes[i], 100, 107, 0,
                                    u8(i % 2), 0, 0,
                                    u8(i == 2 || i == 3)));
            s.treeAdd(&s.defs[i + 1]);
        }
    }
}

} // namespace

DT_TEST(collision, colstore_required,
        "_ZN9CColStore20SetCollisionRequiredERK7CVectori",
        "_ZN9CColStore16RequestCollisionERK7CVectori",
        "_ZN9CColStore18HasCollisionLoadedERK7CVectori",
        "_ZN9CColStore18RemoveAllCollisionEv",
        "_ZN9CColStore24BoundingBoxesPostProcessEv") {
    using ReqFn = void (*)(const Vec*, i32);
    using HasFn = bool (*)(const Vec*, i32);
    using VoidFn = void (*)();
    ReqFn oSet, rSet, oReq, rReq; HasFn oHas, rHas;
    VoidFn oRmAll, rRmAll, oPost, rPost;
    PAIR("_ZN9CColStore20SetCollisionRequiredERK7CVectori", oSet, rSet);
    PAIR("_ZN9CColStore16RequestCollisionERK7CVectori", oReq, rReq);
    PAIR("_ZN9CColStore18HasCollisionLoadedERK7CVectori", oHas, rHas);
    PAIR("_ZN9CColStore18RemoveAllCollisionEv", oRmAll, rRmAll);
    PAIR("_ZN9CColStore24BoundingBoxesPostProcessEv", oPost, rPost);

    Guard g;
    StreamingGuard sg;
    if (!sg.install(c, g)) return;
    // currArea seeded both sides; area -1 (player ped) is NOT used
    // here -- it needs the no-player assumption, see .md.
    g.setI32(c, 0, "_ZN5CGame8currAreaE", 0);
    g.setI32(c, 1, "_ZN5CGame8currAreaE", 0);
    if (!g.ok) return;

    const Vec points[] = {{0, 0, 0}, {200, 200, 0}, {-200, -200, 0},
                          {205, 195, 0}, {10000, 10000, 0}};
    for (Vec p : points) {
        for (i32 area : {0, 1, 13}) {
            seedRequiredScene();
            if (!installStore(c, g)) return;
            oSet(&p, area); rSet(&p, area);
            expectDefs(c, "SetCollisionRequired");
        }
    }
    // RequestCollision: required + point in shrunk bb (110) ->
    // CStreaming::RequestModel(slot+25000, 0x18) on seeded lists.
    for (Vec p : points) {
        seedRequiredScene();
        if (!installStore(c, g)) return;
        if (!sg.install(c, g)) return;
        oReq(&p, 0); rReq(&p, 0);
        expectDefs(c, "RequestCollision defs");
        sg.expectSame(c, "RequestCollision streaming");
    }
    // HasCollisionLoaded: scan 1..253 only; first required+shrunk+
    // unloaded clears required for itself and all later slots.
    for (Vec p : points) {
        for (i32 area : {0, 1}) {
            seedRequiredScene();
            if (!installStore(c, g)) return;
            bool a = oHas(&p, area), b = rHas(&p, area);
            c.check(a == b, "HasCollisionLoaded return");
            expectDefs(c, "HasCollisionLoaded defs");
        }
    }
    // RemoveAllCollision: RemoveModel(slot+25000) unless the byte
    // 10 bytes before the info entry has bits 0x06. Seed statuses
    // REQUESTED (observable: counter--, unlink, status=0) and
    // NOT_LOADED (early return). LOADED would recurse into
    // RemoveCol: excluded here, see .md.
    {
        seedRequiredScene();
        if (!installStore(c, g)) return;
        if (!sg.install(c, g)) return;
        for (int slot = 1; slot <= 5; ++slot) {
            sg.setStatus(slot + 25000, slot % 2 ? 2 : 0);
            if (slot % 2) {
                // link requested entries into the requested list
                for (int side = 0; side < 2; ++side) {
                    u8* e = sg.info[side] + (slot + 25000) * 0x14;
                    put<i16>(e, 0x00, i16(StreamingGuard::kTotal - 1));
                    put<i16>(e, 0x02, i16(StreamingGuard::kTotal - 2));
                }
            }
        }
        // slot 3: set the -10 byte bits so it is skipped
        for (int side = 0; side < 2; ++side)
            sg.info[side][(3 + 25000) * 0x14 - 10] |= 0x02;
        oRmAll(); rRmAll();
        sg.expectSame(c, "RemoveAllCollision streaming");
        expectDefs(c, "RemoveAllCollision defs");
    }
    // BoundingBoxesPostProcess, both cache states. CColAccel
    // m_colBounds/cursor/state seeded per side; AddItem into the
    // flat root (ptr-node pool).
    for (i32 state : {0, 2}) { // NONE: expand+addColDef; LOADING: get
        seedRequiredScene();
        if (!installStore(c, g)) return;
        for (int side = 0; side < 2; ++side) {
            Side& s = g_side[side];
            // root list emptied: post-process adds the items itself
            put<void*>(s.quadRoot, 0x10, nullptr);
            std::memset(s.ptrFlags, 0x80, sizeof s.ptrFlags);
            s.ptrUsed = 0;
            for (int i = 0; i < 5; ++i) { // cached bounds for LOADING
                u8* item = s.colBounds + i * 0x18;
                std::memset(item, 0x5A, 0x18);
                put<Rect>(item, 0x00,
                          {-50.f - i, 50.f + i, 50.f + i, -50.f - i});
                put<i16>(item, 0x10, i16(100 + i));
                put<i16>(item, 0x12, i16(200 + i));
                put<u8>(item, 0x14, u8(i % 2));
                put<u8>(item, 0x15, u8(i % 3 == 0));
            }
            g.set(c, side, "_ZN9CColAccel11m_colBoundsE", s.colBounds);
            g.setI32(c, side, "_ZN9CColAccel15m_iNumColBoundsE", 0);
            g.setI32(c, side, "_ZN9CColAccel13m_iCacheStateE", state);
        }
        if (!g.ok) return;
        oPost(); rPost();
        expectDefs(c, "BoundingBoxesPostProcess defs");
        expectTree(c, "BoundingBoxesPostProcess tree");
        c.expectMem(g_side[0].colBounds, g_side[1].colBounds,
                    5 * 0x18, "BoundingBoxesPostProcess colBounds");
        for (int side = 0; side < 2; ++side)
            c.expectEq<i32>(
                *gslot<i32>(c, side, "_ZN9CColAccel15m_iNumColBoundsE"),
                5, "BoundingBoxesPostProcess cursor");
    }
}

namespace {

// Synthetic COL2 entry (see .md for the byte map). One sphere, one
// box, no lines, 3 compressed verts, 1 triangle, model id 100.
struct Col2Entry {
    alignas(16) u8 buf[0x20 + 0x4C + 0x14 + 0x1C + 18 + 8];
    size_t size;
    void build(const char* name, u16 id) {
        std::memset(buf, 0, sizeof buf);
        std::memcpy(buf, "COL2", 4);
        const u32 payload = 0x14 + 0x1C + 18 + 8;
        const u32 sizeField = 0x18 + 0x4C + payload;
        put<u32>(buf, 4, sizeField);
        std::memcpy(buf + 8, name, std::strlen(name));
        put<u16>(buf, 0x1E, id);
        u8* d = buf + 0x20; // LoadCollisionModelVer2 data
        // bounding box + sphere (0x28, copied onto the CColModel)
        put<Vec>(d, 0x00, {-2, -3, -4});
        put<Vec>(d, 0x0C, {2, 3, 4});
        put<Vec>(d, 0x18, {0, 0, 0});
        put<float>(d, 0x24, 5.f);
        put<i16>(d, 0x28, 1); // spheres
        put<i16>(d, 0x2A, 1); // boxes
        put<i16>(d, 0x2C, 1); // triangles
        put<i8>(d, 0x2E, 0);  // lines
        put<u8>(d, 0x30, 0);  // flags
        // offsets: payload byte k (from d+0x4C) is at 0x68+k
        put<u32>(d, 0x34, 0x68);                    // spheres
        put<u32>(d, 0x38, 0x68 + 0x14);             // boxes
        put<u32>(d, 0x3C, 0);                       // lines
        put<u32>(d, 0x40, 0x68 + 0x14 + 0x1C);      // verts
        put<u32>(d, 0x44, 0x68 + 0x14 + 0x1C + 18); // tris
        u8* p = d + 0x4C;
        put<Vec>(p, 0x00, {0.5f, 0.f, 0.f});        // sphere centre
        put<float>(p, 0x0C, 1.25f);                 // radius
        p[0x10] = 7; p[0x11] = 3; p[0x12] = 9;      // surface/piece/light
        p += 0x14;
        put<Vec>(p, 0x00, {-1, -1, -1});            // box min
        put<Vec>(p, 0x0C, {1, 1, 1});               // box max
        p[0x18] = 11; p[0x19] = 4; p[0x1A] = 6;
        p += 0x1C;
        const i16 verts[9] = {0, 0, 0, 128, 0, 0, 0, 256, 0};
        std::memcpy(p, verts, sizeof verts);        // *0.0078125f
        p += 18;
        put<u16>(p, 0, 0); put<u16>(p, 2, 1); put<u16>(p, 4, 2);
        p[6] = 42; p[7] = 200;                      // surface/lighting
        size = sizeField + 8;
    }
};

} // namespace

DT_TEST(collision, colstore_loadcol_buffer,
        "_ZN9CColStore7LoadColEiPhi") {
    using LoadFn = bool (*)(i32, u8*, i32);
    using HashFn = u32 (*)(const char*);
    LoadFn oLoad, rLoad;
    PAIR("_ZN9CColStore7LoadColEiPhi", oLoad, rLoad);
    HashFn hash = c.orig<HashFn>("_ZN7CKeyGen15GetUppercaseKeyEPKc");
    if (!hash) { c.check(false, "GetUppercaseKey"); return; }

    Guard g;
    // firstModel > lastModel -> FirstTime loader (+IncludeModelIndex
    // + addCacheCol, a no-op while cache state != SAVING);
    // otherwise the normal loader. Both always return true for a
    // well-formed/unknown buffer; loaded is set on success.
    for (int firstTime = 0; firstTime < 2; ++firstTime) {
        for (int side = 0; side < 2; ++side) {
            Side& s = g_side[side];
            s.reset();
            s.useDef(7, makeDef({-10, 10, 10, -10},
                                firstTime ? i16(32767) : i16(100),
                                firstTime ? i16(-32768) : i16(107),
                                0, 0, 0, 0, 0));
            initModelInfo(s, 0, 0x80, nullptr, 100.f,
                          hash("TESTCOL"));
        }
        if (!installStore(c, g)) return;
        if (!installModelInfos(c, g, 100, 1)) return;
        for (int side = 0; side < 2; ++side) {
            g.setI32(c, side, "_ZN9CColAccel13m_iCacheStateE", 0);
            g.set(c, side, "_ZN9CColAccel15mp_caccColItemsE",
                  g_side[side].colItems);
            g.setI32(c, side, "_ZN9CColAccel14m_iNumColItemsE", 0);
        }
        Col2Entry entry;
        entry.build("TESTCOL", 100);
        // The loader does not write the buffer: share it.
        bool a = oLoad(7, entry.buf, i32(entry.size));
        bool b = rLoad(7, entry.buf, i32(entry.size));
        c.check(a == b, "LoadCol(buffer) return");
        expectDefs(c, "LoadCol(buffer) defs");
        // Model info + created col model (pool slot offset compared)
        for (int side = 0; side < 2; ++side) {
            Side& s = g_side[side];
            u8* cm = get<u8*>(s.modelInfo[0], 0x30);
            c.check(cm != nullptr, "LoadCol col model created");
            if (cm) {
                c.expectEq<i32>(
                    i32((cm - s.colModels) / 0x38), 1,
                    "LoadCol col model pool slot");
                c.expectEq<i32>(get<u8>(cm, 0x28), 7, "LoadCol level");
            }
        }
        u8* cmA = get<u8*>(g_side[0].modelInfo[0], 0x30);
        u8* cmB = get<u8*>(g_side[1].modelInfo[0], 0x30);
        if (cmA && cmB) {
            alignas(16) u8 ha[0x38], hb[0x38];
            std::memcpy(ha, cmA, 0x38); std::memcpy(hb, cmB, 0x38);
            put<void*>(ha, 0x30, nullptr); put<void*>(hb, 0x30, nullptr);
            c.expectMem(ha, hb, 0x38, "LoadCol col model header");
            const u8* da = get<const u8*>(cmA, 0x30);
            const u8* db = get<const u8*>(cmB, 0x30);
            if (da && db) expectData(c, da, db, "LoadCol col data");
        }
        c.expectMem(g_side[0].colModelFlags, g_side[1].colModelFlags,
                    64, "LoadCol col model pool flags");
    }
    // Unknown magic / tiny buffer: loader breaks out, returns true,
    // loaded still set, no model touched. COLL with vertices is
    // excluded: the v1 loader heap-overflows there (TERAMATI).
    for (size_t sz : {size_t(0), size_t(8), size_t(64)}) {
        for (int side = 0; side < 2; ++side) {
            Side& s = g_side[side];
            s.reset();
            s.useDef(7, makeDef({-10, 10, 10, -10}, 100, 107, 0, 0,
                                0, 0, 0));
        }
        if (!installStore(c, g)) return;
        alignas(16) u8 buf[64];
        std::memset(buf, 0xA5, sizeof buf);
        bool a = oLoad(7, buf, i32(sz));
        bool b = rLoad(7, buf, i32(sz));
        c.check(a == b, "LoadCol(buffer) unknown return");
        expectDefs(c, "LoadCol(buffer) unknown defs");
    }
}

namespace {

bool installAccel(dt::Ctx& c, Guard& g, i32 state) {
    for (int side = 0; side < 2; ++side) {
        Side& s = g_side[side];
        g.set(c, side, "_ZN9CColAccel15mp_caccColItemsE", s.colItems);
        g.set(c, side, "_ZN9CColAccel15mp_caccIPLItemsE", s.iplItems);
        g.set(c, side, "_ZN9CColAccel14m_iSectionSizeE", s.sectionSize);
        g.set(c, side, "_ZN9CColAccel9m_iplDefsE", s.iplDefs);
        g.set(c, side, "_ZN9CColAccel11m_colBoundsE", s.colBounds);
        g.setI32(c, side, "_ZN9CColAccel13m_iCacheStateE", state);
        g.setI32(c, side, "_ZN9CColAccel14m_iNumColItemsE", 0);
        g.setI32(c, side, "_ZN9CColAccel14m_iNumIPLItemsE", 0);
        g.setI32(c, side, "_ZN9CColAccel14m_iNumSectionsE", 0);
        g.setI32(c, side, "_ZN9CColAccel15m_iNumColBoundsE", 0);
    }
    return g.ok;
}
i32 accelCounter(dt::Ctx& c, int side, const char* m) {
    i32* p = gslot<i32>(c, side, m);
    return p ? *p : -999;
}

} // namespace

DT_TEST(collision, colaccel_defs,
        "_ZN9CColAccel14isCacheLoadingEv",
        "_ZN9CColAccel11addCacheColEiRK9CColModel",
        "_ZN9CColAccel9addColDefE6ColDef",
        "_ZN9CColAccel9getColDefER6ColDef",
        "_ZN9CColAccel9setIplDefEi6IplDef",
        "_ZN9CColAccel9getIplDefEi") {
    using IsFn = bool (*)();
    using AddCacheFn = void (*)(i32, const void*);
    using AddDefFn = void (*)(ColDef);
    using GetDefFn = void (*)(ColDef*);
    using SetIplFn = void (*)(i32, IplDef);
    using GetIplFn = IplDef (*)(i32);
    IsFn oIs, rIs; AddCacheFn oAddC, rAddC;
    AddDefFn oAddD, rAddD; GetDefFn oGetD, rGetD;
    SetIplFn oSetI, rSetI; GetIplFn oGetI, rGetI;
    PAIR("_ZN9CColAccel14isCacheLoadingEv", oIs, rIs);
    PAIR("_ZN9CColAccel11addCacheColEiRK9CColModel", oAddC, rAddC);
    PAIR("_ZN9CColAccel9addColDefE6ColDef", oAddD, rAddD);
    PAIR("_ZN9CColAccel9getColDefER6ColDef", oGetD, rGetD);
    PAIR("_ZN9CColAccel9setIplDefEi6IplDef", oSetI, rSetI);
    PAIR("_ZN9CColAccel9getIplDefEi", oGetI, rGetI);

    Guard g;
    for (i32 state : {0, 1, 2, 3, -1}) {
        g_side[0].reset(); g_side[1].reset();
        if (!installAccel(c, g, state)) return;
        c.check(oIs() == rIs(), "isCacheLoading");
    }
    // addCacheCol: SAVING only, no capacity check (stay in bounds).
    for (i32 state : {0, 1, 2}) {
        g_side[0].reset(); g_side[1].reset();
        if (!installAccel(c, g, state)) return;
        for (int i = 0; i < 4; ++i) {
            alignas(16) u8 model[0x38];
            std::memset(model, 0xA5, sizeof model);
            put<Vec>(model, 0x00, rv(c, -10.f, 0.f));  // box min
            put<Vec>(model, 0x0C, rv(c, 0.f, 10.f));   // box max
            put<Vec>(model, 0x18, rv(c));              // sphere centre
            put<float>(model, 0x24, c.frand(0.f, 9.f));
            put<u8>(model, 0x28, u8(i + 3));           // m_level
            put<u8>(model, 0x29, u8(i % 2));           // hasVolumes bit
            oAddC(100 + i, model); rAddC(100 + i, model);
        }
        c.expectMem(g_side[0].colItems, g_side[1].colItems, 4 * 0x30,
                    "addCacheCol items");
        c.expectEq<i32>(accelCounter(c, 0, "_ZN9CColAccel14m_iNumColItemsE"),
                        accelCounter(c, 1, "_ZN9CColAccel14m_iNumColItemsE"),
                        "addCacheCol counter");
    }
    // addColDef/getColDef share one cursor; add copies bool bytes
    // raw, get masks &1 and touches only bb/first/last/bools.
    {
        g_side[0].reset(); g_side[1].reset();
        if (!installAccel(c, g, 1)) return;
        for (int i = 0; i < 4; ++i) {
            ColDef d = makeDef({-i - 1.f, i + 2.f, i + 3.f, -i - 4.f},
                               i16(100 + i), i16(200 + i), 9,
                               1, 1, u8(0x03), u8(0xFE));
            oAddD(d); rAddD(d);
        }
        c.expectMem(g_side[0].colBounds, g_side[1].colBounds, 4 * 0x18,
                    "addColDef items");
        for (int side = 0; side < 2; ++side)
            g.setI32(c, side, "_ZN9CColAccel15m_iNumColBoundsE", 0);
        for (int i = 0; i < 4; ++i) {
            ColDef a = filled<ColDef>(0xA5), b = filled<ColDef>(0xA5);
            oGetD(&a); rGetD(&b);
            c.expectMem(&a, &b, sizeof(ColDef), "getColDef");
        }
        c.expectEq<i32>(accelCounter(c, 0, "_ZN9CColAccel15m_iNumColBoundsE"),
                        accelCounter(c, 1, "_ZN9CColAccel15m_iNumColBoundsE"),
                        "getColDef cursor");
    }
    // setIplDef/getIplDef: whole-struct copy, no bounds check
    // (indices kept inside the 256 array).
    {
        g_side[0].reset(); g_side[1].reset();
        if (!installAccel(c, g, 0)) return;
        for (int idx : {0, 1, 127, 255}) {
            IplDef d = filled<IplDef>(0xA5);
            d.bb = {-idx - 1.f, idx + 2.f, idx + 3.f, -idx - 4.f};
            std::memset(d.name, 'A' + (idx % 26), sizeof d.name);
            d.firstBuilding = i16(idx);
            d.lastBuilding = i16(idx + 10);
            d.interior = u8(idx % 2);
            oSetI(idx, d); rSetI(idx, d);
            IplDef a = oGetI(idx), b = rGetI(idx);
            c.expectMem(&a, &b, sizeof(IplDef), "getIplDef");
            c.expectMem(&a, &d, sizeof(IplDef), "set/getIplDef roundtrip");
        }
        c.expectMem(g_side[0].iplDefs, g_side[1].iplDefs,
                    sizeof g_side[0].iplDefs, "setIplDef array");
    }
}

DT_TEST(collision, colaccel_ipl_cacheload,
        "_ZN9CColAccel12cacheLoadColEv",
        "_ZN9CColAccel15cacheIPLSectionEPP7CEntityi",
        "_ZN9CColAccel12addIPLEntityEPP7CEntityii") {
    using VoidFn = void (*)();
    using SectionFn = void (*)(void**, i32);
    using AddEntFn = void (*)(void**, i32, i32);
    VoidFn oLoad, rLoad; SectionFn oSec, rSec; AddEntFn oAdd, rAdd;
    PAIR("_ZN9CColAccel12cacheLoadColEv", oLoad, rLoad);
    PAIR("_ZN9CColAccel15cacheIPLSectionEPP7CEntityi", oSec, rSec);
    PAIR("_ZN9CColAccel12addIPLEntityEPP7CEntityii", oAdd, rAdd);

    Guard g;
    // cacheLoadCol: LOADING only. Each item -> new CColModel from
    // the col-model pool (bounds+level+hasVolumes), SetColModel
    // (owns=true: fake vtable GetTimeInfo=nullptr), IncludeModelIndex
    // into the fake col pool.
    for (i32 state : {0, 1, 2}) {
        for (int side = 0; side < 2; ++side) {
            Side& s = g_side[side];
            s.reset();
            s.useDef(7, makeDef({-10, 10, 10, -10}, 32767, -32768, 0,
                                0, 0, 0, 0));
            for (int i = 0; i < 3; ++i) {
                u8* item = s.colItems + i * 0x30;
                std::memset(item, 0xA5, 0x30);
                put<Vec>(item, 0x00, {-i - 1.f, -2, -3}); // box min
                put<Vec>(item, 0x0C, {i + 1.f, 2, 3});    // box max
                put<Vec>(item, 0x18, {0, 0, 0});          // centre
                put<float>(item, 0x24, 4.f + i);          // radius
                put<i32>(item, 0x28, 100 + i);            // model index
                put<u8>(item, 0x2C, 7);                   // level
                put<u8>(item, 0x2D, u8(i % 2));           // hasVolumes
                initModelInfo(s, i, 0x00, nullptr);
            }
        }
        if (!installStore(c, g)) return;
        if (!installModelInfos(c, g, 100, 3)) return;
        if (!installAccel(c, g, state)) return;
        for (int side = 0; side < 2; ++side)
            g.setI32(c, side, "_ZN9CColAccel14m_iNumColItemsE", 3);
        oLoad(); rLoad();
        expectDefs(c, "cacheLoadCol defs");
        c.expectMem(g_side[0].colModelFlags, g_side[1].colModelFlags,
                    64, "cacheLoadCol pool flags");
        for (int i = 0; i < 3; ++i) {
            u8* cmA = get<u8*>(g_side[0].modelInfo[i], 0x30);
            u8* cmB = get<u8*>(g_side[1].modelInfo[i], 0x30);
            c.check((cmA != nullptr) == (cmB != nullptr),
                    "cacheLoadCol model set");
            if (cmA && cmB) {
                alignas(16) u8 ha[0x38], hb[0x38];
                std::memcpy(ha, cmA, 0x38); std::memcpy(hb, cmB, 0x38);
                put<void*>(ha, 0x30, nullptr);
                put<void*>(hb, 0x30, nullptr);
                c.expectMem(ha, hb, 0x38, "cacheLoadCol model");
            }
        }
    }

    // cacheIPLSection: SAVING records section end; NONE no-op;
    // LOADING replays items [cursor, sectionSize[section]) with
    // actions 1 (entity flag bit 20), 8 (model flags |= 0x20),
    // 4 (lodDistance = 400), 2 (take LOD model's col model).
    for (i32 state : {0, 1, 2}) {
        for (int side = 0; side < 2; ++side) {
            Side& s = g_side[side];
            s.reset();
            for (int i = 0; i < 4; ++i) {
                initModelInfo(s, i, 0x80, s.colModels + i * 0x38,
                              50.f + i);
                std::memset(s.colModels + i * 0x38, 0xA5, 0x38);
                put<void*>(s.colModels + i * 0x38, 0x30, nullptr);
                s.colModelFlags[i] = 0x01;
            }
            // items: (index, lodIndex, model, lodModel, actions)
            const i32 items[3][5] = {{0, 1, 100, 101, 1 | 8},
                                     {1, 0, 101, 100, 4 | 2},
                                     {2, 3, 102, 103, 15}};
            for (int i = 0; i < 3; ++i)
                for (int k = 0; k < 5; ++k)
                    put<i32>(s.iplItems + i * 0x14, k * 4, items[i][k]);
            s.sectionSize[0] = 3;
        }
        if (!installStore(c, g)) return;
        if (!installModelInfos(c, g, 100, 4)) return;
        if (!installAccel(c, g, state)) return;
        void* entsA[4]; void* entsB[4];
        for (int i = 0; i < 4; ++i) {
            entsA[i] = g_side[0].entities[i];
            entsB[i] = g_side[1].entities[i];
        }
        oSec(entsA, 999); rSec(entsB, 999); // 2nd arg unused
        c.expectMem(g_side[0].entities, g_side[1].entities,
                    sizeof g_side[0].entities, "cacheIPLSection ents");
        c.expectMem(g_side[0].sectionSize, g_side[1].sectionSize,
                    sizeof g_side[0].sectionSize,
                    "cacheIPLSection sections");
        c.expectEq<i32>(accelCounter(c, 0, "_ZN9CColAccel14m_iNumIPLItemsE"),
                        accelCounter(c, 1, "_ZN9CColAccel14m_iNumIPLItemsE"),
                        "cacheIPLSection cursor");
        c.expectEq<i32>(accelCounter(c, 0, "_ZN9CColAccel14m_iNumSectionsE"),
                        accelCounter(c, 1, "_ZN9CColAccel14m_iNumSectionsE"),
                        "cacheIPLSection section count");
        for (int i = 0; i < 4; ++i) {
            alignas(16) u8 ma[0x48], mb[0x48];
            std::memcpy(ma, g_side[0].modelInfo[i], 0x48);
            std::memcpy(mb, g_side[1].modelInfo[i], 0x48);
            // col model pointer -> pool slot index
            for (int side = 0; side < 2; ++side) {
                u8* m = side ? mb : ma;
                u8* cm = get<u8*>(m, 0x30);
                i32 slot = cm ? i32((cm - g_side[side].colModels) / 0x38)
                              : -1;
                put<i32>(m, 0x30, slot);
                put<i32>(m, 0x34, 0);
            }
            c.expectMem(ma, mb, 0x48, "cacheIPLSection modelInfo");
        }
        c.expectMem(g_side[0].colModelFlags, g_side[1].colModelFlags,
                    64, "cacheIPLSection col pool flags");
    }

    // addIPLEntity: SAVING only. Entity +0x28 flags, +0x32 model,
    // +0x50 lod, +0x58 numLodChildren; TheCamera LODDistMultiplier
    // at +0xF4 seeded on both sides (object global). Null lod
    // crashes the original (deref before check): excluded.
    {
        for (int side = 0; side < 2; ++side) {
            Side& s = g_side[side];
            s.reset();
            for (int i = 0; i < 4; ++i)
                initModelInfo(s, i, i == 1 ? 0x20 : 0x00,
                              s.colModels + i * 0x38,
                              i == 2 ? 1000.f : 50.f);
            // entities: 0 -> lod 1 (1 child), 2 -> lod 3 (2 children,
            // far lod distance), 1/3 are the LODs themselves
            auto ent = [&](int i, i16 model, int lod, u8 children,
                           u64 flags) {
                u8* e = s.entities[i];
                put<u64>(e, 0x28, flags);
                put<i16>(e, 0x32, model);
                put<void*>(e, 0x50, lod >= 0 ? s.entities[lod]
                                             : nullptr);
                put<u8>(e, 0x58, children);
            };
            ent(0, 100, 1, 0, u64(1) << 20);
            ent(1, 101, 1, 1, 0);
            ent(2, 102, 3, 1, 0);
            ent(3, 103, 3, 2, 0);
            alignas(16) u8 cam[0xF8];
            std::memset(cam, 0, sizeof cam);
            put<float>(cam, 0xF4, 1.0f);
            g.seedBytes(c, side, "TheCamera", cam, sizeof cam);
        }
        if (!installStore(c, g)) return;
        if (!installModelInfos(c, g, 100, 4)) return;
        if (!installAccel(c, g, 1)) return;
        void* entsA[4]; void* entsB[4];
        for (int i = 0; i < 4; ++i) {
            entsA[i] = g_side[0].entities[i];
            entsB[i] = g_side[1].entities[i];
        }
        for (int idx : {0, 1, 2, 3}) {
            oAdd(entsA, 4, idx); rAdd(entsB, 4, idx);
        }
        c.expectMem(g_side[0].iplItems, g_side[1].iplItems, 4 * 0x14,
                    "addIPLEntity items");
        c.expectEq<i32>(accelCounter(c, 0, "_ZN9CColAccel14m_iNumIPLItemsE"),
                        accelCounter(c, 1, "_ZN9CColAccel14m_iNumIPLItemsE"),
                        "addIPLEntity cursor");
    }
}

} // namespace wave17_saveload09_colstore
#undef PAIR

// ==================================================================
// gameanim/07-bug-network-jni: bisa-A/B-langsung 47. Empat
// case parsial draft dibuang seluruhnya (network_d0,
// bugstar_recvdata, bugstarpc_readconfig, bugstarpc_d0);
// CBugstarInterface D0 tidak-bisa (brk #1) absen.
// ==================================================================
namespace wave17_gameanim07_bug_network {

namespace {

// ---------------------------------------------------------------- CBug
// Layout (Bug.h): {void* m_buff @0x0; unsigned m_buff_size @0x8}, 0x10.
struct BugObj {
    alignas(8) unsigned char b[0x10];
};
using BugVoidFn = void (*)(BugObj*);
using BugAppendFn = void (*)(BugObj*, void*, unsigned);
using BugSetFieldFn = void (*)(BugObj*, int, void*, unsigned);
using BugGetMsgFn = void* (*)(BugObj*);
using BugGetSizeFn = unsigned (*)(BugObj*);
using BugSetStrFn = void (*)(BugObj*, const char*);
using BugSetUIntFn = void (*)(BugObj*, unsigned);
using BugBeginFieldFn = void (*)(BugObj*, const char*, const char*);

struct BugSide {
    BugObj obj{};
    BugAppendFn appendData;
    BugSetFieldFn setField;
    BugVoidFn clear;
    BugGetMsgFn getMsg;
    BugGetSizeFn getSize;
    BugSetStrFn setOwner, setSeverity, setProduct;
    BugSetUIntFn setPlatform, setVersion, setComponent;
    BugBeginFieldFn beginField;
    BugVoidFn endField, beginCustom, endCustom;
    BugAppendFn addCustom; // (void*, unsigned), sama bentuk AppendData
    void reset() { std::memset(&obj, 0, sizeof(obj)); } // {nullptr, 0}
};

bool LoadBug(dt::Ctx& c, BugSide& o, BugSide& r) {
    return c.pair("_ZN4CBug10AppendDataEPvj", o.appendData, r.appendData) &&
           c.pair("_ZN4CBug8SetFieldEiPvj", o.setField, r.setField) &&
           c.pair("_ZN4CBug14ClearBugBufferEv", o.clear, r.clear) &&
           c.pair("_ZN4CBug10GetMessageEv", o.getMsg, r.getMsg) &&
           c.pair("_ZN4CBug14GetMessageSizeEv", o.getSize, r.getSize) &&
           c.pair("_ZN4CBug8SetOwnerEPKc", o.setOwner, r.setOwner) &&
           c.pair("_ZN4CBug11SetSeverityEPKc", o.setSeverity, r.setSeverity) &&
           c.pair("_ZN4CBug10SetProductEPKc", o.setProduct, r.setProduct) &&
           c.pair("_ZN4CBug11SetPlatformEj", o.setPlatform, r.setPlatform) &&
           c.pair("_ZN4CBug10SetVersionEj", o.setVersion, r.setVersion) &&
           c.pair("_ZN4CBug12SetComponentEj", o.setComponent, r.setComponent) &&
           c.pair("_ZN4CBug10BeginFieldEPKcS1_", o.beginField, r.beginField) &&
           c.pair("_ZN4CBug8EndFieldEv", o.endField, r.endField) &&
           c.pair("_ZN4CBug20BeginCustomFieldDataEv", o.beginCustom,
                  r.beginCustom) &&
           c.pair("_ZN4CBug18EndCustomFieldDataEv", o.endCustom,
                  r.endCustom) &&
           c.pair("_ZN4CBug18AddCustomFieldDataEPvj", o.addCustom,
                  r.addCustom);
}

// Bandingkan keadaan pesan dua sisi: ukuran sama, isi byte sama,
// null-ness pointer sama (alamat mentah tidak pernah dibandingkan —
// alokasi tiap sisi dari operator new[] sisinya sendiri, dan hanya
// dibebaskan oleh ClearBugBuffer sisi itu juga; jangan free silang).
void ExpectBugEq(dt::Ctx& c, BugSide& o, BugSide& r, const char* what) {
    unsigned os = o.getSize(&o.obj), rs = r.getSize(&r.obj);
    c.expectEq(os, rs, what);
    void* om = o.getMsg(&o.obj);
    void* rm = r.getMsg(&r.obj);
    c.check((om == nullptr) == (rm == nullptr), what);
    if (om && rm && os == rs && os > 0)
        c.expectMem(om, rm, os, what);
    // m_buff_size mentah di +0x8 juga harus sama dengan GetMessageSize.
    uint32_t rawO, rawR;
    std::memcpy(&rawO, o.obj.b + 8, 4);
    std::memcpy(&rawR, r.obj.b + 8, 4);
    c.expectEq(rawO, rawR, what);
}

// ------------------------------------------------- fake CBugstarNetwork
// Vtable address point: slot0 dtor D2, slot1 dtor D0, slot2 Connect
// (+0x10), slot3 Disconnect (+0x18), slot4 SendBytes (+0x20),
// slot5 RecvBytes (+0x28) — offset TERAMATI di BugstarInterface.cpp.
struct NetEvent {
    int kind; // 0=Connect 1=Disconnect 2=SendBytes 3=RecvBytes
    unsigned port;
    int sock;
    unsigned long size;
    char text[80];               // target_ip untuk Connect
    unsigned char bytes[1024];   // payload SendBytes (dipotong di cap)
    unsigned captured;
};
constexpr int kMaxEvents = 64;
NetEvent g_log[kMaxEvents];
int g_nlog = 0;
unsigned g_connectRet = 0;
// Antrean skrip RecvBytes: tiap panggilan menulis chunk berikutnya.
struct RecvChunk { unsigned char bytes[64]; unsigned len; };
RecvChunk g_recvQ[8];
int g_recvN = 0, g_recvIdx = 0;

void LogReset() { g_nlog = 0; g_recvIdx = 0; }
NetEvent& LogPush(int kind) {
    NetEvent& e = g_log[g_nlog < kMaxEvents ? g_nlog++ : kMaxEvents - 1];
    std::memset(&e, 0, sizeof(e));
    e.kind = kind;
    return e;
}
unsigned FakeConnect(void*, unsigned port, char* ip) {
    NetEvent& e = LogPush(0);
    e.port = port;
    if (ip) std::snprintf(e.text, sizeof(e.text), "%s", ip);
    return g_connectRet;
}
unsigned FakeDisconnect(void*, int sock) {
    NetEvent& e = LogPush(1);
    e.sock = sock;
    return 1;
}
int FakeSendBytes(void*, int sock, void* data, unsigned long size) {
    NetEvent& e = LogPush(2);
    e.sock = sock;
    e.size = size;
    e.captured = size < sizeof(e.bytes) ? (unsigned)size
                                        : (unsigned)sizeof(e.bytes);
    if (data && e.captured) std::memcpy(e.bytes, data, e.captured);
    return (int)size; // hasil diabaikan pemanggil (quirk TERAMATI)
}
int FakeRecvBytes(void*, int sock, void* data, unsigned long size) {
    NetEvent& e = LogPush(3);
    e.sock = sock;
    e.size = size;
    if (g_recvIdx < g_recvN) {
        const RecvChunk& ch = g_recvQ[g_recvIdx++];
        if (data && ch.len) std::memcpy(data, ch.bytes, ch.len);
        return (int)ch.len;
    }
    return 0;
}
void FakeNetDtor(void*) {}
void* g_fakeNetVtbl[6] = {(void*)&FakeNetDtor, (void*)&FakeNetDtor,
                          (void*)&FakeConnect, (void*)&FakeDisconnect,
                          (void*)&FakeSendBytes, (void*)&FakeRecvBytes};
struct FakeNet { void** vptr; };
FakeNet g_fakeNet{g_fakeNetVtbl};

// Salin log, reset, jalankan sisi lain, bandingkan log bitwise
// (bytes payload + urutan + argumen skalar).
struct LogSnap { NetEvent ev[kMaxEvents]; int n; };
LogSnap SnapLog() {
    LogSnap s;
    s.n = g_nlog;
    std::memcpy(s.ev, g_log, sizeof(NetEvent) * (size_t)g_nlog);
    return s;
}
void ExpectLogEq(dt::Ctx& c, const LogSnap& a, const char* what) {
    c.expectEq(a.n, g_nlog, what);
    int n = a.n < g_nlog ? a.n : g_nlog;
    for (int i = 0; i < n; ++i) {
        const NetEvent& x = a.ev[i];
        const NetEvent& y = g_log[i];
        c.check(x.kind == y.kind && x.port == y.port && x.sock == y.sock &&
                    x.size == y.size && x.captured == y.captured &&
                    std::strcmp(x.text, y.text) == 0 &&
                    std::memcmp(x.bytes, y.bytes, x.captured) == 0,
                what);
    }
}

// Objek CBugstarInterface/CBugstarPC 0xE8: vptr@0, m_network@8,
// m_port@0x10, m_socket@0x14, m_method[10]@0x18, m_user_name[64]@0x22,
// m_target_name[64]@0x62, m_target_ip[64]@0xA2 (BugstarInterface.h).
struct IfaceObj {
    alignas(8) unsigned char b[0xE8];
};
void Prefill(IfaceObj& o, unsigned seed = 1) {
    for (size_t i = 0; i < sizeof(o.b); ++i)
        o.b[i] = (unsigned char)(seed + i * 7);
}
template <typename T> T& At(IfaceObj& o, size_t off) {
    return *reinterpret_cast<T*>(o.b + off);
}
// Bandingkan objek penuh kecuali vptr (alamat vtable beda per sisi).
void ExpectIfaceEq(dt::Ctx& c, IfaceObj& a, IfaceObj& b, const char* what) {
    c.expectMem(a.b + 8, b.b + 8, sizeof(a.b) - 8, what);
}

} // namespace

// ============================================================ CBug (17)
// Buffer pesan murni, tanpa global game (Bug.cpp: hanya operator
// new[]/delete[], memset/memcpy/strlen/sprintf/vsprintf). Urutan
// operasi yang sama dijalankan ke dua sisi dan keadaan dibandingkan
// sesudah tiap langkah, jadi tiap fungsi teruji di keadaan segar
// maupun sesudah append sebelumnya.
// Hindari: string nullptr (strlen crash dua sisi), SetSummary hasil
// >=2048 char (vsprintf ke char[2048] tanpa batas), ukuran raksasa
// (alokasi gagal = throw/abort, bukan perilaku yang diuji).
DT_TEST(gameanim, bug_fields,
        "_ZN4CBug10AppendDataEPvj",
        "_ZN4CBug8SetFieldEiPvj",
        "_ZN4CBug14ClearBugBufferEv",
        "_ZN4CBug10GetMessageEv",
        "_ZN4CBug14GetMessageSizeEv",
        "_ZN4CBug8SetOwnerEPKc",
        "_ZN4CBug11SetSeverityEPKc",
        "_ZN4CBug10SetProductEPKc",
        "_ZN4CBug11SetPlatformEj",
        "_ZN4CBug10SetVersionEj",
        "_ZN4CBug12SetComponentEj",
        "_ZN4CBug10BeginFieldEPKcS1_",
        "_ZN4CBug8EndFieldEv",
        "_ZN4CBug20BeginCustomFieldDataEv",
        "_ZN4CBug18EndCustomFieldDataEv",
        "_ZN4CBug18AddCustomFieldDataEPvj") {
    BugSide o{}, r{};
    if (!LoadBug(c, o, r)) return;
    o.reset(); r.reset();
    ExpectBugEq(c, o, r, "bug fresh"); // nullptr + 0

    unsigned char bin[] = {0, 1, 0, 0xFF, 'A', 0, 0x7F};
    char big[4096];
    for (size_t i = 0; i < sizeof(big); ++i) big[i] = (char)('a' + i % 26);
    big[sizeof(big) - 1] = '\0';

    // Tiap langkah: terapkan ke dua sisi, lalu bandingkan pesan penuh.
    auto step = [&](const char* what, auto&& fn) {
        fn(o); fn(r);
        ExpectBugEq(c, o, r, what);
    };
    step("AppendData bin", [&](BugSide& s) {
        (s.appendData)(&s.obj, bin, sizeof(bin));
    });
    step("AppendData size0", [&](BugSide& s) {
        (s.appendData)(&s.obj, bin, 0);
    });
    step("SetField id17 bin", [&](BugSide& s) {
        (s.setField)(&s.obj, 17, bin, sizeof(bin));
    });
    step("SetField id-1 size0", [&](BugSide& s) {
        (s.setField)(&s.obj, -1, bin, 0);
    });
    step("SetField INT_MIN", [&](BugSide& s) {
        (s.setField)(&s.obj, INT_MIN, (void*)"xy", 2);
    });
    step("SetOwner", [&](BugSide& s) { (s.setOwner)(&s.obj, "farhan"); });
    step("SetOwner empty", [&](BugSide& s) { (s.setOwner)(&s.obj, ""); });
    step("SetSeverity", [&](BugSide& s) {
        (s.setSeverity)(&s.obj, "critical");
    });
    step("SetProduct SA", [&](BugSide& s) { (s.setProduct)(&s.obj, "SA"); });
    step("SetProduct long", [&](BugSide& s) {
        (s.setProduct)(&s.obj, big);
    });
    // "%d" atas unsigned: >INT_MAX tercetak negatif (quirk TERAMATI).
    for (unsigned v : {0u, 1u, 3490u, 2147483647u, 2147483648u, 4294967295u}) {
        step("SetPlatform", [&](BugSide& s) { (s.setPlatform)(&s.obj, v); });
        step("SetVersion", [&](BugSide& s) { (s.setVersion)(&s.obj, v); });
        step("SetComponent", [&](BugSide& s) {
            (s.setComponent)(&s.obj, v);
        });
    }
    step("BeginField", [&](BugSide& s) {
        (s.beginField)(&s.obj, "XCoord", "text");
    });
    step("BeginField empty", [&](BugSide& s) {
        (s.beginField)(&s.obj, "", "");
    });
    step("EndField noop", [&](BugSide& s) { (s.endField)(&s.obj); });
    step("BeginCustom noop", [&](BugSide& s) { (s.beginCustom)(&s.obj); });
    step("AddCustom bin", [&](BugSide& s) {
        (s.addCustom)(&s.obj, bin, sizeof(bin));
    });
    step("AddCustom size0", [&](BugSide& s) {
        (s.addCustom)(&s.obj, bin, 0);
    });
    step("EndCustom terminator", [&](BugSide& s) {
        (s.endCustom)(&s.obj);
    });
    step("AppendData 64KiB", [&](BugSide& s) {
        static unsigned char chunk[65536];
        for (size_t i = 0; i < sizeof(chunk); ++i)
            chunk[i] = (unsigned char)(i * 31);
        (s.appendData)(&s.obj, chunk, sizeof(chunk));
    });

    // Clear: sesudah isi -> nullptr/0; clear kedua no-op.
    o.clear(&o.obj); r.clear(&r.obj);
    ExpectBugEq(c, o, r, "bug cleared");
    o.clear(&o.obj); r.clear(&r.obj);
    ExpectBugEq(c, o, r, "bug double clear");

    // Quirk ClearBugBuffer: m_buff nullptr -> m_buff_size TIDAK
    // direset. Keadaan buatan {nullptr, 123} aman (tak ada deref).
    for (BugSide* s : {&o, &r}) {
        s->reset();
        uint32_t v123 = 123;
        std::memcpy(s->obj.b + 8, &v123, 4);
        s->clear(&s->obj);
    }
    ExpectBugEq(c, o, r, "bug clear quirk size kept");

    // GetMessage mengembalikan m_buff apa adanya (sentinel, tak di-deref).
    static int sentinel;
    for (BugSide* s : {&o, &r}) {
        s->reset();
        void* p = &sentinel;
        std::memcpy(s->obj.b, &p, 8);
        uint32_t v7 = 7;
        std::memcpy(s->obj.b + 8, &v7, 4);
        c.check(s->getMsg(&s->obj) == &sentinel, "GetMessage sentinel");
        c.expectEq(s->getSize(&s->obj), 7u, "GetMessageSize crafted");
        s->reset(); // jangan Clear: sentinel bukan hasil new[]
    }
}

// SetSummary variadic dipisah agar crash format tak menenggelamkan
// kasus di atas. Hasil format dijaga jauh di bawah 2048 char.
DT_TEST(gameanim, bug_summary,
        "_ZN4CBug10SetSummaryEPKcz") {
    using SummaryFn = void (*)(BugObj*, const char*, ...);
    SummaryFn oS, rS;
    BugSide o{}, r{};
    if (!LoadBug(c, o, r)) return;
    if (!c.pair("_ZN4CBug10SetSummaryEPKcz", oS, rS)) return;
    auto run = [&](const char* what, auto&& call) {
        o.reset(); r.reset();
        call(oS, &o.obj); call(rS, &r.obj);
        ExpectBugEq(c, o, r, what);
        o.clear(&o.obj); r.clear(&r.obj);
    };
    run("summary plain", [](SummaryFn f, BugObj* b) { f(b, "plain text"); });
    run("summary mixed", [](SummaryFn f, BugObj* b) {
        f(b, "%s %d %.2f %x %% %c", "pos", -42, 3.14159, 0xDEAD, 'Z');
    });
    run("summary long", [](SummaryFn f, BugObj* b) {
        f(b, "%01000d", 7); // hasil 1000 char < 2048
    });
    run("summary empty", [](SummaryFn f, BugObj* b) { f(b, ""); });
}

// ====================================================== CNetworkPC (14)
// Stub murni (NetworkPC.cpp): semua operasi return konstanta tanpa
// menyentuh argumen; satu-satunya state static bool sm_network_up
// (simbol data _ZN10CNetworkPC13sm_network_upE, per-side: rev_ di
// libdtrev, asli di libGTASA). C1/C2 satu alamat yang sama.
DT_TEST(gameanim, network_stub,
        "_ZN10CNetworkPCC1Ev",
        "_ZN10CNetworkPCC2Ev",
        "_ZN10CNetworkPCD1Ev",
        "_ZN10CNetworkPCD2Ev",
        "_ZN10CNetworkPC12SetNetworkUpEb",
        "_ZN10CNetworkPC11IsNetworkUpEv",
        "_ZN10CNetworkPC11InitNetworkEv",
        "_ZN10CNetworkPC11_CheckErrorEv",
        "_ZN10CNetworkPC15ShutdownNetworkEv",
        "_ZN10CNetworkPC7ConnectEjPc",
        "_ZN10CNetworkPC10DisconnectEi",
        "_ZN10CNetworkPC9SendBytesEiPvm",
        "_ZN10CNetworkPC9RecvBytesEiPvm") {
    using ThisFn = void (*)(void*);
    using BoolFn = int (*)(); // baca mentah: bool di w0
    using SetUpFn = void (*)(int);
    using ConnectFn = unsigned (*)(void*, unsigned, char*);
    using DisconnectFn = unsigned (*)(void*, int);
    using BytesFn = int (*)(void*, int, void*, unsigned long);
    ThisFn oC1, rC1, oC2, rC2, oD1, rD1, oD2, rD2;
    SetUpFn oSet, rSet;
    BoolFn oIs, rIs, oInit, rInit, oShut, rShut;
    int (*oErr)(void*), (*rErr)(void*);
    ConnectFn oConn, rConn;
    DisconnectFn oDisc, rDisc;
    BytesFn oSend, rSend, oRecv, rRecv;
    unsigned char *oUp, *rUp;
    if (!c.pair("_ZN10CNetworkPCC1Ev", oC1, rC1) ||
        !c.pair("_ZN10CNetworkPCC2Ev", oC2, rC2) ||
        !c.pair("_ZN10CNetworkPCD1Ev", oD1, rD1) ||
        !c.pair("_ZN10CNetworkPCD2Ev", oD2, rD2) ||
        !c.pair("_ZN10CNetworkPC12SetNetworkUpEb", oSet, rSet) ||
        !c.pair("_ZN10CNetworkPC11IsNetworkUpEv", oIs, rIs) ||
        !c.pair("_ZN10CNetworkPC11InitNetworkEv", oInit, rInit) ||
        !c.pair("_ZN10CNetworkPC15ShutdownNetworkEv", oShut, rShut) ||
        !c.pair("_ZN10CNetworkPC11_CheckErrorEv", oErr, rErr) ||
        !c.pair("_ZN10CNetworkPC7ConnectEjPc", oConn, rConn) ||
        !c.pair("_ZN10CNetworkPC10DisconnectEi", oDisc, rDisc) ||
        !c.pair("_ZN10CNetworkPC9SendBytesEiPvm", oSend, rSend) ||
        !c.pair("_ZN10CNetworkPC9RecvBytesEiPvm", oRecv, rRecv) ||
        !c.pair("_ZN10CNetworkPC13sm_network_upE", oUp, rUp))
        return;

    // Ctor: hanya qword vptr ditulis (non-null, berubah dari pola),
    // byte sesudahnya utuh. Alamat vtable tidak dibandingkan.
    for (int which = 0; which < 2; ++which) {
        unsigned char a[16], b[16];
        std::memset(a, 0xA5, sizeof(a));
        std::memset(b, 0xA5, sizeof(b));
        (which ? oC2 : oC1)(a);
        (which ? rC2 : rC1)(b);
        void *va, *vb;
        std::memcpy(&va, a, 8);
        std::memcpy(&vb, b, 8);
        c.check(va != nullptr && vb != nullptr, "NetworkPC ctor vptr");
        c.expectMem(a + 8, b + 8, 8, "NetworkPC ctor tail untouched");
    }
    // D1/D2 bare ret: buffer utuh.
    {
        unsigned char a[16], b[16], keep[16];
        for (int i = 0; i < 16; ++i) keep[i] = (unsigned char)(i * 13 + 1);
        std::memcpy(a, keep, 16); std::memcpy(b, keep, 16);
        oD1(a); rD1(b);
        c.expectMem(a, keep, 16, "NetworkPC D1 noop");
        c.expectMem(b, keep, 16, "NetworkPC D1 noop rev");
        oD2(a); rD2(b);
        c.expectMem(a, keep, 16, "NetworkPC D2 noop");
        c.expectMem(b, keep, 16, "NetworkPC D2 noop rev");
    }

    // sm_network_up: seed langsung byte per-side, lalu jalur fungsi.
    // Poke 0x02/0xFF membedakan "return byte mentah" vs normalisasi
    // bool — bandingkan return mentah dua sisi apa adanya.
    for (unsigned char v : {(unsigned char)0, (unsigned char)1,
                            (unsigned char)2, (unsigned char)0xFF}) {
        *oUp = v; *rUp = v;
        c.expectEq(oIs(), rIs(), "IsNetworkUp raw byte");
    }
    for (int v : {0, 1}) {
        oSet(v); rSet(v);
        c.expectEq((int)*oUp, (int)*rUp, "SetNetworkUp byte");
        c.expectEq(oIs(), rIs(), "IsNetworkUp after set");
    }
    // Quirk: Init/Shutdown return true tapi tidak menyentuh flag.
    for (unsigned char v : {(unsigned char)0, (unsigned char)1}) {
        *oUp = v; *rUp = v;
        c.expectEq(oInit(), rInit(), "InitNetwork ret");
        c.check(*oUp == v && *rUp == v, "InitNetwork flag untouched");
        c.expectEq(oShut(), rShut(), "ShutdownNetwork ret");
        c.check(*oUp == v && *rUp == v, "ShutdownNetwork flag untouched");
    }
    *oUp = 0; *rUp = 0; // pulihkan state global dua sisi

    alignas(8) unsigned char obj[8] = {};
    c.expectEq(oErr(obj), rErr(obj), "_CheckError");
    char ip[] = "10.0.0.9";
    c.expectEq(oConn(obj, 3490, ip), rConn(obj, 3490, ip), "Connect");
    c.expectEq(oConn(obj, 0, nullptr), rConn(obj, 0, nullptr),
               "Connect null ip");
    c.expectEq(oConn(obj, 4294967295u, ip), rConn(obj, 4294967295u, ip),
               "Connect port max");
    for (int s : {-1, 0, 7})
        c.expectEq(oDisc(obj, s), rDisc(obj, s), "Disconnect");
    // Send/Recv: return 0, buffer utuh, ukuran ekstrem pun diabaikan.
    unsigned char buf[32], keep[32];
    for (int i = 0; i < 32; ++i) keep[i] = (unsigned char)(255 - i);
    for (unsigned long n : {0ul, 32ul, ~0ul}) {
        std::memcpy(buf, keep, 32);
        c.expectEq(oSend(obj, 7, buf, n), rSend(obj, 7, buf, n),
                   "SendBytes ret");
        c.expectMem(buf, keep, 32, "SendBytes buf untouched");
        c.expectEq(oRecv(obj, 7, buf, n), rRecv(obj, 7, buf, n),
                   "RecvBytes ret");
        c.expectMem(buf, keep, 32, "RecvBytes buf untouched");
    }
}



// ================================================= CBugstarInterface (11)
// Abstrak: D0 asli bare `brk #1` (trap, tak pernah terjangkau) dan
// D0 reversed hasil compiler hampir pasti operator delete — JANGAN
// panggil D0 dua sisi; fungsi itu tidak-bisa-A/B (struktural saja).
// Sembilan fungsi lain langsung dengan fake CBugstarNetwork di atas.
DT_TEST(gameanim, bugstar_interface,
        "_ZN17CBugstarInterfaceC2EP15CBugstarNetwork",
        "_ZN17CBugstarInterfaceD1Ev",
        "_ZN17CBugstarInterfaceD2Ev",
        "_ZN17CBugstarInterface4InitEv",
        "_ZN17CBugstarInterface4TermEv",
        "_ZN17CBugstarInterface18ParseParameterLineEPc",
        "_ZN17CBugstarInterface8SendDataEPvj",
        "_ZN17CBugstarInterface7SendMsgEjPvj",
        "_ZN17CBugstarInterface9CreateBugEfffPcS0_Pvj") {
    using CtorFn = void (*)(IfaceObj*, void*);
    using ThisFn = void (*)(IfaceObj*);
    using ParseFn = void (*)(IfaceObj*, char*);
    using SendDataFn = void (*)(IfaceObj*, void*, unsigned);
    using SendMsgFn = int (*)(IfaceObj*, unsigned, void*, unsigned);
    using CreateBugFn = void (*)(IfaceObj*, float, float, float, char*,
                                 char*, void*, unsigned);
    CtorFn oCtor, rCtor;
    ThisFn oD1, rD1, oD2, rD2, oInit, rInit, oTerm, rTerm;
    ParseFn oParse, rParse;
    SendDataFn oSendData, rSendData;
    SendMsgFn oSendMsg, rSendMsg;
    CreateBugFn oCreate, rCreate;
    if (!c.pair("_ZN17CBugstarInterfaceC2EP15CBugstarNetwork", oCtor, rCtor) ||
        !c.pair("_ZN17CBugstarInterfaceD1Ev", oD1, rD1) ||
        !c.pair("_ZN17CBugstarInterfaceD2Ev", oD2, rD2) ||
        !c.pair("_ZN17CBugstarInterface4InitEv", oInit, rInit) ||
        !c.pair("_ZN17CBugstarInterface4TermEv", oTerm, rTerm) ||
        !c.pair("_ZN17CBugstarInterface18ParseParameterLineEPc", oParse,
                rParse) ||
        !c.pair("_ZN17CBugstarInterface8SendDataEPvj", oSendData, rSendData) ||
        !c.pair("_ZN17CBugstarInterface7SendMsgEjPvj", oSendMsg, rSendMsg) ||
        !c.pair("_ZN17CBugstarInterface9CreateBugEfffPcS0_Pvj", oCreate,
                rCreate))
        return;

    IfaceObj a, b;
    // Ctor: hanya vptr + m_network ditulis; sisanya pola prefill utuh
    // (m_port/m_socket/array memang tak diinisialisasi — quirk).
    Prefill(a); Prefill(b);
    oCtor(&a, &g_fakeNet); rCtor(&b, &g_fakeNet);
    c.check(At<void*>(a, 0) != nullptr && At<void*>(b, 0) != nullptr,
            "Interface ctor vptr");
    c.check(At<void*>(a, 8) == &g_fakeNet && At<void*>(b, 8) == &g_fakeNet,
            "Interface ctor m_network");
    ExpectIfaceEq(c, a, b, "Interface ctor rest untouched");
    // Ctor network nullptr juga sah (hanya disimpan).
    Prefill(a); Prefill(b);
    oCtor(&a, nullptr); rCtor(&b, nullptr);
    ExpectIfaceEq(c, a, b, "Interface ctor null network");

    // D1/D2/Init/Term kosong: objek utuh bitwise.
    for (int i = 0; i < 4; ++i) {
        Prefill(a, 3); Prefill(b, 3);
        ThisFn fo = i == 0 ? oD1 : i == 1 ? oD2 : i == 2 ? oInit : oTerm;
        ThisFn fr = i == 0 ? rD1 : i == 1 ? rD2 : i == 2 ? rInit : rTerm;
        fo(&a); fr(&b);
        c.expectMem(&a, &b, sizeof(a), "Interface empty fn noop");
    }

    // ParseParameterLine: param wajib "key: value\n" + NUL sesudah \n
    // (puts membaca sampai NUL; hanya '\n' mengakhiri value).
    // Hindari: tanpa ':'/'\n' (scan tanpa batas), key >=100 char
    // (buff[100] stack), value method >=~200 char (lewat objek).
    // Value method 15 char sengaja diuji: meluber dari m_method[10]
    // ke m_user_name secara deterministik di dalam objek.
    const char* lines[] = {
        "target_ip: 10.0.0.9\n",   "target_name: pc-rumah\n",
        "user_name:   farhan\n",   "method: http\n",
        "method:\n",               "method: 123456789012345\n",
        "unknown_key: apapun\n",   "user_name: a b:c d\n",
        "target_ip:192.168.1.1\n", "method: \t tab-tidak-dilewati\n",
    };
    for (const char* line : lines) {
        Prefill(a, 5); Prefill(b, 5);
        At<void*>(a, 8) = &g_fakeNet;
        At<void*>(b, 8) = &g_fakeNet;
        char buf[128];
        std::snprintf(buf, sizeof(buf), "%s", line);
        oParse(&a, buf); // puts() ke stdout: efek samping diabaikan
        rParse(&b, buf);
        ExpectIfaceEq(c, a, b, "ParseParameterLine");
    }

    // Seed bersama untuk SendData/SendMsg/CreateBug.
    auto seed = [](IfaceObj& o) {
        Prefill(o, 9);
        At<void*>(o, 8) = &g_fakeNet;
        At<unsigned>(o, 0x10) = 3490;      // m_port
        At<unsigned>(o, 0x14) = 7;         // m_socket
        std::memcpy(o.b + 0xA2, "10.0.0.9", 9); // m_target_ip
    };
    unsigned char payload[64];
    for (int i = 0; i < 64; ++i) payload[i] = (unsigned char)(i * 3 + 1);

    // SendData: 3x SendBytes (size-word, payload, zero-word).
    for (unsigned n : {0u, 13u, 64u}) {
        seed(a); seed(b);
        LogReset(); oSendData(&a, payload, n);
        LogSnap snap = SnapLog();
        LogReset(); rSendData(&b, payload, n);
        ExpectLogEq(c, snap, "SendData log");
        ExpectIfaceEq(c, a, b, "SendData obj untouched");
    }

    // SendMsg: Connect gagal (0) -> tak ada kirim/disconnect, return 0,
    // m_socket=0. Connect sukses (7) -> SendData(msg_id)+SendData(data)
    // + Disconnect(7), m_socket direset 0, return tetap 0 (quirk).
    for (unsigned conn : {0u, 7u}) {
        for (unsigned msg : {0u, 1000u}) {
            seed(a); seed(b);
            g_connectRet = conn;
            LogReset();
            int ra = oSendMsg(&a, msg, payload, 20);
            LogSnap snap = SnapLog();
            LogReset();
            int rb = rSendMsg(&b, msg, payload, 20);
            c.expectEq(ra, rb, "SendMsg ret");
            ExpectLogEq(c, snap, "SendMsg log");
            ExpectIfaceEq(c, a, b, "SendMsg obj");
        }
    }

    // CreateBug end-to-end: pesan CBug yang dibangun di dalam fungsi
    // tertangkap utuh lewat log SendBytes fake. %f memakai libc yang
    // sama dua sisi, jadi byte harus identik. grid/owner wajib string
    // valid; screen boleh size 0 dengan pointer valid.
    {
        char grid[] = "GTA1";
        char owner[] = "farhan";
        struct Case { float x, y, z; unsigned screenSize; unsigned conn; };
        for (Case cs : {Case{1.5f, -2.25f, 0.f, 32, 7},
                        Case{0.f, 0.f, 0.f, 0, 7},
                        Case{-1234.5f, 98765.25f, 3.4028235e38f, 64, 7},
                        Case{1.f, 2.f, 3.f, 16, 0}}) {
            seed(a); seed(b);
            g_connectRet = cs.conn;
            LogReset();
            oCreate(&a, cs.x, cs.y, cs.z, grid, owner, payload,
                    cs.screenSize);
            LogSnap snap = SnapLog();
            LogReset();
            rCreate(&b, cs.x, cs.y, cs.z, grid, owner, payload,
                    cs.screenSize);
            ExpectLogEq(c, snap, "CreateBug wire bytes");
            ExpectIfaceEq(c, a, b, "CreateBug obj");
        }
    }
    g_connectRet = 0;
}



// ======================================================== CBugstarPC (3)
// Init: m_port=3490 lalu tail-call virtual ReadConfigData (slot 4,
// +0x20). ReadConfigData: fopen("bugstar.cnf","r") relatif cwd, baca
// tepat 4 baris, tiap baris ParseParameterLine virtual (slot 5,
// +0x28). Fake vtable adapter mengisolasi keduanya; varian integrasi
// (slot 5 = ParseParameterLine sisi masing-masing) dicatat di .md.
namespace {
int g_readCfgCalls = 0;
void* g_readCfgThis = nullptr;
void FakeReadConfig(void* self) {
    ++g_readCfgCalls;
    g_readCfgThis = self;
}
char g_parseLines[8][128];
int g_parseCalls = 0;
void FakeParse(void*, char* line) {
    if (g_parseCalls < 8)
        std::snprintf(g_parseLines[g_parseCalls], 128, "%s", line);
    ++g_parseCalls;
}
void* g_fakePcVtbl[6] = {(void*)&FakeNetDtor, (void*)&FakeNetDtor,
                         (void*)&FakeNetDtor, (void*)&FakeNetDtor,
                         (void*)&FakeReadConfig, (void*)&FakeParse};
} // namespace

DT_TEST(gameanim, bugstarpc_init,
        "_ZN10CBugstarPC4InitEv") {
    using ThisFn = void (*)(IfaceObj*);
    ThisFn oInit, rInit;
    if (!c.pair("_ZN10CBugstarPC4InitEv", oInit, rInit)) return;
    IfaceObj a, b;
    Prefill(a, 13); Prefill(b, 13);
    At<void*>(a, 0) = g_fakePcVtbl;
    At<void*>(b, 0) = g_fakePcVtbl;
    At<unsigned>(a, 0x10) = 0;
    At<unsigned>(b, 0x10) = 0;
    g_readCfgCalls = 0; g_readCfgThis = nullptr;
    oInit(&a);
    c.expectEq(g_readCfgCalls, 1, "BugstarPC Init calls ReadConfigData");
    c.check(g_readCfgThis == &a, "BugstarPC Init this");
    g_readCfgCalls = 0; g_readCfgThis = nullptr;
    rInit(&b);
    c.expectEq(g_readCfgCalls, 1, "BugstarPC Init calls ReadConfigData rev");
    c.check(g_readCfgThis == &b, "BugstarPC Init this rev");
    c.expectEq(At<unsigned>(a, 0x10), 3490u, "BugstarPC Init m_port");
    ExpectIfaceEq(c, a, b, "BugstarPC Init obj");
}





// =========================================================== _JNIEnv (7)
// Tanpa JVM: tabel JNINativeInterface_ palsu (0x3A0 byte, nol) dengan
// stub pencatat di offset TERAMATI JniEnvFree.h — NewObjectV 0xE8,
// CallObjectMethodV 0x118, CallBooleanMethodV 0x130,
// CallIntMethodV 0x190, CallFloatMethodV 0x1C0, CallVoidMethodV
// 0x1F0, CallStaticObjectMethodV 0x398. _JNIEnv palsu {functions =
// &tabel} yang sama untuk dua sisi; stub mengekstrak va_list dengan
// pola argumen yang disepakati dan mengembalikan nilai skrip. Ini
// menguji seluruh badan fungsi: offset dispatch + penerusan va_list
// + return apa adanya. Hindari this/functions nullptr (crash by
// design, tanpa null check).
namespace {
struct JniLog {
    int slot; // offset tabel yang terpanggil
    void* env;
    void* obj;
    void* mid;
    int i1, i2;
    double d1, d2;
    void* p1;
    long long ll1;
    int many[12];
};
JniLog g_jni;
int g_jniMode = 0; // 0 = pola campuran, 1 = 12 int (argumen stack)
void JniExtract(std::va_list ap) {
    if (g_jniMode == 1) {
        for (int i = 0; i < 12; ++i) g_jni.many[i] = va_arg(ap, int);
        return;
    }
    g_jni.i1 = va_arg(ap, int);
    g_jni.d1 = va_arg(ap, double); // float variadic terpromosi double
    g_jni.p1 = va_arg(ap, void*);
    g_jni.ll1 = va_arg(ap, long long);
    g_jni.i2 = va_arg(ap, int);
    g_jni.d2 = va_arg(ap, double);
}
void* g_jniRetObj = nullptr;
unsigned char g_jniRetBool = 1;
int g_jniRetInt = -12345;
float g_jniRetFloat = 6.25f;

void* StubNewObjectV(void* env, void* obj, void* mid, std::va_list ap) {
    g_jni.slot = 0xE8; g_jni.env = env; g_jni.obj = obj; g_jni.mid = mid;
    JniExtract(ap);
    return g_jniRetObj;
}
void* StubCallObjectV(void* env, void* obj, void* mid, std::va_list ap) {
    g_jni.slot = 0x118; g_jni.env = env; g_jni.obj = obj; g_jni.mid = mid;
    JniExtract(ap);
    return g_jniRetObj;
}
unsigned char StubCallBooleanV(void* env, void* obj, void* mid,
                               std::va_list ap) {
    g_jni.slot = 0x130; g_jni.env = env; g_jni.obj = obj; g_jni.mid = mid;
    JniExtract(ap);
    return g_jniRetBool;
}
int StubCallIntV(void* env, void* obj, void* mid, std::va_list ap) {
    g_jni.slot = 0x190; g_jni.env = env; g_jni.obj = obj; g_jni.mid = mid;
    JniExtract(ap);
    return g_jniRetInt;
}
float StubCallFloatV(void* env, void* obj, void* mid, std::va_list ap) {
    g_jni.slot = 0x1C0; g_jni.env = env; g_jni.obj = obj; g_jni.mid = mid;
    JniExtract(ap);
    return g_jniRetFloat;
}
void StubCallVoidV(void* env, void* obj, void* mid, std::va_list ap) {
    g_jni.slot = 0x1F0; g_jni.env = env; g_jni.obj = obj; g_jni.mid = mid;
    JniExtract(ap);
}
void* StubCallStaticObjectV(void* env, void* obj, void* mid,
                            std::va_list ap) {
    g_jni.slot = 0x398; g_jni.env = env; g_jni.obj = obj; g_jni.mid = mid;
    JniExtract(ap);
    return g_jniRetObj;
}
alignas(16) unsigned char g_jniTable[0x3A0];
struct FakeEnv { void* functions; };
FakeEnv g_env{g_jniTable};
int g_objSentinel, g_classSentinel, g_midSentinel, g_retSentinel,
    g_ptrSentinel;
void JniInstall() {
    std::memset(g_jniTable, 0, sizeof(g_jniTable));
    auto put = [](size_t off, void* fn) {
        std::memcpy(g_jniTable + off, &fn, 8);
    };
    put(0xE8, (void*)&StubNewObjectV);
    put(0x118, (void*)&StubCallObjectV);
    put(0x130, (void*)&StubCallBooleanV);
    put(0x190, (void*)&StubCallIntV);
    put(0x1C0, (void*)&StubCallFloatV);
    put(0x1F0, (void*)&StubCallVoidV);
    put(0x398, (void*)&StubCallStaticObjectV);
    g_jniRetObj = &g_retSentinel;
}
} // namespace

DT_TEST(gameanim, jni_dispatch,
        "_ZN7_JNIEnv14CallVoidMethodEP8_jobjectP10_jmethodIDz",
        "_ZN7_JNIEnv17CallBooleanMethodEP8_jobjectP10_jmethodIDz",
        "_ZN7_JNIEnv13CallIntMethodEP8_jobjectP10_jmethodIDz",
        "_ZN7_JNIEnv16CallObjectMethodEP8_jobjectP10_jmethodIDz",
        "_ZN7_JNIEnv22CallStaticObjectMethodEP7_jclassP10_jmethodIDz",
        "_ZN7_JNIEnv15CallFloatMethodEP8_jobjectP10_jmethodIDz",
        "_ZN7_JNIEnv9NewObjectEP7_jclassP10_jmethodIDz") {
    using VoidFn = void (*)(FakeEnv*, void*, void*, ...);
    using BoolFn = unsigned char (*)(FakeEnv*, void*, void*, ...);
    using IntFn = int (*)(FakeEnv*, void*, void*, ...);
    using ObjFn = void* (*)(FakeEnv*, void*, void*, ...);
    using FloatFn = float (*)(FakeEnv*, void*, void*, ...);
    VoidFn oVoid, rVoid;
    BoolFn oBool, rBool;
    IntFn oInt, rInt;
    ObjFn oObj, rObj, oStatic, rStatic, oNew, rNew;
    FloatFn oFloat, rFloat;
    if (!c.pair("_ZN7_JNIEnv14CallVoidMethodEP8_jobjectP10_jmethodIDz",
                oVoid, rVoid) ||
        !c.pair("_ZN7_JNIEnv17CallBooleanMethodEP8_jobjectP10_jmethodIDz",
                oBool, rBool) ||
        !c.pair("_ZN7_JNIEnv13CallIntMethodEP8_jobjectP10_jmethodIDz",
                oInt, rInt) ||
        !c.pair("_ZN7_JNIEnv16CallObjectMethodEP8_jobjectP10_jmethodIDz",
                oObj, rObj) ||
        !c.pair("_ZN7_JNIEnv22CallStaticObjectMethodEP7_jclassP10_jmethodIDz",
                oStatic, rStatic) ||
        !c.pair("_ZN7_JNIEnv15CallFloatMethodEP8_jobjectP10_jmethodIDz",
                oFloat, rFloat) ||
        !c.pair("_ZN7_JNIEnv9NewObjectEP7_jclassP10_jmethodIDz", oNew, rNew))
        return;
    JniInstall();
    void* obj = &g_objSentinel;
    void* clazz = &g_classSentinel;
    void* mid = &g_midSentinel;

    // Pola argumen campuran yang sama untuk semua wrapper:
    // (int, double, void*, long long, int, double) — register save
    // area arm64 x3.. + q0.. terpakai dua-duanya.
    auto expectLog = [&](const JniLog& snap, int slot, void* wantObj,
                         const char* what) {
        c.expectEq(g_jni.slot, slot, what);
        c.check(g_jni.env == &g_env && g_jni.obj == wantObj &&
                    g_jni.mid == mid,
                what);
        c.expectMem(&snap, &g_jni, sizeof(JniLog), what);
    };
    auto runObj = [&](const char* what, int slot, void* target, auto&& call) {
        g_jniMode = 0;
        std::memset(&g_jni, 0, sizeof(g_jni));
        auto ra = call(0, target);
        JniLog snap = g_jni;
        std::memset(&g_jni, 0, sizeof(g_jni));
        auto rb = call(1, target);
        c.check(ra == rb, what); // return apa adanya (bitwise utk float
                                 // diuji terpisah di bawah)
        expectLog(snap, slot, target, what);
    };
    // call(side, target): side 0 = orig, 1 = rev.
    runObj("CallVoidMethod", 0x1F0, obj, [&](int side, void* t) {
        (side ? rVoid : oVoid)(&g_env, t, mid, 42, 2.5,
                               (void*)&g_ptrSentinel,
                               0x1122334455667788LL, -7, 1.25);
        return 0;
    });
    // jboolean return 0x02: wrapper meneruskan byte mentah.
    g_jniRetBool = 2;
    runObj("CallBooleanMethod", 0x130, obj, [&](int side, void* t) {
        return (int)(side ? rBool : oBool)(&g_env, t, mid, 42, 2.5,
                                           (void*)&g_ptrSentinel,
                                           0x1122334455667788LL, -7, 1.25);
    });
    g_jniRetBool = 1;
    runObj("CallIntMethod", 0x190, obj, [&](int side, void* t) {
        return (side ? rInt : oInt)(&g_env, t, mid, 42, 2.5,
                                    (void*)&g_ptrSentinel,
                                    0x1122334455667788LL, -7, 1.25);
    });
    runObj("CallObjectMethod", 0x118, obj, [&](int side, void* t) {
        return (side ? rObj : oObj)(&g_env, t, mid, 42, 2.5,
                                    (void*)&g_ptrSentinel,
                                    0x1122334455667788LL, -7, 1.25) ==
               &g_retSentinel;
    });
    runObj("CallStaticObjectMethod", 0x398, clazz, [&](int side, void* t) {
        return (side ? rStatic : oStatic)(&g_env, t, mid, 42, 2.5,
                                          (void*)&g_ptrSentinel,
                                          0x1122334455667788LL, -7, 1.25) ==
               &g_retSentinel;
    });
    runObj("NewObject", 0xE8, clazz, [&](int side, void* t) {
        return (side ? rNew : oNew)(&g_env, t, mid, 42, 2.5,
                                    (void*)&g_ptrSentinel,
                                    0x1122334455667788LL, -7, 1.25) ==
               &g_retSentinel;
    });
    {
        g_jniMode = 0;
        std::memset(&g_jni, 0, sizeof(g_jni));
        float fa = oFloat(&g_env, obj, mid, 42, 2.5, (void*)&g_ptrSentinel,
                          0x1122334455667788LL, -7, 1.25);
        JniLog snap = g_jni;
        std::memset(&g_jni, 0, sizeof(g_jni));
        float fb = rFloat(&g_env, obj, mid, 42, 2.5, (void*)&g_ptrSentinel,
                          0x1122334455667788LL, -7, 1.25);
        c.expectF32(fa, fb, "CallFloatMethod ret");
        expectLog(snap, 0x1C0, obj, "CallFloatMethod");
    }
    // Tanpa argumen variadic sama sekali: stub mode campuran akan
    // membaca register sampah — pakai mode 12-int? Tidak: untuk
    // nol argumen cukup buktikan dispatch+return dengan stub yang
    // tidak mengekstrak. Mode 2 tidak ada; lewati ekstraksi dengan
    // mengandalkan slot saja lewat g_jniMode=1 dan argumen penuh di
    // bawah (12 int melewati register save area ke stack).
    {
        g_jniMode = 1;
        std::memset(&g_jni, 0, sizeof(g_jni));
        int ra = oInt(&g_env, obj, mid, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
                      12);
        JniLog snap = g_jni;
        std::memset(&g_jni, 0, sizeof(g_jni));
        int rb = rInt(&g_env, obj, mid, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
                      12);
        c.expectEq(ra, rb, "CallIntMethod 12 args ret");
        expectLog(snap, 0x190, obj, "CallIntMethod 12 args");
        g_jniMode = 0;
    }
}

} // namespace wave17_gameanim07_bug_network

// ==================================================================
// gameanim/08-widgets-routes-render: bisa-A/B-langsung 41.
// Case D0 heap parsial (3 simbol) dibuang seluruhnya;
// CWidgetList D0 tidak-bisa (brk #1) absen.
// ==================================================================
namespace wave17_gameanim08_widgets {

namespace {

template <typename T> void put(unsigned char* p, size_t off, T v) {
    std::memcpy(p + off, &v, sizeof(T));
}
template <typename T> T get(const unsigned char* p, size_t off) {
    T v;
    std::memcpy(&v, p + off, sizeof(T));
    return v;
}
void fillPat(unsigned char* p, size_t n, unsigned seed) {
    for (size_t i = 0; i < n; ++i) p[i] = (unsigned char)(seed + i * 37u);
}
// Resolve data global per sisi; nullptr bila tidak ada di lib itu
// (global unmangled bisa shared: seed semua salinan yang ter-resolve
// sebelum tiap panggilan, pola GlobDef test_wave15_hud).
unsigned char* glob(dt::Ctx& c, const char* sym, bool origSide) {
    void* p = origSide ? c.origFn(sym) : c.revFn(sym);
    return static_cast<unsigned char*>(p);
}
void seedBoth(dt::Ctx& c, const char* sym, const void* data, size_t n) {
    if (auto* o = glob(c, sym, true)) std::memcpy(o, data, n);
    if (auto* r = glob(c, sym, false)) std::memcpy(r, data, n);
}

alignas(16) unsigned char g_selfO[0x13000];
alignas(16) unsigned char g_selfR[0x13000];
alignas(16) unsigned char g_auxO[0x8000];
alignas(16) unsigned char g_auxR[0x8000];
int g_dummy[64]; // sentinel bersama (identitas pointer dibandingkan)

// Statik CWidget yang dibersihkan ~CWidget; seed campuran
// this/dummy/null, snapshot sesudahnya dengan this -> token 1,
// dummy -> token 2, null -> 0.
const char* kWidgetStatics[4] = {
    "_ZN7CWidget21m_pInitialTouchWidgetE",
    "_ZN7CWidget17m_pReleasedWidgetE",
    "_ZN7CWidget15m_pSwipedWidgetE",
    "_ZN7CWidget18m_pPinchZoomWidgetE", // 1 pointer, bukan 4
};
void seedWidgetStatics(dt::Ctx& c, bool origSide, void* self) {
    for (int s = 0; s < 4; ++s) {
        auto* g = glob(c, kWidgetStatics[s], origSide);
        if (!g) continue;
        int n = (s == 3) ? 1 : 4;
        for (int i = 0; i < n; ++i) {
            void* v = (i == 0 || s == 3) ? self
                      : (i == 1)          ? (void*)g_dummy
                                          : nullptr;
            put<void*>(g, i * 8, v);
        }
    }
}
void expectWidgetStatics(dt::Ctx& c, const char* what) {
    for (int s = 0; s < 4; ++s) {
        auto* o = glob(c, kWidgetStatics[s], true);
        auto* r = glob(c, kWidgetStatics[s], false);
        if (!o || !r) continue; // shared/tidak ada: sudah di-seed ulang
        int n = (s == 3) ? 1 : 4;
        for (int i = 0; i < n; ++i) {
            auto tok = [](void* v, void* self) {
                return v == self ? 1 : v == (void*)g_dummy ? 2 : v ? 3 : 0;
            };
            c.expectEq<int>(tok(get<void*>(o, i * 8), g_selfO),
                            tok(get<void*>(r, i * 8), g_selfR), what);
        }
    }
}
// Bandingkan jendela self, lane vptr (+0) dinormalisasi.
void expectSelf(dt::Ctx& c, size_t n, const char* what) {
    put<uint64_t>(g_selfO, 0, 0);
    put<uint64_t>(g_selfR, 0, 0);
    c.expectMem(g_selfO, g_selfR, n, what);
}

} // namespace

// --- nilai widget + GetName x4 -------------------------------------
DT_TEST(gameanim8, gameanim8_widget_value_name,
        "_ZN11CWidgetList14GetWidgetValueEv",
        "_ZN11CWidgetList14SetWidgetValueEf",
        "_ZN11CWidgetList15SetEquippedItemEi",
        "_ZN15CWidgetHelpText7GetNameEv",
        "_ZN15CWidgetListShop7GetNameEv",
        "_ZN17CWidgetPlayerInfo7GetNameEv",
        "_ZN19CWidgetRouletteSpin7GetNameEv") {
    using GetF = float (*)(void*);
    using SetF = void (*)(void*, float);
    using SetI = void (*)(void*, int);
    using GetName = const char* (*)(void*);
    GetF oGet, rGet;
    SetF oSet, rSet;
    SetI oEq, rEq;
    if (!c.pair("_ZN11CWidgetList14GetWidgetValueEv", oGet, rGet) ||
        !c.pair("_ZN11CWidgetList14SetWidgetValueEf", oSet, rSet) ||
        !c.pair("_ZN11CWidgetList15SetEquippedItemEi", oEq, rEq))
        return;
    const int kSel[] = {-1, 0, 1, 255, 2147483647, -2147483647 - 1};
    for (int v : kSel) {
        std::memset(g_selfO, 0, 0x12108);
        std::memset(g_selfR, 0, 0x12108);
        put<int>(g_selfO, 0x120D8, v); // m_nSelectedItem
        put<int>(g_selfR, 0x120D8, v);
        c.expectF32(oGet(g_selfO), rGet(g_selfR), "GetWidgetValue");
    }
    // NaN/1e30: UB di C++, fcvtzs AArch64 deterministik; iter terpisah
    // di akhir daftar agar mismatch-nya terbaca sebagai temuan.
    const float kSet[] = {-1.9f, -0.5f, 0.0f, 2.9f, 255.9f,
                          __builtin_nanf(""), 1e30f, -1e30f};
    for (float v : kSet) {
        fillPat(g_selfO, 0x12108, 3);
        fillPat(g_selfR, 0x12108, 3);
        oSet(g_selfO, v);
        rSet(g_selfR, v);
        c.expectMem(g_selfO, g_selfR, 0x12108, "SetWidgetValue");
    }
    for (int v : {-1, 0, 255, 2147483647}) {
        fillPat(g_selfO, 0x12108, 5);
        fillPat(g_selfR, 0x12108, 5);
        oEq(g_selfO, v); // m_nEquippedItem +0x120DC
        rEq(g_selfR, v);
        c.expectMem(g_selfO, g_selfR, 0x12108, "SetEquippedItem");
    }
    const char* kNames[] = {"_ZN15CWidgetHelpText7GetNameEv",
                            "_ZN15CWidgetListShop7GetNameEv",
                            "_ZN17CWidgetPlayerInfo7GetNameEv",
                            "_ZN19CWidgetRouletteSpin7GetNameEv"};
    std::memset(g_selfO, 0, 0x100);
    std::memset(g_selfR, 0, 0x100);
    for (const char* m : kNames) {
        GetName o, r;
        if (!c.pair(m, o, r)) continue;
        const char* on = o(g_selfO);
        const char* rn = r(g_selfR);
        c.check(on && rn && std::strcmp(on, rn) == 0, m); // isi, bukan ptr
    }
}

// --- CWidgetList::IsSwiped (vtable asli wajib) ----------------------
DT_TEST(gameanim8, gameanim8_widget_list_swipe,
        "_ZN11CWidgetList8IsSwipedEv") {
    using Fn = bool (*)(void*);
    Fn o, r;
    if (!c.pair("_ZN11CWidgetList8IsSwipedEv", o, r)) return;
    auto* oVt = glob(c, "_ZTV11CWidgetList", true);
    auto* rVt = glob(c, "_ZTV11CWidgetList", false);
    c.check(oVt && rVt, "_ZTV11CWidgetList");
    if (!oVt || !rVt) return;
    struct Case {
        int touch;      // 0..3
        int swiped;     // 0 null, 1 this, 2 dummy
        float anchorX, posX, posY;
        uint32_t flags; // 1 = circular
    };
    const Case kCases[] = {
        {0, 0, 100, 0, 0, 0},        // tidak di-swipe
        {0, 2, 100, 0, 0, 0},        // widget lain
        {0, 1, 100, 50, 500, 0},     // kiri, di luar rect
        {1, 1, 100, 150, 500, 0},    // kanan, di luar rect
        {2, 1, 100, 75, 500, 0},     // pas batas kiri (strict <)
        {3, 1, 100, 125, 500, 0},    // pas batas kanan (strict >)
        {0, 1, 100, 50, 100, 0},     // kiri tapi di dalam rect
        {0, 1, 100, 100, 500, 0},    // tidak bergerak
        {0, 1, 320, 200, 224, 1},    // circular, di dalam lingkaran
        {0, 1, 320, 100, 224, 1},    // circular, di luar
    };
    for (const Case& k : kCases) {
        bool res[2];
        for (int side = 0; side < 2; ++side) {
            bool orig = side == 0;
            unsigned char* self = orig ? g_selfO : g_selfR;
            std::memset(self, 0, 0x12108);
            put<void*>(self, 0, (orig ? oVt : rVt) + 0x10);
            // m_RectScreen +0x2C: left, top, right, bottom
            put<float>(self, 0x2C, 0.0f);
            put<float>(self, 0x30, 200.0f);
            put<float>(self, 0x34, 640.0f);
            put<float>(self, 0x38, 0.0f);
            put<float>(self, 0x18, 320.0f); // m_fOriginX
            put<float>(self, 0x1C, 224.0f); // m_fOriginY
            put<float>(self, 0x20, 50.0f);  // m_fScaleX (radius)
            put<int>(self, 0x84, k.touch);  // m_nTouchIndex
            put<uint32_t>(self, 0x8C, k.flags);
            void* sw[4] = {nullptr, nullptr, nullptr, nullptr};
            sw[k.touch] = k.swiped == 1 ? (void*)self
                          : k.swiped == 2 ? (void*)g_dummy : nullptr;
            if (auto* g = glob(c, "_ZN7CWidget15m_pSwipedWidgetE", orig))
                std::memcpy(g, sw, sizeof sw);
            float anchor[8] = {};
            anchor[k.touch * 2] = k.anchorX;
            anchor[k.touch * 2 + 1] = 224.0f;
            if (auto* g = glob(c, "_ZN7CWidget16m_vecTouchAnchorE", orig))
                std::memcpy(g, anchor, sizeof anchor);
            float pos[8] = {};
            pos[k.touch * 2] = k.posX;
            pos[k.touch * 2 + 1] = k.posY;
            if (auto* g = glob(c, "_ZN15CTouchInterface14m_vecCachedPosE",
                               orig))
                std::memcpy(g, pos, sizeof pos);
            float dist = 25.0f;
            if (auto* g = glob(c, "_ZN7CWidget14SWIPE_DISTANCEE", orig))
                std::memcpy(g, &dist, 4);
            unsigned char rs[0x20] = {};
            put<int>(rs, 8, 1920);
            put<int>(rs, 12, 1080);
            if (auto* g = glob(c, "RsGlobal", orig))
                std::memcpy(g, rs, sizeof rs);
            res[side] = (orig ? o : r)(self);
        }
        c.expectEq<int>(res[0], res[1], "IsSwiped");
    }
}

// --- D2 widget empty-state ------------------------------------------
DT_TEST(gameanim8, gameanim8_widget_dtors,
        "_ZN11CWidgetListD2Ev",
        "_ZN17CWidgetPlayerInfoD2Ev",
        "_ZN19CWidgetRouletteSpinD2Ev") {
    using Fn = void (*)(void*);
    struct E { const char* m; size_t size; };
    const E kE[] = {{"_ZN11CWidgetListD2Ev", 0x12108},
                    {"_ZN17CWidgetPlayerInfoD2Ev", 0xD8},
                    {"_ZN19CWidgetRouletteSpinD2Ev", 0xB8}};
    for (const E& e : kE) {
        Fn o, r;
        if (!c.pair(e.m, o, r)) continue;
        std::memset(g_selfO, 0, e.size); // sprite null, holdEffect null
        std::memset(g_selfR, 0, e.size);
        seedWidgetStatics(c, true, g_selfO);
        seedWidgetStatics(c, false, g_selfR);
        o(g_selfO);
        r(g_selfR);
        expectSelf(c, e.size, e.m);
        expectWidgetStatics(c, e.m);
    }
}



// --- MobileSettings targeting ---------------------------------------
DT_TEST(gameanim8, gameanim8_mobile_settings,
        "_ZN14MobileSettings13IsFreeAimModeEv",
        "_ZN14MobileSettings12IsLockOnModeEv") {
    using Fn = bool (*)();
    Fn oFree, rFree, oLock, rLock;
    if (!c.pair("_ZN14MobileSettings13IsFreeAimModeEv", oFree, rFree) ||
        !c.pair("_ZN14MobileSettings12IsLockOnModeEv", oLock, rLock))
        return;
    // settings[37] stride 0x28; MS_Targeting=6, value +0x10.
    // CWorld::Players stride 0x1D8, pPed +0x00 (IsCoopGameGoingOn).
    for (int targeting : {-1, 0, 1, 2, 2147483647}) {
        for (int coop = 0; coop < 4; ++coop) {
            unsigned char settings[37 * 0x28] = {};
            put<int>(settings, 6 * 0x28 + 0x10, targeting);
            unsigned char players[2 * 0x1D8] = {};
            if (coop & 1) put<void*>(players, 0, g_dummy);
            if (coop & 2) put<void*>(players, 0x1D8, g_dummy);
            bool res[2][2];
            for (int side = 0; side < 2; ++side) {
                bool orig = side == 0;
                if (auto* g = glob(c, "_ZN14MobileSettings8settingsE", orig))
                    std::memcpy(g, settings, sizeof settings);
                if (auto* g = glob(c, "_ZN6CWorld7PlayersE", orig))
                    std::memcpy(g, players, sizeof players);
                res[side][0] = (orig ? oFree : rFree)();
                res[side][1] = (orig ? oLock : rLock)();
            }
            c.expectEq<int>(res[0][0], res[1][0], "IsFreeAimMode");
            c.expectEq<int>(res[0][1], res[1][1], "IsLockOnMode");
        }
    }
}

// --- CWidgetPlayerInfo::PassesDisplayConditions ---------------------
DT_TEST(gameanim8, gameanim8_playerinfo_display,
        "_ZN17CWidgetPlayerInfo23PassesDisplayConditionsEv") {
    using Fn = bool (*)(void*);
    Fn o, r;
    if (!c.pair("_ZN17CWidgetPlayerInfo23PassesDisplayConditionsEv", o, r))
        return;
    struct Gates {
        int debugCam = 0;      // settings[22].value
        unsigned char userPause = 0, codePause = 0;
        uint64_t pending = 0;  // gMobileMenu+0x30
        unsigned char fem19 = 1; // FrontEndMenuManager[0x19]
        unsigned char displayHud = 1;
        unsigned char takePhoto = 0;
        int stackCount = 0;    // gMobileMenu+0x24
        int ciney = 100, frame = 200;
        unsigned char wide = 0; // TheCamera[0x43]
        int frameCount = 0;     // self +0x88
    };
    Gates base;
    Gates cases[16];
    int n = 0;
    cases[n++] = base; // baseline lolos
    { Gates g = base; g.pending = 1; cases[n++] = g; }
    { Gates g = base; g.fem19 = 0; cases[n++] = g; }
    { Gates g = base; g.displayHud = 0; cases[n++] = g; }
    { Gates g = base; g.takePhoto = 1; cases[n++] = g; }
    { Gates g = base; g.stackCount = 1; cases[n++] = g; }
    { Gates g = base; g.ciney = g.frame; cases[n++] = g; }
    { Gates g = base; g.wide = 1; cases[n++] = g; }
    { Gates g = base; g.debugCam = 1; g.userPause = 1;
      g.frameCount = 5; cases[n++] = g; }
    { Gates g = base; g.debugCam = 1; g.codePause = 1;
      g.frameCount = 6; cases[n++] = g; }
    { Gates g = base; g.debugCam = 1; g.frameCount = 0;
      cases[n++] = g; } // DebugCam tanpa pause: jalur normal
    { Gates g = base; g.userPause = 1; cases[n++] = g; }
    for (int i = 0; i < n; ++i) {
        const Gates& g = cases[i];
        bool res[2];
        for (int side = 0; side < 2; ++side) {
            bool orig = side == 0;
            unsigned char* self = orig ? g_selfO : g_selfR;
            std::memset(self, 0, 0xD8);
            put<int>(self, 0x88, g.frameCount);
            // Seed semua salinan ter-resolve (shared-safe): tulis ke
            // kedua lib sebelum tiap panggilan.
            unsigned char settings[37 * 0x28] = {};
            put<int>(settings, 22 * 0x28 + 0x10, g.debugCam);
            seedBoth(c, "_ZN14MobileSettings8settingsE", settings,
                     sizeof settings);
            seedBoth(c, "_ZN6CTimer11m_UserPauseE", &g.userPause, 1);
            seedBoth(c, "_ZN6CTimer11m_CodePauseE", &g.codePause, 1);
            unsigned char menu[0xD0] = {};
            put<int>(menu, 0x24, g.stackCount);
            put<uint64_t>(menu, 0x30, g.pending);
            seedBoth(c, "gMobileMenu", menu, sizeof menu);
            unsigned char fem[0x40] = {};
            fem[0x19] = g.fem19;
            seedBoth(c, "FrontEndMenuManager", fem, sizeof fem);
            seedBoth(c, "_ZN11CTheScripts11bDisplayHudE", &g.displayHud, 1);
            seedBoth(c, "_ZN7CWeapon13ms_bTakePhotoE", &g.takePhoto, 1);
            seedBoth(c, "gbCineyCamProcessedOnFrame", &g.ciney, 4);
            seedBoth(c, "_ZN6CTimer14m_FrameCounterE", &g.frame, 4);
            unsigned char cam[0x80] = {};
            cam[0x43] = g.wide;
            seedBoth(c, "TheCamera", cam, sizeof cam);
            res[side] = (orig ? o : r)(self);
        }
        c.expectEq<int>(res[0], res[1], "PassesDisplayConditions");
    }
}

// --- CPlantSurfPropMgr ----------------------------------------------
DT_TEST(gameanim8, gameanim8_plant,
        "_ZN17CPlantSurfPropMgrC1Ev",
        "_ZN17CPlantSurfPropMgrC2Ev",
        "_ZN17CPlantSurfPropMgrD1Ev",
        "_ZN17CPlantSurfPropMgrD2Ev",
        "_ZN17CPlantSurfPropMgr8ShutdownEv",
        "_ZN17CPlantSurfPropMgr17GetSurfPropertiesEt") {
    using SelfFn = void (*)(void*);
    using VoidFn = void (*)();
    using GetFn = void* (*)(uint16_t);
    // Statik berpola: ctor/dtor/Shutdown tidak boleh menyentuhnya
    // (Shutdown tidak membersihkan tab/count — quirk).
    alignas(8) static unsigned char ptrTab[178 * 8];
    alignas(8) static unsigned char tab[57 * 0x7C];
    for (int i = 0; i < 178; ++i)
        put<void*>(ptrTab, i * 8, i % 3 ? (void*)(g_dummy + i) : nullptr);
    fillPat(tab, sizeof tab, 7);
    uint32_t count = 42;
    auto seedStatics = [&]() {
        seedBoth(c, "_ZN17CPlantSurfPropMgr16m_SurfPropPtrTabE", ptrTab,
                 sizeof ptrTab);
        seedBoth(c, "_ZN17CPlantSurfPropMgr13m_SurfPropTabE", tab,
                 sizeof tab);
        seedBoth(c, "_ZN17CPlantSurfPropMgr25m_countSurfPropsAllocatedE",
                 &count, 4);
    };
    auto expectStatics = [&](const char* what) {
        for (int side = 0; side < 2; ++side) {
            bool orig = side == 0;
            if (auto* g = glob(c, "_ZN17CPlantSurfPropMgr16m_SurfPropPtrTabE",
                               orig))
                c.expectMem(g, ptrTab, sizeof ptrTab, what);
            if (auto* g = glob(c, "_ZN17CPlantSurfPropMgr13m_SurfPropTabE",
                               orig))
                c.expectMem(g, tab, sizeof tab, what);
            if (auto* g = glob(
                    c, "_ZN17CPlantSurfPropMgr25m_countSurfPropsAllocatedE",
                    orig))
                c.expectEq<uint32_t>(get<uint32_t>(g, 0), count, what);
        }
    };
    const char* kSelf[] = {"_ZN17CPlantSurfPropMgrC1Ev",
                           "_ZN17CPlantSurfPropMgrC2Ev",
                           "_ZN17CPlantSurfPropMgrD1Ev",
                           "_ZN17CPlantSurfPropMgrD2Ev"};
    for (const char* m : kSelf) {
        SelfFn o, r;
        if (!c.pair(m, o, r)) continue;
        seedStatics();
        fillPat(g_selfO, 0x40, 9);
        fillPat(g_selfR, 0x40, 9);
        o(g_selfO);
        r(g_selfR);
        c.expectMem(g_selfO, g_selfR, 0x40, m);
        expectStatics(m);
    }
    {
        VoidFn o, r;
        if (c.pair("_ZN17CPlantSurfPropMgr8ShutdownEv", o, r)) {
            seedStatics();
            o();
            r();
            expectStatics("Shutdown");
        }
    }
    {
        GetFn o, r;
        if (c.pair("_ZN17CPlantSurfPropMgr17GetSurfPropertiesEt", o, r)) {
            seedStatics();
            for (int id : {0, 1, 2, 176, 177, 178, 255, 65535}) {
                void* ov = o((uint16_t)id);
                void* rv = r((uint16_t)id);
                c.check(ov == rv, "GetSurfProperties"); // sentinel sama
            }
            expectStatics("GetSurfProperties");
        }
    }
}

// --- FurnitureManager_c ---------------------------------------------
DT_TEST(gameanim8, gameanim8_furniture,
        "_ZN18FurnitureManager_cC2Ev",
        "_ZN18FurnitureManager_cD2Ev",
        "_ZN18FurnitureManager_c12GetFurnitureEiish",
        "_ZN18FurnitureManager_c11GetRandomIdEiih") {
    using SelfFn = void (*)(void*);
    using GetF = void* (*)(void*, int, int, int16_t, uint8_t);
    using GetR = int (*)(void*, int, int, uint8_t);
    // C2/D2 atas buffer 0x40F0 berpola penuh.
    for (const char* m : {"_ZN18FurnitureManager_cC2Ev",
                          "_ZN18FurnitureManager_cD2Ev"}) {
        SelfFn o, r;
        if (!c.pair(m, o, r)) continue;
        fillPat(g_selfO, 0x40F0, 11);
        fillPat(g_selfR, 0x40F0, 11);
        o(g_selfO);
        r(g_selfR);
        c.expectMem(g_selfO, g_selfR, 0x40F0, m);
    }
    GetF oGet, rGet;
    GetR oRnd, rRnd;
    if (!c.pair("_ZN18FurnitureManager_c12GetFurnitureEiish", oGet, rGet) ||
        !c.pair("_ZN18FurnitureManager_c11GetRandomIdEiih", oRnd, rRnd))
        return;
    // Bangun manager + 2 subgroup (id 10, 20) + 3 furniture identik
    // dua sisi di aux; pointer dinormalisasi ke offset aux.
    // Layout: grup stride 0x18 (List_c head+0/tail+8/count+0x10);
    // subgroup 0x38 (prev/next, m_id+0x10, furnitureList+0x18);
    // furniture 0x20 (prev/next, m_refId+0x12, ratingMin/Max+0x16/17).
    auto build = [](unsigned char* mgr, unsigned char* aux) {
        std::memset(mgr, 0, 0x40F0);
        std::memset(aux, 0, 0x400);
        unsigned char* subA = aux;          // id 10, 3 furniture
        unsigned char* subB = aux + 0x100;  // id 20, kosong
        unsigned char* items = aux + 0x200; // 3 x 0x20
        const int16_t refs[3] = {5, 7, 9};
        const uint8_t rMin[3] = {0, 3, 6};
        const uint8_t rMax[3] = {2, 5, 9};
        for (int i = 0; i < 3; ++i) {
            unsigned char* it = items + i * 0x20;
            put<void*>(it, 0, i ? items + (i - 1) * 0x20 : nullptr);
            put<void*>(it, 8, i < 2 ? items + (i + 1) * 0x20 : nullptr);
            put<int16_t>(it, 0x12, refs[i]);
            it[0x16] = rMin[i];
            it[0x17] = rMax[i];
        }
        put<void*>(subA, 8, subB);
        put<int>(subA, 0x10, 10);
        put<void*>(subA, 0x18, items);
        put<void*>(subA, 0x20, items + 2 * 0x20);
        put<int>(subA, 0x28, 3);
        put<void*>(subB, 0, subA);
        put<int>(subB, 0x10, 20);
        // grup 4 berisi subA->subB; grup lain kosong
        unsigned char* grp = mgr + 4 * 0x18;
        put<void*>(grp, 0, subA);
        put<void*>(grp, 8, subB);
        put<int>(grp, 0x10, 2);
    };
    struct Q { int group, sub; int16_t id; uint8_t rating; bool rnd; };
    const Q kQ[] = {
        {0, 10, 5, 0, false},    // grup kosong -> null
        {4, 99, 5, 0, false},    // subgroup tidak ada -> null
        {4, 10, 5, 0, false},    // cocok ref 5
        {4, 10, 7, 0xFF, false}, // cocok ref 7 (rating diabaikan)
        {4, 10, 6, 0, false},    // miss -> null
        {4, 20, 5, 0, false},    // subgroup kosong -> null
        {4, 10, -1, 0xFF, false},// acak any-rating
        {4, 10, -1, 4, false},   // acak terfilter (ref 7)
        {4, 10, -1, 100, false}, // acak tanpa match -> null
        {4, 20, -1, 0, false},   // acak kosong terfilter -> null
        {0, 10, 0, 0, true},     // GetRandomId grup kosong -> -1
        {4, 99, 0, 0, true},     // subgroup tidak ada -> -1
        {4, 10, 0, 0xFF, true},  // acak any-rating
        {4, 10, 0, 4, true},     // acak terfilter
        {4, 10, 0, 100, true},   // tanpa match -> -1
        {4, 20, 0, 0, true},     // kosong terfilter -> -1
        // DIKECUALIKAN: GetRandomId rating 0xFF subgroup kosong
        // (deref null di callee, quirk).
    };
    for (const Q& q : kQ) {
        build(g_selfO, g_auxO);
        build(g_selfR, g_auxR);
        if (q.rnd) {
            std::srand(12345);
            int ov = oRnd(g_selfO, q.group, q.sub, q.rating);
            std::srand(12345);
            int rv = rRnd(g_selfR, q.group, q.sub, q.rating);
            c.expectEq<int>(ov, rv, "GetRandomId");
        } else {
            std::srand(12345);
            void* ov = oGet(g_selfO, q.group, q.sub, q.id, q.rating);
            std::srand(12345);
            void* rv = rGet(g_selfR, q.group, q.sub, q.id, q.rating);
            long oo = ov ? (unsigned char*)ov - g_auxO : -1;
            long rr = rv ? (unsigned char*)rv - g_auxR : -1;
            c.expectEq<long>(oo, rr, "GetFurniture");
        }
        // struktur tidak boleh berubah (selain aux pointer lanes yang
        // memang beda alamat: bandingkan manager saja, isinya pointer
        // ke aux masing-masing -> normalisasi manual grup 4)
        put<uint64_t>(g_selfO, 4 * 0x18, 0);
        put<uint64_t>(g_selfR, 4 * 0x18, 0);
        put<uint64_t>(g_selfO, 4 * 0x18 + 8, 0);
        put<uint64_t>(g_selfR, 4 * 0x18 + 8, 0);
        c.expectMem(g_selfO, g_selfR, 0x40F0, "furniture mgr utuh");
    }
}

// --- Route pool operator + CPatrolRoute -----------------------------
DT_TEST(gameanim8, gameanim8_routes,
        "_ZN11CPointRoutenwEm",
        "_ZN11CPointRoutedlEPv",
        "_ZN12CPatrolRoutenwEm",
        "_ZN12CPatrolRoutedlEPv",
        "_ZN10CNodeRoutenwEm",
        "_ZN10CNodeRoutedlEPv",
        "_ZN12CPatrolRouteD2Ev",
        "_ZN12CPatrolRoute7ReverseEv") {
    using NewFn = void* (*)(size_t);
    using DelFn = void (*)(void*);
    // Fake CPool per sisi (pola test_tasks): storage+0, flags+8,
    // size+0x10, freeIndex+0x14.
    struct FakePool {
        alignas(16) unsigned char storage[8 * 0x1A4];
        unsigned char flags[64];
        unsigned char pool[0x20];
        void* saved = nullptr;
        void setup(int stride, int n, int freeIndex,
                   const unsigned char* flagInit) {
            fillPat(storage, sizeof storage, 13);
            std::memset(flags, 0xEE, sizeof flags);
            std::memcpy(flags, flagInit, n);
            std::memset(pool, 0x3C, sizeof pool);
            put<void*>(pool, 0, storage);
            put<void*>(pool, 8, flags);
            put<int>(pool, 0x10, n);
            put<int>(pool, 0x14, freeIndex);
            (void)stride;
        }
    };
    static FakePool fpO, fpR;
    struct Cls { const char* nw; const char* dl; const char* poolSym;
                 int stride; };
    const Cls kCls[] = {
        {"_ZN11CPointRoutenwEm", "_ZN11CPointRoutedlEPv",
         "_ZN6CPools18ms_pPointRoutePoolE", 0x64},
        {"_ZN12CPatrolRoutenwEm", "_ZN12CPatrolRoutedlEPv",
         "_ZN6CPools19ms_pPatrolRoutePoolE", 0x1A4},
        {"_ZN10CNodeRoutenwEm", "_ZN10CNodeRoutedlEPv",
         "_ZN6CPools17ms_pNodeRoutePoolE", 0x24},
    };
    // flag bit7 = bebas; bit0..6 generasi.
    struct Scen { int n, freeIndex; unsigned char flags[8]; size_t sz; };
    const Scen kScen[] = {
        {4, -1, {0x80, 0x80, 0x80, 0x80}, 0},          // slot 0
        {4, 0, {0x01, 0x02, 0x83, 0x80}, 0x9999},      // scan ke 2, size abaikan
        {4, 3, {0xFF, 0x01, 0x02, 0x03}, 16},          // wrap ke 0, gen 0x7F->0
        {4, 1, {0x01, 0x02, 0x03, 0x04}, 16},          // penuh -> null
        {1, -1, {0x80}, 16},
        {1, 0, {0x00}, 16},                            // penuh 1 slot
        {8, 6, {0x80, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01}, 16},
    };
    for (const Cls& cls : kCls) {
        NewFn oNew, rNew;
        DelFn oDel, rDel;
        if (!c.pair(cls.nw, oNew, rNew) || !c.pair(cls.dl, oDel, rDel))
            continue;
        auto* oSlot = glob(c, cls.poolSym, true);
        auto* rSlot = glob(c, cls.poolSym, false);
        c.check(oSlot && rSlot, cls.poolSym);
        if (!oSlot || !rSlot) continue;
        fpO.saved = get<void*>(oSlot, 0);
        fpR.saved = get<void*>(rSlot, 0);
        for (const Scen& s : kScen) {
            fpO.setup(cls.stride, s.n, s.freeIndex, s.flags);
            fpR.setup(cls.stride, s.n, s.freeIndex, s.flags);
            put<void*>(oSlot, 0, fpO.pool);
            put<void*>(rSlot, 0, fpR.pool);
            void* ov = oNew(s.sz);
            void* rv = rNew(s.sz);
            long oo = ov ? ((unsigned char*)ov - fpO.storage) / cls.stride
                         : -1;
            long rr = rv ? ((unsigned char*)rv - fpR.storage) / cls.stride
                         : -1;
            c.expectEq<long>(oo, rr, cls.nw);
            c.expectEq<int>(get<int>(fpO.pool, 0x14),
                            get<int>(fpR.pool, 0x14), "freeIndex new");
            c.expectMem(fpO.flags, fpR.flags, sizeof fpO.flags, "flags new");
            c.expectMem(fpO.storage, fpR.storage, sizeof fpO.storage,
                        "storage new utuh");
            if (ov && rv) { // delete slot yang baru dialokasi
                oDel(ov);
                rDel(rv);
                c.expectEq<int>(get<int>(fpO.pool, 0x14),
                                get<int>(fpR.pool, 0x14), "freeIndex del");
                c.expectMem(fpO.flags, fpR.flags, sizeof fpO.flags,
                            "flags del");
            }
            // delete slot tetap (hint mundur / tidak)
            for (int idx : {0, s.n - 1}) {
                fpO.setup(cls.stride, s.n, s.freeIndex, s.flags);
                fpR.setup(cls.stride, s.n, s.freeIndex, s.flags);
                oDel(fpO.storage + idx * cls.stride);
                rDel(fpR.storage + idx * cls.stride);
                c.expectEq<int>(get<int>(fpO.pool, 0x14),
                                get<int>(fpR.pool, 0x14), "freeIndex del2");
                c.expectMem(fpO.flags, fpR.flags, sizeof fpO.flags,
                            "flags del2");
            }
        }
        put<void*>(oSlot, 0, fpO.saved);
        put<void*>(rSlot, 0, fpR.saved);
    }
    // CPatrolRoute D2: ret telanjang, buffer berpola utuh.
    {
        using Fn = void (*)(void*);
        Fn o, r;
        if (c.pair("_ZN12CPatrolRouteD2Ev", o, r)) {
            fillPat(g_selfO, 0x1A4, 17);
            fillPat(g_selfR, 0x1A4, 17);
            o(g_selfO);
            r(g_selfR);
            c.expectMem(g_selfO, g_selfR, 0x1A4, "CPatrolRoute D2");
        }
    }
    // Reverse: size -5..8 ( >8 OOB, jangan uji). String via strcpy:
    // byte ekor sesudah NUL berpola beda per elemen harus bertahan.
    {
        using Fn = void (*)(void*);
        Fn o, r;
        if (c.pair("_ZN12CPatrolRoute7ReverseEv", o, r)) {
            for (int size : {-5, 0, 1, 2, 3, 7, 8}) {
                auto build = [size](unsigned char* p) {
                    fillPat(p, 0x1A4, 19);
                    put<int>(p, 0, size); // m_iRouteSize
                    for (int i = 0; i < 8; ++i) {
                        unsigned char* anim = p + 4 + i * 0x28;
                        char name[24], grp[16];
                        std::snprintf(name, sizeof name, "anim%d", i);
                        std::snprintf(grp, sizeof grp, "grp%d", i);
                        if (i == 0) name[0] = grp[0] = '\0'; // kosong
                        if (i == 7) { // panjang maks + NUL
                            std::memset(name, 'a', 23); name[23] = 0;
                            std::memset(grp, 'b', 15); grp[15] = 0;
                        }
                        std::memcpy(anim, name, std::strlen(name) + 1);
                        std::memcpy(anim + 24, grp, std::strlen(grp) + 1);
                        unsigned char* pt = p + 0x144 + i * 12;
                        put<float>(pt, 0, i * 1.5f);
                        put<float>(pt, 4, -i * 2.5f);
                        put<float>(pt, 8, i + 0.25f);
                    }
                };
                build(g_selfO);
                build(g_selfR);
                o(g_selfO);
                r(g_selfR);
                c.expectMem(g_selfO, g_selfR, 0x1A4, "Reverse");
            }
        }
    }
}

// --- CCarEnterExit ----------------------------------------------------
DT_TEST(gameanim8, gameanim8_car_enter_exit,
        "_ZN13CCarEnterExit16IsVehicleHealthyERK8CVehicle",
        "_ZN13CCarEnterExit21IsCarSlowJackRequiredERK8CVehicleiRK4CPed",
        "_ZN13CCarEnterExit20ComputeSlowJackedPedERK8CVehiclei",
        "_ZN13CCarEnterExit32ComputePassengerIndexFromCarDoorERK8CVehiclei") {
    using Healthy = bool (*)(void*);
    using SlowReq = bool (*)(void*, int, void*);
    using SlowPed = void* (*)(void*, int);
    using PassIdx = int (*)(void*, int);
    Healthy oH, rH;
    SlowReq oS, rS;
    SlowPed oP, rP;
    PassIdx oI, rI;
    if (!c.pair("_ZN13CCarEnterExit16IsVehicleHealthyERK8CVehicle", oH, rH) ||
        !c.pair("_ZN13CCarEnterExit21IsCarSlowJackRequiredERK8CVehicleiRK4CPed",
                oS, rS) ||
        !c.pair("_ZN13CCarEnterExit20ComputeSlowJackedPedERK8CVehiclei",
                oP, rP) ||
        !c.pair("_ZN13CCarEnterExit32ComputePassengerIndexFromCarDoorERK8CVehiclei",
                oI, rI))
        return;
    // vehicle >=0x73C, handling >=0xE0 di aux; sentinel driver/penumpang.
    auto build = [](unsigned char* veh, unsigned char* handling,
                    int baseType, uint32_t hFlags, uint8_t animGroup,
                    int occupants, uint8_t healthByte) {
        std::memset(veh, 0, 0x800);
        std::memset(handling, 0, 0x100);
        veh[0x5A] = healthByte;
        put<void*>(veh, 0x4A8, handling);
        put<int>(veh, 0x734, baseType);
        put<uint32_t>(handling, 0xCC, hFlags);
        handling[0xDE] = animGroup;
        if (occupants & 1) put<void*>(veh, 0x5A0, g_dummy);     // driver
        if (occupants & 2) put<void*>(veh, 0x5A8, g_dummy + 1); // pass 0
        if (occupants & 4) put<void*>(veh, 0x5B0, g_dummy + 2); // pass 1
        if (occupants & 8) put<void*>(veh, 0x5B8, g_dummy + 3); // pass 2
    };
    for (int hb : {0x00, 0x27, 0x28, 0x2F, 0x30, 0xFF}) {
        build(g_selfO, g_auxO, 0, 0, 0, 0, (uint8_t)hb);
        build(g_selfR, g_auxR, 0, 0, 0, 0, (uint8_t)hb);
        c.expectEq<int>(oH(g_selfO), rH(g_selfR), "IsVehicleHealthy");
    }
    struct V { int baseType; uint32_t hFlags; uint8_t animGroup; };
    const V kV[] = {{0, 0, 0}, {0, 0, 15}, {0, 0, 16}, {0, 0, 255},
                    {9, 0, 0}, {0, 0x200, 0}, {9, 0x200, 15},
                    {1, 0x1FF, 0}};
    const int kDoors[] = {-1, 0, 7, 8, 9, 10, 11, 12, 18, 19, 100};
    for (const V& v : kV) {
        for (int occ : {0, 1, 2, 4, 8, 15}) {
            build(g_selfO, g_auxO, v.baseType, v.hFlags, v.animGroup, occ, 0);
            build(g_selfR, g_auxR, v.baseType, v.hFlags, v.animGroup, occ, 0);
            for (int door : kDoors) {
                c.expectEq<int>(oS(g_selfO, door, g_dummy + 10),
                                rS(g_selfR, door, g_dummy + 10),
                                "IsCarSlowJackRequired");
                c.check(oP(g_selfO, door) == rP(g_selfR, door),
                        "ComputeSlowJackedPed");
                c.expectEq<int>(oI(g_selfO, door), rI(g_selfR, door),
                                "ComputePassengerIndexFromCarDoor");
            }
        }
    }
    // baseType 9 + handling null: short-circuit IsAlternate tidak
    // membaca handling (bila original beda urutan, crash tercatat).
    build(g_selfO, g_auxO, 9, 0, 0, 15, 0);
    build(g_selfR, g_auxR, 9, 0, 0, 15, 0);
    put<void*>(g_selfO, 0x4A8, nullptr);
    put<void*>(g_selfR, 0x4A8, nullptr);
    c.expectEq<int>(oS(g_selfO, 10, g_dummy), rS(g_selfR, 10, g_dummy),
                    "slowjack baseType9 handling null");
    c.check(oP(g_selfO, 9) == rP(g_selfR, 9), "slowped handling null");
    c.expectEq<int>(oI(g_selfO, 9), rI(g_selfR, 9), "passidx handling null");
}

// --- Render statics (tanpa GL) ----------------------------------------
DT_TEST(gameanim8, gameanim8_render_statics,
        "_ZN14CCarFXRenderer20SetFxEnvMapLightMultEf",
        "_ZN14CCarFXRenderer20GetFxEnvMapLightMultEv",
        "_ZN23CCustomBuildingRenderer26UpdateDayNightBalanceParamEv",
        "_ZN23CCustomBuildingRenderer6UpdateEv",
        "_ZN24CCustomCarEnvMapPipeline39SetCustomEnvMapPipeMaterialDataDefaultsEP28CustomEnvMapPipeMaterialData") {
    using SetF = void (*)(float);
    using GetF = float (*)();
    using VoidFn = void (*)();
    using Defaults = void (*)(void*);
    SetF oSet, rSet;
    GetF oGet, rGet;
    if (c.pair("_ZN14CCarFXRenderer20SetFxEnvMapLightMultEf", oSet, rSet) &&
        c.pair("_ZN14CCarFXRenderer20GetFxEnvMapLightMultEv", oGet, rGet)) {
        const uint32_t kBits[] = {0, 0x80000000u, 0x3F800000u, 0x7F800000u,
                                  0xFF800000u, 0x7FC00001u, 0x00000001u,
                                  0xDEADBEEFu};
        for (uint32_t bits : kBits) {
            float v;
            std::memcpy(&v, &bits, 4);
            oSet(v);
            float ov = oGet();
            rSet(v);
            float rv = rGet();
            uint32_t ob, rb;
            std::memcpy(&ob, &ov, 4);
            std::memcpy(&rb, &rv, 4);
            c.expectEq<uint32_t>(ob, rb, "FxEnvMapLightMult bits");
            // statik per sisi harus sama dengan yang ditulis
            if (auto* g = glob(
                    c, "_ZN24CCustomCarEnvMapPipeline20m_EnvMapLightingMultE",
                    true))
                c.expectEq<uint32_t>(get<uint32_t>(g, 0), bits, "mult orig");
            if (auto* g = glob(
                    c, "_ZN24CCustomCarEnvMapPipeline20m_EnvMapLightingMultE",
                    false))
                c.expectEq<uint32_t>(get<uint32_t>(g, 0), bits, "mult rev");
        }
    }
    VoidFn oUpd, rUpd, oUpd2, rUpd2;
    if (c.pair("_ZN23CCustomBuildingRenderer26UpdateDayNightBalanceParamEv",
               oUpd, rUpd) &&
        c.pair("_ZN23CCustomBuildingRenderer6UpdateEv", oUpd2, rUpd2)) {
        struct Clock { uint8_t h, m; uint16_t s; };
        const Clock kClock[] = {
            {0, 0, 0}, {5, 59, 59}, {6, 0, 0}, {6, 30, 30}, {6, 59, 59},
            {7, 0, 0}, {12, 0, 0}, {19, 59, 59}, {20, 0, 0}, {20, 30, 30},
            {20, 59, 59}, {21, 0, 0}, {23, 59, 59},
            {24, 0, 0}, {255, 255, 65535}, // u8/u16 ekstrem
            {6, 30, 3600}, {20, 30, 3600}, // quirk fp16 detik
        };
        for (const Clock& k : kClock) {
            float out[2][2];
            for (int side = 0; side < 2; ++side) {
                bool orig = side == 0;
                auto seedClock = [&]() {
                    if (auto* g = glob(c, "_ZN6CClock18ms_nGameClockHoursE",
                                       orig))
                        g[0] = k.h;
                    if (auto* g = glob(c, "_ZN6CClock20ms_nGameClockMinutesE",
                                       orig))
                        g[0] = k.m;
                    if (auto* g = glob(c, "_ZN6CClock20ms_nGameClockSecondsE",
                                       orig))
                        put<uint16_t>(g, 0, k.s);
                };
                auto readBalance = [&]() -> float {
                    auto* g = glob(
                        c, "_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE",
                        orig);
                    return g ? get<float>(g, 0) : -999.0f;
                };
                seedClock();
                (orig ? oUpd : rUpd)();
                out[side][0] = readBalance();
                seedClock();
                (orig ? oUpd2 : rUpd2)();
                out[side][1] = readBalance();
            }
            c.expectF32(out[0][0], out[1][0], "UpdateDayNightBalanceParam");
            c.expectF32(out[0][1], out[1][1], "CCustomBuildingRenderer::Update");
            c.expectF32(out[0][0], out[0][1], "Update == UpdateDN (orig)");
        }
    }
    Defaults oDef, rDef;
    if (c.pair("_ZN24CCustomCarEnvMapPipeline39SetCustomEnvMapPipeMaterialDataDefaultsEP28CustomEnvMapPipeMaterialData",
               oDef, rDef)) {
        fillPat(g_selfO, 0x40, 23); // struct 0x10 + guard
        fillPat(g_selfR, 0x40, 23);
        oDef(g_selfO);
        rDef(g_selfR);
        c.expectMem(g_selfO, g_selfR, 0x40, "SetDefaults (+pad0/guard)");
    }
}

} // namespace wave17_gameanim08_widgets
