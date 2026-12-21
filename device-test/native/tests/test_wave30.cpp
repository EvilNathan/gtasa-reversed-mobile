// Differential A/B wave 30: nama duplikat ledger -- jalur klaim jujur.
//
// Latar: proposals/ZL-ALIAS.md + proposals/GLOBAL-CTOR.md +
// AUDIT-SISA.md. Baris ledger yang nama mangled-nya duplikat antar-TU
// (keluarga __cxx_global_array_dtor 46 baris, 3 nama jpeg _ZL x2)
// tidak bisa diklaim per nama: apply_verified lama menaikkan semua
// baris bernama sama. Jalur baru (file ini + tools/gen_includes.py +
// tools/apply_verified.py): klaim DT_TEST berkunci alamat
// "mangled@0xADDR" (ADDR = address_arm64 baris ledger persis yang
// di-A/B lewat Ctx::pairAt). gen_includes menolak klaim bare atas
// nama duplikat, klaim qualified yang (mangled,address)-nya bukan
// tepat satu baris ledger, dan klaim qualified ganda antar-case.
// apply_verified hanya menaikkan/membuat baris override berkunci
// "mangled@0xADDR", tidak pernah baris bare-name bersama.
// CATATAN integrator: tools/generate_ledger.py belum mengenal kunci
// qualified (di luar cakupan edit worker ini); sampai ia mengecek
// f"{name}@0x{addr:X}" sebelum nama bare, baris override qualified
// tidak merambat ke functions-arm64.csv (tetap `reversed`, fail-safe,
// bukan verified palsu).
//
// __cxx_global_array_dtor: 46 baris, 19 bare-ret 4B (TERAMATI: byte
// c0035fd6 = ret di libGTASA.so ab39a4ce pada alamat ledger ke-19
// baris itu). Ke-19-nya diklaim di bawah: 13 badan rev callable
// lama (asm-label bersufiks TU / GlobalArrayDtor_* chunk L04/L06)
// + 6 badan batch16 (asm-label bersufiks TU di
// L03GlobalCtors.cpp: 0x2329C4 TouchInterface, 0x232C34
// WidgetListShop, 0x2332A0 gamelogic; L05GlobalCtors.cpp:
// 0x236B80 Gangs, 0x237320 PedTaskRecord, 0x238280
// VehicleAnimGroupData). Sebelum batch16 ke-6 itu hanya DtorId
// L03 / string nama atexit L05 tanpa badan callable, jadi tidak
// diklaim; badan kosongnya sekarang sungguhan di source/, bukan
// didefinisikan di adapter (itu vakum/tidak jujur).
// 27 baris non-bare-ret juga tidak disentuh (destruktor array atas
// global hidup; lihat GLOBAL-CTOR.md).
// Metode bare-ret: pairAt(alamat ledger, rev_ penuh), cek opcode
// pertama kedua sisi == ret (0xD65F03C0), panggil kedua sisi, dan
// snapshot-diff seluruh segmen RW (PT_LOAD PF_W) kedua DSO harus nol
// di luar slot DT_JMPREL (bookkeeping loader malas). Itu bukti efek
// teramati kosong, bukan smoke panggil-saja.
// Pilihan badan rev bila ada dua representasi (asm-sufiks TU vs
// helper chunk L04 untuk Pad/Radar/Camera.24): yang diklaim adalah
// badan asm-sufiks TU; helper chunk tidak ikut terverifikasi oleh
// case ini.
//
// jpeg 6 baris: pemetaan badan rev<->alamat pasti dari komentar
// alamat source L09/L10 + tabel ZL-ALIAS.md (TERAMATI). Fixture
// fabrikasi struct jpeg (offset L09Jpeg.h/L10Jpeg.h, sama dengan
// wave20/wave24), stub pencatat untuk mem->access_virt_barray /
// alloc_small, entropy->encode_mcu/start_pass, coef->start_input_pass,
// err->error_exit (longjmp, kode+parm dicatat). Pointer blok
// dinormalisasi ke indeks storage fabrikasi; alamat mentah tidak
// dibandingkan antar sisi. Tiap baris case sendiri-sendiri agar
// kegagalan satu badan tidak menaikkan/menjatuhkan baris lain.
//
// BELUM TERBUKTI: belum di-build APK / dijalankan di perangkat.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <csetjmp>
#include <cstdint>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace w30 {

// ---------- segment-diff (pola wave26, minimal) ----------
struct Range { uintptr_t lo = 0, hi = 0; };
struct Dso {
    uintptr_t base = 0;
    std::vector<Range> rw;
    std::vector<Range> jmpSlots;
};
bool ParseDso(void* fnPtr, Dso& out) {
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase) return false;
    out.base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(out.base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0) return false;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            out.base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_LOAD && (ph->p_flags & PF_W))
            out.rw.push_back({out.base + ph->p_vaddr,
                              out.base + ph->p_vaddr + ph->p_memsz});
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(out.base + ph->p_vaddr);
    }
    if (out.rw.empty() || !dyn) return false;
    uintptr_t jmprel = 0;
    size_t pltrelsz = 0;
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        if (d->d_tag == DT_JMPREL) jmprel = out.base + d->d_un.d_ptr;
        if (d->d_tag == DT_PLTRELSZ) pltrelsz = d->d_un.d_val;
    }
    if (jmprel)
        for (size_t off = 0; off + sizeof(Elf64_Rela) <= pltrelsz;
             off += sizeof(Elf64_Rela)) {
            const auto* rel =
                reinterpret_cast<const Elf64_Rela*>(jmprel + off);
            out.jmpSlots.push_back(
                {out.base + rel->r_offset,
                 out.base + rel->r_offset + sizeof(void*)});
        }
    return true;
}
struct Snapshot {
    std::vector<Range> ranges;
    std::vector<std::vector<uint8_t>> bytes;
    void Take(const std::vector<Range>& rw) {
        ranges = rw;
        bytes.clear();
        for (const Range& r : ranges) {
            std::vector<uint8_t> b(r.hi - r.lo);
            std::memcpy(b.data(), reinterpret_cast<const void*>(r.lo),
                        b.size());
            bytes.push_back(std::move(b));
        }
    }
    bool CleanOutside(const std::vector<Range>& excl) const {
        for (size_t i = 0; i < ranges.size(); ++i) {
            const uint8_t* now =
                reinterpret_cast<const uint8_t*>(ranges[i].lo);
            for (size_t j = 0; j < bytes[i].size(); ++j) {
                if (now[j] == bytes[i][j]) continue;
                uintptr_t addr = ranges[i].lo + j;
                bool excluded = false;
                for (const Range& e : excl)
                    if (addr >= e.lo && addr < e.hi) {
                        excluded = true;
                        break;
                    }
                if (!excluded) return false;
            }
        }
        return true;
    }
};

// ---------- jpeg fixture ----------
using i32 = int32_t;
using u8 = uint8_t;
i32 rd32(const u8* b, size_t o) { i32 v; std::memcpy(&v, b + o, 4); return v; }
void wr32(u8* b, size_t o, i32 v) { std::memcpy(b + o, &v, 4); }
void* rdPtr(const u8* b, size_t o) { void* v; std::memcpy(&v, b + o, 8); return v; }
void wrPtr(u8* b, size_t o, const void* v) { std::memcpy(b + o, &v, 8); }

// jpeg_compress_struct (L09Jpeg.h) / jpeg_decompress_struct /
// jpeg_component_info / mgr+controller offsets (TERAMATI di header).
enum {
    C_ERR = 0x00, C_MEM = 0x08, C_CLIENT = 0x18, C_TOTALIMCU = 0x130,
    C_COMPS = 0x134, C_CURCOMP = 0x138, C_MCUPERROW = 0x158,
    C_COEF = 0x1b8, C_ENTROPY = 0x1e0, C_SIZE = 0x1f8,
    D_ERR = 0x00, D_MEM = 0x08, D_CLIENT = 0x18, D_IMGW = 0x30,
    D_IMGH = 0x34, D_INIMCU = 0xa0, D_QUANTPTRS = 0xb8,
    D_MAXH = 0x178, D_MAXV = 0x17c, D_TOTALIMCU = 0x184,
    D_COMPS = 0x190, D_CURCOMP = 0x198, D_MCUPERROW = 0x1b8,
    D_MCUROWS = 0x1bc, D_BLOCKSINMCU = 0x1c0, D_MCUMEMBER = 0x1c4,
    D_COEF = 0x210, D_INPUTCTL = 0x220, D_ENTROPY = 0x230,
    D_SIZE = 0x258,
    CI_INDEX = 0x04, CI_H = 0x08, CI_V = 0x0c, CI_QTBL = 0x10,
    CI_WBLK = 0x1c, CI_HBLK = 0x20, CI_DCTSZ = 0x24,
    CI_MCUW = 0x34, CI_MCUH = 0x38, CI_MCUBLK = 0x3c,
    CI_MCUSAMPW = 0x40, CI_LASTCOL = 0x44, CI_LASTROW = 0x48,
    CI_QUANT = 0x50, CI_SIZE = 0x60,
    E_ERREXIT = 0x00, E_MSGCODE = 0x28, E_MSGPARM = 0x2c,
    E_SIZE = 0xa8,
    M_ALLOCSMALL = 0x00, M_ACCESSVB = 0x40, M_SIZE = 0x68,
    // my_c_coef_controller L09 (JCCOEFCT): pub0 iMCU0x10 ctr0x14
    // vert0x18 rows0x1c buffer0x20 whole_image[10]0x70, size 0x90.
    // my_c_coef_controller L10 (JCTRANS): pub0 iMCU16 ctr20 vert24
    // rows28 whole_image*32 dummy_buffer[10]40, size 120.
    // my_d_coef_controller L10: pub0 MCU_ctr40 vert44 rows48.
    K_PUB_COMPRESSDATA = 0x08,
};

struct Side {
    alignas(16) u8 cinfo[0x258];
    alignas(16) u8 err[E_SIZE];
    alignas(16) u8 mem[M_SIZE];
    alignas(16) u8 coef[0x90];
    alignas(16) u8 entropy[0x18];
    alignas(16) u8 inputctl[0x28];
    alignas(16) u8 comp[4][CI_SIZE];
    // Blok fabrikasi: [comp][row][col] JBLOCK (i16[64]).
    alignas(16) int16_t blocks[4][4][8][64];
    void* rowPtrs[4][4];
    alignas(16) int16_t dummy[10][64];
    void* dummyPtrs[10];
    void* wholeArr[10];
    alignas(16) u8 quantSrc[0x90];
    alignas(16) u8 quantAlloc[0x90];
    alignas(16) u8 quantPreset[0x90];
    std::jmp_buf jb;
    std::vector<long long> log;
    int encodeCalls = 0;
    int encodeBlocks = 0; // blok valid per panggilan encode_mcu
    int encodeFailAt = -1; // indeks panggilan encode_mcu yang gagal
    Side() {
        std::memset(cinfo, 0, sizeof cinfo);
        std::memset(err, 0, sizeof err);
        std::memset(mem, 0, sizeof mem);
        std::memset(coef, 0xA5, sizeof coef);
        std::memset(entropy, 0, sizeof entropy);
        std::memset(inputctl, 0, sizeof inputctl);
        std::memset(comp, 0, sizeof comp);
        for (int ci = 0; ci < 4; ++ci)
            for (int r = 0; r < 4; ++r) {
                rowPtrs[ci][r] = blocks[ci][r];
                for (int col = 0; col < 8; ++col) {
                    std::memset(blocks[ci][r][col], 0, 128);
                    blocks[ci][r][col][0] =
                        (int16_t)(ci * 1000 + r * 100 + col);
                    blocks[ci][r][col][1] = (int16_t)(ci + r + col);
                }
            }
        for (int i = 0; i < 10; ++i) {
            std::memset(dummy[i], 0x5A, 128);
            dummy[i][0] = 777;
            dummyPtrs[i] = dummy[i];
            wholeArr[i] = nullptr;
        }
        for (int i = 0; i < 0x90; ++i) {
            quantSrc[i] = (u8)(i * 3 + 1);
            quantAlloc[i] = 0xEE;
            quantPreset[i] = 0x11;
        }
    }
    // Indeks normalisasi pointer blok: blocks -> ci*1000+r*100+col,
    // dummy -> 9000+i, lain -> -1.
    long long blockId(const void* p) const {
        const auto* q = static_cast<const int16_t*>(p);
        if (q >= &blocks[0][0][0][0] && q < &blocks[3][3][7][64])
            return (q - &blocks[0][0][0][0]) / 64;
        if (q >= &dummy[0][0] && q < &dummy[9][64])
            return 9000 + (q - &dummy[0][0]) / 64;
        return -1;
    }
};
Side* sideOf(void* cinfo) {
    return static_cast<Side*>(rdPtr(static_cast<u8*>(cinfo), C_CLIENT));
}
void StubErrorExit(void* cinfo) {
    Side* s = sideOf(cinfo);
    u8* e = static_cast<u8*>(rdPtr(static_cast<u8*>(cinfo), C_ERR));
    s->log.push_back(900001);
    s->log.push_back(rd32(e, E_MSGCODE));
    s->log.push_back(rd32(e, E_MSGPARM));
    s->log.push_back(rd32(e, E_MSGPARM + 4));
    std::longjmp(s->jb, 1);
}
void* StubAccessVBarray(void* cinfo, void* token, unsigned startRow,
                        unsigned numRows, u8 /*writable*/) {
    Side* s = sideOf(cinfo);
    long long tok = (long long)(uintptr_t)token;
    s->log.push_back(900002);
    s->log.push_back(tok);
    s->log.push_back(startRow);
    s->log.push_back(numRows);
    int ci = (int)tok - 11;
    if (ci < 0 || ci > 3 || startRow > 3) return nullptr;
    return &s->rowPtrs[ci][startRow];
}
void* StubAllocSmall(void* cinfo, int pool, size_t size) {
    Side* s = sideOf(cinfo);
    s->log.push_back(900003);
    s->log.push_back(pool);
    s->log.push_back((long long)size);
    return s->quantAlloc;
}
u8 StubEncodeMcu(void* cinfo, void** buffer) {
    Side* s = sideOf(cinfo);
    int call = s->encodeCalls++;
    s->log.push_back(900004);
    s->log.push_back(call);
    for (int i = 0; i < s->encodeBlocks; ++i) {
        long long id = s->blockId(buffer[i]);
        s->log.push_back(id);
        s->log.push_back(id >= 0
                             ? static_cast<const int16_t*>(buffer[i])[0]
                             : -1);
    }
    return call == s->encodeFailAt ? 0 : 1;
}
void StubEntropyStart(void* cinfo) { sideOf(cinfo)->log.push_back(900005); }
void StubCoefStartInput(void* cinfo) { sideOf(cinfo)->log.push_back(900006); }
int StubConsumeData(void*) { return 4242; }

void WireCommon(Side& s, bool decompress) {
    wrPtr(s.err, E_ERREXIT, (void*)&StubErrorExit);
    wrPtr(s.mem, M_ALLOCSMALL, (void*)&StubAllocSmall);
    wrPtr(s.mem, M_ACCESSVB, (void*)&StubAccessVBarray);
    wrPtr(s.cinfo, C_ERR, s.err);
    wrPtr(s.cinfo, C_MEM, s.mem);
    wrPtr(s.cinfo, C_CLIENT, &s);
    wrPtr(s.cinfo, decompress ? D_COEF : C_COEF, s.coef);
    wrPtr(s.cinfo, decompress ? D_ENTROPY : C_ENTROPY, s.entropy);
    if (decompress) wrPtr(s.cinfo, D_INPUTCTL, s.inputctl);
}
void SetComp(Side& s, int ci, int h, int v, int wblk, int hblk) {
    u8* c = s.comp[ci];
    wr32(c, CI_INDEX, ci);
    wr32(c, CI_H, h);
    wr32(c, CI_V, v);
    wr32(c, CI_WBLK, wblk);
    wr32(c, CI_HBLK, hblk);
    wr32(c, CI_DCTSZ, 8);
}
void LinkCurComps(Side& s, bool decompress, int n) {
    for (int i = 0; i < n; ++i)
        wrPtr(s.cinfo, (decompress ? D_CURCOMP : C_CURCOMP) + 8 * i,
              s.comp[i]);
}
// Jalankan fn(cinfo) menangkap error_exit; true bila error.
template <typename F> bool RunGuarded(Side& s, F&& fn) {
    if (setjmp(s.jb) != 0) return true;
    fn(s.cinfo);
    return false;
}
void CmpLog(dt::Ctx& c, const Side& a, const Side& b, const char* what) {
    // Batch60: firstFail must carry the first differing log
    // lane (batch59 jctrans fail gave only the rev name).
    char buf[512];
    std::snprintf(buf, sizeof buf, "%s logsize orig=%zu rev=%zu",
                  what, a.log.size(), b.log.size());
    c.check(a.log.size() == b.log.size(), buf);
    size_t n = a.log.size() < b.log.size() ? a.log.size() : b.log.size();
    for (size_t i = 0; i < n; ++i)
        if (a.log[i] != b.log[i]) {
            std::snprintf(buf, sizeof buf,
                          "%s logdiff @%zu orig=%lld rev=%lld",
                          what, i, a.log[i], b.log[i]);
            c.check(false, buf);
            return;
        }
    if (a.log.size() == b.log.size()) c.check(true, what);
}
void CmpFields(dt::Ctx& c, const u8* a, const u8* b,
               const int* offs, int n, const char* what) {
    for (int i = 0; i < n; ++i)
        c.expectEq(rd32(a, offs[i]), rd32(b, offs[i]), what);
}

} // namespace w30

// ================= array_dtor bare-ret (19 klaim) =================
DT_TEST(wave30, w30_array_dtor_bare_ret,
        "__cxx_global_array_dtor@0x2329C4",
        "__cxx_global_array_dtor@0x232C34",
        "__cxx_global_array_dtor@0x232E00",
        "__cxx_global_array_dtor.3@0x232E04",
        "__cxx_global_array_dtor@0x2332A0",
        "__cxx_global_array_dtor@0x233650",
        "__cxx_global_array_dtor.10@0x233654",
        "__cxx_global_array_dtor@0x234678",
        "__cxx_global_array_dtor.24@0x2348D0",
        "__cxx_global_array_dtor@0x234F80",
        "__cxx_global_array_dtor@0x235F34",
        "__cxx_global_array_dtor@0x236B80",
        "__cxx_global_array_dtor@0x237320",
        "__cxx_global_array_dtor.16@0x2375C0",
        "__cxx_global_array_dtor@0x238280",
        "__cxx_global_array_dtor@0x2385E8",
        "__cxx_global_array_dtor.3@0x2385EC",
        "__cxx_global_array_dtor@0x239EEC",
        "__cxx_global_array_dtor@0x239F08") {
    using namespace w30;
    struct Row { unsigned addr; const char* revName; };
    // Alamat = ledger; revName = ekspor unik libdtrev (llvm-nm:
    // tepat 1 definisi; t unik ter-globalize build_apk.sh).
    static const Row kRows[] = {
        {0x2329C4, "rev___cxx_global_array_dtor.TouchInterface"},
        {0x232C34, "rev___cxx_global_array_dtor.WidgetListShop"},
        {0x232E00, "rev___cxx_global_array_dtor.PCPlantsMgrFree"},
        {0x232E04, "rev___cxx_global_array_dtor.3.PCPlantsMgrFree"},
        {0x2332A0, "rev___cxx_global_array_dtor.GameLogic"},
        {0x233650, "rev___cxx_global_array_dtor.ScriptFree"},
        {0x233654, "rev___cxx_global_array_dtor.10.ScriptFree"},
        {0x234678, "rev__ZN13gtasa_lib_l0427GlobalArrayDtor_AEPedSpeechEv"},
        {0x2348D0, "rev___cxx_global_array_dtor.24.CameraFree"},
        {0x234F80, "rev___cxx_global_array_dtor.PadFree"},
        {0x235F34, "rev___cxx_global_array_dtor.RadarFree"},
        {0x236B80, "rev___cxx_global_array_dtor.Gangs"},
        {0x237320, "rev___cxx_global_array_dtor.PedTaskRecord"},
        {0x2375C0, "rev___cxx_global_array_dtor.16.MiscFree7"},
        {0x238280, "rev___cxx_global_array_dtor.VehicleAnimGroupData"},
        {0x2385E8, "rev___cxx_global_array_dtor.Effect2dFree"},
        {0x2385EC, "rev___cxx_global_array_dtor.3.Effect2dFree"},
        {0x239EEC, "rev__ZN13gtasa_lib_l0629GlobalArrayDtor_WeaponEffectsEv"},
        {0x239F08, "rev__ZN13gtasa_lib_l0626GlobalArrayDtor_WeaponInfoEv"},
    };
    using VoidFn = void (*)();
    Dso origDso, revDso;
    bool parsed = false;
    Snapshot snap;
    for (const Row& row : kRows) {
        VoidFn o = nullptr, r = nullptr;
        if (!c.pairAt(row.addr, row.revName, o, r)) continue;
        if (!parsed) {
            parsed = ParseDso((void*)o, origDso) &&
                     ParseDso((void*)r, revDso);
            c.check(parsed, "w30 array_dtor ParseDso");
            if (!parsed) return;
        }
        // Opcode pertama kedua sisi harus ret polos.
        uint32_t ow, rw;
        std::memcpy(&ow, (const void*)o, 4);
        std::memcpy(&rw, (const void*)r, 4);
        c.expectEq(ow, 0xD65F03C0u, row.revName);
        c.expectEq(rw, 0xD65F03C0u, row.revName);
        snap.Take(origDso.rw);
        o();
        c.check(snap.CleanOutside(origDso.jmpSlots), row.revName);
        snap.Take(revDso.rw);
        r();
        c.check(snap.CleanOutside(revDso.jmpSlots), row.revName);
    }
}

// ================= jpeg duplikat (6 klaim) =================
namespace w30 {

// start_pass_coef kedua varian. trans=false: JCCOEFCT 0x5631E4
// (L09, whole_image[10]@0x70, set pub.compress_data per mode);
// trans=true: JCTRANS 0x56ADC8 (L10, hanya CRANK_DEST).
void StartPassCoefCase(dt::Ctx& c, unsigned addr, const char* revName,
                       bool trans, void* const* expectData) {
    using Fn = void (*)(void*, int);
    Fn o = nullptr, r = nullptr;
    if (!c.pairAt(addr, revName, o, r)) return;
    const int wholeOff = trans ? 32 : 0x70;
    struct Scen { int comps, total, vsamp, lastrow, mode; bool whole; };
    // mode: PASS_THRU0 CRANK_DEST2 SAVE_AND_PASS3.
    static const Scen kScen[] = {
        {3, 4, 2, 1, 0, false}, {3, 4, 2, 1, 3, true},
        {3, 4, 2, 1, 2, true},  {1, 3, 2, 1, 2, true},
        {1, 1, 2, 5, 2, true},  {3, 4, 2, 1, 0, true},  // err4 (JCC)
        {3, 4, 2, 1, 3, false},                            // err4
        {3, 4, 2, 1, 7, true},                             // err4
    };
    for (const Scen& sc : kScen) {
        Side so, sr;
        Side* sides[2] = {&so, &sr};
        Fn fns[2] = {o, r};
        bool errored[2];
        for (int side = 0; side < 2; ++side) {
            Side& s = *sides[side];
            WireCommon(s, false);
            wr32(s.cinfo, C_COMPS, sc.comps);
            wr32(s.cinfo, C_TOTALIMCU, sc.total);
            for (int i = 0; i < sc.comps; ++i)
                SetComp(s, i, 1, sc.vsamp, 4, 4);
            wr32(s.comp[0], CI_LASTROW, sc.lastrow);
            LinkCurComps(s, false, sc.comps);
            if (trans) {
                s.wholeArr[0] = sc.whole ? (void*)(uintptr_t)11 : nullptr;
                wrPtr(s.coef, wholeOff, s.wholeArr);
            } else {
                wrPtr(s.coef, wholeOff,
                      sc.whole ? (void*)(uintptr_t)11 : nullptr);
            }
            errored[side] = RunGuarded(
                s, [&](void* ci) { fns[side](ci, sc.mode); });
        }
        c.expectEq(errored[0] ? 1 : 0, errored[1] ? 1 : 0, revName);
        CmpLog(c, so, sr, revName);
        static const int kCoefOffs[] = {0x10, 0x14, 0x18, 0x1c};
        CmpFields(c, so.coef, sr.coef, kCoefOffs, 4, revName);
        if (!trans && !errored[0]) {
            // pub.compress_data harus badan yang benar per sisi/mode:
            // PASS_THRU->compress_data, SAVE_AND_PASS->first_pass,
            // CRANK_DEST->compress_output (expectData[modeIdx]).
            int idx = sc.mode == 0 ? 0 : sc.mode == 3 ? 1 : 2;
            c.check(rdPtr(so.coef, K_PUB_COMPRESSDATA) ==
                        expectData[idx],
                    revName);
            c.check(rdPtr(sr.coef, K_PUB_COMPRESSDATA) ==
                        expectData[3 + idx],
                    revName);
        }
    }
}

// compress_output kedua varian.
void CompressOutputCase(dt::Ctx& c, unsigned addr, const char* revName,
                        bool trans, int onlyScen = -1) {
    using Fn = u8 (*)(void*, void*);
    Fn o = nullptr, r = nullptr;
    if (!c.pairAt(addr, revName, o, r)) return;
    struct Scen {
        int comps, mcusPerRow, rowsPer, iMCU, total, failAt;
        int mcuW[2], mcuH[2], vsamp[2], lastCol[2], lastRow[2];
    };
    static const Scen kScen[] = {
        // multi-comp (rowsPer=1 seperti libjpeg) + tepi dummy
        // (JCTRANS) / buffer workspace (JCC)
        {2, 3, 1, 1, 3, -1, {2, 1}, {2, 1}, {2, 1}, {1, 1}, {1, 1}},
        // suspend di encode ke-2
        {2, 3, 1, 1, 3, 1, {2, 1}, {2, 1}, {2, 1}, {1, 1}, {1, 1}},
        // single-comp MCU 1x1 rowsPer=v_samp, iMCU terakhir
        {1, 2, 2, 0, 1, -1, {1, 0}, {1, 0}, {2, 0}, {1, 0}, {3, 0}},
        // single-comp, bukan terakhir
        {1, 2, 1, 0, 3, -1, {1, 0}, {1, 0}, {2, 0}, {1, 0}, {3, 0}},
    };
    for (int scenIdx = 0; scenIdx < 4; ++scenIdx) {
        if (onlyScen >= 0 && scenIdx != onlyScen) continue;
        const Scen& sc = kScen[scenIdx];
        // Batch60 per-scenario label: batch59 firstFail did
        // not say which scenario crashed/failed.
        char label[256];
        std::snprintf(label, sizeof label, "%s scen%d", revName,
                      scenIdx);
        Side so, sr;
        Side* sides[2] = {&so, &sr};
        Fn fns[2] = {o, r};
        u8 ret[2] = {0, 0};
        bool errored[2];
        for (int side = 0; side < 2; ++side) {
            Side& s = *sides[side];
            WireCommon(s, false);
            s.encodeFailAt = sc.failAt;
            s.encodeBlocks = 0;
            for (int i = 0; i < sc.comps; ++i)
                s.encodeBlocks += sc.mcuW[i] * sc.mcuH[i];
            wrPtr(s.entropy, 0x08, (void*)&StubEncodeMcu);
            wr32(s.cinfo, C_COMPS, sc.comps);
            wr32(s.cinfo, C_MCUPERROW, sc.mcusPerRow);
            wr32(s.cinfo, C_TOTALIMCU, sc.total);
            for (int i = 0; i < sc.comps; ++i) {
                SetComp(s, i, 1, sc.vsamp[i], 8, 8);
                wr32(s.comp[i], CI_MCUW, sc.mcuW[i]);
                wr32(s.comp[i], CI_MCUH, sc.mcuH[i]);
                wr32(s.comp[i], CI_MCUBLK, sc.mcuW[i] * sc.mcuH[i]);
                wr32(s.comp[i], CI_LASTCOL, sc.lastCol[i]);
                wr32(s.comp[i], CI_LASTROW, sc.lastRow[i]);
            }
            LinkCurComps(s, false, sc.comps);
            wr32(s.coef, 0x10, sc.iMCU);
            wr32(s.coef, 0x14, 0);
            wr32(s.coef, 0x18, 0);
            wr32(s.coef, 0x1c, sc.rowsPer);
            if (trans) {
                for (int i = 0; i < 10; ++i) {
                    s.wholeArr[i] = (void*)(uintptr_t)(11 + i);
                    wrPtr(s.coef, 40 + 8 * i, s.dummyPtrs[i]);
                }
                wrPtr(s.coef, 32, s.wholeArr);
            } else {
                // batch61: whole_image[MAX_COMPONENTS=4]
                // @0x70..0x90 (L09Jpeg.h TERAMATI); menulis
                // 10 token menimpa entropy/inputctl Side
                // (encode_mcu jadi token 16) = crash jcc
                // semua skenario batch60.
                for (int i = 0; i < 4; ++i)
                    wrPtr(s.coef, 0x70 + 8 * i,
                          (void*)(uintptr_t)(11 + i));
                // buffer[10] workspace: poison pointer tak dikenal
                // agar log encode berhenti sesudah blok valid.
                for (int i = 0; i < 10; ++i)
                    wrPtr(s.coef, 0x20 + 8 * i, nullptr);
            }
            errored[side] = RunGuarded(
                s, [&](void* ci) { ret[side] = fns[side](ci, nullptr); });
        }
        c.expectEq(errored[0] ? 1 : 0, errored[1] ? 1 : 0, label);
        c.expectEq(ret[0], ret[1], label);
        CmpLog(c, so, sr, label);
        static const int kCoefOffs[] = {0x10, 0x14, 0x18, 0x1c};
        CmpFields(c, so.coef, sr.coef, kCoefOffs, 4, label);
        if (trans) // dummy DC replication + AC poison utuh
            c.expectMem(so.dummy, sr.dummy, sizeof so.dummy, label);
    }
}

} // namespace w30

DT_TEST(wave30, w30_jpeg_jccoefct_start_pass,
        "_ZL15start_pass_coefP20jpeg_compress_struct10J_BUF_MODE@0x5631E4") {
    void* expect[6] = {
        c.origAt<void*>(0x563300), // compress_data
        c.origAt<void*>(0x5635F4), // compress_first_pass
        c.origAt<void*>(0x5638E0), // compress_output
        c.revNamed<void*>("rev__ZL13compress_dataP20jpeg_compress_structPPPh"),
        c.revNamed<void*>("rev__ZL19compress_first_passP20jpeg_compress_structPPPh"),
        c.revNamed<void*>("rev__ZL15compress_outputP20jpeg_compress_structPPPh"),
    };
    w30::StartPassCoefCase(
        c, 0x5631E4,
        "rev__ZL15start_pass_coefP20jpeg_compress_struct10J_BUF_MODE",
        false, expect);
}
DT_TEST(wave30, w30_jpeg_jctrans_start_pass,
        "_ZL15start_pass_coefP20jpeg_compress_struct10J_BUF_MODE@0x56ADC8") {
    w30::StartPassCoefCase(
        c, 0x56ADC8,
        "rev__ZN12_GLOBAL__N_115start_pass_coefEP20jpeg_compress_struct10J_BUF_MODE",
        true, nullptr);
}
DT_TEST(wave30, w30_jpeg_jccoefct_compress_output,
        "_ZL15compress_outputP20jpeg_compress_structPPPh@0x5638E0") {
    w30::CompressOutputCase(
        c, 0x5638E0,
        "rev__ZL15compress_outputP20jpeg_compress_structPPPh", false);
}
DT_TEST(wave30, w30_jpeg_jctrans_compress_output,
        "_ZL15compress_outputP20jpeg_compress_structPPPh@0x56AE54") {
    w30::CompressOutputCase(
        c, 0x56AE54,
        "rev__ZN12_GLOBAL__N_115compress_outputEP20jpeg_compress_structPPPh",
        true);
}
// Batch60 diag split (no claim): batch59 jccoefct
// compress_output crashed and jctrans compress_output
// failed 6/36, with no scenario identified. One diag case
// per scenario isolates the crash/fail on rerun; the two
// claiming cases above stay as the only claims for these
// address-qualified rows.
DT_TEST(wave30, w30_diag_jcc_co0) {
    w30::CompressOutputCase(
        c, 0x5638E0,
        "rev__ZL15compress_outputP20jpeg_compress_structPPPh",
        false, 0);
}
DT_TEST(wave30, w30_diag_jcc_co1) {
    w30::CompressOutputCase(
        c, 0x5638E0,
        "rev__ZL15compress_outputP20jpeg_compress_structPPPh",
        false, 1);
}
DT_TEST(wave30, w30_diag_jcc_co2) {
    w30::CompressOutputCase(
        c, 0x5638E0,
        "rev__ZL15compress_outputP20jpeg_compress_structPPPh",
        false, 2);
}
DT_TEST(wave30, w30_diag_jcc_co3) {
    w30::CompressOutputCase(
        c, 0x5638E0,
        "rev__ZL15compress_outputP20jpeg_compress_structPPPh",
        false, 3);
}
DT_TEST(wave30, w30_diag_jctrans_co0) {
    w30::CompressOutputCase(
        c, 0x56AE54,
        "rev__ZN12_GLOBAL__N_115compress_outputEP20jpeg_compress_structPPPh",
        true, 0);
}
DT_TEST(wave30, w30_diag_jctrans_co1) {
    w30::CompressOutputCase(
        c, 0x56AE54,
        "rev__ZN12_GLOBAL__N_115compress_outputEP20jpeg_compress_structPPPh",
        true, 1);
}
DT_TEST(wave30, w30_diag_jctrans_co2) {
    w30::CompressOutputCase(
        c, 0x56AE54,
        "rev__ZN12_GLOBAL__N_115compress_outputEP20jpeg_compress_structPPPh",
        true, 2);
}
DT_TEST(wave30, w30_diag_jctrans_co3) {
    w30::CompressOutputCase(
        c, 0x56AE54,
        "rev__ZN12_GLOBAL__N_115compress_outputEP20jpeg_compress_structPPPh",
        true, 3);
}
DT_TEST(wave30, w30_jpeg_jdcoefct_start_input,
        "_ZL16start_input_passP22jpeg_decompress_struct@0x56BFAC") {
    using namespace w30;
    using Fn = void (*)(void*);
    Fn o = nullptr, r = nullptr;
    if (!c.pairAt(0x56BFAC,
                  "rev__ZN12l10_jdcoefctL16start_input_passEP22jpeg_decompress_struct",
                  o, r))
        return;
    struct Scen { int comps, inRow, total, vsamp, lastrow; };
    static const Scen kScen[] = {
        {3, 7, 9, 2, 1}, {1, 8, 9, 2, 5}, {1, 3, 9, 2, 5},
    };
    for (const Scen& sc : kScen) {
        Side so, sr;
        Side* sides[2] = {&so, &sr};
        Fn fns[2] = {o, r};
        for (int side = 0; side < 2; ++side) {
            Side& s = *sides[side];
            WireCommon(s, true);
            wr32(s.cinfo, D_COMPS, sc.comps);
            wr32(s.cinfo, D_INIMCU, sc.inRow);
            wr32(s.cinfo, D_TOTALIMCU, sc.total);
            for (int i = 0; i < sc.comps; ++i)
                SetComp(s, i, 1, sc.vsamp, 4, 4);
            wr32(s.comp[0], CI_LASTROW, sc.lastrow);
            LinkCurComps(s, true, sc.comps);
            bool err = RunGuarded(s, [&](void* ci) { fns[side](ci); });
            c.check(!err, "jdcoefct start_input_pass");
        }
        c.expectEq(rd32(so.cinfo, D_INIMCU), rd32(sr.cinfo, D_INIMCU),
                   "jdcoefct input_iMCU_row");
        static const int kOffs[] = {40, 44, 48};
        CmpFields(c, so.coef, sr.coef, kOffs, 3, "jdcoefct coef");
    }
}
DT_TEST(wave30, w30_jpeg_jdinput_start_input,
        "_ZL16start_input_passP22jpeg_decompress_struct@0x56DC7C") {
    using namespace w30;
    using Fn = void (*)(void*);
    Fn o = nullptr, r = nullptr;
    if (!c.pairAt(0x56DC7C,
                  "rev__ZL16start_input_passP22jpeg_decompress_struct",
                  o, r))
        return;
    struct Scen { int comps; int badQuant; };
    static const Scen kScen[] = {{3, -1}, {1, -1}, {3, 9}};
    for (const Scen& sc : kScen) {
        Side so, sr;
        Side* sides[2] = {&so, &sr};
        Fn fns[2] = {o, r};
        bool errored[2];
        for (int side = 0; side < 2; ++side) {
            Side& s = *sides[side];
            WireCommon(s, true);
            wrPtr(s.entropy, 0x00, (void*)&StubEntropyStart);
            wrPtr(s.coef, 0x00, (void*)&StubCoefStartInput);
            wrPtr(s.coef, 0x08, (void*)&StubConsumeData);
            wr32(s.cinfo, D_COMPS, sc.comps);
            wr32(s.cinfo, D_IMGW, 64);
            wr32(s.cinfo, D_IMGH, 48);
            wr32(s.cinfo, D_MAXH, 2);
            wr32(s.cinfo, D_MAXV, 2);
            wr32(s.cinfo, D_TOTALIMCU, 6);
            static const int kHV[3][2] = {{2, 2}, {1, 1}, {1, 1}};
            for (int i = 0; i < sc.comps; ++i) {
                SetComp(s, i, kHV[i][0], kHV[i][1], 8 - i, 6 - i);
                wr32(s.comp[i], CI_QTBL, i);
                // comp0/2 quant sudah ada; comp1 (atau comp0 bila
                // single) harus dialokasi+disalin dari quant_tbl_ptrs.
                bool needsAlloc = (sc.comps == 1 && i == 0) || i == 1;
                wrPtr(s.comp[i], CI_QUANT,
                      needsAlloc ? nullptr : (void*)s.quantPreset);
                if (sc.badQuant >= 0 && i == 1)
                    wr32(s.comp[i], CI_QTBL, sc.badQuant);
            }
            LinkCurComps(s, true, sc.comps);
            for (int i = 0; i < 4; ++i)
                wrPtr(s.cinfo, D_QUANTPTRS + 8 * i, s.quantSrc);
            errored[side] =
                RunGuarded(s, [&](void* ci) { fns[side](ci); });
        }
        c.expectEq(errored[0] ? 1 : 0, errored[1] ? 1 : 0,
                   "jdinput start_input_pass");
        CmpLog(c, so, sr, "jdinput log");
        static const int kCinfoOffs[] = {D_MCUPERROW, D_MCUROWS,
                                         D_BLOCKSINMCU};
        CmpFields(c, so.cinfo, sr.cinfo, kCinfoOffs, 3, "jdinput cinfo");
        for (int i = 0; i < 10; ++i)
            c.expectEq(rd32(so.cinfo, D_MCUMEMBER + 4 * i),
                       rd32(sr.cinfo, D_MCUMEMBER + 4 * i),
                       "jdinput membership");
        static const int kCompOffs[] = {CI_MCUW, CI_MCUH, CI_MCUBLK,
                                        CI_MCUSAMPW, CI_LASTCOL,
                                        CI_LASTROW};
        for (int i = 0; i < sc.comps; ++i)
            CmpFields(c, so.comp[i], sr.comp[i], kCompOffs, 6,
                      "jdinput comp");
        if (!errored[0]) {
            // consume_input := coef->consume_data (sentinel sama).
            c.check(rdPtr(so.inputctl, 0) == (void*)&StubConsumeData,
                    "jdinput consume_input orig");
            c.check(rdPtr(sr.inputctl, 0) == (void*)&StubConsumeData,
                    "jdinput consume_input rev");
            // Salinan quant hasil alloc_small identik kedua sisi.
            c.expectMem(so.quantAlloc, sr.quantAlloc, 0x84,
                        "jdinput quant copy");
        }
    }
}
