// Differential A/B wave 112: kantong dtor D2-only
// substantif yang terlewat blanket-avoid "dtor" --
// CPool<COctTree,COctTree> D2 96 byte 0x54790C +
// CStore<CPedModelInfo,278> D2 92 byte 0x45D144 +
// cBuoyancy D2 8 byte 0x693258 = 3 simbol, 196 byte
// baris ledger, 3 badan, 3 case. HEAD 6151bec
// (wave111), verified 12.636/18.265 (69,18%).
//
// Audit ulang (ledger + regex DT_TEST gen_includes.py +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.399 baris / 1.375 nama unik /
// 899.692 byte, semuanya `reversed`; sesudah file ini
// 1.396 / 1.372 / 899.496, cases 15.265 -> 15.268.
// Rekonsiliasi per subsystem sisa sebelum file ini:
// Core/Math 244/246.520, RenderWare 232/100.392,
// World/Streaming 213/143.292, Library/CRT
// 200/163.088, Audio 106/76.420, Platform/Input
// 104/76.380, Game/Other 102/12.924 (ketiga simbol
// file ini dari sini -> 99), Entity/Physics 36/16.216,
// Weapons 36/37.112, Models 32/6.980, Vehicle
// 31/9.564, Collision 22/9.672, Tasks 11/184, HUD/UI
// 9/196, Ped 8/336, FX 5/116, Events 5/20, Animation
// 3/280. Dtor seluruh sisa 116 baris/7.264 byte
// (100x D0 deleting, 6x D1, 10x D2; 41x 4-byte).
// Sesudah file ini dtor sisa 113 dan D1/D2
// non-deleting yang tersisa persis 13 baris keluarga
// hindari: CObject D1/D2 504, TextureDatabaseRuntime
// D1/D2 444, ES2Texture D2 288, OALBuffer D1/D2 128,
// ES2Shader D1/D2 124, EmuShader D1/D2 8, CShadowCamera
// D1/D2 4 -- kantong dtor D1/D2 di balik blanket-avoid
// tuntas per simbol sesudah gelombang ini.
//
// Kenapa kantong ini terlewat (pola wave111): penolakan
// blanket "dtor" pra-GOT-recorder. Alasan itu gugur per
// simbol oleh infra wave37-111: TERAMATI disasm +
// relokasi libGTASA.so ab39a4ce di samptest (alamat+
// ukuran sama ledger; hash terkunci 12527bfd BELUM
// TERBUKTI untuk rincian slot ini) -- ketiga badan
// hanya menyentuh self fabrikasi, satu global slot
// GLOB_DAT (vtable CPedModelInfo, khusus CStore), dan
// sink slot JUMP_SLOT (operator delete[] _ZdaPv untuk
// CPool; CColModel D1 + CColModel::operator delete
// untuk CStore; CMatrix D1 untuk cBuoyancy). Semua
// diganti perekam/storage fabrikasi per sisi pola
// wave108-111; tidak ada gate/skeleton/live-state.
// D0 deleting-dtor tidak ikut (daftar hindari; ketiga
// kelas ini memang hanya punya D2 di binary, tanpa
// D1/D0).
//
// Alasan jujur per badan (TERAMATI source + disasm):
// CPool self 0x20 (m_aStorage +0, m_aFlags +8,
// m_nSize +0x10, m_nFreeIndex +0x14, m_bOwnsArrays
// byte +0x18, m_bDealWithNoMemory +0x19): m_nSize < 1
// -> kembali tanpa menyentuh apa pun (quirk: pointer
// tak di-null-kan); selain itu bila byte owns != 0:
// operator delete[] m_aStorage lalu m_aFlags, masing-
// masing null-checked dan m_aFlags dibaca SESUDAH sink
// pertama, elemen tidak pernah di-destruct; ekor
// selalu (size >= 1) null-kan kedua pointer dan
// nol-kan size+freeIndex (satu store 8 byte +0x10),
// byte owns/deal + padding utuh. CStore self 0x8258
// (m_count +0 tak pernah dibaca, m_items +8, 278
// elemen stride 0x78): loop mundur 277..0, per elemen
// vptr = vtable CPedModelInfo+0x10 ditulis, lalu
// m_pHitColModel (+0x60) bila non-null di-delete via
// CColModel D1 + CColModel::operator delete, pointer
// hit tidak di-null-kan; byte elemen lain utuh
// (checksum oracle). cBuoyancy self 0xE0: tail-call
// CMatrix D1(self+0x10) saja, tidak membaca/menulis
// byte self lain (bahkan self null diteruskan sebagai
// 0x10 ke sink). Perilaku di seberang sink (isi
// operator delete[]/CColModel dtor+delete/CMatrix
// dtor asli) bukan badan ketiga dtor ini dan tidak
// diklaim.
//
// Satu pengecualian dinyatakan eksplisit: dtor elemen
// CPedModelInfo di-INLINE badan asli CStore (vptr
// store + delete hit persis di loop), sedangkan rev
// CStore memanggilnya sebagai helper CPedModelInfo D1
// (TERAMATI source/game/Core/StoreTemplate.cpp +
// kompilasi NDK clang -O2 TU rev: loop mundur stride
// 0x78 memanggil D1; badan D1/D2 rev sendiri hanya
// vptr store + delete hit yang sama, tanpa store
// vptr base). Helper itu TIDAK diganti perekam dan
// TIDAK diklaim di sini (sudah verified gelombang
// lama); ia jalan asli di kedua sisi (inline vs
// panggilan) di atas fabrikasi yang sama, dan hanya
// sink di bawahnya (CColModel D1/dl + global vtable)
// yang diganti perekam/storage. Divergensi helper
// akan menggagalkan case ini secara konservatif,
// bukan menggelembungkan klaim; setup gagal eksplisit
// bila slot sink/global wajib itu hilang di salah satu
// DSO (mis. rev meng-inline delete hit ke bentuk
// lain).
//
// Yang ditolak gelombang ini: CSpecialFX::
// AddWeaponStreak 640 0x6E46F8 dinilai per sink dan
// DITUNDA, bukan ditolak permanen -- FindPlayerPed x3
// + RwFrameGetLTM + CMotionBlurStreaks::
// RegisterStreak memang sink GOT, tetapi badan rev
// punya static lokal CMatrix MatLTM ber-guard
// (state TU persisten antar-skrip/antar-sisi, titik
// inisialisasi guard terhadap cek null ped/clump
// harus dibuktikan per disasm dulu) plus helper
// CMatrix ctor/dtor/assign/operator* inline-vs-call;
// cluster dtor ini lebih murah dan jujur sekarang.
// Sisa daftar hindari wave39-111 utuh (CCheat, NVEvent/
// AppEventHandler/RsEventHandler, RwIm2D/CFont
// render-print, jpeg, deflate/trees, png_image,
// mpg123, OpenAL/OAL, NvAPKInit/Size/Close, RQ draw/
// texture-target-shader/rqInit/SwapBuffers, CdStream/
// CStreaming sebagai klaim, EmuRenderTarget/barstate/
// ImplShader/EmuShader/ES2Shader, InteriorShop/
// BreakObject/clouds/fluff, Rs*/skeleton, baintogl/
// basprigl, RQES2Texture/Shader, CGlass/C3dMarkers/
// CMirrors, im3dpipe, callback traversal Clump/Ped/
// Models, CustomBuilding renderer gate, RwRenderState,
// OpenGLLights, CShadowCamera D1/D2,
// TextureDatabaseRuntime/Entry, PlantMgr/PostEffects/
// WaterLevel, CFileLoader, CAEAudioHardware, p2core,
// MP3Bank, AEStream, ColStore/IplStore, Shopping, D0
// deleting-dtor, CRope/CRopes, CCollision sisa,
// CAEPedSpeech, Interior_c/Group, CPlayerInfo, Fire/
// Projectile/Coronas/InteriorOffice, Main/Entity/
// Renderer/World, Roadsign/MobileMenu, nested Init/Fx
// Init, loader Init_overlay, sisa besar CObject/
// CCarCtrl/CCamera/CCam/CVehicleModelInfo/Models/
// Vehicle/Audio/Radio, LoadPathSplines, CWeapon/
// CShadows/CPhysical/CAEVehicleAudioEntity mahal,
// CopyObjectsCB, CMemoryMgr::InternalRealloc,
// CGridRef::Init, CPad::UpdatePads/Update,
// TexelToColor8888, SecuromStateDisplay, DoGameState,
// AND_SystemInitialize, CAEStreamingChannel,
// CAESoundManager::Service, nvGetSystemCapabilities,
// MenuScreen, CPlayerSkin, CAEStreamThread,
// TextureDatabaseEntry, CPlantColEntEntry, C3dMarker,
// DrawBorderAroundTexture/GetShadowRwTexture,
// StalacAlloc/textureCompare gate statik TU,
// gate/skeleton kecil wave61-111, kantong wave92-111
// yang sudah tuntas). Kandidat berikutnya:
// AddWeaponStreak per sink sesudah guard static lokal
// + helper CMatrix dibuktikan, atau audit kantong
// non-dtor berikutnya; jangan paksa bila gate.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// operator delete[] mode 1 (panggilan pertama)
// menukar m_aFlags+m_aStorage ke buffer alt, mengubah
// size/freeIndex/owns/deal, mengotori buffer storage
// (badan membaca m_aFlags sesudah sink, lalu men-null-
// kan kedua pointer + menolkan size/freeIndex apa pun
// mutasinya; owns/deal hasil mutasi tinggal); mode 2
// (panggilan kedua) mengotori padding pool. CColModel
// D1 mode mutasi (panggilan pertama) menukar hit
// elemen berikutnya, men-null-kan hit elemen 0 dan hit
// elemen berjalan (operator delete tetap menerima
// pointer yang sudah dimuat badan), mengotori vptr
// elemen yang belum dilewati (ditulis ulang loop) dan
// m_count. CColModel::operator delete mode mutasi
// menukar hit elemen berikutnya dan memasang hit baru
// di elemen yang belum dilewati. CMatrix D1 mode
// mutasi mengotori byte cBuoyancy (badan tak menulis
// ulang sesudah tail-call). Perekam lain hanya
// mencatat argumen persis (pointer ditag nama
// fabrikasinya) + snapshot field. Model-check
// hadir+absen per skrip memastikan kedua sisi yang
// sama-sama no-op tidak lulus diam-diam (delete[]/
// pasangan CColModel/vptr 278/CMatrix wajib hadir
// sesuai skrip). Cabang yang sengaja tidak
// dibandingkan: self null untuk CPool/CStore (deref
// unchecked), dan isi di seberang semua sink.
//
// Klaim file ini: 3 simbol, 3 case, semua `reversed`,
// dipanggil literal di body case-nya:
//   w112_pool_dtor_octtree
//     CPool<COctTree,COctTree> D2 0x54790C
//   w112_store_dtor_pedmodel
//     CStore<CPedModelInfo,278> D2 0x45D144
//   w112_buoyancy_dtor
//     cBuoyancy D2 0x693258
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline saat ditulis); slot GOT
// sink+global di DSO terkunci 12527bfd dan di
// libdtrev.so belum terverifikasi (setup gagal
// eksplisit bila slot wajib hilang, termasuk bila rev
// meng-inline helper elemen CStore ke bentuk sink
// lain); verified tidak naik karena file ini ditulis.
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

namespace wave112 {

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

// Layout TERAMATI header + disasm: CPool 0x20 (storage
// +0, flags +8, size +0x10, freeIndex +0x14, owns byte
// +0x18, deal byte +0x19); CStore 0x8258 (count +0,
// items +8, 278 elemen stride 0x78, vptr +0, hit
// +0x60); cBuoyancy 0xE0 (mat +0x10).
constexpr int kElems = 278;
constexpr size_t kStride = 0x78;
struct Fixture {
    alignas(16) unsigned char pool[0x20];
    alignas(16) unsigned char storage[64];
    alignas(16) unsigned char flags[64];
    alignas(16) unsigned char alt[64];
    alignas(16) unsigned char store[0x8258];
    alignas(16) unsigned char col[kElems][0x10];
    alignas(16) unsigned char colAlt[0x10];
    alignas(16) unsigned char vtable[0x80];
    alignas(16) unsigned char buoy[0xE0];
};
Fixture g_fix[2];
int g_side = 0;

int g_counts[4] = {0};
int g_deleteCalls = 0;
int g_mutDelete = 0; // 1 mutasi panggilan pertama,
                     // 2 kotori padding panggilan kedua
int g_colCalls = 0;
int g_mutColDtor = 0;
int g_mutColDelete = 0;
bool g_mutMatrix = false;

unsigned char* elemPtr(Fixture& F, int i) {
    return F.store + 8 + (size_t)i * kStride;
}

std::string tagPtr(const void* p) {
    if (!p) return "null";
    if (p == reinterpret_cast<const void*>(uintptr_t(0x10)))
        return "null+10";
    Fixture& F = g_fix[g_side];
    if (p == F.pool) return "pool";
    if (p == F.storage) return "storage";
    if (p == F.flags) return "flags";
    if (p == F.alt) return "alt";
    if (p == F.store) return "store";
    if (p == F.vtable) return "vtable";
    if (p == F.vtable + 0x10) return "vtable+10";
    if (p == F.colAlt) return "colAlt";
    if (p == F.buoy) return "buoy";
    if (p == F.buoy + 0x10) return "buoy.mat";
    const unsigned char* q =
        static_cast<const unsigned char*>(p);
    if (q >= F.col[0] && q < F.col[0] + sizeof F.col &&
        ((q - F.col[0]) % 0x10) == 0)
        return "col" + num((q - F.col[0]) / 0x10);
    if (q >= F.store + 8 &&
        q < F.store + 8 + (size_t)kElems * kStride &&
        ((q - (F.store + 8)) % kStride) == 0)
        return "elem" + num((q - (F.store + 8)) / (long long)kStride);
    return "other";
}

void resetRun() {
    g_out.clear();
    std::memset(g_counts, 0, sizeof g_counts);
    g_deleteCalls = 0;
    g_colCalls = 0;
}

// ---------------------------------------------------------- recorders
void rec_deleteArray(void* p) {
    ++g_counts[0];
    ++g_deleteCalls;
    Fixture& F = g_fix[g_side];
    out("operator delete[][sink](" + tagPtr(p) +
        ",size=" + num(rd<int32_t>(F.pool, 0x10)) +
        ",owns=" + hex8(F.pool[0x18]) +
        ",storage=" + tagPtr(rd<void*>(F.pool, 0)) +
        ",flags=" + tagPtr(rd<void*>(F.pool, 8)) +
        (g_mutDelete ? ",mut" + num(g_mutDelete) : "") + ")");
    if (g_mutDelete == 1 && g_deleteCalls == 1) {
        wr<void*>(F.pool, 0, (void*)F.alt);
        wr<void*>(F.pool, 8, (void*)F.alt);
        wr<int32_t>(F.pool, 0x10, 777);
        wr<int32_t>(F.pool, 0x14, 888);
        F.pool[0x18] = 0;
        F.pool[0x19] = 0x5A;
        F.storage[0] = 0xEE;
    } else if (g_mutDelete == 2 && g_deleteCalls == 2) {
        F.pool[0x1A] = 0x77;
        F.pool[0x1F] = 0x78;
    }
}
void rec_colDtor(void* p) {
    ++g_counts[1];
    ++g_colCalls;
    Fixture& F = g_fix[g_side];
    out("CColModel::D1[sink](" + tagPtr(p) +
        (g_mutColDtor && g_colCalls == 1 ? ",mut" : "") + ")");
    if (g_mutColDtor && g_colCalls == 1) {
        wr<void*>(elemPtr(F, 276), 0x60, (void*)F.colAlt);
        wr<void*>(elemPtr(F, 0), 0x60, nullptr);
        wr<void*>(elemPtr(F, 277), 0x60, nullptr);
        wr<void*>(elemPtr(F, 275), 0, (void*)F.vtable);
        wr<int32_t>(F.store, 0, 999);
    }
}
void rec_colDelete(void* p) {
    ++g_counts[2];
    Fixture& F = g_fix[g_side];
    out("CColModel::operator delete[sink](" + tagPtr(p) +
        (g_mutColDelete && g_counts[2] == 1 ? ",mut" : "") +
        ")");
    if (g_mutColDelete && g_counts[2] == 1) {
        wr<void*>(elemPtr(F, 100), 0x60, (void*)F.colAlt);
        wr<void*>(elemPtr(F, 99), 0x60, (void*)F.col[99]);
    }
}
void rec_matrixDtor(void* p) {
    ++g_counts[3];
    Fixture& F = g_fix[g_side];
    out("CMatrix::D1[sink](" + tagPtr(p) +
        (g_mutMatrix ? ",mutate" : "") + ")");
    if (g_mutMatrix) {
        F.buoy[0] = 0x11;
        F.buoy[0x10] = 0x22;
        F.buoy[0xDF] = 0x33;
    }
}

// ------------------------------------------------------------- seeding
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    g_mutDelete = 0;
    g_mutColDtor = 0;
    g_mutColDelete = 0;
    g_mutMatrix = false;
}
void seedPool(int side, int32_t size, unsigned owns,
              int storageKind, int flagsKind) {
    Fixture& F = g_fix[side];
    seedBase(side);
    for (int i = 0; i < 0x20; ++i)
        F.pool[i] = (unsigned char)(0xA0 + i);
    wr<void*>(F.pool, 0,
              storageKind ? (void*)F.storage : nullptr);
    wr<void*>(F.pool, 8, flagsKind ? (void*)F.flags : nullptr);
    wr<int32_t>(F.pool, 0x10, size);
    wr<int32_t>(F.pool, 0x14, 42);
    F.pool[0x18] = (unsigned char)owns;
    F.pool[0x19] = 0xA5;
    for (int i = 0; i < 64; ++i) {
        F.storage[i] = (unsigned char)(0xB0 + (i & 0xF));
        F.flags[i] = (unsigned char)(0xC0 + (i & 0xF));
        F.alt[i] = (unsigned char)(0xD0 + (i & 0xF));
    }
}
void seedStore(int side, int32_t count) {
    Fixture& F = g_fix[side];
    seedBase(side);
    for (size_t i = 0; i < sizeof F.store; ++i)
        F.store[i] = (unsigned char)(0x40 + (i & 0x3F));
    wr<int32_t>(F.store, 0, count);
    for (int i = 0; i < kElems; ++i) {
        wr<void*>(elemPtr(F, i), 0, (void*)F.alt);
        wr<void*>(elemPtr(F, i), 0x60, nullptr);
    }
}
void setHit(int side, int i) {
    Fixture& F = g_fix[side];
    wr<void*>(elemPtr(F, i), 0x60, (void*)F.col[i]);
}
void seedBuoy(int side, unsigned fill) {
    Fixture& F = g_fix[side];
    seedBase(side);
    for (int i = 0; i < 0xE0; ++i)
        F.buoy[i] = fill == 0x100
                        ? (unsigned char)(0x80 + (i & 0x1F))
                        : (unsigned char)fill;
}
void dumpCounts() {
    out("counts deleteArray=" + num(g_counts[0]) +
        " colDtor=" + num(g_counts[1]) +
        " colDelete=" + num(g_counts[2]) +
        " matrixDtor=" + num(g_counts[3]));
}
void dumpPool() {
    Fixture& F = g_fix[g_side];
    std::string bytes;
    for (int i = 0; i < 0x20; ++i) bytes += hex8(F.pool[i]);
    out("pool storage=" + tagPtr(rd<void*>(F.pool, 0)) +
        " flags=" + tagPtr(rd<void*>(F.pool, 8)) +
        " size=" + num(rd<int32_t>(F.pool, 0x10)) +
        " free=" + num(rd<int32_t>(F.pool, 0x14)) +
        " owns=" + hex8(F.pool[0x18]) +
        " deal=" + hex8(F.pool[0x19]) +
        " storage0=" + hex8(F.storage[0]) +
        " bytes=" + bytes);
    dumpCounts();
}
void dumpStore() {
    Fixture& F = g_fix[g_side];
    int vptrGood = 0, vptrOther = 0, firstOther = -1;
    int hits = 0;
    uint64_t h = 1469598103934665603ull;
    h = fnv(F.store, 8, h);
    for (int i = 0; i < kElems; ++i) {
        unsigned char* e = elemPtr(F, i);
        if (rd<void*>(e, 0) == (void*)(F.vtable + 0x10))
            ++vptrGood;
        else {
            ++vptrOther;
            if (firstOther < 0) firstOther = i;
        }
        if (rd<void*>(e, 0x60)) ++hits;
        h = fnv(e + 8, 0x58, h);
        h = fnv(e + 0x68, kStride - 0x68, h);
    }
    const int sel[] = {0, 1, 2, 99, 100, 275, 276, 277};
    std::string selHits;
    for (int i : sel)
        selHits += (selHits.empty() ? "" : ",") + num(i) + ":" +
                   tagPtr(rd<void*>(elemPtr(F, i), 0x60));
    out("store count=" + num(rd<int32_t>(F.store, 0)) +
        " vptrGood=" + num(vptrGood) +
        " vptrOther=" + num(vptrOther) +
        " firstOther=" + num(firstOther) +
        " hits=" + num(hits) + " selHits=" + selHits +
        " otherHash=" + hex64(h));
    dumpCounts();
}
void dumpBuoy() {
    Fixture& F = g_fix[g_side];
    out("buoy hash=" +
        hex64(fnv(F.buoy, 0xE0, 1469598103934665603ull)) +
        " b0=" + hex8(F.buoy[0]) +
        " b10=" + hex8(F.buoy[0x10]) +
        " b60=" + hex8(F.buoy[0x60]) +
        " bdf=" + hex8(F.buoy[0xDF]));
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
    ~Sides() { for (auto& p : patches) p.restore(); }
};

constexpr uint32_t kM_pool = 1u << 0;
constexpr uint32_t kM_store = 1u << 1;
constexpr uint32_t kM_buoy = 1u << 2;

struct Sink {
    const char* name;
    void* fn;
    uint32_t mask;
};
const Sink kSinks[] = {
    {"_ZdaPv", reinterpret_cast<void*>(&rec_deleteArray),
     kM_pool},
    {"_ZN9CColModelD1Ev",
     reinterpret_cast<void*>(&rec_colDtor), kM_store},
    {"_ZN9CColModeldlEPv",
     reinterpret_cast<void*>(&rec_colDelete), kM_store},
    {"_ZN7CMatrixD1Ev",
     reinterpret_cast<void*>(&rec_matrixDtor), kM_buoy},
};

struct Fns {
    void* fn[3][2];
};
const char* const kClaimNames[3] = {
    "_ZN5CPoolI8COctTreeS0_ED2Ev",
    "_ZN6CStoreI13CPedModelInfoLi278EED2Ev",
    "_ZN9cBuoyancyD2Ev",
};

bool setup(dt::Ctx& c, Sides& s, Fns& f, uint32_t want) {
    for (int i = 0; i < 3; ++i) {
        f.fn[i][0] = c.origFn(kClaimNames[i]);
        f.fn[i][1] = c.revFn(kClaimNames[i]);
        if (!f.fn[i][0] || !f.fn[i][1]) {
            c.check(false, kClaimNames[i]);
            return false;
        }
    }
    bool ok = true;
    auto patchSlots = [&](int side, const std::string& name,
                          void* value, bool& found) {
        void* anchor = f.fn[0][side];
        for (void** slot : findGotSlots(anchor, name.c_str())) {
            found = true;
            bool dup = false;
            for (auto& p : s.patches)
                if (p.slot == slot) dup = true;
            if (dup) continue;
            s.patches.emplace_back();
            if (!s.patches.back().apply(slot, value)) ok = false;
        }
    };
    auto patchName = [&](int side, const char* name, void* value,
                         bool& found) {
        if (side)
            patchSlots(side, std::string("rev_") + name, value,
                       found);
        patchSlots(side, name, value, found);
    };
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : kSinks) {
            if (!(sink.mask & want)) continue;
            bool found = false;
            patchName(side, sink.name, sink.fn, found);
            c.check(found,
                    (std::string("w112 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
        Fixture& F = g_fix[side];
        if (want & kM_store) {
            bool found = false;
            patchName(side, "_ZTV13CPedModelInfo",
                      (void*)F.vtable, found);
            c.check(found,
                    (std::string("w112 slot GOT data ") +
                     (side ? "rev " : "orig ") +
                     "_ZTV13CPedModelInfo")
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w112 GOT patch sink+global dtor template");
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

} // namespace wave112

// ------------------------------------------------------------- cases
DT_TEST(wave112, w112_pool_dtor_octtree,
        "_ZN5CPoolI8COctTreeS0_ED2Ev") {
    using namespace wave112;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_pool)) return;
    using Fn = void (*)(void*);
    auto call = [&](int side) {
        std::memset(g_counts, 0, sizeof g_counts);
        g_deleteCalls = 0;
        out("call pool D2");
        reinterpret_cast<Fn>(f.fn[0][side])(g_fix[side].pool);
        dumpPool();
    };
    script(c,
           {"call pool D2",
            "pool storage=storage flags=flags size=0 free=42",
            "size=-1 free=42", "size=-2147483648 free=42",
            "counts deleteArray=0"},
           {"operator delete[][sink]"},
           "w112 pool size di bawah satu tak disentuh",
           [&](int side) {
               seedPool(side, 0, 1, 1, 1);
               call(side);
               seedPool(side, -1, 1, 1, 1);
               call(side);
               seedPool(side, INT32_MIN, 1, 1, 1);
               call(side);
           });
    script(c,
           {"pool storage=null flags=null size=0 free=0 owns=00",
            "owns=02", "owns=80",
            "operator delete[][sink](storage",
            "operator delete[][sink](flags",
            "counts deleteArray=0", "counts deleteArray=2"},
           {},
           "w112 pool gerbang owns byte dan ekor nol",
           [&](int side) {
               seedPool(side, 1, 0, 1, 1);
               call(side);
               seedPool(side, 999, 2, 1, 1);
               call(side);
               seedPool(side, 2, 0x80, 1, 1);
               call(side);
           });
    script(c,
           {"operator delete[][sink](flags",
            "operator delete[][sink](storage",
            "counts deleteArray=1", "counts deleteArray=0",
            "pool storage=null flags=null size=0 free=0 owns=01"},
           {"operator delete[][sink](null"},
           "w112 pool pointer null per array",
           [&](int side) {
               seedPool(side, 3, 1, 0, 1);
               call(side);
               seedPool(side, 3, 1, 1, 0);
               call(side);
               seedPool(side, 3, 1, 0, 0);
               call(side);
           });
    script(c,
           {"operator delete[][sink](storage,size=5,owns=01,"
            "storage=storage,flags=flags,mut1)",
            "operator delete[][sink](alt,size=777,owns=00,"
            "storage=alt,flags=alt,mut1)",
            "pool storage=null flags=null size=0 free=0 "
            "owns=00 deal=5a storage0=ee",
            "counts deleteArray=2"},
           {},
           "w112 pool mutasi delete pertama dibaca ulang",
           [&](int side) {
               seedPool(side, 5, 1, 1, 1);
               g_mutDelete = 1;
               call(side);
               // Panggilan kedua mengotori padding saja.
               seedPool(side, 5, 1, 1, 1);
               g_mutDelete = 2;
               call(side);
           });
}

DT_TEST(wave112, w112_store_dtor_pedmodel,
        "_ZN6CStoreI13CPedModelInfoLi278EED2Ev") {
    using namespace wave112;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_store)) return;
    using Fn = void (*)(void*);
    auto call = [&](int side) {
        std::memset(g_counts, 0, sizeof g_counts);
        g_colCalls = 0;
        out("call store D2");
        reinterpret_cast<Fn>(f.fn[1][side])(g_fix[side].store);
        dumpStore();
    };
    script(c,
           {"call store D2",
            "store count=0 vptrGood=278 vptrOther=0",
            "store count=278 vptrGood=278",
            "store count=-5 vptrGood=278",
            "hits=0", "counts deleteArray=0 colDtor=0 "
            "colDelete=0"},
           {"CColModel::D1[sink]",
            "CColModel::operator delete[sink]"},
           "w112 store hit null count tak dibaca",
           [&](int side) {
               seedStore(side, 0);
               call(side);
               seedStore(side, 278);
               call(side);
               seedStore(side, -5);
               call(side);
           });
    script(c,
           {"CColModel::D1[sink](col277)",
            "CColModel::operator delete[sink](col277)",
            "CColModel::D1[sink](col276)",
            "CColModel::D1[sink](col100)",
            "CColModel::D1[sink](col2)",
            "CColModel::D1[sink](col1)",
            "CColModel::D1[sink](col0)",
            "hits=6",
            "selHits=0:col0,1:col1,2:col2,99:null,"
            "100:col100,275:null,276:col276,277:col277",
            "counts deleteArray=0 colDtor=6 colDelete=6"},
           {"CColModel::D1[sink](col275)",
            "CColModel::D1[sink](col99)"},
           "w112 store hit terpilih urutan mundur",
           [&](int side) {
               seedStore(side, 3);
               for (int i : {0, 1, 2, 100, 276, 277})
                   setHit(side, i);
               call(side);
           });
    script(c,
           {"CColModel::D1[sink](col277)",
            "CColModel::D1[sink](col0)",
            "hits=278", "vptrGood=278",
            "counts deleteArray=0 colDtor=278 colDelete=278"},
           {},
           "w112 store semua hit tepat sekali",
           [&](int side) {
               seedStore(side, 278);
               for (int i = 0; i < kElems; ++i) setHit(side, i);
               call(side);
           });
    script(c,
           {"CColModel::D1[sink](col277,mut)",
            "CColModel::operator delete[sink](col277)",
            "CColModel::D1[sink](colAlt)",
            "CColModel::D1[sink](col275)",
            "CColModel::D1[sink](col100)",
            "store count=999 vptrGood=278",
            "selHits=0:null,1:null,2:null,99:null,"
            "100:col100,275:col275,276:colAlt,277:null",
            "CColModel::operator delete[sink](col277,mut)",
            "CColModel::D1[sink](col99)"},
           {"CColModel::D1[sink](col276)",
            "CColModel::D1[sink](col0)"},
           "w112 store mutasi sink dibaca ulang per elemen",
           [&](int side) {
               seedStore(side, 278);
               for (int i : {0, 100, 275, 276, 277})
                   setHit(side, i);
               g_mutColDtor = 1;
               call(side);
               seedStore(side, 278);
               for (int i : {100, 277}) setHit(side, i);
               g_mutColDelete = 1;
               call(side);
           });
}

DT_TEST(wave112, w112_buoyancy_dtor, "_ZN9cBuoyancyD2Ev") {
    using namespace wave112;
    Sides sides;
    Fns f;
    if (!setup(c, sides, f, kM_buoy)) return;
    using Fn = void (*)(void*);
    auto call = [&](int side, bool nullSelf) {
        std::memset(g_counts, 0, sizeof g_counts);
        out(nullSelf ? "call buoy D2 null" : "call buoy D2");
        reinterpret_cast<Fn>(f.fn[2][side])(
            nullSelf ? nullptr : (void*)g_fix[side].buoy);
        dumpBuoy();
    };
    script(c,
           {"call buoy D2", "CMatrix::D1[sink](buoy.mat)",
            "call buoy D2 null", "CMatrix::D1[sink](null+10)",
            "counts deleteArray=0 colDtor=0 colDelete=0 "
            "matrixDtor=1"},
           {"operator delete[][sink]", "CColModel::D1[sink]"},
           "w112 buoyancy tail matrix saja pola utuh",
           [&](int side) {
               seedBuoy(side, 0x100);
               call(side, false);
               seedBuoy(side, 0);
               call(side, false);
               seedBuoy(side, 0xFF);
               call(side, false);
               seedBuoy(side, 0x100);
               call(side, true);
           });
    script(c,
           {"CMatrix::D1[sink](buoy.mat,mutate)",
            "b0=11 b10=22 b60=80 bdf=33",
            "counts deleteArray=0 colDtor=0 colDelete=0 "
            "matrixDtor=1"},
           {},
           "w112 buoyancy mutasi sink tinggal",
           [&](int side) {
               seedBuoy(side, 0x100);
               g_mutMatrix = true;
               call(side, false);
           });
}
