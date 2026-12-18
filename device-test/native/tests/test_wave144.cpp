// Differential A/B wave 144: audit ulang sisa
// sesudah wave143 menilai ulang kandidat bernama
// wave143 per sink/state dan jujur --
// OutputShaderCode (260, fungsi bebas, TU asal
// RWMBR/SDK/rq/es2/RQES2Shader.cpp, rev
// source/game/Renderer/RQES2ShaderFree.cpp) = 1
// simbol, 260 byte, 1 badan, 1 case. HEAD c47692b
// (wave143), verified 12.636/18.265 (69,18%),
// cases 15.325.
//
// Audit (ledger + regex DT_TEST gen_includes.py,
// klaim qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis):
// sisa belum-terklaim 1.339 baris / 1.315 nama
// unik / 891.116 byte, semuanya `reversed`;
// sesudah file ini 1.338 / 1.314 / 890.856,
// cases 15.325 -> 15.326. Rekonsiliasi: klaim
// DT_TEST menutup 16.926 baris (12.636 verified
// + 4.290 reversed menunggu lulus perangkat);
// sesudah file ini 16.927 (12.636 + 4.291).
// Case tak-terlihat regex (string-concatenation
// tanpa koma, temuan wave139) diperiksa ulang:
// hanya 4 case (jpeg_huffman_dct_helpers,
// wanted_crimes, generic_matrix_blend,
// w77_nv_texture); simbolnya yang masih belum
// terklaim regex hanya jpeg_fdct_float 444,
// jpeg_make_c_derived_tbl 644, dan
// NvCreateTextureFromHHDDSImage 432 -- tidak ada
// yang diklaim gelombang ini, dan simbol di
// bawah tidak ada di case tak-terlihat mana pun.
// Simbol tepat 1 baris ledger.
//
// Kenapa jujur, bukan gate/orkestrasi murni atau
// keluarga hindari: dipanggil literal langsung
// dan seluruh badan teramati persis di sink
// perekam GOT kedua DSO + fabrikasi buffer
// sumber per sisi. Bukan orkestrasi RQES2Shader:
// badan tidak menyentuh shader/queue/state sama
// sekali, hanya pemindai string bebas -- scan
// dari start sampai ';'/'{'/'}' pertama (byte
// lain termasuk >=0x80 dilewati; '\0' sebelum
// delimiter = kembali tanpa mencetak segmen
// ekor, quirk): strcpy(line, inBraces &&
// c!='}' ? "    " : "") -> strncat(line, start,
// scan-start+1) (delimiter ikut) -> c dimuat
// ULANG dari *scan sesudah strncat ->
// inBraces = (inBraces && c!='}') || c=='{'
// (bool tunggal, nesting tidak dihitung, quirk)
// -> OS_DebugOut(line) -> start = scan+1.
// Tanpa cek null source (quirk: crash, tidak
// diskrip); line[512] stack tanpa cek panjang
// (segmen+indent >511 overflow, tidak diskrip;
// batas aman 511 persis diskrip). Isi seberang
// sink (strcpy/strncat/OS_DebugOut sungguhan)
// tidak diklaim -- perekam strcpy/strncat
// menerapkan semantik libc persis (salin +
// NUL, append maks n berhenti di NUL + NUL,
// kembali dst; hasil kembali tidak dibaca
// badan) dan perekam DebugOut hanya mencatat
// line persis, jadi yang teramati adalah
// argumen/urutan/reload badan klaim.
//
// Bukti badan (TERAMATI disasm/dynsym/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+
// ukuran sama ledger; hash terkunci 12527bfd
// BELUM TERBUKTI untuk rincian slot ini +
// kompilasi NDK clang -O2 -fPIC TU rev
// RQES2ShaderFree.cpp: badan 0xCC byte, setara):
// orig 0x26159C: inBraces=w23=0, start=x19,
// scan=x24, indent adrp 0x710D38 "    ", kosong
// 0x756FFD ""; loop scan cmp 0x7A b.gt cek
// '{'/'}', cbz '\0' keluar, cmp ';'; segmen:
// cset ne (c!='}'), tst inBraces, csel indent/
// kosong, bl PLT strcpy (JUMP_SLOT 0x846CD8),
// strncat(line,start,scan-start+1) (0x844320),
// ldrb c,[scan] ulang, orr inBraces, bl PLT
// OS_DebugOut (JUMP_SLOT 0x83FA18,
// _Z11OS_DebugOutPKc), start=scan+1; canary
// stack, line sp+8 kapasitas 512. Rev sama
// persis modulo scan berbasis indeks (x23) vs
// pointer dan line di sp -- urutan load/store/
// sink identik, reload delimiter sesudah
// strncat sama (ldrb post-increment). Tanpa
// divergensi terbukti, tanpa fix source.
// Sink GOT diganti perekam kedua DSO (rev dicoba
// nama rev_ + nama polos, semua slot bernama itu
// dipatch dan dipulihkan sesudah case, kode lain
// pemakai slot tidak jalan selama case; kode
// test sendiri tidak memakai strcpy/strncat
// selama case; setup gagal eksplisit bila slot
// hilang atau fn orig bukan base+alamat ledger
// persis). Asimetri dinyatakan: alamat line
// stack + fabrikasi sumber berbeda antar sisi
// secara inheren, perekam hanya mencatat tag
// LINE + byte persis (escape; segmen panjang
// len+hash+kepala/ekor). Oracle log+state
// persis + model-check hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan
// eksplisit (sekali per skrip): 11 di strcpy
// pertama: segmen sumber diganti + delimiter
// ';'->'{' (strncat menyalin hasil mutasi,
// reload delimiter membuat segmen berikut
// berindent); 12 di strncat pertama: delimiter
// sumber ';'->'{' sesudah disalin (line tetap
// "ab;" tapi inBraces menyala -- reload) +
// segmen berikut diganti; 13 di OS_DebugOut
// pertama: sisa sumber diganti (segmen berikut
// dari hasil mutasi); 14 reentransi klaim di
// OS_DebugOut pertama (inBraces bersarang
// mandiri, luar tidak terpengaruh); 15
// reentransi klaim di strncat pertama; 16 di
// strcpy pertama: NUL disisipkan di tengah
// segmen (strncat berhenti di NUL, line
// terpotong, delimiter tetap dibaca ulang dari
// posisi scan semula). Jadwal/reload lain tidak
// diskrip; preset sink tidak ada (hasil kembali
// strcpy/strncat tidak diteruskan badan).
//
// Yang ditolak gelombang ini:
// CDecisionMakerTypes::LoadEventIndices 288
// (sink CFileMgr SetDir/OpenFile/ReadLine/
// CloseFile + sscanf, eventId tanpa cek batas
// menulis indices -- lebih mahal dari klaim
// ini), WorldSectorRender 304 (traversal
// callback dua daftar atomic + RpWorldSector
// Render gate 24 tail-call callback dunia),
// HeapFreeBlocksNewEntry 220 (p2core),
// MOB_ConfigValueStr_KeyStr 200 (OpenAL),
// CreateCarColourTexture 248 (CFileLoader),
// saudara SetCustomCarPlateCB 56 +
// AfterUpgradeCB 52 (traversal murni, ditolak
// wave127), CObject::CObject C1/C2 64 (gate:
// base ctor PLT + direct-bl Init), CHud::
// Initialise 244 / RenderEffects 236 /
// Render2dStuff 296 / FrontendIdle 304
// (orkestrasi sink murni), CPedStats::
// Initialise 144 (direct-bl LoadPedStats/
// LoadDefaultDecisionMaker), FurnitureManager
// _c::Init 184 (loop pool + direct-bl
// LoadFurniture), _CalcDistanceSqrToEntity 184
// (PlantMgr, wave138),
// GetNearestDistanceOfPedSphere 204 (Camera),
// openglDefaultAtomicReinstanceCB 64 /
// pipeline init 80/88 / DrawStored 116
// (pipeline), InitializeShaderCloset 64
// (ImplShader), RemoveRefsForAtomic 16 /
// GetGTA3ImgSize 12 (forwarding gate),
// jpeg_fdct_float 444 / jpeg_make_c_derived_tbl
// 644 (saudara case tak-terlihat, mahal),
// NvCreateTextureFromHHDDSImage 432 (mahal),
// Models tersisa 20 baris jangan paksa, kantong
// kecil sisa (gate/skeleton/dtor D0 4-112 byte,
// CCheat 8-byte, Rs* stub, RenderQueue/
// CFileLoader/Interior SetupPeds-UpdatePeds 132
// direct-bl), dan sisa daftar hindari
// wave39-143 utuh (CCheat, NVEvent/
// AppEventHandler/RsEventHandler, RwIm2D/CFont,
// jpeg controller/wrapper, deflate/trees,
// png_image, mpg123, OpenAL/OAL, NvAPKInit/Size/
// Close, RQ draw/texture-target-shader/rqInit/
// SwapBuffers, CdStream/CStreaming sebagai
// klaim, EmuRenderTarget/barstate/ImplShader/
// EmuShader/ES2Shader, InteriorShop/BreakObject/
// clouds/fluff, Rs*/skeleton, baintogl/basprigl,
// RQES2Texture/Shader selain pemindai bebas ini,
// CGlass/C3dMarkers/CMirrors, im3dpipe, callback
// traversal Clump/Ped/Models, CustomBuilding
// gate, RwRenderState, OpenGLLights,
// CShadowCamera D1/D2, TextureDatabaseRuntime/
// Entry, PlantMgr/PostEffects/WaterLevel,
// CFileLoader, CAEAudioHardware, p2core, MP3Bank,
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
// SecuromStateDisplay, DoGameState, AND_System
// Initialize, CAEStreamingChannel, CAESound
// Manager::Service, nvGetSystemCapabilities,
// MenuScreen, CPlayerSkin, CAEStreamThread,
// TextureDatabaseEntry, CPlantColEntEntry,
// C3dMarker selain DeleteMarkerObject wave141,
// DrawBorderAroundTexture/GetShadowRwTexture,
// StalacAlloc/textureCompare, CSpecialFX::Render/
// Render2DFXs, CCoronas reflections, CUserDisplay::
// Process, CTempColModels::Shutdown,
// HandleSwimWake, FlowScreen::OnBack, CFileMgr::
// CloseFile gate, CAEStaticChannel::SetAudioBuffer,
// IsOnScreen, CGrassRenderer::FlushTriPlantBuffer
// gate, DrawTriPlants, ES2BindActiveTextures,
// customCarPipelineSetupAtomicCB, IdleThread/
// Render_BeforeClouds, RxHeapGetGlobalHeap,
// RwRasterSetKeepCPU, ResetBlend/InvalidateRState,
// PerformanceWarning, Breakable*, HasLoadTask/
// AddLoaderTask, RenderStuffInBuffer/CPlaneTrails::
// Render, CSkidmarks::Shutdown, SurfaceInfos_c::
// Init, Fx_c::Init, GetModelFromName,
// CCollisionPlugin::SetModelInfo,
// CCustomBuildingRenderer gate, emu_Shutdown,
// RQ_CheckError/OS_DebugBreak,
// pluginSpecMatStreamReadCB, CreateCustomOpenGL
// ObjPipe, RemoveEscalatorsForEntity,
// _rwRenderPipelineOpen/Close, gate/skeleton/
// orkestrasi murni, dtor/ctor keluarga hindari,
// kantong wave92-143 tuntas per simbol diambil).
// Kandidat berikutnya: audit ulang sisa 1.338
// ala wave92/111/114/117-144; LoadEventIndices
// 288 / WorldSectorRender 304 dinilai ulang per
// sink/state, jpeg_fdct_float 444 +
// jpeg_make_c_derived_tbl 644 +
// NvCreateTextureFromHHDDSImage 432 tetap
// kandidat mahal case tak-terlihat, Models
// tersisa 20 baris jangan paksa. Simbol besar
// berikut tetap keluarga hindari: CCamera::
// CamControl 13048, NVEventJNIInit 8912,
// CCarCtrl::GenerateOneRandomCar 7656,
// CPlayerInfo::Process 7420, CCam::
// Process_FollowPed_SA 7152, CEscalator::Update
// 1988.
//
// Unchecked: source null (orig+rev sama-sama
// men-deref, crash -- tidak diskrip), segmen +
// indent melebihi 511 (overflow line[512] /
// canary -- tidak diskrip), isi seberang sink
// tidak diklaim. Slot GOT rev di DSO terkunci
// 12527bfd belum teruji (setup gagal eksplisit
// bila hilang), dynamic-init libdtrev dineuter
// infra, fabrikasi di-seed per skrip jadi tidak
// bergantung padanya.
//
// Klaim file ini: 1 simbol, 1 case, `reversed`,
// dipanggil literal di body case-nya:
//   w144_output_shader_code
//     _Z16OutputShaderCodePKc
//     0x26159C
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
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace wave144 {

constexpr size_t kSrcSize = 0x400;

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hex64(uint64_t v) {
    char buf[24];
    std::snprintf(buf, sizeof buf, "%016llx",
                  (unsigned long long)v);
    return buf;
}
std::string escapeBytes(const unsigned char* p, size_t n) {
    std::string s = "\"";
    for (size_t i = 0; i < n; ++i) {
        unsigned char ch = p[i];
        if (ch == '\n') s += "\\n";
        else if (ch == '\r') s += "\\r";
        else if (ch == '\t') s += "\\t";
        else if (ch == '"') s += "\\\"";
        else if (ch == '\\') s += "\\\\";
        else if (ch >= 0x20 && ch <= 0x7E) s += (char)ch;
        else {
            char buf[8];
            std::snprintf(buf, sizeof buf, "\\x%02x", ch);
            s += buf;
        }
    }
    return s + "\"";
}
size_t cstrLen(const char* p) {
    size_t n = 0;
    while (p[n]) ++n;
    return n;
}
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return hex64(h);
}
// String panjang: len+hash+kepala/ekor persis.
std::string describe(const char* p) {
    size_t n = cstrLen(p);
    const unsigned char* u =
        reinterpret_cast<const unsigned char*>(p);
    if (n <= 64) return escapeBytes(u, n);
    return "len=" + num((long long)n) +
           " hash=" + hashBytes(u, n) +
           " head=" + escapeBytes(u, 16) +
           " tail=" + escapeBytes(u + n - 16, 16);
}

alignas(8) static unsigned char g_src[2][kSrcSize];
alignas(8) static unsigned char g_nested[kSrcSize];
int g_side = 0;
void* g_claimFn[2] = {nullptr, nullptr};

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
};
Preset g_pre;
int g_strcpyCount = 0, g_strncatCount = 0, g_debugCount = 0;

void seedSrc(int side, const char* content) {
    std::memset(g_src[side], 0, kSrcSize);
    std::memcpy(g_src[side], content, cstrLen(content) + 1);
}
void dumpState() {
    out("state strcpy=" + num(g_strcpyCount) +
        " strncat=" + num(g_strncatCount) +
        " debug=" + num(g_debugCount) +
        " src=" + describe((const char*)g_src[g_side]) +
        " hashSrc=" + hashBytes(g_src[g_side], kSrcSize));
}

// ---------------------------------------------------------- perekam
// Mutasi perekam eksplisit per mode (sekali): lihat
// header 11-16. Sumber mutasi = buffer luar sisi ini.
void maybeMutate(int atMode) {
    if (g_pre.mutated || g_pre.mutateMode != atMode) return;
    g_pre.mutated = true;
    unsigned char* s = g_src[g_side];
    out("mutasi(mode=" + num(atMode) + ")");
    switch (atMode) {
    case 11: // "ab;cd;ef" -> "XY{cd;ef"
        s[0] = 'X'; s[1] = 'Y'; s[2] = '{';
        break;
    case 12: // "ab;cd;ef" -> "ab{Zd;ef" (delimiter
             // sesudah disalin + segmen berikut)
        s[2] = '{'; s[3] = 'Z';
        break;
    case 13: // "ab;cd;ef;" -> "ab;Zd{ef;"
        s[3] = 'Z'; s[5] = '{';
        break;
    case 14: // reentransi di OS_DebugOut pertama
    case 15: { // reentransi di strncat pertama
        const char* inner = "n{o;p}q;";
        std::memset(g_nested, 0, kSrcSize);
        std::memcpy(g_nested, inner, cstrLen(inner) + 1);
        using Fn = void (*)(const char*);
        reinterpret_cast<Fn>(g_claimFn[g_side])(
            (const char*)g_nested);
        out("reentransi-kembali");
        break;
    }
    case 16: // "ab;cd;" -> NUL di tengah segmen
        s[1] = 0;
        break;
    default:
        break;
    }
}
char* rec_strcpy(char* dst, const char* src) {
    ++g_strcpyCount;
    out("strcpy[sink](dst=LINE,src=" + describe(src) + ")");
    maybeMutate(11);
    maybeMutate(16);
    size_t i = 0;
    while (src[i]) { dst[i] = src[i]; ++i; }
    dst[i] = 0;
    return dst;
}
char* rec_strncat(char* dst, const char* src, size_t n) {
    ++g_strncatCount;
    out("strncat[sink](dst=LINE,n=" + num((long long)n) +
        ",src=" +
        escapeBytes(reinterpret_cast<const unsigned char*>(src),
                    n) +
        ")");
    size_t d = cstrLen(dst);
    size_t i = 0;
    while (i < n && src[i]) { dst[d + i] = src[i]; ++i; }
    dst[d + i] = 0;
    maybeMutate(12);
    maybeMutate(15);
    return dst;
}
void rec_debugOut(const char* line) {
    ++g_debugCount;
    out("OS_DebugOut[sink](line=" + describe(line) + ")");
    maybeMutate(13);
    maybeMutate(14);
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
uintptr_t dsoBase(void* fnPtr) {
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info)) return 0;
    return reinterpret_cast<uintptr_t>(info.dli_fbase);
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

bool setup(dt::Ctx& c, Sides& s, void* fn[2]) {
    const char* mangled = "_Z16OutputShaderCodePKc";
    fn[0] = c.origFn(mangled);
    fn[1] = c.revFn(mangled);
    if (!fn[0] || !fn[1]) {
        c.check(false, mangled);
        return false;
    }
    g_claimFn[0] = fn[0];
    g_claimFn[1] = fn[1];
    uintptr_t base = dsoBase(fn[0]);
    bool ok = base != 0 &&
              reinterpret_cast<uintptr_t>(fn[0]) == base + 0x26159Cu;
    c.check(ok, "w144 orig OutputShaderCode alamat ledger");
    if (!ok) return false;
    auto patchName = [&](int side, const std::string& name,
                         void* value, int& found) {
        for (void** slot : findGotSlots(fn[side], name.c_str())) {
            ++found;
            bool dup = false;
            for (auto& p : s.patches)
                if (p.slot == slot) dup = true;
            if (dup) continue;
            s.patches.emplace_back();
            if (!s.patches.back().apply(slot, value)) ok = false;
        }
    };
    auto patchBoth = [&](const std::vector<const char*>& names,
                         void* value, const char* what) {
        for (int side = 0; side < 2; ++side) {
            int found = 0;
            for (const char* name : names) {
                if (side)
                    patchName(side, std::string("rev_") + name,
                              value, found);
                patchName(side, name, value, found);
            }
            c.check(found >= 1, what);
            if (found < 1) ok = false;
        }
    };
    patchBoth({"strcpy"}, reinterpret_cast<void*>(&rec_strcpy),
              "w144 slot GOT strcpy");
    patchBoth({"strncat"}, reinterpret_cast<void*>(&rec_strncat),
              "w144 slot GOT strncat");
    patchBoth({"_Z11OS_DebugOutPKc"},
              reinterpret_cast<void*>(&rec_debugOut),
              "w144 slot GOT OS_DebugOut");
    c.check(ok, "w144 GOT patch shader-code");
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
        g_pre = Preset{};
        g_strcpyCount = g_strncatCount = g_debugCount = 0;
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

void runShaderCode(dt::Ctx& c, void* fn[2]) {
    auto call = [&](int side, const std::string& content) {
        seedSrc(side, content.c_str());
        using Fn = void (*)(const char*);
        reinterpret_cast<Fn>(fn[side])(
            (const char*)g_src[side]);
        out("kembali");
        dumpState();
    };
    // Kosong / tanpa delimiter / segmen ekor tanpa
    // delimiter tidak dicetak.
    script(c,
           {"kembali",
            "state strcpy=0 strncat=0 debug=0"},
           {"OS_DebugOut[sink]"}, "w144 shader kosong",
           [&](int side) {
               call(side, "");
               call(side, "abc\ndef");
           });
    script(c,
           {"OS_DebugOut[sink](line=\"a;\")",
            "state strcpy=1 strncat=1 debug=1"},
           {"line=\"bc"}, "w144 shader ekor tak tercetak",
           [&](int side) { call(side, "a;bc"); });
    // Dasar: indent di dalam kurung, segmen '}'
    // tanpa indent dan membersihkan indent.
    script(c,
           {"strcpy[sink](dst=LINE,src=\"\")",
            "strncat[sink](dst=LINE,n=13,"
            "src=\"void main() {\")",
            "OS_DebugOut[sink](line=\"void main() {\")",
            "strcpy[sink](dst=LINE,src=\"    \")",
            "OS_DebugOut[sink](line=\"     gl_Position = x;\")",
            "OS_DebugOut[sink](line=\" }\")",
            "OS_DebugOut[sink](line=\"y;\")",
            "state strcpy=4 strncat=4 debug=4"},
           {}, "w144 shader dasar", [&](int side) {
               call(side, "void main() { gl_Position = x; }y;");
           });
    // Nesting bool tunggal: '}' dalam membersihkan
    // indent walau kurung luar belum tutup.
    script(c,
           {"OS_DebugOut[sink](line=\"a{\")",
            "OS_DebugOut[sink](line=\"    b{\")",
            "OS_DebugOut[sink](line=\"    c;\")",
            "OS_DebugOut[sink](line=\"d}\")",
            "OS_DebugOut[sink](line=\"e;\")",
            "OS_DebugOut[sink](line=\"f}\")"},
           {"    e;", "    d}", "    f}"},
           "w144 shader nesting bool",
           [&](int side) { call(side, "a{b{c;d}e;f}"); });
    // Delimiter berurutan / segmen kosong berindent.
    script(c,
           {"OS_DebugOut[sink](line=\"{\")",
            "OS_DebugOut[sink](line=\"    ;\")",
            "OS_DebugOut[sink](line=\"}\")",
            "state strcpy=4 strncat=4 debug=4"},
           {}, "w144 shader segmen kosong",
           [&](int side) { call(side, "{;;}"); });
    script(c,
           {"OS_DebugOut[sink](line=\";\")",
            "OS_DebugOut[sink](line=\"}\")",
            "OS_DebugOut[sink](line=\"{\")",
            "state strcpy=7 strncat=7 debug=7"},
           {"    "}, "w144 shader delimiter berurutan",
           [&](int side) { call(side, ";{};;}{"); });
    // Byte batas delimiter: ':' '<' 'z' '|' '~'
    // byte tinggi dan kontrol bukan delimiter,
    // dipertahankan persis di line.
    script(c,
           {"OS_DebugOut[sink](line=\"a:b<c|d~e;\")",
            "OS_DebugOut[sink](line=\"\\x01\\x02\\x80\\xffz;\")",
            "OS_DebugOut[sink](line=\"\\t\\r\\n;\")"},
           {}, "w144 shader byte batas", [&](int side) {
               std::string s = "a:b<c|d~e;";
               s += std::string("\x01\x02\x80\xff", 4) + "z;";
               s += "\t\r\n;";
               call(side, s);
           });
    // Batas aman line[512]: segmen 511 tanpa
    // indent, lalu segmen 507 + indent 4 = 511.
    script(c,
           {"OS_DebugOut[sink](line=len=511",
            "OS_DebugOut[sink](line=\"{\")",
            "state strcpy=4 strncat=4 debug=4"},
           {}, "w144 shader batas 511", [&](int side) {
               call(side, std::string(510, 'a') + ";");
               call(side, "{" + std::string(506, 'b') + ";}");
           });
    // Mutasi 11 di strcpy pertama: segmen +
    // delimiter hasil mutasi disalin strncat dan
    // dibaca ulang (indent segmen berikut).
    script(c,
           {"mutasi(mode=11)",
            "strncat[sink](dst=LINE,n=3,src=\"XY{\")",
            "OS_DebugOut[sink](line=\"XY{\")",
            "OS_DebugOut[sink](line=\"    cd;\")"},
           {"ab;", "line=\"    ef"}, "w144 shader mutasi strcpy",
           [&](int side) {
               g_pre.mutateMode = 11;
               call(side, "ab;cd;ef");
           });
    // Mutasi 12 di strncat pertama: line tetap
    // "ab;" tapi delimiter sumber jadi '{'
    // (reload) + segmen berikut diganti.
    script(c,
           {"mutasi(mode=12)",
            "OS_DebugOut[sink](line=\"ab;\")",
            "OS_DebugOut[sink](line=\"    Zd;\")"},
           {"cd;", "line=\"    ef"}, "w144 shader mutasi strncat",
           [&](int side) {
               g_pre.mutateMode = 12;
               call(side, "ab;cd;ef");
           });
    // Mutasi 13 di OS_DebugOut pertama: sisa
    // sumber diganti sebelum segmen berikut.
    script(c,
           {"mutasi(mode=13)",
            "OS_DebugOut[sink](line=\"ab;\")",
            "OS_DebugOut[sink](line=\"Zd{\")",
            "OS_DebugOut[sink](line=\"    ef;\")"},
           {"cd;"}, "w144 shader mutasi debug",
           [&](int side) {
               g_pre.mutateMode = 13;
               call(side, "ab;cd;ef;");
           });
    // Mutasi 14 reentransi di OS_DebugOut pertama:
    // inBraces bersarang mandiri, segmen luar
    // berikut tetap tanpa indent.
    script(c,
           {"mutasi(mode=14)",
            "OS_DebugOut[sink](line=\"a;\")",
            "OS_DebugOut[sink](line=\"n{\")",
            "OS_DebugOut[sink](line=\"    o;\")",
            "OS_DebugOut[sink](line=\"    p}\")",
            "OS_DebugOut[sink](line=\"q;\")",
            "reentransi-kembali",
            "OS_DebugOut[sink](line=\"b;\")"},
           {"    b;"}, "w144 shader reentransi debug",
           [&](int side) {
               g_pre.mutateMode = 14;
               call(side, "a;b;");
           });
    // Mutasi 15 reentransi di strncat pertama:
    // line luar dicetak sesudah panggilan
    // bersarang selesai.
    script(c,
           {"mutasi(mode=15)",
            "OS_DebugOut[sink](line=\"n{\")",
            "reentransi-kembali",
            "OS_DebugOut[sink](line=\"a;\")",
            "OS_DebugOut[sink](line=\"b;\")"},
           {"    b;"}, "w144 shader reentransi strncat",
           [&](int side) {
               g_pre.mutateMode = 15;
               call(side, "a;b;");
           });
    // Mutasi 16 NUL di tengah segmen saat strcpy:
    // strncat berhenti di NUL (line "a"),
    // delimiter di posisi scan tetap ';'.
    script(c,
           {"mutasi(mode=16)",
            "strncat[sink](dst=LINE,n=3,src=\"a\\x00;\")",
            "OS_DebugOut[sink](line=\"a\")",
            "OS_DebugOut[sink](line=\"cd;\")"},
           {"    cd;"}, "w144 shader mutasi NUL",
           [&](int side) {
               g_pre.mutateMode = 16;
               call(side, "ab;cd;");
           });
    // Dua panggilan: inBraces lokal reset antar
    // panggilan.
    script(c,
           {"OS_DebugOut[sink](line=\"a{\")",
            "OS_DebugOut[sink](line=\"b;\")"},
           {"    b;"}, "w144 shader dua panggilan",
           [&](int side) {
               call(side, "a{");
               call(side, "b;");
           });
}

} // namespace wave144

// ------------------------------------------------------------- case
DT_TEST(wave144, w144_output_shader_code,
        "_Z16OutputShaderCodePKc") {
    using namespace wave144;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn)) return;
    runShaderCode(c, fn);
}
