// Batch26 S6b: case DIAGNOSTIK adapter fake-JNIEnv +
// inventaris penyemaian. TANPA KLAIM: ketiga DT_TEST sengaja
// tanpa daftar simbol (0 klaim, verified tidak bergerak oleh
// file ini, lulus/gagal sekalipun).
//
// Gerbang perangkat untuk infra batch21/batch26
// (proposals/batch26/fake-jni-adapter.md):
//  1. fakejni_diag_inventory — tabel 172 baris konsisten,
//     138 seedable (s_vm ikut sejak penyatuan batch27), dan
//     tiap nama rev_ seedable benar-benar
//     ter-resolve di libdtrev yang ter-build (bukan hanya di
//     nm build 18 Des); base orig dari dladdr cocok alamat
//     ledger AND_IsMoviePlaying.
//  2. fakejni_diag_seed_call — seeding receiver+methodID
//     semua salinan globalThiz/s_IsMoviePlaying, env lewat
//     NVThreadInit(fakeVm) per sisi (jalur ini tetap sah;
//     s_vm kini juga bisa disemai by-name rev__ZL4s_vm
//     sesudah penyatuan batch27), AND_IsMoviePlaying
//     kedua sisi di 2 skenario script (int:7, int:0):
//     return + Dump fake identik, flags 0, slot pulih.
//     Plus AND_MovieInit(env) + jniWarService(env,clazz):
//     lookup/RegisterNatives-free dump identik kedua sisi.
//  3. fakejni_diag_onload — JNI_OnLoad(fakeVm) kedua sisi:
//     RegisterNatives 13 + 5 GetMethodID terekam identik,
//     return sama. Sigaction yang dipasang target tetap di
//     child fork case ini (peringatan batch17/21); handler
//     tidak dipulihkan karena child keluar sesudah case.
//
// Yang TIDAK dibuktikan: perilaku ART/Java asli, hierarki
// kelas War*, thread AudioTrack, atau fungsi target mana pun
// sebagai klaim. Klaim pertama lewat fake tetap wajib >=2
// skenario + notes "fake-JNIEnv batch21 + script ..." +
// flags sama kedua sisi (batch21 §4).
#define _GNU_SOURCE 1
#include "../framework.h"
#include "../fake_jni_adapter.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <string>
#include <vector>

namespace batch26fakejni {

using namespace fakejniadapter;

const char* kAnchor = "_Z18AND_IsMoviePlayingv";
constexpr uintptr_t kAnchorAddr = 0x32060C;
// s_envKey bukan token JNI (pthread_key_t) jadi di luar tabel,
// tapi menentukan jalur NVThreadGetCurrentJNIEnv: 0 memaksa
// pthread_key_create + AttachCurrentThread fake tiap sisi.
constexpr uint32_t kEnvKeyOrigAddr = 0x8BD528;
const char* kEnvKeyRevName = "rev__ZN12_GLOBAL__N_18s_envKeyE";

uintptr_t OrigBase(dt::Ctx& c) {
    void* fn = c.origFn(kAnchor);
    Dl_info info{};
    if (!fn || !dladdr(fn, &info) || !info.dli_fbase) return 0;
    return reinterpret_cast<uintptr_t>(info.dli_fbase);
}
Resolver MakeResolver(dt::Ctx& c) {
    Resolver r;
    r.origBase = OrigBase(c);
    r.revNamed = [&c](const char* n) { return c.revNamedFn(n); };
    return r;
}
template <typename T>
bool Pair(dt::Ctx& c, const char* mangled, T& o, T& r) {
    return c.pair(mangled, o, r);
}
// Baris dengan alamat orig tertentu (semua salinan rev-nya).
std::vector<const Entry*> ByOrigAddr(uint32_t addr) {
    std::vector<const Entry*> out;
    for (const Entry& e : kInventory)
        if (e.origAddr == addr) out.push_back(&e);
    return out;
}
void Append(std::vector<const Entry*>& dst,
            const std::vector<const Entry*>& src) {
    dst.insert(dst.end(), src.begin(), src.end());
}

}  // namespace batch26fakejni

DT_TEST(batch26, fakejni_diag_inventory) {
    using namespace batch26fakejni;
    c.expectEq((long)kInventoryCount, 172L, "inventaris 172 baris");
    long seedable = 0, unknown = 0, anonDup = 0, dupPair = 0;
    for (const Entry& e : kInventory) {
        if (Seedable(e)) ++seedable;
        if (e.flags & kContractUnknown) ++unknown;
        if (e.flags & kRevAnonDup) ++anonDup;
    }
    for (size_t i = 0; i < kInventoryCount; ++i)
        for (size_t j = i + 1; j < kInventoryCount; ++j)
            if (std::strcmp(kInventory[i].tu, kInventory[j].tu) == 0 &&
                std::strcmp(kInventory[i].global,
                            kInventory[j].global) == 0)
                ++dupPair;
    c.expectEq(seedable, 138L, "seedable 138");
    c.expectEq(unknown, 34L, "kontrak tak diketahui 34 (L02)");
    c.expectEq(anonDup, 0L, "anon ganda 0 (s_vm disatukan batch27)");
    c.expectEq(dupPair, 0L, "tanpa duplikat (TU,global)");

    uintptr_t base = OrigBase(c);
    c.check(base != 0, "dladdr base orig");
    void* anchor = c.origFn(kAnchor);
    c.check(anchor && base &&
                reinterpret_cast<uintptr_t>(anchor) ==
                    base + kAnchorAddr,
            "base orig + 0x32060C = AND_IsMoviePlaying");

    long missing = 0;
    const char* firstMissing = "";
    for (const Entry& e : kInventory) {
        if (!Seedable(e)) continue;
        if (!c.revNamedFn(e.revName)) {
            if (!missing) firstMissing = e.revName;
            ++missing;
        }
    }
    std::fprintf(stderr,
                 "fakejni inventory: 172 seedable=%ld missingRev=%ld "
                 "first=%s\n",
                 seedable, missing, firstMissing);
    c.expectEq(missing, 0L, "semua nama rev seedable ter-resolve");
}

DT_TEST(batch26, fakejni_diag_seed_call) {
    using namespace batch26fakejni;
    Resolver res = MakeResolver(c);
    c.check(res.origBase != 0, "base orig seed_call");
    if (!res.origBase) return;

    using IntFn = int (*)();
    using InitFn = void (*)(void*);
    using MovieInitFn = void (*)(void*);
    using WarServiceFn = void (*)(void*, void*);
    IntFn isPlaying[2];
    InitFn threadInit[2];
    MovieInitFn movieInit[2];
    WarServiceFn warService[2];
    if (!Pair(c, kAnchor, isPlaying[0], isPlaying[1]) ||
        !Pair(c, "_Z12NVThreadInitP7_JavaVM", threadInit[0],
              threadInit[1]) ||
        !Pair(c, "_Z13AND_MovieInitP7_JNIEnv", movieInit[0],
              movieInit[1]) ||
        !Pair(c, "Java_com_wardrumstudios_utils_WarService_"
                 "jniWarService",
              warService[0], warService[1]))
        return;

    // Semua salinan receiver + methodID: orig satu storage,
    // rev lima salinan globalThiz (L28 anon, L39/L40 merged,
    // L41, L42) + dua baris s_IsMoviePlaying merged.
    std::vector<const Entry*> seedEntries;
    Append(seedEntries, ByOrigAddr(0x8B60C0));  // s_event_globalThiz
    Append(seedEntries, ByOrigAddr(0x8BD5A0));  // s_IsMoviePlaying
    c.expectEq((long)seedEntries.size(), 7L,
               "7 baris globalThiz+IsMoviePlaying");

    const char* specs[2] = {"WarMedia.IsMoviePlaying()I=int:7\n",
                            "WarMedia.IsMoviePlaying()I=int:0\n"};
    const int want[2] = {7, 0};
    for (int scenario = 0; scenario < 2; ++scenario) {
        std::string dumps[2];
        int rc[2] = {-1, -1};
        for (int side = 0; side < 2; ++side) {
            fakejni::Reset(specs[scenario]);
            SeedSession session;
            Report rep;
            bool ok = session.Seed(res, side, seedEntries, &rep);
            std::string msg = "seed IsMoviePlaying: " +
                              rep.firstRefusal;
            c.check(ok, msg.c_str());
            if (!ok) return;
            // s_envKey=0 per sisi (simpan/pulih manual): paksa
            // key_create + Attach fake, bukan env sisa skenario.
            uint32_t* envKey = side == 0
                ? reinterpret_cast<uint32_t*>(res.origBase +
                                              kEnvKeyOrigAddr)
                : static_cast<uint32_t*>(
                      c.revNamedFn(kEnvKeyRevName));
            c.check(envKey != nullptr, "s_envKey ter-resolve");
            if (!envKey) return;
            uint32_t oldKey = *envKey;
            *envKey = 0;
            threadInit[side](fakejni::Vm());
            rc[side] = isPlaying[side]();
            *envKey = oldKey;
            dumps[side] = fakejni::Dump();
            c.expectEq((long)fakejni::Flags(), 0L,
                       "flags fake 0 seed_call");
            session.Restore();
        }
        c.expectEq((long)rc[0], (long)want[scenario],
                   "orig IsMoviePlaying = script");
        c.expectEq((long)rc[1], (long)want[scenario],
                   "rev IsMoviePlaying = script");
        c.check(dumps[0] == dumps[1],
                "dump seed_call identik kedua sisi");
        if (dumps[0] != dumps[1])
            std::fprintf(stderr, "orig dump:\n%srev dump:\n%s",
                         dumps[0].c_str(), dumps[1].c_str());
    }

    // Lookup murni: AND_MovieInit (46 GetMethodID WarMedia) +
    // jniWarService (FindClass+NewGlobalRef+2 GetMethodID).
    // Baris target di-seed dulu hanya untuk save/restore slot
    // yang akan ditulis target; dump dibandingkan verbatim.
    std::vector<const Entry*> lookupEntries = ByTu("L46");
    Append(lookupEntries, ByTu("L40"));
    // L40 memuat baris anon WarAdMob/WarService + extern-C;
    // semuanya seedable, target hanya menulis 3 slot WarService.
    std::string dumps[2];
    for (int side = 0; side < 2; ++side) {
        fakejni::Reset(nullptr);
        SeedSession session;
        Report rep;
        bool ok = session.Seed(res, side, lookupEntries, &rep);
        std::string msg = "seed lookup: " + rep.firstRefusal;
        c.check(ok, msg.c_str());
        if (!ok) return;
        movieInit[side](fakejni::Env());
        void* clazz = fakejni::SeedObject(
            "com/wardrumstudios/utils/WarService");
        warService[side](fakejni::Env(), clazz);
        dumps[side] = fakejni::Dump();
        c.expectEq((long)fakejni::Flags(), 0L, "flags fake 0 lookup");
        session.Restore();
    }
    c.check(dumps[0] == dumps[1], "dump lookup identik kedua sisi");
    if (dumps[0] != dumps[1])
        std::fprintf(stderr, "orig dump:\n%srev dump:\n%s",
                     dumps[0].c_str(), dumps[1].c_str());
}

DT_TEST(batch26, fakejni_diag_onload) {
    using namespace batch26fakejni;
    Resolver res = MakeResolver(c);
    c.check(res.origBase != 0, "base orig onload");
    if (!res.origBase) return;
    using OnLoadFn = int (*)(void*, void*);
    OnLoadFn onLoad[2];
    if (!Pair(c, "JNI_OnLoad", onLoad[0], onLoad[1])) return;

    // Slot yang ditulis JNI_OnLoad dan bisa di-save/restore:
    // globalVM + s_vm (storage tunggal 0x8BD520, seedable
    // by-name sejak penyatuan batch27; dua baris L28+L30
    // mendedup ke satu slot rev) + 5 methodID activity
    // (semua salinan L28/L40).
    std::vector<const Entry*> entries;
    Append(entries, ByTu("InitOverlay"));
    Append(entries, ByOrigAddr(0x8BD520u));  // s_vm
    for (uint32_t addr :
         {0x8B79B0u, 0x8B79B8u, 0x8B79C0u, 0x8B79C8u, 0x8B81F8u})
        Append(entries, ByOrigAddr(addr));

    std::string dumps[2];
    int rc[2] = {-1, -1};
    size_t natives[2] = {0, 0};
    for (int side = 0; side < 2; ++side) {
        fakejni::Reset(nullptr);
        SeedSession session;
        Report rep;
        bool ok = session.Seed(res, side, entries, &rep);
        std::string msg = "seed onload: " + rep.firstRefusal;
        c.check(ok, msg.c_str());
        if (!ok) return;
        rc[side] = onLoad[side](fakejni::Vm(), nullptr);
        natives[side] = fakejni::Natives().size();
        dumps[side] = fakejni::Dump();
        c.expectEq((long)fakejni::Flags(), 0L, "flags fake 0 onload");
        session.Restore();
    }
    c.expectEq((long)rc[0], (long)rc[1], "JNI_OnLoad rc sama");
    c.expectEq((long)natives[0], 13L, "RegisterNatives orig 13");
    c.expectEq((long)natives[1], 13L, "RegisterNatives rev 13");
    c.check(dumps[0] == dumps[1], "dump onload identik kedua sisi");
    if (dumps[0] != dumps[1])
        std::fprintf(stderr, "orig dump:\n%srev dump:\n%s",
                     dumps[0].c_str(), dumps[1].c_str());
}
