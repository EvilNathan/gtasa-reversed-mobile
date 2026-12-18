// Differential A/B wave 110: CCredits::RenderCredits
// 24804 byte satu simbol 0x5479C4, kandidat yang ditunjuk
// wave109. HEAD c4fd977 (wave109), verified
// 12.636/18.265 (69,18%).
//
// Audit ulang (ledger + regex DT_TEST gen_includes.py +
// status-overrides.csv saat file ini ditulis): sisa
// belum-terklaim 1.404 baris / 1.380 nama unik, semuanya
// `reversed`; sesudah file ini 1.403 / 1.379, cases
// 15.262 -> 15.263. RenderCredits belum diklaim DT_TEST
// mana pun (hanya muncul sebagai sink GOT di wave63
// untuk CCredits::Render, itu bukan klaim). Simbol
// CCredits lain tidak ikut: Render/Update diklaim wave63,
// PrintCreditText/Start/Stop wave23, PrintCreditSpace
// verified.
//
// Penilaian badan per sink (TERAMATI source/game/
// Renderer/Credits.{h,cpp} + ledger + disasm/relokasi
// libGTASA.so ab39a4ce di samptest, alamat+ukuran sama
// dengan ledger; hash terkunci 12527bfd BELUM TERBUKTI
// untuk rincian slot ini): badan unrolled 616 pasangan
// TheText.Get(key) -> PrintCreditText, didahului
// DefinedState2d, scroll = (CTimer::m_snTimeInMilli-
// seconds - CreditsStartTime)/23.0f (sub unsigned,
// fdiv), setup CFont SetBackground(0,0)/SetCentreSize
// (maximumWidth*0.92f)/SetOrientation(0)/SetProportional
// (1)/SetFontStyle(1)/SetEdge(0)/SetDropColor(0,0,0,255),
// diakhiri RenderFontBuffer, DrawBordersForWideScreen
// bila TheCamera[0x43] != 0, CWidgetButton::Draw widget
// 41 bila non-null, dan bCreditsGoing=false bila
// (float)(line + (uint32)maximumHeight) - scroll < -10.
// Seluruh permukaan sentuh bisa difabrikasi: global
// bCreditsGoing/CreditsStartTime/CTimer::m_snTimeInMilli-
// seconds/RsGlobal/TheText/TheCamera/CTouchInterface::
// m_pWidgets semuanya slot GLOB_DAT kedua DSO, sink
// DefinedState2d/CFont setter/CText::Get/CFont::
// RenderFontBuffer/CCamera::DrawBordersForWideScreen/
// CWidgetButton::Draw semuanya slot JUMP_SLOT, diganti
// perekam pola wave37-109. Tidak ada state/render hidup:
// yang dibandingkan log perekam persis + state fabrikasi
// akhir.
//
// Satu pengecualian dinyatakan eksplisit:
// PrintCreditText TIDAK punya slot GOT di DSO asli
// (TERAMATI: 616 bl langsung ke 0x54DAA8, tanpa
// JUMP_SLOT _ZN8CCredits15PrintCreditTextEffPtRjfb;
// Get sebaliknya 616 bl PLT), jadi ia tidak bisa
// diganti perekam di sisi asli. Ia dijalankan ASLI di
// kedua sisi atas fabrikasi yang sama (RsGlobal per
// sisi, teks dari perekam Get, CFont::GetHeight/
// SetScale/SetColor/PrintString di bawahnya diganti
// perekam GOT), persis pola memcpy tak-dipatch wave109
// tetapi untuk helper 336 byte. Klaim file ini hanya
// RenderCredits; perilaku PrintCreditText tidak diklaim
// di sini (sudah diklaim wave23 sebagai badan) dan
// divergensi di dalamnya akan menggagalkan case ini
// secara konservatif, bukan menggelembungkan klaim.
// Argumen PrintCreditText tetap teramati tidak langsung
// per entri: kunci+urutan lewat log Get, scale lewat
// SetScale, highlight lewat SetColor putih 255 vs abu
// 210, teks lewat pointer PrintString, line+scroll
// lewat y PrintString dan pola terlihat/tidak, space
// antar-entri lewat lompatan y. Float pertama
// PrintCreditText tidak pernah diset pemanggil asli
// (s0 sampah, TERAMATI disasm) dan diabaikan badannya:
// sengaja tidak dibandingkan. CRGBA dibangun ctor asli
// kedua sisi (temp di stack, diteruskan by invisible
// reference); yang dibandingkan nilai 4 byte yang
// diterima SetDropColor/SetColor, isi ctor di seberang
// sink tidak diklaim. Perilaku di seberang semua sink
// perekam (DefinedState2d, isi setter CFont, lookup
// teks asli, render font buffer/border/widget asli,
// GetHeight/SetScale/SetColor/PrintString asli) bukan
// badan RenderCredits dan tidak diklaim.
//
// Yang dibandingkan persis badan RenderCredits: urutan
// 616 kunci persis (termasuk CRED088 6x di indeks
// 96/114/556/562/564/577, Get dipanggil tiap kali),
// space 0/12.5/25/37.5 sebelum entri (trunc fcvtzu),
// scale 1.1 vs 0.78 (201 entri), highlight, scroll
// hoisted sekali (mutasi timer sesudahnya tidak
// berpengaruh), centre dari width yang dibaca sesudah
// DefinedState2d, ekor RenderFontBuffer -> border ->
// widget -> keputusan akhir dengan pembacaan ulang
// TheCamera[0x43]/widget[41]/maximumHeight/bCreditsGoing
// sesudah tiap sink ekor (mutasi perekam membuktikan),
// batas akhir tepat -10 tidak membersihkan vs -11
// membersihkan, wrap start-time masa depan, dimensi
// negatif/nol. Model-check hadir+absen per skrip
// memastikan kedua sisi yang sama-sama no-op tidak
// lulus diam-diam (counts get=616/getHeight=616 wajib).
//
// Yang ditolak gelombang ini: sisa daftar hindari
// wave39-109 utuh (CCheat, NVEvent/AppEventHandler/
// RsEventHandler, RwIm2D/CFont render-print, jpeg,
// deflate/trees, png_image, mpg123, OpenAL/OAL,
// NvAPKInit/Size/Close, RQ draw/texture-target-shader/
// rqInit/SwapBuffers, CdStream/CStreaming,
// EmuRenderTarget/barstate/ImplShader/EmuShader/
// ES2Shader, InteriorShop/BreakObject/clouds/fluff,
// Rs*/skeleton, baintogl/basprigl, RQES2Texture/Shader,
// CGlass/C3dMarkers/CMirrors, im3dpipe, callback
// traversal Clump/Ped/Models, CustomBuilding renderer
// gate, RwRenderState, OpenGLLights, CShadowCamera
// D1/D2, TextureDatabaseRuntime/Entry, PlantMgr/
// PostEffects/WaterLevel, CFileLoader, CAEAudioHardware,
// p2core, MP3Bank, AEStream, ColStore/IplStore,
// Shopping, D0 deleting-dtor, CRope/CRopes, CCollision
// sisa, CAEPedSpeech, Interior_c/Group, CPlayerInfo,
// Fire/Projectile/Coronas/InteriorOffice, Main/Entity/
// Renderer/World, Roadsign/MobileMenu, nested Init/Fx
// Init, loader Init_overlay, sisa besar CObject/CCarCtrl/
// CCamera/CCam/CVehicleModelInfo/Models/Vehicle/Audio/
// Radio, LoadPathSplines, CWeapon/CShadows/CPhysical/
// CAEVehicleAudioEntity mahal, CopyObjectsCB,
// CMemoryMgr::InternalRealloc, CGridRef::Init,
// CPad::UpdatePads/Update, TexelToColor8888,
// SecuromStateDisplay, DoGameState, AND_SystemInitialize,
// CAEStreamingChannel, CAESoundManager::Service,
// nvGetSystemCapabilities, MenuScreen, CPlayerSkin,
// CAEStreamThread, TextureDatabaseEntry,
// CPlantColEntEntry, C3dMarker, DrawBorderAroundTexture/
// GetShadowRwTexture gate/getter, gate/skeleton kecil
// wave61-109, kantong wave92-109 yang sudah tuntas).
// Kandidat berikutnya: sesudah simbol ini tidak ada lagi
// cluster parsial murah yang belum ditolak (sisa
// termurah dtor 4-byte/RQ/NvAPK/MenuScreen dst. semua di
// daftar hindari); gelombang berikut audit ulang sisa
// 1.403 mencari kantong terlewat ala wave92 sebelum
// mengambil simbol besar berikutnya.
//
// Semantik perekam yang memutasi dinyatakan eksplisit:
// DefinedState2d mode 1 mengubah timeMs/width/height
// sebelum scroll+centre dibaca; SetDropColor mode 1
// mengubah timeMs/width/bCreditsGoing sesudah scroll
// hoisted (y harus tetap memakai scroll lama, x memakai
// width baru); Get pada indeks preset mengubah width;
// Get indeks preset mengembalikan teks null (diteruskan
// unchecked ke PrintString perekam); GetHeight
// mengembalikan preset (beralih sesudah N panggilan);
// PrintString pada hitungan preset mengubah height;
// RenderFontBuffer/DrawBorders/WidgetDraw mode 1
// mengubah wide/widget/height/bCreditsGoing sebelum
// keputusan ekor berikutnya. Perekam lain hanya mencatat
// argumen persis (pointer ditag nama fabrikasinya, lane
// uint8/int8/bool hanya byte rendahnya) dan
// mengembalikan preset; Get mengembalikan buffer teks
// fabrikasi bergiliran indeks%8 supaya cache teks
// CRED088 yang menyimpang akan terlihat. Cabang yang
// sengaja tidak dibandingkan: float pertama
// PrintCreditText, isi di seberang semua sink, dan isi
// PrintCreditText selain lewat sink di bawahnya.
//
// Klaim file ini: 1 simbol, 1 case, `reversed`,
// dipanggil literal di body case-nya:
//   w110_credits_rendercredits CCredits::RenderCredits
//                              0x5479C4
//
// BELUM TERBUKTI: file ini belum dijalankan di perangkat
// (ADB offline saat ditulis); slot GOT sink+global di
// DSO terkunci 12527bfd dan di libdtrev.so belum
// terverifikasi (setup gagal eksplisit bila slot wajib
// hilang); verified tidak naik karena file ini ditulis.
// Integrator: regen cases.inc/ledger.inc lewat
// device-test/tools/gen_includes.py; case yang lulus
// menaikkan tepat simbol daftarnya.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cmath>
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

namespace wave110 {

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
std::string fnum(float v) {
    if (std::isnan(v)) return "nan";
    if (std::isinf(v)) return v > 0 ? "inf" : "-inf";
    char buf[64];
    std::snprintf(buf, sizeof buf, "%.6f", (double)v);
    return buf;
}
std::string hex32(unsigned v) {
    char buf[16];
    std::snprintf(buf, sizeof buf, "%08x", v);
    return buf;
}

// Layout TERAMATI Credits.cpp: RsGlobal width +8, height
// +0xC; TheCamera wide byte +0x43; m_pWidgets[41] offset
// 0x148; TheText hanya alamatnya yang diteruskan.
struct Fixture {
    alignas(16) unsigned char rsGlobal[0x20];
    alignas(16) unsigned char camera[0x100];
    alignas(16) unsigned char theText[0x40];
    alignas(16) unsigned char widget[0x40];
    alignas(16) void* widgets[128];
    alignas(16) unsigned char texts[8][0x20];
    alignas(8) uint32_t timeMs;
    alignas(8) uint32_t startTime;
    alignas(8) unsigned char going;
    unsigned char pad[7];
};
Fixture g_fix[2];
int g_side = 0;

int g_counts[16] = {0};
int g_getIdx = 0;
int g_heightIdx = 0;
int g_printIdx = 0;
int g_mutDefined = 0;
int g_mutDrop = 0;
int g_mutGetAt = -1;
int g_getNullAt = -1;
int g_mutPrintAt = -1;
int g_mutRenderBuf = 0;
int g_mutBorders = 0;
int g_mutWidget = 0;
float g_heightRet = 20.0f;
int g_mutHeightAt = -1;
float g_heightRet2 = 10000.0f;

std::string tagPtr(const void* p) {
    if (!p) return "null";
    Fixture& F = g_fix[g_side];
    if (p == F.rsGlobal) return "rsGlobal";
    if (p == F.camera) return "camera";
    if (p == F.theText) return "theText";
    if (p == F.widget) return "widget";
    for (int i = 0; i < 8; ++i)
        if (p == F.texts[i]) return "text" + num(i);
    return "other";
}

void resetRun() {
    g_out.clear();
    std::memset(g_counts, 0, sizeof g_counts);
}

// ---------------------------------------------------------- recorders
void rec_defined() {
    ++g_counts[0];
    Fixture& F = g_fix[g_side];
    out("DefinedState2d[sink](time=" + num(F.timeMs) +
        ",width=" + num(rd<int32_t>(F.rsGlobal, 8)) +
        (g_mutDefined ? ",mutate" : "") + ")");
    if (g_mutDefined == 1) {
        F.timeMs = 4600;
        wr<int32_t>(F.rsGlobal, 8, 1000);
        wr<int32_t>(F.rsGlobal, 0xC, 700);
    }
}
void rec_setBackground(uint8_t a, uint8_t b) {
    ++g_counts[1];
    out("CFont::SetBackground[sink](" + num(a) + "," + num(b) +
        ")");
}
void rec_setCentreSize(float v) {
    ++g_counts[2];
    out("CFont::SetCentreSize[sink](" + fnum(v) + ")");
}
void rec_setOrientation(uint8_t v) {
    ++g_counts[3];
    out("CFont::SetOrientation[sink](" + num(v) + ")");
}
void rec_setProportional(uint8_t v) {
    ++g_counts[4];
    out("CFont::SetProportional[sink](" + num(v) + ")");
}
void rec_setFontStyle(uint8_t v) {
    ++g_counts[5];
    out("CFont::SetFontStyle[sink](" + num(v) + ")");
}
void rec_setEdge(int8_t v) {
    ++g_counts[6];
    out("CFont::SetEdge[sink](" + num(v) + ")");
}
void rec_setDropColor(const void* p) {
    ++g_counts[7];
    Fixture& F = g_fix[g_side];
    out("CFont::SetDropColor[sink](" + hex32(rd<uint32_t>(p, 0)) +
        (g_mutDrop ? ",mutate" : "") + ")");
    if (g_mutDrop == 1) {
        F.timeMs = 999999999u;
        wr<int32_t>(F.rsGlobal, 8, 555);
        F.going = 0;
    }
}
void* rec_get(void* self, const char* key) {
    ++g_counts[8];
    Fixture& F = g_fix[g_side];
    int idx = g_getIdx++;
    void* ret = idx == g_getNullAt
                    ? nullptr
                    : static_cast<void*>(F.texts[idx % 8]);
    out("CText::Get[sink]#" + num(idx) + "(" + tagPtr(self) +
        ",\"" + (key ? key : "<null>") + "\")->" + tagPtr(ret) +
        (idx == g_mutGetAt ? ",mutateWidth" : ""));
    if (idx == g_mutGetAt) wr<int32_t>(F.rsGlobal, 8, 200);
    return ret;
}
float rec_getHeight(unsigned full) {
    ++g_counts[9];
    int idx = g_heightIdx++;
    float ret =
        (g_mutHeightAt >= 0 && idx >= g_mutHeightAt)
            ? g_heightRet2
            : g_heightRet;
    out("CFont::GetHeight[sink]#" + num(idx) + "(" +
        num(full & 1u) + ")->" + fnum(ret));
    return ret;
}
void rec_setScale(float v) {
    ++g_counts[10];
    out("CFont::SetScale[sink](" + fnum(v) + ")");
}
void rec_setColor(const void* p) {
    ++g_counts[11];
    out("CFont::SetColor[sink](" + hex32(rd<uint32_t>(p, 0)) +
        ")");
}
void rec_printString(float x, float y, void* text) {
    ++g_counts[12];
    Fixture& F = g_fix[g_side];
    int idx = g_printIdx++;
    out("CFont::PrintString[sink]#" + num(idx) + "(" + fnum(x) +
        "," + fnum(y) + "," + tagPtr(text) +
        (idx == g_mutPrintAt ? ",mutateHeight" : "") + ")");
    if (idx == g_mutPrintAt) wr<int32_t>(F.rsGlobal, 0xC, 19000);
}
void rec_renderFontBuffer() {
    ++g_counts[13];
    Fixture& F = g_fix[g_side];
    out("CFont::RenderFontBuffer[sink](wide=" +
        num(F.camera[0x43]) +
        ",widget=" + tagPtr(F.widgets[41]) +
        ",height=" + num(rd<int32_t>(F.rsGlobal, 0xC)) +
        ",going=" + num(F.going) +
        (g_mutRenderBuf ? ",mutate" : "") + ")");
    if (g_mutRenderBuf == 1) {
        F.camera[0x43] = 0;
        F.widgets[41] = nullptr;
        wr<int32_t>(F.rsGlobal, 0xC, -20000);
        F.going = 1;
    }
}
void rec_drawBorders(void* self) {
    ++g_counts[14];
    Fixture& F = g_fix[g_side];
    out("CCamera::DrawBordersForWideScreen[sink](" +
        tagPtr(self) + (g_mutBorders ? ",mutate" : "") + ")");
    if (g_mutBorders == 1) {
        F.widgets[41] = nullptr;
        wr<int32_t>(F.rsGlobal, 0xC, -20000);
        F.going = 1;
    }
}
void rec_widgetDraw(void* self) {
    ++g_counts[15];
    Fixture& F = g_fix[g_side];
    out("CWidgetButton::Draw[sink](" + tagPtr(self) +
        (g_mutWidget ? ",mutate" : "") + ")");
    if (g_mutWidget == 1) {
        wr<int32_t>(F.rsGlobal, 0xC, -20000);
        F.going = 1;
    }
}

// ------------------------------------------------------------- seeding
void seedBase(int side) {
    Fixture& F = g_fix[side];
    std::memset(&F, 0, sizeof F);
    for (int k = 0; k < 0x20; ++k) F.rsGlobal[k] = 0xA0;
    wr<int32_t>(F.rsGlobal, 8, 801);
    wr<int32_t>(F.rsGlobal, 0xC, 600);
    for (int k = 0; k < 0x100; ++k)
        F.camera[k] = (unsigned char)(0xB0 + (k & 0xF));
    F.camera[0x43] = 0;
    for (int k = 0; k < 0x40; ++k) {
        F.theText[k] = 0xC0;
        F.widget[k] = 0xD0;
    }
    for (int i = 0; i < 8; ++i) {
        for (int k = 0; k < 0x20; ++k) F.texts[i][k] = 0xE0;
        wr<uint16_t>(F.texts[i], 0, (uint16_t)(0x100 + i));
    }
    F.timeMs = 2300;
    F.startTime = 0;
    F.going = 1;
    g_getIdx = 0;
    g_heightIdx = 0;
    g_printIdx = 0;
    g_mutDefined = 0;
    g_mutDrop = 0;
    g_mutGetAt = -1;
    g_getNullAt = -1;
    g_mutPrintAt = -1;
    g_mutRenderBuf = 0;
    g_mutBorders = 0;
    g_mutWidget = 0;
    g_heightRet = 20.0f;
    g_mutHeightAt = -1;
    g_heightRet2 = 10000.0f;
}
void dumpState() {
    Fixture& F = g_fix[g_side];
    out("state going=" + num(F.going) +
        " start=" + num(F.startTime) + " time=" + num(F.timeMs) +
        " width=" + num(rd<int32_t>(F.rsGlobal, 8)) +
        " height=" + num(rd<int32_t>(F.rsGlobal, 0xC)) +
        " wide=" + num(F.camera[0x43]) +
        " widget=" + tagPtr(F.widgets[41]));
    out("counts defined=" + num(g_counts[0]) +
        " bg=" + num(g_counts[1]) +
        " centre=" + num(g_counts[2]) +
        " orient=" + num(g_counts[3]) +
        " prop=" + num(g_counts[4]) +
        " style=" + num(g_counts[5]) +
        " edge=" + num(g_counts[6]) +
        " drop=" + num(g_counts[7]) +
        " get=" + num(g_counts[8]) +
        " getHeight=" + num(g_counts[9]) +
        " setScale=" + num(g_counts[10]) +
        " setColor=" + num(g_counts[11]) +
        " print=" + num(g_counts[12]) +
        " renderBuf=" + num(g_counts[13]) +
        " borders=" + num(g_counts[14]) +
        " widgetDraw=" + num(g_counts[15]));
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

struct Sink {
    const char* name;
    void* fn;
};
const Sink kSinks[] = {
    {"_Z14DefinedState2dv",
     reinterpret_cast<void*>(&rec_defined)},
    {"_ZN5CFont13SetBackgroundEhh",
     reinterpret_cast<void*>(&rec_setBackground)},
    {"_ZN5CFont13SetCentreSizeEf",
     reinterpret_cast<void*>(&rec_setCentreSize)},
    {"_ZN5CFont14SetOrientationEh",
     reinterpret_cast<void*>(&rec_setOrientation)},
    {"_ZN5CFont15SetProportionalEh",
     reinterpret_cast<void*>(&rec_setProportional)},
    {"_ZN5CFont12SetFontStyleEh",
     reinterpret_cast<void*>(&rec_setFontStyle)},
    {"_ZN5CFont7SetEdgeEa",
     reinterpret_cast<void*>(&rec_setEdge)},
    {"_ZN5CFont12SetDropColorE5CRGBA",
     reinterpret_cast<void*>(&rec_setDropColor)},
    {"_ZN5CText3GetEPKc", reinterpret_cast<void*>(&rec_get)},
    {"_ZN5CFont9GetHeightEb",
     reinterpret_cast<void*>(&rec_getHeight)},
    {"_ZN5CFont8SetScaleEf",
     reinterpret_cast<void*>(&rec_setScale)},
    {"_ZN5CFont8SetColorE5CRGBA",
     reinterpret_cast<void*>(&rec_setColor)},
    {"_ZN5CFont11PrintStringEffPt",
     reinterpret_cast<void*>(&rec_printString)},
    {"_ZN5CFont16RenderFontBufferEv",
     reinterpret_cast<void*>(&rec_renderFontBuffer)},
    {"_ZN7CCamera24DrawBordersForWideScreenEv",
     reinterpret_cast<void*>(&rec_drawBorders)},
    {"_ZN13CWidgetButton4DrawEv",
     reinterpret_cast<void*>(&rec_widgetDraw)},
};

const char* const kClaimName = "_ZN8CCredits13RenderCreditsEv";

bool setup(dt::Ctx& c, Sides& s, void* fn[2]) {
    fn[0] = c.origFn(kClaimName);
    fn[1] = c.revFn(kClaimName);
    if (!fn[0] || !fn[1]) {
        c.check(false, kClaimName);
        return false;
    }
    bool ok = true;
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
    auto patchName = [&](int side, const char* name,
                         const char* alt, void* value,
                         bool& found) {
        const char* names[2] = {name, alt};
        for (const char* nm : names) {
            if (!nm) continue;
            if (side)
                patchSlots(side, std::string("rev_") + nm, value,
                           found);
            patchSlots(side, nm, value, found);
        }
    };
    for (int side = 0; side < 2; ++side) {
        for (const Sink& sink : kSinks) {
            bool found = false;
            patchName(side, sink.name, nullptr, sink.fn, found);
            c.check(found,
                    (std::string("w110 slot GOT ") +
                     (side ? "rev " : "orig ") + sink.name)
                        .c_str());
            if (!found) ok = false;
        }
        Fixture& F = g_fix[side];
        struct Global {
            const char* name;
            const char* alt;
            void* value;
        };
        const Global globals[] = {
            {"_ZN8CCredits13bCreditsGoingE", nullptr, &F.going},
            {"_ZN8CCredits16CreditsStartTimeE", nullptr,
             &F.startTime},
            {"_ZN6CTimer22m_snTimeInMillisecondsE", nullptr,
             &F.timeMs},
            {"RsGlobal", "_Z8RsGlobal", (void*)F.rsGlobal},
            {"TheText", "_Z7TheText", (void*)F.theText},
            {"TheCamera", "_Z9TheCamera", (void*)F.camera},
            {"_ZN15CTouchInterface10m_pWidgetsE", nullptr,
             (void*)F.widgets},
        };
        for (const Global& g : globals) {
            bool found = false;
            patchName(side, g.name, g.alt, g.value, found);
            c.check(found,
                    (std::string("w110 slot GOT data ") +
                     (side ? "rev " : "orig ") + g.name)
                        .c_str());
            if (!found) ok = false;
        }
    }
    c.check(ok, "w110 GOT patch sink+global RenderCredits");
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

} // namespace wave110

// ------------------------------------------------------------- cases
DT_TEST(wave110, w110_credits_rendercredits,
        "_ZN8CCredits13RenderCreditsEv") {
    using namespace wave110;
    Sides sides;
    void* fn[2];
    if (!setup(c, sides, fn)) return;
    auto call = [&](int side) {
        reinterpret_cast<void (*)()>(fn[side])();
        dumpState();
    };
    script(c,
           {"DefinedState2d[sink](time=2300,width=801)",
            "CFont::SetBackground[sink](0,0)",
            "CFont::SetCentreSize[sink](736.919983)",
            "CFont::SetOrientation[sink](0)",
            "CFont::SetProportional[sink](1)",
            "CFont::SetFontStyle[sink](1)",
            "CFont::SetEdge[sink](0)",
            "CFont::SetDropColor[sink](ff000000)",
            "CText::Get[sink]#0(theText,\"CRED000\")->text0",
            "CFont::GetHeight[sink]#0(0)->20.000000",
            "CFont::SetScale[sink](1.100000)",
            "CFont::SetColor[sink](ff000000)",
            "CFont::PrintString[sink]#0(400.000000,500.000000,"
            "text0)",
            "CFont::SetColor[sink](ffffffff)",
            "CFont::PrintString[sink]#1(399.000000,499.000000,"
            "text0)",
            "CText::Get[sink]#1(theText,\"CRED001\")->text1",
            "CFont::PrintString[sink]#2(400.000000,559.000000,"
            "text1)",
            "CFont::PrintString[sink]#4(400.000000,581.000000,"
            "text2)",
            "CText::Get[sink]#96(theText,\"CRED088\")->text0",
            "CText::Get[sink]#266(theText,\"CRED279\")->text2",
            "CText::Get[sink]#615(theText,\"CRED716\")->text7",
            "CFont::RenderFontBuffer[sink](wide=1,widget=widget,"
            "height=600,going=1)",
            "CCamera::DrawBordersForWideScreen[sink](camera)",
            "CWidgetButton::Draw[sink](widget)",
            "state going=1 start=0 time=2300 width=801 "
            "height=600 wide=1 widget=widget",
            "counts defined=1 bg=1 centre=1 orient=1 prop=1 "
            "style=1 edge=1 drop=1 get=616 getHeight=616 "
            "setScale=3 setColor=6 print=6 renderBuf=1 "
            "borders=1 widgetDraw=1"},
           {"CText::Get[sink]#616", "640.000000",
            "CFont::SetScale[sink](0.780000)"},
           "w110 baseline scroll100 tiga terlihat",
           [&](int side) {
               g_fix[side].camera[0x43] = 1;
               g_fix[side].widgets[41] =
                   (void*)g_fix[side].widget;
               call(side);
           });
    script(c,
           {"CFont::SetCentreSize[sink](942.080017)",
            "CFont::PrintString[sink]#0(512.000000,1000.000000,"
            "text0)",
            "CFont::SetScale[sink](0.780000)",
            "CFont::SetColor[sink](ffd2d2d2)",
            "CText::Get[sink]#577(theText,\"CRED088\")->text1",
            "CFont::PrintString[sink]#1230(512.000000,"
            "17094.000000,text7)",
            "CFont::PrintString[sink]#1231(511.000000,"
            "17093.000000,text7)",
            "state going=1 start=0 time=391000 width=1024 "
            "height=18000 wide=0 widget=null",
            "get=616 getHeight=616 setScale=616 setColor=1232 "
            "print=1232 renderBuf=1 borders=0 widgetDraw=0"},
           {"DrawBordersForWideScreen[sink]",
            "CWidgetButton::Draw[sink]"},
           "w110 semua 616 terlihat scroll17000",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.timeMs = 391000;
               wr<int32_t>(F.rsGlobal, 8, 1024);
               wr<int32_t>(F.rsGlobal, 0xC, 18000);
               call(side);
           });
    script(c,
           {"CFont::SetCentreSize[sink](0.000000)",
            "state going=0 start=0 time=100000000 width=0 "
            "height=600 wide=0 widget=null",
            "get=616 getHeight=616 setScale=0 setColor=0 "
            "print=0 renderBuf=1 borders=0 widgetDraw=0"},
           {"CFont::PrintString[sink]",
            "DrawBordersForWideScreen[sink]"},
           "w110 scroll raksasa kredit berakhir",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.timeMs = 100000000;
               wr<int32_t>(F.rsGlobal, 8, 0);
               call(side);
           });
    script(c,
           {"CFont::SetCentreSize[sink](-92.000000)",
            "CCamera::DrawBordersForWideScreen[sink](camera)",
            "CWidgetButton::Draw[sink](widget)",
            "state going=0 start=5000 time=1000 width=-100 "
            "height=-50 wide=2 widget=widget",
            "CFont::SetCentreSize[sink](2.760000)",
            "state going=1 start=7000 time=7000 width=3 "
            "height=0 wide=0 widget=null",
            "get=1232 getHeight=1232 setScale=0 setColor=0 "
            "print=0 renderBuf=2 borders=1 widgetDraw=1"},
           {"CFont::PrintString[sink]"},
           "w110 wrap start masa depan dimensi negatif nol",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.timeMs = 1000;
               F.startTime = 5000;
               F.going = 0;
               wr<int32_t>(F.rsGlobal, 8, -100);
               wr<int32_t>(F.rsGlobal, 0xC, -50);
               F.camera[0x43] = 2;
               F.widgets[41] = (void*)F.widget;
               call(side);
               seedBase(side);
               F.timeMs = 7000;
               F.startTime = 7000;
               wr<int32_t>(F.rsGlobal, 8, 3);
               wr<int32_t>(F.rsGlobal, 0xC, 0);
               call(side);
           });
    script(c,
           {"state going=1 start=0 time=393898 width=801 "
            "height=1000 wide=0 widget=null",
            "state going=0 start=0 time=393921 width=801 "
            "height=1000 wide=0 widget=null",
            "get=1232 getHeight=1232 setScale=0 setColor=0 "
            "print=0 renderBuf=2 borders=0 widgetDraw=0"},
           {"CFont::PrintString[sink]"},
           "w110 batas akhir tepat -10 vs -11",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.timeMs = 393898; // scroll 17126, expr -10
               wr<int32_t>(F.rsGlobal, 0xC, 1000);
               call(side);
               seedBase(side);
               F.timeMs = 393921; // scroll 17127, expr -11
               wr<int32_t>(F.rsGlobal, 0xC, 1000);
               call(side);
           });
    script(c,
           {"DefinedState2d[sink](time=2300,width=801,mutate)",
            "CFont::SetCentreSize[sink](920.000000)",
            "CFont::SetDropColor[sink](ff000000,mutate)",
            "CFont::PrintString[sink]#0(277.000000,500.000000,"
            "text0)",
            "CFont::PrintString[sink]#8(277.000000,662.000000,"
            "text4)",
            "state going=0 start=0 time=999999999 width=555 "
            "height=700 wide=1 widget=widget",
            "get=616 getHeight=616 setScale=5 setColor=10 "
            "print=10 renderBuf=1 borders=1 widgetDraw=1"},
           {"CFont::PrintString[sink]#10"},
           "w110 mutasi defined drop scroll hoisted width baru",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.camera[0x43] = 1;
               F.widgets[41] = (void*)F.widget;
               g_mutDefined = 1;
               g_mutDrop = 1;
               call(side);
           });
    script(c,
           {"CFont::RenderFontBuffer[sink](wide=1,widget=widget,"
            "height=600,going=1,mutate)",
            "state going=0 start=0 time=2300 width=801 "
            "height=-20000 wide=0 widget=null",
            "CCamera::DrawBordersForWideScreen[sink](camera,"
            "mutate)",
            "state going=0 start=0 time=2300 width=801 "
            "height=-20000 wide=1 widget=null",
            "CWidgetButton::Draw[sink](widget,mutate)",
            "state going=0 start=0 time=2300 width=801 "
            "height=-20000 wide=0 widget=widget",
            "get=1848 getHeight=1848 setScale=9 setColor=18 "
            "print=18 renderBuf=3 borders=1 widgetDraw=1"},
           {},
           "w110 mutasi ekor renderbuf borders widget",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.camera[0x43] = 1;
               F.widgets[41] = (void*)F.widget;
               g_mutRenderBuf = 1;
               call(side);
               seedBase(side);
               F.camera[0x43] = 1;
               F.widgets[41] = (void*)F.widget;
               g_mutBorders = 1;
               call(side);
               seedBase(side);
               F.widgets[41] = (void*)F.widget;
               g_mutWidget = 1;
               call(side);
           });
    script(c,
           {"CText::Get[sink]#5(theText,\"CRED005\")->null",
            "CFont::PrintString[sink]#10(512.000000,1221.000000,"
            "null)",
            "CText::Get[sink]#10(theText,\"CRD009A\")->text2"
            ",mutateWidth",
            "CFont::PrintString[sink]#20(100.000000,1405.000000,"
            "text2)",
            "CFont::PrintString[sink]#30(100.000000,1552.000000,"
            "text7,mutateHeight)",
            "CFont::PrintString[sink]#32(100.000000,2611.000000,"
            "text0)",
            "get=616 getHeight=616 setScale=616 setColor=1232 "
            "print=1232 renderBuf=1 borders=0 widgetDraw=0"},
           {},
           "w110 mutasi get width print height teks null",
           [&](int side) {
               Fixture& F = g_fix[side];
               F.timeMs = 391000;
               wr<int32_t>(F.rsGlobal, 8, 1024);
               wr<int32_t>(F.rsGlobal, 0xC, 18000);
               g_getNullAt = 5;
               g_mutGetAt = 10;
               g_mutPrintAt = 30;
               call(side);
           });
    script(c,
           {"CFont::GetHeight[sink]#4(0)->20.000000",
            "CFont::GetHeight[sink]#5(0)->10000.000000",
            "CFont::PrintString[sink]#0(400.000000,-179.000000,"
            "text5)",
            "get=616 getHeight=616 setScale=24 setColor=48 "
            "print=48 renderBuf=1 borders=0 widgetDraw=0",
            "state going=1 start=0 time=23000 width=801 "
            "height=600 wide=0 widget=null"},
           {},
           "w110 getheight beralih batas bawah terlihat",
           [&](int side) {
               g_fix[side].timeMs = 23000; // scroll 1000
               g_mutHeightAt = 5;
               call(side);
           });
}
