// Differential A/B wave 113: CSpecialFX::
// AddWeaponStreak 640 byte 0x6E46F8, kandidat yang
// ditunda wave112 karena static lokal CMatrix MatLTM
// ber-guard. 1 simbol, 1 badan, 1 case. HEAD af1add2
// (wave112), verified 12.636/18.265 (69,18%),
// cases 15.268; sesudah file ini cases 15.269 dan sisa
// belum-terklaim 1.396 baris/1.372 nama/899.496 byte
// -> 1.395/1.371/898.856 (audit wave112 dikurangi
// simbol ini; kantong dtor D1/D2 tuntas wave111-112,
// sisa D1/D2 non-deleting tetap 13 baris keluarga
// hindari).
//
// Bukti guard/static (TERAMATI disasm libGTASA.so
// ab39a4ce di samptest, alamat+ukuran sama ledger;
// hash terkunci 12527bfd BELUM TERBUKTI untuk rincian
// ini + kompilasi NDK clang -O2 TU rev
// source/game/Renderer/SpecialFX.cpp):
// - Asli: guard byte di 0xCFE618 dicek ldarb PALING
//   AWAL, sebelum FindPlayerPed/cek null/cek tipe.
//   Jalur init: __cxa_guard_acquire(0xCFE618); bila
//   nonzero, nol-kan MatLTM+0x40 (8 byte) dan +0x48
//   (4 byte) saja (ctor default CMatrix ter-inline),
//   __cxa_atexit(CMatrix D1 via slot GLOB_DAT
//   0x84C5D0, MatLTM 0xCFE5C8, __dso_handle),
//   __cxa_guard_release. MatLTM 0x50 byte tepat
//   sebelum guard (0xCFE5C8+0x50=0xCFE618).
// - Rev: static CMatrix MatLTM baris pertama badan,
//   simbol lokal unik _ZZN10CSpecialFX15AddWeapon
//   StreakEiE6MatLTM + guard _ZGVZ...E6MatLTM
//   (nm TU rev: bss+0x18/bss+0x68, selisih 0x50);
//   guard dicek sebelum FindPlayerPed, jalur init
//   __cxa_guard_acquire -> __cxa_atexit(CMatrix D1,
//   MatLTM, __dso_handle) -> __cxa_guard_release.
//   Satu beda dinyatakan: rev TIDAK menulis nol
//   +0x40/+0x48 di jalur init (ctor default trivial
//   atas bss nol ter-elide kompiler), asli menulis
//   eksplisit. Keadaan guard=0 dengan MatLTM berpola
//   tidak terjangkau program nyata (guard 0 berarti
//   belum pernah disentuh, bss nol), jadi skrip ini
//   HANYA men-seed guard=0 bersama MatLTM nol persis
//   keadaan awal kedua DSO, dan pola hanya bersama
//   guard=1 (keadaan sudah-init yang terjangkau).
//   Dengan seed jujur itu titik init tetap teramati:
//   registrasi atexit + guard byte 0->1 terjadi
//   walau ped null / tipe invalid, sebelum cek apa
//   pun; urutan init tidak diandalkan antar-skrip
//   karena guard+MatLTM di-reset eksplisit per sisi
//   per skrip (asli base+0xCFE5C8/0xCFE618 pola
//   wave26, rev revNamedFn rev__ZZ.../rev__ZGVZ...
//   yang ter-globalize sebagai lokal unik + ekspor
//   rev_*; setup gagal eksplisit bila hilang).
//   __cxa_atexit diganti perekam GOT kedua DSO
//   (registrasi wave26 bukan klaim) supaya reset
//   guard berulang tidak menumpuk dtor asli di exit
//   child; __cxa_guard_acquire/release jalan asli
//   libc kedua sisi, hanya byte0 guard yang
//   dibandingkan (byte lain internal libc++abi).
// - Helper CMatrix ctor(RwMatrix*,false)/operator=/
//   D1 tmp/operator* dan CMotionBlurStreaks::
//   RegisterStreak TIDAK diganti perekam dan TIDAK
//   diklaim (sudah verified gelombang lama: ctor
//   0x53731C, assign 0x5371B0, D1 0x537438,
//   operator* 0x53906C, RegisterStreak 0x6E4978).
//   Asli memanggil helper via PLT dan RegisterStreak
//   via bl DIRECT 0x6E4978 (slot JUMP_SLOT-nya ada
//   0x847E88 tetapi badan ini melewatinya, jadi
//   perekam GOT RegisterStreak di sisi asli mustahil
//   -- alasan sink wave112 dikoreksi di sini); rev
//   memanggil salinan rev_ helper+RegisterStreak
//   internal arsip. Keduanya jalan asli di atas
//   fabrikasi yang sama (pola helper wave110/112);
//   yang dibandingkan state di bawahnya: MatLTM
//   persis + aStreaks[4] asli base+0xCFA7C0 vs rev
//   rev__ZN18CMotionBlurStreaks8aStreaksE, di-seed/
//   reset per sisi, id dinormalisasi tag clump.
//   Divergensi helper menggagalkan case secara
//   konservatif, tidak menggelembungkan klaim.
// - Sink GOT yang diganti perekam kedua DSO:
//   FindPlayerPed _Z13FindPlayerPedi (x3, arg -1),
//   RwFrameGetLTM _Z13RwFrameGetLTMP7RwFrame,
//   __cxa_atexit, dan RwMatrixUpdate
//   _Z15RwMatrixUpdateP11RwMatrixTag di bawah
//   operator= helper (hanya bila MatLTM.m_pRwMat
//   ter-seed non-null; seberang sink tidak diklaim).
//   RwMatrixDestroy tidak dipanggil (tmp owner
//   false, dtor MatLTM hanya lewat atexit perekam).
//
// Alasan jujur badan (TERAMATI source+disasm kedua
// sisi): sesudah guard, FindPlayerPed(-1) pertama
// null -> kembali; panggilan kedua di-deref unchecked
// +0x650 (m_pWeaponClump) null -> kembali; panggilan
// ketiga di-deref unchecked +0x650 jadi weaponClump
// (ped/clump boleh berganti antar-panggilan, quirk
// diuji antrean perekam). Tipe selain 2/5/8 kembali
// tanpa menyentuh MatLTM/aStreaks. Tipe sah:
// RwFrameGetLTM(clump+0x08), tmp CMatrix(LTM,false),
// MatLTM=tmp (blok 0x40 termasuk pad disalin; pad
// tmp tak tertulis ctor dari RwMatrix -- lihat
// cabang unchecked), tmp di-destruct, from=MatLTM*
// (0.02,0.05,0.07), to=MatLTM*offset tipe
// (2: -0.054,0.0325,0.796; 5: 0.246,0.0325,0.796;
// 8: 0.096,-0.0175,1.096), RegisterStreak(clump,
// 100,100,100,255,from,to). Basis RwMatrix fabrikasi
// pangkat-dua/permutasi + pos diadik supaya from/to
// eksak FP tanpa bergantung kontraksi FMA helper.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// FindPlayerPed mode mutasi panggilan ketiga menukar
// clump pedA ke clumpB sebelum badan membaca +0x650;
// RwFrameGetLTM mode mutasi mengubah pos rwMat sebelum
// ctor tmp membacanya; RwMatrixUpdate mode mutasi
// mengotori rwMatAlt dan basis MatLTM (operator*
// sesudahnya membaca hasil mutasi). Perekam lain hanya
// mencatat argumen persis (pointer ditag fabrikasi) +
// snapshot. Model-check hadir+absen per skrip
// memastikan no-op bersama tidak lulus diam-diam
// (atexit/FindPlayerPed x1/x3/LTM/update/slot streak
// wajib hadir sesuai skrip).
//
// Cabang yang sengaja tidak dibandingkan: ped null
// pada panggilan kedua/ketiga (deref unchecked,
// crash kedua sisi), RwFrameGetLTM mengembalikan
// null (ctor tmp deref unchecked), byte guard selain
// byte0, lane pad MatLTM +0x0C/0x1C/0x2C/0x3C
// (pad tmp tak tertulis ctor asli, NSDMI rev
// menolkannya, operator= menyalin apa adanya --
// lane tak tertulis di-mask di dump), isi di
// seberang semua sink, dan
// keadaan guard=0+MatLTM berpola (tak terjangkau,
// di atas). Yang ditolak gelombang ini: tidak ada
// cluster baru dinilai; daftar hindari wave39-112
// utuh (CCheat, NVEvent/AppEventHandler/
// RsEventHandler, RwIm2D/CFont render-print, jpeg,
// deflate/trees, png_image, mpg123, OpenAL/OAL,
// NvAPKInit/Size/Close, RQ draw/texture-target-
// shader/rqInit/SwapBuffers, CdStream/CStreaming,
// EmuRenderTarget/barstate/ImplShader/EmuShader/
// ES2Shader, InteriorShop/BreakObject/clouds/fluff,
// Rs*/skeleton, baintogl/basprigl, RQES2Texture/
// Shader, CGlass/C3dMarkers/CMirrors, im3dpipe,
// callback traversal Clump/Ped/Models, CustomBuilding
// renderer gate, RwRenderState, OpenGLLights,
// CShadowCamera D1/D2, TextureDatabaseRuntime/Entry,
// PlantMgr/PostEffects/WaterLevel, CFileLoader,
// CAEAudioHardware, p2core, MP3Bank, AEStream,
// ColStore/IplStore, Shopping, D0 deleting-dtor,
// CRope/CRopes, CCollision sisa, CAEPedSpeech,
// Interior_c/Group, CPlayerInfo, Fire/Projectile/
// Coronas/InteriorOffice, Main/Entity/Renderer/World,
// Roadsign/MobileMenu, nested Init/Fx Init, loader
// Init_overlay, sisa besar CObject/CCarCtrl/CCamera/
// CCam/CVehicleModelInfo/Models/Vehicle/Audio/Radio,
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
// StalacAlloc/textureCompare, gate/skeleton kecil
// wave61-112, kantong wave92-112 tuntas). Kandidat
// berikutnya: audit kantong non-dtor berikutnya ala
// wave92/111 (ctor/getter/Init kecil/callback di
// balik blanket-avoid) cluster termurah penolakan
// gugur per simbol; jangan paksa bila gate.
//
// Klaim file ini: 1 simbol, 1 case, `reversed`,
// dipanggil literal di body case-nya:
//   w113_specialfx_addweaponstreak
//     CSpecialFX::AddWeaponStreak 0x6E46F8
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline saat ditulis); slot GOT
// sink di DSO terkunci 12527bfd dan di libdtrev.so
// serta ekspor rev_ MatLTM/guard/aStreaks belum
// terverifikasi (setup gagal eksplisit bila hilang);
// verified tidak naik karena file ini ditulis.
// Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang lulus
// menaikkan tepat simbol daftarnya.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <utility>
#include <vector>

namespace wave113 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
template <typename T> T rd(const void* p, size_t off) {
    T v;
    std::memcpy(&v, static_cast<const char*>(p) + off, sizeof v);
    return v;
}
template <typename T> void wr(void* p, size_t off, T v) {
    std::memcpy(static_cast<char*>(p) + off, &v, sizeof v);
}
std::string hex8(unsigned v) {
    char buf[8];
    std::snprintf(buf, sizeof buf, "%02x", v & 0xFFu);
    return buf;
}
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
uint64_t fnv(const unsigned char* p, size_t n, uint64_t h) {
    for (size_t i = 0; i < n; ++i) {
        h ^= p[i];
        h *= 1099511628211ull;
    }
    return h;
}

// Layout TERAMATI: ped m_pWeaponClump +0x650; clump
// frame +0x08; RwMatrix 0x40 (right/up/at/pos 4 float
// per baris); CMatrix 0x50 (blok float 0x40, m_pRwMat
// +0x40, m_owner uint32 +0x48); aStreaks 4 x 0x58
// (id +0, colour +8, aPosition1[3] +0x0C stride 0x0C,
// aPosition2[3] +0x30, bUpdated[3] +0x54, pad +0x57).
struct Fixture {
    alignas(16) unsigned char ped[3][0x660];
    alignas(16) unsigned char clump[3][0x40];
    alignas(16) unsigned char frame[3][0x40];
    alignas(16) unsigned char rwMat[0x40];
    alignas(16) unsigned char rwMatAlt[0x40];
};
Fixture g_fix[2];
int g_side = 0;
// State TU persisten per sisi (bukan fabrikasi test):
// [0] asli base+vaddr, [1] rev revNamedFn.
unsigned char* g_matLTM[2] = {nullptr, nullptr};
unsigned char* g_guard[2] = {nullptr, nullptr};
unsigned char* g_streaks[2] = {nullptr, nullptr};
void* g_matrixD1[2] = {nullptr, nullptr};

int g_counts[4] = {0}; // ped, ltm, atexit, rwUpdate
int g_pedQueue[3] = {0, 0, 0}; // -1 null, 0..2 ped
int g_pedCalls = 0;
bool g_mutPed3 = false;
bool g_mutLtm = false;
bool g_mutUpdate = false;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 3; ++i) {
        if (p == F.ped[i]) return "ped" + num(i);
        if (p == F.clump[i]) return "clump" + num(i);
        if (p == F.frame[i]) return "frame" + num(i);
    }
    if (p == F.rwMat) return "rwMat";
    if (p == F.rwMatAlt) return "rwMatAlt";
    if (p == g_matLTM[g_side]) return "MatLTM";
    if (p == g_guard[g_side]) return "guard";
    if (p == g_streaks[g_side]) return "aStreaks";
    if (p == g_matrixD1[g_side]) return "CMatrixD1";
    return "other";
}
std::string tagId(uint64_t id) {
    if (!id) return "0";
    Fixture& F = g_fix[g_side];
    for (int i = 0; i < 3; ++i)
        if (id == reinterpret_cast<uint64_t>(F.clump[i]))
            return "clump" + num(i);
    return "id" + hex64(id);
}

void resetRun() {
    g_out.clear();
    std::memset(g_counts, 0, sizeof g_counts);
    g_pedCalls = 0;
}

// ---------------------------------------------------------- recorders
void* rec_findPlayerPed(int id) {
    ++g_counts[0];
    int idx = g_pedCalls < 3 ? g_pedQueue[g_pedCalls] : -1;
    ++g_pedCalls;
    Fixture& F = g_fix[g_side];
    void* ret = idx < 0 ? nullptr : (void*)F.ped[idx];
    out("FindPlayerPed[sink](" + num(id) + ")->" + tagPtr(ret) +
        (g_mutPed3 && g_pedCalls == 3 ? ",mut" : ""));
    if (g_mutPed3 && g_pedCalls == 3)
        wr<void*>(F.ped[0], 0x650, (void*)F.clump[1]);
    return ret;
}
void* rec_rwFrameGetLTM(void* frame) {
    ++g_counts[1];
    Fixture& F = g_fix[g_side];
    out("RwFrameGetLTM[sink](" + tagPtr(frame) + ")->rwMat" +
        (g_mutLtm ? ",mut" : ""));
    if (g_mutLtm) {
        wr<float>(F.rwMat, 0x30, 100.5f);
        wr<float>(F.rwMat, 0x34, -200.25f);
        wr<float>(F.rwMat, 0x38, 300.125f);
    }
    return F.rwMat;
}
int rec_cxaAtexit(void (*fn)(void*), void* arg, void* dso) {
    ++g_counts[2];
    out("cxa_atexit[sink](fn=" + tagPtr((void*)fn) +
        ",arg=" + tagPtr(arg) +
        ",dso=" + (dso ? "nonnull" : "null") + ")");
    return 0;
}
void* rec_rwMatrixUpdate(void* m) {
    ++g_counts[3];
    Fixture& F = g_fix[g_side];
    out("RwMatrixUpdate[sink](" + tagPtr(m) +
        (g_mutUpdate ? ",mut" : "") + ")");
    if (g_mutUpdate) {
        F.rwMatAlt[0] = 0xEE;
        wr<float>(g_matLTM[g_side], 0x30, 7.5f);
    }
    return m;
}

// ------------------------------------------------------------- seeding
void seedRwMat(int side) {
    Fixture& F = g_fix[side];
    // right=(0,2,0) up=(0,0,4) at=(8,0,0) pos diadik;
    // pad/flags pola per baris.
    const float rows[4][4] = {
        {0.f, 2.f, 0.f, 11.f},
        {0.f, 0.f, 4.f, 22.f},
        {8.f, 0.f, 0.f, 33.f},
        {10.5f, -20.25f, 30.125f, 44.f},
    };
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c)
            wr<float>(F.rwMat, r * 16 + c * 4, rows[r][c]);
    for (int i = 0; i < 0x40; ++i)
        F.rwMatAlt[i] = (unsigned char)(0x90 + (i & 0xF));
}
// guard0: MatLTM nol persis bss (satu-satunya keadaan
// guard=0 yang terjangkau). guard1: pola penuh,
// m_pRwMat/owner sesuai argumen.
void seedMat(int side, int guardByte, bool attachAlt) {
    std::memset(g_guard[side], 0, 8);
    g_guard[side][0] = (unsigned char)guardByte;
    unsigned char* m = g_matLTM[side];
    if (!guardByte) {
        std::memset(m, 0, 0x50);
        return;
    }
    for (int i = 0; i < 0x50; ++i)
        m[i] = (unsigned char)(0xA0 + (i & 0x1F));
    wr<void*>(m, 0x40,
              attachAlt ? (void*)g_fix[side].rwMatAlt : nullptr);
    wr<uint32_t>(m, 0x48, 0xA5A5A5A5u);
}
void seedStreaks(int side) {
    unsigned char* s = g_streaks[side];
    for (int i = 0; i < 4 * 0x58; ++i)
        s[i] = (unsigned char)(0x40 + (i & 0x3F));
    for (int i = 0; i < 4; ++i) {
        wr<uint64_t>(s, i * 0x58, 0);
        s[i * 0x58 + 0x54] = 0x51;
        s[i * 0x58 + 0x55] = 0x52;
        s[i * 0x58 + 0x56] = 0x53;
    }
}
void setStreakId(int side, int slot, uint64_t id) {
    wr<uint64_t>(g_streaks[side], slot * 0x58, id);
}
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 0x660; ++j)
            F.ped[i][j] = (unsigned char)(0x10 + i);
        for (int j = 0; j < 0x40; ++j) {
            F.clump[i][j] = (unsigned char)(0x20 + i);
            F.frame[i][j] = (unsigned char)(0x30 + i);
        }
        wr<void*>(F.ped[i], 0x650, (void*)F.clump[i]);
        wr<void*>(F.clump[i], 0x08, (void*)F.frame[i]);
    }
    seedRwMat(side);
    seedMat(side, 1, false);
    seedStreaks(side);
    g_pedQueue[0] = g_pedQueue[1] = g_pedQueue[2] = 0;
    g_mutPed3 = false;
    g_mutLtm = false;
    g_mutUpdate = false;
}
void dumpCounts() {
    out("counts ped=" + num(g_counts[0]) +
        " ltm=" + num(g_counts[1]) +
        " atexit=" + num(g_counts[2]) +
        " rwUpdate=" + num(g_counts[3]));
}
void dumpState() {
    Fixture& F = g_fix[g_side];
    unsigned char* m = g_matLTM[g_side];
    std::string mat;
    for (int i = 0; i < 0x40; i += 4) {
        // Lane pad +0x0C/0x1C/0x2C/0x3C di-mask: ctor
        // tmp dari RwMatrix tidak menulisnya di asli
        // (komentar Matrix.cpp) sedangkan NSDMI rev
        // menolkannya; operator= menyalinnya apa adanya
        // jadi lane ini tak tertulis/tak dibandingkan.
        bool pad = (i & 0xF) == 0xC;
        mat += (i ? "," : "") +
               (pad ? std::string("pad")
                    : hex32(rd<uint32_t>(m, i)));
    }
    out("guard=" + hex8(g_guard[g_side][0]) +
        " MatLTM[" + mat + "] pRwMat=" +
        tagPtr(rd<void*>(m, 0x40)) +
        " owner=" + hex32(rd<uint32_t>(m, 0x48)) +
        " tail=" + hex8(m[0x4C]) + hex8(m[0x4D]) +
        hex8(m[0x4E]) + hex8(m[0x4F]));
    unsigned char* s = g_streaks[g_side];
    for (int i = 0; i < 4; ++i) {
        unsigned char* e = s + i * 0x58;
        std::string pos;
        for (int k = 0; k < 3; ++k)
            pos += (k ? "," : "") +
                   hex32(rd<uint32_t>(e, 0x0C + k * 4));
        pos += "|";
        for (int k = 0; k < 3; ++k)
            pos += (k ? "," : "") +
                   hex32(rd<uint32_t>(e, 0x30 + k * 4));
        uint64_t h = 1469598103934665603ull;
        h = fnv(e + 0x18, 0x18, h); // history pos1[1..2]
        h = fnv(e + 0x3C, 0x18, h); // history pos2[1..2]
        out("streak" + num(i) + " id=" +
            tagId(rd<uint64_t>(e, 0)) + " colour=" +
            hex8(e[8]) + hex8(e[9]) + hex8(e[10]) +
            hex8(e[11]) + " pos=" + pos + " upd=" +
            hex8(e[0x54]) + hex8(e[0x55]) + hex8(e[0x56]) +
            " pad=" + hex8(e[0x57]) +
            " histHash=" + hex64(h));
    }
    out("rwMatHash=" +
        hex64(fnv(F.rwMat, 0x40, 1469598103934665603ull)) +
        " rwMatAltHash=" +
        hex64(fnv(F.rwMatAlt, 0x40, 1469598103934665603ull)));
    dumpCounts();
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
                    reinterpret_cast<void**>(base + rel->r_offset));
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
    // State TU persisten disimpan/dipulihkan utuh.
    unsigned char savedMat[2][0x50];
    unsigned char savedGuard[2][8];
    unsigned char savedStreaks[2][4 * 0x58];
    bool saved = false;
    ~Sides() {
        for (auto& p : patches) p.restore();
        if (saved) {
            for (int i = 0; i < 2; ++i) {
                std::memcpy(g_matLTM[i], savedMat[i], 0x50);
                std::memcpy(g_guard[i], savedGuard[i], 8);
                std::memcpy(g_streaks[i], savedStreaks[i],
                            4 * 0x58);
            }
        }
    }
};

struct Sink {
    const char* name;
    void* fn;
};
const Sink kSinks[] = {
    {"_Z13FindPlayerPedi",
     reinterpret_cast<void*>(&rec_findPlayerPed)},
    {"_Z13RwFrameGetLTMP7RwFrame",
     reinterpret_cast<void*>(&rec_rwFrameGetLTM)},
    {"__cxa_atexit",
     reinterpret_cast<void*>(&rec_cxaAtexit)},
    {"_Z15RwMatrixUpdateP11RwMatrixTag",
     reinterpret_cast<void*>(&rec_rwMatrixUpdate)},
};
const char* const kClaim = "_ZN10CSpecialFX15AddWeaponStreakEi";

bool setup(dt::Ctx& c, Sides& s, void* fn[2]) {
    fn[0] = c.origFn(kClaim);
    fn[1] = c.revFn(kClaim);
    if (!fn[0] || !fn[1]) {
        c.check(false, kClaim);
        return false;
    }
    uintptr_t base = dsoBase(fn[0]);
    c.check(base != 0, "w113 base DSO asli");
    if (!base) return false;
    g_matLTM[0] =
        reinterpret_cast<unsigned char*>(base + 0xCFE5C8);
    g_guard[0] =
        reinterpret_cast<unsigned char*>(base + 0xCFE618);
    g_streaks[0] =
        reinterpret_cast<unsigned char*>(base + 0xCFA7C0);
    g_matLTM[1] = static_cast<unsigned char*>(c.revNamedFn(
        "rev__ZZN10CSpecialFX15AddWeaponStreakEiE6MatLTM"));
    g_guard[1] = static_cast<unsigned char*>(c.revNamedFn(
        "rev__ZGVZN10CSpecialFX15AddWeaponStreakEiE6MatLTM"));
    g_streaks[1] = static_cast<unsigned char*>(c.revNamedFn(
        "rev__ZN18CMotionBlurStreaks8aStreaksE"));
    g_matrixD1[0] = c.origFn("_ZN7CMatrixD1Ev");
    g_matrixD1[1] = c.revFn("_ZN7CMatrixD1Ev");
    bool ok = g_matLTM[1] && g_guard[1] && g_streaks[1] &&
              g_matrixD1[0] && g_matrixD1[1];
    c.check(ok, "w113 state rev MatLTM/guard/aStreaks + D1");
    if (!ok) return false;
    for (int i = 0; i < 2; ++i) {
        std::memcpy(s.savedMat[i], g_matLTM[i], 0x50);
        std::memcpy(s.savedGuard[i], g_guard[i], 8);
        std::memcpy(s.savedStreaks[i], g_streaks[i], 4 * 0x58);
    }
    s.saved = true;
    auto patchSlots = [&](int side, const std::string& name,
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
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : kSinks) {
            bool found = false;
            if (side)
                patchSlots(side, std::string("rev_") + sink.name,
                           sink.fn, found);
            patchSlots(side, sink.name, sink.fn, found);
            c.check(found,
                    (std::string("w113 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w113 GOT patch sink AddWeaponStreak");
    return ok;
}

template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent, const char* what,
            Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        resetRun();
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

} // namespace wave113

// ------------------------------------------------------------- cases
DT_TEST(wave113, w113_specialfx_addweaponstreak,
        "_ZN10CSpecialFX15AddWeaponStreakEi") {
    using namespace wave113;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn)) return;
    using Fn = void (*)(int);
    auto call = [&](int side, int type) {
        out("call AddWeaponStreak(" + num(type) + ")");
        reinterpret_cast<Fn>(fn[side])(type);
        dumpState();
    };
    auto resetCounts = [&]() {
        std::memset(g_counts, 0, sizeof g_counts);
        g_pedCalls = 0;
    };

    // Guard init sebelum cek ped: guard0 + ped null
    // tetap atexit + guard 0->1; panggilan kedua
    // (guard kini 1) tanpa atexit lagi.
    script(c,
           {"cxa_atexit[sink](fn=CMatrixD1,arg=MatLTM,"
            "dso=nonnull)",
            "FindPlayerPed[sink](-1)->null",
            "guard=01", "counts ped=1 ltm=0 atexit=1 "
            "rwUpdate=0",
            "counts ped=1 ltm=0 atexit=0 rwUpdate=0",
            "streak0 id=0"},
           {"RwFrameGetLTM[sink]", "RwMatrixUpdate[sink]"},
           "w113 guard init sebelum cek ped null",
           [&](int side) {
               seedMat(side, 0, false);
               g_pedQueue[0] = -1;
               call(side, 2);
               resetCounts();
               call(side, 2);
           });
    // Guard0 + tipe invalid, ped/clump sah: init jalan,
    // FindPlayerPed x3, MatLTM tetap nol, streak utuh.
    script(c,
           {"cxa_atexit[sink](fn=CMatrixD1,arg=MatLTM",
            "guard=01",
            "MatLTM[00000000,00000000",
            "counts ped=3 ltm=0 atexit=1 rwUpdate=0",
            "streak0 id=0"},
           {"RwFrameGetLTM[sink]"},
           "w113 guard init tipe invalid",
           [&](int side) {
               seedMat(side, 0, false);
               call(side, 3);
           });
    // Guard1 pola: ped null, clump null, tipe invalid
    // beruntun -- MatLTM pola + aStreaks utuh, tanpa
    // atexit/LTM.
    script(c,
           {"FindPlayerPed[sink](-1)->null",
            "counts ped=1 ltm=0 atexit=0 rwUpdate=0",
            "counts ped=2 ltm=0 atexit=0 rwUpdate=0",
            "counts ped=3 ltm=0 atexit=0 rwUpdate=0",
            "guard=01", "owner=a5a5a5a5", "streak0 id=0"},
           {"cxa_atexit[sink]", "RwFrameGetLTM[sink]",
            "RwMatrixUpdate[sink]"},
           "w113 guard1 null dan tipe invalid pola utuh",
           [&](int side) {
               g_pedQueue[0] = -1;
               call(side, 2);
               resetCounts();
               seedBase(side);
               wr<void*>(g_fix[side].ped[0], 0x650, nullptr);
               call(side, 5);
               for (int t : {0, 1, 3, 4, 6, 7, 9, -1,
                             INT32_MAX}) {
                   resetCounts();
                   seedBase(side);
                   call(side, t);
               }
           });
    // Tipe sah 2/5/8: LTM frame0, MatLTM terisi basis,
    // slot0 diklaim id clump0 colour 100,100,100,255.
    script(c,
           {"RwFrameGetLTM[sink](frame0)->rwMat",
            "counts ped=3 ltm=1 atexit=0 rwUpdate=0",
            "streak0 id=clump0 colour=646464ff",
            "upd=010000", "owner=a5a5a5a5",
            "pRwMat=null"},
           {"cxa_atexit[sink]", "RwMatrixUpdate[sink]",
            "streak1 id=clump0"},
           "w113 tipe 2 5 8 streak slot bebas pertama",
           [&](int side) {
               for (int t : {2, 5, 8}) {
                   resetCounts();
                   seedBase(side);
                   call(side, t);
               }
           });
    // Ped berganti antar-panggilan: kedua clump null
    // -> kembali; ketiga ped2 -> id/frame clump2.
    script(c,
           {"FindPlayerPed[sink](-1)->ped1",
            "counts ped=2 ltm=0 atexit=0 rwUpdate=0",
            "FindPlayerPed[sink](-1)->ped2",
            "RwFrameGetLTM[sink](frame2)->rwMat",
            "streak0 id=clump2 colour=646464ff",
            "counts ped=3 ltm=1 atexit=0 rwUpdate=0"},
           {"cxa_atexit[sink]"},
           "w113 ped berganti antar panggilan",
           [&](int side) {
               wr<void*>(g_fix[side].ped[1], 0x650, nullptr);
               g_pedQueue[0] = 0;
               g_pedQueue[1] = 1;
               g_pedQueue[2] = 0;
               call(side, 2);
               resetCounts();
               seedBase(side);
               g_pedQueue[0] = 0;
               g_pedQueue[1] = 0;
               g_pedQueue[2] = 2;
               call(side, 8);
           });
    // Slot aStreaks: id cocok slot2 diperbarui di
    // tempat (upd[1..2] pola tinggal), semua penuh
    // tanpa cocok dibuang, slot0 penuh slot1 bebas
    // diklaim (upd[1..2] dinolkan helper).
    script(c,
           {"streak2 id=clump0 colour=646464ff",
            "upd=015253",
            "streak0 id=id00000000deadbeef",
            "streak1 id=clump0 colour=646464ff",
            "upd=010000",
            "counts ped=3 ltm=1 atexit=0 rwUpdate=0"},
           {"cxa_atexit[sink]"},
           "w113 slot streak cocok penuh dan bebas",
           [&](int side) {
               setStreakId(side, 0, 0x1111111111111111ull);
               setStreakId(side, 2,
                           reinterpret_cast<uint64_t>(
                               g_fix[side].clump[0]));
               call(side, 5);
               resetCounts();
               seedBase(side);
               for (int i = 0; i < 4; ++i)
                   setStreakId(side, i, 0xDEADBEEFull + i);
               call(side, 2);
               resetCounts();
               seedBase(side);
               setStreakId(side, 0, 0xDEADBEEFull);
               call(side, 2);
           });
    // MatLTM.m_pRwMat terpasang: operator= helper
    // mendorong ke rwMatAlt + RwMatrixUpdate perekam;
    // mode mutasi update mengotori rwMatAlt + MatLTM
    // sebelum operator*.
    script(c,
           {"RwMatrixUpdate[sink](rwMatAlt)",
            "pRwMat=rwMatAlt", "owner=a5a5a5a5",
            "counts ped=3 ltm=1 atexit=0 rwUpdate=1",
            "RwMatrixUpdate[sink](rwMatAlt,mut)",
            "streak0 id=clump0 colour=646464ff"},
           {"cxa_atexit[sink]"},
           "w113 MatLTM terpasang update dan mutasi",
           [&](int side) {
               seedMat(side, 1, true);
               call(side, 2);
               resetCounts();
               seedBase(side);
               seedMat(side, 1, true);
               g_mutUpdate = true;
               call(side, 2);
           });
    // Mutasi perekam: FindPlayerPed ketiga menukar
    // clump ped0 -> clump1; RwFrameGetLTM mengubah pos
    // rwMat sebelum ctor tmp membacanya.
    script(c,
           {"FindPlayerPed[sink](-1)->ped0,mut",
            "RwFrameGetLTM[sink](frame1)->rwMat",
            "streak0 id=clump1 colour=646464ff",
            "RwFrameGetLTM[sink](frame0)->rwMat,mut",
            "streak0 id=clump0 colour=646464ff",
            "counts ped=3 ltm=1 atexit=0 rwUpdate=0"},
           {"cxa_atexit[sink]"},
           "w113 mutasi ped ketiga dan LTM",
           [&](int side) {
               g_mutPed3 = true;
               call(side, 2);
               resetCounts();
               seedBase(side);
               g_mutLtm = true;
               call(side, 5);
           });
    // Guard0 + tipe sah: init lalu streak penuh,
    // MatLTM dari nol terisi basis, owner 0.
    script(c,
           {"cxa_atexit[sink](fn=CMatrixD1,arg=MatLTM",
            "guard=01", "owner=00000000", "pRwMat=null",
            "RwFrameGetLTM[sink](frame0)->rwMat",
            "streak0 id=clump0 colour=646464ff",
            "counts ped=3 ltm=1 atexit=1 rwUpdate=0"},
           {"RwMatrixUpdate[sink]"},
           "w113 guard0 tipe sah streak penuh",
           [&](int side) {
               seedMat(side, 0, false);
               call(side, 8);
           });
}
