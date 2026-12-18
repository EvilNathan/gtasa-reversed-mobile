// Differential A/B batch3 kecil: slice eksklusif
// Collision+Tasks+HUD/UI+Ped+FX, HEAD 33c6557,
// verified 12.636/18.265, ADB offline saat file
// ditulis. Audit ledger + regex DT_TEST
// gen_includes.py (klaim qualified per baris):
// sisa pool slice ini tepat 14 baris `reversed`
// belum terklaim (Collision 5, Tasks 3, HUD/UI 2,
// Ped 2, FX 2; taksiran tugas +-5/4/3/2/2).
// File ini mengklaim 1 simbol, 1 case, `reversed`,
// tepat 1 baris ledger, belum terklaim regex,
// dipanggil literal (mangled+alamat ledger di
// body case-nya); alamat orig dicek base+alamat
// persis, log sink/state memuat tag klaim,
// model-check hadir/absen per skrip.
//
// Klaim (1): CCollision::SphereVsEntity
// 0x3A3934 (760 B), sudut register-sisa di bawah.
// Sudut direct-bl: callee direct-bl
// CalculateTrianglePlanes(CCollisionData*)
// 0x39C41C (terklaim batch2) + TestSphereTriangle
// 0x39CE4C (verified) jalan sungguhan kedua sisi;
// sink PLT/GOT di seberangnya direkam perekam GOT
// kedua DSO (GetLinkPtr/SetLinkPtr/
// CCollisionData::CalculateTrianglePlanes/
// RemoveTrianglePlanes; CrossProduct orig saja,
// rev inline, diam-menghitung sungguhan) +
// fabrikasi + seed global in-place (TheCamera,
// ms_colModelCache). Isi seberang sink tidak
// diklaim; gate/skeleton tidak diklaim: skrip
// utama menembus badan penuh (flags/IsExtra/
// Allocate+UpdateMatrix/Invert/GetColModel +
// loop sphere+box+triangle + Calculate), varian
// tepi hanya tambahan. Bukti disasm libGTASA.so
// ab39a4ce (hash terverifikasi sha256sum di
// samptest, baca-saja; alamat+ukuran sama
// ledger). Target terkunci docs 12527bfd
// berbeda: kesetaraan di target terkunci BELUM
// TERBUKTI.
//
// Register sisa (TERAMATI disasm ab39a4ce):
// badan orig tidak pernah membaca argumen sphere
// (x0 hilang), tidak memanggil operator*
// matriks-vektor, dan loop sphere/box memakai
// s0/s1 sisa sesudah PLT GetColModel: s0=t,
// s1=v; sphere lain hanya radiusnya dibaca, hit
// iff t^4+t^2+v^2 < (r+t^2)^2; box hit iff
// min.x<=2t^2, max.x>=2t^2, min.y<=4t^2,
// max.y>=2t^2, min.z<=4t^2, max.z>=2t^2 (urutan
// loop terbalik); sphere lokal di stack untuk
// triangle = 16 byte pertama matriks invers
// stack (right.xyz + right.w sebagai radius);
// jalur section (flag bit1) membaca record
// section s di modelSec-(s+1)*0x1c, hanya
// min.xyz<=2t^2 yang efektif (max dibandingkan
// ke dirinya sendiri), range tri first..last,
// argumen plane TestSphereTriangle = x3 sisa
// (tidak dibaca callee, TERAMATI). Rev
// menerapkan maksud terbaca (transform sphere,
// loop maju, tanpa jalur section).
// Kesetaraan A/B hanya diklaim pada domain
// terkendali berikut, dinyatakan eksplisit:
// perekam asm GetColModel (sink PLT terakhir
// sebelum loop) memasang s0=0, s1=v preset
// sebelum kembali ke kedua sisi; perekam Invert
// menulis matriks invers nol (orig out-param,
// rev sret; sphere lokal orig jadi pusat 0
// radius 0); perekam MatVec rev-saja
// (diam-mengemulasi) mengembalikan pusat lokal
// (0,0,0) dan radius argumen sphere = 0, jadi
// sphere lokal rev juga pusat 0 radius 0;
// pusat sphere lain berjarak tepat |v| dari
// origin dengan radius hingga (hit iff v^2<r^2
// kedua sisi, tepi r=|v| dan r negatif sama);
// box bebas termasuk NaN/tepi 0 (ambang 0
// kedua sisi); triangle bebas (callee verified
// atas sphere lokal yang sama); section hanya
// bila min.xyz<=0 atau triangle-nya memang
// miss, range section mencakup triangle yang
// diuji rev. Di luar domain itu orig UB dan
// divergen terbukti dari disasm (mis. radius
// sphere argumen bukan-nol, pusat sphere lain
// jaraknya bukan |v|, radius NaN: orig hit,
// rev miss; section min>0 dengan triangle hit:
// orig skip, rev hit) -- kesetaraan umum
// TIDAK diklaim; integrator menilai apakah
// domain terkendali ini cukup untuk verified.
//
// Asimetri perekam dinyatakan: MatVec rev saja
// diam, CMatrixD1 kedua sisi diam (orig sesudah
// Invert, rev di akhir; perekam no-op, tanpa
// efek fabrikasi), CrossProduct orig saja diam-
// menghitung, Invert orig out-param vs rev sret
// tag log sama. Urutan loop sphere/box/triangle
// orig terbalik vs rev maju tidak teramati
// selain hasil boolean (tanpa sink di loop).
//
// Yang TIDAK diklaim dari pool 14 (13):
// __cxx_global_array_dtor x4 (HUD 0x2329C4,
// 0x232C34; Ped 0x236B80, 0x237320; ditolak per
// simbol wave30: badan rev callable tidak ada,
// tetap ditolak), ditolak per simbol wave171 x5
// (SortOutCollisionAfterLoad 0x39C3DC,
// ClumpCollisionStreamRead 0x3A3C98,
// CCollisionPlugin::SetModelInfo 0x3A3DB4,
// CTempColModels::Shutdown 0x3A67A4, Fx_c::Init
// 0x433AB4; tetap ditolak), D0 trap divergen rev
// x4 dinilai ulang, TIDAK dipaksa (FxPrimBP_c
// 0x43EA70, CTaskSimple 0x5D74FC,
// CTaskComplexEnterCar 0x5FD8E8, CTaskSimpleGoTo
// 0x6316D8; orig keempatnya brk #1 TERAMATI
// disasm ab39a4ce, TU rev NDK android26 -O2
// mengemit D0 normal karena header kanonis
// non-pure). Perbaikan header kanonis dinilai
// jujur: membuatnya murni sesuai vtable orig
// menyentuh file bersama besar dan memecah host
// test yang mengkonstruksi kelas abstrak itu
// langsung (TaskAttack.h di-include 270 file
// source/tests dan CTaskSimple/CTaskSimpleGoTo
// dikonstruksi di test_task_simple.cpp/
// test_task_simple_go_to.cpp; EnterCar lewat
// header murni TaskComplex.h bertabrakan
// definisi CTask di TU PedGroupDefaultTask
// AllocatorSitInLeaderCar via TaskComplex
// Sequence.h dan dikonstruksi di
// test_task_complex_enter_car.cpp; FxPrimBP_c
// murni memecah TestPrimBP kosong terinstansiasi
// di test_fx_prim_bp.cpp). Perbaikan itu butuh
// dedupe header + edit test di luar slice ini,
// jadi tidak dilakukan dan keempat D0 tidak
// diklaim; tidak ada fix source gelombang ini.
//
// Perekam GOT: slot bernama sink di kedua DSO
// dipatch sesuai sisi wajibnya; setup gagal
// eksplisit bila fn orig bukan base+alamat
// ledger, callee direct-bl orig/rev hilang atau
// alamatnya beda, slot sink wajib hilang, slot
// fungsi orig tidak menunjuk target ledger sink,
// storage global rev hilang, slot data GOT yang
// ada tidak menunjuk storage yang di-seed, atau
// rentang global tumpang-tindih. Slot
// dipulihkan sesudah case. Global di-seed
// in-place (orig base+alamat, rev rev_<nama>),
// nilai lama disimpan dan dipulihkan utuh.
// Flag reentransi g_inClaim disimpan/dipulihkan
// di invokeClaim (pelajaran wave167-171).
// Mutasi eksplisit sekali per skrip di sink
// terlog pertama: mode1 mutasi fabrikasi
// (mempertahankan domain), mode2 reentransi
// klaim yang sama argumen sama, mode3 mutasi
// preset IsExtra panggilan kedua. Hasil sink
// ditangkap sebelum mutasi. Oracle log+state
// (hitungan sink per tag + hash ternormalisasi
// obj/aux/global) persis + model-check
// hadir/absen per skrip.
//
// Unchecked: isi seberang sink, sink memutasi
// slot GOT itu sendiri, alias fabrikasi/global
// satu sama lain (fabrikasi terpisah, global
// dicek tidak tumpang-tindih), reentransi lintas
// klaim, jadwal reload lain tidak diskrip,
// dynamic-init libdtrev dineuter infra
// (fabrikasi di-seed per skrip), domain di luar
// domain terkendali di atas.
//
// BELUM TERBUKTI: file ini belum dijalankan di
// perangkat (ADB offline); verified tidak naik
// karena file ini ditulis. Integrator: regen
// cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang
// lulus menaikkan tepat simbol daftarnya,
// dengan catatan domain terkendali di atas.

#define _GNU_SOURCE 1
#include "../framework.h"

#include <cmath>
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

// Register sisa: preset s1 yang dipasang perekam
// asm GetColModel sesudah impl C++ kembali.
extern "C" float batch3_small_regV = 2.0f;
extern "C" void* batch3_small_getColModelImpl(void* a);
extern "C" void* batch3_small_getColModelAsm(void* a);
__asm__(
    ".text\n"
    ".globl batch3_small_getColModelAsm\n"
    ".type batch3_small_getColModelAsm, %function\n"
    "batch3_small_getColModelAsm:\n"
    "stp x29, x30, [sp, #-16]!\n"
    "mov x29, sp\n"
    "bl batch3_small_getColModelImpl\n"
    "adrp x9, batch3_small_regV\n"
    "ldr s1, [x9, #:lo12:batch3_small_regV]\n"
    "fmov s0, wzr\n"
    "ldp x29, x30, [sp], #16\n"
    "ret\n"
    ".size batch3_small_getColModelAsm, "
    ".-batch3_small_getColModelAsm\n");

namespace batch3_small {

constexpr size_t kObjSize = 0x400;
constexpr size_t kAuxSize = 0x1000;
constexpr int kNumAux = 10;
const char* kMangled =
    "_ZN10CCollision14SphereVsEntityEP10CColSphereP7CEntity";
constexpr uint32_t kAddr = 0x3A3934;

std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string fbits(float f) {
    uint32_t v;
    std::memcpy(&v, &f, 4);
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", v);
    return buf;
}

alignas(8) static unsigned char g_obj[2][kObjSize];
alignas(8) static unsigned char g_aux[2][kNumAux][kAuxSize];
int g_side = 0;
void* g_claimFn[2] = {};
uintptr_t g_origBase = 0;
uintptr_t g_revBase = 0;
uintptr_t g_stackMark = 0;
bool g_inClaim = false;
bool g_inRecorder = false;
int g_depth = 0;

struct GlobalSlot {
    const char* label;
    const char* origName;
    uint32_t origAddr;
    size_t size;
    size_t hashSize;
    void* storage[2] = {};
    std::vector<unsigned char> saved[2];
};
std::vector<GlobalSlot> g_globals;

struct Preset {
    int mutateMode = 0;
    bool mutated = false;
    int boolSeq[8] = {};
    int boolIdx = 0;
    float regV = 2.0f;
};
Preset g_pre;
int g_sinkTotal = 0;

enum SinkTag {
    kTagIsExtra, kTagAllocMat, kTagUpdateMat,
    kTagGetColModel, kTagInvert, kTagMatVec,
    kTagMatrixDtor, kTagGetLink, kTagSetLink,
    kTagDataCalcPlanes, kTagDataRemovePlanes,
    kTagCross, kNumTags
};
const char* kTagName[kNumTags] = {
    "isExtraEntitySink", "allocateMatrixSink",
    "updateMatrixSink", "getColModelSink",
    "invertSink", "matrixVecSink", "matrixDtorSink",
    "getLinkPtrSink", "setLinkPtrSink",
    "dataCalculatePlanesSink",
    "dataRemovePlanesSink", "crossProductSink"};
int g_tagCount[kNumTags] = {};

void fillPattern(unsigned char* p, size_t n, int seed) {
    for (size_t j = 0; j < n; ++j)
        p[j] = (unsigned char)((j * 17 + seed * 41 + 9) & 0xFF);
}
template <typename T> T& fieldAt(unsigned char* base, size_t off) {
    return *reinterpret_cast<T*>(base + off);
}
template <typename T> T& fieldAt(void* base, size_t off) {
    return fieldAt<T>(reinterpret_cast<unsigned char*>(base), off);
}
unsigned char* aux(int i) { return g_aux[g_side][i]; }
unsigned char* objp() { return g_obj[g_side]; }
GlobalSlot* glob(const char* label) {
    for (auto& g : g_globals)
        if (std::strcmp(g.label, label) == 0) return &g;
    return nullptr;
}
unsigned char* globp(const char* label) {
    GlobalSlot* g = glob(label);
    return g ? reinterpret_cast<unsigned char*>(g->storage[g_side])
             : nullptr;
}
void setVec(unsigned char* p, size_t off, float x, float y, float z) {
    fieldAt<float>(p, off) = x;
    fieldAt<float>(p, off + 4) = y;
    fieldAt<float>(p, off + 8) = z;
}
void setIdentityMat(unsigned char* p, size_t off) {
    std::memset(p + off, 0, 0x50);
    fieldAt<float>(p, off) = 1.0f;
    fieldAt<float>(p, off + 0x14) = 1.0f;
    fieldAt<float>(p, off + 0x28) = 1.0f;
}

std::string ptrTag(const void* p) {
    if (!p) return "NULL";
    const unsigned char* q =
        reinterpret_cast<const unsigned char*>(p);
    if (q >= g_obj[g_side] && q < g_obj[g_side] + kObjSize)
        return "OBJ+" + num(q - g_obj[g_side]);
    for (int i = 0; i < kNumAux; ++i)
        if (q >= g_aux[g_side][i] &&
            q < g_aux[g_side][i] + kAuxSize)
            return "AUX" + num(i) + "+" +
                   num(q - g_aux[g_side][i]);
    for (auto& g : g_globals) {
        const unsigned char* s =
            reinterpret_cast<const unsigned char*>(g.storage[g_side]);
        if (s && q >= s && q < s + g.size)
            return std::string("GLOB:") + g.label + "+" +
                   num(q - s);
    }
    if (p == g_claimFn[g_side]) return "CLAIMFN";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (g_stackMark && v >= g_stackMark - 0x20000 &&
        v < g_stackMark + 0x2000)
        return "STACK";
    if ((g_origBase && v >= g_origBase &&
         v < g_origBase + 0x1000000) ||
        (g_revBase && v >= g_revBase &&
         v < g_revBase + 0x1000000))
        return "DSO";
    return "asing";
}

std::string normHash(const unsigned char* p, size_t n) {
    if (!p || n == 0) return "kosong";
    std::vector<unsigned char> buf(p, p + n);
    for (size_t off = 0; off + 8 <= n; off += 8) {
        uint64_t v;
        std::memcpy(&v, buf.data() + off, 8);
        std::string tag = ptrTag(reinterpret_cast<const void*>(
            static_cast<uintptr_t>(v)));
        if (tag != "asing" && tag != "NULL") {
            uint64_t h = 1469598103934665603ull;
            for (char ch : tag) {
                h ^= (unsigned char)ch;
                h *= 1099511628211ull;
            }
            std::memcpy(buf.data() + off, &h, 8);
        }
    }
    uint64_t h = 1469598103934665603ull;
    for (unsigned char b : buf) {
        h ^= b;
        h *= 1099511628211ull;
    }
    char tmp[24];
    std::snprintf(tmp, sizeof tmp, "%016llx",
                  (unsigned long long)h);
    return tmp;
}

std::string snap() {
    std::string s = "objHash=" + normHash(g_obj[g_side], kObjSize);
    for (int i = 0; i < kNumAux; ++i)
        s += ",auxHash" + num(i) + "=" +
             normHash(g_aux[g_side][i], kAuxSize);
    for (auto& g : g_globals)
        if (g.hashSize)
            s += std::string(",globHash:") + g.label + "=" +
                 normHash(reinterpret_cast<const unsigned char*>(
                              g.storage[g_side]),
                          g.hashSize);
    return s;
}
void dumpState() {
    std::string s = "state sinks=" + num(g_sinkTotal);
    for (int t = 0; t < kNumTags; ++t)
        if (g_tagCount[t])
            s += std::string(" ") + kTagName[t] + "=" +
                 num(g_tagCount[t]);
    out(s + " " + snap());
}

// ------------------------------------------------------------ seed
// aux0 entity, aux4 colModel, aux5 data, aux6 arrays,
// aux7 matrix, aux9 link (+0x100 free link).
void seedAll(int side) {
    g_side = side;
    fillPattern(g_obj[side], kObjSize, 3);
    for (int i = 0; i < kNumAux; ++i)
        fillPattern(g_aux[side][i], kAuxSize, 10 + i);
    // Sphere argumen: pusat bebas (orig mengabaikan,
    // MatVec rev diam mengembalikan 0), radius 0.
    setVec(objp(), 0, 9.0f, 9.0f, 9.0f);
    fieldAt<float>(objp(), 0xC) = 0.0f;
    // Entity.
    std::memset(aux(0), 0, 0x100);
    setVec(aux(0), 0x8, 1.0f, 2.0f, 3.0f);
    fieldAt<void*>(aux(0), 0x18) = aux(7);
    aux(0)[0x28] = 0x81;
    setIdentityMat(aux(7), 0);
    // ColModel -> data.
    std::memset(aux(4), 0, 0x100);
    setVec(aux(4), 0, -2, -2, -2);
    setVec(aux(4), 0xC, 2, 2, 2);
    fieldAt<void*>(aux(4), 0x30) = aux(5);
    std::memset(aux(5), 0, 0x100);
    fieldAt<int16_t>(aux(5), 0) = 3; // spheres
    fieldAt<int16_t>(aux(5), 2) = 2; // boxes
    fieldAt<int16_t>(aux(5), 4) = 2; // tris
    aux(5)[7] = 0;
    fieldAt<void*>(aux(5), 0x8) = aux(6);
    fieldAt<void*>(aux(5), 0x10) = aux(6) + 0x200;
    fieldAt<void*>(aux(5), 0x20) = aux(6) + 0x400;
    fieldAt<void*>(aux(5), 0x28) = aux(6) + 0x600;
    fieldAt<void*>(aux(5), 0x30) = aux(6) + 0x800;
    fieldAt<void*>(aux(5), 0x50) = aux(6) + 0xA00;
    std::memset(aux(6), 0, 0xC00);
    // Spheres stride 0x14, pusat jarak |v|=2, miss.
    setVec(aux(6), 0x00, 2, 0, 0);
    fieldAt<float>(aux(6), 0x0C) = 1.0f;
    setVec(aux(6), 0x14, 0, 2, 0);
    fieldAt<float>(aux(6), 0x20) = 2.0f; // tepi
    setVec(aux(6), 0x28, 0, 0, 2);
    fieldAt<float>(aux(6), 0x34) = -1.0f;
    // Boxes stride 0x1C, miss x lalu miss y.
    setVec(aux(6) + 0x200, 0, 1, -1, -1);
    setVec(aux(6) + 0x200, 0xC, 2, 1, 1);
    setVec(aux(6) + 0x21C, 0, -1, 1, -1);
    setVec(aux(6) + 0x21C, 0xC, 1, 2, 1);
    // Verts: tri0 jauh, tri1 memuat origin.
    setVec(aux(6) + 0x400, 0x00, 5, 5, 5);
    setVec(aux(6) + 0x400, 0x0C, 6, 5, 5);
    setVec(aux(6) + 0x400, 0x18, 5, 6, 5);
    setVec(aux(6) + 0x400, 0x24, -1, -1, 0);
    setVec(aux(6) + 0x400, 0x30, 2, -1, 0);
    setVec(aux(6) + 0x400, 0x3C, -1, 2, 0);
    // Tris stride 0x10, planes stride 0x14.
    fieldAt<int32_t>(aux(6) + 0x600, 0) = 0;
    fieldAt<int32_t>(aux(6) + 0x600, 4) = 1;
    fieldAt<int32_t>(aux(6) + 0x600, 8) = 2;
    fieldAt<int32_t>(aux(6) + 0x610, 0) = 3;
    fieldAt<int32_t>(aux(6) + 0x610, 4) = 4;
    fieldAt<int32_t>(aux(6) + 0x610, 8) = 5;
    setVec(aux(6) + 0x800, 0, 0, 0, 1);
    setVec(aux(6) + 0x814, 0, 0, 0, 1);
    // modelSec: count di +0xA00, record section s di
    // modelSec-(s+1)*0x1C (orig), min<=0, range tri.
    fieldAt<int32_t>(aux(6) + 0xA00, 0) = 2;
    unsigned char* sec0 = aux(6) + 0xA00 - 0x1C;
    unsigned char* sec1 = aux(6) + 0xA00 - 0x38;
    setVec(sec0, 0, -1, -1, -1);
    setVec(sec0, 0xC, 1, 1, 1);
    fieldAt<int16_t>(sec0, 0x18) = 0;
    fieldAt<int16_t>(sec0, 0x1A) = 0;
    setVec(sec1, 0, -2, -2, -2);
    setVec(sec1, 0xC, 2, 2, 2);
    fieldAt<int16_t>(sec1, 0x18) = 1;
    fieldAt<int16_t>(sec1, 0x1A) = 1;
    // Link used aux9, free link aux9+0x100.
    std::memset(aux(9), 0, 0x200);
    fieldAt<void*>(aux(9), 0) = aux(5);
    // Global TheCamera pola, cache list well-formed:
    // used: first<->link<->last, free:
    // firstFree<->freeLink<->lastFree.
    if (globp("theCamera"))
        fillPattern(globp("theCamera"), 256, 77);
    if (globp("colModelCache")) {
        unsigned char* c = globp("colModelCache");
        std::memset(c, 0, 0x68);
        fieldAt<void*>(c, 0x10) = aux(9);       // first.next
        fieldAt<void*>(c, 0x20) = aux(9);       // last.prev
        fieldAt<void*>(c, 0x40) = aux(9) + 0x100;
        fieldAt<void*>(c, 0x50) = aux(9) + 0x100;
        fieldAt<void*>(c, 0x60) = aux(9) + 0x100;
        fieldAt<void*>(aux(9), 0x8) = c;
        fieldAt<void*>(aux(9), 0x10) = c + 0x18;
        fieldAt<void*>(aux(9) + 0x100, 0x8) = c + 0x30;
        fieldAt<void*>(aux(9) + 0x100, 0x10) = c + 0x48;
    }
}

void invokeClaim() {
    bool saved = g_inClaim;
    g_inClaim = true;
    ++g_depth;
    volatile char mark = 0;
    g_stackMark = reinterpret_cast<uintptr_t>(&mark);
    batch3_small_regV = g_pre.regV;
    using Fn = bool (*)(void*, void*);
    bool r = reinterpret_cast<Fn>(g_claimFn[g_side])(objp(), aux(0));
    --g_depth;
    g_inClaim = saved;
    bool wasRecorder = g_inRecorder;
    g_inRecorder = true;
    out(std::string("ret[") + kMangled + "]=" + (r ? "1" : "0") +
        " depth=" + num(g_depth + 1));
    g_inRecorder = wasRecorder;
}

// ---------------------------------------------------------- perekam
bool recActive() { return g_inClaim && !g_inRecorder; }

void doMutate(int mode) {
    g_pre.mutated = true;
    g_inRecorder = true;
    out("mutasi(mode=" + num(mode) + ")");
    g_inRecorder = false;
    switch (mode) {
    case 1:
        // Fabrikasi, domain dipertahankan: radius
        // sphere tetap hingga, box/tri bebas.
        fieldAt<float>(aux(6), 0x0C) = 0.5f;
        setVec(aux(6) + 0x200, 0, 3, -1, -1);
        setVec(aux(6) + 0x400, 0x24, -2, -1, 0);
        setVec(aux(0), 0x8, 4.0f, 5.0f, 6.0f);
        break;
    case 2:
        invokeClaim();
        g_inRecorder = true;
        out("reentransi-selesai");
        g_inRecorder = false;
        break;
    case 3:
        g_pre.boolSeq[1] ^= 1;
        break;
    default:
        break;
    }
    g_inRecorder = true;
}

struct Guard {
    bool saved;
    ~Guard() { g_inRecorder = saved; }
};

bool tagSilent(int tag) {
    return tag == kTagMatVec || tag == kTagMatrixDtor ||
           tag == kTagCross;
}

void* recImpl(int tag, void* a, void* b) {
    if (!recActive()) return nullptr;
    Guard guard{g_inRecorder};
    g_inRecorder = true;
    // Hasil preset ditangkap sebelum mutasi/efek.
    void* ret = nullptr;
    long long retNum = 0;
    bool hasRetNum = false;
    if (tag == kTagIsExtra) {
        retNum = g_pre.boolSeq[g_pre.boolIdx++ & 7];
        hasRetNum = true;
        ret = reinterpret_cast<void*>(
            static_cast<uintptr_t>(retNum));
    } else if (tag == kTagGetColModel) {
        ret = aux(4);
    } else if (tag == kTagGetLink) {
        ret = aux(9);
    }
    bool silent = tagSilent(tag);
    bool first = g_sinkTotal == 0;
    if (!silent) {
        ++g_sinkTotal;
        ++g_tagCount[tag];
    }
    // Efek perekam yang dinyatakan.
    if (tag == kTagAllocMat && a) {
        fieldAt<void*>(a, 0x18) = aux(7);
        setIdentityMat(aux(7), 0);
    } else if (tag == kTagUpdateMat && b) {
        setIdentityMat(reinterpret_cast<unsigned char*>(b), 0);
        if (a)
            setVec(reinterpret_cast<unsigned char*>(b), 0x30,
                   fieldAt<float>(a, 0), fieldAt<float>(a, 4),
                   fieldAt<float>(a, 8));
    }
    if (silent) return ret;
    std::string line = std::string(kTagName[tag]) +
                       "[sink](depth=" + num(g_depth) +
                       ",a=" + ptrTag(a);
    // b hanya untuk sink yang argumen keduanya
    // terdefinisi; register sisa lain tidak dilog.
    if (b && (tag == kTagIsExtra || tag == kTagUpdateMat ||
              tag == kTagSetLink))
        line += ",b=" + ptrTag(b);
    if (hasRetNum) line += ",ret=" + num(retNum);
    else if (tag == kTagGetColModel || tag == kTagGetLink)
        line += ",ret=" + ptrTag(ret);
    line += "," + snap() + ")";
    out(line);
    if (first && g_pre.mutateMode && !g_pre.mutated)
        doMutate(g_pre.mutateMode);
    return ret;
}

#define REC_FN(name, tag)                                              \
    void* rec_##name(void* a, void* b) {                              \
        return recImpl(tag, a, b);                                     \
    }
REC_FN(isExtra, kTagIsExtra)
REC_FN(allocMat, kTagAllocMat)
REC_FN(updateMat, kTagUpdateMat)
REC_FN(getLink, kTagGetLink)
REC_FN(setLink, kTagSetLink)
REC_FN(dataCalcPlanes, kTagDataCalcPlanes)
REC_FN(dataRemovePlanes, kTagDataRemovePlanes)
REC_FN(matrixDtor, kTagMatrixDtor)
#undef REC_FN

struct Vec3 { float x, y, z; };
struct Mat50 { unsigned char b[0x50]; };

Vec3 rec_matVec(const void* mat, const Vec3* v) {
    (void)mat; (void)v;
    // Diam-mengemulasi: pusat lokal (0,0,0), sama
    // dengan sphere lokal stack orig dari invers nol.
    return Vec3{0.0f, 0.0f, 0.0f};
}
Vec3 rec_cross(const Vec3* a, const Vec3* b) {
    if (!a || !b) return Vec3{0, 0, 0};
    return Vec3{a->y * b->z - a->z * b->y,
                a->z * b->x - a->x * b->z,
                a->x * b->y - a->y * b->x};
}
void rec_invertOrig(const void* in, void* outp) {
    if (!recActive()) return;
    Guard guard{g_inRecorder};
    g_inRecorder = true;
    if (outp) std::memset(outp, 0, 0x50);
    bool first = g_sinkTotal == 0;
    ++g_sinkTotal;
    ++g_tagCount[kTagInvert];
    out(std::string(kTagName[kTagInvert]) +
        "[sink](depth=" + num(g_depth) +
        ",in=" + ptrTag(in) + "," + snap() + ")");
    if (first && g_pre.mutateMode && !g_pre.mutated)
        doMutate(g_pre.mutateMode);
}
Mat50 rec_invertRev(const void* in) {
    Mat50 m;
    std::memset(m.b, 0, sizeof m.b);
    if (!recActive()) return m;
    Guard guard{g_inRecorder};
    g_inRecorder = true;
    bool first = g_sinkTotal == 0;
    ++g_sinkTotal;
    ++g_tagCount[kTagInvert];
    out(std::string(kTagName[kTagInvert]) +
        "[sink](depth=" + num(g_depth) +
        ",in=" + ptrTag(in) + "," + snap() + ")");
    if (first && g_pre.mutateMode && !g_pre.mutated)
        doMutate(g_pre.mutateMode);
    return m;
}

// ------------------------------------------------------------ GOT patch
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
        uintptr_t page = reinterpret_cast<uintptr_t>(slot) &
                         ~(uintptr_t)(ps - 1);
        if (mprotect(reinterpret_cast<void*>(page),
                     (size_t)ps + sizeof(void*),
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
struct SinkDef {
    int tag;
    const char* origName;
    uint32_t origAddr;
    void* rec;
    int sides; // 1 orig, 2 rev
};

bool setup(dt::Ctx& c, Sides& s) {
    g_claimFn[0] = c.origFn(kMangled);
    g_claimFn[1] = c.revFn(kMangled);
    if (!g_claimFn[0] || !g_claimFn[1]) {
        c.check(false, "batch3_small fn orig/rev");
        return false;
    }
    g_origBase = dsoBase(g_claimFn[0]);
    g_revBase = dsoBase(g_claimFn[1]);
    bool ok = g_origBase != 0 &&
              reinterpret_cast<uintptr_t>(g_claimFn[0]) ==
                  g_origBase + kAddr;
    c.check(ok, "batch3_small orig alamat ledger");
    if (!ok) return false;

    // Callee direct-bl: identitas diverifikasi, badan
    // jalan sungguhan kedua sisi.
    const std::pair<const char*, uint32_t> direct[] = {
        {"_ZN10CCollision23CalculateTrianglePlanesEP14CCollisionData",
         0x39C41C},
        {"_ZN10CCollision18TestSphereTriangleERK10CColSpherePK7CVectorRK12CColTriangleRK17CColTrianglePlane",
         0x39CE4C},
    };
    for (auto& d : direct) {
        void* o = c.origFn(d.first);
        void* r = c.revFn(d.first);
        if (!o || !r ||
            reinterpret_cast<uintptr_t>(o) != g_origBase + d.second)
            ok = false;
    }
    c.check(ok, "batch3_small callee direct-bl orig/rev");
    if (!ok) return false;

    g_globals.clear();
    g_globals.push_back(
        {"theCamera", "TheCamera", 0xBBA8D0, 256, 64, {}, {}});
    g_globals.push_back({"colModelCache",
                         "_ZN10CCollision16ms_colModelCacheE",
                         0x972EC0, 0x68, 0x68, {}, {}});
    for (auto& g : g_globals) {
        g.storage[0] =
            reinterpret_cast<void*>(g_origBase + g.origAddr);
        std::string revName = std::string("rev_") + g.origName;
        void* revStorage = c.revNamedFn(revName.c_str());
        if (!revStorage) ok = false;
        g.storage[1] = revStorage;
        for (void** slot : findGotSlots(g_claimFn[0], g.origName))
            if (*slot != reinterpret_cast<void*>(
                             g_origBase + g.origAddr))
                ok = false;
        for (const std::string& n :
             {revName, std::string(g.origName)}) {
            for (void** slot : findGotSlots(g_claimFn[1], n.c_str()))
                if (revStorage && *slot != revStorage) ok = false;
        }
        for (int side = 0; side < 2; ++side)
            if (g.storage[side])
                g.saved[side].assign(
                    reinterpret_cast<unsigned char*>(g.storage[side]),
                    reinterpret_cast<unsigned char*>(g.storage[side]) +
                        g.size);
    }
    for (int side = 0; side < 2 && ok; ++side)
        for (size_t i = 0; i < g_globals.size(); ++i)
            for (size_t j = i + 1; j < g_globals.size(); ++j) {
                uintptr_t a = reinterpret_cast<uintptr_t>(
                    g_globals[i].storage[side]);
                uintptr_t b = reinterpret_cast<uintptr_t>(
                    g_globals[j].storage[side]);
                if (a && b && a < b + g_globals[j].size &&
                    b < a + g_globals[i].size)
                    ok = false;
            }
    c.check(ok, "batch3_small global orig/rev + slot GOT data");
    if (!ok) return false;

    std::vector<SinkDef> sinks;
    auto addSink = [&](int tag, const char* orig, uint32_t addr,
                       void* rec, int sides = 3) {
        sinks.push_back({tag, orig, addr, rec, sides});
    };
#define SINK(tag, name, addr, rec)                                     \
    addSink(tag, name, addr, reinterpret_cast<void*>(&rec))
    SINK(kTagIsExtra, "_ZN7CCamera21IsExtraEntityToIgnoreEP7CEntity",
         0x4BF8B0, rec_isExtra);
    SINK(kTagAllocMat, "_ZN10CPlaceable14AllocateMatrixEv",
         0x4EBFD8, rec_allocMat);
    SINK(kTagUpdateMat,
         "_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix",
         0x4EBCA8, rec_updateMat);
    addSink(kTagGetColModel, "_ZN7CEntity11GetColModelEv",
            0x4CDCDC,
            reinterpret_cast<void*>(&batch3_small_getColModelAsm));
    addSink(kTagInvert, "_Z6InvertRK7CMatrixRS_", 0x538150,
            reinterpret_cast<void*>(&rec_invertOrig), 1);
    addSink(kTagInvert, "_Z6InvertRK7CMatrix", 0x5380B8,
            reinterpret_cast<void*>(&rec_invertRev), 2);
    addSink(kTagMatVec, "_ZmlRK7CMatrixRK7CVector", 0x53906C,
            reinterpret_cast<void*>(&rec_matVec), 2);
    SINK(kTagMatrixDtor, "_ZN7CMatrixD1Ev", 0x537438,
         rec_matrixDtor);
    SINK(kTagGetLink, "_ZN14CCollisionData10GetLinkPtrEv",
         0x3A4584, rec_getLink);
    SINK(kTagSetLink, "_ZN14CCollisionData10SetLinkPtrEP5CLinkIPS_E",
         0x3A4564, rec_setLink);
    SINK(kTagDataCalcPlanes,
         "_ZN14CCollisionData23CalculateTrianglePlanesEv",
         0x3A4424, rec_dataCalcPlanes);
    SINK(kTagDataRemovePlanes,
         "_ZN14CCollisionData20RemoveTrianglePlanesEv",
         0x3A4538, rec_dataRemovePlanes);
    addSink(kTagCross, "_Z12CrossProductRK7CVectorS1_", 0x538EC4,
            reinterpret_cast<void*>(&rec_cross), 1);
#undef SINK
    for (const SinkDef& sd : sinks) {
        int found[2] = {0, 0};
        if (sd.sides & 1) {
            for (void** slot : findGotSlots(g_claimFn[0], sd.origName)) {
                ++found[0];
                if (sd.origAddr &&
                    *slot != reinterpret_cast<void*>(g_origBase +
                                                    sd.origAddr))
                    ok = false;
                bool dup = false;
                for (auto& p : s.patches)
                    if (p.slot == slot) dup = true;
                if (dup) continue;
                s.patches.emplace_back();
                if (!s.patches.back().apply(slot, sd.rec)) ok = false;
            }
        }
        if (sd.sides & 2) {
            for (const std::string& n :
                 {std::string(sd.origName),
                  std::string("rev_") + sd.origName}) {
                for (void** slot :
                     findGotSlots(g_claimFn[1], n.c_str())) {
                    ++found[1];
                    bool dup = false;
                    for (auto& p : s.patches)
                        if (p.slot == slot) dup = true;
                    if (dup) continue;
                    s.patches.emplace_back();
                    if (!s.patches.back().apply(slot, sd.rec))
                        ok = false;
                }
            }
        }
        bool sidesOk = (!(sd.sides & 1) || found[0] >= 1) &&
                       (!(sd.sides & 2) || found[1] >= 1);
        if (!sidesOk) ok = false;
        c.check(sidesOk, (std::string("batch3_small slot GOT sink ") +
                          sd.origName)
                             .c_str());
    }
    c.check(ok, "batch3_small GOT patch");
    return ok;
}

void restoreGlobals() {
    for (auto& g : g_globals)
        for (int side = 0; side < 2; ++side)
            if (!g.saved[side].empty() && g.storage[side])
                std::memcpy(g.storage[side], g.saved[side].data(),
                            g.size);
}

template <typename Fn>
void script(dt::Ctx& c, const std::vector<std::string>& want,
            const std::vector<std::string>& absent,
            const char* what, Fn&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        g_side = side;
        g_out.clear();
        g_pre = Preset{};
        g_sinkTotal = 0;
        std::memset(g_tagCount, 0, sizeof g_tagCount);
        g_inClaim = false;
        g_inRecorder = false;
        g_depth = 0;
        seedAll(side);
        fn(side);
        logs[side] = g_out;
    }
    std::string tag = std::string(kMangled) + " " + what;
    if (logs[0] != logs[1]) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() &&
               logs[0][i] == logs[1][i])
            ++i;
        std::string msg =
            tag + " log beda @" + num((long long)i) + " orig=" +
            (i < logs[0].size() ? logs[0][i] : "<habis>") +
            " rev=" + (i < logs[1].size() ? logs[1][i] : "<habis>");
        c.check(false, msg.c_str());
        return;
    }
    std::string joined;
    for (const std::string& line : logs[0]) joined += line + "\n";
    for (const std::string& w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false, (tag + " model hilang: " + w).c_str());
            return;
        }
    }
    for (const std::string& w : absent) {
        if (joined.find(w) != std::string::npos) {
            c.check(false,
                    (tag + " model absen dilanggar: " + w).c_str());
            return;
        }
    }
    c.check(true, tag.c_str());
}

void runScripts(dt::Ctx& c) {
    auto invoke = [&](int side) {
        (void)side;
        invokeClaim();
        dumpState();
    };
    script(c,
           {"isExtraEntitySink", "invertSink", "getColModelSink",
            "getLinkPtrSink", "ret[", "]=1"},
           {"asing", "allocateMatrixSink"},
           "dasar sphere box tri hit dua kali",
           [&](int side) {
               invoke(side);
               invoke(side);
           });
    for (int mode : {1, 2, 3}) {
        script(c, {"mutasi(mode=" + num(mode) + ")"}, {"asing"},
               mode == 1 ? "mutasi fabrikasi"
                         : mode == 2 ? "reentransi"
                                     : "mutasi preset",
               [&](int side) {
                   g_pre.mutateMode = mode;
                   invoke(side);
                   invoke(side);
               });
    }
    script(c, {"ret[", "]=0"}, {"asing", "isExtraEntitySink"},
           "flags mati", [&](int side) {
               aux(0)[0x28] = 0;
               invoke(side);
           });
    script(c, {"isExtraEntitySink", "ret[", "]=0"},
           {"asing", "invertSink"}, "extra ignore",
           [&](int side) {
               g_pre.boolSeq[0] = 1;
               invoke(side);
           });
    script(c,
           {"allocateMatrixSink", "updateMatrixSink", "ret[",
            "]=1"},
           {"asing"}, "matrix null", [&](int side) {
               fieldAt<void*>(aux(0), 0x18) = nullptr;
               invoke(side);
           });
    script(c, {"getColModelSink", "ret[", "]=0"},
           {"asing", "getLinkPtrSink"}, "data null",
           [&](int side) {
               fieldAt<void*>(aux(4), 0x30) = nullptr;
               invoke(side);
           });
    script(c, {"ret[", "]=1"}, {"asing", "getLinkPtrSink"},
           "sphere hit", [&](int side) {
               fieldAt<float>(aux(6), 0x20) = 3.0f;
               invoke(side);
           });
    script(c, {"ret[", "]=0"}, {"asing"}, "register v nol",
           [&](int side) {
               g_pre.regV = 0.0f;
               setVec(aux(6), 0x00, 0, 0, 0);
               fieldAt<float>(aux(6), 0x0C) = 0.0f;
               setVec(aux(6), 0x14, 0, 0, 0);
               fieldAt<float>(aux(6), 0x20) = 0.0f;
               setVec(aux(6), 0x28, 0, 0, 0);
               fieldAt<float>(aux(6), 0x34) = -0.0f;
               setVec(aux(6) + 0x400, 0x24, 5, 5, 5);
               invoke(side);
           });
    script(c, {"ret[", "]=1"}, {"asing", "getLinkPtrSink"},
           "register v negatif sphere hit", [&](int side) {
               g_pre.regV = -2.0f;
               fieldAt<float>(aux(6), 0x34) = -3.0f;
               invoke(side);
           });
    script(c, {"ret[", "]=1"}, {"asing", "getLinkPtrSink"},
           "box hit tepi nol", [&](int side) {
               setVec(aux(6) + 0x21C, 0, 0, 0, 0);
               setVec(aux(6) + 0x21C, 0xC, 0, 0, 0);
               invoke(side);
           });
    script(c, {"ret[", "]=1"}, {"asing", "getLinkPtrSink"},
           "box NaN hit", [&](int side) {
               float nan = std::nanf("");
               setVec(aux(6) + 0x200, 0, nan, nan, nan);
               setVec(aux(6) + 0x200, 0xC, nan, nan, nan);
               invoke(side);
           });
    script(c, {"getLinkPtrSink", "ret[", "]=0"}, {"asing"},
           "semua miss", [&](int side) {
               setVec(aux(6) + 0x400, 0x24, 5, 5, 5);
               invoke(side);
           });
    script(c, {"invertSink", "getColModelSink", "ret[", "]=0"},
           {"asing", "getLinkPtrSink"}, "tri nol",
           [&](int side) {
               fieldAt<int16_t>(aux(5), 4) = 0;
               invoke(side);
           });
    script(c,
           {"dataCalculatePlanesSink", "setLinkPtrSink", "ret[",
            "]=1"},
           {"asing", "getLinkPtrSink"}, "plane null free link",
           [&](int side) {
               fieldAt<void*>(aux(5), 0x30) = nullptr;
               invoke(side);
           });
    script(c,
           {"dataRemovePlanesSink", "dataCalculatePlanesSink",
            "setLinkPtrSink", "ret[", "]=1"},
           {"asing", "getLinkPtrSink"},
           "plane null free kosong", [&](int side) {
               fieldAt<void*>(aux(5), 0x30) = nullptr;
               unsigned char* cache = globp("colModelCache");
               fieldAt<void*>(cache, 0x40) = cache + 0x48;
               fieldAt<void*>(cache, 0x50) = cache + 0x30;
               invoke(side);
           });
    script(c, {"getLinkPtrSink", "ret[", "]=1"}, {"asing"},
           "section hit", [&](int side) {
               aux(5)[7] = 0x02;
               invoke(side);
           });
    script(c, {"getLinkPtrSink", "ret[", "]=0"}, {"asing"},
           "section miss", [&](int side) {
               aux(5)[7] = 0x02;
               setVec(aux(6) + 0x400, 0x24, 5, 5, 5);
               unsigned char* sec0 = aux(6) + 0xA00 - 0x1C;
               unsigned char* sec1 = aux(6) + 0xA00 - 0x38;
               setVec(sec0, 0, 1, -1, -1);
               setVec(sec1, 0, 1, -2, -2);
               invoke(side);
           });
    script(c, {"getLinkPtrSink", "ret[", "]=0"}, {"asing"},
           "count negatif", [&](int side) {
               fieldAt<int16_t>(aux(5), 0) = -1;
               fieldAt<int16_t>(aux(5), 2) = -2;
               fieldAt<int16_t>(aux(5), 4) = -1;
               invoke(side);
           });
}

void runClaim(dt::Ctx& c, const char* mangled, uint32_t addr) {
    if (std::strcmp(mangled, kMangled) != 0 || addr != kAddr) {
        c.check(false, "batch3_small klaim tak dikenal");
        return;
    }
    Sides sides;
    if (!setup(c, sides)) {
        restoreGlobals();
        return;
    }
    runScripts(c);
    restoreGlobals();
}

} // namespace batch3_small

extern "C" void* batch3_small_getColModelImpl(void* a) {
    return batch3_small::recImpl(batch3_small::kTagGetColModel,
                                 a, nullptr);
}

DT_TEST(batch3_small, b3_sphere_vs_entity,
        "_ZN10CCollision14SphereVsEntityEP10CColSphereP7CEntity") {
    batch3_small::runClaim(
        c, "_ZN10CCollision14SphereVsEntityEP10CColSphereP7CEntity",
        0x3A3934);
}
