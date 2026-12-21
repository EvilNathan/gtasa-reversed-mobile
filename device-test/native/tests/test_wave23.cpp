// Differential A/B wave 23: adapter perluasan BARU dari draft
// kelas-A / bisa-langsung proposals yang belum ter-cover sesudah
// wave21 (HEAD 81d6fd2, verified 12.636/18.265).
//
// Accounting (dihitung ulang dari ledger/functions-arm64.csv +
// daftar klaim DT_TEST seluruh native/tests/*.cpp di HEAD;
// dedupe ketat terhadap semua file existing dan di dalam file
// ini, dicek ulang sesudah rakit): file ini menambah case A/B
// langsung untuk simbol status `reversed` yang TIDAK ada di
// daftar klaim mana pun, hanya dari klasifikasi A / L / bisa /
// bisa-A/B-langsung di .md proposal. Parsial/gate/tidak-bisa/
// bersyarat TIDAK masuk daftar klaim mana pun di sini. Setiap
// simbol yang diklaim benar-benar dipanggil di body case-nya
// (nama mangled literal di body, dicek ulang sesudah rakit);
// tidak ada oracle skeleton check(true).
//
//   worldaudio/01-world-streaming (tier A sisa)      37 simbol
//   worldaudio/03-world-postfx-sprite (tier A sisa)  35 simbol
//   worldaudio/06-audio-vehicle (kelas L sisa)       21 simbol
//   worldaudio/08-audio-speech-... (tier A sisa)      6 simbol
//   worldaudio/09-audio-radio-stream-bank (bisa)     17 simbol
//   coremath/g05-cworld (LOS/misc tier A)            15 simbol
//   coremath/g01-noclass-am (langsung berat)          2 simbol
//   library2/04-nv-libs (Langsung sisa)               1 simbol
//   library2/10-fx-sisa                               0 simbol
//   total diklaim di file ini                       134 simbol
//   semuanya belum ter-cover & belum verified
//
// Dibuang dengan alasan: nv NvAPKSize/NvAPKClose (Langsung tapi
// sentinel divergen stub-vs-AAsset, ekspektasi gagal; preseden
// wave21 membuangnya) dan seluruh sisa nv Parsial/Tidak-bisa;
// FX 42 Load bersyarat probe file (prasyarat OS_FileOpen belum
// terbukti) + render/LoadTextures/LoadFxProject/Init parsial +
// 4 D0 abstrak tidak-bisa (FxInfoSelfLit/FreeUpParticle sudah
// diambil wave21, CreateInstance sudah ter-cover wave5);
// wa01 tier B/C, wa03 tier P, wa06 kelas P/T, wa08 tier B,
// wa09 parsial, g05 tier B/C, g01 parsial/tidak-bisa.
// NVEventPauseEvent: wave20 mengklaim mangled salah
// (_ZL18NVEventPauseEventv; ledger _ZL17NVEventPauseEventv)
// sehingga pair-nya gagal dan simbolnya tetap reversed; di
// sini diklaim+dipanggil dengan mangled ledger yang benar.
//
// Badan case kebanyakan BARU: draft .cpp proposal hanya
// mengklaim subset klasifikasinya sendiri (TODO/skeleton untuk
// sisa ini), jadi case ditulis terhadap badan source reversed
// + fixture/helper draft dan pola wave20/21. Tiap seksi di
// namespace w23_* sendiri; nama case w23_* unik terhadap file
// existing. BELUM TERBUKTI: belum di-build/dijalankan di
// perangkat; case yang lulus menaikkan tepat simbol daftarnya
// ke verified, tidak ada yang verified karena ditulis.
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
#include <csignal>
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
// Helper bersama wave23 (pola wave21_wa03 Side/G).
// ==================================================================
namespace w23 {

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

struct Side {
    dt::Ctx* c = nullptr;
    bool rev = false;
    template <typename T> T fn(const char* m) const {
        T f = rev ? c->rev<T>(m) : c->orig<T>(m);
        if (!f) c->check(false, m);
        return f;
    }
    uint8_t* sym(const char* m) const {
        return rev ? c->rev<uint8_t*>(m) : c->orig<uint8_t*>(m);
    }
};

// Identical-bytes statics pair (seed + compare).
struct G {
    uint8_t* o = nullptr;
    uint8_t* r = nullptr;
    size_t n = 0;
    uint8_t* side(bool rev) const { return rev ? r : o; }
};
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
// Compare with pointer lanes masked (offsets of 8-byte lanes).
void gcmpMask(dt::Ctx& c, G& g, const char* what,
              std::initializer_list<size_t> mask) {
    if (!g.o || !g.r) return;
    std::vector<uint8_t> x(g.o, g.o + g.n), y(g.r, g.r + g.n);
    for (size_t off : mask)
        if (off + 8 <= g.n) {
            std::memset(x.data() + off, 0, 8);
            std::memset(y.data() + off, 0, 8);
        }
    c.expectMem(x.data(), y.data(), g.n, what);
}
void cmpMask(dt::Ctx& c, const void* a, const void* b, size_t n,
             const char* what, std::initializer_list<size_t> mask) {
    std::vector<uint8_t> x((const uint8_t*)a, (const uint8_t*)a + n);
    std::vector<uint8_t> y((const uint8_t*)b, (const uint8_t*)b + n);
    for (size_t off : mask)
        if (off + 8 <= n) {
            std::memset(x.data() + off, 0, 8);
            std::memset(y.data() + off, 0, 8);
        }
    c.expectMem(x.data(), y.data(), n, what);
}

struct Vec3 { float x, y, z; };

} // namespace w23

// ---- library2/04-nv-libs sisa Langsung: NVEventPauseEvent -------
// CompactProtected + insert NV_EVENT_PAUSE; diamati lewat
// dequeue (GetNextEvent/InsertNewest = producer setup yang
// sudah ter-cover, tidak diklaim ulang di sini).
namespace w23_nv {
using namespace w23;
namespace {
struct Ev { int32_t type; uint8_t data[20]; };
static_assert(sizeof(Ev) == 0x18, "NVEvent");
Ev makeEv(int32_t type, int32_t a = 0) {
    Ev e{};
    e.type = type;
    std::memcpy(e.data, &a, 4);
    return e;
}
using GetNextFn = int32_t (*)(Ev*, int);
using InsertFn = void (*)(void*, void*);
void drainBoth(dt::Ctx& c, GetNextFn oNext, GetNextFn rNext,
               const char* what) {
    for (int guard = 0; guard < 600; ++guard) {
        Ev eo, er;
        std::memset(&eo, 0xa5, sizeof eo);
        std::memset(&er, 0xa5, sizeof er);
        int32_t ro = oNext(&eo, 0);
        int32_t rr = rNext(&er, 0);
        c.expectEq(ro, rr, what);
        c.expectMem(&eo, &er, sizeof eo, what);
        if (ro == 0) return;
    }
    c.check(false, "w23 nv drain guard");
}
} // namespace

DT_TEST(libnv, w23_nv_pause_event, "_ZL17NVEventPauseEventv") {
    using VoidFn = void (*)();
    VoidFn oPause, rPause;
    GetNextFn oNext, rNext;
    InsertFn oIns, rIns;
    if (!c.pair("_ZL17NVEventPauseEventv", oPause, rPause)) return;
    if (!c.pair("_Z19NVEventGetNextEventP7NVEventi", oNext, rNext))
        return;
    if (!c.pair("_ZL19NVEventInsertNewestP12NVEventQueueP7NVEvent",
                oIns, rIns))
        return;
    drainBoth(c, oNext, rNext, "pause: awal kosong");
    // Pause di queue kosong, lalu compact+insert di atas antrean
    // campuran protected (6..9) / non-protected.
    oPause(); rPause();
    drainBoth(c, oNext, rNext, "pause: kosong");
    for (int round = 0; round < 3; ++round) {
        Ev seed[3] = {makeEv(3, round), makeEv(6, 100 + round),
                      makeEv(5, 200 + round)};
        for (auto& e : seed) {
            Ev eo = e, er = e;
            oIns(&eo, nullptr);
            rIns(&er, nullptr);
        }
        oPause(); rPause();
        drainBoth(c, oNext, rNext, "pause: compact+insert");
    }
    oPause(); oPause(); rPause(); rPause();
    drainBoth(c, oNext, rNext, "pause: dobel");
}
} // namespace w23_nv

// ---- g01 sisa langsung: InitModelIndices + MatchAllModelStrings --
// Tabel nama MI persis dari source overlay (InitOverlay.cpp
// kIndices 116; FileLoaderOverlay.cpp kMatches 169 termasuk
// duplikat lamppost1/Money/trafficlight1). Simbol data MI_*
// di-resolve kedua sisi; satu saja gagal = check fail jujur.
namespace w23_g01 {
using namespace w23;
namespace {
const char* const kInitMI[] = {
    "MI_TRAFFICLIGHTS", "MI_TRAFFICLIGHTS_VERTICAL", "MI_TRAFFICLIGHTS_MIAMI", "MI_TRAFFICLIGHTS_VEGAS",
    "MI_TRAFFICLIGHTS_TWOVERTICAL", "MI_SINGLESTREETLIGHTS1", "MI_SINGLESTREETLIGHTS2", "MI_SINGLESTREETLIGHTS3",
    "MI_DOUBLESTREETLIGHTS", "MI_STREETLAMP1", "MI_STREETLAMP2", "MODELID_CRANE_1",
    "MODELID_CRANE_2", "MODELID_CRANE_3", "MODELID_CRANE_4", "MODELID_CRANE_5",
    "MODELID_CRANE_6", "MI_PARKINGMETER", "MI_PARKINGMETER2", "MI_MALLFAN",
    "MI_HOTELFAN_NIGHT", "MI_HOTELFAN_DAY", "MI_HOTROOMFAN", "MI_PHONEBOOTH1",
    "MI_WASTEBIN", "MI_BIN", "MI_POSTBOX1", "MI_NEWSSTAND",
    "MI_TRAFFICCONE", "MI_DUMP1", "MI_ROADWORKBARRIER1", "MI_ROADBLOCKFUCKEDCAR1",
    "MI_ROADBLOCKFUCKEDCAR2", "MI_BUSSIGN1", "MI_NOPARKINGSIGN1", "MI_PHONESIGN",
    "MI_FIRE_HYDRANT", "MI_COLLECTABLE1", "MI_MONEY", "MI_CARMINE",
    "MI_NAUTICALMINE", "MI_TELLY", "MI_BRIEFCASE", "MI_GLASS1",
    "MI_GLASS8", "MI_EXPLODINGBARREL", "MI_PICKUP_ADRENALINE", "MI_PICKUP_BODYARMOUR",
    "MI_PICKUP_INFO", "MI_PICKUP_HEALTH", "MI_PICKUP_PROPERTY", "MI_PICKUP_PROPERTY_FORSALE",
    "MI_PICKUP_BONUS", "MI_PICKUP_BRIBE", "MI_PICKUP_KILLFRENZY", "MI_PICKUP_CAMERA",
    "MI_PICKUP_PARACHUTE", "MI_PICKUP_REVENUE", "MI_PICKUP_SAVEGAME", "MI_PICKUP_CLOTHES",
    "MI_PICKUP_2P_KILLFRENZY", "MI_PICKUP_2P_COOP", "MI_BOLLARDLIGHT", "MI_PARACHUTE_BACKPACK",
    "MI_OYSTER", "MI_HORSESHOE", "MI_LAMPPOST1", "MI_MLAMPPOST",
    "MI_BARRIER1", "MI_LITTLEHA_POLICE", "MI_TELPOLE02", "MI_TRAFFICLIGHT01",
    "MI_PARKBENCH", "MI_LIGHTBEAM", "MI_AIRPORTRADAR", "MI_RCBOMB",
    "MI_BEACHBALL", "MI_SANDCASTLE1", "MI_SANDCASTLE2", "MI_JELLYFISH",
    "MI_JELLYFISH01", "MI_FISH1SINGLE", "MI_FISH1S", "MI_FISH2SINGLE",
    "MI_FISH2S", "MI_FISH3SINGLE", "MI_FISH3S", "MI_TURTLE",
    "MI_DOLPHIN", "MI_SHARK", "MI_SUBMARINE", "MI_ESCALATORSTEP",
    "MI_ESCALATORSTEP8", "MI_LOUNGE_WOOD_UP", "MI_LOUNGE_TOWEL_UP", "MI_LOUNGE_WOOD_DN",
    "MI_LOTION", "MI_BEACHTOWEL01", "MI_BEACHTOWEL02", "MI_BEACHTOWEL03",
    "MI_BEACHTOWEL04", "MI_BLIMP_NIGHT", "MI_BLIMP_DAY", "MI_YT_MAIN_BODY",
    "MI_YT_MAIN_BODY2", "MI_TRAFFICLIGHTS_3", "MI_TRAFFICLIGHTS_4", "MI_TRAFFICLIGHTS_5",
    "MI_TRAFFICLIGHTS_GAY", "MI_IMY_SHASH_WALL", "MI_HYDRAULICS", "MI_STEREO_UPGRADE",
    "MI_BASKETBALL", "MI_POOL_CUE_BALL", "MI_PUNCHBAG", "MI_IMY_GRAY_CRATE",
};
const char* const kMatchMI[] = {
    "MI_FIRE_HYDRANT", "MI_PHONESIGN", "MI_NOPARKINGSIGN1", "MI_BUSSIGN1",
    "MI_ROADWORKBARRIER1", "MI_ROADBLOCKFUCKEDCAR1", "MI_ROADBLOCKFUCKEDCAR2", "MI_DUMP1",
    "MI_TRAFFICCONE", "MI_NEWSSTAND", "MI_POSTBOX1", "MI_BIN",
    "MI_WASTEBIN", "MI_PHONEBOOTH1", "MI_PARKINGMETER", "MI_PARKINGMETER2",
    "MI_MALLFAN", "MI_HOTELFAN_NIGHT", "MI_HOTELFAN_DAY", "MI_HOTROOMFAN",
    "MI_TRAFFICLIGHTS", "MI_TRAFFICLIGHTS_VERTICAL", "MI_TRAFFICLIGHTS_MIAMI", "MI_TRAFFICLIGHTS_VEGAS",
    "MI_TRAFFICLIGHTS_TWOVERTICAL", "MI_SINGLESTREETLIGHTS1", "MI_SINGLESTREETLIGHTS2", "MI_SINGLESTREETLIGHTS3",
    "MI_DOUBLESTREETLIGHTS", "MI_STREETLAMP1", "MI_STREETLAMP2", "MODELID_CRANE_1",
    "MODELID_CRANE_2", "MODELID_CRANE_3", "MODELID_CRANE_4", "MODELID_CRANE_5",
    "MODELID_CRANE_6", "MI_COLLECTABLE1", "MI_MONEY", "MI_CARMINE",
    "MI_NAUTICALMINE", "MI_TELLY", "MI_BRIEFCASE", "MI_GLASS1",
    "MI_GLASS8", "MI_PICKUP_ADRENALINE", "MI_PICKUP_BODYARMOUR", "MI_PICKUP_INFO",
    "MI_PICKUP_HEALTH", "MI_PICKUP_BONUS", "MI_PICKUP_BRIBE", "MI_PICKUP_KILLFRENZY",
    "MI_PICKUP_CAMERA", "MI_PICKUP_PARACHUTE", "MI_PARACHUTE_BACKPACK", "MI_PICKUP_REVENUE",
    "MI_PICKUP_SAVEGAME", "MI_PICKUP_PROPERTY", "MI_PICKUP_PROPERTY_FORSALE", "MI_PICKUP_CLOTHES",
    "MI_PICKUP_2P_KILLFRENZY", "MI_PICKUP_2P_COOP", "MI_BOLLARDLIGHT", "MI_FENCE",
    "MI_FENCE2", "MI_BUOY", "MI_PARKTABLE", "MI_OYSTER",
    "MI_HORSESHOE", "MI_OFFROAD_WHEEL", "MI_NITRO_BOTTLE_SMALL", "MI_NITRO_BOTTLE_LARGE",
    "MI_NITRO_BOTTLE_DOUBLE", "MI_LAMPPOST1", "MI_VEG_PALM01", "MI_VEG_PALM02",
    "MI_VEG_PALM03", "MI_VEG_PALM04", "MI_VEG_PALM05", "MI_VEG_PALM06",
    "MI_VEG_PALM07", "MI_VEG_PALM08", "MI_MLAMPPOST", "MI_BARRIER1",
    "MI_LITTLEHA_POLICE", "MI_TELPOLE02", "MI_TRAFFICLIGHT01", "MI_PARKBENCH",
    "MI_MONEY", "MI_LIGHTBEAM", "MI_AIRPORTRADAR", "MI_RCBOMB",
    "MI_BEACHBALL", "MI_SANDCASTLE1", "MI_SANDCASTLE2", "MI_JELLYFISH",
    "MI_JELLYFISH01", "MI_FISH1SINGLE", "MI_FISH1S", "MI_FISH2SINGLE",
    "MI_FISH2S", "MI_FISH3SINGLE", "MI_FISH3S", "MI_TURTLE",
    "MI_DOLPHIN", "MI_SHARK", "MI_SUBMARINE", "MI_ESCALATORSTEP",
    "MI_ESCALATORSTEP8", "MI_LOUNGE_WOOD_UP", "MI_LOUNGE_TOWEL_UP", "MI_LOUNGE_WOOD_DN",
    "MI_LOTION", "MI_BEACHTOWEL01", "MI_BEACHTOWEL02", "MI_BEACHTOWEL03",
    "MI_BEACHTOWEL04", "MI_BLIMP_NIGHT", "MI_BLIMP_DAY", "MI_YT_MAIN_BODY",
    "MI_YT_MAIN_BODY2", "MI_SAMSITE", "MI_SAMSITE2", "MI_TRAINCROSSING",
    "MI_TRAINCROSSING1", "MI_MAGNOCRANE", "MI_CRANETROLLEY", "MI_QUARRYCRANE_ARM",
    "MI_OBJECTFORMAGNOCRANE1", "MI_OBJECTFORMAGNOCRANE2", "MI_OBJECTFORMAGNOCRANE3", "MI_OBJECTFORMAGNOCRANE4",
    "MI_OBJECTFORMAGNOCRANE5", "MI_OBJECTFORBUILDINGSITECRANE1", "MI_MAGNOCRANE_HOOK", "MI_HARVESTERBODYPART1",
    "MI_HARVESTERBODYPART2", "MI_HARVESTERBODYPART3", "MI_HARVESTERBODYPART4", "MI_GRASSHOUSE",
    "MI_GASSTATION", "MI_GRASSPLANT", "MI_CRANE_MAGNET", "MI_CRANE_HARNESS",
    "MI_QUARY_ROCK1", "MI_QUARY_ROCK2", "MI_QUARY_ROCK3", "MI_ATM",
    "MI_DEAD_TIED_COP", "MI_WINDSOCK", "MI_WRECKING_BALL", "MI_FREEFALL_BOMB",
    "MI_MINI_MAGNET", "MI_HANGING_CARCASS", "MI_WONG_DISH", "MI_GANG_DRINK",
    "MI_GANG_SMOKE", "MI_TRAFFICLIGHTS_3", "MI_TRAFFICLIGHTS_4", "MI_TRAFFICLIGHTS_5",
    "MI_TRAFFICLIGHTS_GAY", "MI_IMY_SHASH_WALL", "MI_FLARE", "MI_HYDRAULICS",
    "MI_STEREO_UPGRADE", "MI_BASKETBALL", "MI_POOL_CUE_BALL", "MI_PUNCHBAG",
    "MI_IMY_GRAY_CRATE",
};
const char* const kUniqMI[] = {
    "MI_AIRPORTRADAR", "MI_ATM", "MI_BARRIER1", "MI_BASKETBALL",
    "MI_BEACHBALL", "MI_BEACHTOWEL01", "MI_BEACHTOWEL02", "MI_BEACHTOWEL03",
    "MI_BEACHTOWEL04", "MI_BIN", "MI_BLIMP_DAY", "MI_BLIMP_NIGHT",
    "MI_BOLLARDLIGHT", "MI_BRIEFCASE", "MI_BUOY", "MI_BUSSIGN1",
    "MI_CARMINE", "MI_COLLECTABLE1", "MI_CRANETROLLEY", "MI_CRANE_HARNESS",
    "MI_CRANE_MAGNET", "MI_DEAD_TIED_COP", "MI_DOLPHIN", "MI_DOUBLESTREETLIGHTS",
    "MI_DUMP1", "MI_ESCALATORSTEP", "MI_ESCALATORSTEP8", "MI_EXPLODINGBARREL",
    "MI_FENCE", "MI_FENCE2", "MI_FIRE_HYDRANT", "MI_FISH1S",
    "MI_FISH1SINGLE", "MI_FISH2S", "MI_FISH2SINGLE", "MI_FISH3S",
    "MI_FISH3SINGLE", "MI_FLARE", "MI_FREEFALL_BOMB", "MI_GANG_DRINK",
    "MI_GANG_SMOKE", "MI_GASSTATION", "MI_GLASS1", "MI_GLASS8",
    "MI_GRASSHOUSE", "MI_GRASSPLANT", "MI_HANGING_CARCASS", "MI_HARVESTERBODYPART1",
    "MI_HARVESTERBODYPART2", "MI_HARVESTERBODYPART3", "MI_HARVESTERBODYPART4", "MI_HORSESHOE",
    "MI_HOTELFAN_DAY", "MI_HOTELFAN_NIGHT", "MI_HOTROOMFAN", "MI_HYDRAULICS",
    "MI_IMY_GRAY_CRATE", "MI_IMY_SHASH_WALL", "MI_JELLYFISH", "MI_JELLYFISH01",
    "MI_LAMPPOST1", "MI_LIGHTBEAM", "MI_LITTLEHA_POLICE", "MI_LOTION",
    "MI_LOUNGE_TOWEL_UP", "MI_LOUNGE_WOOD_DN", "MI_LOUNGE_WOOD_UP", "MI_MAGNOCRANE",
    "MI_MAGNOCRANE_HOOK", "MI_MALLFAN", "MI_MINI_MAGNET", "MI_MLAMPPOST",
    "MI_MONEY", "MI_NAUTICALMINE", "MI_NEWSSTAND", "MI_NITRO_BOTTLE_DOUBLE",
    "MI_NITRO_BOTTLE_LARGE", "MI_NITRO_BOTTLE_SMALL", "MI_NOPARKINGSIGN1", "MI_OBJECTFORBUILDINGSITECRANE1",
    "MI_OBJECTFORMAGNOCRANE1", "MI_OBJECTFORMAGNOCRANE2", "MI_OBJECTFORMAGNOCRANE3", "MI_OBJECTFORMAGNOCRANE4",
    "MI_OBJECTFORMAGNOCRANE5", "MI_OFFROAD_WHEEL", "MI_OYSTER", "MI_PARACHUTE_BACKPACK",
    "MI_PARKBENCH", "MI_PARKINGMETER", "MI_PARKINGMETER2", "MI_PARKTABLE",
    "MI_PHONEBOOTH1", "MI_PHONESIGN", "MI_PICKUP_2P_COOP", "MI_PICKUP_2P_KILLFRENZY",
    "MI_PICKUP_ADRENALINE", "MI_PICKUP_BODYARMOUR", "MI_PICKUP_BONUS", "MI_PICKUP_BRIBE",
    "MI_PICKUP_CAMERA", "MI_PICKUP_CLOTHES", "MI_PICKUP_HEALTH", "MI_PICKUP_INFO",
    "MI_PICKUP_KILLFRENZY", "MI_PICKUP_PARACHUTE", "MI_PICKUP_PROPERTY", "MI_PICKUP_PROPERTY_FORSALE",
    "MI_PICKUP_REVENUE", "MI_PICKUP_SAVEGAME", "MI_POOL_CUE_BALL", "MI_POSTBOX1",
    "MI_PUNCHBAG", "MI_QUARRYCRANE_ARM", "MI_QUARY_ROCK1", "MI_QUARY_ROCK2",
    "MI_QUARY_ROCK3", "MI_RCBOMB", "MI_ROADBLOCKFUCKEDCAR1", "MI_ROADBLOCKFUCKEDCAR2",
    "MI_ROADWORKBARRIER1", "MI_SAMSITE", "MI_SAMSITE2", "MI_SANDCASTLE1",
    "MI_SANDCASTLE2", "MI_SHARK", "MI_SINGLESTREETLIGHTS1", "MI_SINGLESTREETLIGHTS2",
    "MI_SINGLESTREETLIGHTS3", "MI_STEREO_UPGRADE", "MI_STREETLAMP1", "MI_STREETLAMP2",
    "MI_SUBMARINE", "MI_TELLY", "MI_TELPOLE02", "MI_TRAFFICCONE",
    "MI_TRAFFICLIGHT01", "MI_TRAFFICLIGHTS", "MI_TRAFFICLIGHTS_3", "MI_TRAFFICLIGHTS_4",
    "MI_TRAFFICLIGHTS_5", "MI_TRAFFICLIGHTS_GAY", "MI_TRAFFICLIGHTS_MIAMI", "MI_TRAFFICLIGHTS_TWOVERTICAL",
    "MI_TRAFFICLIGHTS_VEGAS", "MI_TRAFFICLIGHTS_VERTICAL", "MI_TRAINCROSSING", "MI_TRAINCROSSING1",
    "MI_TURTLE", "MI_VEG_PALM01", "MI_VEG_PALM02", "MI_VEG_PALM03",
    "MI_VEG_PALM04", "MI_VEG_PALM05", "MI_VEG_PALM06", "MI_VEG_PALM07",
    "MI_VEG_PALM08", "MI_WASTEBIN", "MI_WINDSOCK", "MI_WONG_DISH",
    "MI_WRECKING_BALL", "MI_YT_MAIN_BODY", "MI_YT_MAIN_BODY2", "MODELID_CRANE_1",
    "MODELID_CRANE_2", "MODELID_CRANE_3", "MODELID_CRANE_4", "MODELID_CRANE_5",
    "MODELID_CRANE_6",
};
struct MISym { uint16_t* o; uint16_t* r; };
bool resolveMI(dt::Ctx& c, std::vector<MISym>& out) {
    out.clear();
    for (const char* n : kUniqMI) {
        auto* o = c.orig<uint16_t*>(n);
        auto* r = c.rev<uint16_t*>(n);
        if (!o || !r) { c.check(false, n); return false; }
        out.push_back({o, r});
    }
    return true;
}
int miIndex(const char* n) {
    for (size_t i = 0; i < sizeof(kUniqMI)/sizeof(kUniqMI[0]); ++i)
        if (!std::strcmp(kUniqMI[i], n)) return (int)i;
    return -1;
}
void seedMI(std::vector<MISym>& v, uint16_t base) {
    for (size_t i = 0; i < v.size(); ++i) {
        *v[i].o = (uint16_t)(base + i);
        *v[i].r = (uint16_t)(base + i);
    }
}
std::vector<uint16_t> snapMI(std::vector<MISym>& v, bool rev) {
    std::vector<uint16_t> s;
    for (auto& m : v) s.push_back(rev ? *m.r : *m.o);
    return s;
}
uint32_t upperKey(const char* s) {
    // CKeyGen::GetUppercaseKey replica (CRC-32 reflected, seed
    // ~0, no final xor; preseden test_models_misc keyGen).
    uint32_t key = 0xFFFFFFFFu;
    while (*s) {
        uint8_t ch = static_cast<uint8_t>(*s++);
        if (ch >= 'a' && ch <= 'z') ch = (uint8_t)(ch - 'a' + 'A');
        uint32_t crc = (key ^ ch) & 0xFF;
        for (int i = 0; i < 8; ++i)
            crc = (crc & 1) ? (crc >> 1) ^ 0xEDB88320u : crc >> 1;
        key = crc ^ (key >> 8);
    }
    return key;
}
} // namespace

DT_TEST(coremath, w23_g01_init_model_indices,
        "_Z16InitModelIndicesv") {
    using Fn = void (*)();
    Fn o, r;
    if (!c.pair("_Z16InitModelIndicesv", o, r)) return;
    std::vector<MISym> v;
    if (!resolveMI(c, v)) return;
    seedMI(v, 0x1000);
    o();
    auto so = snapMI(v, false);
    seedMI(v, 0x1000);
    r();
    auto sr = snapMI(v, true);
    c.check(so == sr, "InitModelIndices MI snapshot");
    for (const char* n : kInitMI) {
        int i = miIndex(n);
        c.expectEq<int>(so[i], 0xFFFF, n);
        c.expectEq<int>(sr[i], 0xFFFF, n);
    }
    // MI di luar daftar init harus tetap sentinel.
    for (size_t i = 0; i < v.size(); ++i) {
        bool inInit = false;
        for (const char* n : kInitMI)
            if (!std::strcmp(n, kUniqMI[i])) inInit = true;
        if (!inInit)
            c.expectEq<int>(so[i], 0x1000 + (int)i, kUniqMI[i]);
    }
}

DT_TEST(coremath, w23_g01_match_all_model_strings,
        "_Z20MatchAllModelStringsv") {
    using Fn = void (*)();
    Fn o, r;
    if (!c.pair("_Z20MatchAllModelStringsv", o, r)) return;
    std::vector<MISym> v;
    if (!resolveMI(c, v)) return;
    void** ptrsO = c.orig<void**>("_ZN10CModelInfo16ms_modelInfoPtrsE");
    void** ptrsR = c.rev<void**>("_ZN10CModelInfo16ms_modelInfoPtrsE");
    int32_t* curO = c.orig<int32_t*>("_ZN10CModelInfo23ms_lastPositionSearchedE");
    int32_t* curR = c.rev<int32_t*>("_ZN10CModelInfo23ms_lastPositionSearchedE");
    if (!ptrsO || !ptrsR || !curO || !curR) {
        c.check(false, "ms_modelInfoPtrs/cursor resolve");
        return;
    }
    // Fake modelInfo: hashKey +0x08 (preseden test_models_misc).
    alignas(16) static uint8_t fakeO[8][0x60], fakeR[8][0x60];
    const struct { int slot; const char* name; } hits[] = {
        {123, "lamppost1"}, {456, "Money"}, {789, "trafficlight1"},
        {1000, "fire_hydrant"}, {1500, "CJ_TRAFFIC_LIGHT3"},
        {2000, "grassplant"}, {2500, "bomb"}, {3000, "jellyfish01"},
    };
    auto seedPtrs = [&](bool withHits) {
        for (int i = 0; i < 20000; ++i) { ptrsO[i] = nullptr; ptrsR[i] = nullptr; }
        if (withHits) {
            for (size_t k = 0; k < 8; ++k) {
                std::memset(fakeO[k], 0, 0x60);
                std::memset(fakeR[k], 0, 0x60);
                put<uint32_t>(fakeO[k], 0x08, upperKey(hits[k].name));
                put<uint32_t>(fakeR[k], 0x08, upperKey(hits[k].name));
                ptrsO[hits[k].slot] = fakeO[k];
                ptrsR[hits[k].slot] = fakeR[k];
            }
        }
    };
    // (1) semua miss: 169 MI match-list ditulis 0.
    seedPtrs(false);
    seedMI(v, 0x2000); *curO = 0; *curR = 0;
    o();
    auto so = snapMI(v, false);
    int32_t curAfterO = *curO;
    seedMI(v, 0x2000); *curO = 0; *curR = 0;
    r();
    auto sr = snapMI(v, true);
    c.check(so == sr, "MatchAll miss snapshot");
    c.expectEq<int32_t>(curAfterO, *curR, "MatchAll miss cursor");
    for (const char* n : kMatchMI)
        c.expectEq<int>(so[miIndex(n)], 0, n);
    // (2) hit termasuk nama duplikat: MI tertimpa indeks slot.
    seedPtrs(true);
    seedMI(v, 0x2000); *curO = 0; *curR = 0;
    o();
    so = snapMI(v, false);
    curAfterO = *curO;
    seedMI(v, 0x2000); *curO = 0; *curR = 0;
    r();
    sr = snapMI(v, true);
    c.check(so == sr, "MatchAll hit snapshot");
    c.expectEq<int32_t>(curAfterO, *curR, "MatchAll hit cursor");
    c.expectEq<int>(so[miIndex("MI_SINGLESTREETLIGHTS1")], 123, "lamppost1 a");
    c.expectEq<int>(so[miIndex("MI_LAMPPOST1")], 123, "lamppost1 b");
    c.expectEq<int>(so[miIndex("MI_MONEY")], 456, "Money dup");
    c.expectEq<int>(so[miIndex("MI_TRAFFICLIGHTS")], 789, "trafficlight1 a");
    c.expectEq<int>(so[miIndex("MI_TRAFFICLIGHT01")], 789, "trafficlight1 b");
    c.expectEq<int>(so[miIndex("MI_FIRE_HYDRANT")], 1000, "fire_hydrant");
    c.expectEq<int>(so[miIndex("MI_FREEFALL_BOMB")], 2500, "bomb");
}
} // namespace w23_g01

// ---- wa08 tier A sisa: speech context/voice/conversation --------
// Statik speech dua salinan (orig + rev_) di-seed identik;
// tabel lookup extern bersama orig untuk kedua sisi; CTimer
// shared di-set sebelum tiap sisi; rand di-reseed per sisi.
namespace w23_wa08 {
using namespace w23;
namespace {
struct SpeechSeed {
    G slots, phrase, nextSlot, conv, convLen, ped1, ped2, slot1,
        slot2, playerPed, pedHappening, playerHappening,
        allDisabled, playerSpeaking, forceAudible, moodTime,
        nextPlay;
    std::string h[17];
    bool init(dt::Ctx& c, const Side& o, const Side& r) {
        const char* cls = "CAEPedSpeechAudioEntity";
        return gpairStat(c, o, r, cls, "s_PedSpeechSlots", 6 * 0x28, slots, h[0]) &&
               gpairStat(c, o, r, cls, "s_PhraseMemory", 150 * 4, phrase, h[1]) &&
               gpairStat(c, o, r, cls, "s_NextSpeechSlot", 2, nextSlot, h[2]) &&
               gpairStat(c, o, r, cls, "s_Conversation", 16, conv, h[3]) &&
               gpairStat(c, o, r, cls, "s_ConversationLength", 2, convLen, h[4]) &&
               gpairStat(c, o, r, cls, "s_pConversationPed1", 8, ped1, h[5]) &&
               gpairStat(c, o, r, cls, "s_pConversationPed2", 8, ped2, h[6]) &&
               gpairStat(c, o, r, cls, "s_pConversationPedSlot1", 2, slot1, h[7]) &&
               gpairStat(c, o, r, cls, "s_pConversationPedSlot2", 2, slot2, h[8]) &&
               gpairStat(c, o, r, cls, "s_pPlayerConversationPed", 8, playerPed, h[9]) &&
               gpairStat(c, o, r, cls, "s_bPedConversationHappening", 1, pedHappening, h[10]) &&
               gpairStat(c, o, r, cls, "s_bPlayerConversationHappening", 1, playerHappening, h[11]) &&
               gpairStat(c, o, r, cls, "s_bAllSpeechDisabled", 1, allDisabled, h[12]) &&
               gpairStat(c, o, r, cls, "s_bAPlayerSpeaking", 1, playerSpeaking, h[13]) &&
               gpairStat(c, o, r, cls, "s_bForceAudible", 1, forceAudible, h[14]) &&
               gpairStat(c, o, r, cls, "s_nCJMoodOverrideTime", 4, moodTime, h[15]) &&
               gpair(c, o, r, "gGlobalSpeechContextNextPlayTime",
                     360 * 4, nextPlay);
    }
    void seed() {
        gseed(slots, 11); gseed(phrase, 12); gseed(conv, 13);
        gseed(nextPlay, 14);
        gput<int16_t>(nextSlot, 0, 0);
        gput<int16_t>(convLen, 0, 7);
        gput<void*>(ped1, 0, nullptr);
        gput<void*>(ped2, 0, nullptr);
        gput<int16_t>(slot1, 0, -1);
        gput<int16_t>(slot2, 0, -1);
        gput<void*>(playerPed, 0, nullptr);
        gput<uint8_t>(pedHappening, 0, 0);
        gput<uint8_t>(playerHappening, 0, 0);
        gput<uint8_t>(allDisabled, 0, 1);
        gput<uint8_t>(playerSpeaking, 0, 1);
        gput<uint8_t>(forceAudible, 0, 1);
        gput<uint32_t>(moodTime, 0, 0x12345678u);
        // Slot InUse: pola campuran bebas/terpakai.
        const int16_t inUse[6] = {0, 4, 0, 5, 0, 4};
        for (int i = 0; i < 6; ++i) {
            put<int16_t>(slots.o, i * 0x28, inUse[i]);
            put<int16_t>(slots.r, i * 0x28, inUse[i]);
            put<void*>(slots.o, i * 0x28 + 0x08, nullptr);
            put<void*>(slots.r, i * 0x28 + 0x08, nullptr);
            put<void*>(slots.o, i * 0x28 + 0x10, nullptr);
            put<void*>(slots.r, i * 0x28 + 0x10, nullptr);
        }
    }
    void cmp(dt::Ctx& c, const char* what) {
        gcmp(c, slots, what); gcmp(c, phrase, what);
        gcmp(c, nextSlot, what); gcmp(c, conv, what);
        gcmp(c, convLen, what); gcmp(c, ped1, what);
        gcmp(c, ped2, what); gcmp(c, slot1, what);
        gcmp(c, slot2, what); gcmp(c, playerPed, what);
        gcmp(c, pedHappening, what); gcmp(c, playerHappening, what);
        gcmp(c, allDisabled, what); gcmp(c, playerSpeaking, what);
        gcmp(c, forceAudible, what); gcmp(c, moodTime, what);
        gcmp(c, nextPlay, what);
    }
};
alignas(16) uint8_t g_entO[0x130], g_entR[0x130];
alignas(16) uint8_t g_pedA[0x800], g_pedB[0x800];
void seedEnt(uint8_t* e, int16_t pedType, int16_t voice,
             int16_t female) {
    fillPat(e, 0x130, 21);
    put<int16_t>(e, 0xBA, pedType);   // m_PedType
    put<int16_t>(e, 0xBC, voice);     // m_VoiceID
    put<int16_t>(e, 0xBE, female);    // m_bFemale
    put<int16_t>(e, 0xD0, -7);        // m_SoundID
    put<int16_t>(e, 0xD2, -9);        // m_BankID
    for (int i = 0; i < 19; ++i)
        put<uint32_t>(e, 0xE0 + 4 * i, 5000u + i);
}
bool setTimer(dt::Ctx& c, uint32_t ms) {
    uint32_t* t = c.orig<uint32_t*>(
        "_ZN6CTimer22m_snTimeInMillisecondsE");
    if (!t) { c.check(false, "CTimer ms"); return false; }
    *t = ms;
    return true;
}
} // namespace

DT_TEST(audio_w08, w23_wa08_speech_lookup,
        "_ZN23CAEPedSpeechAudioEntity8GetVoiceEPcs",
        "_ZN23CAEPedSpeechAudioEntity18GetSoundAndBankIDsEsPs",
        "_ZN23CAEPedSpeechAudioEntity15SetNextPlayTimeEs") {
    Side o{&c, false}, r{&c, true};
    SpeechSeed ss;
    if (!ss.init(c, o, r)) return;
    using GetVoiceFn = int16_t (*)(char*, int16_t);
    using GetSoundFn = int16_t (*)(void*, int16_t, int16_t*);
    using SetNextFn = void (*)(void*, int16_t);
    // GetVoice: nama hit dibaca dari tabel orig bersama.
    const char* tables[5] = {"gGenSpeechVoiceLookup",
        "gEmgSpeechVoiceLookup", "gPlySpeechVoiceLookup",
        "gGngSpeechVoiceLookup", "gGfdSpeechVoiceLookup"};
    const int counts[5] = {209, 46, 20, 52, 18};
    for (int type = -1; type <= 6; ++type) {
        char name[32];
        std::snprintf(name, sizeof name, "no_such_voice_%d", type);
        int16_t vo = o.fn<GetVoiceFn>(
            "_ZN23CAEPedSpeechAudioEntity8GetVoiceEPcs")(name, (int16_t)type);
        int16_t vr = r.fn<GetVoiceFn>(
            "_ZN23CAEPedSpeechAudioEntity8GetVoiceEPcs")(name, (int16_t)type);
        c.expectEq<int>(vo, vr, "GetVoice miss");
        if (type < 0 || type > 4) continue;
        const char* tab = c.orig<const char*>(tables[type]);
        if (!tab) { c.check(false, tables[type]); continue; }
        for (int idx : {0, 1, counts[type] / 2, counts[type] - 1}) {
            char hit[24];
            std::memcpy(hit, tab + idx * 20, 20);
            hit[20] = 0;
            int16_t ho = o.fn<GetVoiceFn>(
                "_ZN23CAEPedSpeechAudioEntity8GetVoiceEPcs")(hit, (int16_t)type);
            int16_t hr = r.fn<GetVoiceFn>(
                "_ZN23CAEPedSpeechAudioEntity8GetVoiceEPcs")(hit, (int16_t)type);
            c.expectEq<int>(ho, hr, "GetVoice hit");
        }
    }
    // GetSoundAndBankIDs + SetNextPlayTime: sweep ctx x pedType
    // (tipe 2 PLAYER dilewati: GetCurrentCJMood butuh player
    // hidup; tipe lain + pain + invalid penuh).
    const int16_t ctxs[] = {-1, 0, 1, 13, 45, 100, 161, 200, 300,
                            337, 340, 345, 358, 359, 360, 1000};
    for (int16_t pedType : {(int16_t)0, (int16_t)1, (int16_t)3,
                            (int16_t)4, (int16_t)5, (int16_t)6,
                            (int16_t)-1}) {
        for (int16_t voice : {(int16_t)0, (int16_t)1, (int16_t)5}) {
            for (int16_t ctx : ctxs) {
                int16_t specO = -777, specR = -777;
                ss.seed();
                seedEnt(g_entO, pedType, voice, voice & 1);
                if (!setTimer(c, 100000)) return;
                std::srand(0xBEEF);
                int16_t retO = o.fn<GetSoundFn>(
                    "_ZN23CAEPedSpeechAudioEntity18GetSoundAndBankIDsEsPs")(
                    g_entO, ctx, &specO);
                o.fn<SetNextFn>(
                    "_ZN23CAEPedSpeechAudioEntity15SetNextPlayTimeEs")(
                    g_entO, ctx);
                // Snapshot orig statik+entity, reseed, rev.
                std::vector<uint8_t> entSnap(g_entO, g_entO + 0x130);
                std::vector<uint8_t> phraseSnap(ss.phrase.o,
                                                ss.phrase.o + ss.phrase.n);
                std::vector<uint8_t> nextSnap(ss.nextPlay.o,
                                              ss.nextPlay.o + ss.nextPlay.n);
                ss.seed();
                seedEnt(g_entR, pedType, voice, voice & 1);
                if (!setTimer(c, 100000)) return;
                std::srand(0xBEEF);
                int16_t retR = r.fn<GetSoundFn>(
                    "_ZN23CAEPedSpeechAudioEntity18GetSoundAndBankIDsEsPs")(
                    g_entR, ctx, &specR);
                r.fn<SetNextFn>(
                    "_ZN23CAEPedSpeechAudioEntity15SetNextPlayTimeEs")(
                    g_entR, ctx);
                c.expectEq<int>(retO, retR, "GetSoundAndBankIDs ret");
                c.expectEq<int>(specO, specR, "GetSoundAndBankIDs specific");
                c.expectMem(entSnap.data(), g_entR, 0x130,
                            "speech entity after lookup");
                c.expectMem(phraseSnap.data(), ss.phrase.r,
                            ss.phrase.n, "phrase memory");
                c.expectMem(nextSnap.data(), ss.nextPlay.r,
                            ss.nextPlay.n, "next play times");
            }
        }
    }
}

DT_TEST(audio_w08, w23_wa08_speech_context,
        "_ZN23CAEPedSpeechAudioEntity28CanWePlayGlobalSpeechContextEs",
        "_ZN23CAEPedSpeechAudioEntity17SetUpConversationEv") {
    Side o{&c, false}, r{&c, true};
    SpeechSeed ss;
    if (!ss.init(c, o, r)) return;
    using CanFn = int16_t (*)(void*, int16_t);
    using SetupFn = void (*)();
    // Fake ped: pedType +0x720, speech entity tertanam +0x340.
    auto seedPeds = [&](int32_t typeA, int32_t typeB) {
        std::memset(g_pedA, 0, sizeof g_pedA);
        std::memset(g_pedB, 0, sizeof g_pedB);
        put<int32_t>(g_pedA, 0x720, typeA);
        put<int32_t>(g_pedB, 0x720, typeB);
    };
    struct Var { int mode; int16_t ctx; uint32_t now; int16_t nextSlot; };
    const Var vars[] = {
        {0, 100, 100000, 0}, {0, 100, 0, 0}, {0, 345, 100000, 2},
        {0, 345, 0, 2}, {0, 360, 100000, 0}, {0, -1, 100000, 0},
        {1, 100, 100000, 0}, {1, 13, 100000, 0}, {1, 345, 100000, 0},
        {2, 100, 100000, 0}, {2, 126, 100000, 0},
        {3, 100, 100000, 0}, {3, 15, 100000, 0},
    };
    for (const Var& v : vars) {
        auto runSide = [&](const Side& s) {
            ss.seed();
            seedPeds(5, 22);
            gput<int16_t>(ss.nextSlot, 0, v.nextSlot);
            // nextPlay semua jauh di masa lalu / depan per now.
            for (int i = 0; i < 360; ++i) {
                put<uint32_t>(ss.nextPlay.o, 4 * i, 50000u);
                put<uint32_t>(ss.nextPlay.r, 4 * i, 50000u);
            }
            void* ent = g_pedA + 0x340;
            if (v.mode == 1 || v.mode == 2) {
                gput<uint8_t>(ss.pedHappening, 0, 1);
                gput<void*>(ss.ped1, 0, g_pedA);
                gput<void*>(ss.ped2, 0, g_pedB);
                gput<int16_t>(ss.slot1, 0, 1);
                gput<int16_t>(ss.slot2, 0, 5);
                if (v.mode == 2) ent = g_pedB + 0x340;
            } else if (v.mode == 3) {
                gput<uint8_t>(ss.playerHappening, 0, 1);
                gput<void*>(ss.playerPed, 0, g_pedA);
                gput<int16_t>(ss.slot1, 0, 1);
            }
            seedEnt(static_cast<uint8_t*>(ent), 0, 0, 0);
            if (!setTimer(c, v.now)) return (int16_t)-99;
            return s.fn<CanFn>(
                "_ZN23CAEPedSpeechAudioEntity28CanWePlayGlobalSpeechContextEs")(
                ent, v.ctx);
        };
        int16_t retO = runSide(o);
        std::vector<uint8_t> slotSnap(ss.slots.o, ss.slots.o + ss.slots.n);
        int16_t nextO = get<int16_t>(ss.nextSlot.o, 0);
        int16_t retR = runSide(r);
        c.expectEq<int>(retO, retR, "CanWePlayGlobalSpeechContext");
        c.expectMem(slotSnap.data(), ss.slots.r, ss.slots.n,
                    "speech slots after CanWePlay");
        c.expectEq<int>(nextO, get<int16_t>(ss.nextSlot.r, 0),
                        "next speech slot");
    }
    // SetUpConversation: sweep seed rand x tipe ped (female 5/22).
    for (int32_t typeA : {0, 5, 22, 8}) {
        for (int32_t typeB : {5, 0}) {
            for (unsigned seed = 1; seed <= 24; ++seed) {
                ss.seed();
                seedPeds(typeA, typeB);
                gput<void*>(ss.ped1, 0, g_pedA);
                gput<void*>(ss.ped2, 0, g_pedB);
                std::srand(seed);
                o.fn<SetupFn>(
                    "_ZN23CAEPedSpeechAudioEntity17SetUpConversationEv")();
                std::vector<uint8_t> convSnap(ss.conv.o, ss.conv.o + 16);
                int16_t lenO = get<int16_t>(ss.convLen.o, 0);
                ss.seed();
                seedPeds(typeA, typeB);
                gput<void*>(ss.ped1, 0, g_pedA);
                gput<void*>(ss.ped2, 0, g_pedB);
                std::srand(seed);
                r.fn<SetupFn>(
                    "_ZN23CAEPedSpeechAudioEntity17SetUpConversationEv")();
                c.expectMem(convSnap.data(), ss.conv.r, 16,
                            "conversation lines");
                c.expectEq<int>(lenO, get<int16_t>(ss.convLen.r, 0),
                                "conversation length");
            }
        }
    }
}

DT_TEST(audio_w08, w23_wa08_speech_static_init,
        "_ZN23CAEPedSpeechAudioEntity16StaticInitialiseEv") {
    Side o{&c, false}, r{&c, true};
    SpeechSeed ss;
    if (!ss.init(c, o, r)) return;
    using Fn = void (*)();
    ss.seed();
    if (!setTimer(c, 777000)) return;
    std::srand(0xF00D);
    o.fn<Fn>("_ZN23CAEPedSpeechAudioEntity16StaticInitialiseEv")();
    // Snapshot semua statik orig.
    struct Snap { G* g; std::vector<uint8_t> bytes; };
    std::vector<Snap> snaps;
    G* gs[] = {&ss.slots, &ss.phrase, &ss.nextSlot, &ss.conv,
               &ss.convLen, &ss.ped1, &ss.ped2, &ss.slot1, &ss.slot2,
               &ss.playerPed, &ss.pedHappening, &ss.playerHappening,
               &ss.allDisabled, &ss.playerSpeaking, &ss.forceAudible,
               &ss.moodTime, &ss.nextPlay};
    for (G* g : gs)
        snaps.push_back({g, std::vector<uint8_t>(g->o, g->o + g->n)});
    ss.seed();
    if (!setTimer(c, 777000)) return;
    std::srand(0xF00D);
    r.fn<Fn>("_ZN23CAEPedSpeechAudioEntity16StaticInitialiseEv")();
    for (auto& sn : snaps)
        c.expectMem(sn.bytes.data(), sn.g->r, sn.g->n,
                    "StaticInitialise statics");
}
} // namespace w23_wa08

// ---- wa09 bisa sisa: radio queue/choose/init, decoder file,
// track loader DAT, channel/thread init+wait. Fixture file
// sintetis di external-files-dir APK tes (pola draft wa09);
// cache /sdcard/GTASA tidak disentuh.
namespace w23_wa09 {
using namespace w23;
namespace {
constexpr const char* kFixDir =
    "/sdcard/Android/data/com.evilnathan.gtasareversed.test/files/"
    "dt_audio_fix";
bool writeFile(const char* path, const void* data, size_t n) {
    std::FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    bool ok = std::fwrite(data, 1, n, f) == n;
    std::fclose(f);
    return ok;
}
void mkdirs() {
    char buf[512];
    std::snprintf(buf, sizeof buf, "%s", kFixDir);
    for (char* p = buf + 1; *p; ++p)
        if (*p == '/') { *p = 0; ::mkdir(buf, 0777); *p = '/'; }
    ::mkdir(buf, 0777);
    const char* subs[] = {"AUDIO", "AUDIO/CONFIG", "AUDIO/STREAMS",
                          "AUDIO/SFX"};
    for (const char* s : subs) {
        char sub[512];
        std::snprintf(sub, sizeof sub, "%s/%s", kFixDir, s);
        ::mkdir(sub, 0777);
    }
}
// Radio history statics (dua salinan).
struct RadioSeed {
    G music, ident, advert, dj, pending, pendingIdx;
    std::string h[6];
    bool init(dt::Ctx& c, const Side& o, const Side& r) {
        const char* cls = "CAERadioTrackManager";
        return gpairStat(c, o, r, cls, "m_nMusicTrackIndexHistory",
                         14 * 20, music, h[0]) &&
               gpairStat(c, o, r, cls, "m_nIdentIndexHistory",
                         14 * 8 * 4, ident, h[1]) &&
               gpairStat(c, o, r, cls, "m_nAdvertIndexHistory",
                         14 * 40 * 4, advert, h[2]) &&
               gpairStat(c, o, r, cls, "m_nDJBanterIndexHistory",
                         14 * 15 * 4, dj, h[3]) &&
               gpairStat(c, o, r, cls, "m_nSpecialDJBanterPending",
                         4, pending, h[4]) &&
               gpairStat(c, o, r, cls, "m_nSpecialDJBanterIndex",
                         4, pendingIdx, h[5]);
    }
    void seed(int variant) {
        auto fill8 = [&](G& g, int mod) {
            for (size_t i = 0; i < g.n; ++i) {
                int8_t v = variant == 0
                    ? (int8_t)-1
                    : (int8_t)((i * 7 + variant * 3) % mod - 1);
                g.o[i] = g.r[i] = (uint8_t)v;
            }
        };
        auto fill32 = [&](G& g, int mod) {
            for (size_t i = 0; i < g.n / 4; ++i) {
                int32_t v = variant == 0
                    ? -1
                    : (int32_t)((i * 37 + variant * 101) % mod - 1);
                put<int32_t>(g.o, i * 4, v);
                put<int32_t>(g.r, i * 4, v);
            }
        };
        fill8(music, 31);
        fill32(ident, 2000);
        fill32(advert, 2000);
        fill32(dj, 2000);
        gput<int32_t>(pending, 0, variant == 0 ? 3 : 1);
        gput<int32_t>(pendingIdx, 0, 0);
    }
    void cmp(dt::Ctx& c, const char* what) {
        gcmp(c, music, what); gcmp(c, ident, what);
        gcmp(c, advert, what); gcmp(c, dj, what);
        gcmp(c, pending, what); gcmp(c, pendingIdx, what);
    }
};
alignas(16) uint8_t g_radioO[0x370], g_radioR[0x370];
void seedRadioObj(uint8_t* obj, int variant) {
    fillPat(obj, 0x370, 31 + variant);
    for (int i = 0; i < 14; ++i)
        obj[0x08 + i] = (uint8_t)(variant + i);
}
} // namespace

DT_TEST(audio, w23_wa09_radio_queue,
        "_ZN20CAERadioTrackManager27ChooseDJBanterIndexFromListEaPA2_i",
        "_ZN20CAERadioTrackManager23QueueUpTracksForStationEaPaaP14tRadioSettings",
        "_ZN20CAERadioTrackManager10InitialiseEi") {
    Side o{&c, false}, r{&c, true};
    RadioSeed rs;
    if (!rs.init(c, o, r)) return;
    using ChooseDJFn = int32_t (*)(void*, int8_t, int32_t (*)[2]);
    using QueueFn = uint8_t (*)(void*, int8_t, int8_t*, int8_t, void*);
    using InitFn = uint8_t (*)(void*, int32_t);
    // ChooseDJBanterIndexFromList: list fabrikasi.
    int32_t list[14][2];
    for (int variant = 0; variant < 5; ++variant) {
        for (int st = 0; st < 14; ++st) {
            switch (variant) {
            case 0: list[st][0] = 100 + st * 40; list[st][1] = list[st][0] + 25; break;
            case 1: list[st][0] = 0x782; list[st][1] = 0x790; break;
            case 2: list[st][0] = 500; list[st][1] = 490; break;
            case 3: list[st][0] = 0x350; list[st][1] = 0x350; break;
            default: list[st][0] = 0x6DA; list[st][1] = 0x6DA + 30; break;
            }
        }
        for (int8_t st = 0; st <= 12; ++st) {
            rs.seed(variant & 1);
            seedRadioObj(g_radioO, variant);
            seedRadioObj(g_radioR, variant);
            std::srand(0xD100 + variant * 17 + st);
            int32_t vo = o.fn<ChooseDJFn>(
                "_ZN20CAERadioTrackManager27ChooseDJBanterIndexFromListEaPA2_i")(
                g_radioO, st, list);
            std::srand(0xD100 + variant * 17 + st);
            int32_t vr = r.fn<ChooseDJFn>(
                "_ZN20CAERadioTrackManager27ChooseDJBanterIndexFromListEaPA2_i")(
                g_radioR, st, list);
            c.expectEq(vo, vr, "ChooseDJBanterIndexFromList");
            rs.cmp(c, "radio history after ChooseDJ");
        }
    }
    // QueueUpTracksForStation: station x trackType x index.
    alignas(16) uint8_t setO[0x3C], setR[0x3C];
    for (int variant = 0; variant < 2; ++variant) {
        for (int8_t st = 0; st <= 12; ++st) {
            for (int8_t type = -1; type <= 6; ++type) {
                for (int8_t idx0 : {(int8_t)0, (int8_t)2}) {
                    rs.seed(variant);
                    seedRadioObj(g_radioO, variant);
                    seedRadioObj(g_radioR, variant);
                    fillPat(setO, 0x3C, 41);
                    std::memcpy(setR, setO, 0x3C);
                    int8_t idxO = idx0, idxR = idx0;
                    unsigned seed = 0x9E00 + variant * 1000 + st * 31 +
                                    (type + 1) * 7 + idx0;
                    std::srand(seed);
                    uint8_t vo = o.fn<QueueFn>(
                        "_ZN20CAERadioTrackManager23QueueUpTracksForStationEaPaaP14tRadioSettings")(
                        g_radioO, st, &idxO, type, setO);
                    std::srand(seed);
                    uint8_t vr = r.fn<QueueFn>(
                        "_ZN20CAERadioTrackManager23QueueUpTracksForStationEaPaaP14tRadioSettings")(
                        g_radioR, st, &idxR, type, setR);
                    c.expectEq<int>(vo, vr, "QueueUpTracksForStation ret");
                    c.expectEq<int>(idxO, idxR, "QueueUp index out");
                    c.expectMem(setO, setR, 0x3C, "tRadioSettings out");
                    c.expectMem(g_radioO, g_radioR, 0x370,
                                "radio obj after QueueUp");
                    rs.cmp(c, "radio history after QueueUp");
                }
            }
        }
    }
    // Initialise(int): objek pola -> banding utuh + history.
    for (int32_t handle : {0, 1, -5, 12345}) {
        rs.seed(1);
        seedRadioObj(g_radioO, 3);
        seedRadioObj(g_radioR, 3);
        std::srand(0x1A17);
        uint8_t vo = o.fn<InitFn>(
            "_ZN20CAERadioTrackManager10InitialiseEi")(g_radioO, handle);
        std::srand(0x1A17);
        uint8_t vr = r.fn<InitFn>(
            "_ZN20CAERadioTrackManager10InitialiseEi")(g_radioR, handle);
        c.expectEq<int>(vo, vr, "Radio Initialise ret");
        c.expectMem(g_radioO, g_radioR, 0x370, "radio obj after Initialise");
        rs.cmp(c, "radio history after Initialise");
    }
}

namespace {
// DataStream/decoder fixture bersama (setup = simbol ter-cover).
struct StreamPair {
    alignas(16) uint8_t streamO[0x38], streamR[0x38];
    char* nameO = nullptr;
    char* nameR = nullptr;
    bool open(dt::Ctx& c, const Side& o, const Side& r,
              const char* path, int32_t id) {
        using CtorFn = void (*)(void*, int32_t, char*, int32_t,
                                int32_t, bool);
        using InitFn = int32_t (*)(void*);
        nameO = static_cast<char*>(std::malloc(512));
        nameR = static_cast<char*>(std::malloc(512));
        std::strcpy(nameO, path);
        std::strcpy(nameR, path);
        std::memset(streamO, 0, sizeof streamO);
        std::memset(streamR, 0, sizeof streamR);
        o.fn<CtorFn>("_ZN13CAEDataStreamC1EiPciib")(
            streamO, id, nameO, 0, 0, false);
        r.fn<CtorFn>("_ZN13CAEDataStreamC1EiPciib")(
            streamR, id, nameR, 0, 0, false);
        int32_t io = o.fn<InitFn>("_ZN13CAEDataStream10InitialiseEv")(streamO);
        int32_t ir = r.fn<InitFn>("_ZN13CAEDataStream10InitialiseEv")(streamR);
        c.expectEq(io, ir, "DataStream Initialise (setup)");
        if (!io) c.check(false, "DataStream fixture open");
        return io != 0;
    }
};
size_t makeWav(uint8_t* out, uint16_t bits, uint16_t ch,
               uint32_t rate, uint32_t dataSize, size_t tail) {
    std::memset(out, 0, 44 + tail);
    std::memcpy(out, "RIFF", 4); put<uint32_t>(out, 4, 36 + dataSize);
    std::memcpy(out + 8, "WAVEfmt ", 8); put<uint32_t>(out, 16, 16);
    put<uint16_t>(out, 20, 1); put<uint16_t>(out, 22, ch);
    put<uint32_t>(out, 24, rate);
    put<uint32_t>(out, 28, rate * ch * bits / 8);
    put<uint16_t>(out, 32, (uint16_t)(ch * bits / 8));
    put<uint16_t>(out, 34, bits);
    std::memcpy(out + 36, "data", 4); put<uint32_t>(out, 40, dataSize);
    for (size_t i = 0; i < tail; ++i)
        out[44 + i] = (uint8_t)(i * 31 + 7);
    return 44 + tail;
}
size_t makeMp3(uint8_t* out, int frames) {
    for (int i = 0; i < frames; ++i) {
        uint8_t* f = out + i * 417;
        std::memset(f, 0, 417);
        f[0] = 0xFF; f[1] = 0xFB; f[2] = 0x90; f[3] = 0x00;
    }
    return (size_t)frames * 417;
}
} // namespace

DT_TEST(audio, w23_wa09_wave_decoder,
        "_ZN14CAEWaveDecoder10InitialiseEv",
        "_ZN14CAEWaveDecoder10FillBufferEPvmPi",
        "_ZN14CAEWaveDecoderD0Ev") {
    Side o{&c, false}, r{&c, true};
    mkdirs();
    using CtorFn = void (*)(void*, void*);
    using InitFn = int32_t (*)(void*);
    using FillFn = long (*)(void*, void*, unsigned long, int32_t*);
    using D0Fn = void (*)(void*);
    struct Var { uint16_t bits, ch; uint32_t rate, dataSize; size_t tail; };
    const Var vars[] = {
        {16, 2, 44100, 44100 * 4 * 20, 8192},
        {16, 2, 22050, 22050 * 4 * 3, 4096},
        {8, 2, 44100, 44100 * 4 * 20, 1024},
        {16, 1, 44100, 44100 * 4 * 20, 1024},
        {16, 2, 44100, 1000, 1024},
        {16, 2, 0, 44100 * 4 * 20, 1024},
    };
    static uint8_t wav[44 + 8192];
    char path[512];
    std::snprintf(path, sizeof path, "%s/dt_w23.wav", kFixDir);
    for (const Var& v : vars) {
        size_t n = makeWav(wav, v.bits, v.ch, v.rate, v.dataSize, v.tail);
        if (!writeFile(path, wav, n)) {
            c.check(false, "write wav fixture");
            return;
        }
        StreamPair sp;
        if (!sp.open(c, o, r, path, 42)) return;
        alignas(16) uint8_t decO[0x50], decR[0x50];
        std::memset(decO, 0, sizeof decO);
        std::memset(decR, 0, sizeof decR);
        o.fn<CtorFn>("_ZN14CAEWaveDecoderC1EP13CAEDataStream")(
            decO, sp.streamO);
        r.fn<CtorFn>("_ZN14CAEWaveDecoderC1EP13CAEDataStream")(
            decR, sp.streamR);
        int32_t io = o.fn<InitFn>("_ZN14CAEWaveDecoder10InitialiseEv")(decO);
        int32_t ir = r.fn<InitFn>("_ZN14CAEWaveDecoder10InitialiseEv")(decR);
        c.expectEq(io, ir, "WaveDecoder Initialise");
        cmpMask(c, decO, decR, 0x50, "WaveDecoder object",
                {0x00, 0x08, 0x18});
        static uint8_t bufO[4096], bufR[4096];
        for (unsigned long want : {0ul, 1ul, 44ul, 1000ul, 4096ul}) {
            std::memset(bufO, 0xA5, sizeof bufO);
            std::memset(bufR, 0xA5, sizeof bufR);
            int32_t flagO = 777, flagR = 777;
            long no = o.fn<FillFn>("_ZN14CAEWaveDecoder10FillBufferEPvmPi")(
                decO, bufO, want, &flagO);
            long nr = r.fn<FillFn>("_ZN14CAEWaveDecoder10FillBufferEPvmPi")(
                decR, bufR, want, &flagR);
            c.expectEq(no, nr, "WaveDecoder FillBuffer count");
            c.expectEq(flagO, flagR, "WaveDecoder FillBuffer flag untouched");
            c.expectMem(bufO, bufR, sizeof bufO, "WaveDecoder FillBuffer bytes");
        }
    }
    // D0: alokasi per sisi, stream null dan stream fabrikasi nol.
    for (int variant = 0; variant < 2; ++variant) {
        void* decO = std::malloc(0x50);
        void* decR = std::malloc(0x50);
        std::memset(decO, 0, 0x50);
        std::memset(decR, 0, 0x50);
        void* streamO = nullptr;
        void* streamR = nullptr;
        if (variant == 1) {
            streamO = std::malloc(0x38);
            streamR = std::malloc(0x38);
            std::memset(streamO, 0, 0x38);
            std::memset(streamR, 0, 0x38);
        }
        o.fn<CtorFn>("_ZN14CAEWaveDecoderC1EP13CAEDataStream")(
            decO, streamO);
        r.fn<CtorFn>("_ZN14CAEWaveDecoderC1EP13CAEDataStream")(
            decR, streamR);
        o.fn<D0Fn>("_ZN14CAEWaveDecoderD0Ev")(decO);
        r.fn<D0Fn>("_ZN14CAEWaveDecoderD0Ev")(decR);
    }
}

DT_TEST(audio, w23_wa09_mp3_decoder,
        "_ZN13CAEMP3DecoderD0Ev",
        "_ZN13CAEMP3Decoder10InitialiseEv",
        "_ZN13CAEMP3Decoder4FeedEj",
        "_ZN13CAEMP3Decoder10FillBufferEPvmPi",
        "_ZN13CAEMP3Decoder16DecodeEntireFileEPhjPjS1_S1_S1_") {
    Side o{&c, false}, r{&c, true};
    mkdirs();
    using CtorFn = void (*)(void*, void*, bool);
    using InitFn = int32_t (*)(void*);
    using FeedFn = uint32_t (*)(void*, uint32_t);
    using FillFn = long (*)(void*, void*, unsigned long, int32_t*);
    using D0Fn = void (*)(void*);
    using DecodeFn = uint8_t* (*)(uint8_t*, uint32_t, uint32_t*,
                                  uint32_t*, uint32_t*, uint32_t*);
    static uint8_t mp3[417 * 200];
    size_t mp3N = makeMp3(mp3, 200);
    char path[512];
    std::snprintf(path, sizeof path, "%s/dt_w23.mp3", kFixDir);
    if (!writeFile(path, mp3, mp3N)) {
        c.check(false, "write mp3 fixture");
        return;
    }
    for (bool enforce : {false, true}) {
        StreamPair sp;
        if (!sp.open(c, o, r, path, 43)) return;
        alignas(16) uint8_t decO[0x80], decR[0x80];
        std::memset(decO, 0, sizeof decO);
        std::memset(decR, 0, sizeof decR);
        o.fn<CtorFn>("_ZN13CAEMP3DecoderC1EP13CAEDataStreamb")(
            decO, sp.streamO, enforce);
        r.fn<CtorFn>("_ZN13CAEMP3DecoderC1EP13CAEDataStreamb")(
            decR, sp.streamR, enforce);
        int32_t io = o.fn<InitFn>("_ZN13CAEMP3Decoder10InitialiseEv")(decO);
        int32_t ir = r.fn<InitFn>("_ZN13CAEMP3Decoder10InitialiseEv")(decR);
        c.expectEq(io, ir, "MP3Decoder Initialise");
        cmpMask(c, decO, decR, 0x80, "MP3Decoder object after Initialise",
                {0x00, 0x08, 0x18, 0x40, 0x78});
        if (!io) continue;
        uint32_t fo = o.fn<FeedFn>("_ZN13CAEMP3Decoder4FeedEj")(decO, 0x1000);
        uint32_t fr = r.fn<FeedFn>("_ZN13CAEMP3Decoder4FeedEj")(decR, 0x1000);
        c.expectEq(fo, fr, "MP3Decoder Feed count");
        static uint8_t bufO[16384], bufR[16384];
        for (int round = 0; round < 6; ++round) {
            std::memset(bufO, 0x5A, sizeof bufO);
            std::memset(bufR, 0x5A, sizeof bufR);
            int32_t flagO = -7, flagR = -7;
            long no = o.fn<FillFn>("_ZN13CAEMP3Decoder10FillBufferEPvmPi")(
                decO, bufO, sizeof bufO, &flagO);
            long nr = r.fn<FillFn>("_ZN13CAEMP3Decoder10FillBufferEPvmPi")(
                decR, bufR, sizeof bufR, &flagR);
            c.expectEq(no, nr, "MP3Decoder FillBuffer count");
            c.expectEq(flagO, flagR, "MP3Decoder FillBuffer flag");
            c.expectMem(bufO, bufR, sizeof bufO, "MP3Decoder PCM bytes");
            c.expectEq(get<int32_t>(decO, 0x34), get<int32_t>(decR, 0x34),
                       "MP3Decoder streamedTime");
            if (flagO == 1) break;
        }
    }
    // DecodeEntireFile statis: valid / sampah / terpotong.
    // Canary sesudah sampleRate tidak dibandingkan: orig menulis
    // 8 byte lewat sampleRate, rev sempit (deviasi tercatat).
    struct DecVar { const uint8_t* data; uint32_t size; };
    static uint8_t garbage[4096];
    fillPat(garbage, sizeof garbage, 99);
    const DecVar dvars[] = {
        {mp3, (uint32_t)mp3N},
        {garbage, sizeof garbage},
        {mp3, 417 * 3},
        {mp3, 100},
    };
    for (const DecVar& v : dvars) {
        uint32_t sizeO = 0xDEAD, chanO = 0xDEAD, rateO = 0xDEAD, lenO = 0xDEAD;
        uint32_t sizeR = 0xDEAD, chanR = 0xDEAD, rateR = 0xDEAD, lenR = 0xDEAD;
        uint8_t* bufO = o.fn<DecodeFn>(
            "_ZN13CAEMP3Decoder16DecodeEntireFileEPhjPjS1_S1_S1_")(
            const_cast<uint8_t*>(v.data), v.size, &sizeO, &chanO,
            &rateO, &lenO);
        uint8_t* bufR = r.fn<DecodeFn>(
            "_ZN13CAEMP3Decoder16DecodeEntireFileEPhjPjS1_S1_S1_")(
            const_cast<uint8_t*>(v.data), v.size, &sizeR, &chanR,
            &rateR, &lenR);
        c.check((bufO == nullptr) == (bufR == nullptr),
                "DecodeEntireFile null-ness");
        c.expectEq(sizeO, sizeR, "DecodeEntireFile decodedSize");
        c.expectEq(chanO, chanR, "DecodeEntireFile channels");
        c.expectEq(rateO, rateR, "DecodeEntireFile sampleRate");
        c.expectEq(lenO, lenR, "DecodeEntireFile lengthMs");
        if (bufO && bufR && sizeO == sizeR)
            c.expectMem(bufO, bufR, sizeO, "DecodeEntireFile PCM");
        std::free(bufO);
        std::free(bufR);
    }
    // D0: stream null dan stream fabrikasi ber-header.
    for (int variant = 0; variant < 2; ++variant) {
        void* decO = std::malloc(0x80);
        void* decR = std::malloc(0x80);
        std::memset(decO, 0, 0x80);
        std::memset(decR, 0, 0x80);
        void* streamO = nullptr;
        void* streamR = nullptr;
        if (variant == 1) {
            streamO = std::malloc(0x38);
            streamR = std::malloc(0x38);
            std::memset(streamO, 0, 0x38);
            std::memset(streamR, 0, 0x38);
            put<void*>(streamO, 0x00, std::malloc(0x40));
            put<void*>(streamR, 0x00, std::malloc(0x40));
        }
        o.fn<CtorFn>("_ZN13CAEMP3DecoderC1EP13CAEDataStreamb")(
            decO, streamO, false);
        r.fn<CtorFn>("_ZN13CAEMP3DecoderC1EP13CAEDataStreamb")(
            decR, streamR, false);
        o.fn<D0Fn>("_ZN13CAEMP3DecoderD0Ev")(decO);
        r.fn<D0Fn>("_ZN13CAEMP3DecoderD0Ev")(decR);
    }
}

DT_TEST(audio, w23_wa09_track_loader,
        "_ZN17CAEMP3TrackLoader10InitialiseEv",
        "_ZN17CAEMP3TrackLoader19LoadStreamPackTableEv",
        "_ZN17CAEMP3TrackLoader20LoadTrackLookupTableEv") {
    Side o{&c, false}, r{&c, true};
    mkdirs();
    // Tabel DAT sintetis (pola draft wa09).
    uint8_t strm[2 * 0x10]{};
    std::memcpy(strm, "TESTSTRM", 9);
    std::memcpy(strm + 0x10, "TESTSTR2", 9);
    uint8_t trak[4 * 0xC]{};
    for (int i = 0; i < 4; ++i) {
        trak[i * 0xC] = (uint8_t)(i % 2);
        put<uint32_t>(trak, i * 0xC + 4, 0x2000 * i);
        put<uint32_t>(trak, i * 0xC + 8, 0x4000);
    }
    static uint8_t head[4 * 0x1F84];
    char path[512];
    auto writeRel = [&](const char* rel, const void* d, size_t n) {
        std::snprintf(path, sizeof path, "%s/%s", kFixDir, rel);
        bool ok = writeFile(path, d, n);
        // Varian nama literal backslash di kFixDir.
        char alt[512];
        std::snprintf(alt, sizeof alt, "%s/%s", kFixDir, rel);
        for (char* p = alt + std::strlen(kFixDir) + 1; *p; ++p)
            if (*p == '/') *p = '\\';
        writeFile(alt, d, n);
        return ok;
    };
    bool ok = writeRel("AUDIO/CONFIG/STRMPAKS.DAT", strm, sizeof strm) &&
              writeRel("AUDIO/CONFIG/TRAKLKUP.DAT", trak, sizeof trak) &&
              writeRel("AUDIO/CONFIG/TRKHEAD.DAT", head, sizeof head);
    if (!ok) { c.check(false, "write track DAT fixtures"); return; }
    char* oDir = c.orig<char*>("_ZN8CFileMgr10ms_dirNameE");
    char* rDir = c.rev<char*>("_ZN8CFileMgr10ms_dirNameE");
    if (!oDir || !rDir) { c.check(false, "ms_dirName resolve"); return; }
    char savedO[128], savedR[128];
    std::memcpy(savedO, oDir, 128);
    std::memcpy(savedR, rDir, 128);
    std::snprintf(oDir, 128, "%s\\", kFixDir);
    std::snprintf(rDir, 128, "%s\\", kFixDir);
    using BoolFn = int32_t (*)(void*);
    alignas(16) uint8_t objO[0x38], objR[0x38];
    auto seedObj = [&]() {
        std::memset(objO, 0, sizeof objO);
        std::memset(objR, 0, sizeof objR);
    };
    auto cmpObj = [&](const char* what) {
        c.expectEq<int>(objO[0], objR[0], what);
        c.expectEq(get<uint32_t>(objO, 0x04), get<uint32_t>(objR, 0x04), what);
        c.expectEq(get<uint32_t>(objO, 0x08), get<uint32_t>(objR, 0x08), what);
        void* trakO = get<void*>(objO, 0x10);
        void* trakR = get<void*>(objR, 0x10);
        void* packO = get<void*>(objO, 0x18);
        void* packR = get<void*>(objR, 0x18);
        c.check((trakO == nullptr) == (trakR == nullptr), what);
        c.check((packO == nullptr) == (packR == nullptr), what);
        if (trakO && trakR)
            c.expectMem(trakO, trakR, sizeof trak, what);
        if (packO && packR)
            c.expectMem(packO, packR, sizeof strm, what);
        c.check((get<uint64_t>(objO, 0x20) == 0) ==
                (get<uint64_t>(objR, 0x20) == 0), what);
        // zipFiles OSArray header + isi (slot nol).
        c.expectEq(get<uint32_t>(objO, 0x28), get<uint32_t>(objR, 0x28), what);
        c.expectEq(get<uint32_t>(objO, 0x2C), get<uint32_t>(objR, 0x2C), what);
        void* zipO = get<void*>(objO, 0x30);
        void* zipR = get<void*>(objR, 0x30);
        c.check((zipO == nullptr) == (zipR == nullptr), what);
        if (zipO && zipR)
            c.expectMem(zipO, zipR,
                        get<uint32_t>(objO, 0x2C) * 8, what);
    };
    seedObj();
    c.expectEq(o.fn<BoolFn>("_ZN17CAEMP3TrackLoader19LoadStreamPackTableEv")(objO),
               r.fn<BoolFn>("_ZN17CAEMP3TrackLoader19LoadStreamPackTableEv")(objR),
               "LoadStreamPackTable ret");
    cmpObj("track loader after LoadStreamPackTable");
    c.expectEq(o.fn<BoolFn>("_ZN17CAEMP3TrackLoader20LoadTrackLookupTableEv")(objO),
               r.fn<BoolFn>("_ZN17CAEMP3TrackLoader20LoadTrackLookupTableEv")(objR),
               "LoadTrackLookupTable ret");
    cmpObj("track loader after LoadTrackLookupTable");
    seedObj();
    c.expectEq(o.fn<BoolFn>("_ZN17CAEMP3TrackLoader10InitialiseEv")(objO),
               r.fn<BoolFn>("_ZN17CAEMP3TrackLoader10InitialiseEv")(objR),
               "TrackLoader Initialise ret");
    cmpObj("track loader after Initialise");
    std::memcpy(oDir, savedO, 128);
    std::memcpy(rDir, savedR, 128);
}

DT_TEST(audio, w23_wa09_channel_thread,
        "_ZN19CAEStreamingChannel10InitialiseEv",
        "_ZN19CAESmoothFadeThread11WaitForExitEv",
        "_ZN15CAEStreamThread11WaitForExitEv") {
    Side o{&c, false}, r{&c, true};
    using InitFn = int32_t (*)(void*);
    using WaitFn = void (*)(void*);
    static uint8_t chanO[0x24090], chanR[0x24090];
    fillPat(chanO, sizeof chanO, 51);
    std::memcpy(chanR, chanO, sizeof chanR);
    int32_t io = o.fn<InitFn>("_ZN19CAEStreamingChannel10InitialiseEv")(chanO);
    int32_t ir = r.fn<InitFn>("_ZN19CAEStreamingChannel10InitialiseEv")(chanR);
    c.expectEq(io, ir, "StreamingChannel Initialise ret (false=success)");
    cmpMask(c, chanO, chanR, 0x48, "channel head after Initialise",
            {0x00, 0x08, 0x40});
    c.check(get<void*>(chanO, 0x40) == chanO + 0x48,
            "channel m_pReadBuffer orig");
    c.check(get<void*>(chanR, 0x40) == chanR + 0x48,
            "channel m_pReadBuffer rev");
    void* srcO = get<void*>(chanO, 0x08);
    void* srcR = get<void*>(chanR, 0x08);
    c.check(srcO != nullptr && srcR != nullptr, "channel oalSource");
    if (srcO && srcR)
        cmpMask(c, srcO, srcR, 0x40, "OALSource after Initialise",
                {0x00, 0x18, 0x28});
    // WaitForExit: thread null (no-op) dan thread nyata yang
    // langsung selesai (OS_ThreadLaunch orig bersama).
    using LaunchFn = void* (*)(uint32_t (*)(void*), void*, uint32_t,
                               const char*, int32_t, int32_t);
    LaunchFn launch = c.orig<LaunchFn>(
        "_Z15OS_ThreadLaunchPFjPvES_jPKci16OSThreadPriority");
    if (!launch) { c.check(false, "OS_ThreadLaunch resolve"); return; }
    static std::atomic<int> ran;
    auto trivial = [](void*) -> uint32_t {
        ran.fetch_add(1);
        return 0;
    };
    alignas(16) uint8_t fadeO[0xA20], fadeR[0xA20];
    alignas(16) uint8_t threadO[0x58], threadR[0x58];
    for (int variant = 0; variant < 2; ++variant) {
        std::memset(fadeO, 0, sizeof fadeO);
        std::memset(fadeR, 0, sizeof fadeR);
        std::memset(threadO, 0, sizeof threadO);
        std::memset(threadR, 0, sizeof threadR);
        if (variant == 1) {
            put<void*>(fadeO, 0x00,
                       launch(trivial, nullptr, 0, "w23fade", 0, 0));
            put<void*>(fadeR, 0x00,
                       launch(trivial, nullptr, 0, "w23fade", 0, 0));
            put<void*>(threadO, 0x00,
                       launch(trivial, nullptr, 0, "w23stream", 0, 0));
            put<void*>(threadR, 0x00,
                       launch(trivial, nullptr, 0, "w23stream", 0, 0));
        }
        int before = ran.load();
        o.fn<WaitFn>("_ZN19CAESmoothFadeThread11WaitForExitEv")(fadeO);
        r.fn<WaitFn>("_ZN19CAESmoothFadeThread11WaitForExitEv")(fadeR);
        o.fn<WaitFn>("_ZN15CAEStreamThread11WaitForExitEv")(threadO);
        r.fn<WaitFn>("_ZN15CAEStreamThread11WaitForExitEv")(threadR);
        if (variant == 1)
            c.expectEq(ran.load() - before, 4,
                       "WaitForExit joined launched threads");
        cmpMask(c, fadeO, fadeR, sizeof fadeO, "fade thread object", {0x00});
        cmpMask(c, threadO, threadR, sizeof threadO,
                "stream thread object", {0x00});
    }
}
} // namespace w23_wa09


// ==================================================================
// worldaudio/03-world-postfx-sprite tier A sisa: 35 simbol.
// Fixture recorder/engine/SpriteSeed/PostSeed pola wave21_wa03;
// badan case BARU untuk sisa yang belum ter-cover.
// ==================================================================
namespace w23_wa03 {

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
struct G { uint8_t* o = nullptr; uint8_t* r = nullptr; size_t n = 0;
    uint8_t* side(bool rev) const { return rev ? r : o; } };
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
// batch43: orig TU-static (_ZL...) tidak ter-ekspor
// libGTASA.so (TERAMATI nm -D: _ZL18nSpriteBufferIndex/
// _ZL5verts absen, rev_ ada) -> gpair orig selalu null,
// gate checks=1 di 4 case sprite wa03. Sisi orig
// by-address via anchor TheCamera 0xBBA8D0 (pola addAt
// wa01), sisi rev dlsym rev_<name>.
bool gpairAt(dt::Ctx& c, const Side& o, const Side& r,
             const char* mangled, unsigned addr, size_t n,
             G& g) {
    uint8_t* anchor = o.sym("TheCamera");
    g.o = anchor ? anchor - 0xBBA8D0 + addr : nullptr;
    g.r = r.sym(mangled);
    g.n = n;
    if (!g.o || !g.r) c.check(false, mangled);
    return g.o && g.r;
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
void gcmpMask(dt::Ctx& c, G& g, const char* what,
              std::initializer_list<size_t> mask) {
    if (!g.o || !g.r) return;
    std::vector<uint8_t> x(g.o, g.o + g.n), y(g.r, g.r + g.n);
    for (size_t off : mask)
        if (off + 8 <= g.n) {
            std::memset(x.data() + off, 0, 8);
            std::memset(y.data() + off, 0, 8);
        }
    c.expectMem(x.data(), y.data(), g.n, what);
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

// ---- wa03-1: badan kosong + Init streak/shiny (7) ---------------
// CMBlur 4x bare-ret + EndFrontendSkinEdit kosong: oracle =
// buffer/statik pola tidak berubah + log kosong. Init streak
// hanya meng-nol-kan id[4] (stride 0x58), Init shiny hanya
// NumShinyTexts=0; sisa entry stale harus utuh.
DT_TEST(world_postfx, w23_wa03_empty_init,
        "_ZN6CMBlur23CreateImmediateModeDataEP8RwCameraP6RwRect",
        "_ZN6CMBlur23CreateImmediateModeDataEP8RwCameraP6RwRectP14RwOpenGLVertex6RwRGBAfffffi",
        "_ZN6CMBlur13OverlayRenderEP8RwCameraP8RwRaster6RwRGBAii",
        "_ZN6CMBlur15OverlayRenderFxEP8RwCameraP8RwRaster",
        "_ZN11CPlayerSkin19EndFrontendSkinEditEv",
        "_ZN18CMotionBlurStreaks4InitEv",
        "_ZN11CShinyTexts4InitEv") {
    Side o, r;
    if (!setupEngine(c, o, r)) return;
    G streaks, shiny, shinyNum, blurOn, drunk, justInit, vertCount,
        frontBuf;
    std::string h[8];
    if (!gpairStat(c, o, r, "CMotionBlurStreaks", "aStreaks",
                   4 * 0x58, streaks, h[0]) ||
        !gpairStat(c, o, r, "CShinyTexts", "aShinyTexts", 32 * 0x58,
                   shiny, h[1]) ||
        !gpairStat(c, o, r, "CShinyTexts", "NumShinyTexts", 4,
                   shinyNum, h[2]) ||
        !gpairStat(c, o, r, "CMBlur", "BlurOn", 1, blurOn, h[3]) ||
        !gpairStat(c, o, r, "CMBlur", "Drunkness", 4, drunk, h[4]) ||
        !gpairStat(c, o, r, "CMBlur", "ms_bJustInitialised", 1,
                   justInit, h[5]) ||
        !gpairStat(c, o, r, "CMBlur", "pBufVertCount", 4, vertCount,
                   h[6]) ||
        !gpairStat(c, o, r, "CMBlur", "pFrontBuffer", 8, frontBuf,
                   h[7]))
        return;
    gseed(streaks, 31);
    gseed(shiny, 32);
    gput<int32_t>(shinyNum, 0, 17);
    gput<uint8_t>(blurOn, 0, 1);
    gput<float>(drunk, 0, 0.375f);
    gput<uint8_t>(justInit, 0, 1);
    gput<int32_t>(vertCount, 0, 1234);
    gput<void*>(frontBuf, 0, g_camRaster);
    alignas(16) static uint8_t rectBuf[0x40], vertBuf[0x100];
    fillPat(rectBuf, sizeof rectBuf, 41);
    fillPat(vertBuf, sizeof vertBuf, 42);
    alignas(16) static uint8_t rectKeep[0x40], vertKeep[0x100];
    std::memcpy(rectKeep, rectBuf, sizeof rectBuf);
    std::memcpy(vertKeep, vertBuf, sizeof vertBuf);
    auto run = [&](const Side& s) {
        s.fn<void (*)(void*, void*)>(
            "_ZN6CMBlur23CreateImmediateModeDataEP8RwCameraP6RwRect")(
            g_camera, rectBuf);
        s.fn<void (*)(void*, void*, void*, RGBA, float, float, float,
                      float, int32_t)>(
            "_ZN6CMBlur23CreateImmediateModeDataEP8RwCameraP6RwRectP14RwOpenGLVertex6RwRGBAfffffi")(
            g_camera, rectBuf, vertBuf, RGBA{9, 8, 7, 6}, 1.5f, -2.5f,
            3.5f, 4.5f, -7);
        s.fn<void (*)(void*, void*, RGBA, int32_t, int32_t)>(
            "_ZN6CMBlur13OverlayRenderEP8RwCameraP8RwRaster6RwRGBAii")(
            g_camera, g_camRaster, RGBA{1, 2, 3, 4}, 5, -6);
        s.fn<void (*)(void*, void*)>(
            "_ZN6CMBlur15OverlayRenderFxEP8RwCameraP8RwRaster")(
            g_camera, g_camRaster);
        s.fn<void (*)()>("_ZN11CPlayerSkin19EndFrontendSkinEditEv")();
        s.fn<void (*)()>("_ZN18CMotionBlurStreaks4InitEv")();
        s.fn<void (*)()>("_ZN11CShinyTexts4InitEv")();
        return std::vector<uint8_t>{};
    };
    replay(c, o, r, run, "wa03 empty/init");
    gcmp(c, streaks, "aStreaks after Init");
    gcmp(c, shiny, "aShinyTexts stale utuh");
    gcmp(c, shinyNum, "NumShinyTexts=0");
    gcmp(c, blurOn, "BlurOn utuh");
    gcmp(c, drunk, "Drunkness utuh");
    gcmp(c, justInit, "ms_bJustInitialised utuh");
    gcmp(c, vertCount, "pBufVertCount utuh");
    gcmp(c, frontBuf, "pFrontBuffer utuh");
    c.expectMem(rectBuf, rectKeep, sizeof rectBuf, "rect utuh");
    c.expectMem(vertBuf, vertKeep, sizeof vertBuf, "verts utuh");
    for (int i = 0; i < 4; ++i)
        c.check(get<uint64_t>(streaks.o, i * 0x58) == 0 &&
                    get<uint64_t>(streaks.r, i * 0x58) == 0,
                "streak id nol");
}

// ---- wa03-2: roadsign + plateback (4) ---------------------------
// RenderRoadsignAtomic: frame modellingPos +0x50, geometry
// matList +0x28/+0x30, renderCallBack +0x70 (stub pencatat
// bersama, return sentinel). Jarak dekat (<1600/NaN): state
// 30=100 + alpha 0xFF; tengah: alpha terhitung; jauh
// (>250000): return atomic tanpa callback. Plateback: tabel
// 3 tekstur bersama + WeatherRegion per sisi.
namespace {
int g_rsCalls = 0;
void* stubRenderCb(void* atomic) {
    (void)atomic;
    ++g_rsCalls;
    return reinterpret_cast<void*>(static_cast<uintptr_t>(0x2A));
}
} // namespace
DT_TEST(world_postfx, w23_wa03_roadsign_plate,
        "_ZN18CCustomRoadsignMgr10RenderTestERK7CVector",
        "_ZN18CCustomRoadsignMgr24DebugDrawInternalTextureEv",
        "_ZN18CCustomRoadsignMgr20RenderRoadsignAtomicEP8RpAtomicRK7CVector",
        "_ZN18CCustomCarPlateMgr29SetupMaterialPlatebackTextureEP10RpMaterialh") {
    Side o, r;
    if (!setupEngine(c, o, r)) return;
    G plateTab, region;
    std::string h1;
    if (!gpairStat(c, o, r, "CCustomCarPlateMgr", "pPlatebackTexTab",
                   3 * 8, plateTab, h1) ||
        !gpair(c, o, r, "_ZN8CWeather13WeatherRegionE", 4, region))
        return;
    alignas(16) static uint8_t texA[0x68], texB[0x68], texC[0x68];
    for (int i = 0; i < 3; ++i)
        gput<void*>(plateTab, i * 8,
                    i == 0 ? texA : i == 1 ? texB : texC);
    auto run = [&](const Side& s) {
        std::vector<uint8_t> out;
        auto push = [&](const void* p, size_t n) {
            const auto* b = static_cast<const uint8_t*>(p);
            out.insert(out.end(), b, b + n);
        };
        using TestFn = uint8_t (*)(const Vec3&);
        for (Vec3 v : {Vec3{0, 0, 0}, Vec3{1e30f, -1e30f, 5},
                       Vec3{NAN, 0, 0}}) {
            uint8_t t = s.fn<TestFn>(
                "_ZN18CCustomRoadsignMgr10RenderTestERK7CVector")(v);
            push(&t, 1);
        }
        s.fn<void (*)()>(
            "_ZN18CCustomRoadsignMgr24DebugDrawInternalTextureEv")();
        // Fake atomic/frame/geometry/materials per sisi.
        alignas(16) static uint8_t atomic[2][0xA8], frame[2][0xC8],
            geom[2][0xA8], mats[2][3][0x28];
        alignas(8) static void* matPtrs[2][3];
        int si = s.rev ? 1 : 0;
        using AtomicFn = void* (*)(void*, const Vec3&);
        auto atomicFn = s.fn<AtomicFn>(
            "_ZN18CCustomRoadsignMgr20RenderRoadsignAtomicEP8RpAtomicRK7CVector");
        const Vec3 camPoses[] = {{0, 0, 0},     // dekat
                                 {30, 40, 0},   // distSq 2500
                                 {300, 0, 0},   // distSq 90000
                                 {500, 0, 0},   // distSq 250000
                                 {501, 0, 0},   // jauh: early return
                                 {NAN, 0, 0}};  // NaN: jalur dekat
        for (Vec3 cam : camPoses) {
            std::memset(atomic[si], 0, 0xA8);
            std::memset(frame[si], 0, 0xC8);
            std::memset(geom[si], 0, 0xA8);
            for (int i = 0; i < 3; ++i) {
                fillPat(mats[si][i], 0x28, 50 + i);
                matPtrs[si][i] = mats[si][i];
            }
            put<void*>(atomic[si], 0x08, frame[si]);
            put<void*>(atomic[si], 0x30, geom[si]);
            put<void*>(atomic[si], 0x70, (void*)&stubRenderCb);
            put<Vec3>(frame[si], 0x50, Vec3{0, 0, 0});
            put<void*>(geom[si], 0x28, matPtrs[si]);
            put<int32_t>(geom[si], 0x30, 3);
            put<int32_t>(geom[si], 0x34, 3);
            g_rsCalls = 0;
            void* ret = atomicFn(atomic[si], cam);
            int32_t retKind = ret == atomic[si] ? 1
                              : ret == reinterpret_cast<void*>(
                                           static_cast<uintptr_t>(0x2A))
                                  ? 2
                                  : 3;
            push(&retKind, 4);
            push(&g_rsCalls, 4);
            for (int i = 0; i < 3; ++i) push(mats[si][i], 0x28);
        }
        // Plateback: design langsung + 0xFF via WeatherRegion.
        using PlateFn = void* (*)(void*, uint8_t);
        auto plateFn = s.fn<PlateFn>(
            "_ZN18CCustomCarPlateMgr29SetupMaterialPlatebackTextureEP10RpMaterialh");
        alignas(16) static uint8_t mat[2][0x28];
        for (int32_t reg : {0, 1, 2, 3, 4, 5, -1}) {
            put<int32_t>(region.side(s.rev), 0, reg);
            for (uint8_t design : {uint8_t(0), uint8_t(1), uint8_t(2),
                                   uint8_t(0xFF)}) {
                fillPat(mat[si], 0x28, 77);
                void* ret = plateFn(mat[si], design);
                int32_t retKind = ret == mat[si] ? 1 : 0;
                void* tex = get<void*>(mat[si], 0);
                int32_t texKind = tex == texA ? 0
                                  : tex == texB ? 1
                                  : tex == texC ? 2
                                                : 3;
                push(&retKind, 4);
                push(&texKind, 4);
                push(mat[si] + 8, 0x28 - 8);
            }
        }
        return out;
    };
    replay(c, o, r, run, "wa03 roadsign/plate");
}

// ---- wa03-3..6: CSprite XLU/buffered/2D (14) -------------------
// Statik CSprite + TU nSpriteBufferIndex/verts + CDraw clip +
// TheCamera (transform +0x08, m_pMat +0x18, CamFront +0xE0,
// viewMatrix +0xA10) + Temp buffer/index. seedSide dipanggil
// di awal body tiap sisi agar mutasi orig tidak bocor ke rev.
namespace {
struct SpriteXluSeed {
    SpriteSeed spr;
    G near2d, far2d, recip, switchZ, bufIdx, tuVerts, nearClip,
        farClip, fov, cam;
    std::string h[9];
    alignas(16) uint8_t camMat[0x50];
    bool init(dt::Ctx& c, const Side& o, const Side& r) {
        return spr.init(c, o, r) &&
               gpairStat(c, o, r, "CSprite", "m_f2DNearScreenZ", 4,
                         near2d, h[0]) &&
               gpairStat(c, o, r, "CSprite", "m_f2DFarScreenZ", 4,
                         far2d, h[1]) &&
               gpairStat(c, o, r, "CSprite", "m_fRecipNearClipPlane",
                         4, recip, h[2]) &&
               gpairStat(c, o, r, "CSprite",
                         "m_bFlushSpriteBufferSwitchZTest", 1, switchZ,
                         h[3]) &&
               gpairAt(c, o, r, "_ZL18nSpriteBufferIndex", 0xD20710, 4, bufIdx) &&
               gpairAt(c, o, r, "_ZL5verts", 0xD20714, 4 * 0x1C, tuVerts) &&
               gpairStat(c, o, r, "CDraw", "ms_fNearClipZ", 4, nearClip,
                         h[4]) &&
               gpairStat(c, o, r, "CDraw", "ms_fFarClipZ", 4, farClip,
                         h[5]) &&
               gpairStat(c, o, r, "CDraw", "ms_fFOV", 4, fov, h[6]) &&
               gpair(c, o, r, "TheCamera", 0xA60, cam);
    }
    void seedSide(const Side& s, int32_t bufIndex = 0) {
        bool rev = s.rev;
        fillPat(spr.verts.side(rev), spr.verts.n, 3);
        put<float>(spr.nearZ.side(rev), 0, 0.0f);
        put<float>(spr.recip.side(rev), 0, 1.0f / 0.3f);
        put<int32_t>(spr.nextV.side(rev), 0, 0);
        put<int32_t>(spr.nextI.side(rev), 0, 0);
        fillPat(spr.temp.side(rev), spr.temp.n, 5);
        fillPat(spr.indices.side(rev), spr.indices.n, 6);
        put<float>(near2d.side(rev), 0, 0.25f);
        put<float>(far2d.side(rev), 0, 0.75f);
        put<float>(recip.side(rev), 0, 1.0f / 0.3f);
        put<uint8_t>(switchZ.side(rev), 0, 0x5A);
        put<int32_t>(bufIdx.side(rev), 0, bufIndex);
        fillPat(tuVerts.side(rev), tuVerts.n, 13);
        put<float>(nearClip.side(rev), 0, 0.3f);
        put<float>(farClip.side(rev), 0, 1000.0f);
        put<float>(fov.side(rev), 0, 70.0f);
        uint8_t* cb = cam.side(rev);
        std::memset(cb, 0, cam.n);
        put<Vec3>(cb, 0x08, Vec3{10, 20, 30});
        put<void*>(cb, 0x18, nullptr);
        put<float>(cb, 0xE0, 0.6f);
        put<float>(cb, 0xE4, 0.8f);
        float* m = reinterpret_cast<float*>(cb + 0xA10);
        m[0] = 1; m[5] = 1; m[10] = 1;
        std::memset(camMat, 0, sizeof camMat);
        put<Vec3>(camMat, 0x30, Vec3{-40, 55, 66});
    }
    void cmp(dt::Ctx& c, const char* what) {
        gcmp(c, near2d, what);
        gcmp(c, far2d, what);
        gcmp(c, recip, what);
        gcmp(c, switchZ, what);
        gcmp(c, bufIdx, what);
        gcmp(c, tuVerts, what);
        c.expectMem(spr.temp.o + 0x12000, spr.temp.r + 0x12000,
                    0x4000, what);
        c.expectMem(spr.indices.o, spr.indices.r, 0x800, what);
    }
};
void pushF(std::vector<uint8_t>& out, float v) {
    const auto* b = reinterpret_cast<const uint8_t*>(&v);
    out.insert(out.end(), b, b + 4);
}
} // namespace

DT_TEST(world_postfx, w23_wa03_sprite_imm_a,
        "_ZN7CSprite12Draw3DSpriteEfffffffff",
        "_ZN7CSprite16CalcHorizonCoorsEv",
        "_ZN7CSprite18RenderOneXLUSpriteEfffffhhhsfhhhff",
        "_ZN7CSprite27RenderOneXLUSprite_TriangleEfffffffhhhsfh") {
    Side o, r;
    if (!setupEngine(c, o, r)) return;
    SpriteXluSeed seed;
    if (!seed.init(c, o, r)) return;
    auto run = [&](const Side& s) {
        seed.seedSide(s);
        std::vector<uint8_t> out;
        s.fn<void (*)(float, float, float, float, float, float, float,
                      float, float)>(
            "_ZN7CSprite12Draw3DSpriteEfffffffff")(
            1, 2, 3, 4, 5, 6, 7, 8, 9);
        auto horizon =
            s.fn<float (*)()>("_ZN7CSprite16CalcHorizonCoorsEv");
        pushF(out, horizon());
        // m_pMat terpasang: posisi dari matrix +0x30.
        put<void*>(seed.cam.side(s.rev), 0x18, seed.camMat);
        pushF(out, horizon());
        put<float>(seed.cam.side(s.rev), 0xE0, -1.0f);
        put<float>(seed.cam.side(s.rev), 0xE4, 0.0f);
        pushF(out, horizon());
        put<void*>(seed.cam.side(s.rev), 0x18, nullptr);
        put<float>(seed.cam.side(s.rev), 0xE0, 0.0f);
        put<float>(seed.cam.side(s.rev), 0xE4, -0.5f);
        pushF(out, horizon());
        using OneFn = void (*)(float, float, float, float, float,
                               uint8_t, uint8_t, uint8_t, int16_t,
                               float, uint8_t, uint8_t, uint8_t, float,
                               float);
        auto one = s.fn<OneFn>(
            "_ZN7CSprite18RenderOneXLUSpriteEfffffhhhsfhhhff");
        one(960, 540, 10, 50, 40, 255, 128, 0, 256, 0.1f, 200, 0, 0,
            0.0f, 0.0f);
        one(960, 540, 10, 50, 40, 10, 20, 30, 128, 0.5f, 255, 1, 1,
            0.25f, 0.125f);
        one(-20, -30, 2, 50, 40, 200, 100, 50, 256, 1.0f, 90, 0, 1,
            0.1f, 0.2f);  // clip kiri/atas
        one(1940, 1100, 5, 50, 40, 1, 2, 3, -1, 2.0f, 0, 1, 0, 0.0f,
            0.5f);  // clip kanan/bawah
        one(960, 540, 0.5f, 0, 40, 255, 255, 255, 0, 0.0f, 128, 0, 0,
            0.0f, 0.0f);  // sizeX 0 + intensity 0
        using TriFn = void (*)(float, float, float, float, float,
                               float, float, uint8_t, uint8_t, uint8_t,
                               int16_t, float, uint8_t);
        auto tri = s.fn<TriFn>(
            "_ZN7CSprite27RenderOneXLUSprite_TriangleEfffffffhhhsfh");
        tri(100, 100, 300, 120, 200, 400, 10, 255, 0, 0, 256, 0.1f,
            255);
        tri(100, 100, 300, 120, 200, 400, 1.8f, 200, 100, 50, 200,
            0.5f, 128);  // fade dekat
        tri(100, 100, 300, 120, 200, 400, 1.0f, 200, 100, 50, 200,
            0.5f, 128);  // di bawah 1.3: dibuang
        tri(-500, -500, -300, -400, -400, -100, 5, 9, 9, 9, 256, 1.0f,
            90);
        return out;
    };
    replay(c, o, r, run, "wa03 sprite imm a");
    seed.cmp(c, "sprite imm a state");
}

DT_TEST(world_postfx, w23_wa03_sprite_rotate_imm,
        "_ZN7CSprite32RenderOneXLUSprite_Rotate_AspectEfffffhhhsffh",
        "_ZN7CSprite35RenderOneXLUSprite_Rotate_DimensionEfffffhhhsffh",
        "_ZN7CSprite34RenderOneXLUSprite_Rotate_2ColoursEfffffhhhhhhffffh") {
    Side o, r;
    if (!setupEngine(c, o, r)) return;
    SpriteXluSeed seed;
    if (!seed.init(c, o, r)) return;
    auto run = [&](const Side& s) {
        seed.seedSide(s);
        using RotFn = void (*)(float, float, float, float, float,
                               uint8_t, uint8_t, uint8_t, int16_t,
                               float, float, uint8_t);
        auto aspect = s.fn<RotFn>(
            "_ZN7CSprite32RenderOneXLUSprite_Rotate_AspectEfffffhhhsffh");
        auto dimension = s.fn<RotFn>(
            "_ZN7CSprite35RenderOneXLUSprite_Rotate_DimensionEfffffhhhsffh");
        for (float angle : {0.0f, 0.7f, -2.0f, 3.14159f}) {
            aspect(960, 540, 10, 80, 30, 255, 128, 0, 256, 0.1f,
                   angle, 200);
            dimension(960, 540, 10, 80, 30, 0, 128, 255, 200, 0.25f,
                      angle, 90);
        }
        aspect(960, 540, 1.8f, 80, 30, 200, 100, 50, 200, 0.5f, 0.3f,
               128);  // fade dekat
        aspect(960, 540, 1.0f, 80, 30, 200, 100, 50, 200, 0.5f, 0.3f,
               128);  // dibuang
        aspect(-500, 540, 10, 80, 30, 1, 2, 3, 256, 1.0f, 0.0f,
               255);  // off-screen
        dimension(2500, 540, 10, 80, 30, 1, 2, 3, 256, 1.0f, 0.5f,
                  255);  // off-screen
        dimension(960, -400, 10, 80, 30, 1, 2, 3, 256, 1.0f, 0.0f,
                  255);  // off-screen atas
        using TwoFn = void (*)(float, float, float, float, float,
                               uint8_t, uint8_t, uint8_t, uint8_t,
                               uint8_t, uint8_t, float, float, float,
                               float, uint8_t);
        auto two = s.fn<TwoFn>(
            "_ZN7CSprite34RenderOneXLUSprite_Rotate_2ColoursEfffffhhhhhhffffh");
        two(960, 540, 10, 80, 30, 255, 0, 0, 0, 0, 255, 1.0f, 0.0f,
            0.1f, 0.0f, 200);
        two(960, 540, 10, 80, 30, 255, 128, 0, 0, 64, 255, 0.0f, 1.0f,
            0.1f, 0.7f, 255);
        two(960, 540, 10, 80, 30, 10, 20, 30, 200, 210, 220, -1.0f,
            -1.0f, 0.5f, -2.0f, 0);
        two(-500, -500, 10, 80, 30, 1, 2, 3, 4, 5, 6, 1.0f, 1.0f,
            1.0f, 0.0f, 255);  // off-screen
        return std::vector<uint8_t>{};
    };
    replay(c, o, r, run, "wa03 sprite rotate imm");
    seed.cmp(c, "sprite rotate imm state");
}

DT_TEST(world_postfx, w23_wa03_sprite_buffered,
        "_ZN7CSprite40RenderBufferedOneXLUSprite_Rotate_AspectEfffffhhhsffh",
        "_ZN7CSprite43RenderBufferedOneXLUSprite_Rotate_DimensionEfffffhhhsffh",
        "_ZN7CSprite42RenderBufferedOneXLUSprite_Rotate_2ColoursEfffffhhhhhhffffh") {
    Side o, r;
    if (!setupEngine(c, o, r)) return;
    SpriteXluSeed seed;
    if (!seed.init(c, o, r)) return;
    auto run = [&](const Side& s) {
        seed.seedSide(s, 0);
        using RotFn = void (*)(float, float, float, float, float,
                               uint8_t, uint8_t, uint8_t, int16_t,
                               float, float, uint8_t);
        auto aspect = s.fn<RotFn>(
            "_ZN7CSprite40RenderBufferedOneXLUSprite_Rotate_AspectEfffffhhhsffh");
        auto dimension = s.fn<RotFn>(
            "_ZN7CSprite43RenderBufferedOneXLUSprite_Rotate_DimensionEfffffhhhsffh");
        for (float angle : {0.0f, 0.7f, -2.0f}) {
            aspect(960, 540, 10, 80, 30, 255, 128, 0, 256, 0.1f,
                   angle, 200);
            dimension(960, 540, 10, 80, 30, 0, 128, 255, 200, 0.25f,
                      angle, 90);
        }
        aspect(-500, 540, 10, 80, 30, 1, 2, 3, 256, 1.0f, 0.0f,
               255);  // off-screen: index tidak naik
        dimension(960, 1500, 10, 80, 30, 1, 2, 3, 256, 1.0f, 0.0f,
                  255);  // off-screen bawah
        using TwoFn = void (*)(float, float, float, float, float,
                               uint8_t, uint8_t, uint8_t, uint8_t,
                               uint8_t, uint8_t, float, float, float,
                               float, uint8_t);
        auto two = s.fn<TwoFn>(
            "_ZN7CSprite42RenderBufferedOneXLUSprite_Rotate_2ColoursEfffffhhhhhhffffh");
        two(960, 540, 10, 80, 30, 255, 0, 0, 0, 0, 255, 1.0f, 0.0f,
            0.1f, 0.0f, 200);
        two(960, 540, 10, 80, 30, 255, 128, 0, 0, 64, 255, 0.5f,
            -0.5f, 0.1f, 0.7f, 255);
        two(-500, -500, 10, 80, 30, 1, 2, 3, 4, 5, 6, 1.0f, 1.0f,
            1.0f, 0.0f, 255);  // off-screen
        // Ambang flush: index 511 -> AppendBuffered flush.
        put<int32_t>(seed.bufIdx.side(s.rev), 0, 511);
        aspect(960, 540, 10, 80, 30, 9, 8, 7, 256, 0.1f, 0.0f, 255);
        return std::vector<uint8_t>{};
    };
    replay(c, o, r, run, "wa03 sprite buffered");
    seed.cmp(c, "sprite buffered state");
    // Quad terakhir di slot 511 (ujung Temp window).
    c.expectMem(seed.spr.temp.o + 0x12000 + 511 * 4 * 0x1C,
                seed.spr.temp.r + 0x12000 + 511 * 4 * 0x1C, 4 * 0x1C,
                "sprite buffered slot511");
    c.expectMem(seed.spr.indices.o + 511 * 6 * 2,
                seed.spr.indices.r + 511 * 6 * 2, 6 * 2,
                "sprite buffered idx511");
}

DT_TEST(world_postfx, w23_wa03_sprite_2d,
        "_ZN7CSprite28RenderBufferedOneXLUSprite2DEffffRK6RwRGBAsh",
        "_ZN7CSprite20RenderOneXLUSprite2DEffffRK6RwRGBAsh",
        "_ZN7CSprite45RenderBufferedOneXLUSprite2D_Rotate_DimensionEffffRK6RwRGBAsfh",
        "_ZN7CSprite37RenderOneXLUSprite2D_Rotate_DimensionEffffRK6RwRGBAsfh") {
    Side o, r;
    if (!setupEngine(c, o, r)) return;
    SpriteXluSeed seed;
    if (!seed.init(c, o, r)) return;
    auto run = [&](const Side& s) {
        seed.seedSide(s, 0);
        using BufFn = void (*)(float, float, float, float,
                               const RGBA&, int16_t, uint8_t);
        using BufRotFn = void (*)(float, float, float, float,
                                  const RGBA&, int16_t, float,
                                  uint8_t);
        auto buf = s.fn<BufFn>(
            "_ZN7CSprite28RenderBufferedOneXLUSprite2DEffffRK6RwRGBAsh");
        auto one = s.fn<BufFn>(
            "_ZN7CSprite20RenderOneXLUSprite2DEffffRK6RwRGBAsh");
        auto bufRot = s.fn<BufRotFn>(
            "_ZN7CSprite45RenderBufferedOneXLUSprite2D_Rotate_DimensionEffffRK6RwRGBAsfh");
        auto oneRot = s.fn<BufRotFn>(
            "_ZN7CSprite37RenderOneXLUSprite2D_Rotate_DimensionEffffRK6RwRGBAsfh");
        RGBA col{255, 128, 0, 200};
        RGBA col2{10, 20, 30, 40};
        buf(960, 540, 80, 30, col, 256, 200);
        buf(-20, -20, 80, 30, col2, 128, 255);  // tanpa clip 2D
        one(960, 540, 80, 30, col, 256, 200);
        one(2500, 540, 80, 30, col2, 0, 0);
        for (float angle : {0.0f, 0.7f, -2.0f}) {
            bufRot(960, 540, 80, 30, col, 200, angle, 90);
            oneRot(960, 540, 80, 30, col2, 256, angle, 255);
        }
        bufRot(-500, -500, 80, 30, col, 256, 0.0f,
               255);  // buffered 2D rotate: tanpa OffScreen check
        oneRot(-500, -500, 80, 30, col, 256, 0.0f, 255);
        return std::vector<uint8_t>{};
    };
    replay(c, o, r, run, "wa03 sprite 2d");
    seed.cmp(c, "sprite 2d state");
}

// ---- wa03-7/8: CFont render path + CCredits (4+3) --------------
// Details 0x40 / RenderState 0x30 / Size[2] 0xD2 / Sprite[3] /
// HudColour 16xCRGBA di-seed identik; fontBuffer TU-static
// diamati lewat flush RenderFontBuffer -> Temp verts + log.
// Reset buffer per sisi via InitPerFrame (setup ter-cover).
namespace {
struct FontSeed {
    SpriteSeed spr;
    G details, renderState, size, sprite, newLine, ps2, langJ,
        langR, langK, hudCol;
    std::string h[10];
    bool init(dt::Ctx& c, const Side& o, const Side& r) {
        seedTexture();
        return spr.init(c, o, r) &&
               gpairStat(c, o, r, "CFont", "Details", 0x40, details,
                         h[0]) &&
               gpairStat(c, o, r, "CFont", "RenderState", 0x30,
                         renderState, h[1]) &&
               gpairStat(c, o, r, "CFont", "Size", 2 * 0xD2, size,
                         h[2]) &&
               gpairStat(c, o, r, "CFont", "Sprite", 3 * 8, sprite,
                         h[3]) &&
               gpairStat(c, o, r, "CFont", "NewLine", 1, newLine,
                         h[4]) &&
               gpairStat(c, o, r, "CFont", "PS2Symbol", 1, ps2, h[5]) &&
               gpairStat(c, o, r, "CFont", "UsingJapaneseLanguage", 1,
                         langJ, h[6]) &&
               gpairStat(c, o, r, "CFont", "UsingRussianLanguage", 1,
                         langR, h[7]) &&
               gpairStat(c, o, r, "CFont", "UsingKoreanLanguage", 1,
                         langK, h[8]) &&
               gpair(c, o, r, "HudColour", 16 * 4, hudCol);
    }
    void seedSide(const Side& s) {
        bool rev = s.rev;
        fillPat(spr.verts.side(rev), spr.verts.n, 3);
        put<float>(spr.nearZ.side(rev), 0, 0.0f);
        put<float>(spr.recip.side(rev), 0, 1.0f / 0.3f);
        put<int32_t>(spr.nextV.side(rev), 0, 0);
        put<int32_t>(spr.nextI.side(rev), 0, 0);
        fillPat(spr.temp.side(rev), spr.temp.n, 5);
        fillPat(spr.indices.side(rev), spr.indices.n, 6);
        uint8_t* d = details.side(rev);
        std::memset(d, 0, 0x40);
        put<uint32_t>(d, 0x00, 0xFFFFFFFFu);  // Color
        put<float>(d, 0x04, 0.6f);           // ScaleX
        put<float>(d, 0x08, 1.1f);           // ScaleY
        put<uint8_t>(d, 0x1D, 1);            // Proportional
        put<float>(d, 0x20, 255.0f);         // AlphaFade
        put<uint32_t>(d, 0x24, 0xFF000000u); // BGColor
        put<float>(d, 0x28, 500.0f);         // WrapEnd
        put<float>(d, 0x2C, 600.0f);         // Centrex
        put<float>(d, 0x30, 100.0f);         // RightJustifyWrap
        put<uint8_t>(d, 0x34, 1);            // Style
        put<uint32_t>(d, 0x37, 0xFF000000u); // DropColor (unaligned)
        fillPat(renderState.side(rev), 0x30, 61);
        uint8_t* sz = size.side(rev);
        for (int st = 0; st < 2; ++st) {
            for (int i = 0; i < 209; ++i)
                sz[st * 0xD2 + i] =
                    static_cast<uint8_t>(8 + ((i + st * 3) % 16));
            sz[st * 0xD2 + 0xD1] = 12;  // NonProportionalWidth
        }
        uint8_t* sp = sprite.side(rev);
        std::memset(sp, 0, 3 * 8);
        put<void*>(sp, 8, g_tex);  // Sprite[1] bertekstur bersama
        put<uint8_t>(newLine.side(rev), 0, 0);
        put<uint8_t>(ps2.side(rev), 0, 0);
        put<uint8_t>(langJ.side(rev), 0, 0);
        put<uint8_t>(langR.side(rev), 0, 0);
        put<uint8_t>(langK.side(rev), 0, 0);
        fillPat(hudCol.side(rev), 16 * 4, 71);
    }
    void cmp(dt::Ctx& c, const char* what) {
        gcmp(c, details, what);
        gcmp(c, renderState, what);
        gcmp(c, newLine, what);
        gcmp(c, ps2, what);
        c.expectMem(spr.temp.o + 0x12000, spr.temp.r + 0x12000,
                    0x4000, what);
        c.expectMem(spr.indices.o, spr.indices.r, 0x800, what);
        gcmp(c, spr.nextV, what);
        gcmp(c, spr.nextI, what);
    }
};
std::vector<uint16_t> gxt(const char* s) {
    std::vector<uint16_t> v;
    for (; *s; ++s) v.push_back(static_cast<uint8_t>(*s));
    v.push_back(0);
    return v;
}
} // namespace

DT_TEST(world_postfx, w23_wa03_font,
        "_ZN5CFont16RenderFontBufferEv",
        "_ZN5CFont12RenderStringEffPtS0_f",
        "_ZN5CFont21PrintStringFromBottomEffPt",
        "_ZN5CFont22ProcessStringToDisplayEffPt",
        "_ZN5CFont11PrintStringEffPt",
        "_ZN5CFont20ProcessCurrentStringEhffPt",
        "_ZN5CFont9PrintCharEfft") {
    Side o, r;
    if (!setupEngine(c, o, r)) return;
    FontSeed seed;
    if (!seed.init(c, o, r)) return;
    auto run = [&](const Side& s) {
        seed.seedSide(s);
        s.fn<void (*)()>("_ZN5CFont12InitPerFrameEv")();
        auto flush =
            s.fn<void (*)()>("_ZN5CFont16RenderFontBufferEv");
        flush();  // buffer kosong: no-op
        using RenderFn = void (*)(float, float, uint16_t*, uint16_t*,
                                  float);
        auto render = s.fn<RenderFn>("_ZN5CFont12RenderStringEffPtS0_f");
        auto hello = gxt("Hello ~r~World");
        render(100, 200, hello.data(),
               hello.data() + hello.size() - 1, 0.0f);
        auto plain = gxt("Plain text 123");
        render(50, 300, plain.data(),
               plain.data() + plain.size() - 1, 2.5f);
        flush();
        using ProcFn = void (*)(float, float, uint16_t*);
        auto proc = s.fn<ProcFn>(
            "_ZN5CFont22ProcessStringToDisplayEffPt");
        auto wrap = gxt(
            "The quick brown fox jumps over the lazy dog again "
            "and again");
        proc(100, 100, wrap.data());  // wrap di WrapEnd 500
        uint8_t* d = seed.details.side(s.rev);
        put<uint8_t>(d, 0x19, 1);  // Centre
        auto centre = gxt("Centred ~g~line");
        proc(960, 400, centre.data());
        put<uint8_t>(d, 0x19, 0);
        put<uint8_t>(d, 0x1A, 1);  // RightJustify
        auto right = gxt("Right justified");
        proc(900, 500, right.data());
        put<uint8_t>(d, 0x1A, 0);
        put<uint8_t>(d, 0x18, 1);  // Justify
        proc(100, 600, wrap.data());
        put<uint8_t>(d, 0x18, 0);
        auto token = gxt("Before ~n~after newline");
        proc(100, 700, token.data());
        auto empty = gxt("");
        proc(100, 800, empty.data());
        flush();
        using BottomFn = void (*)(float, float, uint16_t*);
        auto bottom = s.fn<BottomFn>(
            "_ZN5CFont21PrintStringFromBottomEffPt");
        auto b1 = gxt("From bottom one line");
        bottom(100, 900, b1.data());
        bottom(100, 950, wrap.data());  // multi-line
        put<float>(d, 0x0C, 0.25f);     // Slope
        put<float>(d, 0x10, 200.0f);    // SlopeRefX
        put<float>(d, 0x14, 10.0f);     // SlopeRefY
        bottom(100, 1000, b1.data());
        put<float>(d, 0x0C, 0.0f);
        flush();
        flush();  // kosong lagi
        // batch47: klaim font_print wave18 yang kosong
        // (TODO, checks=0) dipindah ke sini dengan replay
        // nyata; case kosong itu dipensiun.
        auto print = s.fn<void (*)(float, float, uint16_t*)>(
            "_ZN5CFont11PrintStringEffPt");
        auto ps = gxt("Print ~y~string 42");
        print(120, 240, ps.data());
        auto star = gxt("*skip");
        print(120, 260, star.data());
        print(120, 280, empty.data());
        auto cur = s.fn<int16_t (*)(uint8_t, float, float,
                                    uint16_t*)>(
            "_ZN5CFont20ProcessCurrentStringEhffPt");
        auto cs = gxt("Current string wrap test here");
        (void)cur(1, 100, 320, cs.data());
        (void)cur(0, 100, 340, cs.data());
        auto pc = s.fn<void (*)(float, float, uint16_t)>(
            "_ZN5CFont9PrintCharEfft");
        pc(200, 400, (uint16_t)'A');
        pc(220, 400, (uint16_t)'z');
        pc(240, 400, (uint16_t)0x20);
        flush();
        return std::vector<uint8_t>{};
    };
    replay(c, o, r, run, "wa03 font");
    seed.cmp(c, "font state");
}

DT_TEST(world_postfx, w23_wa03_credits,
        "_ZN8CCredits15PrintCreditTextEffPtRjfb",
        "_ZN8CCredits5StartEv",
        "_ZN8CCredits4StopEv") {
    Side o, r;
    if (!setupEngine(c, o, r)) return;
    FontSeed seed;
    if (!seed.init(c, o, r)) return;
    G going, startTime, timerMs;
    std::string h1, h2;
    if (!gpairStat(c, o, r, "CCredits", "bCreditsGoing", 1, going,
                   h1) ||
        !gpairStat(c, o, r, "CCredits", "CreditsStartTime", 4,
                   startTime, h2) ||
        !gpair(c, o, r, "_ZN6CTimer22m_snTimeInMillisecondsE", 4,
               timerMs))
        return;
    auto run = [&](const Side& s) {
        seed.seedSide(s);
        s.fn<void (*)()>("_ZN5CFont12InitPerFrameEv")();
        std::vector<uint8_t> out;
        put<uint32_t>(timerMs.side(s.rev), 0, 123456);
        put<uint8_t>(going.side(s.rev), 0, 0);
        put<uint32_t>(startTime.side(s.rev), 0, 999);
        s.fn<void (*)()>("_ZN8CCredits5StartEv")();
        out.push_back(get<uint8_t>(going.side(s.rev), 0));
        uint32_t st = get<uint32_t>(startTime.side(s.rev), 0);
        const auto* stb = reinterpret_cast<const uint8_t*>(&st);
        out.insert(out.end(), stb, stb + 4);
        s.fn<void (*)()>("_ZN8CCredits4StopEv")();
        out.push_back(get<uint8_t>(going.side(s.rev), 0));
        s.fn<void (*)()>("_ZN8CCredits5StartEv")();
        using PrintFn = void (*)(float, float, uint16_t*, uint32_t&,
                                 float, bool);
        auto print = s.fn<PrintFn>(
            "_ZN8CCredits15PrintCreditTextEffPtRjfb");
        auto text = gxt("Credit line");
        // y = 1080 + line - scroll; dalam/luar layar, highlight.
        struct Case { uint32_t line; float scroll; float scale;
                      bool hl; };
        for (Case cs : {Case{0, 500.0f, 1.1f, true},
                        Case{0, 500.0f, 0.78f, false},
                        Case{100, 0.0f, 1.1f, true},    // y>1080
                        Case{0, 2000.0f, 1.1f, false},   // y negatif
                        Case{37, 100.0f, 2.0f, true},
                        Case{0, 1079.0f, 0.5f, false}}) {
            uint32_t line = cs.line;
            print(999.0f, cs.scale, text.data(), line, cs.scroll,
                  cs.hl);
            const auto* lb = reinterpret_cast<const uint8_t*>(&line);
            out.insert(out.end(), lb, lb + 4);
        }
        s.fn<void (*)()>("_ZN5CFont16RenderFontBufferEv")();
        return out;
    };
    replay(c, o, r, run, "wa03 credits");
    gcmp(c, going, "bCreditsGoing");
    gcmp(c, startTime, "CreditsStartTime");
    seed.cmp(c, "credits font state");
}

// ---- wa03-9: CPostEffects radiosity/speed/ripple (3) -----------
// PostSeed + statik radiosity/speed + Temp counters + TheCamera
// camMode (byte +0x5F, mode +idx*0x228+0x198). FX_SPEED_VARS
// tabel bersama orig. srand sama per sisi via replay (jitter).
DT_TEST(world_postfx, w23_wa03_postfx,
        "_ZN12CPostEffects9RadiosityEiiii",
        "_ZN12CPostEffects7SpeedFXEf",
        "_ZN12CPostEffects16UnderWaterRippleE6RwRGBAffiff") {
    Side o, r;
    if (!setupEngine(c, o, r)) return;
    SpriteSeed spr;
    PostSeed post;
    if (!spr.init(c, o, r) || !post.init(c, o, r)) return;
    G pixX, pixY, corrU, corrV, strip, linear, debug, speedAlpha,
        vertStored, idxStored, cam, timerMs;
    std::string h[8];
    if (!gpairStat(c, o, r, "CPostEffects", "m_RadiosityPixelsX", 4,
                   pixX, h[0]) ||
        !gpairStat(c, o, r, "CPostEffects", "m_RadiosityPixelsY", 4,
                   pixY, h[1]) ||
        !gpairStat(c, o, r, "CPostEffects",
                   "m_RadiosityFilterUCorrection", 4, corrU, h[2]) ||
        !gpairStat(c, o, r, "CPostEffects",
                   "m_RadiosityFilterVCorrection", 4, corrV, h[3]) ||
        !gpairStat(c, o, r, "CPostEffects",
                   "m_bRadiosityStripCopyMode", 1, strip, h[4]) ||
        !gpairStat(c, o, r, "CPostEffects",
                   "m_bRadiosityLinearFilter", 1, linear, h[5]) ||
        !gpairStat(c, o, r, "CPostEffects", "m_bRadiosityDebug", 1,
                   debug, h[6]) ||
        !gpairStat(c, o, r, "CPostEffects", "m_SpeedFXAlpha", 4,
                   speedAlpha, h[7]) ||
        !gpair(c, o, r, "TempBufferVerticesStored", 4, vertStored) ||
        !gpair(c, o, r, "TempBufferIndicesStored", 4, idxStored) ||
        !gpair(c, o, r, "TheCamera", 0xA60, cam) ||
        !gpair(c, o, r, "_ZN6CTimer22m_snTimeInMillisecondsE", 4,
               timerMs))
        return;
    g_getValue = 7;
    auto run = [&](const Side& s) {
        bool rev = s.rev;
        fillPat(spr.temp.side(rev), spr.temp.n, 5);
        fillPat(spr.indices.side(rev), spr.indices.n, 6);
        // PostSeed.seed menulis kedua sisi; panggil sekali per
        // run aman karena nilai identik dan imf di-reset.
        post.seed();
        put<int32_t>(pixX.side(rev), 0, 480);
        put<int32_t>(pixY.side(rev), 0, 270);
        put<int32_t>(corrU.side(rev), 0, 2);
        put<int32_t>(corrV.side(rev), 0, 3);
        put<int32_t>(speedAlpha.side(rev), 0, 36);
        put<int32_t>(vertStored.side(rev), 0, 999);
        put<int32_t>(idxStored.side(rev), 0, 888);
        put<uint32_t>(timerMs.side(rev), 0, 123456);
        std::memset(cam.side(rev), 0, cam.n);
        using RadFn = void (*)(int32_t, int32_t, int32_t, int32_t);
        auto rad = s.fn<RadFn>("_ZN12CPostEffects9RadiosityEiiii");
        put<uint8_t>(strip.side(rev), 0, 1);
        put<uint8_t>(linear.side(rev), 0, 1);
        put<uint8_t>(debug.side(rev), 0, 0);
        rad(220, 2, 1, 35);
        rad(45, 0, 0, 0);
        rad(255, 3, 2, 100);
        put<uint8_t>(strip.side(rev), 0, 0);
        put<uint8_t>(debug.side(rev), 0, 1);
        rad(220, 1, 1, 35);
        put<uint8_t>(linear.side(rev), 0, 0);
        rad(10, 1, 3, 200);
        using SpeedFn = void (*)(float);
        auto speed = s.fn<SpeedFn>("_ZN12CPostEffects7SpeedFXEf");
        for (int32_t mode : {0, 1, 2, 3}) {
            put<uint8_t>(cam.side(rev), 0x5F, 0);
            put<int32_t>(cam.side(rev), 0x198, mode);
            post.seed();
            speed(0.0f);    // di bawah threshold
            speed(0.5f);
            speed(1.0f);
            speed(2.0f);
        }
        using RippleFn = void (*)(RGBA, float, float, int32_t, float,
                                  float);
        auto ripple = s.fn<RippleFn>(
            "_ZN12CPostEffects16UnderWaterRippleE6RwRGBAffiff");
        ripple(RGBA{10, 20, 30, 40}, 5.0f, 100.0f, 0, 0.001f, 0.01f);
        ripple(RGBA{255, 128, 0, 255}, -3.0f, 270.0f, 7, 0.0f, 0.0f);
        ripple(RGBA{1, 2, 3, 4}, 0.0f, 1080.0f, -1, 0.01f, 0.1f);
        return std::vector<uint8_t>{};
    };
    replay(c, o, r, run, "wa03 postfx");
    post.cmp(c, "postfx imf");
    gcmp(c, vertStored, "TempBufferVerticesStored");
    gcmp(c, idxStored, "TempBufferIndicesStored");
    c.expectMem(spr.temp.o + 0x12000, spr.temp.r + 0x12000, 0x8000,
                "postfx temp verts");
    c.expectMem(spr.indices.o, spr.indices.r, 0x800,
                "postfx temp indices");
}

} // namespace w23_wa03


// ==================================================================
// coremath/g05-cworld LOS/misc tier A sisa: 15 simbol.
// Fixture F1/F2/F3 proposal g05: fake entity pair (col-box),
// sektor global pair, fake pool pair. Ped LOS ber-collision
// TIDAK dipakai (AnimatePedColModelSkinned = cabang B di
// dalam SectorList menurut .md); ped list kosong/collision-off.
// ==================================================================
namespace w23_g05 {
using namespace w23;
namespace {

struct Ent {
    alignas(16) uint8_t buf[2][0xC68];
    alignas(16) uint8_t mat[2][0x50];
    alignas(16) uint8_t modelInfo[2][0x60];
    alignas(16) uint8_t colModel[2][0x38];
    alignas(16) uint8_t colData[2][0x58];
    alignas(16) uint8_t colBox[2][0x1C];
    alignas(16) uint8_t colSphere[2][0x14];
    alignas(16) uint8_t objInfo[2][0x20];
    void reset(int side, uint8_t type, Vec3 pos, int16_t model,
               Vec3 boxMin = {-1, -1, -1}, Vec3 boxMax = {1, 1, 1}) {
        std::memset(buf[side], 0, sizeof buf[side]);
        std::memset(mat[side], 0, sizeof mat[side]);
        std::memset(modelInfo[side], 0, sizeof modelInfo[side]);
        std::memset(colModel[side], 0, sizeof colModel[side]);
        std::memset(colData[side], 0, sizeof colData[side]);
        std::memset(colBox[side], 0, sizeof colBox[side]);
        std::memset(colSphere[side], 0, sizeof colSphere[side]);
        std::memset(objInfo[side], 0, sizeof objInfo[side]);
        put<Vec3>(buf[side], 0x08, pos);
        put<void*>(buf[side], 0x18, mat[side]);
        put<uint32_t>(buf[side], 0x28, 1u);  // bUsesCollision
        put<int16_t>(buf[side], 0x32, model);
        put<uint8_t>(buf[side], 0x5A, type);
        put<int8_t>(buf[side], 0x5EF, -1);  // vehicle special col
        put<void*>(buf[side], 0x1C4, objInfo[side]);
        put<float>(mat[side], 0x00, 1.f);
        put<float>(mat[side], 0x14, 1.f);
        put<float>(mat[side], 0x28, 1.f);
        put<Vec3>(mat[side], 0x30, pos);
        put<Vec3>(colModel[side], 0x00, boxMin);
        put<Vec3>(colModel[side], 0x0C, boxMax);
        put<Vec3>(colModel[side], 0x18, Vec3{0, 0, 0});
        put<float>(colModel[side], 0x24, 2.f);
        put<void*>(colModel[side], 0x30, colData[side]);
        put<int16_t>(colData[side], 0x00, 1);  // spheres
        put<int16_t>(colData[side], 0x02, 1);  // boxes
        put<void*>(colData[side], 0x08, colSphere[side]);
        put<void*>(colData[side], 0x10, colBox[side]);
        put<Vec3>(colSphere[side], 0x00, Vec3{0, 0, 0});
        put<float>(colSphere[side], 0x0C, 1.5f);
        put<Vec3>(colBox[side], 0x00, boxMin);
        put<Vec3>(colBox[side], 0x0C, boxMax);
        put<void*>(modelInfo[side], 0x30, colModel[side]);
    }
    void* p(int side) { return buf[side]; }
};

struct Node {
    void* item;
    void* next;
    void* prev;
};
void linkList(uint8_t* list, Node* nodes, void* const* items, int n) {
    put<void*>(list, 0, n ? static_cast<void*>(&nodes[0]) : nullptr);
    for (int i = 0; i < n; ++i) {
        nodes[i].item = items[i];
        nodes[i].next = i + 1 < n ? static_cast<void*>(&nodes[i + 1])
                                  : nullptr;
        nodes[i].prev = i ? static_cast<void*>(&nodes[i - 1]) : nullptr;
    }
}

struct WorldFix {
    G sectors, repeat, lod, scanCode, ignore, dead, tyres, bikers,
        spread, crossings, colCrossings, players, focus, modelPtrs,
        camVars, filledIdx, globePts, timerMs;
    bool init(dt::Ctx& c, const Side& o, const Side& r) {
        return gpair(c, o, r, "_ZN6CWorld11ms_aSectorsE", 0x38400,
                     sectors) &&
               gpair(c, o, r, "_ZN6CWorld17ms_aRepeatSectorsE", 0x1800,
                     repeat) &&
               gpair(c, o, r, "_ZN6CWorld15ms_aLodPtrListsE", 0x1C20,
                     lod) &&
               gpair(c, o, r, "_ZN6CWorld19ms_nCurrentScanCodeE", 2,
                     scanCode) &&
               gpair(c, o, r, "_ZN6CWorld13pIgnoreEntityE", 8, ignore) &&
               gpair(c, o, r, "_ZN6CWorld16bIncludeDeadPedsE", 1,
                     dead) &&
               gpair(c, o, r, "_ZN6CWorld16bIncludeCarTyresE", 1,
                     tyres) &&
               gpair(c, o, r, "_ZN6CWorld14bIncludeBikersE", 1,
                     bikers) &&
               gpair(c, o, r, "_ZN6CWorld17fWeaponSpreadRateE", 4,
                     spread) &&
               gpair(c, o, r,
                     "_ZN6CWorld27ms_iProcessLineNumCrossingsE", 4,
                     crossings) &&
               gpair(c, o, r,
                     "_ZN10CCollision27ms_iProcessLineNumCrossingsE", 4,
                     colCrossings) &&
               gpair(c, o, r, "_ZN6CWorld7PlayersE", 0x1D8 * 2,
                     players) &&
               gpair(c, o, r, "_ZN6CWorld13PlayerInFocusE", 1, focus) &&
               gpair(c, o, r, "_ZN10CModelInfo16ms_modelInfoPtrsE",
                     20000 * 8, modelPtrs) &&
               gpair(c, o, r, "gCurCamColVars", 1, camVars) &&
               gpair(c, o, r, "FilledColPointIndex", 4, filledIdx) &&
               gpair(c, o, r, "gaTempSphereColPoints", 32 * 0x2C,
                     globePts) &&
               gpair(c, o, r, "_ZN6CTimer22m_snTimeInMillisecondsE", 4,
                     timerMs);
    }
    // Reset global satu sisi; modelPtrs hanya entri yang dipakai
    // didaftarkan ulang oleh caller sesudah ini.
    void seedSide(int side) {
        bool rev = side != 0;
        std::memset(sectors.side(rev), 0, sectors.n);
        std::memset(repeat.side(rev), 0, repeat.n);
        std::memset(lod.side(rev), 0, lod.n);
        put<uint16_t>(scanCode.side(rev), 0, 7);
        put<void*>(ignore.side(rev), 0, nullptr);
        put<uint8_t>(dead.side(rev), 0, 0);
        put<uint8_t>(tyres.side(rev), 0, 0);
        put<uint8_t>(bikers.side(rev), 0, 0);
        put<float>(spread.side(rev), 0, 0.0f);
        put<uint32_t>(crossings.side(rev), 0, 0);
        put<uint32_t>(colCrossings.side(rev), 0, 0);
        std::memset(players.side(rev), 0, players.n);
        put<uint8_t>(focus.side(rev), 0, 0);
        put<uint8_t>(camVars.side(rev), 0, 5);
        put<int32_t>(filledIdx.side(rev), 0, 0);
        fillPat(globePts.side(rev), globePts.n, 91);
        put<uint32_t>(timerMs.side(rev), 0, 100000);
    }
    void regModel(int side, Ent& e, int16_t model) {
        put<void*>(modelPtrs.side(side != 0), model * 8,
                   e.modelInfo[side]);
    }
    // Sektor global untuk pos (0,0): index 60*120+60, repeat 204.
    uint8_t* sectorAt(int side) {
        return sectors.side(side != 0) + (60 * 120 + 60) * 0x10;
    }
    uint8_t* repeatAt(int side) {
        return repeat.side(side != 0) + 204 * 0x18;
    }
};

struct Outcome {
    bool ret = false;
    float dist = 0;
    int32_t entIdx = -2;
    uint8_t colPoint[0x2C] = {};
    uint8_t stored[0x2C] = {};
};
void makeLine(uint8_t* line, Vec3 a, Vec3 b) {
    std::memset(line, 0xA5, 0x20);
    put<Vec3>(line, 0x00, a);
    put<Vec3>(line, 0x10, b);
}
void cmpOutcome(dt::Ctx& c, const Outcome& a, const Outcome& b,
                const char* what) {
    c.check(a.ret == b.ret, what);
    c.expectF32(a.dist, b.dist, what);
    c.expectEq(a.entIdx, b.entIdx, what);
    c.expectMem(a.colPoint, b.colPoint, 0x2C, what);
    c.expectMem(a.stored, b.stored, 0x2C, what);
}
int32_t entIndex(void* p, Ent* const* ents, int n, int side) {
    if (!p) return -1;
    for (int i = 0; i < n; ++i)
        if (p == ents[i]->p(side)) return i;
    return -3;
}

} // namespace

DT_TEST(coremath, w23_g05_los_sector,
        "_ZN6CWorld27GetIsLineOfSightSectorClearER7CSectorR13CRepeatSectorRK8CColLinebbbbbbb",
        "_ZN6CWorld24ProcessLineOfSightSectorER7CSectorR13CRepeatSectorRK8CColLineR9CColPointRfRP7CEntitybbbbbbbb",
        "_ZN6CWorld28ProcessLineOfSightSectorListER8CPtrListRK8CColLineR9CColPointRfRP7CEntitybbb") {
    Side o{&c, false}, r{&c, true};
    WorldFix fix;
    if (!fix.init(c, o, r)) return;
    Ent building, vehicle, object, dummy, building2;
    Ent* all[] = {&building, &vehicle, &object, &dummy, &building2};
    struct Trial {
        bool b, v, p, ob, d, see, shoot;
        uint8_t objByte;
        uint8_t camVars;
        int ignoreIdx;
        uint16_t scanPreset;
        float spread;
        uint8_t dead, bikers;
    };
    const Trial trials[] = {
        {1, 1, 1, 1, 1, 0, 0, 2, 5, -1, 0, 0.0f, 0, 0},
        {1, 0, 0, 0, 0, 0, 0, 2, 5, -1, 0, 0.0f, 0, 0},
        {0, 1, 0, 0, 0, 0, 0, 2, 5, -1, 0, 0.0f, 0, 0},
        {0, 0, 0, 1, 0, 0, 1, 1, 5, -1, 0, 0.0f, 0, 0},  // cam ignore
        {0, 0, 0, 1, 0, 0, 1, 1, 15, -1, 0, 0.0f, 0, 0},
        {0, 0, 0, 1, 0, 0, 1, 3, 5, -1, 0, 0.0f, 0, 0},
        {0, 0, 0, 0, 1, 1, 0, 2, 5, -1, 0, 0.0f, 0, 0},
        {1, 1, 1, 1, 1, 0, 0, 2, 5, 0, 0, 0.0f, 0, 0},  // ignore bld
        {1, 1, 1, 1, 1, 0, 0, 2, 5, -1, 7, 0.0f, 0, 0},  // scan sama
        {1, 1, 1, 1, 1, 0, 0, 2, 5, -1, 0, 0.01f, 5, 7},
        {1, 1, 1, 1, 1, 0, 0, 2, 5, -1, 0, -1.5f, 0, 0},
        {0, 0, 0, 0, 0, 0, 0, 2, 5, -1, 0, 0.0f, 0, 0},
    };
    using ClearFn = bool (*)(void*, void*, const void*, bool, bool,
                             bool, bool, bool, bool, bool);
    using SectorFn = bool (*)(void*, void*, const void*, void*,
                              float&, void*&, bool, bool, bool, bool,
                              bool, bool, bool, bool);
    using ListFn = bool (*)(void*, const void*, void*, float&, void*&,
                            bool, bool, bool);
    for (const Trial& tr : trials) {
        Outcome out[2], listOut[2];
        bool clearRet[2];
        uint16_t scans[2][5];
        uint8_t deadAfter[2], bikersAfter[2];
        float spreadAfter[2];
        uint32_t crossAfter[2];
        for (int side = 0; side < 2; ++side) {
            const Side& s = side ? r : o;
            fix.seedSide(side);
            building.reset(side, 1, {0, 0, 0}, 411);
            vehicle.reset(side, 2, {0, 30, 0}, 412);   // miss
            object.reset(side, 4, {0, 0, 0}, 413);
            dummy.reset(side, 5, {0, 0, 0}, 414);
            building2.reset(side, 1, {0, -20, 0}, 411);
            for (Ent* e : all) fix.regModel(side, *e, 411);
            fix.regModel(side, vehicle, 412);
            fix.regModel(side, object, 413);
            fix.regModel(side, dummy, 414);
            put<uint8_t>(object.objInfo[side], 0x1E, tr.objByte);
            put<uint8_t>(fix.camVars.side(side != 0), 0, tr.camVars);
            put<float>(fix.spread.side(side != 0), 0, tr.spread);
            put<uint8_t>(fix.dead.side(side != 0), 0, tr.dead);
            put<uint8_t>(fix.bikers.side(side != 0), 0, tr.bikers);
            if (tr.ignoreIdx >= 0)
                put<void*>(fix.ignore.side(side != 0), 0,
                           all[tr.ignoreIdx]->p(side));
            if (tr.scanPreset)
                for (Ent* e : all)
                    put<uint16_t>(e->buf[side], 0x48, tr.scanPreset);
            alignas(16) uint8_t sector[0x10], repeat[0x18], line[0x20];
            std::memset(sector, 0, sizeof sector);
            std::memset(repeat, 0, sizeof repeat);
            Node nb[2], nv[1], no[1], nd[1];
            void* ib[] = {building.p(side), building2.p(side)};
            void* iv[] = {vehicle.p(side)};
            void* io[] = {object.p(side)};
            void* id[] = {dummy.p(side)};
            linkList(sector, nb, ib, 2);
            linkList(sector + 8, nd, id, 1);
            linkList(repeat, nv, iv, 1);
            linkList(repeat + 0x10, no, io, 1);
            makeLine(line, {0, -50, 0}, {0, 50, 0});
            clearRet[side] = s.fn<ClearFn>(
                "_ZN6CWorld27GetIsLineOfSightSectorClearER7CSectorR13CRepeatSectorRK8CColLinebbbbbbb")(
                sector, repeat, line, tr.b, tr.v, tr.p, tr.ob, tr.d,
                tr.see, tr.shoot);
            // Reset scan agar Process* melihat state awal sama.
            for (Ent* e : all)
                put<uint16_t>(e->buf[side], 0x48, tr.scanPreset);
            alignas(16) uint8_t colPoint[0x2C];
            fillPat(colPoint, sizeof colPoint, 99);
            float dist = 1.0f;
            void* ent = reinterpret_cast<void*>(
                static_cast<uintptr_t>(0x1234));
            out[side].ret = s.fn<SectorFn>(
                "_ZN6CWorld24ProcessLineOfSightSectorER7CSectorR13CRepeatSectorRK8CColLineR9CColPointRfRP7CEntitybbbbbbbb")(
                sector, repeat, line, colPoint, dist, ent, tr.b, tr.v,
                tr.p, tr.ob, tr.d, tr.see, tr.shoot, false);
            out[side].dist = dist;
            out[side].entIdx = entIndex(ent, all, 5, side);
            std::memcpy(out[side].colPoint, colPoint, 0x2C);
            for (int i = 0; i < 5; ++i)
                scans[side][i] =
                    get<uint16_t>(all[i]->buf[side], 0x48);
            deadAfter[side] = get<uint8_t>(fix.dead.side(side != 0), 0);
            bikersAfter[side] =
                get<uint8_t>(fix.bikers.side(side != 0), 0);
            spreadAfter[side] =
                get<float>(fix.spread.side(side != 0), 0);
            crossAfter[side] =
                get<uint32_t>(fix.crossings.side(side != 0), 0);
            // SectorList langsung: dua building, spread sama.
            for (Ent* e : all)
                put<uint16_t>(e->buf[side], 0x48, tr.scanPreset);
            fillPat(colPoint, sizeof colPoint, 99);
            dist = 1.0f;
            ent = reinterpret_cast<void*>(
                static_cast<uintptr_t>(0x1234));
            listOut[side].ret = s.fn<ListFn>(
                "_ZN6CWorld28ProcessLineOfSightSectorListER8CPtrListRK8CColLineR9CColPointRfRP7CEntitybbb")(
                sector, line, colPoint, dist, ent, tr.see, tr.shoot,
                true);
            listOut[side].dist = dist;
            listOut[side].entIdx = entIndex(ent, all, 5, side);
            std::memcpy(listOut[side].colPoint, colPoint, 0x2C);
        }
        c.check(clearRet[0] == clearRet[1], "g05 sector clear");
        cmpOutcome(c, out[0], out[1], "g05 los sector");
        cmpOutcome(c, listOut[0], listOut[1], "g05 los sectorlist");
        c.expectMem(scans[0], scans[1], sizeof scans[0], "g05 scans");
        c.expectEq(deadAfter[0], deadAfter[1], "g05 dead restore");
        c.expectEq(bikersAfter[0], bikersAfter[1], "g05 bikers restore");
        c.expectF32(spreadAfter[0], spreadAfter[1], "g05 spread restore");
        c.expectEq(crossAfter[0], crossAfter[1], "g05 crossings");
        // Bound colModel ter-restore sesudah spread.
        c.expectMem(building.colModel[0], building.colModel[1], 0x28,
                    "g05 bound restore");
    }
}

DT_TEST(coremath, w23_g05_world_vertical,
        "_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb",
        "_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly",
        "_ZN6CWorld25ProcessVerticalLineSectorER7CSectorR13CRepeatSectorRK8CColLineR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly",
        "_ZN6CWorld29ProcessVerticalLineSectorListER8CPtrListRK8CColLineR9CColPointRfRP7CEntitybP15CStoredCollPoly") {
    Side o{&c, false}, r{&c, true};
    WorldFix fix;
    if (!fix.init(c, o, r)) return;
    Ent building, vehicle, object, dummy;
    Ent* all[] = {&building, &vehicle, &object, &dummy};
    using LosFn = bool (*)(const Vec3&, const Vec3&, void*, void*&,
                           bool, bool, bool, bool, bool, bool, bool,
                           bool);
    using VertFn = bool (*)(const Vec3&, float, void*, void*&, bool,
                            bool, bool, bool, bool, bool, void*);
    using VertSectorFn = bool (*)(void*, void*, const void*, void*,
                                  void*&, bool, bool, bool, bool, bool,
                                  bool, void*);
    using VertListFn = bool (*)(void*, const void*, void*, float&,
                                void*&, bool, void*);
    struct Trial {
        Vec3 start, end;
        bool b, v, p, ob, d;
        bool withStored;
    };
    const Trial trials[] = {
        {{0, -50, 0}, {0, 50, 0}, 1, 1, 1, 1, 1, false},
        {{0, -50, 0}, {0, 50, 0}, 0, 1, 0, 0, 0, true},
        {{-80, -80, 0}, {80, 80, 0}, 1, 1, 1, 1, 1, false},
        {{30, -50, 0}, {30, 50, 0}, 1, 1, 1, 1, 1, false},  // miss
        {{0, 0, 50}, {0, 0, -50}, 1, 0, 0, 0, 0, true},
        {{0, 0, -50}, {0, 0, 50}, 1, 1, 1, 1, 1, false},
    };
    for (const Trial& tr : trials) {
        Outcome los[2], vert[2], vsec[2], vlist[2];
        uint16_t scanAfter[2];
        uint32_t crossAfter[2];
        for (int side = 0; side < 2; ++side) {
            const Side& s = side ? r : o;
            auto setup = [&]() {
                fix.seedSide(side);
                building.reset(side, 1, {0, 0, 0}, 411);
                vehicle.reset(side, 2, {0, 30, 0}, 412);
                object.reset(side, 4, {20, 0, 0}, 413);
                dummy.reset(side, 5, {-20, 0, 0}, 414);
                fix.regModel(side, building, 411);
                fix.regModel(side, vehicle, 412);
                fix.regModel(side, object, 413);
                fix.regModel(side, dummy, 414);
                Node nb[1], nv[1], no[1], nd[1];
                // Node storage harus hidup selama panggilan:
                // static per sisi.
                static Node snb[2][1], snv[2][1], sno[2][1], snd[2][1];
                void* ib[] = {building.p(side)};
                void* iv[] = {vehicle.p(side)};
                void* io[] = {object.p(side)};
                void* id[] = {dummy.p(side)};
                linkList(fix.sectorAt(side), snb[side], ib, 1);
                linkList(fix.sectorAt(side) + 8, snd[side], id, 1);
                linkList(fix.repeatAt(side), snv[side], iv, 1);
                linkList(fix.repeatAt(side) + 0x10, sno[side], io, 1);
                (void)nb; (void)nv; (void)no; (void)nd;
            };
            alignas(16) uint8_t colPoint[0x2C], stored[0x2C];
            auto runOne = [&](auto&& call, Outcome& out) {
                setup();
                fillPat(colPoint, sizeof colPoint, 99);
                fillPat(stored, sizeof stored, 98);
                void* ent = reinterpret_cast<void*>(
                    static_cast<uintptr_t>(0x1234));
                out.ret = call(colPoint, ent,
                               tr.withStored ? stored : nullptr);
                out.entIdx = entIndex(ent, all, 4, side);
                std::memcpy(out.colPoint, colPoint, 0x2C);
                std::memcpy(out.stored, stored, 0x2C);
            };
            runOne(
                [&](uint8_t* cp, void*& ent, uint8_t*) {
                    return s.fn<LosFn>(
                        "_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7CEntitybbbbbbbb")(
                        tr.start, tr.end, cp, ent, tr.b, tr.v, tr.p,
                        tr.ob, tr.d, false, false, false);
                },
                los[side]);
            scanAfter[side] =
                get<uint16_t>(fix.scanCode.side(side != 0), 0);
            crossAfter[side] =
                get<uint32_t>(fix.crossings.side(side != 0), 0);
            runOne(
                [&](uint8_t* cp, void*& ent, uint8_t* st) {
                    return s.fn<VertFn>(
                        "_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly")(
                        Vec3{tr.start.x, tr.start.y, 50.0f}, -50.0f, cp,
                        ent, tr.b, tr.v, tr.p, tr.ob, tr.d, false, st);
                },
                vert[side]);
            alignas(16) uint8_t line[0x20];
            makeLine(line, {0, 0, 50}, {0, 0, -50});
            runOne(
                [&](uint8_t* cp, void*& ent, uint8_t* st) {
                    return s.fn<VertSectorFn>(
                        "_ZN6CWorld25ProcessVerticalLineSectorER7CSectorR13CRepeatSectorRK8CColLineR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly")(
                        fix.sectorAt(side), fix.repeatAt(side), line, cp,
                        ent, tr.b, tr.v, tr.p, tr.ob, tr.d, false, st);
                },
                vsec[side]);
            float listDist = 1.0f;
            runOne(
                [&](uint8_t* cp, void*& ent, uint8_t* st) {
                    listDist = 1.0f;
                    return s.fn<VertListFn>(
                        "_ZN6CWorld29ProcessVerticalLineSectorListER8CPtrListRK8CColLineR9CColPointRfRP7CEntitybP15CStoredCollPoly")(
                        fix.sectorAt(side), line, cp, listDist, ent,
                        false, st);
                },
                vlist[side]);
            vlist[side].dist = listDist;
        }
        cmpOutcome(c, los[0], los[1], "g05 process LOS");
        cmpOutcome(c, vert[0], vert[1], "g05 process vertical");
        cmpOutcome(c, vsec[0], vsec[1], "g05 vertical sector");
        cmpOutcome(c, vlist[0], vlist[1], "g05 vertical list");
        c.expectEq(scanAfter[0], scanAfter[1], "g05 scan advance");
        c.expectEq(crossAfter[0], crossAfter[1], "g05 crossings world");
    }
}

DT_TEST(coremath, w23_g05_globe,
        "_ZN6CWorld38ProcessVerticalLine_FillGlobeColPointsERK7CVectorfRP7CEntitybbbbbbP15CStoredCollPoly",
        "_ZN6CWorld44ProcessVerticalLineSector_FillGlobeColPointsER7CSectorR13CRepeatSectorRK8CColLineRP7CEntitybbbbbbP15CStoredCollPoly",
        "_ZN6CWorld48ProcessVerticalLineSectorList_FillGlobeColPointsER8CPtrListRK8CColLineRP7CEntitybP15CStoredCollPoly") {
    Side o{&c, false}, r{&c, true};
    WorldFix fix;
    if (!fix.init(c, o, r)) return;
    // Dua box bertumpuk di xy sama: z 8..10 dan z 2..4.
    Ent upper, lower, sideEnt;
    Ent* all[] = {&upper, &lower, &sideEnt};
    using GlobeFn = bool (*)(const Vec3&, float, void*&, bool, bool,
                             bool, bool, bool, bool, void*);
    using GlobeSectorFn = bool (*)(void*, void*, const void*, void*&,
                                   bool, bool, bool, bool, bool, bool,
                                   void*);
    using GlobeListFn = bool (*)(void*, const void*, void*&, bool,
                                 void*);
    struct Trial {
        float startZ, endZ;
        bool b, v, p, ob, d;
    };
    const Trial trials[] = {
        {50, -50, 1, 1, 1, 1, 1},
        {-50, 50, 1, 0, 0, 0, 0},
        {50, -50, 0, 0, 0, 0, 0},
        {5, -50, 1, 1, 1, 1, 1},
    };
    for (const Trial& tr : trials) {
        bool ret[2], retSec[2], retList[2];
        int32_t filled[2], filledSec[2], filledList[2];
        int32_t entIdx[2];
        uint8_t pts[2][32 * 0x2C];
        uint16_t scans[2][3];
        for (int side = 0; side < 2; ++side) {
            const Side& s = side ? r : o;
            auto setup = [&]() {
                fix.seedSide(side);
                upper.reset(side, 1, {0, 0, 9}, 411, {-1, -1, -1},
                            {1, 1, 1});
                lower.reset(side, 1, {0, 0, 3}, 411, {-1, -1, -1},
                            {1, 1, 1});
                sideEnt.reset(side, 4, {20, 0, 5}, 413);
                fix.regModel(side, upper, 411);
                fix.regModel(side, lower, 411);
                fix.regModel(side, sideEnt, 413);
                static Node snb[2][2], sno[2][1];
                void* ib[] = {upper.p(side), lower.p(side)};
                void* io[] = {sideEnt.p(side)};
                linkList(fix.sectorAt(side), snb[side], ib, 2);
                linkList(fix.repeatAt(side) + 0x10, sno[side], io, 1);
            };
            setup();
            void* ent = reinterpret_cast<void*>(
                static_cast<uintptr_t>(0x1234));
            ret[side] = s.fn<GlobeFn>(
                "_ZN6CWorld38ProcessVerticalLine_FillGlobeColPointsERK7CVectorfRP7CEntitybbbbbbP15CStoredCollPoly")(
                Vec3{0, 0, tr.startZ}, tr.endZ, ent, tr.b, tr.v, tr.p,
                tr.ob, tr.d, false, nullptr);
            entIdx[side] = entIndex(ent, all, 3, side);
            filled[side] = get<int32_t>(fix.filledIdx.side(side != 0), 0);
            std::memcpy(pts[side], fix.globePts.side(side != 0),
                        sizeof pts[side]);
            for (int i = 0; i < 3; ++i)
                scans[side][i] = get<uint16_t>(all[i]->buf[side], 0x48);
            alignas(16) uint8_t line[0x20];
            makeLine(line, {0, 0, tr.startZ}, {0, 0, tr.endZ});
            setup();
            ent = reinterpret_cast<void*>(
                static_cast<uintptr_t>(0x1234));
            retSec[side] = s.fn<GlobeSectorFn>(
                "_ZN6CWorld44ProcessVerticalLineSector_FillGlobeColPointsER7CSectorR13CRepeatSectorRK8CColLineRP7CEntitybbbbbbP15CStoredCollPoly")(
                fix.sectorAt(side), fix.repeatAt(side), line, ent, tr.b,
                tr.v, tr.p, tr.ob, tr.d, false, nullptr);
            filledSec[side] =
                get<int32_t>(fix.filledIdx.side(side != 0), 0);
            setup();
            ent = reinterpret_cast<void*>(
                static_cast<uintptr_t>(0x1234));
            retList[side] = s.fn<GlobeListFn>(
                "_ZN6CWorld48ProcessVerticalLineSectorList_FillGlobeColPointsER8CPtrListRK8CColLineRP7CEntitybP15CStoredCollPoly")(
                fix.sectorAt(side), line, ent, false, nullptr);
            filledList[side] =
                get<int32_t>(fix.filledIdx.side(side != 0), 0);
        }
        c.check(ret[0] == ret[1], "g05 globe ret");
        c.check(retSec[0] == retSec[1], "g05 globe sector ret");
        c.check(retList[0] == retList[1], "g05 globe list ret");
        c.expectEq(filled[0], filled[1], "g05 globe filled");
        c.expectEq(filledSec[0], filledSec[1], "g05 globe sector filled");
        c.expectEq(filledList[0], filledList[1], "g05 globe list filled");
        c.expectEq(entIdx[0], entIdx[1], "g05 globe entity untouched");
        c.expectMem(pts[0], pts[1], sizeof pts[0], "g05 globe points");
        c.expectMem(scans[0], scans[1], sizeof scans[0],
                    "g05 globe scans");
    }
}

namespace {
// Fake pool pair: header 0x20 (storage+0, flags+8, size+0x10).
struct FakePool {
    alignas(16) uint8_t header[2][0x20];
    alignas(16) uint8_t storage[2][0xC68 * 6];
    int8_t flags[2][6];
    G global;
    void* saved[2] = {nullptr, nullptr};
    bool init(dt::Ctx& c, const Side& o, const Side& r,
              const char* mangled) {
        if (!gpair(c, o, r, mangled, 8, global)) return false;
        saved[0] = get<void*>(global.o, 0);
        saved[1] = get<void*>(global.r, 0);
        return true;
    }
    void install(int side, int32_t size) {
        std::memset(header[side], 0, 0x20);
        put<void*>(header[side], 0, storage[side]);
        put<void*>(header[side], 8, flags[side]);
        put<int32_t>(header[side], 0x10, size);
        put<void*>(global.side(side != 0), 0, header[side]);
    }
    void restore() {
        put<void*>(global.o, 0, saved[0]);
        put<void*>(global.r, 0, saved[1]);
    }
    uint8_t* slot(int side, int i, size_t stride) {
        return storage[side] + i * stride;
    }
};
int g_vslot41Calls = 0;
void stubVslot41(void*, void*) { ++g_vslot41Calls; }
void* g_recVtable[64];
void initRecVtable() {
    static bool done = false;
    if (done) return;
    done = true;
    for (auto& s : g_recVtable) s = reinterpret_cast<void*>(&stubVslot41);
}
} // namespace

DT_TEST(coremath, w23_g05_misc_pools,
        "_ZN6CWorld31RemoveReferencesToDeletedObjectEP7CEntity",
        "_ZN6CWorld31RepositionCertainDynamicObjectsEv",
        "_ZN6CWorld19RepositionOneObjectEP7CEntity") {
    Side o{&c, false}, r{&c, true};
    WorldFix fix;
    if (!fix.init(c, o, r)) return;
    initRecVtable();
    FakePool pedPool, vehPool, objPool, dummyPool;
    if (!pedPool.init(c, o, r, "_ZN6CPools11ms_pPedPoolE") ||
        !vehPool.init(c, o, r, "_ZN6CPools15ms_pVehiclePoolE") ||
        !objPool.init(c, o, r, "_ZN6CPools14ms_pObjectPoolE") ||
        !dummyPool.init(c, o, r, "_ZN6CPools13ms_pDummyPoolE"))
        return;
    // MI_* kedua sisi: ground=900, lamp=901, buoy=902, sisa unik.
    const char* miNames[] = {
        "MI_PARKINGMETER", "MI_PHONEBOOTH1", "MI_WASTEBIN", "MI_BIN",
        "MI_POSTBOX1", "MI_NEWSSTAND", "MI_TRAFFICCONE", "MI_DUMP1",
        "MI_ROADWORKBARRIER1", "MI_ROADBLOCKFUCKEDCAR1",
        "MI_ROADBLOCKFUCKEDCAR2", "MI_BUSSIGN1", "MI_NOPARKINGSIGN1",
        "MI_PHONESIGN", "MI_FIRE_HYDRANT", "MI_BOLLARDLIGHT",
        "MI_PARKTABLE", "MI_PARKINGMETER2", "MI_TELPOLE02",
        "MI_PARKBENCH", "MI_BARRIER1", "MI_SINGLESTREETLIGHTS1",
        "MI_SINGLESTREETLIGHTS2", "MI_SINGLESTREETLIGHTS3",
        "MI_TRAFFICLIGHTS_MIAMI", "MI_TRAFFICLIGHTS_VEGAS",
        "MI_TRAFFICLIGHTS_TWOVERTICAL", "MI_TRAFFICLIGHTS_3",
        "MI_TRAFFICLIGHTS_4", "MI_TRAFFICLIGHTS_5", "MI_MLAMPPOST",
        "MI_STREETLAMP1", "MI_STREETLAMP2", "MI_BUOY",
    };
    for (size_t i = 0; i < sizeof(miNames) / sizeof(miNames[0]); ++i) {
        uint16_t v = std::strcmp(miNames[i], "MI_BIN") == 0 ? 900
                     : std::strcmp(miNames[i], "MI_STREETLAMP1") == 0
                         ? 901
                     : std::strcmp(miNames[i], "MI_BUOY") == 0 ? 902
                                                                : 910 + i;
        if (uint8_t* p = o.sym(miNames[i])) put<uint16_t>(p, 0, v);
        if (uint8_t* p = r.sym(miNames[i])) put<uint16_t>(p, 0, v);
    }
    Ent target, floorEnt, groundEnt, lampEnt, buoyEnt, skipEnt,
        flagEnt;
    auto setupWorld = [&](int side, bool withFloor) {
        fix.seedSide(side);
        floorEnt.reset(side, 1, {0, 0, 0}, 411);
        fix.regModel(side, floorEnt, 411);
        if (withFloor) {
            static Node snb[2][1];
            void* ib[] = {floorEnt.p(side)};
            linkList(fix.sectorAt(side), snb[side], ib, 1);
        }
    };
    // --- RepositionOneObject varian model/flags/lantai ---
    struct RepoTrial {
        Ent* ent;
        int16_t model;
        uint16_t flags;
        bool withFloor;
        Vec3 pos;
    };
    const RepoTrial repoTrials[] = {
        {&groundEnt, 900, 0, true, {0, 0, 10}},
        {&groundEnt, 900, 0, false, {0, 0, 10}},
        {&flagEnt, 903, 0x800, true, {0, 0, 10}},
        {&lampEnt, 901, 0, true, {0, 0, 10}},
        {&lampEnt, 901, 0, false, {0, 0, 10}},
        {&buoyEnt, 902, 0, true, {0, 0, 10}},
        {&skipEnt, 904, 0, true, {0, 0, 10}},
    };
    for (const RepoTrial& tr : repoTrials) {
        float tz[2];
        uint8_t matBytes[2][0x50];
        for (int side = 0; side < 2; ++side) {
            const Side& s = side ? r : o;
            setupWorld(side, tr.withFloor);
            tr.ent->reset(side, 4, tr.pos, tr.model, {-1, -1, -2},
                          {1, 1, 2});
            fix.regModel(side, *tr.ent, tr.model);
            put<uint16_t>(tr.ent->modelInfo[side], 0x2C, tr.flags);
            s.fn<void (*)(void*)>(
                "_ZN6CWorld19RepositionOneObjectEP7CEntity")(
                tr.ent->p(side));
            tz[side] = get<float>(tr.ent->mat[side], 0x38);
            std::memcpy(matBytes[side], tr.ent->mat[side], 0x50);
        }
        c.expectF32(tz[0], tz[1], "g05 reposition tz");
        c.expectMem(matBytes[0], matBytes[1], 0x50,
                    "g05 reposition matrix");
    }
    // --- RepositionCertainDynamicObjects: dummy pool ---
    {
        float tz[2][4];
        for (int side = 0; side < 2; ++side) {
            const Side& s = side ? r : o;
            setupWorld(side, true);
            dummyPool.install(side, 4);
            // Slot dummy 0x60: entity header saja; modelInfo
            // didaftarkan terpisah per model.
            groundEnt.reset(side, 5, {0, 0, 10}, 900, {-1, -1, -2},
                            {1, 1, 2});
            skipEnt.reset(side, 5, {0, 0, 10}, 904, {-1, -1, -2},
                          {1, 1, 2});
            fix.regModel(side, groundEnt, 900);
            fix.regModel(side, skipEnt, 904);
            for (int i = 0; i < 4; ++i) {
                dummyPool.flags[side][i] = i == 2 ? -1 : 0;
                uint8_t* slot = dummyPool.slot(side, i, 0x60);
                std::memset(slot, 0, 0x60);
                Ent& src = i % 2 ? skipEnt : groundEnt;
                std::memcpy(slot, src.buf[side], 0x60);
                put<void*>(slot, 0x18, src.mat[side]);
            }
            s.fn<void (*)()>(
                "_ZN6CWorld31RepositionCertainDynamicObjectsEv")();
            for (int i = 0; i < 4; ++i) {
                Ent& src = i % 2 ? skipEnt : groundEnt;
                tz[side][i] = get<float>(src.mat[side], 0x38);
            }
        }
        c.expectMem(tz[0], tz[1], sizeof tz[0],
                    "g05 reposition certain tz");
    }
    // --- RemoveReferencesToDeletedObject: tiga pool ---
    {
        int32_t recCount[2][3];
        int32_t recKind[2][3][6];
        int32_t pedRefKind[2];
        int vslotCalls[2];
        for (int side = 0; side < 2; ++side) {
            const Side& s = side ? r : o;
            fix.seedSide(side);
            target.reset(side, 4, {0, 0, 0}, 413);
            pedPool.install(side, 3);
            vehPool.install(side, 2);
            objPool.install(side, 2);
            auto fillSlot = [&](FakePool& pool, int i, size_t stride,
                                uint8_t type) {
                pool.flags[side][i] = 0;
                uint8_t* slot = pool.slot(side, i, stride);
                std::memset(slot, 0, stride);
                put<void*>(slot, 0, g_recVtable);
                put<uint8_t>(slot, 0x5A, type);
                // Collision records: [target, other, target]
                put<uint8_t>(slot, 0xE9, 3);
                put<void*>(slot, 0xF0, target.p(side));
                put<void*>(slot, 0xF8, floorEnt.p(side));
                put<void*>(slot, 0x100, target.p(side));
                return slot;
            };
            uint8_t* ped0 = fillSlot(pedPool, 0, 0x9C8, 3);
            uint8_t* ped1 = fillSlot(pedPool, 1, 0x9C8, 3);
            pedPool.flags[side][2] = -1;  // slot bebas
            put<void*>(ped0, 0x6D8, target.p(side));
            put<void*>(ped1, 0x6D8, floorEnt.p(side));
            fillSlot(vehPool, 0, 0xC68, 2);
            fillSlot(vehPool, 1, 0xC68, 2);
            fillSlot(objPool, 0, 0x220, 4);
            // Target sendiri di object pool: harus dilewati.
            objPool.flags[side][1] = 0;
            uint8_t* obj1 = objPool.slot(side, 1, 0x220);
            std::memcpy(obj1, target.buf[side], 0x220);
            put<uint8_t>(obj1, 0xE9, 1);
            put<void*>(obj1, 0xF0, target.p(side));
            g_vslot41Calls = 0;
            s.fn<void (*)(void*)>(
                "_ZN6CWorld31RemoveReferencesToDeletedObjectEP7CEntity")(
                target.p(side));
            vslotCalls[side] = g_vslot41Calls;
            FakePool* pools[3] = {&pedPool, &vehPool, &objPool};
            size_t strides[3] = {0x9C8, 0xC68, 0x220};
            for (int pi = 0; pi < 3; ++pi) {
                uint8_t* slot = pools[pi]->slot(side, 0, strides[pi]);
                recCount[side][pi] = get<uint8_t>(slot, 0xE9);
                for (int i = 0; i < 6; ++i) {
                    void* p = get<void*>(slot, 0xF0 + i * 8);
                    recKind[side][pi][i] =
                        p == target.p(side) ? 1
                        : p == floorEnt.p(side) ? 2
                                                : 0;
                }
            }
            void* pr = get<void*>(ped0, 0x6D8);
            pedRefKind[side] = pr == nullptr ? 0 : 1;
            (void)ped1;
        }
        c.expectMem(recCount[0], recCount[1], sizeof recCount[0],
                    "g05 remove refs count");
        c.expectMem(recKind[0], recKind[1], sizeof recKind[0],
                    "g05 remove refs records");
        c.expectEq(pedRefKind[0], pedRefKind[1], "g05 ped ref null");
        c.expectEq(vslotCalls[0], vslotCalls[1], "g05 vslot41 calls");
    }
    pedPool.restore();
    vehPool.restore();
    objPool.restore();
    dummyPool.restore();
}

namespace {
int32_t stubTaskType(void* task) {
    return get<int32_t>(task, 0x18);
}
void* g_taskVtable[16];
void initTaskVtable() {
    static bool done = false;
    if (done) return;
    done = true;
    for (auto& s : g_taskVtable)
        s = reinterpret_cast<void*>(&stubTaskType);
}
} // namespace

DT_TEST(coremath, w23_g05_chase_target,
        "_ZN6CWorld37CallOffChaseForAreaSectorListVehiclesER8CPtrListffffffff",
        "_ZN6CWorld25FindUnsuspectingTargetPedE7CVectorS0_") {
    Side o{&c, false}, r{&c, true};
    WorldFix fix;
    if (!fix.init(c, o, r)) return;
    initTaskVtable();
    FakePool pedPool;
    if (!pedPool.init(c, o, r, "_ZN6CPools11ms_pPedPoolE")) return;
    Ent veh[6], playerPed, playerVeh;
    Ent* vehPtrs[] = {&veh[0], &veh[1], &veh[2],
                      &veh[3], &veh[4], &veh[5]};
    // --- CallOffChase kendaraan ---
    {
        uint8_t fields[2][6][16];
        uint16_t scans[2][6];
        for (int side = 0; side < 2; ++side) {
            const Side& s = side ? r : o;
            fix.seedSide(side);
            playerPed.reset(side, 3, {0, 0, 0}, 415);
            playerVeh.reset(side, 2, {5, 5, 0}, 412);
            put<void*>(playerPed.buf[side], 0x708, playerVeh.p(side));
            put<void*>(fix.players.side(side != 0), 0,
                       playerPed.p(side));
            struct VSpec {
                Vec3 pos;
                uint8_t chase, modelByte;
                Vec3 speed;
                bool isPlayer;
            };
            const VSpec specs[6] = {
                {{10, 10, 0}, 1, 2, {3, 4, 0}, false},   // overlap
                {{-10, -10, 0}, 1, 52, {-3, -4, 0}, false},
                {{100, 0, 0}, 1, 2, {3, 4, 0}, false},   // luar ext
                {{10, 10, 0}, 0, 2, {3, 4, 0}, false},   // flag off
                {{10, 10, 0}, 1, 7, {3, 4, 0}, false},   // modelByte
                {{5, 5, 0}, 1, 2, {3, 4, 0}, true},      // player veh
            };
            Node nodes[6];
            void* items[6];
            for (int i = 0; i < 6; ++i) {
                veh[i].reset(side, 2, specs[i].pos, 412);
                fix.regModel(side, veh[i], 412);
                put<uint8_t>(veh[i].buf[side], 0x568, specs[i].chase);
                put<uint8_t>(veh[i].buf[side], 0x4EA,
                             specs[i].modelByte);
                put<Vec3>(veh[i].buf[side], 0x68, specs[i].speed);
                items[i] = specs[i].isPlayer ? playerVeh.p(side)
                                             : veh[i].p(side);
                if (specs[i].isPlayer) {
                    put<uint8_t>(playerVeh.buf[side], 0x568, 1);
                    put<uint8_t>(playerVeh.buf[side], 0x4EA, 2);
                    put<Vec3>(playerVeh.buf[side], 0x68, {3, 4, 0});
                    fix.regModel(side, playerVeh, 412);
                }
            }
            alignas(16) uint8_t list[8];
            linkList(list, nodes, items, 6);
            s.fn<void (*)(void*, float, float, float, float, float,
                          float, float, float)>(
                "_ZN6CWorld37CallOffChaseForAreaSectorListVehiclesER8CPtrListffffffff")(
                list, -20, -20, 20, 20, -30, -30, 30, 30);
            for (int i = 0; i < 6; ++i) {
                Ent& e = i == 5 ? playerVeh : veh[i];
                std::memcpy(fields[side][i], e.buf[side] + 0x68, 12);
                fields[side][i][12] = get<uint8_t>(e.buf[side], 0x4EB);
                uint32_t t = get<uint32_t>(e.buf[side], 0x4EC);
                std::memcpy(fields[side][i] + 13, &t, 3);
                scans[side][i] = get<uint16_t>(e.buf[side], 0x48);
            }
        }
        c.expectMem(fields[0], fields[1], sizeof fields[0],
                    "g05 chase vehicle fields");
        c.expectMem(scans[0], scans[1], sizeof scans[0],
                    "g05 chase scans");
        (void)vehPtrs;
    }
    // --- FindUnsuspectingTargetPed: ped pool ---
    {
        int32_t resultIdx[2];
        bool reverseNull[2];
        for (int side = 0; side < 2; ++side) {
            const Side& s = side ? r : o;
            fix.seedSide(side);
            pedPool.install(side, 6);
            struct PSpec {
                Vec3 pos;
                uint8_t state548;
                int32_t pedState, pedType, taskType;
                bool hasTask;
            };
            const PSpec specs[6] = {
                {{10, 0, 0}, 1, 0, 4, 100, true},    // kandidat jauh
                {{5, 0, 0}, 1, 0, 7, 100, true},     // kandidat dekat
                {{3, 0, 0}, 0, 0, 4, 100, true},     // state off
                {{2, 0, 0}, 1, 54, 4, 100, true},    // mati
                {{1, 0, 0}, 1, 0, 6, 100, true},     // type 6
                {{4, 0, 0}, 1, 0, 4, 0x390, true},   // task 0x390
            };
            alignas(16) static uint8_t intel[2][6][0x80];
            alignas(16) static uint8_t task[2][6][0x80];
            alignas(16) static uint8_t mat[2][6][0x50];
            for (int i = 0; i < 6; ++i) {
                pedPool.flags[side][i] = 0;
                uint8_t* slot = pedPool.slot(side, i, 0x9C8);
                std::memset(slot, 0, 0x9C8);
                put<Vec3>(slot, 0x08, specs[i].pos);
                put<void*>(slot, 0x18, mat[side][i]);
                put<uint8_t>(slot, 0x5A, 3);
                std::memset(mat[side][i], 0, 0x50);
                put<float>(mat[side][i], 0x00, 1.f);
                put<float>(mat[side][i], 0x14, 1.f);
                put<float>(mat[side][i], 0x28, 1.f);
                put<Vec3>(mat[side][i], 0x30, specs[i].pos);
                // up column xy/yy/zy = +y agar dot>0 untuk dir +y
                put<float>(mat[side][i], 0x10, 0.f);
                put<float>(mat[side][i], 0x14, 1.f);
                put<float>(mat[side][i], 0x18, 0.f);
                put<uint8_t>(slot, 0x548, specs[i].state548);
                put<int32_t>(slot, 0x54C, specs[i].pedState);
                put<int32_t>(slot, 0x720, specs[i].pedType);
                std::memset(intel[side][i], 0, 0x80);
                std::memset(task[side][i], 0, 0x80);
                put<void*>(task[side][i], 0, g_taskVtable);
                put<int32_t>(task[side][i], 0x18, specs[i].taskType);
                if (specs[i].hasTask)
                    put<void*>(intel[side][i], 8, task[side][i]);
                put<void*>(slot, 0x538, intel[side][i]);
            }
            void* ret = s.fn<void* (*)(Vec3, Vec3)>(
                "_ZN6CWorld25FindUnsuspectingTargetPedE7CVectorS0_")(
                Vec3{0, 0, 0}, Vec3{0, 100, 0});
            resultIdx[side] = -1;
            for (int i = 0; i < 6; ++i)
                if (ret == pedPool.slot(side, i, 0x9C8))
                    resultIdx[side] = i;
            // Arah berlawanan: dot negatif, tidak ada target.
            void* ret2 = s.fn<void* (*)(Vec3, Vec3)>(
                "_ZN6CWorld25FindUnsuspectingTargetPedE7CVectorS0_")(
                Vec3{0, 0, 0}, Vec3{0, -100, 0});
            reverseNull[side] = ret2 == nullptr;
        }
        c.expectEq(resultIdx[0], resultIdx[1], "g05 target ped index");
        c.check(resultIdx[0] >= 0, "g05 target ped found");
        c.check(reverseNull[0] == reverseNull[1],
                "g05 target ped reverse");
    }
    pedPool.restore();
}

} // namespace w23_g05


// ---- worldaudio/06-audio-vehicle kelas L sisa (21) --------------
// Binding TERAMATI dari source: entity rev membaca hardware/
// manager/statik rev-nya sendiri, tetapi RequestNewSound/
// CancelSoundsInBankSlot/AreSounds* di-asm-label ke fungsi ORIG
// (self = manager rev; di dalamnya AEAudioHardware = orig), dan
// twin-loop skid rev meminta ke manager ORIG bersama. Fixture:
// hardware+manager+loader palsu per sisi di-seed identik
// (m_bEffectsLoadingDisabled=1 -> LoadSoundBank no-op, bank
// "loaded" = entri LoadedBankData fabrikasi), tabel
// m_pAudioEventVolumes palsu sama dipasang ke dua sisi, kamera/
// timer/weather per sisi, rand di-reseed per sisi. Observasi:
// entity ternormalisasi (SoundPtr -> indeks slot manager),
// manager ternormalisasi (slot twin-loop dipisah karena rev
// menulisnya ke manager orig), hardware orig (virtual-channel
// settings ditulis RequestNewSound orig di kedua run), arena
// vehicle/params, statik kelas. PlayAircraftSound soundType di
// luar 1..5/7 meminta scratch tak terinisialisasi (quirk) ->
// tidak dipakai; soundType 0/6 dibuang dari sweep.
namespace w23_wa06 {
using namespace w23;
namespace {

constexpr size_t kEnt = 0x310, kMgr = 0x9AE0, kHw = 0xD98;
constexpr size_t kArena = 0x2000;
alignas(16) uint8_t g_ent[2][kEnt];
alignas(16) uint8_t g_arena[kArena];
alignas(16) uint8_t g_loader[2][0x50];
alignas(16) uint8_t g_bankData[2][64 * 0x20];
alignas(16) uint8_t g_soundData[2][64 * 64 * 0x20];
int8_t g_volumes[512];

uint8_t* veh() { return g_arena; }              // 0x000 vehicle
uint8_t* prm() { return g_arena + 0xD00; }      // cVehicleParams
uint8_t* trn() { return g_arena + 0xD80; }      // transmission
uint8_t* mat() { return g_arena + 0xE00; }      // matrix
uint8_t* carr() { return g_arena + 0x1000; }    // carriage
uint8_t* refNodes() { return g_arena + 0x1800; } // CReference[32]

struct Cfg {
    int8_t audioType = 0;
    int16_t playerBank = 0x45, dummyBank = 0x41, dummySlot = 20;
    int8_t hornType = 3;
    float hornPitch = 1.1f, hornVolume = -20.f;
    int8_t state = 0;
    uint8_t wrecked = 0, usesSiren = 1, hornOn = 0, sirenOn = 0,
            fastSirenOn = 0, nitroLast = 0;
    float fadeIn = 0.f, fadeOut = 1.f, rotorFreq = -1.f;
    float dummyVol = -100.f, dummyFreq = -1.f, nitroRatio = -1.f;
    float movingSmooth = 0.f, eventVol = -3.f;
    int16_t surfaceID = -1, flatID = -1;
    int16_t acThis = -1, acLast = -1, acPercent = 0;
    uint32_t timeACStopped = 0;
    // loaded banks: (bank, slot) pairs, -1 terminated
    int16_t loaded[12][2] = {{0x8A, 0x13}, {0x27, 2}, {0x4A, 0x11},
                             {0x8F, 5},    {0x45, 0x28}, {0x41, 20},
                             {0x0D, 0x12}, {-1, -1}};
    // preset in-use manager sounds: engine idx (0..11), or
    // 100=horn 101=siren 102=fastSiren 103=flat 104=surface;
    // mgr slot, bankSlot, soundID, length
    int16_t preset[8][5] = {{-1, 0, 0, 0, 0}};
    int16_t skidFirst = -1, skidSecond = -1; // mgrO slots or -1
    uint8_t skidInUse = 0;
    int16_t model = 411;
    float vehSpeed75C = 0.11f, rotorA68 = 0.11f, propC04 = 0.17f;
    float health = 1000.f, gas = 0.5f, brake = 0.f;
    uint64_t vehFlags = 0x10; // engine on
    uint8_t infoByte = 0x10;
    int8_t sirenByte56D = -1;
    int16_t alarm59C = 0;
    uint32_t hornCounter = 0;
    float fSpeed = 10.f;
    int16_t thisAccel = 200, thisBrake = 0;
    float camX = 0.f;
    uint32_t timer = 100000;
    int16_t dummySlotsBank[10] = {-1, -1, -1, -1, -1,
                                  -1, -1, -1, -1, -1};
    int16_t dummySlotsUsers[10] = {0};
    int16_t nextDummySlot = 0;
    // vehicle field pokes applied after default seed:
    // (offset, kind 0=u8 1=i16 2=i32 3=f32 4=u64, bits)
    struct Poke { uint16_t off; uint8_t kind; uint64_t bits; };
    Poke pokes[10] = {{0, 0, 0}};
    int nPokes = 0;
    void pokeF(uint16_t off, float v) {
        uint32_t b; std::memcpy(&b, &v, 4);
        pokes[nPokes++] = {off, 3, b};
    }
    void pokeI(uint16_t off, int32_t v) {
        pokes[nPokes++] = {off, 2, static_cast<uint32_t>(v)};
    }
    void pokeS(uint16_t off, int16_t v) {
        pokes[nPokes++] = {off, 1, static_cast<uint16_t>(v)};
    }
    void pokeB(uint16_t off, uint8_t v) {
        pokes[nPokes++] = {off, 0, v};
    }
};

struct Fix {
    dt::Ctx* c = nullptr;
    uint8_t* hw[2] = {};
    uint8_t* mgr[2] = {};
    G volumes{}, timer{}, pauseTimer{}, frameCtr{}, weather{},
        camera{}, pEmpty{};
    G statics[6]; // playerDriver, attached, dummySlots,
                  // settingsForRadio, nextSlot, heliDisabled
    bool ok = false;
    explicit Fix(dt::Ctx& ctx) : c(&ctx) {
        Side o{&ctx, false}, r{&ctx, true};
        hw[0] = o.sym("AEAudioHardware");
        hw[1] = r.sym("AEAudioHardware");
        mgr[0] = o.sym("AESoundManager");
        mgr[1] = r.sym("AESoundManager");
        ok = hw[0] && hw[1] && mgr[0] && mgr[1];
        if (!ok) ctx.check(false, "wa06 audio globals");
        gpair(ctx, o, r, "_ZN14CAEAudioEntity20m_pAudioEventVolumesE",
              8, volumes);
        gpair(ctx, o, r, "_ZN6CTimer22m_snTimeInMillisecondsE", 4,
              timer);
        gpair(ctx, o, r,
              "_ZN6CTimer31m_snTimeInMillisecondsPauseModeE", 4,
              pauseTimer);
        gpair(ctx, o, r, "_ZN6CTimer14m_FrameCounterE", 4, frameCtr);
        gpair(ctx, o, r, "_ZN8CWeather14UnderWaternessE", 4, weather);
        gpair(ctx, o, r, "TheCamera", 0xA60, camera);
        gpair(ctx, o, r, "_ZN11CReferences10pEmptyListE", 8, pEmpty);
        const char* names[6] = {"s_pPlayerDriver",
                                "s_pPlayerAttachedForRadio",
                                "s_DummyEngineSlots",
                                "s_pVehicleAudioSettingsForRadio",
                                "s_NextDummyEngineSlot",
                                "s_HelicoptorsDisabled"};
        const size_t sizes[6] = {8, 8, 40, 8, 2, 1};
        for (int i = 0; i < 6; ++i) {
            std::string hold;
            gpairStat(ctx, o, r, "CAEVehicleAudioEntity", names[i],
                      sizes[i], statics[i], hold);
        }
        for (int i = 0; i < 512; ++i)
            g_volumes[i] = static_cast<int8_t>(-(i % 40));
    }

    void seedLoader(int side, const Cfg& cfg) {
        uint8_t* ld = g_loader[side];
        std::memset(ld, 0, 0x50);
        put<uint8_t>(ld, 0x28, 1);        // m_bInitialised
        put<int16_t>(ld, 0x20, 64);       // m_nBankSlotCount (base)
        put<int16_t>(ld, 0x22, 0x400);    // m_nBankCount
        put<uint32_t>(ld, 0x40, 64);      // bankSlots.numAlloced
        put<uint32_t>(ld, 0x44, 64);      // bankSlots.numEntries
        put<void*>(ld, 0x48, g_bankData[side]);
        std::memset(g_bankData[side], 0, sizeof g_bankData[side]);
        std::memset(g_soundData[side], 0, sizeof g_soundData[side]);
        for (int slot = 0; slot < 64; ++slot) {
            uint8_t* d = g_bankData[side] + slot * 0x20;
            put<uint16_t>(d, 0x00, 0x7FFF); // Bank (not loaded)
            put<uint32_t>(d, 0x08, 64);     // sounds.numAlloced
            put<uint32_t>(d, 0x0C, 64);     // sounds.numEntries
            put<void*>(d, 0x10,
                       g_soundData[side] + slot * 64 * 0x20);
            put<uint16_t>(d, 0x18, 0xFFFF); // singleSound = -1
            for (int s = 0; s < 64; ++s) {
                uint8_t* sd = g_soundData[side] +
                              (slot * 64 + s) * 0x20;
                put<uint32_t>(sd, 0x08, 22050);
                put<uint32_t>(sd, 0x10, 44100);
                put<int16_t>(sd, 0x1E,
                             static_cast<int16_t>(
                                 -((slot * 7 + s) % 50) - 1));
            }
        }
        for (auto& pr : cfg.loaded) {
            if (pr[0] < 0) break;
            if (pr[1] < 0 || pr[1] >= 64) continue;
            put<uint16_t>(g_bankData[side] + pr[1] * 0x20, 0x00,
                          static_cast<uint16_t>(pr[0]));
        }
    }
    void seedHwMgr(int side, const Cfg& cfg) {
        std::memset(hw[side], 0, kHw);
        put<uint8_t>(hw[side], 0x00, 1); // m_bInitialised
        put<uint8_t>(hw[side], 0x01, 1); // effects loading disabled
        for (int i = 0; i < 300; ++i) {
            put<int16_t>(hw[side], 0x210 + i * 2, -1);
            put<int16_t>(hw[side], 0x210 + 0x258 + i * 2, -1);
        }
        seedLoader(side, cfg);
        put<void*>(hw[side], 0xB78, g_loader[side]);
        std::memset(mgr[side], 0, kMgr);
    }
    uint8_t* mgrSlot(int side, int idx) {
        return mgr[side] + 8 + idx * 0x80;
    }
    void seedPresetSound(int side, int idx, int16_t bankSlot,
                         int16_t soundID, int16_t length,
                         void* owner) {
        uint8_t* s = mgrSlot(side, idx);
        std::memset(s, 0, 0x80);
        put<int16_t>(s, 0x00, bankSlot);
        put<int16_t>(s, 0x02, soundID);
        put<void*>(s, 0x08, owner);
        put<int32_t>(s, 0x18, -1);      // m_AudioEvent
        put<float>(s, 0x20, -5.f);      // volume
        put<float>(s, 0x24, 2.f);       // rollOff
        put<float>(s, 0x28, 1.1f);      // rel freq
        put<float>(s, 0x30, 10.f);
        put<float>(s, 0x34, 20.f);
        put<float>(s, 0x38, 5.f);
        put<float>(s, 0x5C, 1.f);       // doppler
        put<uint16_t>(s, 0x62, 0x24);   // environment
        put<uint8_t>(s, 0x64, 1);       // in use
        put<float>(s, 0x6C, -5.f);
        put<float>(s, 0x70, 1.1f);
        put<int16_t>(s, 0x7C, length);
    }
    void seedArena(const Cfg& cfg) {
        std::memset(g_arena, 0, kArena);
        uint8_t* v = veh();
        put<float>(v, 0x08, 10.f);
        put<float>(v, 0x0C, 20.f);
        put<float>(v, 0x10, 5.f);
        put<void*>(v, 0x18, mat());
        put<int16_t>(v, 0x32, cfg.model);
        put<uint8_t>(v, 0x5A, cfg.infoByte);
        put<float>(v, 0x74, 0.3f); // move speed (flying metal)
        put<float>(v, 0x78, 0.4f);
        put<uint8_t>(v, 0x4BA, 0x08); // nitro bit3
        put<uint64_t>(v, 0x568, cfg.vehFlags);
        put<int8_t>(v, 0x56D, cfg.sirenByte56D);
        put<int16_t>(v, 0x59C, cfg.alarm59C);
        put<float>(v, 0x608, cfg.gas);
        put<float>(v, 0x60C, cfg.brake);
        put<float>(v, 0x634, cfg.health);
        put<uint32_t>(v, 0x6A4, cfg.hornCounter);
        put<uint8_t>(v, 0x6A8, 1); // horn pattern index
        put<float>(v, 0x75C, cfg.vehSpeed75C);
        put<uint16_t>(v, 0x770, 0x48); // train flags
        put<uint8_t>(v, 0x838, 0);     // (float below)
        put<float>(v, 0x838, 0.7f);    // crank angle
        put<float>(v, 0x920, 1.f);
        put<float>(v, 0x924, 1.f);
        for (int i = 0; i < 4; ++i)
            put<float>(v, 0xA10 + i * 4, 1.f); // wheel speeds
        put<uint8_t>(v, 0xA08, 2);             // wheels on ground
        put<float>(v, 0xA68, cfg.rotorA68);
        put<uint16_t>(v, 0xA88, 90); // moving parts
        put<uint16_t>(v, 0xA8A, 60);
        put<float>(v, 0xAC0, -1.f); // nitro level < 0
        put<float>(v, 0xC04, cfg.propC04);
        for (int i = 0; i < cfg.nPokes; ++i) {
            const auto& p = cfg.pokes[i];
            if (p.kind == 0) put<uint8_t>(v, p.off, (uint8_t)p.bits);
            else if (p.kind == 1)
                put<uint16_t>(v, p.off, (uint16_t)p.bits);
            else if (p.kind == 2 || p.kind == 3)
                put<uint32_t>(v, p.off, (uint32_t)p.bits);
            else put<uint64_t>(v, p.off, p.bits);
        }
        uint8_t* m = mat();
        put<float>(m, 0x00, 1.f);
        put<float>(m, 0x14, 1.f);
        put<float>(m, 0x28, 1.f);
        put<float>(m, 0x30, 10.f);
        put<float>(m, 0x34, 20.f);
        put<float>(m, 0x38, 5.f);
        uint8_t* p = prm();
        put<void*>(p, 0x10, veh());
        put<void*>(p, 0x18, trn());
        put<float>(p, 0x24, cfg.fSpeed);
        put<int16_t>(p, 0x28, cfg.thisAccel);
        put<int16_t>(p, 0x2A, cfg.thisBrake);
        put<float>(p, 0x2C, std::fabs(cfg.fSpeed));
        put<float>(p, 0x34, 0.5f);
        put<uint8_t>(p, 0x44, 1); // RealGear
        put<float>(p, 0x48, 0.5f);
        put<int16_t>(p, 0x50, 5); // NumGears
        uint8_t* t = trn();
        put<float>(t, 0x10, 30.f);
        put<float>(t, 0x58, 20.f); // max speed
        put<float>(t, 0x60, 10.f);
        for (int i = 0; i < 32; ++i) {
            uint8_t* n = refNodes() + i * 0x10;
            put<void*>(n, 0x00,
                       i < 31 ? (void*)(refNodes() + (i + 1) * 0x10)
                              : nullptr);
            put<void*>(n, 0x08, nullptr);
        }
    }
    void seedEnt(int side, const Cfg& cfg) {
        uint8_t* e = g_ent[side];
        fillPat(e, kEnt, 0x40 + side);
        std::memset(e, 0, 0x90); // base + ScratchSound
        put<void*>(e, 0x08, veh());
        uint8_t* set = e + 0x94;
        std::memset(set, 0, 0x24);
        put<int8_t>(set, 0x00, cfg.audioType);
        put<int16_t>(set, 0x02, cfg.playerBank);
        put<int16_t>(set, 0x04, cfg.dummyBank);
        put<float>(set, 0x08, 0.5f);  // BassFactor
        put<float>(set, 0x0C, 1.f);   // EnginePitch
        put<int8_t>(set, 0x10, cfg.hornType);
        put<float>(set, 0x14, cfg.hornPitch);
        put<int8_t>(set, 0x18, 1);    // DoorType
        put<float>(set, 0x20, -2.f);  // EngineVolumeOffset
        put<uint8_t>(e, 0xB8, 1);     // initialised
        put<uint8_t>(e, 0xBC, cfg.wrecked);
        put<int8_t>(e, 0xBD, cfg.state);
        put<uint8_t>(e, 0xD2, cfg.hornOn);
        put<uint8_t>(e, 0xD3, cfg.sirenOn);
        put<uint8_t>(e, 0xD4, cfg.fastSirenOn);
        put<float>(e, 0xD8, cfg.hornVolume);
        put<uint8_t>(e, 0xDC, cfg.usesSiren);
        put<float>(e, 0xEC, cfg.eventVol);
        put<int16_t>(e, 0xF0, cfg.dummyBank);
        put<int16_t>(e, 0xF2, cfg.playerBank);
        put<int16_t>(e, 0xF4, cfg.dummySlot);
        for (int i = 0; i < 12; ++i) {
            put<int16_t>(e, 0xF8 + i * 0x10, (int16_t)i);
            put<void*>(e, 0xF8 + i * 0x10 + 8, nullptr);
        }
        put<uint32_t>(e, 0x1B8, 0); // time last serviced
        put<int16_t>(e, 0x1BC, cfg.acThis);
        put<int16_t>(e, 0x1BE, cfg.acLast);
        put<int16_t>(e, 0x1C0, 0); // frames ago AC looped
        put<int16_t>(e, 0x1C2, cfg.acPercent);
        put<uint32_t>(e, 0x1C4, cfg.timeACStopped);
        put<int16_t>(e, 0x1C8, cfg.acThis);
        put<int16_t>(e, 0x1CA, cfg.surfaceID);
        put<void*>(e, 0x1D0, nullptr);
        put<int16_t>(e, 0x1D8, -1);
        put<void*>(e, 0x1E0, nullptr);
        put<int16_t>(e, 0x1E8, cfg.flatID);
        put<void*>(e, 0x1F0, nullptr);
        put<int16_t>(e, 0x1F8, -1);
        put<void*>(e, 0x200, nullptr);
        put<int16_t>(e, 0x208, -1);
        put<void*>(e, 0x210, nullptr);
        put<void*>(e, 0x218, nullptr);
        put<void*>(e, 0x220, nullptr);
        uint8_t* skid = e + 0x228;
        std::memset(skid, 0, 0xC8);
        put<void*>(skid, 0x08, veh());
        put<int16_t>(skid, 0x90, 0x28); // bank slot
        put<int16_t>(skid, 0x92, cfg.surfaceID);
        put<int16_t>(skid, 0x94,
                    static_cast<int16_t>(cfg.surfaceID + 1));
        put<void*>(skid, 0x98, e);
        put<int16_t>(skid, 0xA0, cfg.skidInUse);
        put<int16_t>(skid, 0xA2, -1);
        put<int16_t>(skid, 0xA4, -1);
        put<uint16_t>(skid, 0xA6, 200);
        put<uint16_t>(skid, 0xA8, 1000);
        put<int16_t>(skid, 0xB2, -1);
        put<int16_t>(skid, 0xB4, -1);
        put<float>(e, 0x2F0, cfg.rotorFreq);
        put<float>(e, 0x2F4, cfg.dummyVol);
        put<float>(e, 0x2F8, cfg.dummyFreq);
        put<float>(e, 0x2FC, cfg.movingSmooth);
        put<float>(e, 0x300, cfg.fadeIn);
        put<float>(e, 0x304, cfg.fadeOut);
        put<uint8_t>(e, 0x308, cfg.nitroLast);
        put<float>(e, 0x30C, cfg.nitroRatio);
        // preset sounds (direct: own manager; skid: manager orig)
        for (auto& pr : cfg.preset) {
            if (pr[0] < 0) break;
            seedPresetSound(side, pr[1], pr[2], pr[3], pr[4], e);
            void* ptr = mgrSlot(side, pr[1]);
            if (pr[0] < 12)
                put<void*>(e, 0xF8 + pr[0] * 0x10 + 8, ptr);
            else if (pr[0] == 100) put<void*>(e, 0x210, ptr);
            else if (pr[0] == 101) put<void*>(e, 0x218, ptr);
            else if (pr[0] == 102) put<void*>(e, 0x220, ptr);
            else if (pr[0] == 103) put<void*>(e, 0x1F0, ptr);
            else if (pr[0] == 104) put<void*>(e, 0x1D0, ptr);
        }
        if (cfg.skidFirst >= 0) {
            seedPresetSound(0, cfg.skidFirst, 0x28, cfg.surfaceID,
                            1000, skid);
            put<void*>(skid, 0xB8, mgrSlot(0, cfg.skidFirst));
        }
        if (cfg.skidSecond >= 0) {
            seedPresetSound(0, cfg.skidSecond, 0x28,
                            static_cast<int16_t>(cfg.surfaceID + 1),
                            1000, skid);
            put<void*>(skid, 0xC0, mgrSlot(0, cfg.skidSecond));
        }
    }
    void seedStatics(int side, const Cfg& cfg) {
        for (int i = 0; i < 6; ++i)
            if (statics[i].side(side != 0))
                std::memset(statics[i].side(side != 0), 0,
                            statics[i].n);
        uint8_t* slots = statics[2].side(side != 0);
        if (slots)
            for (int i = 0; i < 10; ++i) {
                put<int16_t>(slots, i * 4, cfg.dummySlotsBank[i]);
                put<int16_t>(slots, i * 4 + 2,
                             cfg.dummySlotsUsers[i]);
            }
        if (statics[4].side(side != 0))
            put<int16_t>(statics[4].side(side != 0), 0,
                         cfg.nextDummySlot);
    }
    void seedShared(const Cfg& cfg) {
        gput<void*>(volumes, 0, g_volumes);
        gput<uint32_t>(timer, 0, cfg.timer);
        gput<uint32_t>(pauseTimer, 0, cfg.timer);
        gput<uint32_t>(frameCtr, 0, 1000);
        gput<float>(weather, 0, 0.f);
        if (camera.o) std::memset(camera.o, 0, 0xA60);
        if (camera.r) std::memset(camera.r, 0, 0xA60);
        gput<float>(camera, 0x08, cfg.camX);
        gput<void*>(pEmpty, 0, refNodes());
    }
    void seedAll(int side, const Cfg& cfg) {
        seedArena(cfg);
        seedShared(cfg);
        seedHwMgr(0, cfg); // orig hw/mgr fresh for both runs
        if (side == 1) seedHwMgr(1, cfg);
        seedEnt(side, cfg);
        seedStatics(side, cfg);
        std::srand(0xBEEF);
    }

    // --- capture / normalise ---
    int slotIndex(int side, const void* p) const {
        if (!p) return 0;
        uintptr_t v = reinterpret_cast<uintptr_t>(p);
        uintptr_t base = reinterpret_cast<uintptr_t>(mgr[side]) + 8;
        if (v >= base && v < base + 300 * 0x80 &&
            (v - base) % 0x80 == 0)
            return static_cast<int>((v - base) / 0x80) + 1;
        return -1;
    }
    std::vector<uint8_t> capEnt(int side) const {
        std::vector<uint8_t> x(g_ent[side], g_ent[side] + kEnt);
        auto norm = [&](size_t off, int mgrSide) {
            void* p = get<void*>(x.data(), off);
            put<int64_t>(x.data(), off,
                         p == veh() ? 0xE001
                         : p == g_ent[side] ? 0xE002
                         : slotIndex(mgrSide, p));
        };
        std::memset(x.data(), 0, 8);          // vptr
        std::memset(x.data() + 0x228, 0, 8);  // skid vptr
        norm(0x08, side);
        norm(0x18, side); // scratch owner
        norm(0x20, side); // scratch physical
        for (int i = 0; i < 12; ++i)
            norm(0xF8 + i * 0x10 + 8, side);
        for (size_t off : {0x1D0u, 0x1E0u, 0x1F0u, 0x200u, 0x210u,
                           0x218u, 0x220u})
            norm(off, side);
        norm(0x228 + 0x08, side);
        norm(0x228 + 0x98, side);
        norm(0x228 + 0xB8, 0); // twin ptrs live in manager orig
        norm(0x228 + 0xC0, 0);
        return x;
    }
    void normSlot(uint8_t* s, int side) const {
        void* owner = get<void*>(s, 0x08);
        put<int64_t>(s, 0x08,
                     !owner ? 0
                     : owner == g_ent[side] ? 1
                     : owner == g_ent[side] + 0x228 ? 2
                                                    : 3);
        void* phys = get<void*>(s, 0x10);
        put<int64_t>(s, 0x10, !phys ? 0 : phys == veh() ? 1 : 3);
    }
    // manager copy with skid-owned slots zeroed + extracted
    std::vector<uint8_t> capMgr(int side,
                                std::vector<uint8_t>& twin) const {
        std::vector<uint8_t> x(mgr[side], mgr[side] + kMgr);
        twin.clear();
        for (int i = 0; i < 300; ++i) {
            uint8_t* s = x.data() + 8 + i * 0x80;
            void* owner = get<void*>(s, 0x08);
            bool skidOwned = owner == g_ent[side] + 0x228;
            normSlot(s, side);
            if (skidOwned) {
                twin.insert(twin.end(), s, s + 0x80);
                std::memset(s, 0, 0x80);
            }
        }
        // physically-playing list ptr lane: seed null both
        std::memset(x.data() + 0x9608, 0, 8);
        return x;
    }
    std::vector<uint8_t> capTwinOrig(int side) const {
        std::vector<uint8_t> twin;
        std::vector<uint8_t> x(mgr[0], mgr[0] + kMgr);
        for (int i = 0; i < 300; ++i) {
            uint8_t* s = x.data() + 8 + i * 0x80;
            if (get<void*>(s, 0x08) == g_ent[side] + 0x228) {
                normSlot(s, side);
                twin.insert(twin.end(), s, s + 0x80);
            }
        }
        return twin;
    }
    std::vector<uint8_t> capArena(int side) const {
        std::vector<uint8_t> x(g_arena, g_arena + kArena);
        for (size_t i = 0; i + 8 <= kArena; i += 8) {
            uint64_t v = get<uint64_t>(x.data(), i);
            uintptr_t mb = reinterpret_cast<uintptr_t>(mgr[side]);
            uintptr_t m0 = reinterpret_cast<uintptr_t>(mgr[0]);
            if (v >= mb && v < mb + kMgr)
                put<uint64_t>(x.data(), i, 0x900000 + (v - mb));
            else if (v >= m0 && v < m0 + kMgr)
                put<uint64_t>(x.data(), i, 0x900000 + (v - m0));
            else if (v == reinterpret_cast<uintptr_t>(g_ent[side]))
                put<uint64_t>(x.data(), i, 0xE002);
        }
        return x;
    }
    std::vector<uint8_t> capStatics(int side) const {
        std::vector<uint8_t> x;
        for (int i = 0; i < 6; ++i) {
            uint8_t* p = statics[i].side(side != 0);
            if (p) x.insert(x.end(), p, p + statics[i].n);
        }
        return x;
    }
    struct Snap {
        std::vector<uint8_t> ent, mgr, twin, hw, arena, stat,
            bank;
        int64_t ret = 0;
        uint8_t out[0x24] = {};
    };
    Snap capture(int side) const {
        Snap s;
        s.ent = capEnt(side);
        std::vector<uint8_t> twinInMgr;
        s.mgr = capMgr(side, twinInMgr);
        s.twin = side == 0 ? twinInMgr : capTwinOrig(side);
        s.hw.assign(hw[0], hw[0] + kHw);
        std::memset(s.hw.data() + 0xB78, 0, 8); // loader ptr
        s.arena = capArena(side);
        s.stat = capStatics(side);
        s.bank.assign(g_bankData[side],
                      g_bankData[side] + sizeof g_bankData[side]);
        for (int slot = 0; slot < 64; ++slot)
            std::memset(s.bank.data() + slot * 0x20 + 0x10, 0, 8);
        return s;
    }
    // body(side, ent, params, out24) -> ret bits
    template <typename Body>
    void trial(const Cfg& cfg, const char* what, Body&& body) {
        if (!ok) return;
        seedAll(0, cfg);
        Snap a;
        a.ret = body(0, g_ent[0], prm(), a.out);
        Snap sa = capture(0);
        sa.ret = a.ret;
        std::memcpy(sa.out, a.out, 0x24);
        seedAll(1, cfg);
        Snap b;
        b.ret = body(1, g_ent[1], prm(), b.out);
        Snap sb = capture(1);
        sb.ret = b.ret;
        std::memcpy(sb.out, b.out, 0x24);
        char label[128];
        auto cmp = [&](const std::vector<uint8_t>& x,
                       const std::vector<uint8_t>& y,
                       const char* part) {
            std::snprintf(label, sizeof label, "%s %s", what, part);
            c->expectEq((int64_t)x.size(), (int64_t)y.size(), label);
            if (x.size() == y.size() && !x.empty())
                c->expectMem(x.data(), y.data(), x.size(), label);
        };
        std::snprintf(label, sizeof label, "%s ret", what);
        c->expectEq(sa.ret, sb.ret, label);
        cmp(sa.ent, sb.ent, "entity");
        cmp(sa.mgr, sb.mgr, "manager");
        cmp(sa.twin, sb.twin, "twin-slots");
        cmp(sa.hw, sb.hw, "hardware-orig");
        cmp(sa.arena, sb.arena, "arena");
        cmp(sa.stat, sb.stat, "statics");
        cmp(sa.bank, sb.bank, "bankdata");
        std::snprintf(label, sizeof label, "%s out", what);
        c->expectMem(sa.out, sb.out, 0x24, label);
    }
};

using EntFn = void (*)(void*, void*); // (this, params&)

} // namespace

DT_TEST(worldaudio06, w23_wa06_add_settings,
        "_ZN21CAEVehicleAudioEntity13AddAudioEventEiP7CEntity",
        "_ZN21CAEVehicleAudioEntity23GetVehicleAudioSettingsEs") {
    Fix fx(c);
    using AddFn = void (*)(void*, int32_t, void*);
    AddFn oAdd = c.orig<AddFn>(
        "_ZN21CAEVehicleAudioEntity13AddAudioEventEiP7CEntity");
    AddFn rAdd = c.rev<AddFn>(
        "_ZN21CAEVehicleAudioEntity13AddAudioEventEiP7CEntity");
    struct Settings { uint8_t b[0x24]; };
    using GetFn = Settings (*)(void*, int16_t);
    GetFn oGet = c.orig<GetFn>(
        "_ZN21CAEVehicleAudioEntity23GetVehicleAudioSettingsEs");
    GetFn rGet = c.rev<GetFn>(
        "_ZN21CAEVehicleAudioEntity23GetVehicleAudioSettingsEs");
    if (!oAdd || !rAdd || !oGet || !rGet) {
        c.check(false, "wa06 add/settings resolve");
        return;
    }
    for (int32_t ev : {0x5D, 0x5C, 0, -1}) {
        Cfg cfg;
        fx.trial(cfg, "AddAudioEvent(entity)",
                 [&](int side, uint8_t* e, uint8_t*, uint8_t*) {
                     (side ? rAdd : oAdd)(e, ev, veh());
                     return (int64_t)0;
                 });
    }
    {
        Cfg cfg; // entity null
        fx.trial(cfg, "AddAudioEvent(null)",
                 [&](int side, uint8_t* e, uint8_t*, uint8_t*) {
                     (side ? rAdd : oAdd)(e, 0x5D, nullptr);
                     return (int64_t)0;
                 });
    }
    {
        Cfg cfg; // bank 0x27/2 not loaded
        cfg.loaded[1][0] = 0x26;
        fx.trial(cfg, "AddAudioEvent(no-bank)",
                 [&](int side, uint8_t* e, uint8_t*, uint8_t*) {
                     (side ? rAdd : oAdd)(e, 0x5D, veh());
                     return (int64_t)0;
                 });
    }
    for (int16_t model : {400, 401, 411, 500, 630}) {
        Cfg cfg;
        fx.trial(cfg, "GetVehicleAudioSettings",
                 [&](int side, uint8_t* e, uint8_t*, uint8_t* out) {
                     Settings s = (side ? rGet : oGet)(e, model);
                     std::memcpy(out, s.b, 0x24);
                     return (int64_t)model;
                 });
    }
}

DT_TEST(worldaudio06, w23_wa06_play_sounds,
        "_ZN21CAEVehicleAudioEntity19PlayTrainBrakeSoundEsff",
        "_ZN21CAEVehicleAudioEntity17PlayAircraftSoundEsssff",
        "_ZN21CAEVehicleAudioEntity16PlayBicycleSoundEsssff",
        "_ZN21CAEVehicleAudioEntity15PlayHornOrSirenEhhhR14cVehicleParams") {
    Fix fx(c);
    using PlayFn = void (*)(void*, int16_t, float, float);
    PlayFn oBrake = c.orig<PlayFn>(
        "_ZN21CAEVehicleAudioEntity19PlayTrainBrakeSoundEsff");
    PlayFn rBrake = c.rev<PlayFn>(
        "_ZN21CAEVehicleAudioEntity19PlayTrainBrakeSoundEsff");
    using AirFn = void (*)(void*, int16_t, int16_t, int16_t, float,
                           float);
    AirFn oAir = c.orig<AirFn>(
        "_ZN21CAEVehicleAudioEntity17PlayAircraftSoundEsssff");
    AirFn rAir = c.rev<AirFn>(
        "_ZN21CAEVehicleAudioEntity17PlayAircraftSoundEsssff");
    AirFn oBike = c.orig<AirFn>(
        "_ZN21CAEVehicleAudioEntity16PlayBicycleSoundEsssff");
    AirFn rBike = c.rev<AirFn>(
        "_ZN21CAEVehicleAudioEntity16PlayBicycleSoundEsssff");
    using HornFn = void (*)(void*, uint8_t, uint8_t, uint8_t, void*);
    HornFn oHorn = c.orig<HornFn>(
        "_ZN21CAEVehicleAudioEntity15PlayHornOrSirenEhhhR14cVehicleParams");
    HornFn rHorn = c.rev<HornFn>(
        "_ZN21CAEVehicleAudioEntity15PlayHornOrSirenEhhhR14cVehicleParams");
    if (!oBrake || !rBrake || !oAir || !rAir || !oBike || !rBike ||
        !oHorn || !rHorn) {
        c.check(false, "wa06 play resolve");
        return;
    }
    // PlayTrainBrakeSound: new / update / stop / bank missing
    for (int16_t st : {0, 2, -1}) {
        Cfg cfg;
        fx.trial(cfg, "PlayTrainBrakeSound(new)",
                 [&](int side, uint8_t* e, uint8_t*, uint8_t*) {
                     (side ? rBrake : oBrake)(e, st, 0.9f, -6.f);
                     return (int64_t)0;
                 });
    }
    {
        Cfg cfg; // same type: update twin
        cfg.surfaceID = 2;
        cfg.skidInUse = 1;
        cfg.skidFirst = 10;
        cfg.skidSecond = 11;
        fx.trial(cfg, "PlayTrainBrakeSound(update)",
                 [&](int side, uint8_t* e, uint8_t*, uint8_t*) {
                     (side ? rBrake : oBrake)(e, 2, 1.1f, -3.f);
                     return (int64_t)0;
                 });
        Cfg cfg2; // switch type: stop old, play new
        cfg2.surfaceID = 2;
        cfg2.skidInUse = 1;
        cfg2.skidFirst = 10;
        cfg2.skidSecond = 11;
        fx.trial(cfg2, "PlayTrainBrakeSound(switch)",
                 [&](int side, uint8_t* e, uint8_t*, uint8_t*) {
                     (side ? rBrake : oBrake)(e, 4, 0.8f, -9.f);
                     return (int64_t)0;
                 });
        Cfg cfg3; // player bank -1
        cfg3.playerBank = -1;
        fx.trial(cfg3, "PlayTrainBrakeSound(no-bank)",
                 [&](int side, uint8_t* e, uint8_t*, uint8_t*) {
                     (side ? rBrake : oBrake)(e, 0, 1.f, 0.f);
                     return (int64_t)0;
                 });
    }
    // PlayAircraftSound: types 1,2,3,4,5,7 new + existing ptr
    for (int16_t st : {1, 2, 3, 4, 5, 7}) {
        Cfg cfg;
        fx.trial(cfg, "PlayAircraftSound(new)",
                 [&](int side, uint8_t* e, uint8_t*, uint8_t*) {
                     (side ? rAir : oAir)(e, st, 0x13, 10, -4.f,
                                          1.2f);
                     return (int64_t)0;
                 });
    }
    {
        Cfg cfg;
        cfg.preset[0][0] = 2; cfg.preset[0][1] = 10;
        cfg.preset[0][2] = 0x13; cfg.preset[0][3] = 10;
        cfg.preset[0][4] = 1000;
        fx.trial(cfg, "PlayAircraftSound(update)",
                 [&](int side, uint8_t* e, uint8_t*, uint8_t*) {
                     (side ? rAir : oAir)(e, 2, 0x13, 10, -1.f,
                                          0.7f);
                     return (int64_t)0;
                 });
    }
    // PlayBicycleSound: 1 chain, 2 tyre, 3 clang, gates
    for (int16_t st : {1, 2, 3}) {
        Cfg cfg;
        fx.trial(cfg, "PlayBicycleSound(new)",
                 [&](int side, uint8_t* e, uint8_t*, uint8_t*) {
                     (side ? rBike : oBike)(e, st, 20, 0, -8.f,
                                            1.05f);
                     return (int64_t)0;
                 });
    }
    {
        Cfg cfg; // existing chain ptr update; clang ptr blocks
        cfg.preset[0][0] = 1; cfg.preset[0][1] = 10;
        cfg.preset[0][2] = 20; cfg.preset[0][3] = 0;
        cfg.preset[0][4] = 1000;
        cfg.preset[1][0] = 3; cfg.preset[1][1] = 11;
        cfg.preset[1][2] = 2; cfg.preset[1][3] = 5;
        cfg.preset[1][4] = 1000;
        fx.trial(cfg, "PlayBicycleSound(update)",
                 [&](int side, uint8_t* e, uint8_t*, uint8_t*) {
                     (side ? rBike : oBike)(e, 1, 20, 0, -2.f,
                                            0.9f);
                     (side ? rBike : oBike)(e, 3, 20, 0, -2.f,
                                            0.9f);
                     return (int64_t)0;
                 });
        Cfg cfg2; // dummy slot -1 gate
        cfg2.dummySlot = -1;
        fx.trial(cfg2, "PlayBicycleSound(no-slot)",
                 [&](int side, uint8_t* e, uint8_t*, uint8_t*) {
                     (side ? rBike : oBike)(e, 1, 20, 0, -8.f, 1.f);
                     return (int64_t)0;
                 });
    }
    // PlayHornOrSiren: horn type 0 fade/start, type 3 start/stop,
    // siren start, fast siren, inhibited siren stop
    {
        Cfg cfg; cfg.hornType = 0; cfg.hornVolume = -10.f;
        cfg.preset[0][0] = 100; cfg.preset[0][1] = 10;
        cfg.preset[0][2] = 0x11; cfg.preset[0][3] = 0;
        cfg.preset[0][4] = 1000;
        fx.trial(cfg, "PlayHornOrSiren(type0-fade)",
                 [&](int side, uint8_t* e, uint8_t* p, uint8_t*) {
                     (side ? rHorn : oHorn)(e, 0, 0, 0, p);
                     return (int64_t)0;
                 });
        Cfg cfg2; cfg2.hornType = 0; cfg2.hornVolume = -99.5f;
        cfg2.preset[0][0] = 100; cfg2.preset[0][1] = 10;
        cfg2.preset[0][2] = 0x11; cfg2.preset[0][3] = 0;
        cfg2.preset[0][4] = 1000;
        fx.trial(cfg2, "PlayHornOrSiren(type0-stop)",
                 [&](int side, uint8_t* e, uint8_t* p, uint8_t*) {
                     (side ? rHorn : oHorn)(e, 0, 0, 0, p);
                     return (int64_t)0;
                 });
        Cfg cfg3; cfg3.hornType = 0;
        fx.trial(cfg3, "PlayHornOrSiren(type0-start)",
                 [&](int side, uint8_t* e, uint8_t* p, uint8_t*) {
                     (side ? rHorn : oHorn)(e, 1, 0, 0, p);
                     return (int64_t)0;
                 });
        Cfg cfg4; // horn type 3 start + siren start
        fx.trial(cfg4, "PlayHornOrSiren(horn+siren)",
                 [&](int side, uint8_t* e, uint8_t* p, uint8_t*) {
                     (side ? rHorn : oHorn)(e, 1, 1, 0, p);
                     return (int64_t)0;
                 });
        Cfg cfg5; cfg5.hornOn = 1; cfg5.sirenOn = 1;
        cfg5.preset[0][0] = 100; cfg5.preset[0][1] = 10;
        cfg5.preset[0][2] = 0x11; cfg5.preset[0][3] = 3;
        cfg5.preset[0][4] = 1000;
        cfg5.preset[1][0] = 101; cfg5.preset[1][1] = 11;
        cfg5.preset[1][2] = 0x11; cfg5.preset[1][3] = 10;
        cfg5.preset[1][4] = 1000;
        fx.trial(cfg5, "PlayHornOrSiren(stop-all)",
                 [&](int side, uint8_t* e, uint8_t* p, uint8_t*) {
                     (side ? rHorn : oHorn)(e, 0, 0, 1, p);
                     return (int64_t)0;
                 });
        Cfg cfg6; // fast siren start
        fx.trial(cfg6, "PlayHornOrSiren(fast)",
                 [&](int side, uint8_t* e, uint8_t* p, uint8_t*) {
                     (side ? rHorn : oHorn)(e, 0, 0, 1, p);
                     return (int64_t)0;
                 });
        Cfg cfg7; cfg7.model = 0x1A7; // siren special slot 0x28
        cfg7.loaded[4][0] = 0x4F;      // replaces player bank slot
        fx.trial(cfg7, "PlayHornOrSiren(siren-423)",
                 [&](int side, uint8_t* e, uint8_t* p, uint8_t*) {
                     (side ? rHorn : oHorn)(e, 0, 1, 0, p);
                     return (int64_t)0;
                 });
    }
}

DT_TEST(worldaudio06, w23_wa06_process_a,
        "_ZN21CAEVehicleAudioEntity22ProcessTrainTrackSoundER14cVehicleParams",
        "_ZN21CAEVehicleAudioEntity28ProcessVehicleSirenAlarmHornER14cVehicleParams",
        "_ZN21CAEVehicleAudioEntity25ProcessDummyVehicleEngineER14cVehicleParams",
        "_ZN21CAEVehicleAudioEntity19ProcessEngineDamageER14cVehicleParams",
        "_ZN21CAEVehicleAudioEntity22ProcessVehicleFlatTyreER14cVehicleParams") {
    Fix fx(c);
    EntFn oTrain = c.orig<EntFn>(
        "_ZN21CAEVehicleAudioEntity22ProcessTrainTrackSoundER14cVehicleParams");
    EntFn rTrain = c.rev<EntFn>(
        "_ZN21CAEVehicleAudioEntity22ProcessTrainTrackSoundER14cVehicleParams");
    EntFn oSiren = c.orig<EntFn>(
        "_ZN21CAEVehicleAudioEntity28ProcessVehicleSirenAlarmHornER14cVehicleParams");
    EntFn rSiren = c.rev<EntFn>(
        "_ZN21CAEVehicleAudioEntity28ProcessVehicleSirenAlarmHornER14cVehicleParams");
    EntFn oDummy = c.orig<EntFn>(
        "_ZN21CAEVehicleAudioEntity25ProcessDummyVehicleEngineER14cVehicleParams");
    EntFn rDummy = c.rev<EntFn>(
        "_ZN21CAEVehicleAudioEntity25ProcessDummyVehicleEngineER14cVehicleParams");
    EntFn oDmg = c.orig<EntFn>(
        "_ZN21CAEVehicleAudioEntity19ProcessEngineDamageER14cVehicleParams");
    EntFn rDmg = c.rev<EntFn>(
        "_ZN21CAEVehicleAudioEntity19ProcessEngineDamageER14cVehicleParams");
    EntFn oFlat = c.orig<EntFn>(
        "_ZN21CAEVehicleAudioEntity22ProcessVehicleFlatTyreER14cVehicleParams");
    EntFn rFlat = c.rev<EntFn>(
        "_ZN21CAEVehicleAudioEntity22ProcessVehicleFlatTyreER14cVehicleParams");
    if (!oTrain || !rTrain || !oSiren || !rSiren || !oDummy ||
        !rDummy || !oDmg || !rDmg || !oFlat || !rFlat) {
        c.check(false, "wa06 process_a resolve");
        return;
    }
    auto run = [&](EntFn o, EntFn r, const Cfg& cfg,
                   const char* what) {
        fx.trial(cfg, what,
                 [&](int side, uint8_t* e, uint8_t* p, uint8_t*) {
                     (side ? r : o)(e, p);
                     return (int64_t)0;
                 });
    };
    { // train track: moving, stopped, tram bank, carriages, gate
        Cfg cfg;
        run(oTrain, rTrain, cfg, "ProcessTrainTrackSound(move)");
        Cfg cfg2; cfg2.vehSpeed75C = 0.f;
        run(oTrain, rTrain, cfg2, "ProcessTrainTrackSound(stop)");
        Cfg cfg3; cfg3.dummyBank = 0x85;
        cfg3.loaded[5][0] = 0x85;
        run(oTrain, rTrain, cfg3, "ProcessTrainTrackSound(tram)");
        Cfg cfg4; cfg4.pokeB(0x771, 1); // derailed flag
        run(oTrain, rTrain, cfg4, "ProcessTrainTrackSound(flag)");
        Cfg cfg5; cfg5.dummySlot = -1; // request slot path
        cfg5.dummySlotsBank[0] = 0x41;
        cfg5.dummySlotsUsers[0] = 1;
        run(oTrain, rTrain, cfg5, "ProcessTrainTrackSound(slot)");
        Cfg cfg6; // existing sound update
        cfg6.preset[0][0] = 2; cfg6.preset[0][1] = 10;
        cfg6.preset[0][2] = 20; cfg6.preset[0][3] = 2;
        cfg6.preset[0][4] = 1000;
        run(oTrain, rTrain, cfg6, "ProcessTrainTrackSound(upd)");
    }
    { // siren/alarm/horn dispatch
        Cfg cfg; // siren on (usesSiren, byte56D<0)
        run(oSiren, rSiren, cfg, "ProcessSirenAlarmHorn(siren)");
        Cfg cfg2; cfg2.hornCounter = 5; // fast siren
        run(oSiren, rSiren, cfg2, "ProcessSirenAlarmHorn(fast)");
        Cfg cfg3; cfg3.usesSiren = 0; cfg3.alarm59C = 7;
        cfg3.hornCounter = 0; // alarm sets counter
        run(oSiren, rSiren, cfg3, "ProcessSirenAlarmHorn(alarm)");
        Cfg cfg4; cfg4.usesSiren = 0; cfg4.alarm59C = 7;
        cfg4.hornCounter = 100100; // alarm horn phase
        run(oSiren, rSiren, cfg4, "ProcessSirenAlarmHorn(alarm2)");
        Cfg cfg5; cfg5.usesSiren = 0; cfg5.hornCounter = 44;
        cfg5.infoByte = 0x28; // horn pattern path (type>7)
        run(oSiren, rSiren, cfg5, "ProcessSirenAlarmHorn(horn)");
        Cfg cfg6; cfg6.wrecked = 1;
        run(oSiren, rSiren, cfg6, "ProcessSirenAlarmHorn(wreck)");
    }
    { // dummy vehicle engine state machine entry
        Cfg cfg; cfg.fSpeed = 1.f; // idle ratio .05
        run(oDummy, rDummy, cfg, "ProcessDummyVehicleEngine(idle)");
        Cfg cfg2; cfg2.fSpeed = 10.f; // rev ratio .5
        run(oDummy, rDummy, cfg2, "ProcessDummyVehicleEngine(rev)");
        Cfg cfg3; cfg3.vehFlags = 0; cfg3.state = 1;
        cfg3.preset[0][0] = 2; cfg3.preset[0][1] = 10;
        cfg3.preset[0][2] = 20; cfg3.preset[0][3] = 1;
        cfg3.preset[0][4] = 1000;
        run(oDummy, rDummy, cfg3, "ProcessDummyVehicleEngine(off)");
        Cfg cfg4; cfg4.state = 7; // invalid state -> transition 0
        run(oDummy, rDummy, cfg4, "ProcessDummyVehicleEngine(bad)");
        Cfg cfg5; cfg5.state = 2; cfg5.fSpeed = 3.4f;
        cfg5.fadeIn = 0.5f; cfg5.fadeOut = 0.5f;
        cfg5.preset[0][0] = 1; cfg5.preset[0][1] = 10;
        cfg5.preset[0][2] = 20; cfg5.preset[0][3] = 0;
        cfg5.preset[0][4] = 1000;
        cfg5.preset[1][0] = 2; cfg5.preset[1][1] = 11;
        cfg5.preset[1][2] = 20; cfg5.preset[1][3] = 1;
        cfg5.preset[1][4] = 1000;
        run(oDummy, rDummy, cfg5, "ProcessDummyVehicleEngine(fade)");
    }
    { // engine damage thresholds
        for (float h : {1000.f, 600.f, 400.f, 300.f, 100.f}) {
            Cfg cfg; cfg.health = h;
            run(oDmg, rDmg, cfg, "ProcessEngineDamage(health)");
        }
        Cfg cfg; cfg.health = 100.f; cfg.wrecked = 1;
        cfg.preset[0][0] = 9; cfg.preset[0][1] = 10;
        cfg.preset[0][2] = 5; cfg.preset[0][3] = 0x1C;
        cfg.preset[0][4] = 1000;
        cfg.preset[1][0] = 10; cfg.preset[1][1] = 11;
        cfg.preset[1][2] = 0x13; cfg.preset[1][3] = 2;
        cfg.preset[1][4] = 1000;
        run(oDmg, rDmg, cfg, "ProcessEngineDamage(wrecked)");
        Cfg cfg2; cfg2.health = 1000.f;
        cfg2.vehFlags = 0x10 | 0x40000000ull; // flag30
        run(oDmg, rDmg, cfg2, "ProcessEngineDamage(flag30)");
    }
    { // flat tyre: car wheel status, bike, none, update/stop
        Cfg cfg; cfg.pokeB(0x758 + 0x00, 0);
        // damage manager wheel status via orig GetWheelStatus:
        // seed whole damage area pattern in pokes is impractical;
        // use bike path (type 1) + car no-flat + golf model path.
        cfg.audioType = 1;
        cfg.pokeB(0x84C, 1);
        run(oFlat, rFlat, cfg, "ProcessVehicleFlatTyre(bike)");
        Cfg cfg2; cfg2.audioType = 2;
        cfg2.pokeB(0x84D, 1);
        cfg2.fSpeed = 30.f; // ratio > 1
        run(oFlat, rFlat, cfg2, "ProcessVehicleFlatTyre(bike2)");
        Cfg cfg3; // car, no flat (wheel status 0), existing sound
        cfg3.flatID = 4;
        cfg3.preset[0][0] = 103; cfg3.preset[0][1] = 10;
        cfg3.preset[0][2] = 0x13; cfg3.preset[0][3] = 4;
        cfg3.preset[0][4] = 1000;
        run(oFlat, rFlat, cfg3, "ProcessVehicleFlatTyre(stop)");
        Cfg cfg4; cfg4.audioType = 1; // bike flat, existing update
        cfg4.pokeB(0x84C, 1);
        cfg4.flatID = 4;
        cfg4.preset[0][0] = 103; cfg4.preset[0][1] = 10;
        cfg4.preset[0][2] = 0x13; cfg4.preset[0][3] = 4;
        cfg4.preset[0][4] = 1000;
        run(oFlat, rFlat, cfg4, "ProcessVehicleFlatTyre(upd)");
    }
}

DT_TEST(worldaudio06, w23_wa06_process_b,
        "_ZN21CAEVehicleAudioEntity19ProcessDummyBicycleER14cVehicleParams",
        "_ZN21CAEVehicleAudioEntity18ProcessMovingPartsER14cVehicleParams",
        "_ZN21CAEVehicleAudioEntity12ProcessNitroER14cVehicleParams",
        "_ZN21CAEVehicleAudioEntity27ProcessDummyStateTransitionEsfR14cVehicleParams",
        "_ZN21CAEVehicleAudioEntity30RequestNewPlayerCarEngineSoundEsff") {
    Fix fx(c);
    EntFn oBike = c.orig<EntFn>(
        "_ZN21CAEVehicleAudioEntity19ProcessDummyBicycleER14cVehicleParams");
    EntFn rBike = c.rev<EntFn>(
        "_ZN21CAEVehicleAudioEntity19ProcessDummyBicycleER14cVehicleParams");
    EntFn oMove = c.orig<EntFn>(
        "_ZN21CAEVehicleAudioEntity18ProcessMovingPartsER14cVehicleParams");
    EntFn rMove = c.rev<EntFn>(
        "_ZN21CAEVehicleAudioEntity18ProcessMovingPartsER14cVehicleParams");
    EntFn oNitro = c.orig<EntFn>(
        "_ZN21CAEVehicleAudioEntity12ProcessNitroER14cVehicleParams");
    EntFn rNitro = c.rev<EntFn>(
        "_ZN21CAEVehicleAudioEntity12ProcessNitroER14cVehicleParams");
    using TransFn = void (*)(void*, int16_t, float, void*);
    TransFn oTrans = c.orig<TransFn>(
        "_ZN21CAEVehicleAudioEntity27ProcessDummyStateTransitionEsfR14cVehicleParams");
    TransFn rTrans = c.rev<TransFn>(
        "_ZN21CAEVehicleAudioEntity27ProcessDummyStateTransitionEsfR14cVehicleParams");
    using ReqFn = int16_t (*)(void*, int16_t, float, float);
    ReqFn oReq = c.orig<ReqFn>(
        "_ZN21CAEVehicleAudioEntity30RequestNewPlayerCarEngineSoundEsff");
    ReqFn rReq = c.rev<ReqFn>(
        "_ZN21CAEVehicleAudioEntity30RequestNewPlayerCarEngineSoundEsff");
    if (!oBike || !rBike || !oMove || !rMove || !oNitro || !rNitro ||
        !oTrans || !rTrans || !oReq || !rReq) {
        c.check(false, "wa06 process_b resolve");
        return;
    }
    auto run = [&](EntFn o, EntFn r, const Cfg& cfg,
                   const char* what) {
        fx.trial(cfg, what,
                 [&](int side, uint8_t* e, uint8_t* p, uint8_t*) {
                     (side ? r : o)(e, p);
                     return (int64_t)0;
                 });
    };
    { // dummy bicycle: freewheel / pedalling / stopped
        Cfg cfg; cfg.pokeB(0xA38, 1);
        run(oBike, rBike, cfg, "ProcessDummyBicycle(free)");
        Cfg cfg2;
        run(oBike, rBike, cfg2, "ProcessDummyBicycle(pedal)");
        Cfg cfg3; cfg3.fSpeed = 0.f;
        run(oBike, rBike, cfg3, "ProcessDummyBicycle(stop)");
        Cfg cfg4; cfg4.dummySlot = -1;
        cfg4.dummySlotsBank[3] = 0x41;
        cfg4.dummySlotsUsers[3] = 2;
        run(oBike, rBike, cfg4, "ProcessDummyBicycle(slot)");
    }
    { // moving parts models
        for (int16_t model : {0x196, 0x1BB, 0x1E6, 0x250, 411}) {
            Cfg cfg; cfg.model = model;
            run(oMove, rMove, cfg, "ProcessMovingParts(model)");
        }
        Cfg cfg; cfg.model = 0x212; cfg.dummyBank = 0x39;
        cfg.loaded[5][0] = 0x39;
        run(oMove, rMove, cfg, "ProcessMovingParts(530)");
        Cfg cfg2; cfg2.model = 0x1BB; // negative speed
        cfg2.pokeS(0xA88, 30);
        cfg2.pokeS(0xA8A, 90);
        run(oMove, rMove, cfg2, "ProcessMovingParts(neg)");
        Cfg cfg3; cfg3.model = 0x1BB; // zero speed, existing ptr
        cfg3.pokeS(0xA88, 60);
        cfg3.preset[0][0] = 11; cfg3.preset[0][1] = 10;
        cfg3.preset[0][2] = 0x13; cfg3.preset[0][3] = 0xF;
        cfg3.preset[0][4] = 1000;
        run(oMove, rMove, cfg3, "ProcessMovingParts(zero)");
    }
    { // nitro on/off transitions
        Cfg cfg;
        run(oNitro, rNitro, cfg, "ProcessNitro(on)");
        Cfg cfg2; cfg2.nitroLast = 1; cfg2.nitroRatio = 0.5f;
        cfg2.thisAccel = 255;
        cfg2.preset[0][0] = 7; cfg2.preset[0][1] = 10;
        cfg2.preset[0][2] = 5; cfg2.preset[0][3] = 10;
        cfg2.preset[0][4] = 1000;
        cfg2.preset[1][0] = 8; cfg2.preset[1][1] = 11;
        cfg2.preset[1][2] = 0x13; cfg2.preset[1][3] = 0x1A;
        cfg2.preset[1][4] = 1000;
        run(oNitro, rNitro, cfg2, "ProcessNitro(sustain)");
        Cfg cfg3; cfg3.nitroLast = 1; cfg3.nitroRatio = 0.5f;
        cfg3.pokeB(0x4BA, 0); // nitro off
        cfg3.preset[0][0] = 7; cfg3.preset[0][1] = 10;
        cfg3.preset[0][2] = 5; cfg3.preset[0][3] = 10;
        cfg3.preset[0][4] = 1000;
        cfg3.preset[1][0] = 8; cfg3.preset[1][1] = 11;
        cfg3.preset[1][2] = 0x13; cfg3.preset[1][3] = 0x1A;
        cfg3.preset[1][4] = 1000;
        run(oNitro, rNitro, cfg3, "ProcessNitro(off)");
        Cfg cfg4; cfg4.pokeF(0xAC0, 1.f); // level >= 0: off, no last
        run(oNitro, rNitro, cfg4, "ProcessNitro(empty)");
    }
    { // dummy state transitions: all state x newState combos
        for (int8_t st : {0, 1, 2, 10, 7}) {
            for (int16_t ns : {0, 1, 2}) {
                Cfg cfg; cfg.state = st;
                cfg.fadeIn = 0.5f; cfg.fadeOut = 0.05f;
                cfg.preset[0][0] = 1; cfg.preset[0][1] = 10;
                cfg.preset[0][2] = 20; cfg.preset[0][3] = 0;
                cfg.preset[0][4] = 1000;
                cfg.preset[1][0] = 2; cfg.preset[1][1] = 11;
                cfg.preset[1][2] = 20; cfg.preset[1][3] = 1;
                cfg.preset[1][4] = 1000;
                fx.trial(cfg, "ProcessDummyStateTransition",
                         [&](int side, uint8_t* e, uint8_t* p,
                             uint8_t*) {
                             (side ? rTrans : oTrans)(e, ns, 0.4f, p);
                             return (int64_t)0;
                         });
            }
        }
    }
    { // request new player car engine sound
        for (int16_t st : {1, 2, 3, 4, 5}) {
            Cfg cfg;
            fx.trial(cfg, "RequestNewPlayerCarEngineSound",
                     [&](int side, uint8_t* e, uint8_t*, uint8_t*) {
                         return (int64_t)(side ? rReq : oReq)(
                             e, st, -4.f, 1.1f);
                     });
        }
        Cfg cfg; cfg.dummySlot = -1;
        fx.trial(cfg, "RequestNewPlayerCarEngineSound(no-slot)",
                 [&](int side, uint8_t* e, uint8_t*, uint8_t*) {
                     return (int64_t)(side ? rReq : oReq)(e, 1, -4.f,
                                                          1.1f);
                 });
        Cfg cfg2; // existing ptr cancelled first (type 2)
        cfg2.preset[0][0] = 2; cfg2.preset[0][1] = 10;
        cfg2.preset[0][2] = 20; cfg2.preset[0][3] = 1;
        cfg2.preset[0][4] = 1000;
        fx.trial(cfg2, "RequestNewPlayerCarEngineSound(replace)",
                 [&](int side, uint8_t* e, uint8_t*, uint8_t*) {
                     return (int64_t)(side ? rReq : oReq)(e, 2, -4.f,
                                                          1.1f);
                 });
        Cfg cfg3; // AC loop percent path (type 4, recent stop)
        cfg3.timeACStopped = 99500;
        cfg3.acPercent = 90;
        fx.trial(cfg3, "RequestNewPlayerCarEngineSound(ac)",
                 [&](int side, uint8_t* e, uint8_t*, uint8_t*) {
                     return (int64_t)(side ? rReq : oReq)(e, 4, -4.f,
                                                          1.1f);
                 });
        Cfg cfg4; cfg4.loaded[4][0] = 0x44; // player bank missing
        fx.trial(cfg4, "RequestNewPlayerCarEngineSound(no-bank)",
                 [&](int side, uint8_t* e, uint8_t*, uint8_t*) {
                     return (int64_t)(side ? rReq : oReq)(e, 3, -4.f,
                                                          1.1f);
                 });
    }
}

DT_TEST(worldaudio06, w23_wa06_process_c,
        "_ZN21CAEVehicleAudioEntity13ProcessAIPropER14cVehicleParams",
        "_ZN21CAEVehicleAudioEntity16ProcessDummyHeliER14cVehicleParams",
        "_ZN21CAEVehicleAudioEntity20ProcessDummySeaPlaneER14cVehicleParams",
        "_ZN21CAEVehicleAudioEntity17ProcessDummyRCCarER14cVehicleParams",
        "_ZN21CAEVehicleAudioEntity20ProcessDummyGolfCartER14cVehicleParams") {
    Fix fx(c);
    EntFn oProp = c.orig<EntFn>(
        "_ZN21CAEVehicleAudioEntity13ProcessAIPropER14cVehicleParams");
    EntFn rProp = c.rev<EntFn>(
        "_ZN21CAEVehicleAudioEntity13ProcessAIPropER14cVehicleParams");
    EntFn oHeli = c.orig<EntFn>(
        "_ZN21CAEVehicleAudioEntity16ProcessDummyHeliER14cVehicleParams");
    EntFn rHeli = c.rev<EntFn>(
        "_ZN21CAEVehicleAudioEntity16ProcessDummyHeliER14cVehicleParams");
    EntFn oSea = c.orig<EntFn>(
        "_ZN21CAEVehicleAudioEntity20ProcessDummySeaPlaneER14cVehicleParams");
    EntFn rSea = c.rev<EntFn>(
        "_ZN21CAEVehicleAudioEntity20ProcessDummySeaPlaneER14cVehicleParams");
    EntFn oRc = c.orig<EntFn>(
        "_ZN21CAEVehicleAudioEntity17ProcessDummyRCCarER14cVehicleParams");
    EntFn rRc = c.rev<EntFn>(
        "_ZN21CAEVehicleAudioEntity17ProcessDummyRCCarER14cVehicleParams");
    EntFn oGolf = c.orig<EntFn>(
        "_ZN21CAEVehicleAudioEntity20ProcessDummyGolfCartER14cVehicleParams");
    EntFn rGolf = c.rev<EntFn>(
        "_ZN21CAEVehicleAudioEntity20ProcessDummyGolfCartER14cVehicleParams");
    if (!oProp || !rProp || !oHeli || !rHeli || !oSea || !rSea ||
        !oRc || !rRc || !oGolf || !rGolf) {
        c.check(false, "wa06 process_c resolve");
        return;
    }
    auto run = [&](EntFn o, EntFn r, const Cfg& cfg,
                   const char* what) {
        fx.trial(cfg, what,
                 [&](int side, uint8_t* e, uint8_t* p, uint8_t*) {
                     (side ? r : o)(e, p);
                     return (int64_t)0;
                 });
    };
    { // AI prop: near/far camera, engine off cancel, bank gates
        Cfg cfg;
        run(oProp, rProp, cfg, "ProcessAIProp(near)");
        Cfg cfg2; cfg2.camX = -200.f; // distant volume path
        run(oProp, rProp, cfg2, "ProcessAIProp(far)");
        Cfg cfg3; cfg3.camX = -70.f;
        run(oProp, rProp, cfg3, "ProcessAIProp(mid)");
        Cfg cfg4; cfg4.vehFlags = 0; cfg4.pokeB(0x560, 0xFF);
        cfg4.preset[0][0] = 1; cfg4.preset[0][1] = 10;
        cfg4.preset[0][2] = 20; cfg4.preset[0][3] = 0;
        cfg4.preset[0][4] = 1000;
        cfg4.preset[1][0] = 2; cfg4.preset[1][1] = 11;
        cfg4.preset[1][2] = 20; cfg4.preset[1][3] = 1;
        cfg4.preset[1][4] = 1000;
        run(oProp, rProp, cfg4, "ProcessAIProp(off)");
        Cfg cfg5; cfg5.dummyBank = -1;
        run(oProp, rProp, cfg5, "ProcessAIProp(no-bank)");
        Cfg cfg6; cfg6.propC04 = 0.f; cfg6.gas = 0.f;
        cfg6.pokeB(0x560, 0); // pedal ratio path
        run(oProp, rProp, cfg6, "ProcessAIProp(pedal)");
    }
    { // dummy heli
        Cfg cfg;
        run(oHeli, rHeli, cfg, "ProcessDummyHeli(near)");
        Cfg cfg2; cfg2.camX = -200.f; cfg2.rotorA68 = 0.22f;
        run(oHeli, rHeli, cfg2, "ProcessDummyHeli(far-full)");
        Cfg cfg3; cfg3.rotorA68 = 0.f; cfg3.brake = 0.5f;
        run(oHeli, rHeli, cfg3, "ProcessDummyHeli(idle-brake)");
        Cfg cfg4; cfg4.loaded[4][0] = 0x44; // player bank missing
        run(oHeli, rHeli, cfg4, "ProcessDummyHeli(no-bank)");
        Cfg cfg5; cfg5.rotorFreq = 0.5f; // slew from preset
        run(oHeli, rHeli, cfg5, "ProcessDummyHeli(slew)");
    }
    { // dummy sea plane
        Cfg cfg;
        run(oSea, rSea, cfg, "ProcessDummySeaPlane(on)");
        Cfg cfg2; cfg2.vehSpeed75C = 0.22f;
        run(oSea, rSea, cfg2, "ProcessDummySeaPlane(full)");
        Cfg cfg3; cfg3.vehFlags = 0;
        cfg3.preset[0][0] = 3; cfg3.preset[0][1] = 10;
        cfg3.preset[0][2] = 0x13; cfg3.preset[0][3] = 0x11;
        cfg3.preset[0][4] = 1000;
        run(oSea, rSea, cfg3, "ProcessDummySeaPlane(off)");
        Cfg cfg4; cfg4.loaded[0][0] = 0x89; // 0x8A/0x13 missing
        run(oSea, rSea, cfg4, "ProcessDummySeaPlane(no-bank)");
    }
    { // dummy RC car
        Cfg cfg;
        run(oRc, rRc, cfg, "ProcessDummyRCCar(move)");
        Cfg cfg2; cfg2.fSpeed = 0.f;
        run(oRc, rRc, cfg2, "ProcessDummyRCCar(stop)");
        Cfg cfg3; cfg3.wrecked = 1;
        cfg3.preset[0][0] = 2; cfg3.preset[0][1] = 10;
        cfg3.preset[0][2] = 20; cfg3.preset[0][3] = 0;
        cfg3.preset[0][4] = 1000;
        run(oRc, rRc, cfg3, "ProcessDummyRCCar(wrecked)");
        Cfg cfg4; cfg4.dummySlot = -1; // all slots busy -> -1
        for (int i = 0; i < 10; ++i) {
            cfg4.dummySlotsBank[i] = (int16_t)(0x50 + i);
            cfg4.dummySlotsUsers[i] = 1;
        }
        run(oRc, rRc, cfg4, "ProcessDummyRCCar(no-slot)");
        Cfg cfg5; cfg5.dummySlot = 21; // slot holds other bank
        cfg5.dummySlotsBank[0] = 0x41;
        cfg5.dummySlotsUsers[0] = 1;
        run(oRc, rRc, cfg5, "ProcessDummyRCCar(retake)");
    }
    { // dummy golf cart
        Cfg cfg;
        run(oGolf, rGolf, cfg, "ProcessDummyGolfCart(move)");
        Cfg cfg2; cfg2.fSpeed = 0.5f; // ratio < 0.05 stop
        cfg2.preset[0][0] = 1; cfg2.preset[0][1] = 10;
        cfg2.preset[0][2] = 20; cfg2.preset[0][3] = 0;
        cfg2.preset[0][4] = 1000;
        run(oGolf, rGolf, cfg2, "ProcessDummyGolfCart(slow)");
        Cfg cfg3; cfg3.vehFlags = 0;
        cfg3.preset[0][0] = 1; cfg3.preset[0][1] = 10;
        cfg3.preset[0][2] = 20; cfg3.preset[0][3] = 0;
        cfg3.preset[0][4] = 1000;
        run(oGolf, rGolf, cfg3, "ProcessDummyGolfCart(off)");
        Cfg cfg4; cfg4.infoByte = 0x20; // ratio forced 0
        run(oGolf, rGolf, cfg4, "ProcessDummyGolfCart(info)");
        Cfg cfg5; cfg5.wrecked = 1;
        run(oGolf, rGolf, cfg5, "ProcessDummyGolfCart(wrecked)");
    }
}

} // namespace w23_wa06

// ---- worldaudio/01-world-streaming tier A sisa (37) -------------
// Fixture F1+F2+F3+F4 proposal: ms_aInfoForModel penuh + sentinel
// kedua sisi, sektor/repeat/LOD, modelinfo palsu bervtable
// recorder (GetModelType slot5/GetTimeInfo slot6/CreateInstance
// slot11 -> nullptr terhitung, GetAnimFileIndex slot15), pool
// palsu, populasi/grup, kamera/RsGlobal/oklusi, pool IPL +
// quadtree asli per sisi (ctor/AddItem fungsi sisi itu).
// Helper eksternal yang di-asm-label ke ORIG (ShouldModelBe-
// Streamed, LivesInThisNonOverlapSector, FindOtherUpgrade,
// RemoveSpecificDriverModelsForCar, FindPlayerWanted) membaca
// global orig: kedua sisi di-seed identik sebelum tiap run agar
// helper orig melihat state yang sama di kedua run. Entity
// m_pRwObject palsu bertipe 3 (bukan atomic/clump) membuat
// DeleteRwObject teramati tanpa destroy RW. Pointer dibandingkan
// sebagai indeks/offset. rand di-reseed per sisi.
namespace w23_wa01 {
using namespace w23;
namespace {

constexpr int kTotal = 26316, kInfoSz = 0x14;
constexpr int kEntN = 16, kNodeN = 64, kMiN = 32;
alignas(16) uint8_t g_ent[kEntN][0xC68];
alignas(16) uint8_t g_node[kNodeN][0x18];
alignas(16) uint8_t g_mi[kMiN][0x100];
alignas(16) uint8_t g_col[8][0x38];
alignas(16) uint8_t g_mat[16][0x50];
alignas(16) uint8_t g_rw[16][0x40];
alignas(16) uint8_t g_linkStore[16][0x18];
alignas(16) uint8_t g_entList[64 * 8];
alignas(16) uint8_t g_poolHdr[3][2][0x20];
alignas(16) uint8_t g_poolFlags[3][64];
alignas(16) uint8_t g_iplPoolHdr[2][0x20];
alignas(16) uint8_t g_treeBuf[2][0x40];
// batch45: pool quadtree + ptrnode untuk AddItem seedIpl;
// tanpa ini operator new deref pool null (crash wa01_ipl).
alignas(16) uint8_t g_qtPoolHdr[2][0x20];
alignas(16) uint8_t g_qtPoolStore[2][64 * 0x40];
alignas(16) uint8_t g_qtPoolFlags[2][64];
alignas(16) uint8_t g_pnPoolHdr[2][0x20];
alignas(16) uint8_t g_pnPoolStore[2][256 * 0x10];
alignas(16) uint8_t g_pnPoolFlags[2][256];
alignas(16) uint8_t g_iplDefs[2][256 * 0x34];
alignas(16) int8_t g_iplFlags[2][256];
alignas(16) uint8_t g_zoneInfo[0x40];
alignas(16) uint8_t g_wanted[0x40];
alignas(16) uint8_t g_rwCam[0xC0];
alignas(16) uint8_t g_atomic[0xA8];

int g_miType = 1;
int64_t g_miAnim = -1;
void* g_miTime = nullptr;
int g_createCount = 0;
uint8_t fakeType(void*) { return (uint8_t)g_miType; }
void* fakeTime(void*) { return g_miTime; }
void* fakeCreate(void*) { ++g_createCount; return nullptr; }
int64_t fakeAnim(void*) { return g_miAnim; }
void fakeDeleteRw(void* self) {
    // CBaseModelInfo::DeleteRwObject slot: clear m_pRwObject
    put<void*>(self, 0x40, nullptr);
}
void* g_miVtable[24] = {};
// batch46: vtable entitas palsu. Tanpa ini g_ent[0]=null
// dan panggilan virtual entitas (CreateRwObject di
// InstanceLoadedModelsInSectorList untuk entitas area
// cocok + rw null) deref vtable null -> crash
// instance_delete sebelum perbandingan apa pun.
void* fakeEntVirt(void*) { return nullptr; }
void* g_entVtable[64] = {};

struct EntSpec {
    int16_t model = 400;
    float x = 0, y = 0, z = 0;
    uint64_t flags = 0x80; // visible
    uint8_t area = 0, type = 8; // type<<3 in +0x5A
    uint16_t scan = 0;
    int rw = -1;      // g_rw index or -1 null
    int link = -1;    // m_pLastRenderedLink store idx or -1
    bool hasMat = false;
};
struct Cfg {
    EntSpec ent[kEntN];
    int nEnt = 4;
    // sector lists: kind, sectorIdx, entIdx list (-1 end)
    // batch51: ents[7] — daftar 6 entitas menulis
    // terminator -1 ke ents[6]; ukuran lama 6 menimpa
    // kind list berikut dan seedLists membaca
    // kind/idx sebagai entitas (g_ent[204] -> fault
    // 0x40 instance_delete).
    struct List { int kind; int idx; int ents[7]; };
    List lists[12] = {{-1, 0, {-1}}};
    int nLists = 0;
    void addList(int kind, int idx, std::initializer_list<int> es) {
        List& l = lists[nLists++];
        l.kind = kind; l.idx = idx;
        int i = 0;
        for (int e : es) l.ents[i++] = e;
        l.ents[i] = -1;
    }
    // info presets: model, status, flags
    int infoPre[24][3] = {{-1, 0, 0}};
    int nInfoPre = 0;
    void info(int model, int status, int flags) {
        infoPre[nInfoPre][0] = model;
        infoPre[nInfoPre][1] = status;
        infoPre[nInfoPre][2] = flags;
        ++nInfoPre;
    }
    // modelinfo assign: model -> mi index; mi specs
    int miAssign[24][2] = {{-1, 0}};
    int nMiAssign = 0;
    struct MiSpec {
        int type = 1; int64_t anim = -1; float lod = 100.f;
        int16_t numRefs = 1; int rw = -1; int col = 0;
        bool time = false; uint8_t on = 0, off = 0;
        uint8_t byte7E = 0, byte80 = 0;
    };
    MiSpec mi[kMiN];
    int currArea = 0, currLevel = 1;
    uint16_t scanCode = 7;
    float farClip = 300.f, lodMult = 1.f;
    int32_t pedsLoaded[8] = {-1, -1, -1, -1, -1, -1, -1, -1};
    int numPedsLoaded = 0;
    int16_t vehLoaded[23];
    int16_t apprCars[23], inapprCars[23], boats[23];
    int16_t gangCars[11][23];
    Cfg() {
        for (int i = 0; i < 23; ++i)
            vehLoaded[i] = apprCars[i] = inapprCars[i] = boats[i] =
                -1;
        for (auto& g : gangCars)
            for (int i = 0; i < 23; ++i) g[i] = -1;
    }
    int channel[2][16];
    bool channelInit = false;
    int poolEnts[3][8] = {{-1}, {-1}, {-1}}; // building/dummy/veh
    int poolFree[3][8] = {{-1}, {-1}, {-1}};
    bool zoneInfo = false;
    bool playerPed = false;
    int wantedLevel = 0;
    uint32_t timer = 100000;
    // IPL defs: slot, bb(l,t,r,b), interior, loaded, ignore
    struct Ipl { int slot; float bb[4]; int interior, loaded,
                 ignore; };
    Ipl ipls[8] = {{-1, {0, 0, 0, 0}, 0, 0, 0}};
    int nIpls = 0;
    // occluder
    int16_t occ[6] = {0, 0, 400, 400, 400, 0}; // cx cy cz len wid hgt
    uint8_t occRot[3] = {0, 0, 0};
    int numActiveOcc = 0;
    // active occluder preset (for IsEntityOccluded)
    int16_t actDist = 0;
    int8_t actLines = 0, actFaces = 0;
    float actLine[6][5] = {};
    float actNormal[3][3] = {};
    float actOffset[3] = {};
    float camPos[3] = {0, 0, 0};
    float viewMat[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
};

// batch48: crash guard per sisi (instance_delete/
// occluder sig11 batch47 tanpa nama tahap).
// batch49: fault address ikut label (instance loaded
// orig crash belum berakar; alamat fault membedakan
// deref null/garbage/pool).
sigjmp_buf g_crashJmp;
volatile int g_crashSig = 0;
volatile int g_crashArmed = 0;
volatile uintptr_t g_crashFault = 0;
void crashHandler(int sig, siginfo_t* info, void*) {
    if (g_crashArmed) {
        g_crashSig = sig;
        g_crashFault =
            reinterpret_cast<uintptr_t>(info ? info->si_addr
                                             : nullptr);
        siglongjmp(g_crashJmp, 1);
    }
    std::signal(sig, SIG_DFL);
    std::raise(sig);
}
void crashInstall() {
    static bool done = false;
    if (done) return;
    done = true;
    struct sigaction sa {};
    sa.sa_sigaction = crashHandler;
    sa.sa_flags = SA_SIGINFO;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGSEGV, &sa, nullptr);
    sigaction(SIGABRT, &sa, nullptr);
    sigaction(SIGBUS, &sa, nullptr);
    sigaction(SIGFPE, &sa, nullptr);
    sigaction(SIGILL, &sa, nullptr);
}

struct Fix {
    dt::Ctx* c = nullptr;
    bool ok = false;
    // paired globals: name, size
    struct PG { const char* name; size_t n; G g; };
    std::vector<PG> pgs;
    G& pg(const char* name) {
        for (auto& p : pgs)
            if (!std::strcmp(p.name, name)) return p.g;
        static G dummy;
        return dummy;
    }
    explicit Fix(dt::Ctx& ctx) : c(&ctx) {
        Side o{&ctx, false}, r{&ctx, true};
        auto add = [&](const char* name, size_t n) {
            PG p{name, n, {}};
            gpair(ctx, o, r, name, n, p.g);
            pgs.push_back(p);
        };
        // Orig static tidak ter-ekspor: sisi orig by-address
        // base+addr, sisi rev tetap dlsym rev_<name>. Base
        // diturunkan dari anchor TheCamera (dynsym 0xBBA8D0);
        // ctx.origAtFn tidak bisa dipakai karena loader hanya
        // menerima alamat baris ledger fungsi, bukan data.
        auto addAt = [&](const char* name, unsigned addr,
                         size_t n) {
            PG p{name, n, {}};
            uint8_t* anchor = o.sym("TheCamera");
            p.g.o = anchor ? anchor - 0xBBA8D0 + addr : nullptr;
            p.g.r = r.sym(name);
            p.g.n = n;
            if (!p.g.o || !p.g.r) ctx.check(false, name);
            pgs.push_back(p);
        };
        add("_ZN10CStreaming16ms_aInfoForModelE", kTotal * kInfoSz);
        add("_ZN10CStreaming8ms_filesE", 8 * 0x30);
        add("_ZN10CStreaming21ms_numModelsRequestedE", 4);
        add("_ZN10CStreaming22ms_numPriorityRequestsE", 4);
        add("_ZN10CStreaming13ms_memoryUsedE", 4);
        add("_ZN10CStreaming18ms_memoryAvailableE", 4);
        add("_ZN10CStreaming19ms_disableStreamingE", 1);
        add("_ZN10CStreaming10ms_channelE", 2 * 0x98);
        add("_ZN10CStreaming13ms_pedsLoadedE", 32);
        add("_ZN10CStreaming16ms_numPedsLoadedE", 4);
        add("_ZN10CStreaming17ms_vehiclesLoadedE", 0x2E);
        add("_ZN10CStreaming18ms_currentZoneTypeE", 4);
        add("_ZN10CStreaming14ms_loadedGangsE", 2);
        add("_ZN10CStreaming17ms_loadedGangCarsE", 2);
        add("_ZN10CStreaming20ms_rwObjectInstancesE", 0x68);
        add("_ZN10CStreaming19ms_pStartLoadedListE", 8);
        add("_ZN10CStreaming17ms_pEndLoadedListE", 8);
        add("_ZN10CStreaming22ms_pStartRequestedListE", 8);
        add("_ZN10CStreaming20ms_pEndRequestedListE", 8);
        add("_ZN14CStreamingInfo13ms_pArrayBaseE", 8);
        add("_ZN6CWorld11ms_aSectorsE", 14400 * 0x10);
        add("_ZN6CWorld17ms_aRepeatSectorsE", 256 * 0x18);
        add("_ZN6CWorld15ms_aLodPtrListsE", 900 * 8);
        add("_ZN6CWorld19ms_nCurrentScanCodeE", 2);
        add("_ZN6CWorld7PlayersE", 2 * 0x1D8);
        add("_ZN6CWorld13PlayerInFocusE", 4);
        add("_ZN10CModelInfo16ms_modelInfoPtrsE", 20000 * 8);
        add("_ZN11CPopulation11m_CarGroupsE", 34 * 23 * 2);
        add("_ZN11CPopulation17m_nNumCarsInGroupE", 34 * 2);
        add("_ZN11CPopulation11m_PedGroupsE", 57 * 21 * 2);
        add("_ZN11CPopulation17m_nNumPedsInGroupE", 57 * 2);
        add("_ZN11CPopulation18m_TranslationArrayE", 33 * 3 * 4);
        add("_ZN11CPopulation16CurrentWorldZoneE", 4);
        add("_ZN11CPopulation23m_AppropriateLoadedCarsE", 0x2E);
        add("_ZN11CPopulation25m_InAppropriateLoadedCarsE", 0x2E);
        add("_ZN11CPopulation13m_LoadedBoatsE", 0x2E);
        add("_ZN11CPopulation16m_LoadedGangCarsE", 11 * 0x2E);
        add("_ZN9CPopCycle15m_pCurrZoneInfoE", 8);
        add("_ZN9CTheZones11m_CurrLevelE", 4);
        add("_ZN5CGame8currAreaE", 4);
        add("_ZN6CClock18ms_nGameClockHoursE", 1);
        add("_ZN6CClock20ms_nGameClockMinutesE", 1);
        add("TheCamera", 0xA60);
        add("_ZN9CRenderer16ms_fFarClipPlaneE", 4);
        // gpEntityList 0xBD3E48 (Renderer.cpp:278); orig
        // _ZL12gpEntityList tidak ter-ekspor libGTASA.so.
        addAt("_ZL12gpEntityList", 0xBD3E48, 8);
        add("PC_Scratch", 0x100);
        add("_ZN6CPools16ms_pBuildingPoolE", 8);
        add("_ZN6CPools13ms_pDummyPoolE", 8);
        add("_ZN6CPools15ms_pVehiclePoolE", 8);
        add("_ZN9CIplStore8ms_pPoolE", 8);
        add("_ZN9CIplStore12ms_pQuadTreeE", 8);
        add("_ZN17CVehicleModelInfo17ms_linkedUpgradesE", 0x7C);
        add("_ZN10COcclusion16aActiveOccludersE", 28 * 0xAC);
        add("_ZN10COcclusion18NumActiveOccludersE", 4);
        add("gOccluderCoors", 8 * 12);
        add("gCenterOnScreen", 12);
        add("gOccluderCoorsOnScreen", 8 * 12);
        add("gOccluderCoorsValid", 8);
        add("gMinXInOccluder", 4);
        add("gMaxXInOccluder", 4);
        add("gMinYInOccluder", 4);
        add("gMaxYInOccluder", 4);
        add("RsGlobal", 0x10);
        add("_ZN5CDraw7ms_fFOVE", 4);
        add("_ZN6CTimer22m_snTimeInMillisecondsE", 4);
        add("_ZN11CEscalators6aArrayE", 32 * 0x208);
        ok = true;
        for (auto& p : pgs)
            if (!p.g.o || !p.g.r) ok = false;
        if (!ok) ctx.check(false, "wa01 globals resolve");
        for (auto& s : g_entVtable)
            s = (void*)&fakeEntVirt;
        for (auto& s : g_miVtable) s = nullptr;
        g_miVtable[5] = (void*)&fakeType;
        g_miVtable[6] = (void*)&fakeTime;
        g_miVtable[9] = (void*)&fakeDeleteRw;
        g_miVtable[11] = (void*)&fakeCreate;
        g_miVtable[15] = (void*)&fakeAnim;
    }

    uint8_t* infoBase(int side) {
        return pg("_ZN10CStreaming16ms_aInfoForModelE").side(side);
    }
    void seedInfo(int side, const Cfg& cfg) {
        uint8_t* base = infoBase(side);
        std::memset(base, 0, kTotal * kInfoSz);
        for (int i = 0; i < kTotal; ++i) {
            uint8_t* e = base + i * kInfoSz;
            put<int16_t>(e, 0x00, -1);
            put<int16_t>(e, 0x02, -1);
            put<int16_t>(e, 0x04, -1);
            put<uint32_t>(e, 0x08, (uint32_t)(i * 10));
            put<uint32_t>(e, 0x0C, 1); // cdSize
        }
        auto link = [&](int a, int b) {
            put<int16_t>(base + a * kInfoSz, 0x00, (int16_t)b);
            put<int16_t>(base + b * kInfoSz, 0x02, (int16_t)a);
        };
        link(26312, 26313);
        link(26314, 26315);
        for (int i = 0; i < cfg.nInfoPre; ++i) {
            uint8_t* e = base + cfg.infoPre[i][0] * kInfoSz;
            put<uint8_t>(e, 0x10, (uint8_t)cfg.infoPre[i][1]);
            put<uint8_t>(e, 0x06, (uint8_t)cfg.infoPre[i][2]);
            if (cfg.infoPre[i][1] == 1) { // LOADED: loaded list
                // insert after start sentinel via next/prev
                int16_t nxt = get<int16_t>(base + 26312 * kInfoSz, 0);
                put<int16_t>(e, 0x00, nxt);
                put<int16_t>(e, 0x02, 26312);
                put<int16_t>(base + nxt * kInfoSz, 0x02,
                             (int16_t)cfg.infoPre[i][0]);
                put<int16_t>(base + 26312 * kInfoSz, 0x00,
                             (int16_t)cfg.infoPre[i][0]);
            }
            if (cfg.infoPre[i][1] == 2) { // REQUESTED list
                int16_t nxt = get<int16_t>(base + 26314 * kInfoSz, 0);
                put<int16_t>(e, 0x00, nxt);
                put<int16_t>(e, 0x02, 26314);
                put<int16_t>(base + nxt * kInfoSz, 0x02,
                             (int16_t)cfg.infoPre[i][0]);
                put<int16_t>(base + 26314 * kInfoSz, 0x00,
                             (int16_t)cfg.infoPre[i][0]);
            }
        }
        auto setPtr = [&](const char* name, void* p) {
            put<void*>(pg(name).side(side), 0, p);
        };
        setPtr("_ZN14CStreamingInfo13ms_pArrayBaseE", base);
        setPtr("_ZN10CStreaming19ms_pStartLoadedListE",
               base + 26312 * kInfoSz);
        setPtr("_ZN10CStreaming17ms_pEndLoadedListE",
               base + 26313 * kInfoSz);
        setPtr("_ZN10CStreaming22ms_pStartRequestedListE",
               base + 26314 * kInfoSz);
        setPtr("_ZN10CStreaming20ms_pEndRequestedListE",
               base + 26315 * kInfoSz);
    }
    void seedArena(const Cfg& cfg) {
        // batch50: reseat vtable palsu tiap seed.
        // InstanceLoadedModels orig crash fault=0x40
        // (slot CreateRwObject dari vtable null) di
        // batch49 walau Fix ctor mengisi slot: case
        // sebelumnya dalam proses yang sama dapat
        // menimpa array bersama ini. Rev tidak crash
        // karena panggilan virtualnya ter-devirtualize
        // ke badan rev. INFERENSI dari fault+urutan.
        for (auto& sl : g_entVtable)
            sl = (void*)&fakeEntVirt;
        for (auto& sl : g_miVtable) sl = nullptr;
        g_miVtable[5] = (void*)&fakeType;
        g_miVtable[6] = (void*)&fakeTime;
        g_miVtable[9] = (void*)&fakeDeleteRw;
        g_miVtable[11] = (void*)&fakeCreate;
        g_miVtable[15] = (void*)&fakeAnim;
        std::memset(g_ent, 0, sizeof g_ent);
        std::memset(g_node, 0, sizeof g_node);
        std::memset(g_mi, 0, sizeof g_mi);
        std::memset(g_col, 0, sizeof g_col);
        std::memset(g_mat, 0, sizeof g_mat);
        std::memset(g_rw, 0, sizeof g_rw);
        std::memset(g_linkStore, 0, sizeof g_linkStore);
        std::memset(g_entList, 0, sizeof g_entList);
        std::memset(g_zoneInfo, 0, sizeof g_zoneInfo);
        std::memset(g_wanted, 0, sizeof g_wanted);
        std::memset(g_rwCam, 0, sizeof g_rwCam);
        std::memset(g_atomic, 0, sizeof g_atomic);
        put<float>(g_rwCam, 0xAC, 300.f); // far clip
        for (int i = 0; i < 8; ++i) {
            uint8_t* col = g_col[i];
            put<float>(col, 0x00, -1.f); put<float>(col, 0x04, -1.f);
            put<float>(col, 0x08, -1.f);
            put<float>(col, 0x0C, 1.f); put<float>(col, 0x10, 1.f);
            put<float>(col, 0x14, 1.f);
            put<float>(col, 0x24, 2.f); // sphere radius
        }
        for (int i = 0; i < kMiN; ++i) {
            uint8_t* mi = g_mi[i];
            put<void*>(mi, 0x00, g_miVtable);
            put<int16_t>(mi, 0x22, cfg.mi[i].numRefs);
            put<int16_t>(mi, 0x24, -1); // txd
            put<float>(mi, 0x38, cfg.mi[i].lod);
            put<void*>(mi, 0x40,
                       cfg.mi[i].rw >= 0 ? (void*)g_rw[cfg.mi[i].rw]
                                         : nullptr);
            put<void*>(mi, 0x30, g_col[cfg.mi[i].col]);
            put<uint8_t>(mi, 0x7E, cfg.mi[i].byte7E);
            put<uint8_t>(mi, 0x80, cfg.mi[i].byte80);
        }
        for (int i = 0; i < 16; ++i) {
            g_rw[i][0] = 3; // neither atomic nor clump
            uint8_t* m = g_mat[i];
            put<float>(m, 0x00, 1.f); put<float>(m, 0x14, 1.f);
            put<float>(m, 0x28, 1.f);
        }
        for (int i = 0; i < kEntN; ++i) {
            const EntSpec& s = cfg.ent[i];
            uint8_t* e = g_ent[i];
            put<void*>(e, 0x00, g_entVtable);
            put<float>(e, 0x08, s.x);
            put<float>(e, 0x0C, s.y);
            put<float>(e, 0x10, s.z);
            if (s.hasMat) {
                put<void*>(e, 0x18, g_mat[i]);
                put<float>(g_mat[i], 0x30, s.x);
                put<float>(g_mat[i], 0x34, s.y);
                put<float>(g_mat[i], 0x38, s.z);
            }
            put<void*>(e, 0x20,
                       s.rw >= 0 ? (void*)g_rw[s.rw] : nullptr);
            put<uint64_t>(e, 0x28, s.flags);
            put<int16_t>(e, 0x32, s.model);
            put<void*>(e, 0x40,
                       s.link >= 0 ? (void*)g_linkStore[s.link]
                                   : nullptr);
            put<uint16_t>(e, 0x48, s.scan);
            put<uint8_t>(e, 0x4B, s.area);
            put<uint8_t>(e, 0x5A, s.type);
            // vehicle target fields
            put<int32_t>(e, 0x738, 0);
            put<uint8_t>(e, 0x610, 1);
        }
        put<int32_t>(g_wanted, 0x2C, cfg.wantedLevel);
    }
    void seedSide(int side, const Cfg& cfg) {
        auto S = [&](const char* name) {
            return pg(name).side(side);
        };
        seedInfo(side, cfg);
        std::memset(S("_ZN10CStreaming8ms_filesE"), 0, 8 * 0x30);
        for (int i = 0; i < 8; ++i)
            put<int32_t>(S("_ZN10CStreaming8ms_filesE"),
                         i * 0x30 + 0x2C, 1000 * (i + 1));
        put<int32_t>(S("_ZN10CStreaming21ms_numModelsRequestedE"), 0,
                     0);
        put<int32_t>(S("_ZN10CStreaming22ms_numPriorityRequestsE"),
                     0, 0);
        put<int32_t>(S("_ZN10CStreaming13ms_memoryUsedE"), 0, 0);
        put<uint32_t>(S("_ZN10CStreaming18ms_memoryAvailableE"), 0,
                      25600000);
        put<uint8_t>(S("_ZN10CStreaming19ms_disableStreamingE"), 0,
                     0);
        uint8_t* chan = S("_ZN10CStreaming10ms_channelE");
        std::memset(chan, 0, 2 * 0x98);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 16; ++i)
                put<int32_t>(chan, ch * 0x98 + i * 4,
                             cfg.channelInit ? cfg.channel[ch][i]
                                             : -1);
        for (int i = 0; i < 8; ++i)
            put<int32_t>(S("_ZN10CStreaming13ms_pedsLoadedE"), i * 4,
                         cfg.pedsLoaded[i]);
        put<int32_t>(S("_ZN10CStreaming16ms_numPedsLoadedE"), 0,
                     cfg.numPedsLoaded);
        std::memcpy(S("_ZN10CStreaming17ms_vehiclesLoadedE"),
                    cfg.vehLoaded, 0x2E);
        put<int32_t>(S("_ZN10CStreaming18ms_currentZoneTypeE"), 0,
                     3);
        put<int16_t>(S("_ZN10CStreaming14ms_loadedGangsE"), 0, 5);
        put<int16_t>(S("_ZN10CStreaming17ms_loadedGangCarsE"), 0, 6);
        // rw object instances: sentinels + free store links
        uint8_t* inst = S("_ZN10CStreaming20ms_rwObjectInstancesE");
        std::memset(inst, 0, 0x68);
        auto linkAt = [&](int idx) -> uint8_t* {
            return idx < 4 ? inst + idx * 0x18 : g_linkStore[idx - 4];
        };
        // used: first(0) <-> last(1); free: firstFree(2) -> store
        // 0..15 -> lastFree(3)
        put<void*>(inst + 0x00, 0x10, inst + 0x18);
        put<void*>(inst + 0x18, 0x08, inst + 0x00);
        put<void*>(inst + 0x30, 0x10, g_linkStore[0]);
        put<void*>(g_linkStore[0], 0x08, inst + 0x30);
        for (int i = 0; i < 16; ++i) {
            put<void*>(g_linkStore[i], 0x00, nullptr);
            put<void*>(g_linkStore[i], 0x10,
                       i < 15 ? (void*)g_linkStore[i + 1]
                              : (void*)(inst + 0x48));
            if (i > 0)
                put<void*>(g_linkStore[i], 0x08, g_linkStore[i - 1]);
        }
        put<void*>(inst + 0x48, 0x08, g_linkStore[15]);
        put<void*>(inst, 0x60, g_linkStore[0]);
        (void)linkAt;
        // sectors
        std::memset(S("_ZN6CWorld11ms_aSectorsE"), 0, 14400 * 0x10);
        std::memset(S("_ZN6CWorld17ms_aRepeatSectorsE"), 0,
                    256 * 0x18);
        std::memset(S("_ZN6CWorld15ms_aLodPtrListsE"), 0, 900 * 8);
        put<uint16_t>(S("_ZN6CWorld19ms_nCurrentScanCodeE"), 0,
                      cfg.scanCode);
        std::memset(S("_ZN6CWorld7PlayersE"), 0, 2 * 0x1D8);
        if (cfg.playerPed) {
            put<void*>(S("_ZN6CWorld7PlayersE"), 0x00, g_ent[15]);
            put<void*>(g_ent[15], 0x708, nullptr);
        }
        put<int32_t>(S("_ZN6CWorld13PlayerInFocusE"), 0, 0);
        // model info ptrs
        uint8_t* ptrs = S("_ZN10CModelInfo16ms_modelInfoPtrsE");
        for (int i = 0; i < 20000; ++i)
            put<void*>(ptrs, i * 8, g_mi[0]);
        for (int i = 0; i < cfg.nMiAssign; ++i)
            put<void*>(ptrs, cfg.miAssign[i][0] * 8,
                       g_mi[cfg.miAssign[i][1]]);
        // population groups
        uint8_t* carG = S("_ZN11CPopulation11m_CarGroupsE");
        uint8_t* numCar = S("_ZN11CPopulation17m_nNumCarsInGroupE");
        std::memset(carG, 0, 34 * 23 * 2);
        std::memset(numCar, 0, 34 * 2);
        auto carGroup = [&](int g, std::initializer_list<int> ms) {
            int i = 0;
            for (int m : ms) {
                put<uint16_t>(carG, (g * 23 + i) * 2, (uint16_t)m);
                ++i;
            }
            put<int16_t>(numCar, g * 2, (int16_t)i);
        };
        carGroup(29, {446, 447});       // boats
        carGroup(18, {411, 412});       // gang 0
        carGroup(0, {400, 401, 402});   // zone group 0
        uint8_t* pedG = S("_ZN11CPopulation11m_PedGroupsE");
        uint8_t* numPed = S("_ZN11CPopulation17m_nNumPedsInGroupE");
        std::memset(pedG, 0, 57 * 21 * 2);
        std::memset(numPed, 0, 57 * 2);
        for (int g = 0; g < 57; ++g) {
            put<int16_t>(numPed, g * 2, 4);
            for (int i = 0; i < 4; ++i)
                put<uint16_t>(pedG, (g * 21 + i) * 2,
                              (uint16_t)(100 + g * 4 + i));
        }
        uint8_t* trans = S("_ZN11CPopulation18m_TranslationArrayE");
        std::memset(trans, 0, 33 * 3 * 4);
        for (int i = 0; i < 33 * 3; ++i)
            put<int32_t>(trans, i * 4, i % 57);
        put<int32_t>(S("_ZN11CPopulation16CurrentWorldZoneE"), 0, 0);
        std::memcpy(S("_ZN11CPopulation23m_AppropriateLoadedCarsE"),
                    cfg.apprCars, 0x2E);
        std::memcpy(
            S("_ZN11CPopulation25m_InAppropriateLoadedCarsE"),
            cfg.inapprCars, 0x2E);
        std::memcpy(S("_ZN11CPopulation13m_LoadedBoatsE"), cfg.boats,
                    0x2E);
        std::memcpy(S("_ZN11CPopulation16m_LoadedGangCarsE"),
                    cfg.gangCars, 11 * 0x2E);
        put<void*>(S("_ZN9CPopCycle15m_pCurrZoneInfoE"), 0,
                   cfg.zoneInfo ? (void*)g_zoneInfo : nullptr);
        put<int32_t>(S("_ZN9CTheZones11m_CurrLevelE"), 0,
                     cfg.currLevel);
        put<int32_t>(S("_ZN5CGame8currAreaE"), 0, cfg.currArea);
        put<uint8_t>(S("_ZN6CClock18ms_nGameClockHoursE"), 0, 12);
        put<uint8_t>(S("_ZN6CClock20ms_nGameClockMinutesE"), 0, 0);
        uint8_t* cam = S("TheCamera");
        std::memset(cam, 0, 0xA60);
        put<float>(cam, 0x08, cfg.camPos[0]);
        put<float>(cam, 0x0C, cfg.camPos[1]);
        put<float>(cam, 0x10, cfg.camPos[2]);
        put<float>(cam, 0xF4, cfg.lodMult);
        put<void*>(cam, 0x930, g_rwCam);
        for (int i = 0; i < 16; ++i)
            put<float>(cam, 0xA10 + i * 4, cfg.viewMat[i]);
        put<float>(S("_ZN9CRenderer16ms_fFarClipPlaneE"), 0,
                   cfg.farClip);
        put<void*>(S("_ZL12gpEntityList"), 0, g_entList);
        std::memset(S("PC_Scratch"), 0, 0x100);
        // pools
        const char* poolNames[3] = {"_ZN6CPools16ms_pBuildingPoolE",
                                    "_ZN6CPools13ms_pDummyPoolE",
                                    "_ZN6CPools15ms_pVehiclePoolE"};
        const int strides[3] = {0x60, 0x60, 0xC68};
        for (int p = 0; p < 3; ++p) {
            uint8_t* hdr = g_poolHdr[p][side];
            std::memset(hdr, 0, 0x20);
            std::memset(g_poolFlags[p], 0x80, 64);
            // storage: entity arena slots (stride differs; pool
            // iteration uses stride over storage base = g_ent[0]
            // only valid for vehicle stride; building/dummy use
            // dedicated compact storage in g_node area? Use
            // g_ent base with stride 0x60 would misalign entity
            // fields. Instead storage points to per-pool arena
            // carved from g_mi? Simpler: pool storage = g_ent[0]
            // and cfg.poolEnts indexes are entity indices only
            // for vehicle pool; building/dummy trials place
            // entities at 0x60 stride in g_poolStore below.
            put<void*>(hdr, 0x00, poolStore(p));
            put<void*>(hdr, 0x08, g_poolFlags[p]);
            put<int32_t>(hdr, 0x10, 8);
            put<int32_t>(hdr, 0x14, 0);
            put<void*>(S(poolNames[p]), 0, hdr);
            for (int i = 0; i < 8; ++i) {
                if (cfg.poolEnts[p][i] >= 0)
                    g_poolFlags[p][i] = 1;
                if (cfg.poolFree[p][i] >= 0)
                    g_poolFlags[p][cfg.poolFree[p][i]] = 0x80;
            }
        }
        // linked upgrades: pairs (1000,1001),(1002,1003)
        uint8_t* lu = S("_ZN17CVehicleModelInfo17ms_linkedUpgradesE");
        std::memset(lu, 0, 0x7C);
        put<int16_t>(lu, 0x00, 1000);
        put<int16_t>(lu, 0x02, 1002);
        put<int16_t>(lu, 0x3C, 1001);
        put<int16_t>(lu, 0x3E, 1003);
        put<int32_t>(lu, 0x78, 2);
        // occlusion
        uint8_t* act = S("_ZN10COcclusion16aActiveOccludersE");
        std::memset(act, 0, 28 * 0xAC);
        put<int16_t>(act, 0x78, cfg.actDist);
        put<int8_t>(act, 0x7A, cfg.actLines);
        put<int8_t>(act, 0x7B, cfg.actFaces);
        for (int i = 0; i < 6; ++i)
            for (int j = 0; j < 5; ++j)
                put<float>(act, i * 0x14 + j * 4, cfg.actLine[i][j]);
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j)
                put<float>(act, 0x7C + i * 12 + j * 4,
                           cfg.actNormal[i][j]);
            put<float>(act, 0xA0 + i * 4, cfg.actOffset[i]);
        }
        put<int32_t>(S("_ZN10COcclusion18NumActiveOccludersE"), 0,
                     cfg.numActiveOcc);
        for (const char* n : {"gOccluderCoors", "gCenterOnScreen",
                              "gOccluderCoorsOnScreen",
                              "gOccluderCoorsValid"})
            std::memset(S(n), 0, pg(n).n);
        put<float>(S("gMinXInOccluder"), 0, 0.f);
        put<float>(S("gMaxXInOccluder"), 0, 0.f);
        put<float>(S("gMinYInOccluder"), 0, 0.f);
        put<float>(S("gMaxYInOccluder"), 0, 0.f);
        uint8_t* rs = S("RsGlobal");
        std::memset(rs, 0, 0x10);
        put<int32_t>(rs, 0x08, 1920);
        put<int32_t>(rs, 0x0C, 1080);
        put<float>(S("_ZN5CDraw7ms_fFOVE"), 0, 70.f);
        put<uint32_t>(S("_ZN6CTimer22m_snTimeInMillisecondsE"), 0,
                      cfg.timer);
        std::memset(S("_ZN11CEscalators6aArrayE"), 0, 32 * 0x208);
        // sector lists (nodes shared arena, rebuilt per seed)
        seedLists(side, cfg);
    }
    alignas(16) uint8_t g_poolStoreBuf[2][8 * 0x60];
    uint8_t* poolStore(int p) {
        return p == 2 ? g_ent[0] : g_poolStoreBuf[p];
    }
    void seedPoolStore(const Cfg& cfg) {
        for (int p = 0; p < 2; ++p) {
            std::memset(g_poolStoreBuf[p], 0, 8 * 0x60);
            for (int i = 0; i < 8; ++i) {
                int ei = cfg.poolEnts[p][i];
                if (ei < 0) continue;
                // copy head 0x60 of entity spec
                std::memcpy(g_poolStoreBuf[p] + i * 0x60, g_ent[ei],
                            0x60);
            }
        }
    }
    void seedLists(int side, const Cfg& cfg) {
        int nodeIdx = 0;
        for (int li = 0; li < cfg.nLists; ++li) {
            const auto& l = cfg.lists[li];
            uint8_t* head = nullptr;
            if (l.kind == 0)
                head = pg("_ZN6CWorld11ms_aSectorsE").side(side) +
                       l.idx * 0x10;
            else if (l.kind == 1)
                head = pg("_ZN6CWorld11ms_aSectorsE").side(side) +
                       l.idx * 0x10 + 8;
            else if (l.kind == 2)
                head = pg("_ZN6CWorld17ms_aRepeatSectorsE")
                           .side(side) +
                       l.idx * 0x18 + 0x10;
            else if (l.kind == 3)
                head = pg("_ZN6CWorld17ms_aRepeatSectorsE")
                           .side(side) +
                       l.idx * 0x18;
            else if (l.kind == 4)
                head = pg("_ZN6CWorld17ms_aRepeatSectorsE")
                           .side(side) +
                       l.idx * 0x18 + 8;
            else
                head = pg("_ZN6CWorld15ms_aLodPtrListsE").side(side) +
                       l.idx * 8;
            uint8_t* prevNode = nullptr;
            for (int i = 0; l.ents[i] >= 0; ++i) {
                uint8_t* node = g_node[nodeIdx++];
                put<void*>(node, 0x00, g_ent[l.ents[i]]);
                put<void*>(node, 0x08, nullptr);
                put<void*>(node, 0x10, prevNode);
                if (prevNode) put<void*>(prevNode, 0x08, node);
                else put<void*>(head, 0, node);
                prevNode = node;
            }
        }
    }
    void seedIpl(int side, const Cfg& cfg, dt::Ctx& ctx) {
        // pool header + defs per side; quadtree built with the
        // side's own ctor/AddItem (setup functions, not claimed)
        uint8_t* hdr = g_iplPoolHdr[side];
        std::memset(hdr, 0, 0x20);
        std::memset(g_iplDefs[side], 0, sizeof g_iplDefs[side]);
        std::memset(g_iplFlags[side], 0x80, 256);
        put<void*>(hdr, 0x00, g_iplDefs[side]);
        put<void*>(hdr, 0x08, g_iplFlags[side]);
        put<int32_t>(hdr, 0x10, 256);
        put<int32_t>(hdr, 0x14, 0);
        put<void*>(pg("_ZN9CIplStore8ms_pPoolE").side(side), 0, hdr);
        for (int i = 0; i < cfg.nIpls; ++i) {
            const auto& d = cfg.ipls[i];
            uint8_t* def = g_iplDefs[side] + d.slot * 0x34;
            g_iplFlags[side][d.slot] = 1;
            put<float>(def, 0x00, d.bb[0]);
            put<float>(def, 0x04, d.bb[1]);
            put<float>(def, 0x08, d.bb[2]);
            put<float>(def, 0x0C, d.bb[3]);
            std::snprintf((char*)def + 0x10, 18, "ipl%d", d.slot);
            put<uint8_t>(def, 0x2C, (uint8_t)d.interior);
            put<uint8_t>(def, 0x2D, (uint8_t)d.loaded);
            put<uint8_t>(def, 0x2F, (uint8_t)d.ignore);
        }
        g_iplFlags[side][0] = 1; // generic
        // quadtree root in static buffer, ctor per side
        using CtorFn = void (*)(void*, const float*, int32_t);
        using AddFn = void (*)(void*, void*, const float*);
        Side s{&ctx, side != 0};
        CtorFn ctor = s.fn<CtorFn>("_ZN13CQuadTreeNodeC1ERK5CRecti");
        AddFn add = s.fn<AddFn>(
            "_ZN13CQuadTreeNode7AddItemEPvRK5CRect");
        // Seed pool quadtree/ptrnode per sisi (reset tiap
        // seed agar alokasi deterministik dua sisi).
        auto seedPool = [&](uint8_t* hdr, uint8_t* store,
                            uint8_t* flags, int n,
                            const char* global) {
            std::memset(hdr, 0, 0x20);
            std::memset(flags, 0x80, (size_t)n);
            put<void*>(hdr, 0x00, store);
            put<void*>(hdr, 0x08, flags);
            put<int32_t>(hdr, 0x10, n);
            put<int32_t>(hdr, 0x14, -1);
            if (uint8_t* g = s.sym(global))
                put<void*>(g, 0, hdr);
        };
        seedPool(g_qtPoolHdr[side], g_qtPoolStore[side],
                 g_qtPoolFlags[side], 64,
                 "_ZN13CQuadTreeNode20ms_pQuadTreeNodePoolE");
        seedPool(g_pnPoolHdr[side], g_pnPoolStore[side],
                 g_pnPoolFlags[side], 256,
                 "_ZN6CPools25ms_pPtrNodeSingleLinkPoolE");
        std::memset(g_treeBuf[side], 0, 0x40);
        float rect[4] = {-3000.f, 3000.f, 3000.f, -3000.f};
        if (ctor) ctor(g_treeBuf[side], rect, 3);
        put<void*>(pg("_ZN9CIplStore12ms_pQuadTreeE").side(side), 0,
                   g_treeBuf[side]);
        if (add)
            for (int i = 0; i < cfg.nIpls; ++i) {
                uint8_t* def =
                    g_iplDefs[side] + cfg.ipls[i].slot * 0x34;
                add(g_treeBuf[side], def, (const float*)def);
            }
    }
    void seedAll(int side, const Cfg& cfg) {
        seedArena(cfg);
        seedPoolStore(cfg);
        // batch47: seed HANYA sisi yang akan jalan. Arena
        // bersama (g_linkStore/g_node) menyimpan pointer
        // sentinel/head per-sisi; seedSide(0) lalu
        // seedSide(1) membuat run orig meng-unlink lewat
        // sentinel rev (firstFree orig tidak maju:
        // render_links orig ffNext=store0, rev=store1,
        // padahal disasm AddEntity 0x398CE4 meng-unlink
        // prev->next). Capture hanya membaca sisi ini.
        seedSide(side, cfg);
        seedIpl(side, cfg, *c);
        g_miType = cfg.mi[0].type;
        g_miAnim = cfg.mi[0].anim;
        g_miTime = cfg.mi[0].time ? (void*)g_col[7] : nullptr;
        if (cfg.mi[0].time) {
            put<uint8_t>(g_col[7], 0, cfg.mi[0].on);
            put<uint8_t>(g_col[7], 1, cfg.mi[0].off);
        }
        g_createCount = 0;
        std::srand(0xF00D);
        (void)side;
    }
    // capture: arena + paired globals (side) normalized
    std::vector<uint8_t> capture(int side, int64_t& createCount) {
        createCount = g_createCount;
        std::vector<uint8_t> x;
        auto append = [&](const void* p, size_t n) {
            const uint8_t* b = (const uint8_t*)p;
            x.insert(x.end(), b, b + n);
        };
        // Normalize pointer lanes in x[start..end): shared
        // arena ranges + per-side global ranges mapped from
        // each side's own base to the same id (batch35
        // lapis2 wave23). g_poolHdr[p][side]/g_iplPoolHdr
        // [side] MUST map per side: mapping the whole array
        // from one shared base left a 0x20 byte artefact
        // (orig offset 0 vs rev offset 0x20) in every pool
        // pointer. Arena (linkStore/entList/ent/mi) gets
        // the same normalization as pg chunks: link pointers
        // into ms_aSectors orig vs rev otherwise differ in
        // raw low bytes.
        auto normalize = [&](size_t start, size_t end) {
            for (size_t i = start; i + 8 <= end; i += 8) {
                uint64_t v = get<uint64_t>(x.data(), i);
                uint64_t nv = v;
                auto range = [&](const void* b, size_t n,
                                 uint64_t id) {
                    uintptr_t bb = (uintptr_t)b;
                    if (v >= bb && v < bb + n) nv = id + (v - bb);
                };
                range(infoBase(0), kTotal * kInfoSz, 0x100000);
                range(infoBase(1), kTotal * kInfoSz, 0x100000);
                range(g_node, sizeof g_node, 0x200000);
                range(g_ent, sizeof g_ent, 0x300000);
                range(g_mi, sizeof g_mi, 0x400000);
                range(g_linkStore, sizeof g_linkStore, 0x500000);
                range(g_entList, sizeof g_entList, 0x600000);
                range(pg("_ZN10CStreaming20ms_rwObjectInstancesE").o,
                      0x68, 0x700000);
                range(pg("_ZN10CStreaming20ms_rwObjectInstancesE").r,
                      0x68, 0x700000);
                range(pg("_ZN6CWorld11ms_aSectorsE").o,
                      14400 * 0x10, 0x800000);
                range(pg("_ZN6CWorld11ms_aSectorsE").r,
                      14400 * 0x10, 0x800000);
                range(pg("_ZN6CWorld17ms_aRepeatSectorsE").o,
                      256 * 0x18, 0x900000);
                range(pg("_ZN6CWorld17ms_aRepeatSectorsE").r,
                      256 * 0x18, 0x900000);
                for (int p = 0; p < 3; ++p)
                    for (int sd = 0; sd < 2; ++sd)
                        range(g_poolHdr[p][sd], 0x20,
                              0xA00000 + p * 0x20);
                for (int sd = 0; sd < 2; ++sd)
                    range(g_iplPoolHdr[sd], 0x20, 0xB00000);
                // batch44: ms_pQuadTree menunjuk g_treeBuf[side]
                // (stride 0x40 antar sisi); tanpa range ini byte
                // rendah pointer beda persis 0x40 di semua state
                // wa01 (diff @951759 orig=60 rev=a0, 6 case).
                for (int sd = 0; sd < 2; ++sd)
                    range(g_treeBuf[sd], 0x40, 0xC00000);
                if (nv != v) put<uint64_t>(x.data(), i, nv);
            }
        };
        // arena entities head 0x100 each + mi + linkstore + entlist
        for (int i = 0; i < kEntN; ++i) append(g_ent[i], 0x100);
        for (int i = 0; i < kMiN; ++i) append(g_mi[i], 0x90);
        append(g_linkStore, sizeof g_linkStore);
        append(g_poolStoreBuf, sizeof g_poolStoreBuf);
        append(g_entList, 0x200); // occluder fold, normalized
        normalize(0, x.size());
        // entList as entity indices
        for (int i = 0; i < 64; ++i) {
            void* p = get<void*>(g_entList, i * 8);
            int64_t idx = -1;
            for (int e = 0; e < kEntN; ++e)
                if (p == g_ent[e]) idx = e;
            append(&idx, 8);
        }
        for (auto& p : pgs) {
            uint8_t* base = p.g.side(side);
            if (!base) continue;
            size_t start = x.size();
            append(base, p.n);
            normalize(start, x.size());
        }
        append(g_iplDefs[side], sizeof g_iplDefs[side]);
        append(g_iplFlags[side], 256);
        return x;
    }
    template <typename Body>
    void trial(const Cfg& cfg, const char* what, Body&& body) {
        if (!ok) return;
        crashInstall();
        seedAll(0, cfg);
        int64_t ra = 0;
        if (sigsetjmp(g_crashJmp, 1) == 0) {
            g_crashArmed = 1;
            ra = body(0);
            g_crashArmed = 0;
        } else {
            g_crashArmed = 0;
            ra = -1000 - g_crashSig;
            char lbl[128];
            std::snprintf(lbl, sizeof lbl,
                          "%s crash side0 sig%d fault=%llx", what,
                          (int)g_crashSig,
                          (unsigned long long)g_crashFault);
            c->expectEq(0, 1, lbl);
        }
        int64_t ca = 0, cb = 0;
        auto xa = capture(0, ca);
        seedAll(1, cfg);
        int64_t rb = 0;
        if (sigsetjmp(g_crashJmp, 1) == 0) {
            g_crashArmed = 1;
            rb = body(1);
            g_crashArmed = 0;
        } else {
            g_crashArmed = 0;
            rb = -1000 - g_crashSig;
            char lbl[128];
            std::snprintf(lbl, sizeof lbl,
                          "%s crash side1 sig%d fault=%llx", what,
                          (int)g_crashSig,
                          (unsigned long long)g_crashFault);
            c->expectEq(0, 1, lbl);
        }
        auto xb = capture(1, cb);
        char label[128];
        std::snprintf(label, sizeof label, "%s ret", what);
        c->expectEq(ra, rb, label);
        std::snprintf(label, sizeof label, "%s createCount", what);
        c->expectEq(ca, cb, label);
        std::snprintf(label, sizeof label, "%s state", what);
        c->expectEq((int64_t)xa.size(), (int64_t)xb.size(), label);
        if (xa.size() == xb.size())
            c->expectMem(xa.data(), xb.data(), xa.size(), label);
    }
};

struct Vec { float x, y, z; };

} // namespace

DT_TEST(wave23, w23_wa01_ipl,
        "_ZN9CIplStore15SetIplsRequiredERK7CVectori",
        "_ZN9CIplStore11RequestIplsERK7CVectori") {
    Fix f(c);
    using Fn = void (*)(const Vec*, int32_t);
    auto run = [&](int side, const char* m, Vec p, int32_t area) {
        Side s{&c, side != 0};
        Fn fn = s.fn<Fn>(m);
        if (fn) fn(&p, area);
        return 0;
    };
    auto base = [] {
        Cfg cfg;
        cfg.nIpls = 4;
        cfg.ipls[0] = {1, {-100.f, 100.f, 100.f, -100.f}, 0, 0, 0};
        cfg.ipls[1] = {2, {500.f, 700.f, 700.f, 500.f}, 0, 0, 0};
        cfg.ipls[2] = {3, {-50.f, 50.f, 50.f, -50.f}, 1, 0, 0};
        cfg.ipls[3] = {4, {-100.f, 100.f, 100.f, -100.f}, 0, 1, 1};
        return cfg;
    };
    for (int area : {0, 1, -1}) {
        Cfg cfg = base();
        cfg.currArea = area == 1 ? 1 : 0;
        f.trial(cfg, "ipl set required", [&](int side) {
            return run(side,
                       "_ZN9CIplStore15SetIplsRequiredERK7CVectori",
                       {0.f, 0.f, 10.f}, area);
        });
    }
    {
        Cfg cfg = base();
        cfg.currArea = 1;
        f.trial(cfg, "ipl interior high", [&](int side) {
            return run(side,
                       "_ZN9CIplStore15SetIplsRequiredERK7CVectori",
                       {0.f, 0.f, 950.f}, 1);
        });
        f.trial(cfg, "ipl request", [&](int side) {
            return run(side, "_ZN9CIplStore11RequestIplsERK7CVectori",
                       {0.f, 0.f, 10.f}, 0);
        });
        f.trial(cfg, "ipl request far", [&](int side) {
            return run(side, "_ZN9CIplStore11RequestIplsERK7CVectori",
                       {600.f, 600.f, 10.f}, 0);
        });
    }
}

DT_TEST(wave23, w23_wa01_sector_request,
        "_ZN10CStreaming22AddModelsToRequestListERK7CVectorj",
        "_ZN10CStreaming20AddLodsToRequestListERK7CVectorj",
        "_ZN10CStreaming27ProcessEntitiesInSectorListER8CPtrListj",
        "_ZN10CStreaming27ProcessEntitiesInSectorListER8CPtrListfffffffj") {
    Fix f(c);
    auto base = [] {
        Cfg cfg;
        cfg.nEnt = 8;
        for (int i = 0; i < 8; ++i) {
            cfg.ent[i].model = (int16_t)(400 + i);
            cfg.ent[i].x = (float)(i * 10 - 20);
            cfg.ent[i].y = (float)(i * 5);
        }
        cfg.ent[3].flags = 0;               // invisible
        cfg.ent[4].flags = 0x80 | (1 << 10); // dontDelete
        cfg.ent[5].area = 2;                 // wrong area
        cfg.ent[6].rw = 6;                   // has rw
        cfg.info(401, 1, 0);                 // loaded skip
        cfg.addList(0, 7260, {0, 1, 3, 4, 5, 6});
        cfg.addList(2, 204, {2, 7});
        cfg.addList(1, 7260, {7});
        cfg.addList(5, 465, {0, 2});
        return cfg;
    };
    {
        Cfg cfg = base();
        f.trial(cfg, "add models", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)(const Vec*, uint32_t);
            Fn fn = s.fn<Fn>(
                "_ZN10CStreaming22AddModelsToRequestListERK7CVectorj");
            Vec p{0.f, 0.f, 0.f};
            if (fn) fn(&p, 0);
            return 0;
        });
        f.trial(cfg, "add lods", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)(const Vec*, uint32_t);
            Fn fn = s.fn<Fn>(
                "_ZN10CStreaming20AddLodsToRequestListERK7CVectorj");
            Vec p{0.f, 0.f, 0.f};
            if (fn) fn(&p, 2);
            return 0;
        });
    }
    {
        Cfg cfg = base();
        cfg.scanCode = 0xFFFF; // wrap -> ClearScanCodes orig
        f.trial(cfg, "add models scan wrap", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)(const Vec*, uint32_t);
            Fn fn = s.fn<Fn>(
                "_ZN10CStreaming22AddModelsToRequestListERK7CVectorj");
            Vec p{0.f, 0.f, 0.f};
            if (fn) fn(&p, 0);
            return 0;
        });
    }
    {
        Cfg cfg = base();
        f.trial(cfg, "process sector list", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)(void*, uint32_t);
            Fn fn = s.fn<Fn>(
                "_ZN10CStreaming27ProcessEntitiesInSectorListER8CPtrListj");
            void* list = f.pg("_ZN6CWorld11ms_aSectorsE").side(side);
            if (fn) fn((uint8_t*)list + 7260 * 0x10, 0);
            return 0;
        });
        f.trial(cfg, "process sector bbox", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)(void*, float, float, float, float,
                                float, float, float, uint32_t);
            Fn fn = s.fn<Fn>(
                "_ZN10CStreaming27ProcessEntitiesInSectorListER8CPtrListfffffffj");
            void* list = f.pg("_ZN6CWorld11ms_aSectorsE").side(side);
            if (fn)
                fn((uint8_t*)list + 7260 * 0x10, -50.f, -50.f, 50.f,
                   50.f, 0.f, 0.f, 80.f, 0);
            return 0;
        });
    }
}

DT_TEST(wave23, w23_wa01_instance_delete,
        "_ZN10CStreaming20InstanceLoadedModelsERK7CVector",
        "_ZN10CStreaming32InstanceLoadedModelsInSectorListER8CPtrList",
        "_ZN10CStreaming27DeleteRwObjectsInSectorListER8CPtrListii",
        "_ZN10CStreaming25DeleteRwObjectsAfterDeathERK7CVector") {
    Fix f(c);
    auto base = [] {
        Cfg cfg;
        cfg.nEnt = 8;
        for (int i = 0; i < 8; ++i) {
            cfg.ent[i].model = (int16_t)(400 + i);
            cfg.ent[i].x = (float)(i * 10);
        }
        cfg.ent[1].area = 2;
        cfg.ent[2].rw = 2;
        cfg.ent[3].flags = 0; // invisible
        cfg.ent[4].rw = 4;
        cfg.ent[4].flags = 0x80 | (1 << 10); // dontDelete byte
        cfg.ent[5].rw = 5;
        cfg.addList(0, 7260, {0, 1, 2, 3, 4, 5});
        cfg.addList(2, 204, {5, 6});
        cfg.ent[6].rw = 6;
        cfg.ent[7].rw = 7;
        cfg.ent[7].x = 1000.f;
        cfg.addList(0, 7260 + 10, {7});
        return cfg;
    };
    {
        Cfg cfg = base();
        f.trial(cfg, "instance loaded", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)(const Vec*);
            Fn fn = s.fn<Fn>(
                "_ZN10CStreaming20InstanceLoadedModelsERK7CVector");
            Vec p{0.f, 0.f, 0.f};
            if (fn) fn(&p);
            return 0;
        });
        f.trial(cfg, "instance sector list", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)(void*);
            Fn fn = s.fn<Fn>(
                "_ZN10CStreaming32InstanceLoadedModelsInSectorListER8CPtrList");
            void* list = f.pg("_ZN6CWorld11ms_aSectorsE").side(side);
            if (fn) fn((uint8_t*)list + 7260 * 0x10);
            return 0;
        });
        f.trial(cfg, "delete rw sector", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)(void*, int32_t, int32_t);
            Fn fn = s.fn<Fn>(
                "_ZN10CStreaming27DeleteRwObjectsInSectorListER8CPtrListii");
            void* list = f.pg("_ZN6CWorld11ms_aSectorsE").side(side);
            if (fn) fn((uint8_t*)list + 7260 * 0x10, 60, 60);
            return 0;
        });
        f.trial(cfg, "delete rw sector noxy", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)(void*, int32_t, int32_t);
            Fn fn = s.fn<Fn>(
                "_ZN10CStreaming27DeleteRwObjectsInSectorListER8CPtrListii");
            void* list = f.pg("_ZN6CWorld11ms_aSectorsE").side(side);
            if (fn) fn((uint8_t*)list + 7260 * 0x10, -1, -1);
            return 0;
        });
        f.trial(cfg, "delete rw after death", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)(const Vec*);
            Fn fn = s.fn<Fn>(
                "_ZN10CStreaming25DeleteRwObjectsAfterDeathERK7CVector");
            Vec p{0.f, 0.f, 0.f};
            if (fn) fn(&p);
            return 0;
        });
    }
}

DT_TEST(wave23, w23_wa01_loaded_vehicles,
        "_ZN10CStreaming14RemoveCarModelEi",
        "_ZN10CStreaming21RequestVehicleUpgradeEii",
        "_ZN10CStreaming23AddToLoadedVehiclesListEi",
        "_ZN10CStreaming21RequestFilesInChannelEi") {
    Fix f(c);
    {
        Cfg cfg;
        cfg.vehLoaded[0] = 411; cfg.vehLoaded[1] = 412;
        cfg.apprCars[0] = 411;
        cfg.inapprCars[0] = 412;
        cfg.boats[0] = 446;
        cfg.gangCars[0][0] = 411;
        cfg.gangCars[10][0] = 411;
        for (int m : {411, 446, 463})
            f.trial(cfg, "remove car model", [&](int side) {
                Side s{&c, side != 0};
                using Fn = void (*)(int32_t);
                Fn fn = s.fn<Fn>("_ZN10CStreaming14RemoveCarModelEi");
                if (fn) fn(m);
                return 0;
            });
    }
    {
        Cfg cfg;
        for (int m : {1000, 1003, 999})
            f.trial(cfg, "request upgrade", [&](int side) {
                Side s{&c, side != 0};
                using Fn = void (*)(int32_t, int32_t);
                Fn fn = s.fn<Fn>(
                    "_ZN10CStreaming21RequestVehicleUpgradeEii");
                if (fn) fn(m, 2);
                return 0;
            });
    }
    {
        Cfg cfg;
        cfg.zoneInfo = true;
        for (int m : {446, 411, 400, 500})
            f.trial(cfg, "add loaded vehicles", [&](int side) {
                Side s{&c, side != 0};
                using Fn = bool (*)(int32_t);
                Fn fn = s.fn<Fn>(
                    "_ZN10CStreaming23AddToLoadedVehiclesListEi");
                return fn ? (int64_t)fn(m) : -1;
            });
        Cfg cfg2;
        f.trial(cfg2, "add loaded no zone", [&](int side) {
            Side s{&c, side != 0};
            using Fn = bool (*)(int32_t);
            Fn fn = s.fn<Fn>(
                "_ZN10CStreaming23AddToLoadedVehiclesListEi");
            return fn ? (int64_t)fn(411) : -1;
        });
    }
    {
        Cfg cfg;
        cfg.channelInit = true;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 16; ++i) cfg.channel[ch][i] = -1;
        cfg.channel[0][0] = 400;
        cfg.channel[0][1] = 401;
        cfg.channel[1][0] = 402;
        cfg.info(400, 2, 2);
        cfg.info(401, 1, 0);
        cfg.info(402, 2, 8);
        for (int ch : {0, 1})
            f.trial(cfg, "request files channel", [&](int side) {
                Side s{&c, side != 0};
                using Fn = void (*)(int32_t);
                Fn fn = s.fn<Fn>(
                    "_ZN10CStreaming21RequestFilesInChannelEi");
                if (fn) fn(ch);
                return 0;
            });
    }
}

DT_TEST(wave23, w23_wa01_big_cop,
        "_ZN10CStreaming19RequestBigBuildingsERK7CVector",
        "_ZN10CStreaming15StreamCopModelsEi",
        "_ZN10CStreaming16RequestAllModelsEv") {
    Fix f(c);
    {
        Cfg cfg;
        cfg.nEnt = 6;
        for (int i = 0; i < 6; ++i) {
            cfg.ent[i].model = (int16_t)(400 + i);
            cfg.ent[i].x = (float)(i * 30);
            cfg.poolEnts[0][i] = i;
        }
        cfg.ent[0].flags |= 0x100; // BIG
        cfg.ent[1].flags |= 0x100;
        cfg.ent[1].x = 5000.f;     // far
        cfg.ent[3].flags |= 0x100;
        cfg.ent[3].area = 2;
        f.trial(cfg, "request big buildings", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)(const Vec*);
            Fn fn = s.fn<Fn>(
                "_ZN10CStreaming19RequestBigBuildingsERK7CVector");
            Vec p{0.f, 0.f, 0.f};
            if (fn) fn(&p);
            return 0;
        });
        Cfg cfg2 = cfg;
        cfg2.poolEnts[1][0] = 2;
        cfg2.poolEnts[1][1] = 3;
        f.trial(cfg2, "request all models", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)();
            Fn fn = s.fn<Fn>("_ZN10CStreaming16RequestAllModelsEv");
            if (fn) fn();
            return 0;
        });
    }
    for (int level = 0; level <= 4; ++level) {
        Cfg cfg;
        f.trial(cfg, "stream cop no wanted", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)(int32_t);
            Fn fn = s.fn<Fn>("_ZN10CStreaming15StreamCopModelsEi");
            if (fn) fn(level);
            return 0;
        });
    }
    {
        Cfg cfg;
        cfg.currArea = 1;
        f.trial(cfg, "stream cop interior", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)(int32_t);
            Fn fn = s.fn<Fn>("_ZN10CStreaming15StreamCopModelsEi");
            if (fn) fn(1);
            return 0;
        });
        Cfg cfg2;
        cfg2.playerPed = true;
        cfg2.wantedLevel = 2;
        cfg2.info(280, 1, 2);
        cfg2.info(596, 1, 2);
        f.trial(cfg2, "stream cop wanted", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)(int32_t);
            Fn fn = s.fn<Fn>("_ZN10CStreaming15StreamCopModelsEi");
            if (fn) fn(1);
            return 0;
        });
    }
}

DT_TEST(wave23, w23_wa01_render_links,
        "_ZN10CStreaming9AddEntityEP7CEntity",
        "_ZN10CStreaming19StartRenderEntitiesEv",
        "_ZN10CStreaming12RenderEntityEP5CLinkIP7CEntityE",
        "_ZN10CStreaming12RemoveEntityEP5CLinkIP7CEntityE") {
    Fix f(c);
    auto linkIdx = [&](void* p, int side) -> int64_t {
        if (!p) return -1;
        uint8_t* inst =
            f.pg("_ZN10CStreaming20ms_rwObjectInstancesE").side(side);
        if ((uint8_t*)p >= inst && (uint8_t*)p < inst + 0x68)
            return 100 + ((uint8_t*)p - inst) / 0x18;
        for (int i = 0; i < 16; ++i)
            if (p == g_linkStore[i]) return i;
        return -2;
    };
    {
        Cfg cfg;
        cfg.nEnt = 4;
        cfg.ent[3].type = 16; // vehicle type 2 -> null
        for (int e : {0, 3})
            f.trial(cfg, "add entity", [&](int side) {
                Side s{&c, side != 0};
                using Fn = void* (*)(void*);
                Fn fn = s.fn<Fn>("_ZN10CStreaming9AddEntityEP7CEntity");
                if (!fn) return (int64_t)-9;
                void* r = fn(g_ent[e]);
                // batch46 diag terkemas base100: r,
                // firstFree.m_pNext, first.m_pNext,
                // store0.m_pNext, m_pStore (kode: 0 null,
                // 1..16 store0..15, 20..23 sentinel
                // inst/0x18, 99 lain). Batch45: orig
                // ffNext tetap store0, rev store1; akar
                // belum terbukti, diag ini membedakan
                // tidak-unlink vs m_pStore maju.
                uint8_t* inst = f.pg(
                    "_ZN10CStreaming20ms_rwObjectInstancesE")
                                    .side(side);
                auto code = [&](void* q) -> int64_t {
                    if (!q) return 0;
                    for (int i = 0; i < 16; ++i)
                        if (q == g_linkStore[i]) return i + 1;
                    if ((uint8_t*)q >= inst &&
                        (uint8_t*)q < inst + 0x68)
                        return 20 + ((uint8_t*)q - inst) / 0x18;
                    return 99;
                };
                auto field = [&](size_t off) {
                    return code(*reinterpret_cast<void**>(
                        inst + off));
                };
                int64_t packed = code(r);
                packed = packed * 100 + field(0x40);
                packed = packed * 100 + field(0x10);
                packed = packed * 100 +
                         code(*reinterpret_cast<void**>(
                             g_linkStore[0] + 0x10));
                packed = packed * 100 + field(0x60);
                return packed;
            });
        f.trial(cfg, "start+render+remove", [&](int side) {
            Side s{&c, side != 0};
            using AddFn = void* (*)(void*);
            using VoidFn = void (*)();
            using LinkFn = void (*)(void*);
            AddFn add = s.fn<AddFn>("_ZN10CStreaming9AddEntityEP7CEntity");
            VoidFn start =
                s.fn<VoidFn>("_ZN10CStreaming19StartRenderEntitiesEv");
            LinkFn render =
                s.fn<LinkFn>("_ZN10CStreaming12RenderEntityEP5CLinkIP7CEntityE");
            LinkFn remove =
                s.fn<LinkFn>("_ZN10CStreaming12RemoveEntityEP5CLinkIP7CEntityE");
            if (!add || !start || !render || !remove) return (int64_t)-9;
            void* l0 = add(g_ent[0]);
            void* l1 = add(g_ent[1]);
            void* l2 = add(g_ent[2]);
            start();
            render(l1);
            render(l0);
            render(nullptr);
            remove(l2);
            remove(nullptr);
            return linkIdx(l0, side) * 100 + linkIdx(l1, side);
        });
    }
}

DT_TEST(wave23, w23_wa01_initial,
        "_ZN10CStreaming15LoadInitialPedsEv",
        "_ZN10CStreaming18LoadInitialWeaponsEv",
        "_ZN10CStreaming23StreamAmbulanceAndMedicEb",
        "_ZN10CStreaming26StreamFireEngineAndFiremanEb") {
    Fix f(c);
    {
        Cfg cfg;
        f.trial(cfg, "load initial peds", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)();
            Fn fn = s.fn<Fn>("_ZN10CStreaming15LoadInitialPedsEv");
            if (fn) fn();
            return 0;
        });
        f.trial(cfg, "load initial weapons", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)();
            Fn fn = s.fn<Fn>("_ZN10CStreaming18LoadInitialWeaponsEv");
            if (fn) fn();
            return 0;
        });
    }
    for (int level = 0; level <= 3; ++level)
        for (int req = 0; req <= 1; ++req) {
            Cfg cfg;
            cfg.currLevel = level;
            cfg.info(274, 1, 2);
            cfg.info(416, 1, 2);
            cfg.info(277, 1, 2);
            cfg.info(407, 1, 2);
            f.trial(cfg, "ambulance medic", [&](int side) {
                Side s{&c, side != 0};
                using Fn = bool (*)(bool);
                Fn fn = s.fn<Fn>(
                    "_ZN10CStreaming23StreamAmbulanceAndMedicEb");
                return fn ? (int64_t)fn(req != 0) : -1;
            });
            f.trial(cfg, "fire engine", [&](int side) {
                Side s{&c, side != 0};
                using Fn = bool (*)(bool);
                Fn fn = s.fn<Fn>(
                    "_ZN10CStreaming26StreamFireEngineAndFiremanEb");
                return fn ? (int64_t)fn(req != 0) : -1;
            });
        }
}

DT_TEST(wave23, w23_wa01_zone_peds,
        "_ZN10CStreaming24RemoveCurrentZonesModelsEv",
        "_ZN10CStreaming33PossiblyStreamCarOutAfterCreationEi",
        "_ZN10CStreaming21StreamPedsForInteriorEi",
        "_ZN10CStreaming25StreamPedsIntoRandomSlotsEPi",
        "_ZN10CStreaming30RemoveDodgyPedsFromRandomSlotsEv") {
    Fix f(c);
    {
        Cfg cfg;
        cfg.pedsLoaded[0] = 100;
        cfg.pedsLoaded[1] = 101;
        cfg.pedsLoaded[2] = 87;
        cfg.numPedsLoaded = 3;
        cfg.info(100, 1, 2);
        cfg.info(101, 2, 2);
        cfg.info(87, 1, 2);
        f.trial(cfg, "remove zone models", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)();
            Fn fn = s.fn<Fn>(
                "_ZN10CStreaming24RemoveCurrentZonesModelsEv");
            if (fn) fn();
            return 0;
        });
        f.trial(cfg, "remove dodgy peds", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)();
            Fn fn = s.fn<Fn>(
                "_ZN10CStreaming30RemoveDodgyPedsFromRandomSlotsEv");
            if (fn) fn();
            return 0;
        });
    }
    {
        Cfg cfg;
        cfg.miAssign[0][0] = 411;
        cfg.miAssign[0][1] = 1;
        cfg.nMiAssign = 1;
        cfg.mi[1].byte7E = 1;
        cfg.info(411, 1, 2);
        for (int seed = 0; seed < 4; ++seed)
            f.trial(cfg, "possibly stream car out", [&](int side) {
                std::srand(1000 + seed);
                Side s{&c, side != 0};
                using Fn = void (*)(int32_t);
                Fn fn = s.fn<Fn>(
                    "_ZN10CStreaming33PossiblyStreamCarOutAfterCreationEi");
                if (fn) fn(411);
                return 0;
            });
    }
    for (int type = 0; type <= 2; ++type) {
        Cfg cfg;
        cfg.pedsLoaded[0] = 100;
        cfg.numPedsLoaded = 1;
        cfg.info(100, 1, 2);
        f.trial(cfg, "stream peds interior", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)(int32_t);
            Fn fn = s.fn<Fn>(
                "_ZN10CStreaming21StreamPedsForInteriorEi");
            if (fn) fn(type);
            return 0;
        });
    }
    {
        Cfg cfg;
        cfg.pedsLoaded[0] = 100;
        cfg.pedsLoaded[1] = 101;
        cfg.numPedsLoaded = 2;
        cfg.info(100, 1, 2);
        cfg.info(101, 1, 2);
        f.trial(cfg, "stream peds random slots", [&](int side) {
            int32_t models[8] = {150, -2, -1, 151, -1, -1, -1, -1};
            Side s{&c, side != 0};
            using Fn = void (*)(int32_t*);
            Fn fn = s.fn<Fn>(
                "_ZN10CStreaming25StreamPedsIntoRandomSlotsEPi");
            if (fn) fn(models);
            return 0;
        });
    }
}

DT_TEST(wave23, w23_wa01_renderer_target,
        "_ZN9CRenderer25ScanSectorList_ListModelsEii",
        "_ZN9CRenderer32ScanSectorList_ListModelsVisibleEii",
        "_ZN6CWorld25FindUnsuspectingTargetCarE7CVectorS0_") {
    Fix f(c);
    {
        Cfg cfg;
        cfg.nEnt = 8;
        for (int i = 0; i < 8; ++i) cfg.ent[i].model = (int16_t)(400 + i);
        cfg.ent[2].flags = 0;
        cfg.ent[3].area = 2;
        cfg.ent[4].scan = 7; // already scanned (scanCode=7)
        cfg.addList(0, 7260, {0, 2, 3, 4});
        cfg.addList(2, 204, {1});
        cfg.addList(3, 204, {5});
        cfg.addList(4, 204, {6});
        cfg.addList(1, 7260, {7});
        f.trial(cfg, "scan list models", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)(int32_t, int32_t);
            Fn fn = s.fn<Fn>(
                "_ZN9CRenderer25ScanSectorList_ListModelsEii");
            if (fn) fn(60, 60);
            return 0;
        });
        f.trial(cfg, "scan list visible", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)(int32_t, int32_t);
            Fn fn = s.fn<Fn>(
                "_ZN9CRenderer32ScanSectorList_ListModelsVisibleEii");
            if (fn) fn(60, 60);
            return 0;
        });
        f.trial(cfg, "scan out of range", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void (*)(int32_t, int32_t);
            Fn fn = s.fn<Fn>(
                "_ZN9CRenderer25ScanSectorList_ListModelsEii");
            if (fn) fn(200, -5);
            return 0;
        });
    }
    {
        Cfg cfg;
        cfg.nEnt = 6;
        for (int i = 0; i < 6; ++i) {
            cfg.ent[i].model = (int16_t)(400 + i);
            cfg.ent[i].type = 16; // vehicle, status 2
            cfg.ent[i].x = (float)(20 + i * 10);
            cfg.ent[i].hasMat = true;
            cfg.poolEnts[2][i] = i;
        }
        cfg.ent[1].x = 15.f; // nearest
        f.trial(cfg, "find target car", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void* (*)(Vec, Vec);
            Fn fn = s.fn<Fn>(
                "_ZN6CWorld25FindUnsuspectingTargetCarE7CVectorS0_");
            void* r = fn ? fn({0.f, 0.f, 0.f}, {1.f, 0.f, 0.f})
                         : nullptr;
            for (int i = 0; i < kEntN; ++i)
                if (r == g_ent[i]) return (int64_t)i;
            return (int64_t)-1;
        });
    }
}

DT_TEST(wave23, w23_wa01_occluder,
        "_ZN9COccluder18ProcessOneOccluderEP15CActiveOccluder",
        "_ZN9COccluder18ProcessLineSegmentEiiP15CActiveOccluder",
        "_ZN7CEntity16IsEntityOccludedEv",
        "_Z12RemoveRefsCBP8RpAtomicPv") {
    Fix f(c);
    alignas(16) static uint8_t occObj[0x20];
    alignas(16) static uint8_t activeObj[0xAC];
    auto setupOcc = [&](const Cfg& cfg) {
        std::memset(occObj, 0, sizeof occObj);
        std::memset(activeObj, 0, sizeof activeObj);
        for (int i = 0; i < 6; ++i)
            put<int16_t>(occObj, i * 2, cfg.occ[i]);
        put<uint8_t>(occObj, 0x0C, cfg.occRot[0]);
        put<uint8_t>(occObj, 0x0D, cfg.occRot[1]);
        put<uint8_t>(occObj, 0x0E, cfg.occRot[2]);
    };
    {
        Cfg cfg;
        cfg.camPos[0] = 0; cfg.camPos[1] = 0; cfg.camPos[2] = 0;
        cfg.occ[2] = 400; // centre z=100 ahead (view identity:
                          // camera looks +z in this fixture)
        f.trial(cfg, "process one occluder box", [&](int side) {
            setupOcc(cfg);
            Side s{&c, side != 0};
            using Fn = bool (*)(void*, void*);
            Fn fn = s.fn<Fn>(
                "_ZN9COccluder18ProcessOneOccluderEP15CActiveOccluder");
            bool r = fn ? fn(occObj, activeObj) : false;
            // fold active object into entList for capture
            std::memcpy(g_entList, activeObj, 0xAC);
            return (int64_t)r;
        });
        Cfg cfg2 = cfg;
        cfg2.occ[5] = 0; // flat
        f.trial(cfg2, "process one occluder flat", [&](int side) {
            setupOcc(cfg2);
            Side s{&c, side != 0};
            using Fn = bool (*)(void*, void*);
            Fn fn = s.fn<Fn>(
                "_ZN9COccluder18ProcessOneOccluderEP15CActiveOccluder");
            bool r = fn ? fn(occObj, activeObj) : false;
            std::memcpy(g_entList, activeObj, 0xAC);
            return (int64_t)r;
        });
        Cfg cfg3 = cfg;
        cfg3.occ[2] = -400; // behind
        f.trial(cfg3, "process one occluder behind", [&](int side) {
            setupOcc(cfg3);
            Side s{&c, side != 0};
            using Fn = bool (*)(void*, void*);
            Fn fn = s.fn<Fn>(
                "_ZN9COccluder18ProcessOneOccluderEP15CActiveOccluder");
            bool r = fn ? fn(occObj, activeObj) : false;
            std::memcpy(g_entList, activeObj, 0xAC);
            return (int64_t)r;
        });
    }
    {
        Cfg cfg;
        f.trial(cfg, "process line segment", [&](int side) {
            setupOcc(cfg);
            // seed on-screen coors globals for this side
            uint8_t* on = f.pg("gOccluderCoorsOnScreen").side(side);
            uint8_t* valid = f.pg("gOccluderCoorsValid").side(side);
            uint8_t* centre = f.pg("gCenterOnScreen").side(side);
            float pts[8][3] = {{100, 100, 50}, {1800, 100, 50},
                               {1800, 900, 50}, {100, 900, 50},
                               {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
                               {0, 0, 0}};
            std::memcpy(on, pts, sizeof pts);
            valid[0] = valid[1] = valid[2] = valid[3] = 1;
            float ctr[3] = {960.f, 540.f, 50.f};
            std::memcpy(centre, ctr, 12);
            Side s{&c, side != 0};
            using Fn = bool (*)(void*, int32_t, int32_t, void*);
            Fn fn = s.fn<Fn>(
                "_ZN9COccluder18ProcessLineSegmentEiiP15CActiveOccluder");
            int64_t r = 0;
            if (fn) {
                r += fn(occObj, 0, 1, activeObj) ? 1 : 0;
                r += fn(occObj, 1, 2, activeObj) ? 2 : 0;
                r += fn(occObj, 4, 5, activeObj) ? 4 : 0;
            }
            std::memcpy(g_entList, activeObj, 0xAC);
            return r;
        });
    }
    {
        Cfg cfg;
        cfg.nEnt = 2;
        cfg.ent[0].model = 400;
        cfg.ent[0].z = 100.f;
        cfg.numActiveOcc = 1;
        cfg.actDist = 50;
        cfg.actLines = 0;
        cfg.actFaces = 0;
        f.trial(cfg, "is entity occluded none", [&](int side) {
            Side s{&c, side != 0};
            using Fn = bool (*)(void*);
            Fn fn = s.fn<Fn>("_ZN7CEntity16IsEntityOccludedEv");
            return fn ? (int64_t)fn(g_ent[0]) : -1;
        });
        Cfg cfg2 = cfg;
        cfg2.numActiveOcc = 0;
        f.trial(cfg2, "is entity occluded zero", [&](int side) {
            Side s{&c, side != 0};
            using Fn = bool (*)(void*);
            Fn fn = s.fn<Fn>("_ZN7CEntity16IsEntityOccludedEv");
            return fn ? (int64_t)fn(g_ent[0]) : -1;
        });
    }
    {
        Cfg cfg;
        cfg.mi[0].numRefs = 3;
        f.trial(cfg, "remove refs cb", [&](int side) {
            Side s{&c, side != 0};
            using Fn = void* (*)(void*, void*);
            Fn fn = s.fn<Fn>("_Z12RemoveRefsCBP8RpAtomicPv");
            // atomic plugin lane: int16 modelInfoIndex at
            // atomic + ms_atomicPluginOffset.
            // batch49 TERAMATI: nilai awal orig -1 (plugin
            // belum register di proses test; .data
            // 0x88F624=-1) -> GetModelInfo orig baca
            // atomic-1, indeks sampah, crash side0.
            // Seed offset valid 0x40 kedua DSO seperti
            // sesudah registrasi plugin di game.
            for (int sd = 0; sd < 2; ++sd) {
                Side ss{&c, sd != 0};
                if (int32_t* off = reinterpret_cast<int32_t*>(
                        ss.sym("_ZN18CVisibilityPlugins21"
                               "ms_atomicPluginOffsetE")))
                    *off = 0x40;
            }
            // batch50 TERAMATI disasm CTxdStore::
            // RemoveRef 0x6F91C4: ms_pTxdPool->
            // m_pObjects[slot].refCount-- tanpa cek
            // null (slot<<6, refCount+8). Fixture lama
            // txdIndex=-1 + pool null -> orig fault=0;
            // rev lolos karena RemoveRef ter-inline
            // beda. Seed pool valid + txdIndex 0.
            alignas(16) static uint8_t txdHdr[0x20];
            alignas(16) static uint8_t txdObjs[4 * 0x40];
            std::memset(txdHdr, 0, sizeof txdHdr);
            std::memset(txdObjs, 0, sizeof txdObjs);
            put<void*>(txdHdr, 0, txdObjs);
            put<int16_t>(txdObjs, 0x08, 5); // refCount
            for (int sd = 0; sd < 2; ++sd) {
                Side ss{&c, sd != 0};
                if (uint8_t* g = ss.sym(
                        "_ZN9CTxdStore11ms_pTxdPoolE"))
                    put<void*>(g, 0, txdHdr);
            }
            put<int16_t>(g_mi[0], 0x24, 0); // m_txdIndex
            put<int16_t>(g_atomic, 0x40, 400);
            void* r = fn ? fn(g_atomic, nullptr) : nullptr;
            return (int64_t)(r == g_atomic ? 1 : 0);
        });
    }
}

} // namespace w23_wa01
