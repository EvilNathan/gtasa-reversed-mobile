// Differential A/B wave 119: kantong saudara TU yang
// terlewat label blanket RQES2Texture/Library --
// ES2ResourceContainer::GetResource 232 byte 0x265074 +
// ES2TextureContainer::DeleteResource 40 byte 0x266ADC
// = 2 simbol, 272 byte, 2 badan, 2 case. HEAD 6bb08f5
// (wave118), verified 12.636/18.265 (69,18%), cases
// 15.276.
//
// Audit (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.388 baris / 1.364 nama unik /
// 897.708 byte, semuanya `reversed`; sesudah file ini
// 1.386 / 1.362 / 897.436, cases 15.276 -> 15.278.
// Rekonsiliasi: klaim DT_TEST menutup 16.877 baris
// (12.636 verified + 4.241 reversed menunggu lulus
// perangkat); sesudah file ini 16.879 (12.636 +
// 4.243). Kantong wave92-118 tuntas per simbol
// diambil.
//
// Kenapa kantong ini terlewat: wave22 sudah mengklaim
// 4 dari 5 simbol ES2ResourceContainer (ctor/Cleanup/
// PutResource/D2, case w22_rq_container) tetapi bukan
// GetResource -- baris ledger-nya bersubsystem
// Library/CRT dengan source_file_dwarf LIBArray.h
// (bukan RQES2Texture.cpp seperti saudaranya), jadi
// ia bersembunyi di balik label blanket
// RQES2Texture/Library. DeleteResource adalah
// satu-satunya simbol ES2TextureContainer (turunan
// pool yang sama, TU ES2TextureContainer.cpp).
// Keduanya jujur per badan, bukan gate/orkestrasi:
// GetResource state machine pool miliknya sendiri
// tanpa sink/global sama sekali; DeleteResource
// satu sink PLT perekam GOT kedua DSO dengan `this`
// yang tidak pernah dibaca. RQES2Texture/ES2Shader
// sebagai klaim tetap daftar hindari; di sini tidak
// ada yang diklaim dari keluarga itu selain dua
// badan pool ini.
//
// Bukti badan (TERAMATI disasm libGTASA.so ab39a4ce
// di samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian ini
// + kompilasi NDK clang -O2 -fPIC TU rev
// ES2ResourceContainer.cpp dan
// ES2TextureContainer.cpp, simbol+relokasi sink rev
// terkonfirmasi):
// - GetResource(this, size): numEntries [this+0xC]
//   nol -> kembali 0 tanpa menyentuh dataPtr
//   [this+0x10] (fabrikasi null di bawah membuktikan
//   tidak dideref). Scan 1: entri pertama dengan
//   resourceSize == size persis (prioritas di atas
//   kandidat in-range yang lebih awal, duplikat
//   exact pertama menang). Scan 2 hanya bila scan 1
//   kosong: entri pertama dengan size <
//   resourceSize <= limit, limit =
//   (size + 2*size) >> 1 dalam uint32 (wrap untuk
//   size besar: 0x80000000 -> limit 0x40000000,
//   0xAAAAAAAB -> limit 0, jadi in-range kosong).
//   Perbandingan unsigned (b.ls/b.lo). Penghapusan
//   swap-with-last 8 byte utuh (entri terakhir
//   menyalin ke slot terhapus, slot ekor lama
//   tertinggal basi), numEntries--, curSize
//   [this+0x1C] berkurang sebesar size (scan 1)
//   atau resourceSize entri (scan 2, lebih besar),
//   return id entri (id 0 tetap menghapus, beda
//   dari tidak-ketemu hanya di state). Tidak ada
//   panggilan, global, vptr, numAlloced [+0x8] dan
//   maxUnusedSize [+0x18] tidak disentuh (guard
//   fabrikasi membuktikan byte-nya utuh).
// - DeleteResource(this, id): x0 tidak pernah
//   dibaca; id disimpan ke slot stack lokal lalu
//   glDeleteTextures(1, &slot) (JUMP_SLOT 0x845970),
//   id 0 diteruskan tanpa cek. Perekam memutasi
//   *textures menjadi 0xDEADC0DE (dilog ",mut")
//   membuktikan pointer menunjuk salinan lokal yang
//   bisa ditulis, bukan state pemanggil. Satu skrip
//   this=nullptr membuktikan x0 tidak dideref kedua
//   sisi. Perilaku di seberang sink (GL asli) bukan
//   badan fungsi ini dan tidak diklaim.
//
// Fabrikasi per sisi: container 0x20 + guard ekor,
// array entri + slot guard sentinel; seed kedua sisi
// identik per skrip, oracle log+state persis
// (termasuk entri basi di ekor dan guard) +
// model-check hadir/absen per skrip memastikan
// no-op bersama tidak lulus diam-diam. Setup gagal
// eksplisit bila ekspor rev_ hilang, dan untuk
// DeleteResource bila slot GOT glDeleteTextures
// hilang di salah satu DSO (nama polos; sink
// eksternal tidak berprefix rev_).
//
// Yang ditolak gelombang ini: CMotionBlurStreaks::
// Render 244 (helper direct CRegisteredMotionBlur-
// Streak::Render masih reversed belum verified +
// sink RwRenderStateSet keluarga hindari, lebih
// mahal dari cluster ini), FlowScreen::OnBack 80
// (orkestrasi MobileMenu + virtual
// SetPreviousScreen), CFileMgr::CloseFile 28 (gate
// satu sink OS_FileClose, tanpa cabang sendiri),
// CAEStaticChannel::SetAudioBuffer 308 (new
// OALSource + sink OAL), HasLoadTask/AddLoaderTask
// (keluarga MP3Bank), IsOnScreen 148 (TU WaterLevel
// + helper CMatrix), CGrassRenderer::
// FlushTriPlantBuffer 132 (gate ke FlushBuffer
// internal), dtor sisa semuanya D0 deleting atau
// keluarga hindari (ES2Shader/OALBuffer/
// TextureDatabaseRuntime/CObject/ES2Texture D1/D2),
// __cxx_global_array_dtor non-bare-ret (destruktor
// atas global hidup, wave30), dan sisa daftar
// hindari wave39-118 utuh (CCheat, NVEvent/
// AppEventHandler/RsEventHandler, RwIm2D/CFont
// render-print, jpeg controller/wrapper, deflate/
// trees, png_image, mpg123, OpenAL/OAL, NvAPKInit/
// Size/Close, RQ draw/texture-target-shader/rqInit/
// SwapBuffers, CdStream/CStreaming sebagai klaim,
// EmuRenderTarget/barstate/ImplShader/EmuShader/
// ES2Shader, InteriorShop/BreakObject/clouds/fluff,
// Rs*/skeleton, baintogl/basprigl, RQES2Texture/
// Shader, CGlass/C3dMarkers/CMirrors, im3dpipe
// sebagai klaim, callback traversal Clump/Ped/
// Models, CustomBuilding renderer gate,
// RwRenderState, OpenGLLights, CShadowCamera D1/D2,
// TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects/WaterLevel, CFileLoader,
// CAEAudioHardware sebagai klaim, p2core, MP3Bank,
// AEStream, ColStore/IplStore, Shopping, D0
// deleting-dtor, CRope/CRopes, CCollision sisa,
// CAEPedSpeech, Interior_c/Group, CPlayerInfo,
// Fire/Projectile/Coronas/InteriorOffice, Main/
// Entity/Renderer/World, Roadsign/MobileMenu,
// nested Init/Fx Init, loader Init_overlay, sisa
// besar CObject/CCarCtrl/CCamera/CCam/
// CVehicleModelInfo/Models/Vehicle/Audio/Radio,
// LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState,
// AND_SystemInitialize, CAEStreamingChannel,
// CAESoundManager::Service, nvGetSystemCapabilities,
// MenuScreen, CPlayerSkin, CAEStreamThread,
// TextureDatabaseEntry, CPlantColEntEntry, C3dMarker,
// DrawBorderAroundTexture/GetShadowRwTexture,
// StalacAlloc/textureCompare, CSpecialFX::Render/
// Render2DFXs, CCoronas reflections, CUserDisplay::
// Process, CTempColModels::Shutdown, HandleSwimWake,
// CSkidmarks::Shutdown/SurfaceInfos_c::Init/Fx_c::
// Init/GetModelFromName/RemoveRefsForAtomic,
// gate/skeleton/orkestrasi murni, dtor/ctor keluarga
// hindari, kantong wave92-118 tuntas per simbol
// diambil).
// Kandidat berikutnya: CMotionBlurStreaks::Render
// 244 per sink sesudah helper streak-nya dinilai,
// atau audit kantong berikutnya dari sisa 1.386 ala
// wave92/111/114/117/118 (saudara TU sama yang
// ditolak label blanket); jangan paksa bila
// gate/orkestrasi murni. Simbol besar berikut tetap
// keluarga hindari: CCamera::CamControl 13048,
// NVEventJNIInit 8912, CCarCtrl::
// GenerateOneRandomCar 7656, CPlayerInfo::Process
// 7420, CCam::Process_FollowPed_SA 7152.
//
// Unchecked: aliasing dataPtr yang menimpa container
// sendiri / slot id tidak diuji (urutan baca id vs
// tulis curSize/swap berpotensi beda asli-vs-rev di
// titik alias itu); numEntries negatif/sangat besar
// tidak diuji (scan unsigned keluar fabrikasi);
// mutasi dataPtr di antara scan 1 dan 2 tidak bisa
// diskrip (tanpa sink: asli memuat ulang dataPtr
// 0x2650A4, rev menahan x10 -- tak teramati tanpa
// mutasi); slot GOT glDeleteTextures di
// libdtrev.so hasil build penuh + DSO terkunci
// 12527bfd belum teruji (setup gagal eksplisit bila
// hilang).
//
// Klaim file ini: 2 simbol, 2 case, `reversed`,
// dipanggil literal di body case-nya:
//   w119_es2_getresource
//     ES2ResourceContainer::GetResource 0x265074
//   w119_es2_deleteresource
//     ES2TextureContainer::DeleteResource 0x266ADC
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline saat ditulis); verified
// tidak naik karena file ini ditulis. Integrator:
// regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang
// lulus menaikkan tepat simbol daftarnya.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <initializer_list>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace wave119 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string unum(uint32_t v) { return std::to_string(v); }
std::string hex32(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", v);
    return buf;
}
std::string hex64(uint64_t v) {
    char buf[24];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)v);
    return buf;
}

struct Entry {
    uint32_t size;
    uint32_t id;
};
struct Fixture {
    alignas(8) unsigned char cont[0x28]; // 0x20 + guard ekor
    alignas(8) Entry entries[10];
};
Fixture g_fix[2];
int g_side = 0;
int g_glCount = 0;

void put32(unsigned char* p, int off, uint32_t v) {
    std::memcpy(p + off, &v, 4);
}
void putPtr(unsigned char* p, int off, const void* v) {
    std::memcpy(p + off, &v, 8);
}
uint32_t get32(const unsigned char* p, int off) {
    uint32_t v;
    std::memcpy(&v, p + off, 4);
    return v;
}
uint64_t get64(const unsigned char* p, int off) {
    uint64_t v;
    std::memcpy(&v, p + off, 8);
    return v;
}
const void* getPtr(const unsigned char* p, int off) {
    const void* v;
    std::memcpy(&v, p + off, 8);
    return v;
}

void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(F.cont, 0xA5, sizeof F.cont);
    put32(F.cont, 0x08, 777);                    // numAlloced
    put32(F.cont, 0x0C, 0);                      // numEntries
    putPtr(F.cont, 0x10, F.entries);             // dataPtr
    put32(F.cont, 0x18, (uint32_t)-12345);       // maxUnusedSize
    put32(F.cont, 0x1C, 0);                      // curSize
    uint64_t tail = 0x1122334455667788ull;
    std::memcpy(F.cont + 0x20, &tail, 8);        // guard ekor
    for (int i = 0; i < 10; ++i)
        F.entries[i] = {(uint32_t)(9000 + i),
                        (uint32_t)(8000 + i)};
}
void seed(int side, std::initializer_list<Entry> entries,
          int32_t curSize) {
    seedBase(side);
    Fixture& F = g_fix[side];
    int i = 0;
    for (const Entry& e : entries) F.entries[i++] = e;
    put32(F.cont, 0x0C, (uint32_t)i);
    put32(F.cont, 0x1C, (uint32_t)curSize);
}
std::string tagData(const Fixture& F) {
    const void* p = getPtr(F.cont, 0x10);
    if (!p) return "null";
    if (p == F.entries) return "entries";
    return "otherPtr";
}
void dumpState() {
    const Fixture& F = g_fix[g_side];
    std::string entries;
    for (int i = 0; i < 8; ++i) {
        if (i) entries += " ";
        entries += "(" + unum(F.entries[i].size) + "," +
                   unum(F.entries[i].id) + ")";
    }
    out("state nAlloc=" + num((int32_t)get32(F.cont, 0x08)) +
        " n=" + num((int32_t)get32(F.cont, 0x0C)) +
        " data=" + tagData(F) +
        " maxUnused=" + num((int32_t)get32(F.cont, 0x18)) +
        " cur=" + num((int32_t)get32(F.cont, 0x1C)) +
        " vptr=" + hex64(get64(F.cont, 0x00)) +
        " tail=" + hex64(get64(F.cont, 0x20)) +
        " entries=" + entries +
        " glCount=" + num(g_glCount));
}

// ---------------------------------------------------------- recorder
void rec_glDeleteTextures(int32_t n, const uint32_t* textures) {
    ++g_glCount;
    std::string ptr = !textures ? "null"
                      : ((uintptr_t)textures & 3) ? "misaligned"
                                                   : "aligned";
    uint32_t before = textures ? *textures : 0;
    if (textures)
        *const_cast<uint32_t*>(textures) = 0xDEADC0DEu;
    out("glDeleteTextures[sink](n=" + num(n) + ",ptr=" + ptr +
        ",id=" + hex32(before) + "),mut=" +
        hex32(textures ? *textures : 0));
}

// ------------------------------------------------------------ GOT patch
std::vector<void**> findGotSlots(void* fnPtr, const char* name) {
    std::vector<void**> slots;
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase)
        return slots;
    uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0) return slots;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(base + ph->p_vaddr);
    }
    if (!dyn) return slots;
    uintptr_t ranges[2] = {0, 0};
    size_t sizes[2] = {0, 0};
    uintptr_t symtab = 0, strtab = 0;
    // d_ptr bisa offset vaddr (bionic) atau sudah
    // absolut sesudah relokasi loader (glibc host).
    auto norm = [&](uintptr_t p) { return p >= base ? p : base + p; };
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        if (d->d_tag == DT_JMPREL) ranges[0] = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_PLTRELSZ) sizes[0] = d->d_un.d_val;
        if (d->d_tag == DT_RELA) ranges[1] = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_RELASZ) sizes[1] = d->d_un.d_val;
        if (d->d_tag == DT_SYMTAB) symtab = norm(d->d_un.d_ptr);
        if (d->d_tag == DT_STRTAB) strtab = norm(d->d_un.d_ptr);
    }
    if (!symtab || !strtab) return slots;
    for (int r = 0; r < 2; ++r) {
        if (!ranges[r]) continue;
        for (size_t off = 0; off + sizeof(Elf64_Rela) <= sizes[r];
             off += sizeof(Elf64_Rela)) {
            const auto* rel =
                reinterpret_cast<const Elf64_Rela*>(ranges[r] + off);
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* s = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab + s->st_name);
            if (std::strcmp(symName, name) == 0)
                slots.push_back(
                    reinterpret_cast<void**>(norm(rel->r_offset)));
        }
    }
    return slots;
}

struct GotPatch {
    void** slot = nullptr;
    void* old = nullptr;
    bool ok = false;
    bool apply(void** s, void* value) {
        slot = s;
        long ps = sysconf(_SC_PAGESIZE);
        if (!slot || ps <= 0) return false;
        uintptr_t page =
            reinterpret_cast<uintptr_t>(slot) & ~(uintptr_t)(ps - 1);
        size_t len = (size_t)ps + sizeof(void*);
        if (mprotect(reinterpret_cast<void*>(page), len,
                     PROT_READ | PROT_WRITE) != 0)
            return false;
        old = *slot;
        *slot = value;
        ok = true;
        return true;
    }
    void restore() {
        if (ok && slot) *slot = old;
        ok = false;
    }
};
struct Sides {
    std::vector<GotPatch> patches;
    ~Sides() {
        for (auto& p : patches) p.restore();
    }
};

bool resolve(dt::Ctx& c, const char* claim, void* fn[2]) {
    fn[0] = c.origFn(claim);
    fn[1] = c.revFn(claim);
    if (!fn[0] || !fn[1]) {
        c.check(false, claim);
        return false;
    }
    return true;
}
bool setupDelete(dt::Ctx& c, Sides& s, void* fn[2]) {
    if (!resolve(c, "_ZN19ES2TextureContainer14DeleteResourceEj",
                 fn))
        return false;
    bool ok = true;
    for (int side = 0; side < 2; ++side) {
        bool found = false;
        for (void** slot : findGotSlots(fn[side], "glDeleteTextures")) {
            found = true;
            bool dup = false;
            for (auto& p : s.patches)
                if (p.slot == slot) dup = true;
            if (dup) continue;
            s.patches.emplace_back();
            if (!s.patches.back().apply(
                    slot,
                    reinterpret_cast<void*>(&rec_glDeleteTextures)))
                ok = false;
        }
        c.check(found,
                (std::string("w119 slot GOT ") +
                 (side ? "rev " : "orig ") + "glDeleteTextures")
                    .c_str());
        if (!found) ok = false;
    }
    c.check(ok, "w119 GOT patch glDeleteTextures");
    return ok;
}

template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what,
            Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        g_glCount = 0;
        seedBase(side);
        fn(side);
        logs[side] = g_out;
    }
    if (logs[0] != logs[1]) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() &&
               logs[0][i] == logs[1][i])
            ++i;
        std::string msg =
            std::string(what) + " log beda @" + num((long long)i) +
            " orig=" + (i < logs[0].size() ? logs[0][i] : "<habis>") +
            " rev=" + (i < logs[1].size() ? logs[1][i] : "<habis>");
        c.check(false, msg.c_str());
        return;
    }
    std::string joined;
    for (const std::string& line : logs[0]) joined += line + "\n";
    for (const std::string& w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false,
                    (std::string(what) + " model hilang: " + w).c_str());
            return;
        }
    }
    for (const std::string& w : absent) {
        if (joined.find(w) != std::string::npos) {
            c.check(false, (std::string(what) +
                            " model absen dilanggar: " + w)
                               .c_str());
            return;
        }
    }
    c.check(true, what);
}

void runGetScripts(dt::Ctx& c, void* fn[2]) {
    using Fn = uint32_t (*)(void*, uint32_t);
    auto call = [&](int side, uint32_t size) {
        uint32_t ret =
            reinterpret_cast<Fn>(fn[side])(g_fix[side].cont, size);
        out("GetResource(" + unum(size) + ")->" + unum(ret));
        dumpState();
    };

    // Kosong + dataPtr null: kembali 0, dataPtr tidak
    // dideref, state utuh.
    script(c,
           {"GetResource(100)->0", "n=0 data=null",
            "cur=55", "nAlloc=777", "maxUnused=-12345",
            "vptr=a5a5a5a5a5a5a5a5",
            "tail=1122334455667788"},
           {"GetResource(100)->100"},
           "w119 get kosong data null",
           [&](int side) {
               seed(side, {}, 55);
               putPtr(g_fix[side].cont, 0x10, nullptr);
               call(side, 100);
           });
    // Kosong tapi array berisi: entri tidak disentuh.
    script(c,
           {"GetResource(10)->0", "n=0 data=entries",
            "cur=30", "entries=(10,101) (20,102)"},
           {"GetResource(10)->101"},
           "w119 get kosong array berisi utuh",
           [&](int side) {
               seed(side, {{10, 101}, {20, 102}}, 30);
               put32(g_fix[side].cont, 0x0C, 0);
               call(side, 10);
           });
    // Exact tengah: swap-with-last, ekor basi, lalu
    // exact hasil swap, tidak-ketemu, drain habis.
    script(c,
           {"GetResource(20)->102", "n=3", "cur=80",
            "entries=(10,101) (40,104) (30,103) (40,104)",
            "GetResource(40)->104", "cur=40",
            "GetResource(999)->0", "GetResource(10)->101",
            "GetResource(30)->103", "n=0", "cur=0"},
           {"GetResource(20)->104", "GetResource(999)->103"},
           "w119 get exact swap drain",
           [&](int side) {
               seed(side,
                    {{10, 101}, {20, 102}, {30, 103}, {40, 104}},
                    100);
               call(side, 20);
               call(side, 40);
               call(side, 999);
               call(side, 10);
               call(side, 30);
           });
    // Prioritas exact di atas in-range lebih awal +
    // duplikat exact pertama menang.
    script(c,
           {"GetResource(100)->202", "n=3", "cur=290",
            "entries=(120,201) (90,204) (100,203) (90,204)"},
           {"GetResource(100)->201", "GetResource(100)->203"},
           "w119 get exact prioritas duplikat",
           [&](int side) {
               seed(side,
                    {{120, 201}, {100, 202}, {100, 203}, {90, 204}},
                    390);
               call(side, 100);
           });
    // Batas in-range: 151 > limit 150 dilewati, 150
    // persis limit diambil (cur turun 150), berikut
    // 149, lalu 151 sendirian tidak ketemu.
    script(c,
           {"GetResource(100)->302", "cur=350",
            "entries=(151,301) (149,303) (149,303)",
            "GetResource(100)->303", "cur=201",
            "GetResource(100)->0", "n=1"},
           {"GetResource(100)->301"},
           "w119 get in-range batas limit",
           [&](int side) {
               seed(side, {{151, 301}, {150, 302}, {149, 303}},
                    500);
               call(side, 100);
               call(side, 100);
               call(side, 100);
           });
    // Batas bawah: 99 < size dilewati, 101 diambil.
    script(c,
           {"GetResource(100)->402", "cur=99", "n=1",
            "entries=(99,401) (101,402)"},
           {"GetResource(100)->401"},
           "w119 get in-range batas bawah",
           [&](int side) {
               seed(side, {{99, 401}, {101, 402}}, 200);
               call(side, 100);
           });
    // Limit lantai size kecil: size1 limit1 (2 tidak
    // masuk), size2 limit3 (3 masuk, 4 tidak), exact
    // tetap prioritas di size2.
    script(c,
           {"GetResource(1)->0", "GetResource(2)->504",
            "GetResource(2)->502", "GetResource(2)->0",
            "cur=4", "n=1"},
           {"GetResource(1)->502", "GetResource(2)->503"},
           "w119 get limit size kecil",
           [&](int side) {
               seed(side, {{3, 502}, {4, 503}, {2, 504}}, 9);
               call(side, 1);
               call(side, 2);
               call(side, 2);
               call(side, 2);
           });
    // size3 limit4: 5 dilewati, 4 diambil.
    script(c,
           {"GetResource(3)->506", "cur=5", "n=1"},
           {"GetResource(3)->505"},
           "w119 get limit size tiga",
           [&](int side) {
               seed(side, {{5, 505}, {4, 506}}, 9);
               call(side, 3);
           });
    // size0: exact 0 diambil, sesudah itu limit 0
    // membuat entri 1 tidak pernah in-range.
    script(c,
           {"GetResource(0)->602", "n=1", "cur=1",
            "GetResource(0)->0"},
           {"GetResource(0)->601"},
           "w119 get size nol",
           [&](int side) {
               seed(side, {{1, 601}, {0, 602}}, 1);
               call(side, 0);
               call(side, 0);
           });
    // id 0 exact: return 0 tapi tetap menghapus
    // (n/cur turun), beda dari tidak-ketemu.
    script(c,
           {"GetResource(7)->0", "n=1", "cur=8",
            "entries=(8,702) (8,702)",
            "GetResource(8)->702", "n=0", "cur=0"},
           {"GetResource(7)->702"},
           "w119 get id nol tetap hapus",
           [&](int side) {
               seed(side, {{7, 0}, {8, 702}}, 15);
               call(side, 7);
               call(side, 8);
           });
    // Wrap limit size besar + curSize wrap: in-range
    // kosong untuk 0x80000000/0xAAAAAAAB/0xFFFFFFFF,
    // exact tetap jalan.
    script(c,
           {"GetResource(2147483648)->0",
            "GetResource(4294967295)->802", "cur=11",
            "GetResource(2863311531)->0",
            "GetResource(2863311532)->901",
            "GetResource(4294967295)->0"},
           {"GetResource(2147483648)->801",
            "GetResource(2863311531)->901"},
           "w119 get wrap limit dan cur",
           [&](int side) {
               seed(side,
                    {{2147483649u, 801}, {4294967295u, 802}}, 10);
               call(side, 2147483648u);
               call(side, 4294967295u);
               out("reseed wrap kedua");
               seed(side, {{2863311532u, 901}}, 100);
               call(side, 2863311531u);
               call(side, 2863311532u);
               out("reseed wrap ketiga");
               seed(side, {{4294967294u, 903}}, 100);
               call(side, 4294967295u);
           });
    // Urutan drain swap-with-last persis: 1,5,4,3,2
    // lalu kosong.
    script(c,
           {"GetResource(50)->1",
            "entries=(50,5) (50,2) (50,3) (50,4) (50,5)",
            "GetResource(50)->5",
            "GetResource(50)->4", "GetResource(50)->3",
            "GetResource(50)->2", "GetResource(50)->0",
            "n=0", "cur=0"},
           {"GetResource(50)->1\nGetResource(50)->2"},
           "w119 get urutan drain swap",
           [&](int side) {
               seed(side,
                    {{50, 1}, {50, 2}, {50, 3}, {50, 4}, {50, 5}},
                    250);
               for (int i = 0; i < 6; ++i) call(side, 50);
           });
    // Hapus entri terakhir (self-copy) + satu-satunya
    // + curSize negatif makin negatif.
    script(c,
           {"GetResource(20)->112", "cur=-25", "n=1",
            "entries=(10,111) (20,112)",
            "GetResource(10)->111", "cur=-35", "n=0",
            "GetResource(10)->0"},
           {"GetResource(20)->111"},
           "w119 get hapus terakhir cur negatif",
           [&](int side) {
               seed(side, {{10, 111}, {20, 112}}, -5);
               call(side, 20);
               call(side, 10);
               call(side, 10);
           });
}

void runDeleteScripts(dt::Ctx& c, void* fn[2]) {
    using Fn = void (*)(void*, uint32_t);
    auto call = [&](int side, uint32_t id, bool nullThis) {
        out(std::string("DeleteResource(this=") +
            (nullThis ? "null" : "cont") + ",id=" + hex32(id) +
            ")");
        reinterpret_cast<Fn>(fn[side])(
            nullThis ? nullptr : (void*)g_fix[side].cont, id);
        dumpState();
    };

    // id diteruskan persis termasuk 0 dan maksimum,
    // n selalu 1, pointer lokal aligned + mutasi
    // perekam, container guard utuh.
    script(c,
           {"glDeleteTextures[sink](n=1,ptr=aligned,"
            "id=00000000),mut=deadc0de",
            "glDeleteTextures[sink](n=1,ptr=aligned,"
            "id=ffffffff),mut=deadc0de",
            "glDeleteTextures[sink](n=1,ptr=aligned,"
            "id=80000000),mut=deadc0de",
            "glDeleteTextures[sink](n=1,ptr=aligned,"
            "id=00003039),mut=deadc0de",
            "glCount=4", "nAlloc=777", "cur=42",
            "vptr=a5a5a5a5a5a5a5a5",
            "tail=1122334455667788"},
           {"glDeleteTextures[sink](n=0",
            "glDeleteTextures[sink](n=2", "ptr=null",
            "ptr=misaligned"},
           "w119 delete id persis sink perekam",
           [&](int side) {
               seed(side, {{10, 101}}, 42);
               call(side, 0, false);
               call(side, 0xFFFFFFFFu, false);
               call(side, 0x80000000u, false);
               call(side, 12345, false);
           });
    // this=nullptr: x0 tidak dideref; id sama dua
    // kali tanpa state (tidak ada pencatatan bound).
    script(c,
           {"DeleteResource(this=null,id=0000004d)",
            "glDeleteTextures[sink](n=1,ptr=aligned,"
            "id=0000004d),mut=deadc0de",
            "glCount=3"},
           {"ptr=null"},
           "w119 delete this null tanpa state",
           [&](int side) {
               seed(side, {{10, 101}}, 42);
               call(side, 77, true);
               call(side, 77, false);
               call(side, 77, false);
           });
}

} // namespace wave119

// ------------------------------------------------------------- cases
DT_TEST(wave119, w119_es2_getresource,
        "_ZN20ES2ResourceContainer11GetResourceEj") {
    using namespace wave119;
    void* fn[2];
    if (!resolve(c, "_ZN20ES2ResourceContainer11GetResourceEj", fn))
        return;
    runGetScripts(c, fn);
}

DT_TEST(wave119, w119_es2_deleteresource,
        "_ZN19ES2TextureContainer14DeleteResourceEj") {
    using namespace wave119;
    Sides sides;
    void* fn[2];
    if (!setupDelete(c, sides, fn)) return;
    runDeleteScripts(c, fn);
}
