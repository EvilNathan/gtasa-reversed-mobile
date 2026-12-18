// Differential A/B wave 120: kandidat wave119 yang
// dinilai per sink -- CMotionBlurStreaks::Render
// 244 byte 0x6E5180 = 1 simbol, 1 badan, 1 case.
// HEAD 4095401 (wave119), verified 12.636/18.265
// (69,18%), cases 15.278.
//
// Audit (ledger + regex DT_TEST gen_includes.py, klaim
// qualified mangled@alamat per baris, +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.386 baris / 1.362 nama unik /
// 897.436 byte, semuanya `reversed`; sesudah file ini
// 1.385 / 1.361 / 897.192, cases 15.278 -> 15.279.
// Rekonsiliasi: klaim DT_TEST menutup 16.879 baris
// (12.636 verified + 4.243 reversed menunggu lulus
// perangkat); sesudah file ini 16.880 (12.636 +
// 4.244). Render adalah satu-satunya simbol keluarga
// CMotionBlurStreaks/CRegisteredMotionBlurStreak yang
// belum diklaim (Init + helper Render diklaim
// wave23/wave77, masih reversed menunggu perangkat;
// RegisterStreak/Update/kedua Update verified).
// Kantong wave92-119 tuntas per simbol diambil.
//
// Penilaian kandidat (kenapa jujur, bukan orkestrasi
// murni): badan Render punya cabang/state sendiri yang
// teramati penuh -- lewati slot id==0, tujuh
// RwRenderStateSet malas tepat sekali sebelum streak
// aktif pertama (tidak ada yang aktif: nol panggilan
// state), kemas fog dari kanal uint16 sky-bottom
// m_CurrentColours +0x2A/+0x2C/+0x2E tanpa mask
// (spill), helper per streak aktif urutan slot, lalu
// hanya reset state 8->1 dan 12->0 (fog/blend/texture
// tertinggal, quirk), reset juga bila streak aktif
// tidak menggambar segmen apa pun. Sink
// RwRenderStateSet adalah perekam GOT murni di kedua
// DSO (asli JUMP_SLOT 0x842050 ke PLT 0x221F40, rev
// CALL26 tak-terdefinisi di TU MotionBlurStreaks.cpp);
// RwRenderState sebagai KLAIM tetap daftar hindari,
// di sini ia hanya sink yang direkam. Helper direct-bl
// CRegisteredMotionBlurStreak::Render (asli bl
// 0x6E6790, rev CALL26) jalan ASLI di kedua sisi dan
// dinyatakan TIDAK diklaim dari case ini (sudah
// diklaim wave77 w77_streak_render, masih reversed
// belum verified): state di bawahnya teramati penuh
// lewat perekam LittleTest/RwIm3DTransform/
// RwIm3DRenderIndexedPrimitive/RwIm3DEnd + isi
// StreakVertices/StreakIndexList, pola wave110/112/
// 115. Divergensi helper menggagalkan case ini secara
// konservatif; lulus case ini hanya menaikkan
// CMotionBlurStreaks::Render.
//
// Bukti badan (TERAMATI disasm libGTASA.so ab39a4ce
// di samptest, alamat+ukuran sama ledger; hash
// terkunci 12527bfd BELUM TERBUKTI untuk rincian slot
// ini + kompilasi NDK clang -O2 -fPIC TU rev
// MotionBlurStreaks.cpp/SpecialFxFree.cpp, relokasi
// sink/global rev terkonfirmasi, badan rev Render
// instruksi-setara modulo frame):
// - aStreaks[4] stride 0x58 lewat GOT (asli GLOB_DAT
//   0x851178 -> 0xCFA7C0; rev ADR_GOT_PAGE), basis
//   ditahan register (x21 asli/x20 rev) sepanjang
//   loop, id [slot+0x00] dimuat ulang per slot.
//   m_CurrentColours lewat GOT (asli GLOB_DAT
//   0x84B7D0 -> 0xBD75C8; rev ADR_GOT_PAGE), basis
//   ditahan (x22/x21), kanal ldrh +0x2A/+0x2C/+0x2E
//   sesudah state 14, fog x1 = 0xFF000000 |
//   R<<16 | G<<8 | B dalam 64-bit tanpa mask uint16
//   (R=0x1234,G=0xABCD,B=0xFF01 -> 0xFFBFFF01).
// - Urutan state malas: (8,0),(12,1),(14,1),
//   (15,fog),(10,5),(11,6),(1,0); return sink diabaikan
//   (w0 ditimpa); anyRendered register lokal per
//   panggilan (panggilan berikut malas lagi); ekor
//   reset (8,1) lalu tail-call (12,0). Nama state
//   INFERENSI per header rev, nomor+nilai TERAMATI.
// - Helper: segmen i digambar hanya bila
//   bUpdated[i] dan [i+1] byte mentah nonzero, alpha
//   fade 170/85 truncasi, LittleTest per segmen,
//   transform null melewati primitive+End (rincian
//   badan helper bukan klaim file ini, lihat wave77).
//   StreakVertices asli akses langsung adrp+add
//   0xCFE38C (144 byte) dan StreakIndexList 0xCFE5B0
//   (24 byte), TANPA slot GOT di DSO asli; rev
//   keduanya ADR_GOT_PAGE _ZL14StreakVertices/
//   _ZL15StreakIndexList. Karena itu sisi asli
//   di-seed/dibaca in-place base+vaddr (disimpan/
//   dipulihkan utuh per case) dan sisi rev dialihkan
//   lewat slot GOT-nya ke fabrikasi -- asimetri ini
//   dinyatakan eksplisit, bukan disamarkan.
// Perilaku di seberang sink (isi RwRenderStateSet/
// RwIm3D asli) dan badan helper bukan badan fungsi
// ini dan tidak diklaim.
//
// Fabrikasi per sisi: aStreaks 4x0x58+guard dan
// m_CurrentColours 0xE0 dialihkan lewat slot GOT
// kedua DSO ke storage fabrikasi (seed pola sama,
// hash+field di-oracle); StreakVertices/IndexList
// seperti di atas. Setup gagal eksplisit bila ekspor
// rev_ Render hilang atau slot GOT sink/global wajib
// hilang di salah satu DSO (nama polos + awalan rev_
// di sisi rev; StreakVertices/IndexList hanya wajib
// di sisi rev karena asli direct). Oracle log+state
// persis + model-check hadir/absen per skrip.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// satu skrip LittleTest pertama memutasi id slot
// berikutnya (slot aktif dimatikan, slot mati
// dihidupkan) + kanal warna sesudah fog terkemas --
// kedua disasm memuat ulang id per slot dan fog
// sudah lewat, jadi mutasi ini teramati sah. Perekam
// lain hanya mencatat argumen persis + return preset
// (return state bervariasi 0/-1/7 membuktikan
// diabaikan; transform preset ptr/null per segmen).
//
// Yang ditolak gelombang ini: tidak ada cluster lain
// diambil (satu simbol ini termurah jujur sesudah
// penilaian per sink di atas); sisa daftar hindari
// wave39-119 utuh (CCheat, NVEvent/AppEventHandler/
// RsEventHandler, RwIm2D/CFont render-print, jpeg
// controller/wrapper, deflate/trees, png_image,
// mpg123, OpenAL/OAL, NvAPKInit/Size/Close, RQ draw/
// texture-target-shader/rqInit/SwapBuffers, CdStream/
// CStreaming sebagai klaim, EmuRenderTarget/barstate/
// ImplShader/EmuShader/ES2Shader, InteriorShop/
// BreakObject/clouds/fluff, Rs*/skeleton, baintogl/
// basprigl, RQES2Texture/Shader sebagai klaim,
// CGlass/C3dMarkers/CMirrors, im3dpipe sebagai klaim,
// callback traversal Clump/Ped/Models, CustomBuilding
// renderer gate, RwRenderState sebagai klaim,
// OpenGLLights, CShadowCamera D1/D2,
// TextureDatabaseRuntime/Entry, PlantMgr/PostEffects/
// WaterLevel, CFileLoader, CAEAudioHardware sebagai
// klaim, p2core, MP3Bank, AEStream, ColStore/
// IplStore, Shopping, D0 deleting-dtor, CRope/CRopes,
// CCollision sisa, CAEPedSpeech, Interior_c/Group,
// CPlayerInfo, Fire/Projectile/Coronas/InteriorOffice,
// Main/Entity/Renderer/World, Roadsign/MobileMenu,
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
// FlowScreen::OnBack, CFileMgr::CloseFile gate,
// CAEStaticChannel::SetAudioBuffer, IsOnScreen,
// CGrassRenderer::FlushTriPlantBuffer gate,
// gate/skeleton/orkestrasi murni, dtor/ctor keluarga
// hindari, kantong wave92-119 tuntas per simbol
// diambil).
// Kandidat berikutnya: audit kantong berikutnya dari
// sisa 1.385 ala wave92/111/114/117-119 (saudara TU
// terlewat label blanket/subsystem ledger beda, sink
// hindari perekam murni); jangan paksa bila
// gate/orkestrasi murni. Simbol besar berikut tetap
// keluarga hindari: CCamera::CamControl 13048,
// NVEventJNIInit 8912, CCarCtrl::GenerateOneRandomCar
// 7656, CPlayerInfo::Process 7420,
// CCam::Process_FollowPed_SA 7152.
//
// Unchecked: mutasi perekam pada kanal warna di
// antara state 8/12/14 dan pemuatan kanal (kedua
// disasm yang dibaca memuat sesudah state 14, tapi
// build libdtrev penuh bisa menjadwal ulang -- tidak
// diskrip); penggantian pointer GOT aStreaks/
// m_CurrentColours di tengah loop (basis ditahan
// register kedua sisi, tidak diskrip); aliasing
// StreakVertices menimpa aStreaks/warna tidak diuji;
// slot GOT di libdtrev.so hasil build penuh + DSO
// terkunci 12527bfd belum teruji (setup gagal
// eksplisit bila hilang); dynamic-init libdtrev
// dineuter infra, storage rev di-seed fabrikasi
// per skrip jadi tidak bergantung padanya.
//
// Klaim file ini: 1 simbol, 1 case, `reversed`,
// dipanggil literal di body case-nya:
//   w120_motionblur_render
//     CMotionBlurStreaks::Render 0x6E5180
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline saat ditulis); verified
// tidak naik karena file ini ditulis. Integrator:
// regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang lulus
// menaikkan tepat simbol daftarnya.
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

namespace wave120 {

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
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const unsigned char*>(p) + off,
                sizeof v);
    return v;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<unsigned char*>(p) + off, &v, sizeof v);
}
std::string hashBytes(const unsigned char* p, size_t n) {
    uint64_t h = 1469598103934665603ull;
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return hex64(h);
}

constexpr size_t kStreakStride = 0x58;
struct Fixture {
    alignas(8) unsigned char streaks[4 * kStreakStride + 8];
    alignas(8) unsigned char colours[0xE0];
    alignas(8) unsigned char vertices[4 * 0x24];
    alignas(8) uint16_t indices[12];
};
alignas(8) Fixture g_fix[2];
int g_side = 0;
// Pointer vertex/indeks yang benar-benar dipakai tiap
// sisi: asli in-place base+vaddr, rev fabrikasi.
unsigned char* g_vtxPtr[2] = {nullptr, nullptr};
unsigned char* g_idxPtr[2] = {nullptr, nullptr};
unsigned char g_savedVtx[4 * 0x24];
unsigned char g_savedIdx[24];
bool g_savedOrig = false;

struct Preset {
    std::vector<int> stateRet;
    size_t stateRetI = 0;
    std::vector<int> transformPick; // 0=null, 1=ptr argumen
    size_t transformI = 0;
    int mutateMode = 0; // 1 = mutasi di LittleTest pertama
    bool mutated = false;
};
Preset g_pre;
int g_stateCount = 0;
int g_littleCount = 0;
int g_primCount = 0;
int g_endCount = 0;

void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(F.streaks, 0xA5, sizeof F.streaks);
    for (int i = 0; i < 4; ++i) {
        // Slot bawaan mati; skrip menghidupkan yang perlu.
        wr<uint64_t>(F.streaks + i * kStreakStride, 0x00, 0);
        F.streaks[i * kStreakStride + 0x54] = 0;
        F.streaks[i * kStreakStride + 0x55] = 0;
        F.streaks[i * kStreakStride + 0x56] = 0;
    }
    std::memset(F.colours, 0x5A, sizeof F.colours);
    wr<uint16_t>(F.colours, 0x28, 0x7777); // sky-top blue
    wr<uint16_t>(F.colours, 0x2A, 10);     // sky-bottom R
    wr<uint16_t>(F.colours, 0x2C, 20);     // sky-bottom G
    wr<uint16_t>(F.colours, 0x2E, 30);     // sky-bottom B
    wr<uint16_t>(F.colours, 0x30, 0x6666); // sun-core red
    unsigned char* vtx = g_vtxPtr[side];
    std::memset(vtx, 0xC3, 4 * 0x24);
    for (int i = 0; i < 4; ++i) {
        // normal/uv basi khas: helper tidak menulisnya.
        wr<float>(vtx, i * 0x24 + 0x0C, 100.0f + i);
        wr<float>(vtx, i * 0x24 + 0x10, 200.0f + i);
        wr<float>(vtx, i * 0x24 + 0x14, 300.0f + i);
        wr<float>(vtx, i * 0x24 + 0x1C, 0.25f * i);
        wr<float>(vtx, i * 0x24 + 0x20, 0.5f * i);
    }
    for (int i = 0; i < 12; ++i)
        wr<uint16_t>(g_idxPtr[side], i * 2, (uint16_t)(100 + i));
}
void seedStreak(int side, int slot, uint64_t id, uint8_t r,
                uint8_t g, uint8_t b, uint8_t a, uint8_t u0,
                uint8_t u1, uint8_t u2) {
    unsigned char* s = g_fix[side].streaks + slot * kStreakStride;
    wr<uint64_t>(s, 0x00, id);
    s[0x08] = r;
    s[0x09] = g;
    s[0x0A] = b;
    s[0x0B] = a;
    for (int i = 0; i < 3; ++i) {
        float base = (float)(slot * 100 + i * 10);
        wr<float>(s, 0x0C + i * 0x0C, base + 1.0f);
        wr<float>(s, 0x10 + i * 0x0C, base + 2.0f);
        wr<float>(s, 0x14 + i * 0x0C, base + 3.0f);
        wr<float>(s, 0x30 + i * 0x0C, base + 51.0f);
        wr<float>(s, 0x34 + i * 0x0C, base + 52.0f);
        wr<float>(s, 0x38 + i * 0x0C, base + 53.0f);
    }
    s[0x54] = u0;
    s[0x55] = u1;
    s[0x56] = u2;
    // s[0x57] padding tetap 0xA5 dari seedBase.
}
void seedColours(int side, uint16_t r, uint16_t g, uint16_t b) {
    wr<uint16_t>(g_fix[side].colours, 0x2A, r);
    wr<uint16_t>(g_fix[side].colours, 0x2C, g);
    wr<uint16_t>(g_fix[side].colours, 0x2E, b);
}
std::string tagPtr(const void* p) {
    if (!p) return "null";
    if (p == g_vtxPtr[g_side]) return "STREAKVTX";
    if (p == g_idxPtr[g_side]) return "STREAKIDX";
    return "BADPTR";
}
void dumpState() {
    Fixture& F = g_fix[g_side];
    std::string slots;
    for (int i = 0; i < 4; ++i) {
        const unsigned char* s = F.streaks + i * kStreakStride;
        if (i) slots += " ";
        slots += "[" + num(i) + " id=" +
                 hex64(rd<uint64_t>(s, 0x00)) + " col=" +
                 hex32(rd<uint32_t>(s, 0x08)) + " upd=" +
                 unum(s[0x54]) + "," + unum(s[0x55]) + "," +
                 unum(s[0x56]) + " pad=" + hex32(s[0x57]) + "]";
    }
    std::string idx;
    for (int i = 0; i < 12; ++i) {
        if (i) idx += ",";
        idx += unum(rd<uint16_t>(g_idxPtr[g_side], i * 2));
    }
    out("state slots=" + slots + " colours=" +
        hex32(rd<uint16_t>(F.colours, 0x28)) + "/" +
        hex32(rd<uint16_t>(F.colours, 0x2A)) + "/" +
        hex32(rd<uint16_t>(F.colours, 0x2C)) + "/" +
        hex32(rd<uint16_t>(F.colours, 0x2E)) + "/" +
        hex32(rd<uint16_t>(F.colours, 0x30)) +
        " counts state=" + num(g_stateCount) +
        " little=" + num(g_littleCount) +
        " prim=" + num(g_primCount) + " end=" + num(g_endCount) +
        " idx=[" + idx + "]" +
        " hashStreaks=" + hashBytes(F.streaks, sizeof F.streaks) +
        " hashColours=" + hashBytes(F.colours, sizeof F.colours) +
        " hashVtx=" + hashBytes(g_vtxPtr[g_side], 4 * 0x24));
    for (int i = 0; i < 4; ++i) {
        const unsigned char* v = g_vtxPtr[g_side] + i * 0x24;
        out("vtx" + num(i) + " pos=" +
            hex32(rd<uint32_t>(v, 0x00)) + "," +
            hex32(rd<uint32_t>(v, 0x04)) + "," +
            hex32(rd<uint32_t>(v, 0x08)) + " normal=" +
            hex32(rd<uint32_t>(v, 0x0C)) + "," +
            hex32(rd<uint32_t>(v, 0x10)) + "," +
            hex32(rd<uint32_t>(v, 0x14)) + " colour=" +
            hex32(rd<uint32_t>(v, 0x18)) + " uv=" +
            hex32(rd<uint32_t>(v, 0x1C)) + "," +
            hex32(rd<uint32_t>(v, 0x20)));
    }
}

// ---------------------------------------------------------- perekam
int32_t rec_RwRenderStateSet(int32_t state, void* value) {
    ++g_stateCount;
    int32_t ret = 0;
    std::string mark;
    if (!g_pre.stateRet.empty()) {
        if (g_pre.stateRetI < g_pre.stateRet.size())
            ret = g_pre.stateRet[g_pre.stateRetI++];
        else
            mark = ":EMPTY";
    }
    out("RwRenderStateSet[sink](state=" + num(state) +
        ",value=" + hex64((uint64_t)(uintptr_t)value) + ")->" +
        num(ret) + mark);
    return ret;
}
void rec_LittleTest() {
    ++g_littleCount;
    out("LittleTest[sink]()");
    if (g_pre.mutateMode == 1 && !g_pre.mutated) {
        g_pre.mutated = true;
        Fixture& F = g_fix[g_side];
        // Mutasi perekam eksplisit: matikan slot1 yang
        // aktif, hidupkan slot2 yang mati, ubah kanal
        // warna (fog sudah terkemas sebelum helper).
        wr<uint64_t>(F.streaks + 1 * kStreakStride, 0x00, 0);
        wr<uint64_t>(F.streaks + 2 * kStreakStride, 0x00, 0x2222);
        seedColours(g_side, 99, 98, 97);
        out("mutasi-perekam(id1=0,id2=2222,colours=99,98,97)");
    }
}
void* rec_RwIm3DTransform(void* vertices, uint32_t count,
                          void* matrix, uint32_t flags) {
    int pick = 1;
    std::string mark;
    if (!g_pre.transformPick.empty()) {
        if (g_pre.transformI < g_pre.transformPick.size())
            pick = g_pre.transformPick[g_pre.transformI++];
        else
            mark = ":EMPTY";
    }
    std::string cols;
    const unsigned char* v =
        static_cast<const unsigned char*>(vertices);
    for (int i = 0; i < 4; ++i) {
        if (i) cols += ",";
        cols += v ? hex32(rd<uint32_t>(v, i * 0x24 + 0x18))
                  : std::string("null");
    }
    out("RwIm3DTransform[sink](" + tagPtr(vertices) + "," +
        unum(count) + "," + tagPtr(matrix) + "," + unum(flags) +
        ",vtxcol=[" + cols + "],pos0=" +
        (v ? hex32(rd<uint32_t>(v, 0x00)) : std::string("null")) +
        ",pos3=" +
        (v ? hex32(rd<uint32_t>(v, 3 * 0x24)) : std::string("null")) +
        ")->" + (pick ? tagPtr(vertices) : std::string("null")) +
        mark);
    return pick ? vertices : nullptr;
}
int32_t rec_RwIm3DRenderIndexedPrimitive(int32_t type,
                                         const uint16_t* indices,
                                         int32_t count) {
    ++g_primCount;
    std::string idx;
    int32_t shown = count < 0 ? 0 : (count > 16 ? 16 : count);
    for (int32_t i = 0; i < shown; ++i) {
        if (i) idx += ",";
        idx += unum(indices[i]);
    }
    out("RwIm3DRenderIndexedPrimitive[sink](type=" + num(type) +
        "," + tagPtr(indices) + "=[" + idx + "]," + num(count) +
        ")->1");
    return 1;
}
int32_t rec_RwIm3DEnd() {
    ++g_endCount;
    out("RwIm3DEnd[sink]()->1");
    return 1;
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
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase) return 0;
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
struct OrigRestore {
    ~OrigRestore() {
        if (g_savedOrig && g_vtxPtr[0] && g_idxPtr[0]) {
            std::memcpy(g_vtxPtr[0], g_savedVtx, sizeof g_savedVtx);
            std::memcpy(g_idxPtr[0], g_savedIdx, sizeof g_savedIdx);
        }
        g_savedOrig = false;
    }
};

bool setup(dt::Ctx& c, Sides& s, void* fn[2]) {
    fn[0] = c.origFn("_ZN18CMotionBlurStreaks6RenderEv");
    fn[1] = c.revFn("_ZN18CMotionBlurStreaks6RenderEv");
    if (!fn[0] || !fn[1]) {
        c.check(false, "_ZN18CMotionBlurStreaks6RenderEv");
        return false;
    }
    uintptr_t base = dsoBase(fn[0]);
    c.check(base != 0, "w120 base DSO asli");
    if (!base) return false;
    // Asli: StreakVertices/IndexList direct, in-place.
    g_vtxPtr[0] = reinterpret_cast<unsigned char*>(base + 0xCFE38C);
    g_idxPtr[0] = reinterpret_cast<unsigned char*>(base + 0xCFE5B0);
    std::memcpy(g_savedVtx, g_vtxPtr[0], sizeof g_savedVtx);
    std::memcpy(g_savedIdx, g_idxPtr[0], sizeof g_savedIdx);
    g_savedOrig = true;
    g_vtxPtr[1] = g_fix[1].vertices;
    g_idxPtr[1] = reinterpret_cast<unsigned char*>(g_fix[1].indices);

    bool ok = true;
    auto patchName = [&](int side, const std::string& name,
                         void* value, bool& found) {
        for (void** slot : findGotSlots(fn[side], name.c_str())) {
            found = true;
            bool dup = false;
            for (auto& p : s.patches)
                if (p.slot == slot) dup = true;
            if (dup) continue;
            s.patches.emplace_back();
            if (!s.patches.back().apply(slot, value)) ok = false;
        }
    };
    auto patchBoth = [&](const char* name, void* value) {
        for (int side = 0; side < 2; ++side) {
            bool found = false;
            if (side) patchName(side, std::string("rev_") + name,
                                value, found);
            patchName(side, name, value, found);
            c.check(found, (std::string("w120 slot GOT ") +
                            (side ? "rev " : "orig ") + name)
                               .c_str());
            if (!found) ok = false;
        }
    };
    // Sink perekam murni kedua DSO.
    patchBoth("_Z16RwRenderStateSet13RwRenderStatePv",
              reinterpret_cast<void*>(&rec_RwRenderStateSet));
    patchBoth("_Z10LittleTestv",
              reinterpret_cast<void*>(&rec_LittleTest));
    patchBoth("_Z15RwIm3DTransformP18RxObjSpace3DVertexj"
              "P11RwMatrixTagj",
              reinterpret_cast<void*>(&rec_RwIm3DTransform));
    patchBoth("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveType"
              "Pti",
              reinterpret_cast<void*>(
                  &rec_RwIm3DRenderIndexedPrimitive));
    patchBoth("_Z9RwIm3DEndv",
              reinterpret_cast<void*>(&rec_RwIm3DEnd));
    // Global fabrikasi lewat GOT kedua DSO (nilai per
    // sisi, jadi patch per sisi terpisah).
    for (int side = 0; side < 2; ++side) {
        struct Global {
            const char* name;
            void* value;
        };
        const Global globals[] = {
            {"_ZN18CMotionBlurStreaks8aStreaksE",
             (void*)g_fix[side].streaks},
            {"_ZN10CTimeCycle16m_CurrentColoursE",
             (void*)g_fix[side].colours},
        };
        for (const Global& g : globals) {
            bool found = false;
            if (side) patchName(side, std::string("rev_") + g.name,
                                g.value, found);
            patchName(side, g.name, g.value, found);
            c.check(found, (std::string("w120 slot GOT data ") +
                            (side ? "rev " : "orig ") + g.name)
                               .c_str());
            if (!found) ok = false;
        }
    }
    // Rev saja: geometri streak lewat GOT ke fabrikasi.
    {
        struct Global {
            const char* name;
            void* value;
        };
        const Global globals[] = {
            {"_ZL14StreakVertices", (void*)g_fix[1].vertices},
            {"_ZL15StreakIndexList", (void*)g_fix[1].indices},
        };
        for (const Global& g : globals) {
            bool found = false;
            patchName(1, std::string("rev_") + g.name, g.value,
                      found);
            patchName(1, g.name, g.value, found);
            c.check(found, (std::string("w120 slot GOT data rev ") +
                            g.name)
                               .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w120 GOT patch sink+global motionblur-render");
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
        g_stateCount = g_littleCount = g_primCount = g_endCount = 0;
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

void runScripts(dt::Ctx& c, void* fn[2]) {
    using Fn = void (*)();
    auto call = [&](int side) {
        reinterpret_cast<Fn>(fn[side])();
        dumpState();
    };
    const std::string lazySeq =
        "RwRenderStateSet[sink](state=8,value=0000000000000000)"
        "->0\n"
        "RwRenderStateSet[sink](state=12,value=0000000000000001)"
        "->-1\n"
        "RwRenderStateSet[sink](state=14,value=0000000000000001)"
        "->7\n";

    // Tidak ada yang aktif: nol sink sama sekali,
    // bUpdated penuh tidak menggambar, state utuh,
    // panggilan kedua sama diamnya.
    script(c,
           {"counts state=0 little=0 prim=0 end=0",
            "colours=00007777/0000000a/00000014/0000001e/"
            "00006666",
            "idx=[100,101,102,103,104,105,106,107,108,109,110,"
            "111]"},
           {"RwRenderStateSet", "LittleTest", "RwIm3D", "BADPTR",
            ":EMPTY"},
           "w120 render tidak ada aktif nol sink",
           [&](int side) {
               for (int i = 0; i < 4; ++i)
                   seedStreak(side, i, 0, 10, 20, 30, 255, 1, 1, 1);
               call(side);
               out("panggil-kedua");
               call(side);
           });
    // Satu streak aktif slot2, dua segmen: urutan
    // malas persis, fog normal, alpha fade 85/56 lalu
    // 56/28, reset hanya 8/12, return sink diabaikan.
    script(c,
           {lazySeq,
            "RwRenderStateSet[sink](state=15,"
            "value=00000000ff0a141e)->0",
            "RwRenderStateSet[sink](state=10,"
            "value=0000000000000005)->-1",
            "RwRenderStateSet[sink](state=11,"
            "value=0000000000000006)->7",
            "RwRenderStateSet[sink](state=1,"
            "value=0000000000000000)->0\nLittleTest[sink]()",
            "vtxcol=[551e140a,551e140a,381e140a,381e140a]",
            "vtxcol=[381e140a,381e140a,1c1e140a,1c1e140a]",
            "RwIm3DRenderIndexedPrimitive[sink](type=3,"
            "STREAKIDX=[100,101,102,103,104,105,106,107,108,"
            "109,110,111],12)->1",
            "RwRenderStateSet[sink](state=8,"
            "value=0000000000000001)->-1",
            "RwRenderStateSet[sink](state=12,"
            "value=0000000000000000)->7",
            "counts state=9 little=2 prim=2 end=2"},
           {"BADPTR", ":EMPTY", "state=15,value=00000000ff0a141f"},
           "w120 render slot2 dua segmen malas reset",
           [&](int side) {
               g_pre.stateRet = {0, -1, 7, 0, -1, 7, 0, -1, 7};
               g_pre.transformPick = {1, 1};
               seedStreak(side, 0, 0, 1, 1, 1, 1, 1, 1, 1);
               seedStreak(side, 1, 0, 2, 2, 2, 2, 1, 1, 1);
               seedStreak(side, 2, 0xABC, 10, 20, 30, 255, 1, 1, 1);
               seedStreak(side, 3, 0, 4, 4, 4, 4, 1, 1, 1);
               call(side);
           });
    // Slot0+slot3 aktif, tengah mati: malas sekali,
    // fog spill uint16, transform null segmen pertama
    // (tanpa primitive/end), segmen1 saja slot3
    // bUpdated byte 2, alpha ganjil truncasi.
    script(c,
           {"RwRenderStateSet[sink](state=15,"
            "value=00000000ffbfff01)",
            "RwIm3DTransform[sink](STREAKVTX,4,null,1,"
            "vtxcol=[00030201,00030201,00030201,00030201]",
            ")->null",
            "vtxcol=[013264c8,013264c8,003264c8,003264c8]",
            "counts state=9 little=2 prim=1 end=1",
            "[3 id=8000000000000000", "upd=0,2,1"},
           {"BADPTR", ":EMPTY", "counts state=18"},
           "w120 render slot0 slot3 fog spill transform null",
           [&](int side) {
               g_pre.stateRet = {0, -1, 7, 0, -1, 7, 0, -1, 7};
               g_pre.transformPick = {0, 1};
               seedColours(side, 0x1234, 0xABCD, 0xFF01);
               seedStreak(side, 0, 1, 1, 2, 3, 0, 1, 1, 0);
               seedStreak(side, 1, 0, 9, 9, 9, 255, 1, 1, 1);
               seedStreak(side, 2, 0, 9, 9, 9, 255, 1, 1, 1);
               seedStreak(side, 3, 0x8000000000000000ull, 200, 100,
                          50, 7, 0, 2, 1);
               call(side);
           });
    // Aktif tapi tidak ada segmen: state tetap
    // dipasang+reset, helper jalan tanpa LittleTest.
    script(c,
           {"RwRenderStateSet[sink](state=15,"
            "value=00000000ff000000)",
            "counts state=9 little=0 prim=0 end=0"},
           {"LittleTest", "BADPTR", ":EMPTY"},
           "w120 render aktif tanpa segmen tetap state",
           [&](int side) {
               g_pre.stateRet = {0, -1, 7, 0, -1, 7, 0, -1, 7};
               seedColours(side, 0, 0, 0);
               seedStreak(side, 1, 9, 10, 20, 30, 255, 1, 0, 1);
               call(side);
           });
    // Mutasi perekam di helper pertama: id slot
    // berikutnya dimuat ulang (slot1 dilewati, slot2
    // yang baru hidup digambar), fog tidak dikemas
    // ulang walau kanal berubah.
    script(c,
           {"mutasi-perekam(id1=0,id2=2222,colours=99,98,97)",
            "RwRenderStateSet[sink](state=15,"
            "value=00000000ff0a141e)",
            "counts state=9 little=2 prim=2 end=2",
            "[1 id=0000000000000000", "[2 id=0000000000002222",
            "colours=00007777/00000063/00000062/00000061/"
            "00006666"},
           {"ff636261", "BADPTR", ":EMPTY", "counts state=18"},
           "w120 render mutasi perekam id berikutnya",
           [&](int side) {
               g_pre.stateRet = {0, -1, 7, 0, -1, 7, 0, -1, 7};
               g_pre.transformPick = {1, 1};
               g_pre.mutateMode = 1;
               seedStreak(side, 0, 0x1111, 10, 20, 30, 255, 1, 1,
                          0);
               seedStreak(side, 1, 0x3333, 40, 50, 60, 255, 1, 1,
                          1);
               seedStreak(side, 2, 0, 70, 80, 90, 255, 1, 1, 0);
               call(side);
           });
    // AnyRendered lokal per panggilan: aktif ->
    // mati (diam) -> aktif lagi dengan fog baru,
    // urutan malas dipasang ulang penuh.
    script(c,
           {"panggil-mati", "panggil-lagi",
            "RwRenderStateSet[sink](state=15,"
            "value=00000000ff010203)",
            "counts state=18 little=2 prim=2 end=2"},
           {"BADPTR", ":EMPTY"},
           "w120 render malas per panggilan bukan latch",
           [&](int side) {
               g_pre.stateRet = {0, -1, 7, 0, -1, 7, 0, -1, 7,
                                 0, -1, 7, 0, -1, 7, 0, -1, 7};
               g_pre.transformPick = {1, 1};
               seedStreak(side, 0, 5, 10, 20, 30, 255, 1, 1, 0);
               call(side);
               out("panggil-mati");
               wr<uint64_t>(g_fix[side].streaks, 0x00, 0);
               call(side);
               out("panggil-lagi");
               wr<uint64_t>(g_fix[side].streaks, 0x00, 5);
               seedColours(side, 1, 2, 3);
               call(side);
           });
}

} // namespace wave120

// ------------------------------------------------------------- case
DT_TEST(wave120, w120_motionblur_render,
        "_ZN18CMotionBlurStreaks6RenderEv") {
    using namespace wave120;
    OrigRestore restore;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn)) return;
    runScripts(c, fn);
}
