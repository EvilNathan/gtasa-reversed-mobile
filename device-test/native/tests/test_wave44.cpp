// Differential A/B wave 44: upgrade parsial gelombang 14 --
// cluster ImplArrays/ArrayState/SharedGPUResource/
// PreallocatedBuffers (12 simbol, sisa TU ImplArrays.cpp
// yang belum diklaim). HEAD 61b1feb, verified
// 12.636/18.265.
//
// Asal parsial: proposals/renderware/emu-imm.md memberi
// tier parsial ke 7 dari 12 simbol ini (emu_ArraysSetUseGPU
// "hanya menulis byte, tidak ada reader"; ArrayState::
// SetupDrawState "ekornya AssignShader di-gate, jangan
// claim"; Draw/DrawWithIndex + emu_ArraysDrawStored/
// DrawStoredSeparate/DrawCurrent "mewarisi gate
// AssignShader dan Select shader palsu, jangan claim") dan
// tier bisa ke 5 sisanya (SetupVertexState,
// emu_ArraysShareResource, SharedGPUResource::Construct/
// ctor, PreallocatedBuffers::ForceDeallocate) yang
// dirancang di .md tapi tidak pernah didraftkan: wave19
// mengintegrasikan 121 simbol bisa emu-imm dan secara
// eksplisit meninggalkan tepat 12 ini (SetUseGPU hanya
// dilatih tanpa klaim). Tanpa perekam, badan-badan ini
// tidak teramati penuh: argumen persis ke producer RQ*
// (buffer GPU vs CPU, ukuran hasil wrap uint32, desc
// sesudah mutasi stride, mode hasil pemetaan GL->RQ,
// offset indeks), argumen AssignShader, urutan
// Create/Update/Delete buffer, dan isi staging hasil
// packing Construct semuanya bisa salah diam-diam di
// balik state akhir yang kebetulan sama. Upgrade
// gelombang ini: sink producer diganti perekam model
// lewat slot GOT keempat belas impor (RQVertexBuffer::
// Set x2, RQIndexBuffer::Set x2, RQSetDescription,
// RQDrawIndexed, RQDrawNonIndexed, EmuShader::
// AssignShader, RQIndexBuffer::Update,
// RQVertexBuffer::Update, RQIndexBuffer::Create,
// RQVertexBuffer::Create, RQIndexBuffer::Delete,
// RQVertexBuffer::Delete; panggilan PLT TERAMATI di
// source/game/Renderer/{ArrayState,SharedGPUResource,
// PreallocatedBuffers}.cpp) di kedua DSO (pola
// wave37/38/40/41/42/43; slot rev "rev_<mangled>",
// fallback nama mangled polos). Dengan itu seluruh badan
// teramati: urutan+argumen panggilan sink persis, mutasi
// desc/flag/global yang di-seed kedua sisi
// (sharingGPUResource/useGPUForArrays/curGPUResource/
// curPreallocSource/staticState/curShaderStateFlags/
// curEmulatorStateFlags/EmuShader::curSelectedShader,
// pola seeding wave19), return, dan isi staging
// Construct pada daerah terdefinisi (celah tak-tertulis
// quirk vertexCount=0 / indexPtr=null / padding align16
// dibuktikan dari posisi data terdefinisi + ukuran total,
// bukan dari byte malloc tak-terinisialisasi yang memang
// tidak dibandingkan). Perilaku di seberang sink
// (producer RenderQueue asli, shader closet/compile GL,
// driver) bukan badan fungsi-fungsi ini dan tidak
// diklaim di sini; semantik perekam (Create memberi id
// berurutan IB#/VB#, Update menyalin staging untuk
// diperiksa slice-nya, sink lain hanya mencatat) adalah
// definisi sink adapter, dinyatakan eksplisit, dan
// model-check per skrip memastikan kedua sisi yang
// sama-sama no-op / gagal seeding tidak lulus diam-diam.
// emu_ArraysDrawStored 4-byte adalah tail-branch ke
// ArrayState::Draw: klaimnya dibuktikan log sink Draw
// yang persis (handle+mode yang diteruskan); badan
// no-op/salah-teruskan menghasilkan log kosong/beda dan
// gagal model. emu_ArraysSetUseGPU badannya memang hanya
// store byte useGPUForArrays: byte itu dibaca kedua sisi
// sesudah tiap nilai (termasuk >1) dan global tetangga
// dibuktikan utuh, jadi store-nya teramati penuh, bukan
// klaim vakum.
//
// Alasan termurah sesudah wave43: fixture-nya fabrikasi
// ArrayState 0xE0 + seeding global wave19 + GOT-patch
// wave43, tanpa file/JNI/konteks GL/infra baru, payoff
// 12 simbol sekaligus menutup sisa ImplArrays.cpp.
// Pembanding yang ditolak: skeleton Rs* preset-view/
// error (state _ZL PresetViews/NumPresetViews/
// CurrentPresetView orig tidak ter-seed lewat dlsym,
// psPathnameCreate 4-byte stub divergen dari reversed,
// CMemoryMgr + file-interface + engine-string-fn lebih
// mahal per simbol), baintogl/basprigl _rwOpenGLRaster*
// (state raster/GL hidup, sink GL jauh lebih banyak per
// simbol), ImplShader/EmuShader AssignShader/Select
// (shader closet + compile + lighting hidup),
// RQES2Texture/RQES2Shader (objek texture/shader +
// cache hidup), CGlass/C3dMarkers/CMirrors (dunia/
// render hidup, bukan sink tunggal yang bisa dipatch),
// CCheat kendaraan (tail-branch tanpa slot GOT, alasan
// wave39-43), NVEvent (nama storage slot rev belum
// terverifikasi, alasan wave37), RwIm2D/CFont (alasan
// wave32/33), sisa jpeg controller (checkpoint pipeline
// hidup, alasan wave39), deflate/trees zlib (layout
// DeflateState rev tak kompatibel ABI), png_image_*
// (pipeline simplified-API + longjmp), layer mpg123 +
// OpenAL capture/source-v (state decoder/context hidup),
// NvAPKInit/Size/Close (JNIEnv hidup / stub divergen,
// alasan wave41), RQ Draw*/texture-target-shader/
// rqInit/SwapBuffers (alasan wave42), CdStream
// eecdstream_osw (thread/state cdstream), EmuRenderTarget/
// barstate (state GL/cache _ZL hidup), OALSource/
// OALBuffer (context OpenAL hidup), dan InteriorShop/
// BreakObject/clouds/fluff (dunia/render hidup).
//
// Klaim file ini: 12 simbol, 12 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// status-overrides.csv + seluruh native/tests/*.cpp saat
// file ini ditulis: sisa belum-terklaim 1.913 nama unik /
// 1.937 baris), dipanggil literal di body case-nya pada
// cabang pembentuk badannya:
//   w44_construct      SharedGPUResource::Construct 0x25004C
//   w44_draw_stored    emu_ArraysDrawStored         0x2503B8
//   w44_draw           ArrayState::Draw             0x2503BC
//   w44_draw_separate  emu_ArraysDrawStoredSeparate 0x2504A0
//   w44_draw_with_index ArrayState::DrawWithIndex   0x2504B0
//   w44_draw_current   emu_ArraysDrawCurrent        0x2505C0
//   w44_set_use_gpu    emu_ArraysSetUseGPU          0x250618
//   w44_share_resource emu_ArraysShareResource      0x250628
//   w44_setup_vertex   ArrayState::SetupVertexState 0x2509E4
//   w44_setup_draw     ArrayState::SetupDrawState   0x250AC8
//   w44_shared_ctor    SharedGPUResource::SharedGPUResource
//                                                   0x250BC0
//   w44_force_dealloc  PreallocatedBuffers::ForceDeallocate
//                                                   0x250CA0
//
// Cakupan cabang:
// - Construct: list kosong (Update indeks lalu vertex
//   ukuran 0, firstArray bersih, refcount/bufferSource
//   utuh); 3 node packing back-to-front (node pertama di
//   offset tertinggi), node vertexCount=0 dihitung total
//   tapi tidak disalin/di-rebase (celah 16 byte di awal),
//   indexPtr null me-reserve ruang indeks tanpa menulis
//   (indexGPUOffset utuh), stride atribut ditimpa hanya
//   bila stride atribut0 nol, offset atribut di-rebase
//   per node, GPUresource=this, isCopy free+null
//   index/vertex, slice staging terdefinisi persis pola
//   sumber, urutan Update indeks sebelum vertex.
// - DrawStored/Draw/DrawSeparate/DrawWithIndex/
//   DrawCurrent: gerbang sharingGPUResource (nol sink,
//   state utuh), indexed GPU (offset indexGPUOffset)
//   vs CPU (offset null), non-indexed, pemetaan mode
//   GL 0..8+100 -> RQ {0,4,0,5,0,1,2,3,0,0}, handle
//   tertukar DrawStoredSeparate (vertex dari handle
//   kedua, indeks dari pertama, termasuk handle indeks
//   0 -> non-indexed vertexCount), DrawWithIndex other
//   null (count diabaikan), offset other GPU + start<<1
//   (wrap uint32 pada start<<1, offset 64-bit utuh),
//   staticState DrawCurrent di-seed per sisi.
// - SetUseGPU: nilai 0/1/2/255/0 terbaca persis di byte
//   useGPUForArrays kedua sisi, sharing/curGPUResource
//   utuh.
// - ShareResource: share=1/2 hanya menyimpan byte (nol
//   sink walau ukuran besar), share=0 dengan
//   curGPUResource null / firstArray null / ukuran tepat
//   0x4000 / ukuran wrap negatif (dua node 0x40000000)
//   tidak Construct dan pointer bertahan, ukuran
//   0x4002 Construct (Update persis, curGPUResource +
//   firstArray bersih, node ter-rebase).
// - SetupVertexState: stride atribut0 nol menimpa semua
//   stride, nonzero membiarkan; vertex GPU vs CPU
//   (ukuran vertexCount*vertexStride wrap uint32);
//   indeks dari other GPU/CPU (selalu 2 byte/indeks,
//   wrap), other null, dari this GPU/CPU, indexPtr null
//   tanpa sink indeks; RQSetDescription menerima desc
//   hasil mutasi persis; return selalu false.
// - SetupDrawState: komputasi flag penuh terhadap model
//   (texCoord enabled count4/lain + format Short/lain +
//   disabled, normal enabled UByte/lain/disabled, color
//   enabled/disabled, bone weight+indices count4/lain/
//   satu disabled, bit 0x180 selalu bersih) +
//   AssignShader(normal.enabled) persis.
// - SharedGPUResource ctor: pool ada (slot vertex/
//   indeks diambil berurutan, counter naik, nol Create,
//   referenceCount/firstArray sentinel utuh), counter
//   vertex/indeks mencapai 16 memensiunkan pool
//   (curPreallocSource null), pool null membuat pool
//   baru (16 Create indeks/vertex interleaved argumen
//   persis, slot 0 diambil, counter 1/1).
// - ForceDeallocate: cocok (Delete per slot cocok
//   interleaved, duplikat pointer di-Delete dua kali),
//   argumen null cocok slot null (Delete(nullptr) per
//   slot), purge saat numDeallocated==vertexBuffersUsed
//   (argumen diabaikan, indexBuffersUsed tidak dibaca,
//   panggilan berikut tidak purge lagi), wrap counter
//   INT_MAX->INT_MIN, tanpa cocok return false.
//
// Kalau slot GOT sink mana pun tidak ada di salah satu
// DSO (panggilan BL langsung / nama slot rev beda dari
// dua kandidat) atau global seeding tidak ter-resolve,
// setup gagal eksplisit: klaim tidak diturunkan ke bukti
// state-akhir saja dan simbol tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di
// perangkat (tugas worker: tulis saja, jangan
// build/run/commit); keberadaan slot GOT keempat belas
// sink di kedua DSO, nama slot rev-nya, dan resolusi
// global seeding di orig belum terverifikasi tanpa run.
// Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py. Case yang lulus
// menaikkan tepat simbol daftarnya; tidak ada yang
// verified karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <elf.h>
#include <initializer_list>
#include <string>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

namespace wave44 {

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string unum(unsigned long long v) {
    return std::to_string(v);
}
std::string hexBytes(const unsigned char* p, size_t n) {
    static const char* d = "0123456789abcdef";
    std::string s;
    for (size_t i = 0; i < n; ++i) {
        s += d[p[i] >> 4];
        s += d[p[i] & 15];
    }
    return s;
}
int countSink(const char* needle) {
    int n = 0;
    for (const auto& line : g_out)
        if (line.find(needle) != std::string::npos) ++n;
    return n;
}

// Layout TERAMATI ArrayState.h/SharedGPUResource.h.
struct Attr { // 0x14
    uint8_t enabled;
    uint8_t normalized;
    uint8_t pad[2];
    uint32_t count;
    uint32_t stride;
    uint32_t offset;
    int32_t format;
};
struct ArrayState { // 0xE0
    void* indexPtr;
    uint32_t indexType;
    uint32_t indexCount;
    uint32_t indexSize;
    uint32_t pad14;
    void* vertexPtr;
    uint32_t vertexBuffSize;
    uint32_t vertexCount;
    uint32_t vertexStride;
    uint8_t isCopy;
    uint8_t pad2D[3];
    void* GPUresource;
    void* nextGPUArray;
    uint64_t indexGPUOffset;
    Attr desc[7]; // 0x48
    void* state;  // 0xD8
};
struct SharedGPU { // 0x28
    int32_t referenceCount;
    uint32_t pad04;
    void* bufferSource;
    void* vertexGPU;
    void* indexGPU;
    ArrayState* firstArray;
};
struct Pool { // PreallocatedBuffers 0x110
    void* indexBuffers[16];
    void* vertexBuffers[16];
    int32_t vertexBuffersUsed;
    int32_t indexBuffersUsed;
    int32_t numDeallocated;
    uint32_t pad10C;
};
static_assert(sizeof(Attr) == 0x14 &&
              sizeof(ArrayState) == 0xE0 &&
              offsetof(ArrayState, desc) == 0x48 &&
              offsetof(ArrayState, state) == 0xD8 &&
              sizeof(SharedGPU) == 0x28 &&
              sizeof(Pool) == 0x110 &&
              offsetof(Pool, vertexBuffers) == 0x80 &&
              offsetof(Pool, vertexBuffersUsed) == 0x100);

// Buffer adapter + sentinel identitas.
unsigned char g_vtxA[0x5000];
unsigned char g_vtxB[256];
unsigned char g_idxA[256];
unsigned char g_idxB[256];
void* const kShader = reinterpret_cast<void*>(uintptr_t(0x5A000));
void* const kVgpuA = reinterpret_cast<void*>(uintptr_t(0xA1000));
void* const kIgpuA = reinterpret_cast<void*>(uintptr_t(0xA2000));
void* const kVgpuB = reinterpret_cast<void*>(uintptr_t(0xA3000));
void* const kIgpuB = reinterpret_cast<void*>(uintptr_t(0xA4000));
void* const kFirstSentinel =
    reinterpret_cast<void*>(uintptr_t(0x57A7E000));
void* const kStateSentinel =
    reinterpret_cast<void*>(uintptr_t(0x57A7E001));
void* const kPoolSentinelPtr =
    reinterpret_cast<void*>(uintptr_t(0x57A7E002));
void* kPoolSentinel() { return kPoolSentinelPtr; }
void* g_resPtr = nullptr;  // SharedGPU fabrikasi skrip ini
void* g_poolPtr = nullptr; // Pool fabrikasi skrip ini

void* ibId(int n) {
    return reinterpret_cast<void*>(uintptr_t(0x11000 + n * 0x10));
}
void* vbId(int n) {
    return reinterpret_cast<void*>(uintptr_t(0x12000 + n * 0x10));
}
std::string tagPtr(const void* p) {
    if (!p) return "null";
    if (p == g_vtxA) return "VTXA";
    if (p == g_vtxB) return "VTXB";
    if (p == g_idxA) return "IDXA";
    if (p == g_idxB) return "IDXB";
    if (p == kShader) return "SHADER";
    if (p == kVgpuA) return "VGPU_A";
    if (p == kIgpuA) return "IGPU_A";
    if (p == kVgpuB) return "VGPU_B";
    if (p == kIgpuB) return "IGPU_B";
    if (p == kFirstSentinel) return "FIRST";
    if (p == kStateSentinel) return "STATEPTR";
    if (p == kPoolSentinelPtr) return "POOLSENT";
    if (g_resPtr && p == g_resPtr) return "RES";
    if (g_poolPtr && p == g_poolPtr) return "POOL";
    uintptr_t v = reinterpret_cast<uintptr_t>(p);
    if (v >= 0x11000 && v < 0x11000 + 32 * 0x10 &&
        (v & 0xF) == 0)
        return "IB#" + num((long long)((v - 0x11000) / 0x10));
    if (v >= 0x12000 && v < 0x12000 + 32 * 0x10 &&
        (v & 0xF) == 0)
        return "VB#" + num((long long)((v - 0x12000) / 0x10));
    return "BADPTR";
}
std::string tagOrNonNull(const void* p) {
    if (!p) return "null";
    std::string t = tagPtr(p);
    return t == "BADPTR" ? "NONNULL" : t;
}

// Preset perekam (definisi di header file).
int g_ibCreateN = 0;
int g_vbCreateN = 0;
std::vector<unsigned char> g_ibData;
std::vector<unsigned char> g_vbData;
void resetRun() {
    g_out.clear();
    g_ibCreateN = 0;
    g_vbCreateN = 0;
    g_ibData.clear();
    g_vbData.clear();
    g_resPtr = nullptr;
    g_poolPtr = nullptr;
    for (size_t i = 0; i < sizeof g_vtxA; ++i)
        g_vtxA[i] = (unsigned char)(i * 3 + 1);
    for (size_t i = 0; i < sizeof g_vtxB; ++i)
        g_vtxB[i] = (unsigned char)(0x80 + i);
    for (size_t i = 0; i < sizeof g_idxA; ++i)
        g_idxA[i] = (unsigned char)(0x40 + i);
    for (size_t i = 0; i < sizeof g_idxB; ++i)
        g_idxB[i] = (unsigned char)(0x60 + i);
}

// Perekam sink producer RQ*/AssignShader.
void recVBSet(void* buffer) {
    out("VBSet(" + tagPtr(buffer) + ")");
}
void recVBCPU(const void* data, uint32_t size,
              void (*callback)()) {
    out("VBCPU(" + tagPtr(data) + ",size=" + unum(size) +
        ",cb=" + (callback ? "NONNULL" : "null") + ")");
}
void recIBSet(void* buffer) {
    out("IBSet(" + tagPtr(buffer) + ")");
}
void recIBCPU(const void* data, uint32_t size) {
    out("IBCPU(" + tagPtr(data) + ",size=" + unum(size) + ")");
}
void recSetDesc(const void* desc) {
    const Attr* a = static_cast<const Attr*>(desc);
    std::string s = "RQSetDescription(attrs=[";
    for (int i = 0; i < 7; ++i) {
        if (i) s += ";";
        s += num(a[i].enabled) + "," + num(a[i].normalized) +
             "," + unum(a[i].count) + "," + unum(a[i].stride) +
             "," + unum(a[i].offset) + "," + num(a[i].format);
    }
    out(s + "])");
}
void recDrawIndexed(void* shader, int32_t mode, uint32_t count,
                    void* offset) {
    out("RQDrawIndexed(" + tagPtr(shader) +
        ",mode=" + num(mode) + ",count=" + unum(count) +
        ",off=" +
        unum((unsigned long long)reinterpret_cast<uintptr_t>(
            offset)) +
        ")");
}
void recDrawNonIndexed(void* shader, int32_t mode,
                       uint32_t first, uint32_t count) {
    out("RQDrawNonIndexed(" + tagPtr(shader) +
        ",mode=" + num(mode) + ",first=" + unum(first) +
        ",count=" + unum(count) + ")");
}
void recAssignShader(bool force) {
    out("AssignShader(" + num(force ? 1 : 0) + ")");
}
void recIBUpdate(void* self, const void* data, uint32_t size) {
    if (data)
        g_ibData.assign(
            static_cast<const unsigned char*>(data),
            static_cast<const unsigned char*>(data) + size);
    else
        g_ibData.clear();
    out("IBUpdate(" + tagPtr(self) + ",size=" + unum(size) +
        ")");
}
void recVBUpdate(void* self, const void* data, uint32_t size) {
    if (data)
        g_vbData.assign(
            static_cast<const unsigned char*>(data),
            static_cast<const unsigned char*>(data) + size);
    else
        g_vbData.clear();
    out("VBUpdate(" + tagPtr(self) + ",size=" + unum(size) +
        ")");
}
void* recIBCreate(int32_t format, const void* data,
                  uint32_t size) {
    void* id = ibId(g_ibCreateN++);
    out("IBCreate(fmt=" + num(format) + "," + tagPtr(data) +
        ",size=" + unum(size) + ")->" + tagPtr(id));
    return id;
}
void* recVBCreate(const void* data, uint32_t size) {
    void* id = vbId(g_vbCreateN++);
    out("VBCreate(" + tagPtr(data) + ",size=" + unum(size) +
        ")->" + tagPtr(id));
    return id;
}
void recIBDelete(void* buffer) {
    out("IBDelete(" + tagPtr(buffer) + ")");
}
void recVBDelete(void* buffer) {
    out("VBDelete(" + tagPtr(buffer) + ")");
}

// Slice staging terdefinisi vs pola model (oracle).
bool sliceEq(const std::vector<unsigned char>& data, size_t off,
             const unsigned char* want, size_t n) {
    return off + n <= data.size() &&
           std::memcmp(data.data() + off, want, n) == 0;
}

// ------------------------------------------------------- GOT perekam
// Slot GOT DT_JMPREL per nama simbol (pola wave41-43).
void** findGotSlot(void* fnPtr, const char* name) {
    Dl_info info{};
    if (!fnPtr || !dladdr(fnPtr, &info) || !info.dli_fbase)
        return nullptr;
    uintptr_t base = reinterpret_cast<uintptr_t>(info.dli_fbase);
    const auto* eh = reinterpret_cast<const Elf64_Ehdr*>(base);
    if (std::memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0)
        return nullptr;
    const Elf64_Dyn* dyn = nullptr;
    for (int i = 0; i < eh->e_phnum; ++i) {
        const auto* ph = reinterpret_cast<const Elf64_Phdr*>(
            base + eh->e_phoff + i * eh->e_phentsize);
        if (ph->p_type == PT_DYNAMIC)
            dyn = reinterpret_cast<const Elf64_Dyn*>(base +
                                                     ph->p_vaddr);
    }
    if (!dyn) return nullptr;
    uintptr_t jmprel = 0, symtab = 0, strtab = 0;
    size_t pltrelsz = 0;
    for (const Elf64_Dyn* d = dyn; d->d_tag != DT_NULL; ++d) {
        if (d->d_tag == DT_JMPREL) jmprel = base + d->d_un.d_ptr;
        if (d->d_tag == DT_PLTRELSZ) pltrelsz = d->d_un.d_val;
        if (d->d_tag == DT_SYMTAB) symtab = base + d->d_un.d_ptr;
        if (d->d_tag == DT_STRTAB) strtab = base + d->d_un.d_ptr;
    }
    if (!jmprel || !symtab || !strtab) return nullptr;
    for (size_t off = 0; off + sizeof(Elf64_Rela) <= pltrelsz;
         off += sizeof(Elf64_Rela)) {
        const auto* rel =
            reinterpret_cast<const Elf64_Rela*>(jmprel + off);
        unsigned sym = ELF64_R_SYM(rel->r_info);
        const auto* s = reinterpret_cast<const Elf64_Sym*>(
            symtab + sym * sizeof(Elf64_Sym));
        const char* symName =
            reinterpret_cast<const char*>(strtab + s->st_name);
        if (std::strcmp(symName, name) == 0)
            return reinterpret_cast<void**>(base + rel->r_offset);
    }
    return nullptr;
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

// Global yang di-seed per sisi (nama pola wave19/42).
struct Globals {
    uint8_t* sharing[2] = {};
    uint8_t* useGPU[2] = {};
    void** curGPU[2] = {};
    void** curPrealloc[2] = {};
    ArrayState* staticState[2] = {};
    uint32_t* shaderFlags[2] = {};
    uint32_t* emuFlags[2] = {};
    void** curSelected[2] = {};
    // Nilai awal untuk restore di akhir case.
    uint8_t savedSharing[2] = {};
    uint8_t savedUseGPU[2] = {};
    void* savedCurGPU[2] = {};
    void* savedCurPrealloc[2] = {};
    unsigned char savedStatic[2][sizeof(ArrayState)] = {};
    uint32_t savedShaderFlags[2] = {};
    uint32_t savedEmuFlags[2] = {};
    void* savedCurSelected[2] = {};
    bool resolved = false;

    template <typename T>
    T* pick(dt::Ctx& c, int side, const char* name) {
        return side ? c.rev<T*>(name) : c.orig<T*>(name);
    }
    bool resolve(dt::Ctx& c) {
        for (int side = 0; side < 2; ++side) {
            sharing[side] =
                pick<uint8_t>(c, side, "sharingGPUResource");
            useGPU[side] =
                pick<uint8_t>(c, side, "useGPUForArrays");
            curGPU[side] = pick<void*>(c, side, "curGPUResource");
            curPrealloc[side] =
                pick<void*>(c, side, "curPreallocSource");
            staticState[side] =
                pick<ArrayState>(c, side, "staticState");
            shaderFlags[side] =
                pick<uint32_t>(c, side, "curShaderStateFlags");
            emuFlags[side] =
                pick<uint32_t>(c, side, "curEmulatorStateFlags");
            curSelected[side] = pick<void*>(
                c, side, "_ZN9EmuShader17curSelectedShaderE");
            if (!sharing[side] || !useGPU[side] ||
                !curGPU[side] || !curPrealloc[side] ||
                !staticState[side] || !shaderFlags[side] ||
                !emuFlags[side] || !curSelected[side]) {
                c.check(false,
                        side ? "w44 global rev tidak ter-resolve"
                             : "w44 global orig tidak ter-resolve");
                return false;
            }
            savedSharing[side] = *sharing[side];
            savedUseGPU[side] = *useGPU[side];
            savedCurGPU[side] = *curGPU[side];
            savedCurPrealloc[side] = *curPrealloc[side];
            std::memcpy(savedStatic[side], staticState[side],
                        sizeof(ArrayState));
            savedShaderFlags[side] = *shaderFlags[side];
            savedEmuFlags[side] = *emuFlags[side];
            savedCurSelected[side] = *curSelected[side];
        }
        resolved = true;
        return true;
    }
    // Seed dasar tiap skrip: nilai dikenal, bukan asumsi
    // nilai awal (ctor orig jalan saat dlopen, rev tidak).
    void seedBase(int side) {
        *sharing[side] = 0;
        *useGPU[side] = 0;
        *curGPU[side] = nullptr;
        *curPrealloc[side] = nullptr;
        std::memset(staticState[side], 0x5A, sizeof(ArrayState));
        *shaderFlags[side] = 0;
        *emuFlags[side] = 0;
        *curSelected[side] = kShader;
    }
    void restore() {
        if (!resolved) return;
        for (int side = 0; side < 2; ++side) {
            *sharing[side] = savedSharing[side];
            *useGPU[side] = savedUseGPU[side];
            *curGPU[side] = savedCurGPU[side];
            *curPrealloc[side] = savedCurPrealloc[side];
            std::memcpy(staticState[side], savedStatic[side],
                        sizeof(ArrayState));
            *shaderFlags[side] = savedShaderFlags[side];
            *emuFlags[side] = savedEmuFlags[side];
            *curSelected[side] = savedCurSelected[side];
        }
        resolved = false;
    }
};

Globals* g_glob = nullptr;
struct Sides {
    std::vector<GotPatch> patches;
    Globals g;
    ~Sides() {
        for (auto& p : patches) p.restore();
        g.restore();
    }
};

using ConstructFn = void (*)(SharedGPU*);
using DrawStoredFn = void (*)(uint64_t, uint32_t);
using DrawFn = void (*)(ArrayState*, uint32_t);
using DrawSeparateFn = void (*)(uint64_t, uint64_t, uint32_t,
                                uint32_t, uint32_t);
using DrawWithIndexFn = void (*)(ArrayState*, ArrayState*,
                                 uint32_t, uint32_t, uint32_t);
using DrawCurrentFn = void (*)(uint32_t);
using SetUseGPUFn = void (*)(uint8_t);
using ShareResourceFn = void (*)(uint8_t);
using SetupVertexFn = bool (*)(ArrayState*, ArrayState*, bool);
using SetupDrawFn = void (*)(ArrayState*);
using SharedCtorFn = void (*)(SharedGPU*);
using ForceDeallocFn = bool (*)(Pool*, void*, void*);

struct Fns {
    ConstructFn construct[2];
    DrawStoredFn drawStored[2];
    DrawFn draw[2];
    DrawSeparateFn drawSeparate[2];
    DrawWithIndexFn drawWithIndex[2];
    DrawCurrentFn drawCurrent[2];
    SetUseGPUFn setUseGPU[2];
    ShareResourceFn shareResource[2];
    SetupVertexFn setupVertex[2];
    SetupDrawFn setupDraw[2];
    SharedCtorFn sharedCtor[2];
    ForceDeallocFn forceDealloc[2];
};

// Patch keempat belas slot sink kedua DSO; anchor =
// ArrayState::Draw per sisi (setup, klaimnya di case
// w44_draw). Nama slot orig = mangled sink; rev =
// "rev_<mangled>", fallback mangled polos.
bool setup(dt::Ctx& c, Sides& s, Fns& f) {
    if (!c.pair("_ZN17SharedGPUResource9ConstructEv",
                f.construct[0], f.construct[1]) ||
        !c.pair("_Z20emu_ArraysDrawStoredyj", f.drawStored[0],
                f.drawStored[1]) ||
        !c.pair("_ZN10ArrayState4DrawEj", f.draw[0], f.draw[1]) ||
        !c.pair("_Z28emu_ArraysDrawStoredSeparateyyjjj",
                f.drawSeparate[0], f.drawSeparate[1]) ||
        !c.pair("_ZN10ArrayState13DrawWithIndexEPS_jjj",
                f.drawWithIndex[0], f.drawWithIndex[1]) ||
        !c.pair("_Z21emu_ArraysDrawCurrentj", f.drawCurrent[0],
                f.drawCurrent[1]) ||
        !c.pair("_Z19emu_ArraysSetUseGPUh", f.setUseGPU[0],
                f.setUseGPU[1]) ||
        !c.pair("_Z23emu_ArraysShareResourceh",
                f.shareResource[0], f.shareResource[1]) ||
        !c.pair("_ZN10ArrayState16SetupVertexStateEPS_b",
                f.setupVertex[0], f.setupVertex[1]) ||
        !c.pair("_ZN10ArrayState14SetupDrawStateEv",
                f.setupDraw[0], f.setupDraw[1]) ||
        !c.pair("_ZN17SharedGPUResourceC2Ev", f.sharedCtor[0],
                f.sharedCtor[1]) ||
        !c.pair("_ZN19PreallocatedBuffers15ForceDeallocate"
                "EP13RQIndexBufferP14RQVertexBuffer",
                f.forceDealloc[0], f.forceDealloc[1]))
        return false;
    if (!s.g.resolve(c)) return false;
    g_glob = &s.g;
    struct Sink {
        const char* mangled;
        void* fn;
    };
    const Sink sinks[] = {
        {"_ZN14RQVertexBuffer3SetEPS_",
         reinterpret_cast<void*>(&recVBSet)},
        {"_ZN14RQVertexBuffer3SetEPKvjPFvvE",
         reinterpret_cast<void*>(&recVBCPU)},
        {"_ZN13RQIndexBuffer3SetEPS_",
         reinterpret_cast<void*>(&recIBSet)},
        {"_ZN13RQIndexBuffer3SetEPKvj",
         reinterpret_cast<void*>(&recIBCPU)},
        {"_Z16RQSetDescriptionRK25RQVertexBufferDescription",
         reinterpret_cast<void*>(&recSetDesc)},
        {"_Z13RQDrawIndexedP8RQShader10RQDrawModejPv",
         reinterpret_cast<void*>(&recDrawIndexed)},
        {"_Z16RQDrawNonIndexedP8RQShader10RQDrawModejj",
         reinterpret_cast<void*>(&recDrawNonIndexed)},
        {"_ZN9EmuShader12AssignShaderEb",
         reinterpret_cast<void*>(&recAssignShader)},
        {"_ZN13RQIndexBuffer6UpdateEPKvj",
         reinterpret_cast<void*>(&recIBUpdate)},
        {"_ZN14RQVertexBuffer6UpdateEPKvj",
         reinterpret_cast<void*>(&recVBUpdate)},
        {"_ZN13RQIndexBuffer6CreateE19RQIndexBufferFormatPKvj",
         reinterpret_cast<void*>(&recIBCreate)},
        {"_ZN14RQVertexBuffer6CreateEPKvj",
         reinterpret_cast<void*>(&recVBCreate)},
        {"_ZN13RQIndexBuffer6DeleteEPS_",
         reinterpret_cast<void*>(&recIBDelete)},
        {"_ZN14RQVertexBuffer6DeleteEPS_",
         reinterpret_cast<void*>(&recVBDelete)},
    };
    bool ok = true;
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : sinks) {
            void* anchor = reinterpret_cast<void*>(f.draw[side]);
            void** slot = nullptr;
            if (side) {
                std::string revName =
                    std::string("rev_") + sink.mangled;
                slot = findGotSlot(anchor, revName.c_str());
                if (!slot) slot = findGotSlot(anchor, sink.mangled);
            } else {
                slot = findGotSlot(anchor, sink.mangled);
            }
            c.check(slot != nullptr,
                    (std::string("w44 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.mangled)
                        .c_str());
            if (!slot) {
                ok = false;
                continue;
            }
            bool dup = false;
            for (auto& p : s.patches)
                if (p.slot == slot) dup = true;
            if (dup) continue;
            s.patches.emplace_back();
            if (!s.patches.back().apply(slot, sink.fn)) ok = false;
        }
    }
    c.check(ok, "w44 GOT patch producer RQ*/AssignShader");
    return ok;
}

// ------------------------------------------------------ fabrikasi
// VAT: Position0 TexCoord1 Normal2 Color3 BoneWeight4
// BoneIndices5 Color2 6. VAF: Float0 Byte1 UByte2 Short3.
void seedDesc(ArrayState& st, uint32_t stride0) {
    for (int i = 0; i < 7; ++i) {
        st.desc[i].enabled = (i % 2 == 0) ? 1 : 0;
        st.desc[i].normalized = (uint8_t)(i & 1);
        st.desc[i].pad[0] = (uint8_t)(0xA0 + i);
        st.desc[i].pad[1] = (uint8_t)(0xB0 + i);
        st.desc[i].count = 10 + (uint32_t)i;
        st.desc[i].stride = i == 0 ? stride0 : 100 + (uint32_t)i;
        st.desc[i].offset = 1000 + (uint32_t)i;
        st.desc[i].format = i % 6;
    }
}
ArrayState makeState() {
    ArrayState st;
    std::memset(&st, 0x5A, sizeof st);
    st.indexPtr = g_idxA;
    st.indexType = 0x1403;
    st.indexCount = 6;
    st.indexSize = 12;
    st.vertexPtr = g_vtxA;
    st.vertexBuffSize = 64;
    st.vertexCount = 4;
    st.vertexStride = 16;
    st.isCopy = 0;
    st.GPUresource = nullptr;
    st.nextGPUArray = nullptr;
    st.indexGPUOffset = 0x777;
    seedDesc(st, 16);
    st.state = kStateSentinel;
    return st;
}
SharedGPU makeRes(ArrayState* first) {
    SharedGPU res;
    std::memset(&res, 0x5A, sizeof res);
    res.referenceCount = 77;
    res.bufferSource = kPoolSentinel();
    res.vertexGPU = kVgpuA;
    res.indexGPU = kIgpuA;
    res.firstArray = first;
    return res;
}
std::string stateLog(const char* name, const ArrayState& st) {
    std::string s = std::string(name) + "(idx=" +
                    tagPtr(st.indexPtr) +
                    ",icount=" + unum(st.indexCount) +
                    ",vtx=" + tagPtr(st.vertexPtr) +
                    ",vsize=" + unum(st.vertexBuffSize) +
                    ",vcount=" + unum(st.vertexCount) +
                    ",vstride=" + unum(st.vertexStride) +
                    ",copy=" + num(st.isCopy) +
                    ",gpu=" + tagOrNonNull(st.GPUresource) +
                    ",next=" + tagOrNonNull(st.nextGPUArray) +
                    ",ioff=" + unum(st.indexGPUOffset) +
                    ",strides=[";
    for (int i = 0; i < 7; ++i) {
        if (i) s += ",";
        s += unum(st.desc[i].stride);
    }
    s += "],offsets=[";
    for (int i = 0; i < 7; ++i) {
        if (i) s += ",";
        s += unum(st.desc[i].offset);
    }
    s += "],pads=";
    for (int i = 0; i < 7; ++i)
        s += hexBytes(st.desc[i].pad, 2);
    return s + ",state=" + tagPtr(st.state) + ")";
}
std::string resLog(const SharedGPU& res) {
    return "res(ref=" + num(res.referenceCount) +
           ",src=" + tagOrNonNull(res.bufferSource) +
           ",vgpu=" + tagPtr(res.vertexGPU) +
           ",igpu=" + tagPtr(res.indexGPU) +
           ",first=" + tagOrNonNull(res.firstArray) + ")";
}
std::string poolLog(const Pool& pool) {
    std::string s = "pool(ib=[";
    for (int i = 0; i < 16; ++i) {
        if (i) s += ",";
        s += tagPtr(pool.indexBuffers[i]);
    }
    s += "],vb=[";
    for (int i = 0; i < 16; ++i) {
        if (i) s += ",";
        s += tagPtr(pool.vertexBuffers[i]);
    }
    return s + "],vused=" + num(pool.vertexBuffersUsed) +
           ",iused=" + num(pool.indexBuffersUsed) +
           ",ndealloc=" + num(pool.numDeallocated) + ")";
}
Pool makePool() {
    Pool pool;
    std::memset(&pool, 0x5A, sizeof pool);
    for (int i = 0; i < 16; ++i) {
        pool.indexBuffers[i] = ibId(i);
        pool.vertexBuffers[i] = vbId(i);
    }
    pool.vertexBuffersUsed = 0;
    pool.indexBuffersUsed = 0;
    pool.numDeallocated = 0;
    return pool;
}

// Jalankan skrip yang sama di kedua sisi, bandingkan log
// gabungan persis + model substring wajib (anti no-op).
template <typename F>
void script(dt::Ctx& c, std::initializer_list<const char*> want,
            const char* what, F&& fn) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        resetRun();
        g_glob->seedBase(side);
        fn(side);
        logs[side] = g_out;
    }
    if (logs[0] != logs[1]) {
        size_t i = 0;
        while (i < logs[0].size() && i < logs[1].size() &&
               logs[0][i] == logs[1][i])
            ++i;
        std::string msg = std::string(what) + " log beda @" +
                          num((long long)i) + " orig=" +
                          (i < logs[0].size() ? logs[0][i]
                                              : "<habis>") +
                          " rev=" +
                          (i < logs[1].size() ? logs[1][i]
                                              : "<habis>");
        c.check(false, msg.c_str());
        return;
    }
    std::string joined;
    for (const auto& line : logs[0]) joined += line + "\n";
    for (const char* w : want) {
        if (joined.find(w) == std::string::npos) {
            c.check(false,
                    (std::string(what) + " model hilang: " + w)
                        .c_str());
            return;
        }
    }
    c.check(true, what);
}

} // namespace wave44

// ------------------------------------------------------------- cases
DT_TEST(wave44, w44_construct,
        "_ZN17SharedGPUResource9ConstructEv") {
    using namespace wave44;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    // List kosong: Update indeks lalu vertex ukuran 0.
    script(c,
           {"IBUpdate(IGPU_A,size=0)", "VBUpdate(VGPU_A,size=0)",
            "res(ref=77,src=POOLSENT,vgpu=VGPU_A,igpu=IGPU_A,"
            "first=null)"},
           "w44 construct empty", [&](int side) {
               SharedGPU res = makeRes(nullptr);
               g_resPtr = &res;
               f.construct[side](&res);
               out(resLog(res));
           });
    // 3 node: packing back-to-front + quirk vertexCount=0
    // / indexPtr null / isCopy (model di header file).
    script(c,
           {"IBUpdate(IGPU_A,size=18)", "VBUpdate(VGPU_A,size=64)",
            "slices=1,1,1,1", "first=null"},
           "w44 construct pack", [&](int side) {
               ArrayState n1 = makeState();
               n1.vertexBuffSize = 20;
               n1.vertexCount = 2;
               n1.vertexStride = 10;
               n1.indexCount = 3;
               seedDesc(n1, 0);
               ArrayState n2 = makeState();
               n2.vertexPtr = g_vtxB;
               n2.vertexBuffSize = 16;
               n2.vertexCount = 0;
               n2.vertexStride = 8;
               n2.indexPtr = nullptr;
               n2.indexCount = 2;
               n2.indexGPUOffset = 888;
               seedDesc(n2, 5);
               for (int i = 0; i < 7; ++i) {
                   n2.desc[i].stride = 200 + (uint32_t)i;
                   n2.desc[i].offset = 2000 + (uint32_t)i;
               }
               ArrayState n3 = makeState();
               unsigned char* n3vtx =
                   (unsigned char*)std::malloc(5);
               unsigned char* n3idx =
                   (unsigned char*)std::malloc(8);
               for (int i = 0; i < 5; ++i)
                   n3vtx[i] = (unsigned char)(0xC0 + i);
               for (int i = 0; i < 8; ++i)
                   n3idx[i] = (unsigned char)(0xE0 + i);
               unsigned char wantV3[5], wantI3[8];
               std::memcpy(wantV3, n3vtx, 5);
               std::memcpy(wantI3, n3idx, 8);
               n3.vertexPtr = n3vtx;
               n3.vertexBuffSize = 5;
               n3.vertexCount = 1;
               n3.vertexStride = 5;
               n3.indexPtr = n3idx;
               n3.indexCount = 4;
               n3.isCopy = 1;
               seedDesc(n3, 0);
               n1.nextGPUArray = &n2;
               n2.nextGPUArray = &n3;
               n3.nextGPUArray = nullptr;
               SharedGPU res = makeRes(&n1);
               g_resPtr = &res;
               f.construct[side](&res);
               // Daerah terdefinisi: vb[16..21)=n3,
               // vb[32..52)=n1 (vtxA pola), ib[0..8)=n3,
               // ib[12..18)=n1 (idxA pola). Celah/padding
               // tak-tertulis tidak dibandingkan.
               out("slices=" +
                   num(sliceEq(g_vbData, 16, wantV3, 5)) + "," +
                   num(sliceEq(g_vbData, 32, g_vtxA, 20)) + "," +
                   num(sliceEq(g_ibData, 0, wantI3, 8)) + "," +
                   num(sliceEq(g_ibData, 12, g_idxA, 6)));
               out(stateLog("n1", n1));
               out(stateLog("n2", n2));
               out(stateLog("n3", n3));
               out(resLog(res));
           });
    // Satu node exact-align, stride0 nonzero utuh.
    script(c,
           {"IBUpdate(IGPU_A,size=4)", "VBUpdate(VGPU_A,size=16)",
            "slices=1,1", "strides=[16,101,102,103,104,105,106]"},
           "w44 construct single", [&](int side) {
               ArrayState n1 = makeState();
               n1.vertexBuffSize = 16;
               n1.vertexCount = 1;
               n1.indexCount = 2;
               SharedGPU res = makeRes(&n1);
               g_resPtr = &res;
               f.construct[side](&res);
               out("slices=" +
                   num(sliceEq(g_vbData, 0, g_vtxA, 16)) + "," +
                   num(sliceEq(g_ibData, 0, g_idxA, 4)));
               out(stateLog("n1", n1));
               out(resLog(res));
           });
}

DT_TEST(wave44, w44_draw_stored, "_Z20emu_ArraysDrawStoredyj") {
    using namespace wave44;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    // Indexed CPU: tail-branch meneruskan handle+mode.
    script(c,
           {"VBCPU(VTXA,size=64,cb=null)", "IBCPU(IDXA,size=12)",
            "AssignShader(1)",
            "RQDrawIndexed(SHADER,mode=0,count=6,off=0)"},
           "w44 draw_stored indexed", [&](int side) {
               ArrayState st = makeState();
               st.desc[2].enabled = 1; // Normal
               st.desc[2].format = 2;  // UByte
               f.drawStored[side](
                   (uint64_t)(uintptr_t)&st, 4);
               out(stateLog("st", st));
           });
    script(c, {"RQDrawNonIndexed(SHADER,mode=1,first=0,count=4)",
               "AssignShader(0)"},
           "w44 draw_stored nonindexed", [&](int side) {
               ArrayState st = makeState();
               st.indexCount = 0;
               st.desc[2].enabled = 0;
               f.drawStored[side](
                   (uint64_t)(uintptr_t)&st, 5);
           });
    // Gerbang sharing: nol sink, state utuh.
    script(c, {"sinks=0", "strides=[0,101,102,103,104,105,106]"},
           "w44 draw_stored sharing", [&](int side) {
               *s.g.sharing[side] = 1;
               ArrayState st = makeState();
               seedDesc(st, 0);
               int before = (int)g_out.size();
               f.drawStored[side](
                   (uint64_t)(uintptr_t)&st, 4);
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out(stateLog("st", st));
           });
}

DT_TEST(wave44, w44_draw, "_ZN10ArrayState4DrawEj") {
    using namespace wave44;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    // Sapuan pemetaan mode GL->RQ, non-indexed.
    script(c,
           {"RQDrawNonIndexed(SHADER,mode=4,first=0,count=4)",
            "RQDrawNonIndexed(SHADER,mode=5,first=0,count=4)",
            "RQDrawNonIndexed(SHADER,mode=1,first=0,count=4)",
            "RQDrawNonIndexed(SHADER,mode=2,first=0,count=4)",
            "RQDrawNonIndexed(SHADER,mode=3,first=0,count=4)",
            "RQDrawNonIndexed(SHADER,mode=0,first=0,count=4)"},
           "w44 draw modes", [&](int side) {
               ArrayState st = makeState();
               st.indexCount = 0;
               for (uint32_t mode :
                    {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 100u})
                   f.draw[side](&st, mode);
           });
    // Indexed GPU: VB/IB GPU + offset indexGPUOffset.
    script(c,
           {"VBSet(VGPU_A)", "IBSet(IGPU_A)",
            "RQDrawIndexed(SHADER,mode=3,count=9,off=64)"},
           "w44 draw indexed-gpu", [&](int side) {
               SharedGPU res = makeRes(nullptr);
               g_resPtr = &res;
               ArrayState st = makeState();
               st.GPUresource = &res;
               st.indexCount = 9;
               st.indexGPUOffset = 64;
               f.draw[side](&st, 7);
               out(stateLog("st", st));
           });
    // Indexed CPU: offset null walau indexGPUOffset terisi.
    script(c, {"RQDrawIndexed(SHADER,mode=5,count=6,off=0)"},
           "w44 draw indexed-cpu", [&](int side) {
               ArrayState st = makeState();
               f.draw[side](&st, 3);
           });
    script(c, {"sinks=0"}, "w44 draw sharing", [&](int side) {
        *s.g.sharing[side] = 200;
        ArrayState st = makeState();
        int before = (int)g_out.size();
        f.draw[side](&st, 4);
        out("sinks=" + num((long long)g_out.size() - before));
    });
}

DT_TEST(wave44, w44_draw_separate,
        "_Z28emu_ArraysDrawStoredSeparateyyjjj") {
    using namespace wave44;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    // Handle tertukar: vertex dari kedua, indeks dari
    // pertama (GPU, offset 0x20 + start3<<1 = 38).
    script(c,
           {"VBCPU(VTXB,size=56,cb=null)", "IBSet(IGPU_A)",
            "AssignShader(0)",
            "RQDrawIndexed(SHADER,mode=2,count=5,off=38)"},
           "w44 draw_separate gpu-index", [&](int side) {
               SharedGPU res = makeRes(nullptr);
               g_resPtr = &res;
               ArrayState idx = makeState();
               idx.GPUresource = &res;
               idx.indexCount = 11;
               idx.indexGPUOffset = 0x20;
               ArrayState vtx = makeState();
               vtx.vertexPtr = g_vtxB;
               vtx.vertexCount = 7;
               vtx.vertexStride = 8;
               vtx.desc[2].enabled = 0;
               f.drawSeparate[side](
                   (uint64_t)(uintptr_t)&idx,
                   (uint64_t)(uintptr_t)&vtx, 6, 3, 5);
               out(stateLog("vtx", vtx));
           });
    // Indeks CPU dari handle pertama.
    script(c,
           {"IBCPU(IDXB,size=22)",
            "RQDrawIndexed(SHADER,mode=0,count=5,off=6)"},
           "w44 draw_separate cpu-index", [&](int side) {
               ArrayState idx = makeState();
               idx.indexPtr = g_idxB;
               idx.indexCount = 11;
               ArrayState vtx = makeState();
               f.drawSeparate[side](
                   (uint64_t)(uintptr_t)&idx,
                   (uint64_t)(uintptr_t)&vtx, 4, 3, 5);
           });
    // Handle indeks 0: non-indexed, count diabaikan.
    script(c, {"RQDrawNonIndexed(SHADER,mode=1,first=0,count=7)"},
           "w44 draw_separate null-index", [&](int side) {
               ArrayState vtx = makeState();
               vtx.vertexCount = 7;
               f.drawSeparate[side](
                   0, (uint64_t)(uintptr_t)&vtx, 5, 3, 99);
           });
    script(c, {"sinks=0"}, "w44 draw_separate sharing",
           [&](int side) {
               *s.g.sharing[side] = 1;
               ArrayState idx = makeState();
               ArrayState vtx = makeState();
               int before = (int)g_out.size();
               f.drawSeparate[side](
                   (uint64_t)(uintptr_t)&idx,
                   (uint64_t)(uintptr_t)&vtx, 4, 0, 1);
               out("sinks=" +
                   num((long long)g_out.size() - before));
           });
}

DT_TEST(wave44, w44_draw_with_index,
        "_ZN10ArrayState13DrawWithIndexEPS_jjj") {
    using namespace wave44;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    // Other GPU: offset 64-bit + (start<<1 wrap uint32).
    script(c,
           {"IBSet(IGPU_B)",
            "RQDrawIndexed(SHADER,mode=4,count=13,"
            "off=4294967298)"},
           "w44 draw_with_index gpu", [&](int side) {
               SharedGPU res = makeRes(nullptr);
               res.vertexGPU = kVgpuB;
               res.indexGPU = kIgpuB;
               g_resPtr = &res;
               ArrayState other = makeState();
               other.GPUresource = &res;
               other.indexGPUOffset = 0x100000000ull;
               ArrayState st = makeState();
               f.drawWithIndex[side](&st, &other, 1,
                                     0x80000001u, 13);
           });
    // Other CPU: offset = (uint32)(start<<1).
    script(c,
           {"IBCPU(IDXB,size=14)",
            "RQDrawIndexed(SHADER,mode=0,count=2,"
            "off=2147483648)"},
           "w44 draw_with_index cpu", [&](int side) {
               ArrayState other = makeState();
               other.indexPtr = g_idxB;
               other.indexCount = 7;
               ArrayState st = makeState();
               f.drawWithIndex[side](&st, &other, 2,
                                     0xC0000000u, 2);
           });
    // Other null: count diabaikan, vertexCount digambar.
    script(c, {"RQDrawNonIndexed(SHADER,mode=3,first=0,count=9)"},
           "w44 draw_with_index null", [&](int side) {
               ArrayState st = makeState();
               st.vertexCount = 9;
               f.drawWithIndex[side](&st, nullptr, 7, 5, 99);
           });
    script(c, {"sinks=0"}, "w44 draw_with_index sharing",
           [&](int side) {
               *s.g.sharing[side] = 1;
               ArrayState other = makeState();
               ArrayState st = makeState();
               int before = (int)g_out.size();
               f.drawWithIndex[side](&st, &other, 4, 0, 1);
               out("sinks=" +
                   num((long long)g_out.size() - before));
           });
}

DT_TEST(wave44, w44_draw_current, "_Z21emu_ArraysDrawCurrentj") {
    using namespace wave44;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c,
           {"VBCPU(VTXA,size=64,cb=null)", "IBCPU(IDXA,size=12)",
            "RQDrawIndexed(SHADER,mode=0,count=6,off=0)"},
           "w44 draw_current indexed", [&](int side) {
               *s.g.staticState[side] = makeState();
               f.drawCurrent[side](4);
               out(stateLog("static", *s.g.staticState[side]));
           });
    script(c, {"RQDrawNonIndexed(SHADER,mode=2,first=0,count=3)"},
           "w44 draw_current nonindexed", [&](int side) {
               ArrayState st = makeState();
               st.indexCount = 0;
               st.vertexCount = 3;
               *s.g.staticState[side] = st;
               f.drawCurrent[side](6);
           });
    script(c, {"sinks=0"}, "w44 draw_current sharing",
           [&](int side) {
               *s.g.sharing[side] = 1;
               *s.g.staticState[side] = makeState();
               int before = (int)g_out.size();
               f.drawCurrent[side](4);
               out("sinks=" +
                   num((long long)g_out.size() - before));
               out(stateLog("static", *s.g.staticState[side]));
           });
}

DT_TEST(wave44, w44_set_use_gpu, "_Z19emu_ArraysSetUseGPUh") {
    using namespace wave44;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    script(c, {"useGPU=0,1,2,255,0 sharing=7 cur=RES sinks=0"},
           "w44 set_use_gpu values", [&](int side) {
               SharedGPU res = makeRes(nullptr);
               g_resPtr = &res;
               *s.g.sharing[side] = 7;
               *s.g.curGPU[side] = &res;
               int before = (int)g_out.size();
               std::string vals;
               for (uint8_t v : {(uint8_t)0, (uint8_t)1,
                                 (uint8_t)2, (uint8_t)255,
                                 (uint8_t)0}) {
                   f.setUseGPU[side](v);
                   if (!vals.empty()) vals += ",";
                   vals += num(*s.g.useGPU[side]);
               }
               out("useGPU=" + vals + " sharing=" +
                   num(*s.g.sharing[side]) + " cur=" +
                   tagPtr(*s.g.curGPU[side]) + " sinks=" +
                   num((long long)g_out.size() - before));
           });
}

DT_TEST(wave44, w44_share_resource,
        "_Z23emu_ArraysShareResourceh") {
    using namespace wave44;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    // share=1/2: hanya byte, nol sink walau ukuran besar.
    for (uint8_t share : {(uint8_t)1, (uint8_t)2}) {
        script(c, {"sinks=0", "cur=RES"},
               "w44 share_resource share", [&](int side) {
                   ArrayState n1 = makeState();
                   n1.vertexBuffSize = 0x8000;
                   SharedGPU res = makeRes(&n1);
                   g_resPtr = &res;
                   *s.g.curGPU[side] = &res;
                   int before = (int)g_out.size();
                   f.shareResource[side](share);
                   out("sharing=" + num(*s.g.sharing[side]) +
                       " cur=" + tagPtr(*s.g.curGPU[side]) +
                       " sinks=" +
                       num((long long)g_out.size() - before));
                   out(resLog(res));
               });
    }
    // share=0 cur null / firstArray null: tidak Construct.
    script(c, {"sharing=0 cur=null sinks=0"},
           "w44 share_resource cur-null", [&](int side) {
               *s.g.sharing[side] = 9;
               int before = (int)g_out.size();
               f.shareResource[side](0);
               out("sharing=" + num(*s.g.sharing[side]) +
                   " cur=" + tagPtr(*s.g.curGPU[side]) +
                   " sinks=" +
                   num((long long)g_out.size() - before));
           });
    script(c, {"sharing=0 cur=RES sinks=0", "first=null"},
           "w44 share_resource first-null", [&](int side) {
               SharedGPU res = makeRes(nullptr);
               g_resPtr = &res;
               *s.g.curGPU[side] = &res;
               int before = (int)g_out.size();
               f.shareResource[side](0);
               out("sharing=" + num(*s.g.sharing[side]) +
                   " cur=" + tagPtr(*s.g.curGPU[side]) +
                   " sinks=" +
                   num((long long)g_out.size() - before));
               out(resLog(res));
           });
    // Ukuran tepat 0x4000: tidak Construct, pointer bertahan.
    script(c, {"sharing=0 cur=RES sinks=0"},
           "w44 share_resource exact", [&](int side) {
               ArrayState n1 = makeState();
               n1.vertexPtr = nullptr;
               n1.vertexBuffSize = 0x3FF0;
               n1.vertexCount = 0;
               n1.indexCount = 8; // 0x3FF0 + 16 = 0x4000
               SharedGPU res = makeRes(&n1);
               g_resPtr = &res;
               *s.g.curGPU[side] = &res;
               int before = (int)g_out.size();
               f.shareResource[side](0);
               out("sharing=" + num(*s.g.sharing[side]) +
                   " cur=" + tagPtr(*s.g.curGPU[side]) +
                   " sinks=" +
                   num((long long)g_out.size() - before));
               out(stateLog("n1", n1));
               out(resLog(res));
           });
    // Ukuran wrap negatif: tidak Construct.
    script(c, {"sharing=0 cur=RES sinks=0"},
           "w44 share_resource wrap-neg", [&](int side) {
               ArrayState n1 = makeState();
               n1.vertexPtr = nullptr;
               n1.vertexBuffSize = 0x40000000u;
               n1.vertexCount = 0;
               n1.indexCount = 0;
               ArrayState n2 = n1;
               n1.nextGPUArray = &n2;
               SharedGPU res = makeRes(&n1);
               g_resPtr = &res;
               *s.g.curGPU[side] = &res;
               int before = (int)g_out.size();
               f.shareResource[side](0);
               out("sharing=" + num(*s.g.sharing[side]) +
                   " cur=" + tagPtr(*s.g.curGPU[side]) +
                   " sinks=" +
                   num((long long)g_out.size() - before));
               out(resLog(res));
           });
    // Ukuran 0x4002: Construct, cur + first bersih.
    script(c,
           {"IBUpdate(IGPU_A,size=2)", "VBUpdate(VGPU_A,size=16384)",
            "sharing=0 cur=null", "first=null", "gpu=RES"},
           "w44 share_resource construct", [&](int side) {
               ArrayState n1 = makeState();
               n1.vertexBuffSize = 0x4000;
               n1.vertexCount = 1;
               n1.vertexStride = 16;
               n1.indexCount = 1;
               seedDesc(n1, 0);
               SharedGPU res = makeRes(&n1);
               g_resPtr = &res;
               *s.g.curGPU[side] = &res;
               *s.g.sharing[side] = 9;
               f.shareResource[side](0);
               out("sharing=" + num(*s.g.sharing[side]) +
                   " cur=" + tagPtr(*s.g.curGPU[side]));
               out(stateLog("n1", n1));
               out(resLog(res));
           });
}

DT_TEST(wave44, w44_setup_vertex,
        "_ZN10ArrayState16SetupVertexStateEPS_b") {
    using namespace wave44;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    // GPU + other GPU, stride0 nol menimpa semua stride.
    script(c,
           {"VBSet(VGPU_A)", "IBSet(IGPU_B)",
            "strides=[16,16,16,16,16,16,16]", "ret=0"},
           "w44 setup_vertex gpu", [&](int side) {
               SharedGPU resA = makeRes(nullptr);
               SharedGPU resB = makeRes(nullptr);
               resB.vertexGPU = kVgpuB;
               resB.indexGPU = kIgpuB;
               ArrayState st = makeState();
               st.GPUresource = &resA;
               seedDesc(st, 0);
               ArrayState other = makeState();
               other.GPUresource = &resB;
               bool r = f.setupVertex[side](&st, &other, true);
               out("ret=" + num(r ? 1 : 0));
               out(stateLog("st", st));
           });
    // CPU + other CPU, ukuran wrap uint32.
    script(c,
           {"VBCPU(VTXA,size=16,cb=null)", "IBCPU(IDXB,size=2)",
            "ret=0"},
           "w44 setup_vertex cpu-wrap", [&](int side) {
               ArrayState st = makeState();
               st.vertexCount = 0x10000001u;
               st.vertexStride = 16;
               ArrayState other = makeState();
               other.indexPtr = g_idxB;
               other.indexCount = 0x80000001u;
               bool r = f.setupVertex[side](&st, &other, true);
               out("ret=" + num(r ? 1 : 0));
           });
    // Indeks dari this CPU; stride0 nonzero utuh.
    script(c,
           {"VBCPU(VTXA,size=64,cb=null)", "IBCPU(IDXA,size=12)",
            "strides=[16,101,102,103,104,105,106]"},
           "w44 setup_vertex self-index", [&](int side) {
               ArrayState st = makeState();
               bool r = f.setupVertex[side](&st, nullptr, false);
               out("ret=" + num(r ? 1 : 0));
               out(stateLog("st", st));
           });
    // Indeks dari this GPU.
    script(c, {"VBSet(VGPU_A)", "IBSet(IGPU_A)"},
           "w44 setup_vertex self-gpu", [&](int side) {
               SharedGPU res = makeRes(nullptr);
               ArrayState st = makeState();
               st.GPUresource = &res;
               bool r = f.setupVertex[side](&st, nullptr, false);
               out("ret=" + num(r ? 1 : 0));
           });
    // indexPtr null: tanpa sink indeks.
    script(c, {"VBCPU(VTXA,size=64,cb=null)", "ibSinks=0"},
           "w44 setup_vertex no-index", [&](int side) {
               ArrayState st = makeState();
               st.indexPtr = nullptr;
               bool r = f.setupVertex[side](&st, nullptr, false);
               out("ret=" + num(r ? 1 : 0) + " ibSinks=" +
                   num(countSink("IBSet") + countSink("IBCPU")));
           });
    // Other null + indexFromOther: tanpa sink indeks.
    script(c, {"ibSinks=0"}, "w44 setup_vertex other-null",
           [&](int side) {
               ArrayState st = makeState();
               bool r = f.setupVertex[side](&st, nullptr, true);
               out("ret=" + num(r ? 1 : 0) + " ibSinks=" +
                   num(countSink("IBSet") + countSink("IBCPU")));
           });
}

DT_TEST(wave44, w44_setup_draw,
        "_ZN10ArrayState14SetupDrawStateEv") {
    using namespace wave44;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    auto run = [&](const char* what, uint32_t shader0,
                   uint32_t emu0, int texEn, uint32_t texCount,
                   int32_t texFmt, int normEn, int32_t normFmt,
                   int colorEn, int boneWEn, uint32_t boneWCount,
                   int boneIEn,
                   std::initializer_list<const char*> want) {
        script(c, want, what, [&](int side) {
            *s.g.shaderFlags[side] = shader0;
            *s.g.emuFlags[side] = emu0;
            ArrayState st = makeState();
            st.desc[1].enabled = (uint8_t)texEn;
            st.desc[1].count = texCount;
            st.desc[1].format = texFmt;
            st.desc[2].enabled = (uint8_t)normEn;
            st.desc[2].format = normFmt;
            st.desc[3].enabled = (uint8_t)colorEn;
            st.desc[4].enabled = (uint8_t)boneWEn;
            st.desc[4].count = boneWCount;
            st.desc[5].enabled = (uint8_t)boneIEn;
            f.setupDraw[side](&st);
            char buf[96];
            std::snprintf(buf, sizeof buf,
                          "flags=0x%08x emu=0x%08x",
                          *s.g.shaderFlags[side],
                          *s.g.emuFlags[side]);
            out(buf);
        });
    };
    // Model flag di header file.
    run("w44 setup_draw all-set", 0xFFFFFFFFu, 0xFFFFFFFFu, 1, 4,
        3, 1, 2, 1, 1, 4, 1,
        {"AssignShader(1)", "flags=0xffdfff7f emu=0xffffffff"});
    run("w44 setup_draw all-clear", 0, 0, 1, 3, 0, 0, 2, 0, 1, 4,
        0, {"AssignShader(0)", "flags=0x00200000 emu=0x00000000"});
    run("w44 setup_draw mixed", 0xFFFFFFFFu, 0, 0, 4, 3, 1, 1, 1,
        1, 2, 1,
        {"AssignShader(1)", "flags=0xff99feff emu=0x00800000"});
    run("w44 setup_draw bone-one", 0x180u, 0x800000u, 1, 4, 2, 0,
        2, 0, 1, 4, 0,
        {"AssignShader(0)", "flags=0x00240000 emu=0x00000000"});
}

DT_TEST(wave44, w44_shared_ctor, "_ZN17SharedGPUResourceC2Ev") {
    using namespace wave44;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    // Pool ada: slot berikutnya, nol Create, sentinel utuh.
    script(c,
           {"sinks=0", "vgpu=VB#3", "igpu=IB#5", "vused=4",
            "iused=6", "ref=77", "first=FIRST", "cur=POOL"},
           "w44 shared_ctor existing", [&](int side) {
               Pool pool = makePool();
               pool.vertexBuffersUsed = 3;
               pool.indexBuffersUsed = 5;
               g_poolPtr = &pool;
               *s.g.curPrealloc[side] = &pool;
               SharedGPU res = makeRes(
                   reinterpret_cast<ArrayState*>(kFirstSentinel));
               g_resPtr = &res;
               int before = (int)g_out.size();
               f.sharedCtor[side](&res);
               out("sinks=" +
                   num((long long)g_out.size() - before) +
                   " cur=" + tagPtr(*s.g.curPrealloc[side]));
               out(resLog(res));
               out(poolLog(pool));
           });
    // Counter mencapai 16 memensiunkan pool (dua arah).
    script(c, {"vgpu=VB#15", "vused=16", "cur=null"},
           "w44 shared_ctor retire-v", [&](int side) {
               Pool pool = makePool();
               pool.vertexBuffersUsed = 15;
               g_poolPtr = &pool;
               *s.g.curPrealloc[side] = &pool;
               SharedGPU res = makeRes(nullptr);
               f.sharedCtor[side](&res);
               out("cur=" + tagPtr(*s.g.curPrealloc[side]));
               out(resLog(res));
               out(poolLog(pool));
           });
    script(c, {"igpu=IB#15", "iused=16", "cur=null"},
           "w44 shared_ctor retire-i", [&](int side) {
               Pool pool = makePool();
               pool.indexBuffersUsed = 15;
               g_poolPtr = &pool;
               *s.g.curPrealloc[side] = &pool;
               SharedGPU res = makeRes(nullptr);
               f.sharedCtor[side](&res);
               out("cur=" + tagPtr(*s.g.curPrealloc[side]));
               out(resLog(res));
               out(poolLog(pool));
           });
    // Pool null: 16 Create interleaved, slot 0 diambil.
    script(c,
           {"IBCreate(fmt=0,null,size=0)->IB#0",
            "VBCreate(null,size=0)->VB#0",
            "IBCreate(fmt=0,null,size=0)->IB#15",
            "VBCreate(null,size=0)->VB#15", "creates=32",
            "vgpu=VB#0", "igpu=IB#0", "vused=1", "iused=1",
            "ref=77", "first=FIRST", "cur=POOL", "src=POOL"},
           "w44 shared_ctor fresh", [&](int side) {
               SharedGPU res = makeRes(
                   reinterpret_cast<ArrayState*>(kFirstSentinel));
               g_resPtr = &res;
               f.sharedCtor[side](&res);
               Pool* pool =
                   static_cast<Pool*>(*s.g.curPrealloc[side]);
               g_poolPtr = pool;
               out("creates=" +
                   num(countSink("IBCreate") +
                       countSink("VBCreate")) +
                   " cur=" + tagPtr(pool));
               out(resLog(res));
               if (pool) out(poolLog(*pool));
           });
}

DT_TEST(wave44, w44_force_dealloc,
        "_ZN19PreallocatedBuffers15ForceDeallocateEP13RQIndexBufferP14RQVertexBuffer") {
    using namespace wave44;
    Sides s;
    Fns f;
    if (!setup(c, s, f)) return;

    // Cocok + duplikat pointer: Delete per slot cocok.
    script(c,
           {"IBDelete(IB#0)", "IBDelete(IB#0)", "VBDelete(VB#1)",
            "ret=0", "ndealloc=1"},
           "w44 force_dealloc match", [&](int side) {
               Pool pool = makePool();
               pool.indexBuffers[3] = ibId(0);
               pool.vertexBuffersUsed = 10;
               pool.indexBuffersUsed = 3;
               bool r = f.forceDealloc[side](&pool, ibId(0),
                                             vbId(1));
               out("ret=" + num(r ? 1 : 0));
               out(poolLog(pool));
           });
    // Argumen null cocok slot null per slot.
    script(c, {"deletes=5", "ret=0"},
           "w44 force_dealloc null-args", [&](int side) {
               Pool pool = makePool();
               for (int i = 0; i < 16; ++i) {
                   pool.indexBuffers[i] = ibId(i);
                   pool.vertexBuffers[i] = vbId(i);
               }
               pool.indexBuffers[1] = nullptr;
               pool.indexBuffers[2] = nullptr;
               pool.vertexBuffers[0] = nullptr;
               pool.vertexBuffers[5] = nullptr;
               pool.vertexBuffers[9] = nullptr;
               pool.vertexBuffersUsed = 10;
               bool r =
                   f.forceDealloc[side](&pool, nullptr, nullptr);
               out("ret=" + num(r ? 1 : 0) + " deletes=" +
                   num(countSink("IBDelete") +
                       countSink("VBDelete")));
               out(poolLog(pool));
           });
    // Purge: argumen diabaikan, indexBuffersUsed tak
    // dibaca, panggilan berikut tidak purge lagi.
    script(c,
           {"ret=1,0", "ndealloc=11", "deletes=6"},
           "w44 force_dealloc purge", [&](int side) {
               Pool pool = makePool();
               for (int i = 0; i < 16; ++i) {
                   pool.indexBuffers[i] = nullptr;
                   pool.vertexBuffers[i] = nullptr;
               }
               pool.indexBuffers[0] = ibId(0);
               pool.vertexBuffers[0] = vbId(0);
               pool.indexBuffers[2] = ibId(2);
               pool.vertexBuffers[7] = vbId(7);
               pool.indexBuffers[15] = ibId(15);
               pool.vertexBuffers[15] = vbId(15);
               pool.vertexBuffersUsed = 10;
               pool.indexBuffersUsed = 999;
               pool.numDeallocated = 9;
               bool a = f.forceDealloc[side](&pool, ibId(9),
                                             vbId(9));
               bool b = f.forceDealloc[side](&pool, ibId(0),
                                             vbId(0));
               out("ret=" + num(a ? 1 : 0) + "," +
                   num(b ? 1 : 0) + " deletes=" +
                   num(countSink("IBDelete") +
                       countSink("VBDelete")));
               out(poolLog(pool));
           });
    // Wrap counter INT_MAX -> INT_MIN == vertexBuffersUsed.
    script(c, {"ret=1", "ndealloc=-2147483648"},
           "w44 force_dealloc wrap", [&](int side) {
               Pool pool = makePool();
               pool.vertexBuffersUsed = -2147483647 - 1;
               pool.numDeallocated = 2147483647;
               bool r = f.forceDealloc[side](&pool, ibId(0),
                                             vbId(0));
               out("ret=" + num(r ? 1 : 0));
               out(poolLog(pool));
           });
    // Tanpa cocok: return false, nol Delete.
    script(c, {"ret=0 deletes=0", "ndealloc=1"},
           "w44 force_dealloc no-match", [&](int side) {
               Pool pool = makePool();
               pool.vertexBuffersUsed = 10;
               bool r = f.forceDealloc[side](&pool, ibId(20),
                                             vbId(20));
               out("ret=" + num(r ? 1 : 0) + " deletes=" +
                   num(countSink("IBDelete") +
                       countSink("VBDelete")));
               out(poolLog(pool));
           });
}
