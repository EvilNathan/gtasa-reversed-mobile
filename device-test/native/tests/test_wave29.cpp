// Differential A/B wave 29: klasifikasi bucket F (AUDIT-SISA.md)
// di HEAD 5eedda3, verified 12.636/18.265.
//
// Pool F audit (HEAD 2705d6c) = 881 baris: RenderWare 296,
// World/Streaming 201, Game/Other 101, OpenAL 65, Core/Math 54,
// Platform/Input 46, Audio 35, jpeg 39, Entity/Physics 17,
// mpg123 13, OSWrapper base 9, FX 2, Camera 2, Collision 1.
// Wave27 sesudah audit mengklaim 39 baris F (RW 29 + jpeg 11,
// selisih deteksi tier Collision/Game 2), jadi pool F saat file
// ini ditulis = 842 baris (dihitung ulang: sisa ledger belum
// verified, mangled belum diklaim DT_TEST native mana pun, tanpa
// tier proposal terdeteksi, tanpa draft-claim, tanpa pola D).
// Rekonstruksi cocok persis dengan tabel audit untuk OpenAL 65,
// Core/Math 54, World/Streaming 201, Platform/Input 46, Audio
// 35, Entity/Physics 17, mpg123 13, OSWrapper base 9, FX 2,
// Camera 2; Game/Other 100 (audit 101), RenderWare 267 (296
// - 29 wave27), jpeg 28 (39 - 11 wave27), Collision 3 (audit 1,
// beda deteksi format tier).
//
// Klasifikasi 842 baris F (tier per baris, definisi di bawah):
//   langsung 118  A/B penuh jujur; 73 diklaim file ini
//                 (11 case), 45 sisanya (RenderWare kecil,
//                 lights, jpeg quality/fdct) diklaim worker
//                 paralel test_wave28.cpp — tidak diduplikasi
//                 di sini agar klaim DT_TEST tetap unik
//   parsial  518  logika in-process tapi butuh state hidup /
//                 fixture yang belum jujur (engine RW, pool/
//                 world hidup, cache/IMG, audio manager,
//                 interior/shadow state, decoder stream, ...)
//   tidak    206  GL/render submit, thread, JNI/JavaVM, file
//                 IO, main loop / lifecycle engine
// Per grup (total/langsung/parsial/tidak): Game/Other
// 100/37/48/15, OpenAL 65/19/29/17, Core/Math 54/1/35/18,
// RenderWare 267/43/128/96, World/Streaming 201/0/149/52,
// Platform/Input 46/0/42/4, Audio 35/0/35/0, jpeg 28/6/22/0,
// Entity/Physics 17/6/9/2, mpg123 13/0/13/0, OSWrapper base
// 9/6/3/0, Collision 3/0/3/0, FX 2/0/1/1, Camera 2/0/1/1.
//
// Hanya kelas langsung yang diklaim: badan penuh teramati dari
// argumen fabrikasi + global yang di-seed identik kedua sisi
// lalu dipulihkan, return/efek dibandingkan, pointer
// dinormalisasi (null/non-null/identitas slot/relasi), tidak
// ada check(true) skeleton kecuali sesudah panggilan bare-ret
// kedua sisi (pola wave25), tidak ada jalur gate-saja: setiap
// fungsi dipanggil pada cabang-cabang yang membentuk badannya
// (mis. attach valid+invalid, handler attached+tidak, pool
// valid+invalid, warna grey+non-grey, timer flash on+off).
// Yang sengaja TIDAK diklaim walau kecil: RsTimer/psTimer
// (waktu), CCheat *Cheat 8-byte (tail VehicleCheat spawn
// hidup), emu_ArraysDrawStored/RQ_Command_rqSwapBuffers/
// _rxWorldDevicePluginAttach (orig bare-ret, rev melakukan
// kerja GL/registry: klaim akan menguji divergensi stub),
// CAudioEngine Report* (forward ke manager hidup), shutdown
// tekstur-null dan update-loop-inaktif (gate-saja).
//
// BELUM TERBUKTI: belum di-build/dijalankan di perangkat
// (tugas worker: tulis saja). Case yang lulus menaikkan tepat
// simbol daftarnya; tidak ada yang verified karena ditulis.
#define _GNU_SOURCE 1
#include "../framework.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace wave29 {

using i32 = int32_t;
using u32 = uint32_t;
using u8 = uint8_t;
using u16 = uint16_t;

template <typename T> T& at(void* base, int off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}
template <typename T> const T& at(const void* base, int off) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + off);
}

struct Side {
    dt::Ctx* c = nullptr;
    bool rev = false;
    template <typename T> T fn(const char* m) const {
        T f = rev ? c->rev<T>(m) : c->orig<T>(m);
        if (!f) c->check(false, m);
        return f;
    }
    void* sym(const char* m) const {
        // Fail-closed seperti fn()/data() (batch20): dulu sym()
        // opsional diam-diam -- slot/vtable yang dibandingkan ke
        // nullptr bisa lolos kesetaraan null==null, dan cek
        // `if (vt)` melewati identitas vtable tanpa catatan.
        // Semua pemakai sym() mengharapkan simbol ada.
        void* f = rev ? c->revFn(m) : c->origFn(m);
        if (!f) c->check(false, m);
        return f;
    }
    template <typename T> T* data(const char* m) const {
        T* p = rev ? c->rev<T*>(m) : c->orig<T*>(m);
        if (!p) c->check(false, m);
        return p;
    }
};
struct Pair {
    Side o, r;
    explicit Pair(dt::Ctx& c) {
        o.c = &c; o.rev = false;
        r.c = &c; r.rev = true;
    }
};

// Snapshot/restore a global block on both sides.
struct Guard {
    char* o = nullptr;
    char* r = nullptr;
    size_t n = 0;
    std::string savedO, savedR;
    Guard(const Side& so, const Side& sr, const char* name, size_t n_)
        : n(n_) {
        o = so.data<char>(name);
        r = sr.data<char>(name);
        if (o) savedO.assign(o, n);
        if (r) savedR.assign(r, n);
    }
    ~Guard() {
        if (o && savedO.size() == n) std::memcpy(o, savedO.data(), n);
        if (r && savedR.size() == n) std::memcpy(r, savedR.data(), n);
    }
    void seed(const void* bytes) {
        if (o) std::memcpy(o, bytes, n);
        if (r) std::memcpy(r, bytes, n);
    }
    bool ok() const { return o && r; }
};

void expectBytes(dt::Ctx& c, const void* a, const void* b, size_t n,
                 const char* what) {
    c.expectMem(a, b, n, what);
}

// Recording input handler (RsInputDeviceAttach / handlers).
struct Rec { int event; int32_t param; };
std::vector<Rec> g_rec;
int32_t g_recRet = 1;
int32_t recHandler(int32_t event, void* param) {
    g_rec.push_back({event, param ? *static_cast<int32_t*>(param) : -777});
    return g_recRet;
}
int g_suspendCalls = 0;
int g_resumeCalls = 0;
void recSuspend() { ++g_suspendCalls; }
void recResume() { ++g_resumeCalls; }
int g_starterCalls = 0;
int starterFn(void* arg) {
    ++g_starterCalls;
    return arg ? *static_cast<int*>(arg) + 5 : -1;
}
void cbStubA(void*, void*) {}
void cbStubB(void*, void*) {}

} // namespace wave29

using namespace wave29;

// ----------------------------------------------------------------
// Skeleton stubs: badan penuh adalah tail-call ke ps* kosong /
// konstanta (TERAMATI source Skeleton.cpp + Osw.cpp).
DT_TEST(wave29, w29_skeleton_stubs,
        "_Z18RsPathGetSeparatorv", "_Z13RsAlwaysOnTopi",
        "_Z21RsRegisterImageLoaderv", "_Z20RsMouseSetVisibilityi",
        "_Z13RsMouseSetPosP5RwV2d", "_Z14RsSelectDevicev",
        "_Z11RsTerminatev", "_Z12RsGrabScreenP8RwCamera",
        "_Z14NotifyTrapFirej", "_Z17NotifyTriggerFailj") {
    Pair p(c);
    auto sepO = p.o.fn<char (*)()>("_Z18RsPathGetSeparatorv");
    auto sepR = p.r.fn<char (*)()>("_Z18RsPathGetSeparatorv");
    if (sepO && sepR) c.expectEq<int>(sepO(), sepR(), "RsPathGetSeparator");
    auto topO = p.o.fn<void (*)(int32_t)>("_Z13RsAlwaysOnTopi");
    auto topR = p.r.fn<void (*)(int32_t)>("_Z13RsAlwaysOnTopi");
    auto regO = p.o.fn<int32_t (*)()>("_Z21RsRegisterImageLoaderv");
    auto regR = p.r.fn<int32_t (*)()>("_Z21RsRegisterImageLoaderv");
    if (regO && regR)
        c.expectEq<int32_t>(regO(), regR(), "RsRegisterImageLoader");
    auto visO = p.o.fn<void (*)(int32_t)>("_Z20RsMouseSetVisibilityi");
    auto visR = p.r.fn<void (*)(int32_t)>("_Z20RsMouseSetVisibilityi");
    auto posO = p.o.fn<void (*)(void*)>("_Z13RsMouseSetPosP5RwV2d");
    auto posR = p.r.fn<void (*)(void*)>("_Z13RsMouseSetPosP5RwV2d");
    auto selO = p.o.fn<int32_t (*)()>("_Z14RsSelectDevicev");
    auto selR = p.r.fn<int32_t (*)()>("_Z14RsSelectDevicev");
    if (selO && selR) c.expectEq<int32_t>(selO(), selR(), "RsSelectDevice");
    auto termO = p.o.fn<void (*)()>("_Z11RsTerminatev");
    auto termR = p.r.fn<void (*)()>("_Z11RsTerminatev");
    auto grabO = p.o.fn<void* (*)(void*)>("_Z12RsGrabScreenP8RwCamera");
    auto grabR = p.r.fn<void* (*)(void*)>("_Z12RsGrabScreenP8RwCamera");
    auto trapO = p.o.fn<void (*)(uint32_t)>("_Z14NotifyTrapFirej");
    auto trapR = p.r.fn<void (*)(uint32_t)>("_Z14NotifyTrapFirej");
    auto failO = p.o.fn<void (*)(uint32_t)>("_Z17NotifyTriggerFailj");
    auto failR = p.r.fn<void (*)(uint32_t)>("_Z17NotifyTriggerFailj");
    float v2d[2] = {3.5f, -2.5f};
    char cam[0x40] = {};
    for (int32_t v : {0, 1, -1, 7}) {
        if (topO) topO(v);
        if (topR) topR(v);
        if (visO) visO(v);
        if (visR) visR(v);
    }
    if (posO) posO(v2d);
    if (posR) posR(v2d);
    if (posO) posO(nullptr);
    if (posR) posR(nullptr);
    c.expectF32(v2d[0], 3.5f, "RsMouseSetPos untouched x");
    if (termO) termO();
    if (termR) termR();
    if (grabO && grabR)
        c.check((grabO(cam) == nullptr) == (grabR(cam) == nullptr),
                "RsGrabScreen null-ness");
    for (uint32_t id : {0u, 1u, 0xFFFFFFFFu}) {
        if (trapO) trapO(id);
        if (trapR) trapR(id);
        if (failO) failO(id);
        if (failR) failR(id);
    }
    c.check(true, "bare-ret stubs called both sides");
}

// RsGlobal layout (Skeleton.h): quit +0x14, keyboard +0x20,
// mouse +0x30, pad +0x40; device {type +0, attached +4,
// handler +8}, size 0x50.
DT_TEST(wave29, w29_skeleton_input,
        "_Z17RsKeyFromScanCodehi",
        "_Z19RsInputDeviceAttach17RsInputDeviceTypePF13RsEventStatus7RsEventPvE",
        "_Z22RsKeyboardEventHandler7RsEventPv",
        "_Z19RsMouseEventHandler7RsEventPv",
        "_Z17RsPadEventHandler7RsEventPv", "_Z7QuitAppv",
        "_Z18AttachInputDevicesv") {
    Pair p(c);
    auto keyO = p.o.fn<char (*)(uint8_t, int32_t)>("_Z17RsKeyFromScanCodehi");
    auto keyR = p.r.fn<char (*)(uint8_t, int32_t)>("_Z17RsKeyFromScanCodehi");
    if (keyO && keyR) {
        for (int shifted : {0, 1, 2, -1})
            for (int code = 0; code < 256; ++code)
                c.expectEq<int>(static_cast<uint8_t>(keyO(
                                    static_cast<uint8_t>(code), shifted)),
                                static_cast<uint8_t>(keyR(
                                    static_cast<uint8_t>(code), shifted)),
                                "RsKeyFromScanCode sweep");
    }
    Guard rs(p.o, p.r, "RsGlobal", 0x50);
    if (!rs.ok()) return;
    using AttachFn = int32_t (*)(int32_t, void*);
    using HandlerFn = int32_t (*)(int32_t, void*);
    auto attO = p.o.fn<AttachFn>(
        "_Z19RsInputDeviceAttach17RsInputDeviceTypePF13RsEventStatus7RsEventPvE");
    auto attR = p.r.fn<AttachFn>(
        "_Z19RsInputDeviceAttach17RsInputDeviceTypePF13RsEventStatus7RsEventPvE");
    const char* handlerNames[3] = {"_Z22RsKeyboardEventHandler7RsEventPv",
                                   "_Z19RsMouseEventHandler7RsEventPv",
                                   "_Z17RsPadEventHandler7RsEventPv"};
    HandlerFn hO[3], hR[3];
    for (int i = 0; i < 3; ++i) {
        hO[i] = p.o.fn<HandlerFn>(handlerNames[i]);
        hR[i] = p.r.fn<HandlerFn>(handlerNames[i]);
    }
    char zero[0x50] = {};
    // Not attached: handlers return rsEVENTNOTPROCESSED (2).
    rs.seed(zero);
    int32_t param = 42;
    for (int i = 0; i < 3; ++i) {
        g_rec.clear();
        int32_t ro = hO[i] ? hO[i](9, &param) : -1;
        int32_t rr = hR[i] ? hR[i](9, &param) : -1;
        c.expectEq<int32_t>(ro, rr, "handler not-attached return");
        c.check(g_rec.empty(), "handler not-attached no dispatch");
    }
    // Attach valid types, compare RsGlobal bytes (handler pointer
    // is the same adapter stub on both sides).
    for (int32_t type : {0, 1, 2, 3, -1, 100}) {
        rs.seed(zero);
        int32_t ro = attO ? attO(type, reinterpret_cast<void*>(&recHandler)) : -1;
        std::string snapO(rs.o, 0x50);
        rs.seed(zero);
        int32_t rr = attR ? attR(type, reinterpret_cast<void*>(&recHandler)) : -1;
        c.expectEq<int32_t>(ro, rr, "RsInputDeviceAttach return");
        expectBytes(c, snapO.data(), rs.r, 0x50, "RsGlobal after attach");
    }
    // Attached dispatch, both sides, recorded event/param/return.
    for (int i = 0; i < 3; ++i) {
        for (int side = 0; side < 2; ++side) {
            rs.seed(zero);
            AttachFn att = side == 0 ? attO : attR;
            HandlerFn h = side == 0 ? hO[i] : hR[i];
            if (att) att(i, reinterpret_cast<void*>(&recHandler));
            g_rec.clear();
            g_recRet = 1 + i;
            int32_t ret = h ? h(30 + i, &param) : -1;
            c.expectEq<int32_t>(ret, g_recRet, "handler dispatch return");
            c.check(g_rec.size() == 1 && g_rec[0].event == 30 + i &&
                        g_rec[0].param == 42,
                    "handler dispatch recorded");
        }
    }
    // QuitApp sets quit=1, rest untouched.
    auto quitO = p.o.fn<void (*)()>("_Z7QuitAppv");
    auto quitR = p.r.fn<void (*)()>("_Z7QuitAppv");
    char poison[0x50];
    std::memset(poison, 0x5A, sizeof(poison));
    rs.seed(poison);
    if (quitO) quitO();
    std::string snapO(rs.o, 0x50);
    rs.seed(poison);
    if (quitR) quitR();
    expectBytes(c, snapO.data(), rs.r, 0x50, "RsGlobal after QuitApp");
    c.expectEq<int32_t>(at<int32_t>(rs.r, 0x14), 1, "quit flag");
    // AttachInputDevices: pad attached with side's PadHandler.
    auto aidO = p.o.fn<int32_t (*)()>("_Z18AttachInputDevicesv");
    auto aidR = p.r.fn<int32_t (*)()>("_Z18AttachInputDevicesv");
    rs.seed(zero);
    int32_t ro = aidO ? aidO() : -1;
    void* padHandlerO = at<void*>(rs.o, 0x40 + 8);
    int32_t padAttachedO = at<int32_t>(rs.o, 0x40 + 4);
    rs.seed(zero);
    int32_t rr = aidR ? aidR() : -1;
    void* padHandlerR = at<void*>(rs.r, 0x40 + 8);
    c.expectEq<int32_t>(ro, rr, "AttachInputDevices return");
    c.expectEq<int32_t>(padAttachedO, at<int32_t>(rs.r, 0x40 + 4),
                        "pad attached");
    c.check(padHandlerO == p.o.sym("_ZL10PadHandler7RsEventPv"),
            "pad handler is orig PadHandler");
    c.check(padHandlerR == p.r.sym("_ZL10PadHandler7RsEventPv"),
            "pad handler is rev PadHandler");
}

DT_TEST(wave29, w29_game_state_securom, "_Z13IsPlayingGamev",
        "_Z18SecuromDisplayInitv") {
    Pair p(c);
    Guard state(p.o, p.r, "_Z10gGameState", 4);
    auto playO = p.o.fn<int32_t (*)()>("_Z13IsPlayingGamev");
    auto playR = p.r.fn<int32_t (*)()>("_Z13IsPlayingGamev");
    if (state.ok() && playO && playR) {
        for (int32_t v : {-1, 0, 8, 9, 10, 100}) {
            state.seed(&v);
            c.expectEq<int32_t>(playO() != 0, playR() != 0,
                                "IsPlayingGame sweep");
        }
    }
    Guard trig(p.o, p.r, "_Z14triggerDisplay", 32 * 4);
    Guard trap(p.o, p.r, "_Z11trapDisplay", 32 * 4);
    auto initO = p.o.fn<void (*)()>("_Z18SecuromDisplayInitv");
    auto initR = p.r.fn<void (*)()>("_Z18SecuromDisplayInitv");
    if (trig.ok() && trap.ok()) {
        char poison[32 * 4];
        std::memset(poison, 0xA5, sizeof(poison));
        trig.seed(poison);
        trap.seed(poison);
        if (initO) initO();
        std::string tO(trig.o, 32 * 4), trO(trap.o, 32 * 4);
        trig.seed(poison);
        trap.seed(poison);
        if (initR) initR();
        expectBytes(c, tO.data(), trig.r, 32 * 4, "triggerDisplay");
        expectBytes(c, trO.data(), trap.r, 32 * 4, "trapDisplay");
    }
}

// ----------------------------------------------------------------
DT_TEST(wave29, w29_text_cb, "_Z14GxtCharToAsciiPth",
        "_Z8TextCopyPtPKt",
        "_Z16FindCBFunctionIDPFvP21CAnimBlendAssociationPvE",
        "_Z14FindCBFunctionh") {
    Pair p(c);
    using GxtFn = char* (*)(uint16_t*, uint8_t);
    auto gxtO = p.o.fn<GxtFn>("_Z14GxtCharToAsciiPth");
    auto gxtR = p.r.fn<GxtFn>("_Z14GxtCharToAsciiPth");
    if (gxtO && gxtR) {
        // Every mapping band + boundaries, skip, empty, null.
        std::vector<uint16_t> in;
        for (uint16_t v : {0x41, 0x7F, 0x80, 0x83, 0x84, 0x8D, 0x8E,
                           0x91, 0x92, 0x95, 0x96, 0x9A, 0x9B, 0xA4,
                           0xA5, 0xA8, 0xA9, 0xB0, 0xCC, 0xCD, 0xCE,
                           0xCF, 0xD0, 0x1234, 0xFFFF})
            in.push_back(v);
        in.push_back(0);
        for (uint8_t skip : {0, 1, 5, 24}) {
            char* ro = gxtO(in.data(), skip);
            std::string so(ro, 256);
            char* rr = gxtR(in.data(), skip);
            c.check(ro != nullptr && rr != nullptr, "GxtCharToAscii ret");
            expectBytes(c, so.data(), rr, 256, "GxtCharToAscii buffer");
        }
        uint16_t empty[1] = {0};
        char* ro = gxtO(empty, 0);
        std::string so(ro, 256);
        char* rr = gxtR(empty, 0);
        expectBytes(c, so.data(), rr, 256, "GxtCharToAscii empty");
        ro = gxtO(nullptr, 0);
        so.assign(ro, 256);
        rr = gxtR(nullptr, 0);
        expectBytes(c, so.data(), rr, 256, "GxtCharToAscii null");
        // Long input truncates at 255 + NUL.
        std::vector<uint16_t> lng(400, 0x41);
        lng.push_back(0);
        ro = gxtO(lng.data(), 0);
        so.assign(ro, 256);
        rr = gxtR(lng.data(), 0);
        expectBytes(c, so.data(), rr, 256, "GxtCharToAscii truncate");
    }
    using CopyFn = void (*)(uint16_t*, const uint16_t*);
    auto copyO = p.o.fn<CopyFn>("_Z8TextCopyPtPKt");
    auto copyR = p.r.fn<CopyFn>("_Z8TextCopyPtPKt");
    if (copyO && copyR) {
        const uint16_t src[] = {0x48, 0x69, 0x20AC, 0x0, 0x99};
        uint16_t dstO[8], dstR[8];
        std::memset(dstO, 0xEE, sizeof(dstO));
        std::memset(dstR, 0xEE, sizeof(dstR));
        copyO(dstO, src);
        copyR(dstR, src);
        expectBytes(c, dstO, dstR, sizeof(dstO), "TextCopy");
        uint16_t emptySrc[1] = {0};
        std::memset(dstO, 0xEE, sizeof(dstO));
        std::memset(dstR, 0xEE, sizeof(dstR));
        copyO(dstO, emptySrc);
        copyR(dstR, emptySrc);
        expectBytes(c, dstO, dstR, sizeof(dstO), "TextCopy empty");
    }
    // CBArray[45] plain symbol; seed distinct stub slots.
    Guard cb(p.o, p.r, "CBArray", 45 * 8);
    using IdFn = uint8_t (*)(void*);
    using FnFn = void* (*)(uint8_t);
    auto idO = p.o.fn<IdFn>("_Z16FindCBFunctionIDPFvP21CAnimBlendAssociationPvE");
    auto idR = p.r.fn<IdFn>("_Z16FindCBFunctionIDPFvP21CAnimBlendAssociationPvE");
    auto fnO = p.o.fn<FnFn>("_Z14FindCBFunctionh");
    auto fnR = p.r.fn<FnFn>("_Z14FindCBFunctionh");
    if (cb.ok() && idO && idR && fnO && fnR) {
        void* table[45];
        for (int i = 0; i < 45; ++i)
            table[i] = reinterpret_cast<void*>(
                reinterpret_cast<char*>(&cbStubA) + i * 16);
        table[7] = reinterpret_cast<void*>(&cbStubB);
        cb.seed(table);
        for (void* probe : {table[0], table[1], table[7], table[44],
                            reinterpret_cast<void*>(&cbStubB),
                            (void*)nullptr,
                            reinterpret_cast<void*>(&recHandler)}) {
            c.expectEq<int>(idO(probe), idR(probe), "FindCBFunctionID");
        }
        for (int id : {0, 1, 7, 44}) {
            void* ro = fnO(static_cast<uint8_t>(id));
            void* rr = fnR(static_cast<uint8_t>(id));
            c.check(ro == table[id] && rr == table[id],
                    "FindCBFunction slot identity");
        }
    }
}

// ----------------------------------------------------------------
DT_TEST(wave29, w29_misc_math, "_Z16ScaleLODDistancet",
        "_Z16AllowDistanceFogv", "_Z18UseAdvancedShadowsi",
        "_Z7GetZValf", "_Z18FadeVectorLocation7CVectorf",
        "_Z18GetDayNightBalancev",
        "_ZN6CRopes16FindPickUpHeightEP7CEntity",
        "_Z13CamShakeNoPosP7CCameraf") {
    Pair p(c);
    // MobileSettings::settings: value at settings[0]+0x10
    // (MS_Visuals), MS_Shadows at settings+0xD8 (TERAMATI).
    Guard settings(p.o, p.r, "_ZN14MobileSettings8settingsE", 0x100);
    auto fogO = p.o.fn<int32_t (*)()>("_Z16AllowDistanceFogv");
    auto fogR = p.r.fn<int32_t (*)()>("_Z16AllowDistanceFogv");
    auto advO = p.o.fn<int32_t (*)(int32_t)>("_Z18UseAdvancedShadowsi");
    auto advR = p.r.fn<int32_t (*)(int32_t)>("_Z18UseAdvancedShadowsi");
    if (settings.ok() && fogO && fogR && advO && advR) {
        char buf[0x100] = {};
        for (int32_t v : {-2, -1, 0, 1, 2, 3, 100}) {
            std::memset(buf, 0, sizeof(buf));
            at<int32_t>(buf, 0x10) = v;
            at<int32_t>(buf, 0xD8) = v;
            settings.seed(buf);
            c.expectEq<int32_t>(fogO() != 0, fogR() != 0, "AllowDistanceFog");
            for (int32_t type : {-1, 0, 1, 2, 8, 9, 10, 11, 12, 100})
                c.expectEq<int32_t>(advO(type) != 0, advR(type) != 0,
                                    "UseAdvancedShadows");
        }
    }
    // GetZVal with seeded CDraw clip planes.
    Guard farZ(p.o, p.r, "_ZN5CDraw12ms_fFarClipZE", 4);
    Guard nearZ(p.o, p.r, "_ZN5CDraw13ms_fNearClipZE", 4);
    auto zO = p.o.fn<float (*)(float)>("_Z7GetZValf");
    auto zR = p.r.fn<float (*)(float)>("_Z7GetZValf");
    if (farZ.ok() && nearZ.ok() && zO && zR) {
        for (auto planes : {std::pair<float, float>{1000.f, 0.1f},
                            {300.f, 1.f}, {50.f, 49.f}}) {
            farZ.seed(&planes.first);
            nearZ.seed(&planes.second);
            for (float z : {-2.f, -1.f, -0.5f, 0.f, 0.5f, 1.f, 10.f})
                c.expectF32(zO(z), zR(z), "GetZVal");
        }
    }
    // TheCamera: m_transform translate +0x08, m_pMat +0x18,
    // LODDistMultiplier +0xF4. Guard the whole head we touch.
    Guard cam(p.o, p.r, "TheCamera", 0x100);
    // ScaleLODDistance via ms_modelInfoPtrs slot + model +0x38.
    Guard models(p.o, p.r, "_ZN10CModelInfo16ms_modelInfoPtrsE", 8 * 16);
    auto scaleO = p.o.fn<void (*)(uint16_t)>("_Z16ScaleLODDistancet");
    auto scaleR = p.r.fn<void (*)(uint16_t)>("_Z16ScaleLODDistancet");
    if (cam.ok() && models.ok() && scaleO && scaleR) {
        char camBuf[0x100] = {};
        at<float>(camBuf, 0xF4) = 2.0f;
        cam.seed(camBuf);
        char modelO[0x48] = {}, modelR[0x48] = {};
        at<float>(modelO, 0x38) = 40.0f;
        at<float>(modelR, 0x38) = 40.0f;
        void* slotsO[16] = {};
        void* slotsR[16] = {};
        slotsO[5] = modelO;
        slotsR[5] = modelR;
        std::memcpy(models.o, slotsO, sizeof(slotsO));
        std::memcpy(models.r, slotsR, sizeof(slotsR));
        scaleO(5);
        scaleR(5);
        c.expectF32(at<float>(modelO, 0x38), at<float>(modelR, 0x38),
                    "ScaleLODDistance value");
        scaleO(6); // null slot: no-op both sides
        scaleR(6);
        c.expectF32(at<float>(modelO, 0x38), at<float>(modelR, 0x38),
                    "ScaleLODDistance null slot untouched");
    }
    // FadeVectorLocation: CVector by value (3 floats in regs).
    struct V3 { float x, y, z; };
    auto fadeO = p.o.fn<float (*)(V3, float)>("_Z18FadeVectorLocation7CVectorf");
    auto fadeR = p.r.fn<float (*)(V3, float)>("_Z18FadeVectorLocation7CVectorf");
    if (cam.ok() && fadeO && fadeR) {
        char camBuf[0x100] = {};
        // Simple-transform path: translate (100, 200) at +0x08.
        at<float>(camBuf, 0x08) = 100.0f;
        at<float>(camBuf, 0x0C) = 200.0f;
        at<void*>(camBuf, 0x18) = nullptr;
        cam.seed(camBuf);
        for (V3 pos : {V3{100, 200, 0}, V3{130, 240, 9}, V3{100, 350, 0},
                       V3{-500, -500, 0}, V3{100, 260, 0}})
            for (float range : {0.f, 10.f, 50.f, 200.f})
                c.expectF32(fadeO(pos, range), fadeR(pos, range),
                            "FadeVectorLocation transform");
        // Matrix path: m_pMat -> tx +0x30, ty +0x34.
        char mat[0x48] = {};
        at<float>(mat, 0x30) = -50.0f;
        at<float>(mat, 0x34) = 25.0f;
        at<void*>(camBuf, 0x18) = mat;
        std::memcpy(cam.o, camBuf, 0x100);
        std::memcpy(cam.r, camBuf, 0x100);
        for (V3 pos : {V3{-50, 25, 0}, V3{10, 25, 0}, V3{-50, 200, 0}})
            c.expectF32(fadeO(pos, 20.f), fadeR(pos, 20.f),
                        "FadeVectorLocation matrix");
    }
    // GetDayNightBalance with seeded CClock.
    Guard hours(p.o, p.r, "_ZN6CClock18ms_nGameClockHoursE", 1);
    Guard mins(p.o, p.r, "_ZN6CClock20ms_nGameClockMinutesE", 1);
    Guard secs(p.o, p.r, "_ZN6CClock20ms_nGameClockSecondsE", 1);
    auto balO = p.o.fn<float (*)()>("_Z18GetDayNightBalancev");
    auto balR = p.r.fn<float (*)()>("_Z18GetDayNightBalancev");
    if (hours.ok() && mins.ok() && secs.ok() && balO && balR) {
        for (int h : {0, 5, 6, 7, 12, 19, 20, 21, 23})
            for (int m : {0, 30, 59}) {
                uint8_t hv = static_cast<uint8_t>(h);
                uint8_t mv = static_cast<uint8_t>(m);
                uint8_t sv = 30;
                hours.seed(&hv);
                mins.seed(&mv);
                secs.seed(&sv);
                c.expectF32(balO(), balR(), "GetDayNightBalance");
            }
    }
    // CRopes::FindPickUpHeight: entity model index int16 +0x32,
    // modelInfo->m_pColModel (offset below), colModel box max
    // z at +0x14 (TERAMATI Ropes.cpp).
    auto pickO = p.o.fn<float (*)(void*)>(
        "_ZN6CRopes16FindPickUpHeightEP7CEntity");
    auto pickR = p.r.fn<float (*)(void*)>(
        "_ZN6CRopes16FindPickUpHeightEP7CEntity");
    if (models.ok() && pickO && pickR) {
        // m_pColModel offset in CBaseModelInfo: probe both
        // candidate slots by seeding the same pointer at every
        // pointer slot of the fabricated model info; the read
        // lands on the col model either way, and the comparison
        // stays honest (same fixture both sides).
        char col[0x40] = {};
        at<float>(col, 0x14) = 3.25f;
        char model[0x48] = {};
        for (int off = 0; off + 8 <= 0x48; off += 8)
            at<void*>(model, off) = col;
        void* slots[16] = {};
        slots[9] = model;
        models.seed(slots);
        char entity[0x60] = {};
        at<int16_t>(entity, 0x32) = 9;
        c.expectF32(pickO(entity), pickR(entity), "FindPickUpHeight");
    }
    // CamShakeNoPos: camera shake start +0x60, force +0x130,
    // CTimer::m_snTimeInMilliseconds seeded.
    Guard timer(p.o, p.r, "_ZN6CTimer22m_snTimeInMillisecondsE", 4);
    auto shakeO = p.o.fn<void (*)(void*, float)>("_Z13CamShakeNoPosP7CCameraf");
    auto shakeR = p.r.fn<void (*)(void*, float)>("_Z13CamShakeNoPosP7CCameraf");
    if (timer.ok() && shakeO && shakeR) {
        uint32_t now = 100000;
        timer.seed(&now);
        for (auto tc : {std::pair<uint32_t, float>{100000, 0.0f},
                        {99000, 0.5f}, {90000, 5.0f}, {100500, 1.0f}}) {
            char camO[0x140] = {}, camR[0x140] = {};
            at<uint32_t>(camO, 0x60) = tc.first;
            at<uint32_t>(camR, 0x60) = tc.first;
            at<float>(camO, 0x130) = tc.second;
            at<float>(camR, 0x130) = tc.second;
            for (float force : {0.0f, 0.25f, 1.0f, 3.0f}) {
                char a[0x140], b[0x140];
                std::memcpy(a, camO, sizeof(a));
                std::memcpy(b, camR, sizeof(b));
                shakeO(a, force);
                shakeR(b, force);
                expectBytes(c, a, b, sizeof(a), "CamShakeNoPos camera");
            }
        }
    }
}

// ----------------------------------------------------------------
// OpenAL effect states: vtable fn ptrs +0x00..0x18, then the
// per-effect block at +0x20 (L38AlEffects2.h offsets TERAMATI).
DT_TEST(wave29, w29_openal_effects, "EchoCreate", "ModulatorCreate",
        "DedicatedCreate", "EchoDestroy", "ModulatorDestroy",
        "DedicatedDestroy", "ModulatorDeviceUpdate",
        "DedicatedDeviceUpdate", "DedicatedUpdate", "ModulatorUpdate",
        "EchoDeviceUpdate") {
    Pair p(c);
    using CreateFn = void* (*)();
    using DestroyFn = void (*)(void*);
    struct Eff {
        const char* create;
        const char* destroy;
        const char* deviceUpdate; // nullptr for echo (separate)
        const char* update;
        const char* process;
        size_t stateSize;
    };
    const Eff effs[3] = {
        {"EchoCreate", "EchoDestroy", "EchoDeviceUpdate", "EchoUpdate",
         "EchoProcess", 0x90},
        {"ModulatorCreate", "ModulatorDestroy", "ModulatorDeviceUpdate",
         "ModulatorUpdate", "ModulatorProcess", 0x58},
        {"DedicatedCreate", "DedicatedDestroy", "DedicatedDeviceUpdate",
         "DedicatedUpdate", "DedicatedProcess", 0x48},
    };
    void* states[2][3] = {};
    for (int e = 0; e < 3; ++e) {
        for (int side = 0; side < 2; ++side) {
            const Side& s = side == 0 ? p.o : p.r;
            auto create = s.fn<CreateFn>(effs[e].create);
            void* st = create ? create() : nullptr;
            states[side][e] = st;
            c.check(st != nullptr, "effect create non-null");
            if (!st) continue;
            // Vtable slots must be this side's own functions.
            c.check(at<void*>(st, 0x00) == s.sym(effs[e].destroy),
                    "effect destroy slot");
            c.check(at<void*>(st, 0x08) == s.sym(effs[e].deviceUpdate),
                    "effect deviceUpdate slot");
            c.check(at<void*>(st, 0x10) == s.sym(effs[e].update),
                    "effect update slot");
            c.check(at<void*>(st, 0x18) == s.sym(effs[e].process),
                    "effect process slot");
        }
    }
    // Create gagal sudah tercatat check(false) di atas; berhenti
    // di sini agar DeviceUpdate/Update/Destroy tidak dipanggil
    // dengan state null dan crash sekunder menutupi sebabnya.
    // Klaim tidak naik: failures>0.
    for (int e = 0; e < 3; ++e)
        if (!states[0][e] || !states[1][e]) return;
    // Written fields at create (uninitialised fields excluded:
    // echo gains/feedback, modulator waveform/gains/lpCoeff).
    if (states[0][0] && states[1][0]) {
        // echo buffer +0x20, size +0x28, delays +0x2C/+0x30,
        // offset +0x34, lp[2] +0x88/+0x8C.
        expectBytes(c, static_cast<char*>(states[0][0]) + 0x20,
                    static_cast<char*>(states[1][0]) + 0x20, 0x18,
                    "EchoCreate zeroed block");
        expectBytes(c, static_cast<char*>(states[0][0]) + 0x88,
                    static_cast<char*>(states[1][0]) + 0x88, 8,
                    "EchoCreate lp zeroed");
    }
    if (states[0][1] && states[1][1]) {
        // modulator index +0x24, step +0x28, lp +0x54.
        c.expectEq<uint32_t>(at<uint32_t>(states[0][1], 0x24),
                             at<uint32_t>(states[1][1], 0x24),
                             "ModulatorCreate index");
        c.expectEq<uint32_t>(at<uint32_t>(states[0][1], 0x28),
                             at<uint32_t>(states[1][1], 0x28),
                             "ModulatorCreate step");
        c.expectF32(at<float>(states[0][1], 0x54),
                    at<float>(states[1][1], 0x54), "ModulatorCreate lp");
    }
    if (states[0][2] && states[1][2]) {
        // dedicated gains[9] +0x20..0x44 zeroed.
        expectBytes(c, static_cast<char*>(states[0][2]) + 0x20,
                    static_cast<char*>(states[1][2]) + 0x20, 0x24,
                    "DedicatedCreate gains zeroed");
    }
    // DeviceUpdate: modulator/dedicated return 1 untouched;
    // echo sizes/reallocs its buffer from device frequency.
    char device[0x180] = {};
    at<uint32_t>(device, 0x34) = 44100; // frequency
    using DevUpdFn = int32_t (*)(void*, void*);
    for (int e = 1; e < 3; ++e) {
        auto updO = p.o.fn<DevUpdFn>(effs[e].deviceUpdate);
        auto updR = p.r.fn<DevUpdFn>(effs[e].deviceUpdate);
        int32_t ro = updO ? updO(states[0][e], device) : -1;
        int32_t rr = updR ? updR(states[1][e], device) : -1;
        c.expectEq<int32_t>(ro, rr, "effect DeviceUpdate return");
    }
    {
        auto updO = p.o.fn<DevUpdFn>("EchoDeviceUpdate");
        auto updR = p.r.fn<DevUpdFn>("EchoDeviceUpdate");
        for (uint32_t freq : {8000u, 22050u, 44100u, 48000u, 11025u}) {
            at<uint32_t>(device, 0x34) = freq;
            int32_t ro = updO ? updO(states[0][0], device) : -1;
            int32_t rr = updR ? updR(states[1][0], device) : -1;
            c.expectEq<int32_t>(ro, rr, "EchoDeviceUpdate return");
            c.expectEq<int32_t>(at<int32_t>(states[0][0], 0x28),
                                at<int32_t>(states[1][0], 0x28),
                                "EchoDeviceUpdate size");
            void* bufO = at<void*>(states[0][0], 0x20);
            void* bufR = at<void*>(states[1][0], 0x20);
            c.check((bufO == nullptr) == (bufR == nullptr),
                    "EchoDeviceUpdate buffer null-ness");
            if (bufO && bufR) {
                int32_t size = at<int32_t>(states[0][0], 0x28);
                if (size > 0)
                    expectBytes(c, bufO, bufR,
                                static_cast<size_t>(size) * sizeof(float),
                                "EchoDeviceUpdate buffer zeroed");
            }
        }
    }
    // DedicatedUpdate: gains zeroed; type 0x9000 sets gains[3];
    // other types (except 0x9001 angle path, parsial) stay zero.
    // Props: type +0x00, dedicatedGain +0x90, gain +0xE0.
    using UpdFn = void (*)(void*, void*, const void*);
    {
        auto updO = p.o.fn<UpdFn>("DedicatedUpdate");
        auto updR = p.r.fn<UpdFn>("DedicatedUpdate");
        char props[0xE8] = {};
        for (int32_t type : {0, 0x9000, 0x9002, -1}) {
            at<int32_t>(props, 0x00) = type;
            at<float>(props, 0x90) = 0.5f;
            at<float>(props, 0xE0) = 2.0f;
            // Poison gains first so zeroing is observed.
            std::memset(static_cast<char*>(states[0][2]) + 0x20, 0x3F, 0x24);
            std::memset(static_cast<char*>(states[1][2]) + 0x20, 0x3F, 0x24);
            if (updO) updO(states[0][2], device, props);
            if (updR) updR(states[1][2], device, props);
            expectBytes(c, static_cast<char*>(states[0][2]) + 0x20,
                        static_cast<char*>(states[1][2]) + 0x20, 0x24,
                        "DedicatedUpdate gains");
        }
    }
    // ModulatorUpdate: waveform gate, step, lpCoeff, gains.
    // State: waveform +0x20, index +0x24, step +0x28,
    // gains[9] +0x2C, lpCoeff +0x50. Props: modRate +0x84,
    // modHighpass +0x88, modWaveform +0x8C, gain +0xE0.
    // Device: frequency +0x34, chanMap[9] +0x11C, numChan +0x164.
    {
        auto updO = p.o.fn<UpdFn>("ModulatorUpdate");
        auto updR = p.r.fn<UpdFn>("ModulatorUpdate");
        char props[0xE8] = {};
        char dev[0x180] = {};
        at<uint32_t>(dev, 0x34) = 44100;
        at<int32_t>(dev, 0x164) = 2;
        at<int32_t>(dev, 0x11C) = 1;
        at<int32_t>(dev, 0x120) = 3;
        for (int32_t wave : {-1, 0, 1, 2, 3}) {
            at<int32_t>(props, 0x8C) = wave;
            at<float>(props, 0x84) = 5.0f;
            at<float>(props, 0x88) = 1000.0f;
            at<float>(props, 0xE0) = 0.8f;
            for (int side = 0; side < 2; ++side) {
                void* st = states[side][1];
                at<int32_t>(st, 0x20) = 7; // pre-existing waveform
                std::memset(static_cast<char*>(st) + 0x2C, 0x3F, 0x24);
            }
            if (updO) updO(states[0][1], dev, props);
            if (updR) updR(states[1][1], dev, props);
            expectBytes(c, static_cast<char*>(states[0][1]) + 0x20,
                        static_cast<char*>(states[1][1]) + 0x20, 0x34,
                        "ModulatorUpdate state block");
        }
        // numChan 0: gains stay zeroed.
        at<int32_t>(dev, 0x164) = 0;
        at<int32_t>(props, 0x8C) = 1;
        if (updO) updO(states[0][1], dev, props);
        if (updR) updR(states[1][1], dev, props);
        expectBytes(c, static_cast<char*>(states[0][1]) + 0x20,
                    static_cast<char*>(states[1][1]) + 0x20, 0x34,
                    "ModulatorUpdate numChan 0");
    }
    // Destroy: null ok, then the created states (echo frees its
    // buffer too). Whole body is free/null-check.
    for (int e = 0; e < 3; ++e) {
        auto delO = p.o.fn<DestroyFn>(effs[e].destroy);
        auto delR = p.r.fn<DestroyFn>(effs[e].destroy);
        if (delO) delO(nullptr);
        if (delR) delR(nullptr);
        if (delO) delO(states[0][e]);
        if (delR) delR(states[1][e]);
    }
    c.check(true, "effect destroys called both sides");
}

DT_TEST(wave29, w29_openal_misc, "ReadUnlock", "StarterFunc",
        "ThunkInit", "ThunkExit", "MOB_ConfigGetEnumByName",
        "alcSuspend", "alcResume", "loopback_open_playback") {
    Pair p(c);
    // ReadUnlock: lock f[0] readCount, f[4] (+0x10) spin word.
    auto unlockO = p.o.fn<void (*)(void*)>("ReadUnlock");
    auto unlockR = p.r.fn<void (*)(void*)>("ReadUnlock");
    if (unlockO && unlockR) {
        for (int32_t count : {1, 2, 5}) {
            int32_t lockO[5] = {count, 9, 9, 9, 1};
            int32_t lockR[5] = {count, 9, 9, 9, 1};
            unlockO(lockO);
            unlockR(lockR);
            expectBytes(c, lockO, lockR, sizeof(lockO), "ReadUnlock");
        }
    }
    // StarterFunc: thread {func +0, arg +8, result +0x10}.
    auto startO = p.o.fn<void* (*)(void*)>("StarterFunc");
    auto startR = p.r.fn<void* (*)(void*)>("StarterFunc");
    if (startO && startR) {
        int arg = 37;
        for (int side = 0; side < 2; ++side) {
            char thread[0x20] = {};
            at<void*>(thread, 0x00) = reinterpret_cast<void*>(&starterFn);
            at<void*>(thread, 0x08) = &arg;
            at<int32_t>(thread, 0x10) = -9;
            g_starterCalls = 0;
            void* ret = side == 0 ? startO(thread) : startR(thread);
            c.check(ret == nullptr, "StarterFunc returns null");
            c.expectEq<int32_t>(at<int32_t>(thread, 0x10), 42,
                                "StarterFunc result stored");
            c.expectEq<int>(g_starterCalls, 1, "StarterFunc called func");
        }
    }
    // ThunkInit/ThunkExit globals (plain C names).
    Guard thunkLock(p.o, p.r, "ThunkLock", 0x14);
    Guard thunkSize(p.o, p.r, "ThunkArraySize", 4);
    Guard thunkArray(p.o, p.r, "ThunkArray", 8);
    auto initO = p.o.fn<void (*)()>("ThunkInit");
    auto initR = p.r.fn<void (*)()>("ThunkInit");
    auto exitO = p.o.fn<void (*)()>("ThunkExit");
    auto exitR = p.r.fn<void (*)()>("ThunkExit");
    if (thunkLock.ok() && thunkSize.ok() && thunkArray.ok() && initO &&
        initR && exitO && exitR) {
        // Start from a clean slate on both sides.
        exitO();
        exitR();
        char poison[0x14];
        std::memset(poison, 0x5A, sizeof(poison));
        thunkLock.seed(poison);
        initO();
        std::string lockO(thunkLock.o, 0x14);
        uint32_t sizeO = at<uint32_t>(thunkSize.o, 0);
        void* arrayO = at<void*>(thunkArray.o, 0);
        int32_t firstO = arrayO ? *static_cast<int32_t*>(arrayO) : -1;
        thunkLock.seed(poison);
        initR();
        expectBytes(c, lockO.data(), thunkLock.r, 0x14, "ThunkInit lock");
        c.expectEq<uint32_t>(sizeO, at<uint32_t>(thunkSize.r, 0),
                             "ThunkInit size");
        void* arrayR = at<void*>(thunkArray.r, 0);
        c.check(arrayO != nullptr && arrayR != nullptr,
                "ThunkInit array allocated");
        c.expectEq<int32_t>(firstO,
                            arrayR ? *static_cast<int32_t*>(arrayR) : -1,
                            "ThunkInit array[0]");
        exitO();
        exitR();
        c.check(at<void*>(thunkArray.o, 0) == nullptr &&
                    at<void*>(thunkArray.r, 0) == nullptr,
                "ThunkExit array nulled");
        c.expectEq<uint32_t>(at<uint32_t>(thunkSize.o, 0),
                             at<uint32_t>(thunkSize.r, 0),
                             "ThunkExit size");
    }
    // MOB_ConfigGetEnumByName: sweep the side's own pair table
    // (g_ex_configPairs[30][2]) plus misses and null block.
    auto mobO = p.o.fn<int32_t (*)(const char*, const char*)>(
        "MOB_ConfigGetEnumByName");
    auto mobR = p.r.fn<int32_t (*)(const char*, const char*)>(
        "MOB_ConfigGetEnumByName");
    auto* pairsO = p.o.data<const char* [30][2]>("g_ex_configPairs");
    auto* pairsR = p.r.data<const char* [30][2]>("g_ex_configPairs");
    if (mobO && mobR && pairsO && pairsR) {
        int hits = 0;
        for (int i = 0; i < 30; ++i) {
            const char* block = (*pairsO)[i][0];
            const char* key = (*pairsO)[i][1];
            // Nullness tabel harus simetris (batch20): entri orig
            // null tapi rev terisi dulu dilewati diam-diam.
            c.check((block == nullptr) ==
                        ((*pairsR)[i][0] == nullptr),
                    "g_ex_configPairs block nullness");
            c.check((key == nullptr) == ((*pairsR)[i][1] == nullptr),
                    "g_ex_configPairs key nullness");
            if (!block || !key) continue;
            ++hits;
            c.check((*pairsR)[i][0] && (*pairsR)[i][1] &&
                        std::strcmp((*pairsR)[i][0], block) == 0 &&
                        std::strcmp((*pairsR)[i][1], key) == 0,
                    "g_ex_configPairs table matches");
            c.expectEq<int32_t>(mobO(block, key), mobR(block, key),
                                "MOB_ConfigGetEnumByName hit");
            c.expectEq<int32_t>(mobO(nullptr, key), mobR(nullptr, key),
                                "MOB_ConfigGetEnumByName null block");
        }
        // Jalur hit wajib benar-benar tersapu (batch20): bila semua
        // entri tabel null, case dulu tetap pass dari jalur miss
        // saja dan klaim MOB_ConfigGetEnumByName naik tanpa hit.
        c.check(hits > 0, "MOB_ConfigGetEnumByName hit path swept");
        for (auto miss : {std::pair<const char*, const char*>{"root", "nope"},
                          {"nope", "nope"}, {"", ""},
                          {nullptr, "nope"}})
            c.expectEq<int32_t>(mobO(miss.first, miss.second),
                                mobR(miss.first, miss.second),
                                "MOB_ConfigGetEnumByName miss");
    }
    // alcSuspend/alcResume dispatch through L37AndroidCb
    // {suspend +0, resume +8, setJavaVM +0x10}.
    Guard cb(p.o, p.r, "_Z12L37AndroidCb", 0x18);
    auto suspO = p.o.fn<void (*)()>("alcSuspend");
    auto suspR = p.r.fn<void (*)()>("alcSuspend");
    auto resO = p.o.fn<void (*)()>("alcResume");
    auto resR = p.r.fn<void (*)()>("alcResume");
    if (cb.ok() && suspO && suspR && resO && resR) {
        char zero[0x18] = {};
        cb.seed(zero);
        g_suspendCalls = g_resumeCalls = 0;
        suspO(); suspR(); resO(); resR();
        c.check(g_suspendCalls == 0 && g_resumeCalls == 0,
                "alcSuspend/Resume null callbacks");
        char seeded[0x18] = {};
        at<void*>(seeded, 0x00) = reinterpret_cast<void*>(&recSuspend);
        at<void*>(seeded, 0x08) = reinterpret_cast<void*>(&recResume);
        cb.seed(seeded);
        suspO(); suspR(); resO(); resR();
        c.expectEq<int>(g_suspendCalls, 2, "alcSuspend dispatched");
        c.expectEq<int>(g_resumeCalls, 2, "alcResume dispatched");
    }
    // loopback_open_playback: device+0x48 = strdup(name), ret 0.
    auto loopO = p.o.fn<int32_t (*)(void*, const char*)>(
        "loopback_open_playback");
    auto loopR = p.r.fn<int32_t (*)(void*, const char*)>(
        "loopback_open_playback");
    if (loopO && loopR) {
        for (const char* name : {"", "Loopback", "a longer device name"}) {
            char devO[0x60] = {}, devR[0x60] = {};
            int32_t ro = loopO(devO, name);
            int32_t rr = loopR(devR, name);
            c.expectEq<int32_t>(ro, rr, "loopback_open_playback return");
            char* nameO = at<char*>(devO, 0x48);
            char* nameR = at<char*>(devR, 0x48);
            c.check(nameO && nameR && std::strcmp(nameO, name) == 0 &&
                        std::strcmp(nameR, name) == 0,
                    "loopback_open_playback strdup");
            std::free(nameO);
            std::free(nameR);
        }
    }
}

// ----------------------------------------------------------------
DT_TEST(wave29, w29_jpeg,
        "_Z21BufferInitDestinationP20jpeg_compress_struct",
        "_Z15InitDestinationP20jpeg_compress_struct",
        "_Z23BufferEmptyOutputBufferP20jpeg_compress_struct",
        "_Z21BufferTermDestinationP20jpeg_compress_struct") {
    Pair p(c);
    // cinfo->dest at +0x28; dest {next_output_byte +0,
    // free_in_buffer +8}. jpegBuffer size 0x32000.
    using DestFn = void (*)(void*);
    auto bufInitO = p.o.fn<DestFn>("_Z21BufferInitDestinationP20jpeg_compress_struct");
    auto bufInitR = p.r.fn<DestFn>("_Z21BufferInitDestinationP20jpeg_compress_struct");
    auto initO = p.o.fn<DestFn>("_Z15InitDestinationP20jpeg_compress_struct");
    auto initR = p.r.fn<DestFn>("_Z15InitDestinationP20jpeg_compress_struct");
    char cinfoO[0x40] = {}, cinfoR[0x40] = {};
    char destO[0x28] = {}, destR[0x28] = {};
    at<void*>(cinfoO, 0x28) = destO;
    at<void*>(cinfoR, 0x28) = destR;
    unsigned char* bufferO = nullptr;
    unsigned char* bufferR = nullptr;
    if (bufInitO && bufInitR && initO && initR) {
        bufInitO(cinfoO);
        bufInitR(cinfoR);
        bufferO = at<unsigned char*>(destO, 0x00);
        bufferR = at<unsigned char*>(destR, 0x00);
        c.check(bufferO != nullptr && bufferR != nullptr,
                "BufferInitDestination next set");
        c.expectEq<uint64_t>(at<uint64_t>(destO, 0x08),
                             at<uint64_t>(destR, 0x08),
                             "BufferInitDestination free");
        // InitDestination: same buffer, same free count.
        at<void*>(destO, 0x00) = nullptr;
        at<void*>(destR, 0x00) = nullptr;
        at<uint64_t>(destO, 0x08) = 0;
        at<uint64_t>(destR, 0x08) = 0;
        initO(cinfoO);
        initR(cinfoR);
        c.check(at<unsigned char*>(destO, 0x00) == bufferO &&
                    at<unsigned char*>(destR, 0x00) == bufferR,
                "InitDestination same jpegBuffer");
        c.expectEq<uint64_t>(at<uint64_t>(destO, 0x08),
                             at<uint64_t>(destR, 0x08),
                             "InitDestination free");
    }
    // BufferEmpty/Term copy jpegBuffer into *g_tmp_buffer at
    // g_tmp_buffer_offset when it fits g_tmp_buffer_size.
    Guard tmpBuf(p.o, p.r, "g_tmp_buffer", 8);
    Guard tmpSize(p.o, p.r, "g_tmp_buffer_size", 4);
    Guard tmpOff(p.o, p.r, "g_tmp_buffer_offset", 4);
    auto emptyO = p.o.fn<uint8_t (*)(void*)>(
        "_Z23BufferEmptyOutputBufferP20jpeg_compress_struct");
    auto emptyR = p.r.fn<uint8_t (*)(void*)>(
        "_Z23BufferEmptyOutputBufferP20jpeg_compress_struct");
    auto termO = p.o.fn<DestFn>("_Z21BufferTermDestinationP20jpeg_compress_struct");
    auto termR = p.r.fn<DestFn>("_Z21BufferTermDestinationP20jpeg_compress_struct");
    if (tmpBuf.ok() && tmpSize.ok() && tmpOff.ok() && emptyO && emptyR &&
        termO && termR && bufferO && bufferR) {
        const size_t kBuf = 0x32000;
        std::vector<unsigned char> pattern(kBuf);
        for (size_t i = 0; i < kBuf; ++i)
            pattern[i] = static_cast<unsigned char>(i * 31 + 7);
        // Fits: offset 16, size large.
        for (int side = 0; side < 2; ++side) {
            unsigned char* buffer = side == 0 ? bufferO : bufferR;
            std::memcpy(buffer, pattern.data(), kBuf);
        }
        std::vector<unsigned char> outO(kBuf + 64, 0xEE);
        std::vector<unsigned char> outR(kBuf + 64, 0xEE);
        unsigned char* outPtrO = outO.data();
        unsigned char* outPtrR = outR.data();
        std::memcpy(tmpBuf.o, &outPtrO, 8);
        std::memcpy(tmpBuf.r, &outPtrR, 8);
        int32_t size = static_cast<int32_t>(kBuf + 64);
        int32_t off = 16;
        tmpSize.seed(&size);
        tmpOff.seed(&off);
        uint8_t ro = emptyO(cinfoO);
        int32_t offAfterO = at<int32_t>(tmpOff.o, 0);
        tmpOff.seed(&off);
        uint8_t rr = emptyR(cinfoR);
        c.expectEq<int>(ro, rr, "BufferEmptyOutputBuffer return");
        c.expectEq<int32_t>(offAfterO, at<int32_t>(tmpOff.r, 0),
                            "BufferEmptyOutputBuffer offset");
        expectBytes(c, outO.data(), outR.data(), outO.size(),
                    "BufferEmptyOutputBuffer copy");
        c.check(at<unsigned char*>(destO, 0x00) == bufferO &&
                    at<unsigned char*>(destR, 0x00) == bufferR,
                "BufferEmptyOutputBuffer dest reset");
        // Does not fit: no copy, offset unchanged, still resets.
        std::fill(outO.begin(), outO.end(), 0xEE);
        std::fill(outR.begin(), outR.end(), 0xEE);
        int32_t small = 100;
        tmpSize.seed(&small);
        tmpOff.seed(&off);
        ro = emptyO(cinfoO);
        offAfterO = at<int32_t>(tmpOff.o, 0);
        tmpOff.seed(&off);
        rr = emptyR(cinfoR);
        c.expectEq<int>(ro, rr, "BufferEmpty no-fit return");
        c.expectEq<int32_t>(offAfterO, at<int32_t>(tmpOff.r, 0),
                            "BufferEmpty no-fit offset");
        expectBytes(c, outO.data(), outR.data(), outO.size(),
                    "BufferEmpty no-fit no copy");
        // Term: partial chunk, offset advances by full buffer.
        std::memcpy(bufferO, pattern.data(), kBuf);
        std::memcpy(bufferR, pattern.data(), kBuf);
        at<unsigned char*>(destO, 0x00) = bufferO + 1000;
        at<unsigned char*>(destR, 0x00) = bufferR + 1000;
        std::fill(outO.begin(), outO.end(), 0xEE);
        std::fill(outR.begin(), outR.end(), 0xEE);
        tmpSize.seed(&size);
        tmpOff.seed(&off);
        termO(cinfoO);
        offAfterO = at<int32_t>(tmpOff.o, 0);
        tmpOff.seed(&off);
        termR(cinfoR);
        c.expectEq<int32_t>(offAfterO, at<int32_t>(tmpOff.r, 0),
                            "BufferTermDestination offset quirk");
        expectBytes(c, outO.data(), outR.data(), outO.size(),
                    "BufferTermDestination copy");
    }
}

// OSArray<T>::~OSArray: {numAlloced +0, numEntries +4,
// dataPtr +8}; entries zeroed, data freed+nulled, alloced 0.
DT_TEST(wave29, w29_osarray, "_ZN7OSArrayI24_rpGeometryStreamBuilderED2Ev",
        "_ZN7OSArrayI8BankDataED2Ev", "_ZN7OSArrayIP8LoadTaskED2Ev",
        "_ZN7OSArrayIP7OALBaseED2Ev", "_ZN7OSArrayIP9OALSourceED2Ev") {
    Pair p(c);
    const char* names[5] = {"_ZN7OSArrayI24_rpGeometryStreamBuilderED2Ev",
                            "_ZN7OSArrayI8BankDataED2Ev",
                            "_ZN7OSArrayIP8LoadTaskED2Ev",
                            "_ZN7OSArrayIP7OALBaseED2Ev",
                            "_ZN7OSArrayIP9OALSourceED2Ev"};
    for (const char* name : names) {
        using DtorFn = void (*)(void*);
        auto dtorO = p.o.fn<DtorFn>(name);
        auto dtorR = p.r.fn<DtorFn>(name);
        if (!dtorO || !dtorR) continue;
        for (bool withData : {true, false}) {
            char arrO[0x10] = {}, arrR[0x10] = {};
            at<int32_t>(arrO, 0x00) = at<int32_t>(arrR, 0x00) = 8;
            at<int32_t>(arrO, 0x04) = at<int32_t>(arrR, 0x04) = 3;
            if (withData) {
                at<void*>(arrO, 0x08) = std::malloc(64);
                at<void*>(arrR, 0x08) = std::malloc(64);
            }
            dtorO(arrO);
            dtorR(arrR);
            expectBytes(c, arrO, arrR, sizeof(arrO), name);
        }
    }
}

// ----------------------------------------------------------------
DT_TEST(wave29, w29_entity, "_ZN12CDummyObjectC1Ev",
        "_ZN12CDummyObjectC2Ev", "_ZN12CDummyObjectD1Ev",
        "_ZN12CDummyObjectD2Ev", "_ZN11CProjectileD1Ev",
        "_ZN11CProjectileD2Ev") {
    Pair p(c);
    using CtorFn = void (*)(void*);
    // CDummyObject size 0x60; CEntity ctor writes vptr, flags,
    // RandomSeed (rand(), +0x30, masked: call order differs),
    // modelIndex -1, info byte. Compare with vptr + seed masked,
    // vptr checked against each side's own vtable+0x10.
    const char* ctors[2] = {"_ZN12CDummyObjectC1Ev", "_ZN12CDummyObjectC2Ev"};
    for (const char* name : ctors) {
        auto ctorO = p.o.fn<CtorFn>(name);
        auto ctorR = p.r.fn<CtorFn>(name);
        if (!ctorO || !ctorR) continue;
        char objO[0x60], objR[0x60];
        std::memset(objO, 0xA5, sizeof(objO));
        std::memset(objR, 0xA5, sizeof(objR));
        ctorO(objO);
        ctorR(objR);
        void* vptrO = at<void*>(objO, 0);
        void* vptrR = at<void*>(objR, 0);
        c.check(vptrO != nullptr && vptrR != nullptr, "CDummyObject vptr");
        void* vtO = p.o.sym("_ZTV12CDummyObject");
        void* vtR = p.r.sym("_ZTV12CDummyObject");
        if (vtO) c.check(vptrO == static_cast<char*>(vtO) + 0x10,
                         "CDummyObject vptr orig vtable");
        if (vtR) c.check(vptrR == static_cast<char*>(vtR) + 0x10,
                         "CDummyObject vptr rev vtable");
        std::memset(objO, 0, 8);
        std::memset(objR, 0, 8);
        std::memset(objO + 0x30, 0, 2); // RandomSeed
        std::memset(objR + 0x30, 0, 2);
        expectBytes(c, objO, objR, sizeof(objO), name);
    }
    // Bare-ret dtors (4-byte in orig): call on poison, untouched.
    const char* dtors[4] = {"_ZN12CDummyObjectD1Ev", "_ZN12CDummyObjectD2Ev",
                            "_ZN11CProjectileD1Ev", "_ZN11CProjectileD2Ev"};
    for (const char* name : dtors) {
        auto dtorO = p.o.fn<CtorFn>(name);
        auto dtorR = p.r.fn<CtorFn>(name);
        if (!dtorO || !dtorR) continue;
        char objO[0x60], objR[0x60];
        std::memset(objO, 0x5A, sizeof(objO));
        std::memset(objR, 0x5A, sizeof(objR));
        dtorO(objO);
        dtorR(objR);
        expectBytes(c, objO, objR, sizeof(objO), name);
    }
}

// ----------------------------------------------------------------
// Pool fixtures: CPool {storage +0, flags +8, size +0x10,
// freeIndex +0x14}; IsValidPtr window/stride per pool
// (object 0x220/32, ped 0x9C8/8, vehicle 0xC68/8, TERAMATI).
DT_TEST(wave29, w29_pools_moving, "_ZN9CPhysical15AddToMovingListEv",
        "_Z31IsObjectPointerValid_NotInWorldP7CObject",
        "_Z28IsPedPointerValid_NotInWorldP4CPed",
        "_Z32IsVehiclePointerValid_NotInWorldP8CVehicle",
        "_Z20IsObjectPointerValidP7CObject",
        "_Z21IsVehiclePointerValidP8CVehicle",
        "_ZN18CPtrListDoubleLinkD2Ev",
        "_ZN10MobileMenu16IsMainMenuScreenEv") {
    Pair p(c);
    struct PoolFixture {
        std::vector<char> storage;
        std::vector<uint8_t> flags;
        char pool[0x18] = {};
        void init(size_t stride, int32_t size, uint8_t flag) {
            storage.assign(stride * static_cast<size_t>(size), 0);
            flags.assign(static_cast<size_t>(size), flag);
            void* s = storage.data();
            void* f = flags.data();
            std::memcpy(pool, &s, 8);
            std::memcpy(pool + 8, &f, 8);
            at<int32_t>(pool, 0x10) = size;
            at<int32_t>(pool, 0x14) = 0;
        }
        char* slot(size_t stride, int i) {
            return storage.data() + stride * static_cast<size_t>(i);
        }
    };
    struct PoolCase {
        const char* fn;
        const char* global;
        size_t stride;
        int window;
    };
    const PoolCase poolCases[3] = {
        {"_Z31IsObjectPointerValid_NotInWorldP7CObject",
         "_ZN6CPools14ms_pObjectPoolE", 0x220, 32},
        {"_Z28IsPedPointerValid_NotInWorldP4CPed",
         "_ZN6CPools11ms_pPedPoolE", 0x9C8, 8},
        {"_Z32IsVehiclePointerValid_NotInWorldP8CVehicle",
         "_ZN6CPools15ms_pVehiclePoolE", 0xC68, 8},
    };
    PoolFixture fixtures[2][3];
    std::vector<Guard> poolGuards;
    for (int i = 0; i < 3; ++i) {
        poolGuards.emplace_back(p.o, p.r, poolCases[i].global, 8);
        for (int side = 0; side < 2; ++side) {
            fixtures[side][i].init(poolCases[i].stride, 4, 0x01);
            fixtures[side][i].flags[1] = 0x81; // free slot
            void* ptr = fixtures[side][i].pool;
            std::memcpy(side == 0 ? poolGuards[i].o : poolGuards[i].r, &ptr,
                        8);
        }
    }
    using ValidFn = int32_t (*)(void*);
    for (int i = 0; i < 3; ++i) {
        auto fnO = p.o.fn<ValidFn>(poolCases[i].fn);
        auto fnR = p.r.fn<ValidFn>(poolCases[i].fn);
        if (!fnO || !fnR || !poolGuards[i].ok()) continue;
        size_t stride = poolCases[i].stride;
        int window = poolCases[i].window;
        // Probe offsets relative to storage base, both sides.
        const int probes[] = {-8,
                              -1,
                              0,
                              1,
                              window - 1,
                              window,
                              static_cast<int>(stride) - 1,
                              static_cast<int>(stride),     // free slot
                              static_cast<int>(stride) * 2, // used slot
                              static_cast<int>(stride) * 4, // past size
                              static_cast<int>(stride) * 100};
        for (int off : probes) {
            int32_t ro = fnO(fixtures[0][i].storage.data() + off);
            int32_t rr = fnR(fixtures[1][i].storage.data() + off);
            c.expectEq<int32_t>(ro != 0, rr != 0, poolCases[i].fn);
        }
    }
    // IsObjectPointerValid: +0x29 bit0 bypass, else entry list
    // head at +0xD8 must be non-null.
    {
        auto fnO = p.o.fn<ValidFn>("_Z20IsObjectPointerValidP7CObject");
        auto fnR = p.r.fn<ValidFn>("_Z20IsObjectPointerValidP7CObject");
        if (fnO && fnR) {
            for (int variant = 0; variant < 4; ++variant) {
                for (int side = 0; side < 2; ++side) {
                    char* obj = fixtures[side][0].slot(0x220, 2);
                    std::memset(obj, 0, 0x220);
                    if (variant & 1) obj[0x29] = 1;
                    if (variant & 2)
                        at<void*>(obj, 0xD8) = obj; // non-null head
                }
                int32_t ro = fnO(fixtures[0][0].slot(0x220, 2));
                int32_t rr = fnR(fixtures[1][0].slot(0x220, 2));
                c.expectEq<int32_t>(ro != 0, rr != 0,
                                    "IsObjectPointerValid");
            }
            // Invalid pool pointer stays invalid.
            c.expectEq<int32_t>(fnO(fixtures[0][0].slot(0x220, 1)) != 0,
                                fnR(fixtures[1][0].slot(0x220, 1)) != 0,
                                "IsObjectPointerValid free slot");
        }
    }
    // IsVehiclePointerValid: +0x734 == 8 bypass, else +0xD8.
    {
        auto fnO = p.o.fn<ValidFn>("_Z21IsVehiclePointerValidP8CVehicle");
        auto fnR = p.r.fn<ValidFn>("_Z21IsVehiclePointerValidP8CVehicle");
        if (fnO && fnR) {
            for (int32_t type : {0, 7, 8, 9}) {
                for (int withHead = 0; withHead < 2; ++withHead) {
                    for (int side = 0; side < 2; ++side) {
                        char* veh = fixtures[side][2].slot(0xC68, 2);
                        std::memset(veh, 0, 0xC68);
                        at<int32_t>(veh, 0x734) = type;
                        if (withHead) at<void*>(veh, 0xD8) = veh;
                    }
                    int32_t ro = fnO(fixtures[0][2].slot(0xC68, 2));
                    int32_t rr = fnR(fixtures[1][2].slot(0xC68, 2));
                    c.expectEq<int32_t>(ro != 0, rr != 0,
                                        "IsVehiclePointerValid");
                }
            }
        }
    }
    // Ptr-node pool shared by AddToMovingList + list dtor.
    Guard nodePool(p.o, p.r, "_ZN6CPools25ms_pPtrNodeDoubleLinkPoolE", 8);
    Guard movingHead(p.o, p.r, "_ZN6CWorld24ms_listMovingEntityPtrsE", 8);
    PoolFixture nodeFixtures[2];
    if (nodePool.ok()) {
        for (int side = 0; side < 2; ++side) {
            nodeFixtures[side].init(0x18, 8, 0x80); // all free
            void* ptr = nodeFixtures[side].pool;
            std::memcpy(side == 0 ? nodePool.o : nodePool.r, &ptr, 8);
        }
    }
    // CPhysical::AddToMovingList: node +0xE0, flags +0x28 bit18.
    {
        using AddFn = void (*)(void*);
        auto addO = p.o.fn<AddFn>("_ZN9CPhysical15AddToMovingListEv");
        auto addR = p.r.fn<AddFn>("_ZN9CPhysical15AddToMovingListEv");
        if (addO && addR && nodePool.ok() && movingHead.ok()) {
            for (int variant = 0; variant < 3; ++variant) {
                // variant 0: insert; 1: already listed; 2: static
                // waiting-for-collision flag set.
                char entityO[0xF0] = {}, entityR[0xF0] = {};
                char oldHeadO[0x18] = {}, oldHeadR[0x18] = {};
                for (int side = 0; side < 2; ++side) {
                    nodeFixtures[side].init(0x18, 8, 0x80);
                    void* ptr = nodeFixtures[side].pool;
                    std::memcpy(side == 0 ? nodePool.o : nodePool.r, &ptr, 8);
                    void* head = side == 0 ? oldHeadO : oldHeadR;
                    std::memcpy(side == 0 ? movingHead.o : movingHead.r,
                                &head, 8);
                }
                if (variant == 1) {
                    at<void*>(entityO, 0xE0) = oldHeadO;
                    at<void*>(entityR, 0xE0) = oldHeadR;
                }
                if (variant == 2) {
                    at<uint32_t>(entityO, 0x28) = 1u << 18;
                    at<uint32_t>(entityR, 0x28) = 1u << 18;
                }
                addO(entityO);
                addR(entityR);
                void* nodeO = at<void*>(entityO, 0xE0);
                void* nodeR = at<void*>(entityR, 0xE0);
                void* headO = at<void*>(movingHead.o, 0);
                void* headR = at<void*>(movingHead.r, 0);
                c.check((nodeO == nullptr) == (nodeR == nullptr),
                        "AddToMovingList node null-ness");
                c.check((headO == oldHeadO) == (headR == oldHeadR),
                        "AddToMovingList head changed-ness");
                if (variant == 0 && nodeO && nodeR) {
                    // Normalised: same pool slot index, item,
                    // prev null, next = old head, old head prev.
                    auto indexOf = [](PoolFixture& f, void* node) {
                        return static_cast<int>(
                            (static_cast<char*>(node) - f.storage.data()) /
                            0x18);
                    };
                    c.expectEq<int>(indexOf(nodeFixtures[0], nodeO),
                                    indexOf(nodeFixtures[1], nodeR),
                                    "AddToMovingList slot index");
                    c.check(at<void*>(nodeO, 0x00) == entityO &&
                                at<void*>(nodeR, 0x00) == entityR,
                            "AddToMovingList item");
                    c.check(at<void*>(nodeO, 0x10) == nullptr &&
                                at<void*>(nodeR, 0x10) == nullptr,
                            "AddToMovingList prev null");
                    c.check(at<void*>(nodeO, 0x08) == oldHeadO &&
                                at<void*>(nodeR, 0x08) == oldHeadR,
                            "AddToMovingList next old head");
                    c.check(at<void*>(oldHeadO, 0x10) == nodeO &&
                                at<void*>(oldHeadR, 0x10) == nodeR,
                            "AddToMovingList old head prev");
                    c.check(headO == nodeO && headR == nodeR,
                            "AddToMovingList new head");
                }
                expectBytes(c, nodeFixtures[0].flags.data(),
                            nodeFixtures[1].flags.data(), 8,
                            "AddToMovingList pool flags");
                c.expectEq<int32_t>(
                    at<int32_t>(nodeFixtures[0].pool, 0x14),
                    at<int32_t>(nodeFixtures[1].pool, 0x14),
                    "AddToMovingList freeIndex");
            }
        }
    }
    // CPtrListDoubleLink::~CPtrListDoubleLink -> Flush: unlink
    // every node, delete into ptr-node pool (flag bit7 set,
    // generation kept, freeIndex hint rewound).
    {
        using DtorFn = void (*)(void*);
        auto dtorO = p.o.fn<DtorFn>("_ZN18CPtrListDoubleLinkD2Ev");
        auto dtorR = p.r.fn<DtorFn>("_ZN18CPtrListDoubleLinkD2Ev");
        if (dtorO && dtorR && nodePool.ok()) {
            for (int nodeCount : {0, 1, 3}) {
                char listO[0x10] = {}, listR[0x10] = {};
                for (int side = 0; side < 2; ++side) {
                    PoolFixture& f = nodeFixtures[side];
                    f.init(0x18, 8, 0x80);
                    void* ptr = f.pool;
                    std::memcpy(side == 0 ? nodePool.o : nodePool.r, &ptr, 8);
                    at<int32_t>(f.pool, 0x14) = 7;
                    char* list = side == 0 ? listO : listR;
                    char* prev = nullptr;
                    for (int i = 0; i < nodeCount; ++i) {
                        char* node = f.slot(0x18, 2 + i);
                        f.flags[2 + i] = static_cast<uint8_t>(0x05 + i);
                        at<void*>(node, 0x00) = list; // item (unused)
                        at<void*>(node, 0x08) = nullptr;
                        at<void*>(node, 0x10) = prev;
                        if (prev) at<void*>(prev, 0x08) = node;
                        if (i == 0) at<void*>(list, 0x00) = node;
                        prev = node;
                    }
                }
                dtorO(listO);
                dtorR(listR);
                c.check(at<void*>(listO, 0) == nullptr &&
                            at<void*>(listR, 0) == nullptr,
                        "CPtrListDoubleLink dtor head nulled");
                expectBytes(c, nodeFixtures[0].flags.data(),
                            nodeFixtures[1].flags.data(), 8,
                            "CPtrListDoubleLink dtor pool flags");
                c.expectEq<int32_t>(
                    at<int32_t>(nodeFixtures[0].pool, 0x14),
                    at<int32_t>(nodeFixtures[1].pool, 0x14),
                    "CPtrListDoubleLink dtor freeIndex");
            }
        }
    }
    // MobileMenu::IsMainMenuScreen: screenStack.numEntries at
    // this+0x24 == 1.
    {
        using MenuFn = int32_t (*)(void*);
        auto menuO = p.o.fn<MenuFn>("_ZN10MobileMenu16IsMainMenuScreenEv");
        auto menuR = p.r.fn<MenuFn>("_ZN10MobileMenu16IsMainMenuScreenEv");
        if (menuO && menuR) {
            for (int32_t entries : {-1, 0, 1, 2, 100}) {
                char menu[0x80] = {};
                at<int32_t>(menu, 0x24) = entries;
                c.expectEq<int32_t>(menuO(menu) != 0, menuR(menu) != 0,
                                    "IsMainMenuScreen");
            }
        }
    }
}
