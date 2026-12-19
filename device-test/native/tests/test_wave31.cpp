// Differential A/B wave 31: upgrade parsial termurah dari pool
// parsial proposals/F (518 parsial bucket F wave29 + 1.363 parsial
// bucket C AUDIT-SISA.md; HEAD a750849, verified 12.636/18.265).
//
// Cluster terpilih: probe file FX 42 (proposals/library2/
// 10-fx-sisa.md "Bisa bersyarat probe file (42)"). Alasan termurah:
// draft adapter sudah ada, satu prasyarat bersama (OpenFile/
// OS_FileOpen mau membuka file sintetis di harness), dan payoff
// 42 simbol sekaligus. Cluster contoh lain sengaja TIDAK diambil:
// RwIm2D/CFont (hudui/06) tetap parsial karena panggilan render/
// font bersama tidak teramati (hanya maVertices/font-state), dan
// cache-parse tidak punya draft siap + prasyarat file yang sama
// tanpa payoff sebesar ini. Render FX parsial (RenderBegin/
// AddTri/End, Render/RenderHeatHaze gerbang, LoadTextures
// tekstur-hilang, LoadFxProject/Fx_c::Init file-absen) dan 4 D0
// abstrak juga tidak diklaim; FxInfoSelfLit_c::Load +
// FxManager_c::FreeUpParticle sudah diklaim wave21.
//
// Klaim file ini: 42 simbol, 8 case + 1 case probe tanpa klaim.
//   ReadLine + CloseFile                              2
//   FxInterpInfo{Float,U255,32,255}_c::Load           4
//   FxInfo*_c::Load (31, semua kecuali SelfLit)      31
//   FxPrimBP/FxEmitterBP/FxInfoManager_c::Load        3
//   FxSystemBP_c::Load + FxManager_c::LoadFxSystemBP  2
// Semua berstatus `reversed` dan belum diklaim DT_TEST mana pun
// (dicek terhadap ledger + seluruh native/tests/*.cpp saat file
// ini ditulis). Setiap simbol diklaim dipanggil literal di body
// case-nya, pada cabang-cabang pembentuk badannya (attribs
// 0/1/3/9, keys 1/3, version 100/101/104/105/108/109, matriks
// identity/non-identity, info emission/movement/render dalam
// urutan berbeda, prim 0/1/2, sphere radius 0/>0), bukan
// gate-saja: file sintetis identik di-parse penuh kedua sisi dan
// objek hasil + isi times/keys/matVals/sphere + offset alokasi
// arena pool + poolUsed dibandingkan.
//
// Perbaikan atas draft proposal (10-fx-sisa.cpp), TERAMATI dari
// source reversed + ledger:
// 1. Mangled ms_dirName draft salah ("_ZN8CFileMgr9ms_dirNameE");
//    yang benar "_ZN8CFileMgr10ms_dirNameE" (preseden wave20/23).
//    Draft menelan kegagalan resolve-nya diam-diam.
// 2. Oracle arena draft membandingkan byte arena mentah: pasti
//    gagal pada jalur komposit karena arena berisi vptr FxInfo/
//    prim (alamat beda antar sisi) dan pointer absolut ke arena
//    masing-masing. Di sini oracle terstruktur: walk objek,
//    normalisasi pointer arena ke offset, deref isi
//    times/keys/matVals/sphere, bandingkan poolUsed. Pointer
//    asing (bukan null, bukan arena) di lane yang diharapkan
//    arena = gagal eksplisit, bukan dimask.
// 3. Handle file draft tidak pernah ditutup di case Load
//    (puluhan handle per case). Di sini setiap handle ditutup
//    sesudah Load lewat helper CFileMgr::CloseFile original
//    (bukan simbol klaim case itu, agar kegagalan CloseFile
//    terisolasi di case-nya sendiri; probe fixture juga memakai
//    CFileMgr::ReadLine original agar terisolasi dari ReadLine
//    yang diklaim).
// 4. Probe draft hanya mengecek handle non-null. Di sini probe
//    per case (fork segar) mencoba 3 varian resolusi path,
//    memvalidasi ISI file sentinel yang terbaca, dan mengingat
//    varian yang bekerja per sisi; varian yang membuka file
//    lain/kosong ditolak, bukan diterima sebagai pass.
//
// BELUM TERBUKTI (belum dijalankan di perangkat sesudah
// perubahan ini):
// - Jalur file fixture: run 2026-12-19-58cd5be crash signal 11
//   di semua 9 case termasuk probe tanpa klaim -- OpenFile orig
//   deref state OS file layer yang belum terinisialisasi di APK
//   tes (batch34 crash-massal.md cluster C). Perbaikan cluster
//   C opsi (a): GOT-patch sink OS_FileOpen/Read/Close/Size di
//   kedua DSO ke recorder berbasis fopen/fread/fclose libc
//   (handle = FILE*), ditambah OS_FileGetPosition/SetPosition
//   karena CFileMgr::ReadLine (helper fixture + jalur Load)
//   memanggil keduanya pada handle yang sama -- tanpa itu
//   handle FILE* masuk ke OS layer asli. Parsing Load tetap
//   badan asli kedua sisi; yang diganti hanya lapisan OS di
//   luar klaim. Slot GOT terverifikasi offline (readelf
//   libGTASA/libdtrev build 2026-12-19: orig nama mangled
//   polos, rev rev_-prefixed, keenamnya JUMP_SLOT); perilaku
//   di perangkat BELUM TERBUKTI. Varian path probe (absolut +
//   ms_dirName="", relatif + ms_dirName=dir+"/" atau dir+"\")
//   tetap divalidasi isi sentinelnya; gagal = check eksplisit,
//   tidak ada pass diam-diam dan tidak ada penurunan klaim ke
//   jalur numAttribs=0.
// - FxSystemBP_c::Load dengan prim >=1 selalu memanggil
//   LoadTextures -> RwTextureRead("NULL",...) eksternal original
//   untuk kedua sisi. Kalau itu crash tanpa RW/TXD hidup, case
//   w31_fx_systembp_load gagal dan hanya 2 simbol itu yang
//   terblokir; varian 0-prim di case yang sama tidak dijadikan
//   klaim parsial terpisah.
// - Nama info tak dikenal di FxInfoManager_c::Load, handle null
//   ReadLine/CloseFile, dan header prim non-emitter di
//   FxSystemBP_c::Load sengaja tidak diuji: quirk crash kedua
//   sisi (slot tak tersentuh di-deref), bukan bukti perilaku.
// Cache /sdcard/GTASA tidak disentuh; file sintetis ditulis ke
// external-files-dir APK tes sendiri. Integrator: regen
// cases.inc/ledger.inc lewat tools/gen_includes.py (file ini
// saja yang dibuat worker; cases.inc tidak diubah di sini).
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

namespace {

using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
using i32 = int32_t;

template <typename T> T getAt(const unsigned char* p, size_t off) {
    T v;
    std::memcpy(&v, p + off, sizeof(T));
    return v;
}
template <typename T> void putAt(unsigned char* p, size_t off, T v) {
    std::memcpy(p + off, &v, sizeof(T));
}

// Arena pool per sisi (pola wave5/wave21, 256KiB).
alignas(16) unsigned char g_arena[2][0x40000];

struct Seed {
    unsigned char* man[2] = {nullptr, nullptr}; // g_fxMan orig/rev
    unsigned char* fx[2] = {nullptr, nullptr};  // g_fx orig/rev
    int variant[2] = {-1, -1}; // varian path fixture per sisi
    bool ok = false;
    bool init(dt::Ctx& c) {
        if (ok) return true;
        void* anchor = c.origFn("_ZN11FxManager_cC1Ev"); // 0x43DBA4
        if (!anchor) { c.check(false, "w31 fx anchor"); return false; }
        uintptr_t origBase =
            reinterpret_cast<uintptr_t>(anchor) - 0x43DBA4;
        man[0] = reinterpret_cast<unsigned char*>(origBase + 0xA06380);
        fx[0] = reinterpret_cast<unsigned char*>(origBase + 0xA062A8);
        man[1] = static_cast<unsigned char*>(c.revFn("g_fxMan"));
        fx[1] = static_cast<unsigned char*>(c.revFn("g_fx"));
        if (!man[1] || !fx[1]) {
            c.check(false, "w31 fx rev globals");
            return false;
        }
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
            putAt<void*>(man[s], 0x100, g_arena[s]);
            putAt<i32>(man[s], 0x108, (i32)sizeof g_arena[s]);
            putAt<i32>(man[s], 0x10C, 0);
        }
    }
    u32 poolUsed(int s) const { return getAt<u32>(man[s], 0x10C); }
};
Seed g_seed;

// ---- recorder OS file layer (cluster C) -----------------------------
// Return-code semantics mirror the reversed OS_File* bodies
// (source/library/os_android/L39AndFileThread.cpp, TERAMATI):
// Open 0=ok/1=fail with *out=nullptr, Read 0=full/2=short-at-EOF/
// 3=error, Close 0 (1 only for null handle), Size/GetPosition
// byte counts, SetPosition 0/3. Access: 0=Read, 1=Write,
// 2=ReadWrite, 3=AsyncRead (served synchronously here).
// The data-area argument is ignored: CFileMgr has already
// prepended the seeded ms_dirName, and the fixture path is in
// the test APK's own external-files dir -- exactly the storage
// state the real OS layer cannot reach uninitialised.
i32 recOsFileOpen(i32 /*area*/, void** out, const char* name,
                  i32 access) {
    if (!out || !name) return 1;
    *out = nullptr;
    char path[512];
    if (std::strncmp(name, ".\\", 2) == 0) name += 2;
    if (std::strncmp(name, "./", 2) == 0) name += 2;
    std::snprintf(path, sizeof path, "%s", name);
    for (char* p = path; *p; ++p)
        if (*p == '\\') *p = '/';
    std::FILE* f = nullptr;
    switch (access) {
    case 0: case 3: f = std::fopen(path, "rb"); break;
    case 1: f = std::fopen(path, "wb"); break;
    case 2:
        f = std::fopen(path, "rb+");
        if (!f) f = std::fopen(path, "wb+");
        break;
    default: return 1; // access > 3 opens nothing (TERAMATI)
    }
    if (!f) return 1;
    *out = f;
    return 0;
}
i32 recOsFileRead(void* handle, void* buf, i32 size) {
    if (size == 0) return 0;
    if (!handle || !buf || size < 0) return 3;
    std::FILE* f = static_cast<std::FILE*>(handle);
    size_t got = std::fread(buf, 1, (size_t)size, f);
    if (got == (size_t)size) return 0;
    return std::feof(f) ? 2 : 3;
}
i32 recOsFileClose(void* handle) {
    if (!handle) return 1;
    std::fclose(static_cast<std::FILE*>(handle));
    return 0;
}
i32 recOsFileSize(void* handle) {
    if (!handle) return -1;
    std::FILE* f = static_cast<std::FILE*>(handle);
    long pos = std::ftell(f);
    std::fseek(f, 0, SEEK_END);
    long size = std::ftell(f);
    std::fseek(f, pos, SEEK_SET);
    return (i32)size;
}
i32 recOsFileGetPosition(void* handle) {
    if (!handle) return -1;
    return (i32)std::ftell(static_cast<std::FILE*>(handle));
}
i32 recOsFileSetPosition(void* handle, i32 pos) {
    if (!handle) return 3;
    return std::fseek(static_cast<std::FILE*>(handle), pos,
                      SEEK_SET) != 0 ? 3 : 0;
}

// GOT slot lookup + patch (pola wave50): scan PT_DYNAMIC
// relocations of the anchor's DSO for the symbol name.
std::vector<void**> findGotSlots(void* fnPtr, const char* name) {
    std::vector<void**> slots;
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase)
        return slots;
    uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0)
        return slots;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(base +
                                                     ph->p_vaddr);
    }
    if (!dyn) return slots;
    uintptr_t ranges[2] = {0, 0};
    size_t sizes[2] = {0, 0};
    uintptr_t symtab = 0, strtab = 0;
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        if (d->d_tag == DT_JMPREL) ranges[0] = base + d->d_un.d_ptr;
        if (d->d_tag == DT_PLTRELSZ) sizes[0] = d->d_un.d_val;
        if (d->d_tag == DT_RELA) ranges[1] = base + d->d_un.d_ptr;
        if (d->d_tag == DT_RELASZ) sizes[1] = d->d_un.d_val;
        if (d->d_tag == DT_SYMTAB) symtab = base + d->d_un.d_ptr;
        if (d->d_tag == DT_STRTAB) strtab = base + d->d_un.d_ptr;
    }
    if (!symtab || !strtab) return slots;
    for (int r = 0; r < 2; ++r) {
        if (!ranges[r]) continue;
        for (size_t off = 0; off + sizeof(Elf64_Rela) <= sizes[r];
             off += sizeof(Elf64_Rela)) {
            const auto* rel = reinterpret_cast<const Elf64_Rela*>(
                ranges[r] + off);
            unsigned sym = ELF64_R_SYM(rel->r_info);
            if (!sym) continue;
            const auto* s = reinterpret_cast<const Elf64_Sym*>(
                symtab + sym * sizeof(Elf64_Sym));
            const char* symName =
                reinterpret_cast<const char*>(strtab + s->st_name);
            if (std::strcmp(symName, name) == 0)
                slots.push_back(reinterpret_cast<void**>(
                    base + rel->r_offset));
        }
    }
    return slots;
}

struct GotPatch {
    void** slot = nullptr;
    void* old = nullptr;
    bool apply(void** s, void* value) {
        slot = s;
        long ps = sysconf(_SC_PAGESIZE);
        if (!slot || ps <= 0) return false;
        uintptr_t page = reinterpret_cast<uintptr_t>(slot) &
                         ~(uintptr_t)(ps - 1);
        size_t len = (size_t)ps + sizeof(void*);
        if (mprotect(reinterpret_cast<void*>(page), len,
                     PROT_READ | PROT_WRITE) != 0)
            return false;
        old = *slot;
        *slot = value;
        return true;
    }
};
// Patches live for the whole forked case (openPair/Load/close
// all run after ensureFixture); the child exits with the case.
std::vector<GotPatch> g_osPatches;
bool g_osPatched = false;

bool ensureOsFilePatch(dt::Ctx& c) {
    if (g_osPatched) return true;
    struct Sink { const char* mangled; void* fn; };
    const Sink sinks[] = {
        {"_Z11OS_FileOpen14OSFileDataAreaPPvPKc16OSFileAccessType",
         reinterpret_cast<void*>(&recOsFileOpen)},
        {"_Z11OS_FileReadPvS_i",
         reinterpret_cast<void*>(&recOsFileRead)},
        {"_Z12OS_FileClosePv",
         reinterpret_cast<void*>(&recOsFileClose)},
        {"_Z11OS_FileSizePv",
         reinterpret_cast<void*>(&recOsFileSize)},
        {"_Z18OS_FileGetPositionPv",
         reinterpret_cast<void*>(&recOsFileGetPosition)},
        {"_Z18OS_FileSetPositionPvi",
         reinterpret_cast<void*>(&recOsFileSetPosition)},
    };
    void* anchor[2] = {c.origFn("_ZN11FxManager_cC1Ev"),
                       c.revFn("_ZN11FxManager_cC1Ev")};
    bool ok = true;
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : sinks) {
            bool found = false;
            // Orig DSO: plain mangled; rev DSO: rev_-prefixed
            // (readelf TERAMATI). Search both names both sides
            // so a build change fails the check below instead
            // of silently calling the real OS layer.
            const std::string names[2] = {
                sink.mangled, std::string("rev_") + sink.mangled};
            for (const std::string& name : names) {
                for (void** slot :
                     findGotSlots(anchor[side], name.c_str())) {
                    found = true;
                    bool dup = false;
                    for (const GotPatch& p : g_osPatches)
                        if (p.slot == slot) dup = true;
                    if (dup) continue;
                    g_osPatches.emplace_back();
                    if (!g_osPatches.back().apply(slot, sink.fn))
                        ok = false;
                }
            }
            c.check(found,
                    (std::string("w31 GOT OS file slot ") +
                     (side ? "rev " : "orig ") + sink.mangled)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w31 GOT patch OS file layer kedua DSO");
    g_osPatched = ok;
    return ok;
}

// ---- fixture file sintetis -----------------------------------------
constexpr const char* kFixDir =
    "/sdcard/Android/data/com.evilnathan.gtasareversed.test/files/"
    "dt_fx31_fix";
constexpr const char* kSynthName = "fx31_synth.fxp";
constexpr const char* kProbeName = "fx31_probe.txt";

void mkdirs() {
    char buf[512];
    std::snprintf(buf, sizeof buf, "%s", kFixDir);
    for (char* p = buf + 1; *p; ++p)
        if (*p == '/') { *p = 0; ::mkdir(buf, 0777); *p = '/'; }
    ::mkdir(buf, 0777);
}

bool writeFix(const char* name, const std::string& content) {
    char path[512];
    std::snprintf(path, sizeof path, "%s/%s", kFixDir, name);
    std::FILE* f = std::fopen(path, "wb");
    if (!f) return false;
    bool ok = std::fwrite(content.data(), 1, content.size(), f) ==
              content.size();
    std::fclose(f);
    return ok;
}

using OpenFileFn = unsigned long long (*)(const char*, const char*);
using MgrReadLineFn = bool (*)(unsigned long long, char*, i32);
using MgrCloseFn = i32 (*)(unsigned long long);

// Buka file fixture untuk satu sisi dengan satu varian path.
// ms_dirName/fileDataArea sisi itu di-seed lalu dipulihkan;
// OpenFile hanya membaca global itu saat membuka.
unsigned long long openVariant(dt::Ctx& c, int side, int variant,
                               const char* name) {
    char* dir = static_cast<char*>(side
        ? c.revFn("_ZN8CFileMgr10ms_dirNameE")
        : c.origFn("_ZN8CFileMgr10ms_dirNameE"));
    i32* area = static_cast<i32*>(side
        ? c.revFn("_ZN8CFileMgr12fileDataAreaE")
        : c.origFn("_ZN8CFileMgr12fileDataAreaE"));
    OpenFileFn open = side ? c.rev<OpenFileFn>("_Z8OpenFilePKcS0_")
                           : c.orig<OpenFileFn>("_Z8OpenFilePKcS0_");
    if (!dir || !area || !open) {
        c.check(false, "w31 fixture symbols resolve");
        return 0;
    }
    char savedDir[128];
    std::memcpy(savedDir, dir, sizeof savedDir);
    i32 savedArea = *area;
    char absPath[512];
    std::snprintf(absPath, sizeof absPath, "%s/%s", kFixDir, name);
    const char* openName = name;
    if (variant == 0) {
        dir[0] = '\0';
        openName = absPath;
    } else if (variant == 1) {
        std::snprintf(dir, 128, "%s/", kFixDir);
    } else {
        std::snprintf(dir, 128, "%s\\", kFixDir);
    }
    *area = 0; // OSFDA_Storage
    unsigned long long h = open(openName, "r");
    std::memcpy(dir, savedDir, sizeof savedDir);
    *area = savedArea;
    return h;
}

// Helper penutup/pembaca fixture: CFileMgr original untuk kedua
// sisi (handle adalah handle OS bersama), bukan simbol klaim.
void closeHandle(dt::Ctx& c, unsigned long long h) {
    if (!h) return;
    MgrCloseFn close =
        c.orig<MgrCloseFn>("_ZN8CFileMgr9CloseFileEy");
    if (close) close(h);
}

// Tentukan varian path yang benar-benar membuka file fixture
// (isi sentinel terbaca), per sisi. Gagal = check eksplisit.
bool ensureFixture(dt::Ctx& c) {
    if (!g_seed.init(c)) return false;
    if (!ensureOsFilePatch(c)) return false;
    mkdirs();
    if (!writeFix(kProbeName, "FX31PROBE\nsecond\n")) {
        c.check(false, "w31 fixture write probe");
        return false;
    }
    MgrReadLineFn readLine =
        c.orig<MgrReadLineFn>("_ZN8CFileMgr8ReadLineEyPci");
    if (!readLine) {
        c.check(false, "w31 fixture CFileMgr::ReadLine resolve");
        return false;
    }
    for (int side = 0; side < 2; ++side) {
        if (g_seed.variant[side] >= 0) continue;
        // Checkpoint per sisi (cluster C): membedakan crash
        // orig vs rev pada probe berikutnya.
        c.check(true, side ? "w31 checkpoint sebelum openVariant rev"
                           : "w31 checkpoint sebelum openVariant orig");
        for (int v = 0; v < 3; ++v) {
            unsigned long long h = openVariant(c, side, v, kProbeName);
            if (!h) continue;
            char buf[256] = {};
            bool rd = readLine(h, buf, (i32)sizeof buf);
            closeHandle(c, h);
            if (rd && std::strstr(buf, "FX31PROBE")) {
                g_seed.variant[side] = v;
                break;
            }
        }
        c.check(true, side ? "w31 checkpoint sesudah openVariant rev"
                           : "w31 checkpoint sesudah openVariant orig");
        c.check(g_seed.variant[side] >= 0,
                side ? "w31 fixture probe rev (OS_FileOpen path)"
                     : "w31 fixture probe orig (OS_FileOpen path)");
        if (g_seed.variant[side] < 0) return false;
    }
    return true;
}

// Tulis konten sintetis + buka handle kedua sisi. Pemanggil
// wajib closeHandle kedua handle sesudah Load.
bool openPair(dt::Ctx& c, const std::string& content,
              unsigned long long h[2]) {
    h[0] = h[1] = 0;
    if (!ensureFixture(c)) return false;
    if (!writeFix(kSynthName, content)) {
        c.check(false, "w31 fixture write synth");
        return false;
    }
    h[0] = openVariant(c, 0, g_seed.variant[0], kSynthName);
    h[1] = openVariant(c, 1, g_seed.variant[1], kSynthName);
    c.check(h[0] != 0 && h[1] != 0, "w31 fixture open synth pair");
    if (!h[0] || !h[1]) {
        closeHandle(c, h[0]);
        closeHandle(c, h[1]);
        return false;
    }
    return true;
}

// ---- konten sintetis ------------------------------------------------
// Interp: per attrib 4 baris header + 3 baris/key (format
// TERAMATI dari FxInterpInfo*_c::Load). Nilai mencakup negatif +
// di luar skala agar truncasi int16/uint16 ikut teruji; looped
// bergantian per attrib (tulis terakhir yang menang).
std::string interpContent(int attribs, int keys, int loopedBase) {
    std::string s;
    char buf[128];
    for (int a = 0; a < attribs; ++a) {
        s += "FX_INTERP_DATA:\nx\n";
        std::snprintf(buf, sizeof buf, "looped %d\nnumKeys %d\n",
                      loopedBase ^ (a & 1), keys);
        s += buf;
        for (int k = 0; k < keys; ++k) {
            std::snprintf(buf, sizeof buf,
                          "key\ntime %.4f\nvalue %.4f\n",
                          0.25f * k + 0.125f * a,
                          -300.0f + 137.5f * (a * keys + k));
            s += buf;
        }
    }
    return s;
}

// Jenis info komposit: 0=EmRate (emission, tanpa time-mode),
// 1=Noise (movement), 2=Colour (render); 1/2 membaca baris
// time-mode bila version >= 1 (TERAMATI FxInfoManager.cpp).
std::string infoEntry(int kind, int version, int timeMode) {
    char buf[64];
    if (kind == 0)
        return "FX_INFO_EMRATE_DATA:\n" + interpContent(1, 2, 0) +
               "end\n";
    std::string s = kind == 1 ? "FX_INFO_NOISE_DATA:\n"
                              : "FX_INFO_COLOUR_DATA:\n";
    if (version >= 1) {
        std::snprintf(buf, sizeof buf, "timeMode %d\n", timeMode);
        s += buf;
    }
    s += interpContent(kind == 1 ? 1 : 4, 2, 1) + "end\n";
    return s;
}

std::string infoMgrContent(const std::vector<int>& kinds,
                           int version) {
    std::string s = "FX_INFO_MANAGER_DATA:\nnumFxInfos " +
                    std::to_string(kinds.size()) + "\n";
    for (size_t i = 0; i < kinds.size(); ++i)
        s += infoEntry(kinds[i], version, (int)(i & 1));
    return s;
}

// PrimBP/EmitterBP: header, nama, matriks 12 float, nama tekstur
// (2-4 hanya version >= 102), alpha/src/dst, InfoManager.
std::string primContent(int version, bool identity,
                        const std::vector<int>& kinds) {
    std::string s = "FX_PRIM_DATA:\nname prim0\n";
    s += identity ? "mat 1 0 0 0 1 0 0 0 1 0 0 0\n"
                  : "mat 0.5 -0.25 2 0 1 0 0 0 -1 10 -20 30\n";
    s += "texture texA\n";
    if (version >= 102)
        s += "texture2 NULL\ntexture3 texC\ntexture4 NULL\n";
    s += "alphaOn 1\nsrcBlend 5\ndstBlend 2\n";
    s += infoMgrContent(kinds, version);
    return s;
}

struct PrimSpec {
    bool identity;
    std::vector<int> kinds;
};

// SystemBP: baris version hanya >= 101, loop hanya >= 106,
// sphere hanya >= 104, ekor version > 107 (+1 baris bila != 108).
std::string sysContent(int version,
                       const std::vector<PrimSpec>& prims,
                       float sphereRadius) {
    char buf[128];
    std::string s = "FX_SYSTEM_DATA:\n";
    if (version >= 101) {
        std::snprintf(buf, sizeof buf, "version %d\n", version);
        s += buf;
    }
    s += "name fx31sys\nlength 2.5\n";
    if (version >= 106) s += "loopMin 0.1\nloopMax 0.3\n";
    s += "playMode 2\ncullDist 50.0\n";
    if (version >= 104) {
        std::snprintf(buf, sizeof buf, "sphere 1 2 3 %.4f\n",
                      sphereRadius);
        s += buf;
    }
    std::snprintf(buf, sizeof buf, "numPrims %zu\n", prims.size());
    s += buf;
    for (const PrimSpec& p : prims)
        s += "FX_PRIM_EMITTER_DATA:\nskip\n" +
             primContent(version, p.identity, p.kinds) +
             "lodStart 1.0\nlodEnd 2.0\n";
    if (version > 107) {
        s += "tail 7\n";
        if (version != 108) s += "tail2 token\n";
    }
    return s;
}

// ---- oracle terstruktur ---------------------------------------------
// Offset pointer di arena sisi itu; -1 = null, -2 = asing.
long long arenaOff(int side, const void* p) {
    if (!p) return -1;
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    uintptr_t a = reinterpret_cast<uintptr_t>(g_arena[side]);
    if (v >= a && v < a + sizeof g_arena[side])
        return (long long)(v - a);
    return -2;
}

void expectArenaPtr(dt::Ctx& c, const void* o, const void* r,
                    const char* what) {
    long long oo = arenaOff(0, o), orr = arenaOff(1, r);
    c.expectEq<long long>(oo, orr, what);
    c.check(oo != -2 && orr != -2, what); // asing = gagal eksplisit
}

void expectPool(dt::Ctx& c, const char* what) {
    c.expectEq<u32>(g_seed.poolUsed(0), g_seed.poolUsed(1), what);
}

// Interp di o/r (0x20): head byte 0x08..0x10, times, keys per
// attrib. keysArr = array pointer keys per sisi (lokal preset
// untuk Load langsung, arena untuk hasil InfoManager).
void expectInterp(dt::Ctx& c, const unsigned char* o,
                  const unsigned char* r, int attribs, int elemSize,
                  void* const* keysO, void* const* keysR,
                  const char* what) {
    c.expectMem(o + 8, r + 8, 8, what); // looped/numKeys/attribs/pad
    int numKeys = (int8_t)o[9];
    expectArenaPtr(c, getAt<void*>(o, 0x10), getAt<void*>(r, 0x10),
                   what);
    if (attribs > 0 && numKeys > 0) {
        const void* tO = getAt<void*>(o, 0x10);
        const void* tR = getAt<void*>(r, 0x10);
        if (tO && tR)
            c.expectMem(tO, tR, (size_t)numKeys * 2, what);
        for (int a = 0; a < attribs; ++a) {
            expectArenaPtr(c, keysO[a], keysR[a], what);
            if (keysO[a] && keysR[a])
                c.expectMem(keysO[a], keysR[a],
                            (size_t)numKeys * (size_t)elemSize, what);
        }
    }
}

// FxInfo 0x30: type/timeMode/pad + interp di +0x10. keysInArena:
// m_keys (+0x28) adalah alokasi arena (hasil ctor InfoManager)
// atau array lokal preset (Load langsung).
void expectInfo(dt::Ctx& c, const unsigned char* o,
                const unsigned char* r, int attribs, int elemSize,
                bool keysInArena, const char* what) {
    c.expectMem(o + 8, r + 8, 8, what); // type/timeMode/pad
    void* const* keysO = getAt<void* const*>(o, 0x28);
    void* const* keysR = getAt<void* const*>(r, 0x28);
    if (keysInArena)
        expectArenaPtr(c, keysO, keysR, what);
    else
        c.check((keysO == nullptr) == (keysR == nullptr), what);
    // attribs 0: ctor tidak mengalokasi keys, Load tidak membaca;
    // keysArr bisa null, expectInterp tidak menyentuhnya.
    static void* const kEmpty[1] = {nullptr};
    expectInterp(c, o + 0x10, r + 0x10, attribs, elemSize,
                 keysO ? keysO : kEmpty, keysR ? keysR : kEmpty,
                 what);
}

// type -> attribs/elemSize (FX_INFO_CLASS di FxInfoManager.h).
bool infoShape(u16 type, int& attribs, int& elemSize) {
    struct Row { u16 type; int attribs; int elem; };
    static const Row kRows[] = {
        {0x1001, 1, 4}, {0x1004, 7, 2}, {0x1008, 2, 2},
        {0x1010, 3, 2}, {0x1020, 2, 4}, {0x1040, 2, 2},
        {0x1080, 3, 4}, {0x1100, 4, 4}, {0x1200, 2, 4},
        {0x2001, 1, 2}, {0x2002, 3, 2}, {0x2004, 1, 2},
        {0x2008, 4, 2}, {0x2010, 7, 2}, {0x2020, 3, 2},
        {0x2040, 1, 2}, {0x2080, 1, 2}, {0x2100, 4, 4},
        {0x2200, 0, 4}, {0x2400, 0, 2}, {0x4001, 4, 2},
        {0x4002, 4, 2}, {0x4004, 4, 2}, {0x4008, 0, 2},
        {0x4010, 2, 2}, {0x4020, 9, 4}, {0x4040, 3, 4},
        {0x4080, 1, 2}, {0x4100, 7, 2}, {0x4200, 0, 2},
        {0x4400, 5, 2}, {0x8001, 8, 2},
    };
    for (const Row& row : kRows)
        if (row.type == type) {
            attribs = row.attribs;
            elemSize = row.elem;
            return true;
        }
    return false;
}

void expectInfoManager(dt::Ctx& c, const unsigned char* o,
                       const unsigned char* r, const char* what) {
    c.expectEq<i32>(getAt<i32>(o, 0), getAt<i32>(r, 0), what);
    c.expectMem(o + 0x10, r + 0x10, 8, what); // offsets + pad
    void* const* ptrsO = getAt<void* const*>(o, 8);
    void* const* ptrsR = getAt<void* const*>(r, 8);
    expectArenaPtr(c, ptrsO, ptrsR, what);
    int n = getAt<i32>(o, 0);
    if (!ptrsO || !ptrsR || n < 0 || n > 64) {
        c.check(n == 0, what);
        return;
    }
    for (int i = 0; i < n; ++i) {
        const unsigned char* io =
            static_cast<const unsigned char*>(ptrsO[i]);
        const unsigned char* ir =
            static_cast<const unsigned char*>(ptrsR[i]);
        expectArenaPtr(c, io, ir, what);
        if (!io || !ir) continue;
        int attribs = -1, elem = 0;
        // Size version <= 104 memaksa attribs 2; attribs aktual
        // terbaca dari objek, bentuk elemen dari type.
        if (!infoShape(getAt<u16>(io, 8), attribs, elem)) {
            c.check(false, what);
            continue;
        }
        attribs = (int8_t)io[0x1A];
        expectInfo(c, io, ir, attribs, elem, true, what);
    }
}

// FxPrimBP 0x70 (+ tail EmitterBP 0x70..0x78 bila isEmitter).
void expectPrim(dt::Ctx& c, const unsigned char* o,
                const unsigned char* r, bool isEmitter,
                const char* what) {
    c.expectMem(o + 8, r + 8, 8, what); // type/blend/alpha/pad
    const void* mO = getAt<void*>(o, 0x10);
    const void* mR = getAt<void*>(r, 0x10);
    expectArenaPtr(c, mO, mR, what);
    if (mO && mR) c.expectMem(mO, mR, 0x18, what); // matVals_i16[12]
    for (size_t off = 0x18; off <= 0x30; off += 8)
        c.check((getAt<void*>(o, off) == nullptr) ==
                    (getAt<void*>(r, off) == nullptr),
                what); // slot tekstur: nullness saja
    c.expectEq<i32>(getAt<i32>(o, 0x38), getAt<i32>(r, 0x38), what);
    // m_particleList 0x40: head/tail/count.
    expectArenaPtr(c, getAt<void*>(o, 0x40), getAt<void*>(r, 0x40),
                   what);
    expectArenaPtr(c, getAt<void*>(o, 0x48), getAt<void*>(r, 0x48),
                   what);
    c.expectEq<i32>(getAt<i32>(o, 0x50), getAt<i32>(r, 0x50), what);
    expectInfoManager(c, o + 0x58, r + 0x58, what);
    if (isEmitter) c.expectMem(o + 0x70, r + 0x70, 8, what);
}

// FxSystemBP 0x38.
void expectSystem(dt::Ctx& c, const unsigned char* o,
                  const unsigned char* r, const char* what) {
    expectArenaPtr(c, getAt<void*>(o, 0), getAt<void*>(r, 0), what);
    expectArenaPtr(c, getAt<void*>(o, 8), getAt<void*>(r, 8), what);
    c.expectMem(o + 0x10, r + 0x10, 0x18, what); // hash..numPrims/pad
    void* const* primsO = getAt<void* const*>(o, 0x28);
    void* const* primsR = getAt<void* const*>(r, 0x28);
    expectArenaPtr(c, primsO, primsR, what);
    const unsigned char* sO = getAt<unsigned char*>(o, 0x30);
    const unsigned char* sR = getAt<unsigned char*>(r, 0x30);
    expectArenaPtr(c, sO, sR, what);
    if (sO && sR) c.expectMem(sO, sR, 0x14, what); // FxSphere_c
    int n = (int8_t)o[0x23];
    if (!primsO || !primsR || n < 0 || n > 8) {
        c.check(n == 0, what);
        return;
    }
    for (int i = 0; i < n; ++i) {
        const unsigned char* pO =
            static_cast<const unsigned char*>(primsO[i]);
        const unsigned char* pR =
            static_cast<const unsigned char*>(primsR[i]);
        expectArenaPtr(c, pO, pR, what);
        if (pO && pR) expectPrim(c, pO, pR, true, what);
    }
}

// ---- Diag batch35 (proposals/batch35/save-wave31.md §2) ----
// Tanpa klaim: 7 case Load crash signal 11, probe+ReadLine
// pass. Empat case membelah seed/open vs oracle/close vs
// badan Load per sisi. CATATAN urutan: case klaim Load di
// bawah memanggil g_seed.seed() SEBELUM openPair/
// ensureFixture, padahal seed() men-deref man/fx yang baru
// diisi g_seed.init() di dalam ensureFixture (fork segar
// per case: man/fx masih nullptr) -- kandidat akar crash
// dari source, BELUM TERBUKTI sampai run. Diag di sini
// sengaja ensureFixture DULU baru seed() (urutan wave21),
// jadi diag lolos + case klaim tetap crash = urutan itu
// terlokalisasi; diag ikut crash = titiknya sesudah seed.
// sideMask: bit0 orig, bit1 rev.
void diagInterpLoad(dt::Ctx& c, int attribs, int keys,
                    int sideMask) {
    using LoadFn = void (*)(void*, unsigned long long);
    LoadFn o, r;
    if (!c.pair("_ZN19FxInterpInfoFloat_c4LoadEy", o, r)) return;
    if (!ensureFixture(c)) return;
    g_seed.seed();
    unsigned long long h[2];
    if (!openPair(c, interpContent(attribs, keys, 1), h)) return;
    alignas(8) unsigned char ob[0x20], rb[0x20];
    void* keysO[16] = {};
    void* keysR[16] = {};
    std::memset(ob, 0xA5, sizeof ob);
    std::memset(rb, 0xA5, sizeof rb);
    std::memset(ob, 0, 8);
    std::memset(rb, 0, 8); // vptr
    ob[0x0A] = rb[0x0A] = (u8)attribs;
    putAt<void*>(ob, 0x10, nullptr); // m_times preset
    putAt<void*>(rb, 0x10, nullptr);
    putAt<void*>(ob, 0x18, keysO);
    putAt<void*>(rb, 0x18, keysR);
    if (sideMask & 1) {
        c.check(true, "w31 diag checkpoint sebelum Load orig");
        o(ob, h[0]);
        c.check(true, "w31 diag checkpoint sesudah Load orig");
    }
    if (sideMask & 2) {
        c.check(true, "w31 diag checkpoint sebelum Load rev");
        r(rb, h[1]);
        c.check(true, "w31 diag checkpoint sesudah Load rev");
    }
    closeHandle(c, h[0]);
    closeHandle(c, h[1]);
    if (sideMask == 3) {
        expectInterp(c, ob, rb, attribs, 4, keysO, keysR,
                     "w31 diag interp");
        expectPool(c, "w31 diag interp pool");
    }
}

} // namespace

// ---- PROBE (tanpa klaim): jalur file fixture ----------------------
// Jalankan ini dulu. Lolos = 42 fungsi Load/file bisa A/B penuh.
// Gagal = semua case Load di bawah berhenti di check fixture yang
// sama (bukan pass diam-diam).
DT_TEST(wave31, w31_fx_probe_file) {
    c.check(ensureFixture(c), "w31 fx probe file fixture");
}

// ---- Diag Load batch35 (tanpa klaim, lihat diagInterpLoad) --
// (a) seed+openPair+close saja, konten sama dengan (c)/(d).
DT_TEST(wave31, w31_diag_seed_open_close) {
    if (!ensureFixture(c)) return;
    g_seed.seed();
    c.check(true, "w31 diag checkpoint sesudah seed");
    unsigned long long h[2];
    if (!openPair(c, interpContent(1, 1, 1), h)) return;
    closeHandle(c, h[0]);
    closeHandle(c, h[1]);
    c.check(true, "w31 diag checkpoint sesudah closePair");
}

// (b) interp attribs=0 kedua sisi (loop badan tidak jalan):
// crash di sini = oracle/close, bukan parsing/GetMem.
DT_TEST(wave31, w31_diag_interp0_both) {
    diagInterpLoad(c, 0, 1, 3);
}

// (c)/(d) interp attribs=1 keys=1 satu sisi: membelah
// badan Load (ReadLine+sscanf+GetMem pool) orig vs rev.
DT_TEST(wave31, w31_diag_interp1_orig) {
    diagInterpLoad(c, 1, 1, 1);
}

DT_TEST(wave31, w31_diag_interp1_rev) {
    diagInterpLoad(c, 1, 1, 2);
}

// ---- ReadLine + CloseFile ------------------------------------------
// Handle null sengaja tidak diuji (OS_File* deref unchecked).
DT_TEST(wave31, w31_fx_readline_closefile,
        "_Z8ReadLineyPci", "_Z9CloseFiley") {
    using ReadFn = u8 (*)(unsigned long long, char*, i32);
    using CloseFn = i32 (*)(unsigned long long);
    ReadFn oR, rR;
    CloseFn oC, rC;
    if (!c.pair("_Z8ReadLineyPci", oR, rR)) return;
    if (!c.pair("_Z9CloseFiley", oC, rC)) return;
    std::string longLine(300, 'x');
    const std::string contents[] = {
        "alpha\nbeta\ngamma\n", "", "\n", "no-newline-eof",
        "crlf\r\nnext\r\n", longLine + "\nafter\n",
    };
    for (const std::string& content : contents) {
        for (i32 bufSize : {256, 8}) {
            unsigned long long h[2];
            if (!openPair(c, content, h)) return;
            for (int i = 0; i < 8; ++i) { // sampai lewat EOF
                char a[256], b[256];
                std::memset(a, 0xA5, sizeof a);
                std::memset(b, 0xA5, sizeof b);
                u8 ra = oR(h[0], a, bufSize);
                u8 rb = rR(h[1], b, bufSize);
                c.expectEq<int>(ra, rb, "ReadLine ret");
                c.expectMem(a, b, sizeof a, "ReadLine buf");
            }
            c.expectEq<i32>(oC(h[0]), rC(h[1]), "CloseFile ret");
        }
    }
}

// ---- FxInterpInfo*_c::Load (4) --------------------------------------
// Caller preset m_numAttribs (+0x0A) dan array m_keys (+0x18).
DT_TEST(wave31, w31_fx_interp_load,
        "_ZN19FxInterpInfoFloat_c4LoadEy",
        "_ZN18FxInterpInfoU255_c4LoadEy",
        "_ZN16FxInterpInfo32_c4LoadEy",
        "_ZN17FxInterpInfo255_c4LoadEy") {
    using LoadFn = void (*)(void*, unsigned long long);
    struct Sym { const char* sym; int elem; };
    const Sym kSyms[4] = {
        {"_ZN19FxInterpInfoFloat_c4LoadEy", 4},
        {"_ZN18FxInterpInfoU255_c4LoadEy", 2},
        {"_ZN16FxInterpInfo32_c4LoadEy", 2},
        {"_ZN17FxInterpInfo255_c4LoadEy", 2},
    };
    for (const Sym& s : kSyms) {
        LoadFn o, r;
        if (!c.pair(s.sym, o, r)) return;
        for (int attribs : {0, 1, 3, 9}) {
            for (int keys : {1, 3}) {
                if (!ensureFixture(c)) return;
                g_seed.seed();
                unsigned long long h[2];
                if (!openPair(c, interpContent(attribs, keys, 1), h))
                    return;
                alignas(8) unsigned char ob[0x20], rb[0x20];
                void* keysO[16] = {};
                void* keysR[16] = {};
                std::memset(ob, 0xA5, sizeof ob);
                std::memset(rb, 0xA5, sizeof rb);
                std::memset(ob, 0, 8);
                std::memset(rb, 0, 8); // vptr
                ob[0x0A] = rb[0x0A] = (u8)attribs;
                putAt<void*>(ob, 0x10, nullptr); // m_times preset
                putAt<void*>(rb, 0x10, nullptr);
                putAt<void*>(ob, 0x18, keysO);
                putAt<void*>(rb, 0x18, keysR);
                o(ob, h[0]);
                r(rb, h[1]);
                closeHandle(c, h[0]);
                closeHandle(c, h[1]);
                expectInterp(c, ob, rb, attribs, s.elem, keysO, keysR,
                             s.sym);
                expectPool(c, s.sym);
            }
        }
    }
}

// ---- FxInfo*_c::Load (31; tail-call interp, SelfLit wave21) --------
// attribs/elem TERAMATI FX_INFO_CLASS di FxInfoManager.h. Objek
// 0x30, interp +0x10 (attribs +0x1A, times +0x20, keys +0x28).
namespace {
struct InfoSym { const char* sym; int attribs; int elem; };
const InfoSym kInfo[31] = {
    {"_ZN14FxInfoEmRate_c4LoadEyi", 1, 4},
    {"_ZN14FxInfoEmSize_c4LoadEyi", 7, 2},
    {"_ZN15FxInfoEmSpeed_c4LoadEyi", 2, 2},
    {"_ZN13FxInfoEmDir_c4LoadEyi", 3, 2},
    {"_ZN15FxInfoEmAngle_c4LoadEyi", 2, 4},
    {"_ZN14FxInfoEmLife_c4LoadEyi", 2, 2},
    {"_ZN13FxInfoEmPos_c4LoadEyi", 3, 4},
    {"_ZN17FxInfoEmWeather_c4LoadEyi", 4, 4},
    {"_ZN18FxInfoEmRotation_c4LoadEyi", 2, 4},
    {"_ZN13FxInfoNoise_c4LoadEyi", 1, 2},
    {"_ZN13FxInfoForce_c4LoadEyi", 3, 2},
    {"_ZN16FxInfoFriction_c4LoadEyi", 1, 2},
    {"_ZN17FxInfoAttractPt_c4LoadEyi", 4, 2},
    {"_ZN19FxInfoAttractLine_c4LoadEyi", 7, 2},
    {"_ZN21FxInfoGroundCollide_c4LoadEyi", 3, 2},
    {"_ZN12FxInfoWind_c4LoadEyi", 1, 2},
    {"_ZN14FxInfoJitter_c4LoadEyi", 1, 2},
    {"_ZN16FxInfoRotSpeed_c4LoadEyi", 4, 4},
    {"_ZN13FxInfoFloat_c4LoadEyi", 0, 4},
    {"_ZN18FxInfoUnderwater_c4LoadEyi", 0, 2},
    {"_ZN14FxInfoColour_c4LoadEyi", 4, 2},
    {"_ZN12FxInfoSize_c4LoadEyi", 4, 2}, // version<=104 -> attribs 2
    {"_ZN18FxInfoSpriteRect_c4LoadEyi", 4, 2},
    {"_ZN16FxInfoHeatHaze_c4LoadEyi", 0, 2},
    {"_ZN13FxInfoTrail_c4LoadEyi", 2, 2},
    {"_ZN12FxInfoFlat_c4LoadEyi", 9, 4},
    {"_ZN11FxInfoDir_c4LoadEyi", 3, 4},
    {"_ZN19FxInfoAnimTexture_c4LoadEyi", 1, 2},
    {"_ZN19FxInfoColourRange_c4LoadEyi", 7, 2},
    {"_ZN20FxInfoColourBright_c4LoadEyi", 5, 2},
    {"_ZN13FxInfoSmoke_c4LoadEyi", 8, 2},
};
void runInfoLoad(dt::Ctx& c, int lo, int hi) {
    using LoadFn = void (*)(void*, unsigned long long, i32);
    for (int i = lo; i < hi; ++i) {
        LoadFn o, r;
        if (!c.pair(kInfo[i].sym, o, r)) return;
        // Size diuji version 104 (attribs dipaksa 2) + 105 (4);
        // yang lain version diabaikan badan, tetap divariasikan.
        for (int version : {104, 105}) {
            int attribs = kInfo[i].attribs;
            if (std::strstr(kInfo[i].sym, "FxInfoSize") &&
                version <= 104)
                attribs = 2;
            if (!ensureFixture(c)) return;
            g_seed.seed();
            unsigned long long h[2];
            if (!openPair(c, interpContent(attribs, 3, i & 1), h))
                return;
            alignas(8) unsigned char ob[0x30], rb[0x30];
            void* keysO[16] = {};
            void* keysR[16] = {};
            std::memset(ob, 0xA5, sizeof ob);
            std::memset(rb, 0xA5, sizeof rb);
            std::memset(ob, 0, 8);
            std::memset(rb, 0, 8); // vptr
            ob[0x1A] = rb[0x1A] = (u8)kInfo[i].attribs;
            putAt<void*>(ob, 0x20, nullptr); // m_times preset
            putAt<void*>(rb, 0x20, nullptr);
            putAt<void*>(ob, 0x28, keysO);
            putAt<void*>(rb, 0x28, keysR);
            o(ob, h[0], version);
            r(rb, h[1], version);
            closeHandle(c, h[0]);
            closeHandle(c, h[1]);
            expectInfo(c, ob, rb, attribs, kInfo[i].elem, false,
                       kInfo[i].sym);
            expectPool(c, kInfo[i].sym);
        }
    }
}
} // namespace
DT_TEST(wave31, w31_fx_info_load_1,
        "_ZN14FxInfoEmRate_c4LoadEyi", "_ZN14FxInfoEmSize_c4LoadEyi",
        "_ZN15FxInfoEmSpeed_c4LoadEyi", "_ZN13FxInfoEmDir_c4LoadEyi",
        "_ZN15FxInfoEmAngle_c4LoadEyi", "_ZN14FxInfoEmLife_c4LoadEyi",
        "_ZN13FxInfoEmPos_c4LoadEyi",
        "_ZN17FxInfoEmWeather_c4LoadEyi") {
    runInfoLoad(c, 0, 8);
}
DT_TEST(wave31, w31_fx_info_load_2,
        "_ZN18FxInfoEmRotation_c4LoadEyi", "_ZN13FxInfoNoise_c4LoadEyi",
        "_ZN13FxInfoForce_c4LoadEyi", "_ZN16FxInfoFriction_c4LoadEyi",
        "_ZN17FxInfoAttractPt_c4LoadEyi",
        "_ZN19FxInfoAttractLine_c4LoadEyi",
        "_ZN21FxInfoGroundCollide_c4LoadEyi",
        "_ZN12FxInfoWind_c4LoadEyi") {
    runInfoLoad(c, 8, 16);
}
DT_TEST(wave31, w31_fx_info_load_3,
        "_ZN14FxInfoJitter_c4LoadEyi", "_ZN16FxInfoRotSpeed_c4LoadEyi",
        "_ZN13FxInfoFloat_c4LoadEyi",
        "_ZN18FxInfoUnderwater_c4LoadEyi",
        "_ZN14FxInfoColour_c4LoadEyi", "_ZN12FxInfoSize_c4LoadEyi",
        "_ZN18FxInfoSpriteRect_c4LoadEyi",
        "_ZN16FxInfoHeatHaze_c4LoadEyi") {
    runInfoLoad(c, 16, 24);
}
DT_TEST(wave31, w31_fx_info_load_4,
        "_ZN13FxInfoTrail_c4LoadEyi", "_ZN12FxInfoFlat_c4LoadEyi",
        "_ZN11FxInfoDir_c4LoadEyi",
        "_ZN19FxInfoAnimTexture_c4LoadEyi",
        "_ZN19FxInfoColourRange_c4LoadEyi",
        "_ZN20FxInfoColourBright_c4LoadEyi",
        "_ZN13FxInfoSmoke_c4LoadEyi") {
    runInfoLoad(c, 24, 31);
}

// ---- Load komposit: PrimBP / EmitterBP / InfoManager ----------------
DT_TEST(wave31, w31_fx_prim_emitter_infomgr_load,
        "_ZN10FxPrimBP_c4LoadEyiP10FxName32_t",
        "_ZN13FxEmitterBP_c4LoadEyiP10FxName32_t",
        "_ZN15FxInfoManager_c4LoadEyi") {
    using PrimLoadFn = u8 (*)(void*, unsigned long long, i32, void*);
    using InfoMgrLoadFn = void (*)(void*, unsigned long long, i32);
    PrimLoadFn oP, rP, oE, rE;
    InfoMgrLoadFn oM, rM;
    if (!c.pair("_ZN10FxPrimBP_c4LoadEyiP10FxName32_t", oP, rP)) return;
    if (!c.pair("_ZN13FxEmitterBP_c4LoadEyiP10FxName32_t", oE, rE))
        return;
    if (!c.pair("_ZN15FxInfoManager_c4LoadEyi", oM, rM)) return;
    struct Variant {
        bool emitter;
        int version;
        bool identity;
        std::vector<int> kinds;
    };
    const Variant kVariants[] = {
        {false, 108, true, {}},
        {false, 108, false, {0, 2}},
        {true, 101, false, {1}},      // tekstur 2-4 tidak dibaca
        {true, 108, true, {2, 1, 0}}, // latch offset render/movement
    };
    for (const Variant& v : kVariants) {
        std::string content =
            primContent(v.version, v.identity, v.kinds);
        if (v.emitter) content += "lodStart 10.5\nlodEnd 20.25\n";
        if (!ensureFixture(c)) return;
        g_seed.seed();
        unsigned long long h[2];
        if (!openPair(c, content, h)) return;
        alignas(8) unsigned char ob[0x78], rb[0x78];
        alignas(8) unsigned char namesO[4][0x20], namesR[4][0x20];
        for (unsigned char* b : {ob, rb}) {
            std::memset(b, 0x5A, 0x78);
            std::memset(b, 0, 8); // vptr
            for (size_t off = 0x18; off <= 0x30; off += 8)
                putAt<void*>(b, off, nullptr); // slot tekstur ctor
            std::memset(b + 0x40, 0, 0x18);    // particle list ctor
        }
        std::memset(namesO, 0xA5, sizeof namesO);
        std::memset(namesR, 0xA5, sizeof namesR);
        u8 ra, rbv;
        if (v.emitter) {
            ra = oE(ob, h[0], v.version, namesO);
            rbv = rE(rb, h[1], v.version, namesR);
        } else {
            ra = oP(ob, h[0], v.version, namesO);
            rbv = rP(rb, h[1], v.version, namesR);
        }
        closeHandle(c, h[0]);
        closeHandle(c, h[1]);
        c.expectEq<int>(ra, rbv, "Prim/Emitter Load ret");
        c.expectMem(namesO, namesR, sizeof namesO, "Load names");
        expectPrim(c, ob, rb, v.emitter, "Prim/Emitter Load obj");
        expectPool(c, "Prim/Emitter Load pool");
    }
    // InfoManager langsung: 0 info, latch berurutan, latch
    // terbalik, dan version 0 (baris time-mode tidak dibaca).
    struct MgrVariant { std::vector<int> kinds; int version; };
    const MgrVariant kMgr[] = {
        {{}, 108}, {{0}, 108}, {{0, 1, 2}, 108},
        {{2, 1, 0}, 108}, {{1}, 0},
    };
    for (const MgrVariant& v : kMgr) {
        if (!ensureFixture(c)) return;
        g_seed.seed();
        unsigned long long h[2];
        if (!openPair(c, infoMgrContent(v.kinds, v.version), h))
            return;
        alignas(8) unsigned char ob[0x18], rb[0x18];
        std::memset(ob, 0x5A, sizeof ob);
        std::memset(rb, 0x5A, sizeof rb);
        oM(ob, h[0], v.version);
        rM(rb, h[1], v.version);
        closeHandle(c, h[0]);
        closeHandle(c, h[1]);
        expectInfoManager(c, ob, rb, "InfoManager Load obj");
        expectPool(c, "InfoManager Load pool");
    }
}

// ---- SystemBP::Load + LoadFxSystemBP ---------------------------------
// Prim >= 1 memanggil LoadTextures -> RwTextureRead eksternal
// kedua sisi (BELUM TERBUKTI aman; crash hanya memblokir case
// ini, bukan pass parsial).
DT_TEST(wave31, w31_fx_systembp_load,
        "_ZN12FxSystemBP_c4LoadEPcyi",
        "_ZN11FxManager_c14LoadFxSystemBPEPcy") {
    using SysLoadFn = u8 (*)(void*, char*, unsigned long long, i32);
    using MgrLoadFn = void* (*)(void*, char*, unsigned long long);
    SysLoadFn oS, rS;
    MgrLoadFn oM, rM;
    if (!c.pair("_ZN12FxSystemBP_c4LoadEPcyi", oS, rS)) return;
    if (!c.pair("_ZN11FxManager_c14LoadFxSystemBPEPcy", oM, rM))
        return;
    struct Variant {
        int version;
        std::vector<PrimSpec> prims;
        float sphereRadius;
    };
    const Variant kVariants[] = {
        {108, {}, 1.5f},
        {108, {{true, {}}}, 0.0f}, // sphere radius 0: tanpa alokasi
        {100, {{false, {0}}, {true, {}}}, 0.0f},
    };
    for (const Variant& v : kVariants) {
        if (!ensureFixture(c)) return;
        g_seed.seed();
        unsigned long long h[2];
        if (!openPair(c, sysContent(v.version, v.prims,
                                    v.sphereRadius), h))
            return;
        alignas(8) unsigned char ob[0x38], rb[0x38];
        std::memset(ob, 0, sizeof ob);
        std::memset(rb, 0, sizeof rb);
        std::memset(ob + 0x24, 0x5A, 4); // pad24 sentinel
        std::memset(rb + 0x24, 0x5A, 4);
        char name[] = "fx31sys";
        u8 ra = oS(ob, name, h[0], v.version);
        u8 rbv = rS(rb, name, h[1], v.version);
        closeHandle(c, h[0]);
        closeHandle(c, h[1]);
        c.expectEq<int>(ra, rbv, "SystemBP Load ret");
        expectSystem(c, ob, rb, "SystemBP Load obj");
        expectPool(c, "SystemBP Load pool");
    }
    // LoadFxSystemBP: baris versi + SystemBP::Load + AddItem ke
    // m_fxSystemBPList (this = g_fxMan per sisi, list di +0x00,
    // count +0x10). Varian 109 menjangkau baris ekor kedua.
    const Variant kMgrVariants[] = {
        {108, {}, 1.5f},
        {109, {{false, {0, 2}}}, 2.5f},
    };
    for (const Variant& v : kMgrVariants) {
        if (!ensureFixture(c)) return;
        g_seed.seed();
        unsigned long long h[2];
        std::string content = std::to_string(v.version) + "\n" +
            sysContent(v.version, v.prims, v.sphereRadius);
        if (!openPair(c, content, h)) return;
        char name[] = "fx31sys";
        void* bpO = oM(g_seed.man[0], name, h[0]);
        void* bpR = rM(g_seed.man[1], name, h[1]);
        closeHandle(c, h[0]);
        closeHandle(c, h[1]);
        expectArenaPtr(c, bpO, bpR, "LoadFxSystemBP return");
        expectArenaPtr(c, getAt<void*>(g_seed.man[0], 0),
                       getAt<void*>(g_seed.man[1], 0),
                       "LoadFxSystemBP list head");
        expectArenaPtr(c, getAt<void*>(g_seed.man[0], 8),
                       getAt<void*>(g_seed.man[1], 8),
                       "LoadFxSystemBP list tail");
        c.expectEq<i32>(getAt<i32>(g_seed.man[0], 0x10),
                        getAt<i32>(g_seed.man[1], 0x10),
                        "LoadFxSystemBP list count");
        if (bpO && bpR)
            expectSystem(c, static_cast<unsigned char*>(bpO),
                         static_cast<unsigned char*>(bpR),
                         "LoadFxSystemBP obj");
        expectPool(c, "LoadFxSystemBP pool");
    }
}
