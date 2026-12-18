// Differential A/B wave 42: upgrade parsial gelombang 12 --
// cluster handler RenderQueue RQ_Command_* state/buffer/
// delete/clear (24 simbol). HEAD 2c4a584, verified
// 12.636/18.265.
//
// Asal parsial: proposals/renderware/rq-texdb.md memberi
// tier P-GL ke handler RQ_Command_* ("handler membaca
// payload lalu memanggil gl*. Tanpa context, yang
// teramati hanya gerak cursor + field objek; argumen GL
// tidak terbukti"), dan wave28 mengklasifikasi ulang
// sisa RenderWare yang sama sebagai parsial. Draft
// producer-stream-nya memang sudah diklaim gelombang
// lama (rqVertexBufferCPU/IndexBufferCPU/VertexState*/
// SelectTexture/Free/Copy + converter GLFactor/
// GLDepthFunc/GLWO), tapi badan handler GL-nya sendiri
// tidak pernah teramati: handler yang salah cap/faktor/
// target/urutan GL akan lulus diam-diam dari bukti
// cursor saja. Upgrade gelombang ini: sink GL/EGL
// diganti perekam model lewat slot GOT kesembilan belas
// impor (glEnable/glDisable/glFrontFace/glDepthMask/
// glDepthFunc/glBlendFunc/glBlendFuncSeparate/
// glCullFace/glReadPixels/glViewport/glGenBuffers/
// glBindBuffer/glBufferData/glDeleteBuffers/glClear/
// glClearColor/glClearDepthf/glClearStencil/
// eglGetProcAddress) di kedua DSO (pola wave37/38/40/41).
// Dengan itu seluruh badan handler teramati: parse
// payload + gerak cursor persis, argumen GL persis
// (cap/faktor/target/usage/mask/urutan), field objek
// (bufferId/size), global cull/CPU-buffer yang di-seed
// kedua sisi, dispatch deleting-dtor vtable slot D0
// untuk handler delete, dan cache alpha-test/clear
// lewat urutan panggilan. Perilaku di seberang sink
// (driver GL/EGL sungguhan) bukan badan fungsi-fungsi
// ini dan tidak diklaim di sini; semantik perekam
// (glGenBuffers menulis id berurutan mulai 0x1000,
// glReadPixels mengisi pola byte, eglGetProcAddress
// mengembalikan perekam glAlphaFuncQCOM atau nullptr
// preset) adalah definisi sink adapter, dinyatakan
// eksplisit, dan model-check per skrip memastikan kedua
// sisi yang sama-sama no-op/gagal seeding tidak lulus
// diam-diam.
//
// Alasan termurah sesudah wave41: fixture-nya payload
// fabrikasi + GOT-patch wave41 + seeding 5 global
// (cullEnabled/curMode/cullDisabled +
// ES2VertexBuffer/ES2IndexBuffer::curCPUBuffer),
// tanpa infra baru, payoff 24 simbol sekaligus.
// Pembanding yang ditolak: RQ_Command_rqDrawIndexed/
// DrawNonIndexed/SetVertexDescription (state atribut
// activeDesc/invalidateActiveAttribs _ZL + draw,
// sink lebih banyak per simbol), handler texture/
// target/shader lain (objek ES2Texture/framebuffer/
// cache shader hidup; rqTargetScissor butuh
// currentTarget _ZL orig yang tak bisa di-seed +
// OS_ScreenGetHeight), rqInit/Shutdown/Cleanup
// (lifecycle pool), rqSwapBuffers/DebugMarker
// (stub/surface, klaim vakum), CCheat kendaraan
// (tail-branch tanpa slot GOT, alasan wave39-41),
// NVEvent (nama storage slot rev belum terverifikasi,
// alasan wave37), RwIm2D/CFont (alasan wave32/33),
// sisa jpeg controller (checkpoint pipeline hidup,
// alasan wave39), deflate/trees zlib (layout
// DeflateState rev tak kompatibel ABI), png_image_*
// (pipeline simplified-API + longjmp), layer mpg123 +
// OpenAL capture/source-v (state decoder/context
// hidup), NvAPKInit/Size/Close (JNIEnv hidup / stub
// divergen, alasan wave41).
//
// Klaim file ini: 24 simbol, 24 case. Semua `reversed`,
// belum diklaim DT_TEST mana pun (dicek ledger +
// seluruh native/tests/*.cpp saat file ini ditulis:
// sisa belum-terklaim 1.949 nama unik / 1.987 baris),
// dipanggil literal di body case-nya pada cabang
// pembentuk badannya:
//   w42_rq_winding      RQ_Command_rqSetWindingOrder 0x264D04
//   w42_rq_blend_cap    RQ_Command_rqEnableBlend     0x264D30
//   w42_rq_depth_read   RQ_Command_rqEnableDepthRead 0x264D4C
//   w42_rq_depth_write  RQ_Command_rqEnableDepthWrite 0x264D68
//   w42_rq_zbias        RQ_Command_rqSetZBias        0x264D88
//   w42_rq_blend_func   RQ_Command_rqBlendFunc       0x264DA4
//   w42_rq_depth_func   RQ_Command_rqDepthFunc       0x264E5C
//   w42_es2_set_cull    es2SetCull                   0x264E80
//   w42_rq_set_cull     RQ_Command_rqSetCull         0x264F3C
//   w42_rq_disable_cull RQ_Command_rqDisableCull     0x264F50
//   w42_rq_alpha_test   RQ_Command_rqSetAlphaTest    0x264F9C
//   w42_rq_read_pixels  RQ_Command_rqReadPixels      0x2614BC
//   w42_rq_viewport     RQ_Command_rqTargetViewport  0x2667B4
//   w42_rq_target_clear RQ_Command_rqTargetClear     0x2668A0
//   w42_rq_vb_create    RQ_Command_rqVertexBufferCreate 0x2605DC
//   w42_rq_vb_select    RQ_Command_rqVertexBufferSelect 0x260614
//   w42_rq_vb_update    RQ_Command_rqVertexBufferUpdate 0x260658
//   w42_rq_vb_delete    RQ_Command_rqVertexBufferDelete 0x2606F0
//   w42_rq_ib_create    RQ_Command_rqIndexBufferCreate  0x260908
//   w42_rq_ib_select    RQ_Command_rqIndexBufferSelect  0x260940
//   w42_rq_ib_update    RQ_Command_rqIndexBufferUpdate  0x260984
//   w42_rq_ib_delete    RQ_Command_rqIndexBufferDelete  0x260A1C
//   w42_rq_delete_shader  RQ_Command_rqDeleteShader  0x263120
//   w42_rq_delete_texture RQ_Command_rqDeleteTexture 0x26580C
//
// Cakupan cabang:
// - Cap/winding/depth-mask/depth-func: nilai 0/1/-1/2
//   dan di luar rentang (depth-func 8/255/-1 -> ALWAYS,
//   winding selain 1 -> CCW), cursor +4 persis.
// - BlendFunc: pasangan normal, quirk dst=InvSrcColor
//   + faktor src 0 (src Zero dan src di luar rentang)
//   -> glBlendFuncSeparate(0,0x301,1,1), dst di luar
//   rentang -> faktor 0, cursor +8.
// - Cull: es2SetCull mode 0/1/2/3/4/-1 x cullDisabled
//   x cullEnabled awal (toggle GL_CULL_FACE hanya saat
//   berubah, glCullFace hanya mode 1/2/3, curMode
//   selalu ditulis); SetCull payload; DisableCull
//   transisi berubah/sama x curMode 0/2 (re-apply).
// - AlphaTest: preset eglGetProcAddress nullptr dulu
//   (resolve diulang tiap panggilan, cabang Never
//   aman; nullptr yang dipanggil pada func!=Never
//   adalah crash quirk asli dan SENGAJA tidak
//   dipanggil), lalu urutan cache curFunc/curVal:
//   Never awal no-op, Less, repeat no-op, ref berubah,
//   Never disable, Never lagi no-op, Always, func di
//   luar rentang -> Always (cache-hit dan ref berubah).
//   Asumsi dinyatakan: cache statik kedua sisi mulai
//   GL_NEVER/-1.0f + fn nullptr di child fork harness
//   (belum ada case lain yang memanggilnya); log
//   perekam mencatat resolve persis, jadi bila asumsi
//   salah case gagal eksplisit, bukan lulus diam-diam.
// - ReadPixels/Viewport: argumen persis termasuk
//   negatif/nol, pixels nullptr, isi buffer hasil
//   pola perekam + sentinel di luarnya, cursor
//   +0x18/+16.
// - TargetClear: urutan cache curClearColor/Depth/
//   Stencil dari nilai awal (0,0,0,0)/-1/-1 (asumsi
//   child fork sama seperti alpha-test): cache-hit
//   penuh, berubah, repeat, komponen NaN (selalu
//   re-issue), depth NaN, mask flag 0/1/2/4/7/8/-1,
//   cursor +28.
// - Buffer create/select/update/delete vertex+index:
//   glGenBuffers menulis id lewat pointer (dua create
//   berurutan), bind target ARRAY/ELEMENT persis,
//   select non-null vs nullptr (quirk: vertex nullptr
//   TIDAK membersihkan curCPUBuffer, index selalu
//   membersihkan), update size 0 (cursor +12, tanpa
//   GL, field size utuh) / 1 / 8 / 13 (alignment data
//   + isi byte glBufferData + usage DYNAMIC_DRAW),
//   delete (glDeleteBuffers id lama, bufferId dinolkan
//   sebelum deleting-dtor D0 vtable fabrikasi).
// - DeleteShader/DeleteTexture: nullptr (cursor saja)
//   dan non-null (dispatch D0 persis sekali).
//
// Kalau slot GOT sink mana pun tidak ada di salah satu
// DSO (panggilan BL langsung / impor tak ada), setup
// gagal eksplisit: klaim tidak diturunkan ke bukti
// cursor saja dan simbol tetap reversed.
//
// BELUM TERBUKTI: belum di-build/dijalankan di
// perangkat (tugas worker: tulis saja, jangan
// build/run/commit); keberadaan slot GOT kesembilan
// belas impor GL/EGL di kedua DSO dan nama storage
// global cull (mangled _Z11cullEnabled dkk, fallback
// nama polos) belum terverifikasi tanpa run.
// Integrator: regen cases.inc/ledger.inc lewat
// tools/gen_includes.py. Case yang lulus menaikkan
// tepat simbol daftarnya; tidak ada yang verified
// karena ditulis.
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

namespace wave42 {

#define PAIR(mangled, o, r)                                            \
    do {                                                               \
        if (!c.pair(mangled, o, r)) return;                            \
    } while (0)

// ---------------------------------------------------- outcome + fake
std::vector<std::string> g_out;
void out(const std::string& s) { g_out.push_back(s); }
std::string num(long long v) { return std::to_string(v); }
std::string hexu(uint32_t v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "0x%x", v);
    return buf;
}
std::string hexf(float f) {
    uint32_t bits;
    std::memcpy(&bits, &f, 4);
    char buf[16];
    std::snprintf(buf, sizeof buf, "0x%08x", bits);
    return buf;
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

uint32_t g_nextGenId = 0x1000; // preset glGenBuffers
bool g_eglNull = false;        // preset eglGetProcAddress
void resetRun() {
    g_out.clear();
    g_nextGenId = 0x1000;
    g_eglNull = false;
}

// Perekam sink GL/EGL (semantik di header file).
void recEnable(uint32_t cap) { out("glEnable(" + hexu(cap) + ")"); }
void recDisable(uint32_t cap) {
    out("glDisable(" + hexu(cap) + ")");
}
void recFrontFace(uint32_t mode) {
    out("glFrontFace(" + hexu(mode) + ")");
}
void recDepthMask(unsigned char flag) {
    out("glDepthMask(" + num(flag) + ")");
}
void recDepthFunc(uint32_t func) {
    out("glDepthFunc(" + hexu(func) + ")");
}
void recBlendFunc(uint32_t src, uint32_t dst) {
    out("glBlendFunc(" + hexu(src) + "," + hexu(dst) + ")");
}
void recBlendFuncSeparate(uint32_t a, uint32_t b, uint32_t cc,
                          uint32_t d) {
    out("glBlendFuncSeparate(" + hexu(a) + "," + hexu(b) + "," +
        hexu(cc) + "," + hexu(d) + ")");
}
void recCullFace(uint32_t mode) {
    out("glCullFace(" + hexu(mode) + ")");
}
void recReadPixels(int x, int y, int w, int h, uint32_t format,
                   uint32_t type, void* pixels) {
    out("glReadPixels(" + num(x) + "," + num(y) + "," + num(w) +
        "," + num(h) + "," + hexu(format) + "," + hexu(type) +
        "," + (pixels ? "pixels" : "null") + ")");
    if (pixels && w > 0 && h > 0) {
        auto* p = static_cast<unsigned char*>(pixels);
        size_t n = (size_t)w * (size_t)h * 4;
        if (n > 256) n = 256; // batas sink adapter
        for (size_t i = 0; i < n; ++i)
            p[i] = (unsigned char)(i * 7 + 3);
    }
}
void recViewport(int x, int y, int w, int h) {
    out("glViewport(" + num(x) + "," + num(y) + "," + num(w) +
        "," + num(h) + ")");
}
void recGenBuffers(int n, uint32_t* buffers) {
    std::string s = "glGenBuffers(" + num(n) + ")->";
    for (int i = 0; i < n; ++i) {
        buffers[i] = g_nextGenId++;
        s += (i ? "," : "") + hexu(buffers[i]);
    }
    out(s);
}
void recBindBuffer(uint32_t target, uint32_t buffer) {
    out("glBindBuffer(" + hexu(target) + "," + hexu(buffer) + ")");
}
void recBufferData(uint32_t target, size_t size, const void* data,
                   uint32_t usage) {
    out("glBufferData(" + hexu(target) + "," +
        num((long long)size) + "," +
        (data ? hexBytes(static_cast<const unsigned char*>(data),
                         size <= 64 ? size : 64)
              : std::string("null")) +
        "," + hexu(usage) + ")");
}
void recDeleteBuffers(int n, const uint32_t* buffers) {
    std::string s = "glDeleteBuffers(" + num(n) + ",";
    for (int i = 0; i < n; ++i)
        s += (i ? "," : "") + hexu(buffers[i]);
    out(s + ")");
}
void recClear(uint32_t mask) { out("glClear(" + hexu(mask) + ")"); }
void recClearColor(float r, float g, float b, float a) {
    out("glClearColor(" + hexf(r) + "," + hexf(g) + "," + hexf(b) +
        "," + hexf(a) + ")");
}
void recClearDepthf(float depth) {
    out("glClearDepthf(" + hexf(depth) + ")");
}
void recClearStencil(int stencil) {
    out("glClearStencil(" + num(stencil) + ")");
}
void recAlphaFuncQCOM(uint32_t func, float ref) {
    out("glAlphaFuncQCOM(" + hexu(func) + "," + hexf(ref) + ")");
}
void* recEglGetProcAddress(const char* name) {
    out(std::string("eglGetProcAddress(") +
        (name ? name : "(null)") + ")->" +
        (g_eglNull ? "null" : "fn"));
    return g_eglNull
               ? nullptr
               : reinterpret_cast<void*>(&recAlphaFuncQCOM);
}

// ------------------------------------------------------- GOT perekam
// Slot GOT DT_JMPREL per nama simbol (pola wave41).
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

// Global yang di-seed per sisi. Nama cull: mangled C++
// dulu, fallback polos (lihat header BELUM TERBUKTI).
struct Globals {
    unsigned char* cullEnabled[2] = {};
    int* curMode[2] = {};
    unsigned char* cullDisabled[2] = {};
    void** vbCurCPU[2] = {};
    uint32_t* vbCurSize[2] = {};
    void** ibCurCPU[2] = {};
    uint32_t* ibCurSize[2] = {};
    // Nilai awal untuk restore di akhir case.
    unsigned char savedEnabled[2] = {};
    int savedMode[2] = {};
    unsigned char savedDisabled[2] = {};
    void* savedVbCur[2] = {};
    uint32_t savedVbSize[2] = {};
    void* savedIbCur[2] = {};
    uint32_t savedIbSize[2] = {};
    bool resolved = false;

    template <typename T>
    T* pick(dt::Ctx& c, int side, const char* mangled,
            const char* plain) {
        T* p = side ? c.rev<T*>(mangled) : c.orig<T*>(mangled);
        if (!p && plain)
            p = side ? c.rev<T*>(plain) : c.orig<T*>(plain);
        return p;
    }
    bool resolve(dt::Ctx& c) {
        for (int side = 0; side < 2; ++side) {
            cullEnabled[side] = pick<unsigned char>(
                c, side, "_Z11cullEnabled", "cullEnabled");
            curMode[side] =
                pick<int>(c, side, "_Z7curMode", "curMode");
            cullDisabled[side] = pick<unsigned char>(
                c, side, "_Z12cullDisabled", "cullDisabled");
            vbCurCPU[side] = pick<void*>(
                c, side, "_ZN15ES2VertexBuffer12curCPUBufferE",
                nullptr);
            vbCurSize[side] = pick<uint32_t>(
                c, side, "_ZN15ES2VertexBuffer10curCPUSizeE",
                nullptr);
            ibCurCPU[side] = pick<void*>(
                c, side, "_ZN14ES2IndexBuffer12curCPUBufferE",
                nullptr);
            ibCurSize[side] = pick<uint32_t>(
                c, side, "_ZN14ES2IndexBuffer10curCPUSizeE",
                nullptr);
            if (!cullEnabled[side] || !curMode[side] ||
                !cullDisabled[side] || !vbCurCPU[side] ||
                !vbCurSize[side] || !ibCurCPU[side] ||
                !ibCurSize[side]) {
                c.check(false,
                        side ? "w42 global rev tidak ter-resolve"
                             : "w42 global orig tidak ter-resolve");
                return false;
            }
            savedEnabled[side] = *cullEnabled[side];
            savedMode[side] = *curMode[side];
            savedDisabled[side] = *cullDisabled[side];
            savedVbCur[side] = *vbCurCPU[side];
            savedVbSize[side] = *vbCurSize[side];
            savedIbCur[side] = *ibCurCPU[side];
            savedIbSize[side] = *ibCurSize[side];
        }
        resolved = true;
        return true;
    }
    void seedCull(int side, int enabled, int mode, int disabled) {
        *cullEnabled[side] = (unsigned char)enabled;
        *curMode[side] = mode;
        *cullDisabled[side] = (unsigned char)disabled;
    }
    std::string cullState(int side) {
        return "cull=(" + num(*cullEnabled[side]) + "," +
               num(*curMode[side]) + "," +
               num(*cullDisabled[side]) + ")";
    }
    void restore() {
        if (!resolved) return;
        for (int side = 0; side < 2; ++side) {
            *cullEnabled[side] = savedEnabled[side];
            *curMode[side] = savedMode[side];
            *cullDisabled[side] = savedDisabled[side];
            *vbCurCPU[side] = savedVbCur[side];
            *vbCurSize[side] = savedVbSize[side];
            *ibCurCPU[side] = savedIbCur[side];
            *ibCurSize[side] = savedIbSize[side];
        }
        resolved = false;
    }
};

struct Sides {
    std::vector<GotPatch> patches;
    Globals g;
    ~Sides() {
        for (auto& p : patches) p.restore();
        g.restore();
    }
};

// Patch kesembilan belas slot GL/EGL kedua DSO; anchor =
// RQ_Command_rqBlendFunc per sisi (setup, klaimnya di
// case w42_rq_blend_func).
bool setup(dt::Ctx& c, Sides& s) {
    using HandlerFn = void (*)(char*&);
    HandlerFn anchor[2];
    if (!c.pair("_Z22RQ_Command_rqBlendFuncRPc", anchor[0],
                anchor[1]))
        return false;
    if (!s.g.resolve(c)) return false;
    struct Sink {
        const char* name;
        void* fn;
    };
    const Sink sinks[] = {
        {"glEnable", reinterpret_cast<void*>(&recEnable)},
        {"glDisable", reinterpret_cast<void*>(&recDisable)},
        {"glFrontFace", reinterpret_cast<void*>(&recFrontFace)},
        {"glDepthMask", reinterpret_cast<void*>(&recDepthMask)},
        {"glDepthFunc", reinterpret_cast<void*>(&recDepthFunc)},
        {"glBlendFunc", reinterpret_cast<void*>(&recBlendFunc)},
        {"glBlendFuncSeparate",
         reinterpret_cast<void*>(&recBlendFuncSeparate)},
        {"glCullFace", reinterpret_cast<void*>(&recCullFace)},
        {"glReadPixels", reinterpret_cast<void*>(&recReadPixels)},
        {"glViewport", reinterpret_cast<void*>(&recViewport)},
        {"glGenBuffers", reinterpret_cast<void*>(&recGenBuffers)},
        {"glBindBuffer", reinterpret_cast<void*>(&recBindBuffer)},
        {"glBufferData", reinterpret_cast<void*>(&recBufferData)},
        {"glDeleteBuffers",
         reinterpret_cast<void*>(&recDeleteBuffers)},
        {"glClear", reinterpret_cast<void*>(&recClear)},
        {"glClearColor", reinterpret_cast<void*>(&recClearColor)},
        {"glClearDepthf",
         reinterpret_cast<void*>(&recClearDepthf)},
        {"glClearStencil",
         reinterpret_cast<void*>(&recClearStencil)},
        {"eglGetProcAddress",
         reinterpret_cast<void*>(&recEglGetProcAddress)},
    };
    bool ok = true;
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : sinks) {
            void** slot = findGotSlot(
                reinterpret_cast<void*>(anchor[side]), sink.name);
            c.check(slot != nullptr,
                    (std::string("w42 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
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
    c.check(ok, "w42 GOT patch GL/EGL");
    return ok;
}

// ------------------------------------------------------------ fixture
// Payload antrean fabrikasi, basis align-8, sentinel 0xA5.
struct Pay {
    alignas(8) unsigned char b[512];
    char* p;
    Pay() {
        std::memset(b, 0xA5, sizeof b);
        p = reinterpret_cast<char*>(b);
    }
    void putI32(int off, int v) { std::memcpy(b + off, &v, 4); }
    void putU32(int off, uint32_t v) {
        std::memcpy(b + off, &v, 4);
    }
    void putF32(int off, float v) { std::memcpy(b + off, &v, 4); }
    void putPtr(int off, void* v) { std::memcpy(b + off, &v, 8); }
    int delta() const {
        return (int)(p - reinterpret_cast<const char*>(b));
    }
};

// Objek fabrikasi bervtable palsu {D1, D0}: deleting
// destructor Itanium = slot D0 (indeks 1). D0 perekam
// membaca field bufferId (offset per kelas) lalu free,
// persis semantik delete; D1 hanya mencatat (bila
// handler memakai D1+free, model D0 gagal eksplisit).
struct FakeObj {
    void* vptr;
    unsigned char rest[64];
};
void recD1(void* self) {
    (void)self;
    out("dtor D1");
}
template <int IdOff>
void recD0(void* self) {
    uint32_t id;
    std::memcpy(&id, static_cast<unsigned char*>(self) + IdOff, 4);
    out("dtor D0 idfield=" + hexu(id));
    std::free(self);
}
void recD0Plain(void* self) {
    out("dtor D0");
    std::free(self);
}
void* vtVertex[2] = {reinterpret_cast<void*>(&recD1),
                     reinterpret_cast<void*>(&recD0<0x0C>)};
void* vtIndex[2] = {reinterpret_cast<void*>(&recD1),
                    reinterpret_cast<void*>(&recD0<0x10>)};
void* vtPlain[2] = {reinterpret_cast<void*>(&recD1),
                    reinterpret_cast<void*>(&recD0Plain)};
// ES2VertexBuffer: vptr +0, size +8, bufferId +0xC.
// ES2IndexBuffer: vptr +0, format +8, size +0xC,
// bufferId +0x10 (layout TERAMATI header source).
FakeObj* makeObj(void** vt, bool heap) {
    FakeObj* o = heap ? static_cast<FakeObj*>(
                            std::malloc(sizeof(FakeObj)))
                      : new FakeObj;
    std::memset(o, 0x5A, sizeof(FakeObj));
    o->vptr = vt;
    return o;
}
void putField(FakeObj* o, int off, uint32_t v) {
    std::memcpy(reinterpret_cast<unsigned char*>(o) + off, &v, 4);
}
uint32_t getField(FakeObj* o, int off) {
    uint32_t v;
    std::memcpy(&v, reinterpret_cast<unsigned char*>(o) + off, 4);
    return v;
}
int g_sentinelCpu = 0x1234;

// Jalankan skrip yang sama di kedua sisi, bandingkan log
// gabungan persis + model substring wajib (anti no-op).
template <typename F>
void script(dt::Ctx& c, std::initializer_list<const char*> want,
            const char* what, F&& f) {
    std::vector<std::string> logs[2];
    for (int side = 0; side < 2; ++side) {
        resetRun();
        f(side);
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

using HandlerFn = void (*)(char*&);
using CullFn = void (*)(int);

// Handler payload satu int32: sapu nilai, log cursor.
void sweepI32(dt::Ctx& c, HandlerFn fn[2],
              std::initializer_list<int> vals,
              std::initializer_list<const char*> want,
              const char* what) {
    script(c, want, what, [&](int side) {
        for (int v : vals) {
            Pay pay;
            pay.putI32(0, v);
            fn[side](pay.p);
            out("v=" + num(v) + " cursor=" + num(pay.delta()));
        }
    });
}

} // namespace wave42

// ------------------------------------------------------------- cases
DT_TEST(wave42, w42_rq_winding,
        "_Z28RQ_Command_rqSetWindingOrderRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z28RQ_Command_rqSetWindingOrderRPc", fn[0], fn[1]);
    sweepI32(c, fn, {1, 0, 2, -1},
             {"glFrontFace(0x900)", "glFrontFace(0x901)",
              "v=-1 cursor=4"},
             "w42 winding");
}

DT_TEST(wave42, w42_rq_blend_cap, "_Z24RQ_Command_rqEnableBlendRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z24RQ_Command_rqEnableBlendRPc", fn[0], fn[1]);
    sweepI32(c, fn, {1, 0, -1, 2},
             {"glEnable(0xbe2)", "glDisable(0xbe2)",
              "v=2 cursor=4"},
             "w42 blend cap");
}

DT_TEST(wave42, w42_rq_depth_read,
        "_Z28RQ_Command_rqEnableDepthReadRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z28RQ_Command_rqEnableDepthReadRPc", fn[0], fn[1]);
    sweepI32(c, fn, {1, 0, -1},
             {"glEnable(0xb71)", "glDisable(0xb71)"},
             "w42 depth read cap");
}

DT_TEST(wave42, w42_rq_depth_write,
        "_Z29RQ_Command_rqEnableDepthWriteRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z29RQ_Command_rqEnableDepthWriteRPc", fn[0], fn[1]);
    sweepI32(c, fn, {1, 0, -5, 2},
             {"glDepthMask(1)", "glDepthMask(0)", "v=-5 cursor=4"},
             "w42 depth write mask");
}

DT_TEST(wave42, w42_rq_zbias, "_Z21RQ_Command_rqSetZBiasRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z21RQ_Command_rqSetZBiasRPc", fn[0], fn[1]);
    sweepI32(c, fn, {1, 0, -1},
             {"glEnable(0x8037)", "glDisable(0x8037)"},
             "w42 zbias cap");
}

DT_TEST(wave42, w42_rq_blend_func, "_Z22RQ_Command_rqBlendFuncRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z22RQ_Command_rqBlendFuncRPc", fn[0], fn[1]);
    script(c,
           {"glBlendFunc(0x302,0x303)",
            "glBlendFuncSeparate(0x0,0x301,0x1,0x1)",
            "glBlendFunc(0x1,0x301)", "glBlendFunc(0x300,0x0)",
            "glBlendFunc(0x307,0x306)", "glBlendFunc(0x0,0x0)",
            "cursor=8"},
           "w42 blend func", [&](int side) {
               const int pairs[][2] = {{4, 5},  {0, 3},  {99, 3},
                                       {-1, 3}, {1, 3},  {2, 99},
                                       {9, 8},  {0, 0},  {2, 3}};
               for (auto& pr : pairs) {
                   Pay pay;
                   pay.putI32(0, pr[0]);
                   pay.putI32(4, pr[1]);
                   fn[side](pay.p);
                   out("src=" + num(pr[0]) + " dst=" + num(pr[1]) +
                       " cursor=" + num(pay.delta()));
               }
           });
}

DT_TEST(wave42, w42_rq_depth_func, "_Z22RQ_Command_rqDepthFuncRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z22RQ_Command_rqDepthFuncRPc", fn[0], fn[1]);
    sweepI32(c, fn, {0, 1, 7, 8, 255, -1},
             {"glDepthFunc(0x200)", "glDepthFunc(0x201)",
              "glDepthFunc(0x207)", "v=-1 cursor=4"},
             "w42 depth func");
}

DT_TEST(wave42, w42_es2_set_cull, "_Z10es2SetCull10RQCullMode") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    CullFn fn[2];
    PAIR("_Z10es2SetCull10RQCullMode", fn[0], fn[1]);
    script(c,
           {"glEnable(0xb44)", "glCullFace(0x405)",
            "glCullFace(0x404)", "glCullFace(0x408)",
            "glDisable(0xb44)", "cull=(1,4,0)", "cull=(1,-1,0)",
            "cull=(0,2,1)"},
           "w42 es2SetCull", [&](int side) {
               struct Step {
                   int enabled, mode0, disabled, mode;
               };
               const Step steps[] = {
                   {0, 0, 0, 0},  {0, 0, 0, 2},  {1, 2, 0, 1},
                   {1, 1, 0, 3},  {1, 3, 0, 0},  {0, 0, 1, 2},
                   {1, 2, 1, 2},  {0, 0, 0, 4},  {0, 0, 0, -1},
                   {1, 4, 0, 2},
               };
               for (auto& st : steps) {
                   s.g.seedCull(side, st.enabled, st.mode0,
                                st.disabled);
                   fn[side](st.mode);
                   out("mode=" + num(st.mode) + " " +
                       s.g.cullState(side));
               }
           });
}

DT_TEST(wave42, w42_rq_set_cull, "_Z20RQ_Command_rqSetCullRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z20RQ_Command_rqSetCullRPc", fn[0], fn[1]);
    script(c,
           {"glEnable(0xb44)", "glCullFace(0x405)",
            "glCullFace(0x404)", "glDisable(0xb44)",
            "cull=(0,0,0)", "cursor=4"},
           "w42 set cull", [&](int side) {
               s.g.seedCull(side, 0, 0, 0);
               for (int mode : {2, 1, 3, 0}) {
                   Pay pay;
                   pay.putI32(0, mode);
                   fn[side](pay.p);
                   out("mode=" + num(mode) + " cursor=" +
                       num(pay.delta()) + " " +
                       s.g.cullState(side));
               }
           });
}

DT_TEST(wave42, w42_rq_disable_cull,
        "_Z24RQ_Command_rqDisableCullRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z24RQ_Command_rqDisableCullRPc", fn[0], fn[1]);
    script(c,
           {"glDisable(0xb44)", "glEnable(0xb44)",
            "glCullFace(0x405)", "cull=(0,2,1)", "cull=(1,2,0)",
            "cull=(0,0,1)", "cull=(0,0,0)", "cursor=4"},
           "w42 disable cull", [&](int side) {
               auto call = [&](int v) {
                   Pay pay;
                   pay.putI32(0, v);
                   fn[side](pay.p);
                   out("v=" + num(v) + " cursor=" +
                       num(pay.delta()) + " " +
                       s.g.cullState(side));
               };
               s.g.seedCull(side, 1, 2, 0);
               call(1); // berubah: re-apply mode 2 -> disable
               call(1); // sama: no-op
               call(0); // berubah: re-apply -> enable + back
               call(0); // sama: no-op
               s.g.seedCull(side, 0, 0, 0);
               call(1); // curMode 0: tanpa GL
               call(-1); // tetap disabled (want true): no-op
               call(0);
           });
}

DT_TEST(wave42, w42_rq_alpha_test,
        "_Z25RQ_Command_rqSetAlphaTestRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z25RQ_Command_rqSetAlphaTestRPc", fn[0], fn[1]);
    auto call = [&](int side, int func, float ref, int idx) {
        Pay pay;
        pay.putI32(0, func);
        pay.putF32(4, ref);
        fn[side](pay.p);
        out("call=" + num(idx) + " cursor=" + num(pay.delta()));
    };
    // Preset egl nullptr dulu: resolve diulang, Never aman.
    script(c,
           {"eglGetProcAddress(glAlphaFuncQCOM)->null",
            "call=1 cursor=8"},
           "w42 alpha egl null", [&](int side) {
               g_eglNull = true;
               call(side, 0, 0.5f, 0);
               call(side, 0, 0.25f, 1);
           });
    // Urutan cache dari keadaan awal Never/-1 (header).
    script(c,
           {"eglGetProcAddress(glAlphaFuncQCOM)->fn",
            "glEnable(0xbc0)", "glAlphaFuncQCOM(0x201,0x3f000000)",
            "glAlphaFuncQCOM(0x201,0x3e800000)",
            "glDisable(0xbc0)", "glAlphaFuncQCOM(0x207,0x3f800000)",
            "glAlphaFuncQCOM(0x207,0x00000000)", "call=9 cursor=8"},
           "w42 alpha cache", [&](int side) {
               call(side, 0, 0.5f, 0);   // Never awal: no-op GL
               call(side, 1, 0.5f, 1);   // Less
               call(side, 1, 0.5f, 2);   // repeat: no-op
               call(side, 1, 0.25f, 3);  // ref berubah
               call(side, 0, 0.9f, 4);   // Never: disable
               call(side, 0, 0.1f, 5);   // Never lagi: no-op
               call(side, 7, 1.0f, 6);   // Always
               call(side, 99, 1.0f, 7);  // OOR->Always cache-hit
               call(side, 99, 0.0f, 8);  // ref berubah
               call(side, -1, 0.0f, 9);  // OOR cache-hit
           });
}

DT_TEST(wave42, w42_rq_read_pixels,
        "_Z23RQ_Command_rqReadPixelsRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z23RQ_Command_rqReadPixelsRPc", fn[0], fn[1]);
    script(c,
           {"glReadPixels(1,2,3,2,0x1908,0x1401,pixels)",
            "glReadPixels(0,0,0,0,0x1908,0x1401,pixels)",
            "glReadPixels(-1,-2,-3,-4,0x1908,0x1401,null)",
            "cursor=24"},
           "w42 read pixels", [&](int side) {
               unsigned char pixels[64];
               std::memset(pixels, 0xEE, sizeof pixels);
               auto call = [&](int x, int y, int w, int h,
                               void* px) {
                   Pay pay;
                   pay.putI32(0, x);
                   pay.putI32(4, y);
                   pay.putI32(8, w);
                   pay.putI32(12, h);
                   pay.putPtr(16, px);
                   fn[side](pay.p);
                   out("cursor=" + num(pay.delta()) + " pixels=" +
                       hexBytes(pixels, 32));
               };
               call(1, 2, 3, 2, pixels);
               call(0, 0, 0, 0, pixels);
               call(-1, -2, -3, -4, nullptr);
           });
}

DT_TEST(wave42, w42_rq_viewport,
        "_Z27RQ_Command_rqTargetViewportRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z27RQ_Command_rqTargetViewportRPc", fn[0], fn[1]);
    script(c,
           {"glViewport(0,0,1920,1080)", "glViewport(-5,10,0,-1)",
            "cursor=16"},
           "w42 viewport", [&](int side) {
               const int vals[][4] = {{0, 0, 1920, 1080},
                                      {-5, 10, 0, -1}};
               for (auto& v : vals) {
                   Pay pay;
                   for (int i = 0; i < 4; ++i)
                       pay.putI32(i * 4, v[i]);
                   fn[side](pay.p);
                   out("cursor=" + num(pay.delta()));
               }
           });
}

DT_TEST(wave42, w42_rq_target_clear,
        "_Z24RQ_Command_rqTargetClearRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z24RQ_Command_rqTargetClearRPc", fn[0], fn[1]);
    script(c,
           {"glClear(0x4500)",
            "glClearColor(0x3e800000,0x3f000000,0x3f400000,"
            "0x3f800000)",
            "glClearDepthf(0x3f000000)", "glClearStencil(3)",
            "glClear(0x4000)", "glClear(0x100)",
            "glClearColor(0x7fc00001,0x3f000000,0x3f400000,"
            "0x3f800000)",
            "glClear(0x400)", "glClearDepthf(0x7fc00001)",
            "glClearStencil(-5)", "glClear(0x0)", "cursor=28"},
           "w42 target clear cache", [&](int side) {
               uint32_t nanBits = 0x7fc00001;
               float nanF;
               std::memcpy(&nanF, &nanBits, 4);
               auto call = [&](uint32_t flags, float r, float g,
                               float b, float a, float depth,
                               int stencil, int idx) {
                   Pay pay;
                   pay.putU32(0, flags);
                   pay.putF32(4, r);
                   pay.putF32(8, g);
                   pay.putF32(12, b);
                   pay.putF32(16, a);
                   pay.putF32(20, depth);
                   pay.putI32(24, stencil);
                   fn[side](pay.p);
                   out("call=" + num(idx) +
                       " cursor=" + num(pay.delta()));
               };
               // Cache awal (0,0,0,0)/-1/-1: hit penuh.
               call(7, 0, 0, 0, 0, -1.0f, -1, 0);
               call(7, 0, 0, 0, 0, -1.0f, -1, 1);
               call(1, 0.25f, 0.5f, 0.75f, 1.0f, 0.5f, 3, 2);
               call(2, 0.25f, 0.5f, 0.75f, 1.0f, 0.5f, 3, 3);
               call(4, nanF, 0.5f, 0.75f, 1.0f, 0.5f, 3, 4);
               call(4, nanF, 0.5f, 0.75f, 1.0f, 0.5f, 3, 5);
               call(0, nanF, 0.5f, 0.75f, 1.0f, nanF, -5, 6);
               call(8, nanF, 0.5f, 0.75f, 1.0f, nanF, -5, 7);
               call(0xFFFFFFFFu, nanF, 0.5f, 0.75f, 1.0f, nanF,
                    -5, 8);
           });
}

DT_TEST(wave42, w42_rq_vb_create,
        "_Z31RQ_Command_rqVertexBufferCreateRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z31RQ_Command_rqVertexBufferCreateRPc", fn[0], fn[1]);
    script(c,
           {"glGenBuffers(1)->0x1000", "glBindBuffer(0x8892,0x1000)",
            "glGenBuffers(1)->0x1001", "glBindBuffer(0x8892,0x1001)",
            "id=0x1000 size=0x11223344 cursor=8"},
           "w42 vb create", [&](int side) {
               for (int i = 0; i < 2; ++i) {
                   FakeObj* o = makeObj(vtVertex, false);
                   putField(o, 0x08, 0x11223344);
                   putField(o, 0x0C, 0xDEAD);
                   Pay pay;
                   pay.putPtr(0, o);
                   fn[side](pay.p);
                   out("id=" + hexu(getField(o, 0x0C)) +
                       " size=" + hexu(getField(o, 0x08)) +
                       " cursor=" + num(pay.delta()));
                   delete o;
               }
           });
}

DT_TEST(wave42, w42_rq_vb_select,
        "_Z31RQ_Command_rqVertexBufferSelectRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z31RQ_Command_rqVertexBufferSelectRPc", fn[0], fn[1]);
    script(c,
           {"glBindBuffer(0x8892,0x777)", "cpu=null cpusize=0x55",
            "glBindBuffer(0x8892,0x0)", "cpu=sentinel cpusize=0x55",
            "cursor=8"},
           "w42 vb select", [&](int side) {
               FakeObj* o = makeObj(vtVertex, false);
               putField(o, 0x0C, 0x777);
               *s.g.vbCurCPU[side] = &g_sentinelCpu;
               *s.g.vbCurSize[side] = 0x55;
               Pay pay;
               pay.putPtr(0, o);
               fn[side](pay.p);
               out(std::string("cpu=") +
                   (*s.g.vbCurCPU[side] ? "sentinel" : "null") +
                   " cpusize=" + hexu(*s.g.vbCurSize[side]) +
                   " cursor=" + num(pay.delta()));
               // Quirk: deselect nullptr tidak membersihkan.
               *s.g.vbCurCPU[side] = &g_sentinelCpu;
               Pay pay2;
               pay2.putPtr(0, nullptr);
               fn[side](pay2.p);
               out(std::string("cpu=") +
                   (*s.g.vbCurCPU[side] == &g_sentinelCpu
                        ? "sentinel"
                        : "null") +
                   " cpusize=" + hexu(*s.g.vbCurSize[side]) +
                   " cursor=" + num(pay2.delta()));
               delete o;
           });
}

DT_TEST(wave42, w42_rq_vb_update,
        "_Z31RQ_Command_rqVertexBufferUpdateRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z31RQ_Command_rqVertexBufferUpdateRPc", fn[0], fn[1]);
    script(c,
           {"glBufferData(0x8892,1,aa,0x88e4)",
            "glBufferData(0x8892,13,0102030405060708090a0b0c0d,"
            "0x88e4)",
            "sizefield=0x11223344 cursor=12",
            "sizefield=0xd cursor=32"},
           "w42 vb update", [&](int side) {
               FakeObj* o = makeObj(vtVertex, false);
               auto call = [&](uint32_t size) {
                   putField(o, 0x08, 0x11223344);
                   Pay pay;
                   pay.putPtr(0, o);
                   pay.putU32(8, size);
                   for (uint32_t i = 0; i < size && i < 64; ++i)
                       pay.b[16 + i] = (unsigned char)(i + 1);
                   if (size == 1) pay.b[16] = 0xAA;
                   fn[side](pay.p);
                   out("sizefield=" + hexu(getField(o, 0x08)) +
                       " cursor=" + num(pay.delta()));
               };
               call(0);
               call(1);
               call(13);
               delete o;
           });
}

DT_TEST(wave42, w42_rq_vb_delete,
        "_Z31RQ_Command_rqVertexBufferDeleteRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z31RQ_Command_rqVertexBufferDeleteRPc", fn[0], fn[1]);
    script(c,
           {"glDeleteBuffers(1,0x777)", "dtor D0 idfield=0x0",
            "cursor=8"},
           "w42 vb delete", [&](int side) {
               FakeObj* o = makeObj(vtVertex, true);
               putField(o, 0x0C, 0x777);
               Pay pay;
               pay.putPtr(0, o);
               fn[side](pay.p); // delete o di dalam handler
               out("cursor=" + num(pay.delta()));
           });
}

DT_TEST(wave42, w42_rq_ib_create,
        "_Z30RQ_Command_rqIndexBufferCreateRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z30RQ_Command_rqIndexBufferCreateRPc", fn[0], fn[1]);
    script(c,
           {"glGenBuffers(1)->0x1000", "glBindBuffer(0x8893,0x1000)",
            "id=0x1000 size=0x11223344 cursor=8"},
           "w42 ib create", [&](int side) {
               FakeObj* o = makeObj(vtIndex, false);
               putField(o, 0x0C, 0x11223344);
               putField(o, 0x10, 0xDEAD);
               Pay pay;
               pay.putPtr(0, o);
               fn[side](pay.p);
               out("id=" + hexu(getField(o, 0x10)) +
                   " size=" + hexu(getField(o, 0x0C)) +
                   " cursor=" + num(pay.delta()));
               delete o;
           });
}

DT_TEST(wave42, w42_rq_ib_select,
        "_Z30RQ_Command_rqIndexBufferSelectRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z30RQ_Command_rqIndexBufferSelectRPc", fn[0], fn[1]);
    script(c,
           {"glBindBuffer(0x8893,0x888)", "cpu=null cpusize=0x66",
            "glBindBuffer(0x8893,0x0)", "cursor=8"},
           "w42 ib select", [&](int side) {
               FakeObj* o = makeObj(vtIndex, false);
               putField(o, 0x10, 0x888);
               *s.g.ibCurCPU[side] = &g_sentinelCpu;
               *s.g.ibCurSize[side] = 0x66;
               Pay pay;
               pay.putPtr(0, o);
               fn[side](pay.p);
               out(std::string("cpu=") +
                   (*s.g.ibCurCPU[side] ? "sentinel" : "null") +
                   " cpusize=" + hexu(*s.g.ibCurSize[side]) +
                   " cursor=" + num(pay.delta()));
               // Index selalu membersihkan, termasuk nullptr.
               *s.g.ibCurCPU[side] = &g_sentinelCpu;
               Pay pay2;
               pay2.putPtr(0, nullptr);
               fn[side](pay2.p);
               out(std::string("cpu=") +
                   (*s.g.ibCurCPU[side] ? "sentinel" : "null") +
                   " cpusize=" + hexu(*s.g.ibCurSize[side]) +
                   " cursor=" + num(pay2.delta()));
               delete o;
           });
}

DT_TEST(wave42, w42_rq_ib_update,
        "_Z30RQ_Command_rqIndexBufferUpdateRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z30RQ_Command_rqIndexBufferUpdateRPc", fn[0], fn[1]);
    script(c,
           {"glBufferData(0x8893,8,0102030405060708,0x88e4)",
            "sizefield=0x11223344 cursor=12",
            "sizefield=0x8 cursor=24"},
           "w42 ib update", [&](int side) {
               FakeObj* o = makeObj(vtIndex, false);
               auto call = [&](uint32_t size) {
                   putField(o, 0x0C, 0x11223344);
                   Pay pay;
                   pay.putPtr(0, o);
                   pay.putU32(8, size);
                   for (uint32_t i = 0; i < size && i < 64; ++i)
                       pay.b[16 + i] = (unsigned char)(i + 1);
                   fn[side](pay.p);
                   out("sizefield=" + hexu(getField(o, 0x0C)) +
                       " cursor=" + num(pay.delta()));
               };
               call(0);
               call(8);
               delete o;
           });
}

DT_TEST(wave42, w42_rq_ib_delete,
        "_Z30RQ_Command_rqIndexBufferDeleteRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z30RQ_Command_rqIndexBufferDeleteRPc", fn[0], fn[1]);
    script(c,
           {"glDeleteBuffers(1,0x888)", "dtor D0 idfield=0x0",
            "cursor=8"},
           "w42 ib delete", [&](int side) {
               FakeObj* o = makeObj(vtIndex, true);
               putField(o, 0x10, 0x888);
               Pay pay;
               pay.putPtr(0, o);
               fn[side](pay.p); // delete o di dalam handler
               out("cursor=" + num(pay.delta()));
           });
}

DT_TEST(wave42, w42_rq_delete_shader,
        "_Z25RQ_Command_rqDeleteShaderRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z25RQ_Command_rqDeleteShaderRPc", fn[0], fn[1]);
    script(c, {"dtor D0", "null cursor=8", "obj cursor=8"},
           "w42 delete shader", [&](int side) {
               Pay pay;
               pay.putPtr(0, nullptr);
               fn[side](pay.p);
               out("null cursor=" + num(pay.delta()));
               FakeObj* o = makeObj(vtPlain, true);
               Pay pay2;
               pay2.putPtr(0, o);
               fn[side](pay2.p); // delete o di dalam handler
               out("obj cursor=" + num(pay2.delta()));
           });
}

DT_TEST(wave42, w42_rq_delete_texture,
        "_Z26RQ_Command_rqDeleteTextureRPc") {
    using namespace wave42;
    Sides s;
    if (!setup(c, s)) return;
    HandlerFn fn[2];
    PAIR("_Z26RQ_Command_rqDeleteTextureRPc", fn[0], fn[1]);
    script(c, {"dtor D0", "null cursor=8", "obj cursor=8"},
           "w42 delete texture", [&](int side) {
               Pay pay;
               pay.putPtr(0, nullptr);
               fn[side](pay.p);
               out("null cursor=" + num(pay.delta()));
               FakeObj* o = makeObj(vtPlain, true);
               Pay pay2;
               pay2.putPtr(0, o);
               fn[side](pay2.p); // delete o di dalam handler
               out("obj cursor=" + num(pay2.delta()));
           });
}
