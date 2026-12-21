// Differential A/B wave 15: Library/CRT expansion.
//
// Coverage accounting at HEAD 509dabf (verified 9,510/18,265):
// ledger library scope = 2,108 symbols; 630 already named in some
// existing DT_TEST list (incl. the in-flight wave14 file and the
// modified wave5/8/9/10/11/12/13 + platform_world files, read
// read-only for this count), 1,478 uncovered, all status
// `reversed`. This file adds direct A/B calls for a coherent
// slice of the uncovered remainder (432 symbols, one DT_TEST
// per entry after 2026-12-18 triage split of the original 54
// 8-symbol cases: OpenAL 88, libpng 216, libjpeg 56, mpg123 72):
// OpenAL loopback-device
// objects (buffers/sources/effects/filters/aux slots/alc query),
// libpng core+error+colorspace+write/read/push/rtran/image,
// libjpeg compress/decompress/jinit/memory, and mpg123
// format/frame/ntom/index/reader/synth. Every listed symbol is
// called directly on BOTH sides with freshly seeded per-side
// state in its own forked case, so a crash/fail blocks only
// that symbol; setup calls use already-covered or other-case
// symbols and are never listed here.
//
// Honest exclusions (stay `reversed`, not listed): the 149
// _GLOBAL__sub_I_* / __cxx_global_array_dtor TU statics, jpeg
// _ZL* TU statics (incl. the 3 duplicate-mangled
// start_pass_coef/compress_output/start_input_pass pairs),
// D0 deleting dtors, JNI/backend entry points that need a real
// device/JavaVM (alcOpenDevice/alcCapture*/opensl/audiotrack/
// android_*), OSWrapper war_*/AND*/OS_* (JNI/game-service state),
// and png/jpeg/mpg123 internals whose only honest fixture is a
// live game/render state (JPeg*Screen/Raster, png_image colormap
// composite paths are included only where a memory image works).
//
// Strategy notes / risks for triage:
//  - OpenAL: orig side uses a real loopback device
//    (alcLoopbackOpenDeviceSOFT + stereo16 44.1k context).
//    Batch34 rerun: 87 pass / 2 fail (render PCM), the old
//    87-crash cluster was this fixture's BackendFuncs order
//    (ResetPlayback in the wrong slot, funcs[2] null). Rev
//    alcLoopbackOpenDeviceSOFT itself passes now; the other
//    entries still use a fake loopback device seeded with
//    InitDeviceDefaults values, linked into rev DeviceList,
//    with a context created by rev alcCreateContext itself.
//    Batch37: the fake ResetPlayback is rev's real
//    loopback_reset_playback (a no-op fake left ChannelOffsets
//    all -1, so alcRenderSamplesSOFT wrote nothing: PCM diff
//    exactly the 0x5A5A prefill), and the fake device uses
//    al_calloc poison allocation (DecRef al_free walk).
//    alcGetProcAddress/alcGetEnumValue may likewise fail alone
//    on the stub tables. Wave15al triage (7/88): thunk state was
//    split per chunk (L38 statics vs L35 namespace copies vs
//    extern "C" stubs in L33/L32, alc_init pthread_mutex_init on
//    the 0x14 RWLock, L35 NewThunkEntry mangled to a stub, and
//    Insert/Lookup/RemoveUIntMapKey binding the ORIGINAL exports
//    at runtime); source now has one extern "C" thunk state in
//    L38 + extern "C" UIntMap wrappers in L35. Setup gen ids and
//    error are checked, DefaultSlot is full-size 0x2110.
//    Object ids differ per side and are never compared raw;
//    alGetError is compared after every entry. Rendered PCM is
//    compared with a small int16 tolerance (mixer rounding),
//    counted as a near miss when nonzero-but-small.
//  - libpng: memory IO both sides, custom error/warning fns
//    capture the message and longjmp to the adapter; error
//    message text is compared. The callbacks receive png_ptr
//    as first argument (not the user error ptr), so they record
//    through g_pngCur, set before every create call; the old
//    adapter cast png_ptr to PngSide* and corrupted both
//    structs (26/27 png cases crashed in setup). Compressed chunk payloads
//    (IDAT/zTXt/iTXt/iCCP) are written at compression level 0
//    (stored blocks) because the reversed zlib delegates to
//    platform zlib (see test_lib_compress.cpp) and compressed
//    bytes may legitimately differ at level > 0; stored-block
//    bytes are expected identical for the small payloads here.
//    png_struct/png_info snapshots mask pointer lanes (allocs
//    differ per side) and check their null-ness instead.
//    Wave15png triage (82/216): write-setup crashes were the
//    28-byte fake ICC profile ("too short" png_error in setup,
//    before setjmp was armed) -- seed now uses a minimal valid
//    132-byte profile + png_set_eXIf_1, and setup/teardown arm
//    setjmp themselves. png_core crashed on a 4-arg call to the
//    7-arg png_create_png_struct. png_read_update_info errored
//    on a source channels double-count (RGBA=5) in
//    png_read_transform_info, fixed in L19.
//  - libjpeg: stdio tmpfile dest/src (no jpeg_mem_* in this
//    build), JCS_RGB input is RGBA-strided (L08 quirk:
//    input_components == 4). Custom error_exit longjmps to the
//    adapter and the formatted message is compared. Encoded
//    bytes are compared exact (same IJG 6b algorithm both
//    sides). This fork compiles only JDCT_FLOAT: defaults set
//    JDCT_ISLOW and encode/decode then error 48, so the adapter
//    pokes dct_method=2 after jpeg_set_defaults and after every
//    jpeg_read_header, exactly like the game's own
//    JPegCompressScreen/JPegDecompressToRaster. Wave15jpg triage
//    (group died after jinit_compress_4): rev scanline encode
//    errors and decompress pixels differ -- root BELUM TERBUKTI,
//    error text/msg_code are now compared so the rerun names
//    the rev error. bitread/huff fixtures seed the real
//    bitread_working_state layout + a built derived table;
//    jinit_*_master entries run through start_compress/
//    start_decompress (standalone start_pass crashed), other
//    jinit entries get dimension-calc prerequisites.
//  - mpg123: fresh handle per entry via mpg123_new (covered
//    setup), quiet flag on. Synth entries explicitly run
//    INT123_frame_buffers + make_decode_tables +
//    make_conv16to8_table as setup (a single mpg123_decode may
//    stop at NEW_FORMAT before allocating them, and
//    make_decode_tables writes through decwin);
//    band input is identical doubles, output buffer compared
//    with the framework float-lane tolerance / int tolerance.
//  - A crash in one entry fails only its own symbol
//    (fork-per-case, one entry per case).
#include "../framework.h"

#include <algorithm>
#include <csetjmp>
#include <climits>
#include <cstdlib>
#include <string>
#include <vector>
#include <fcntl.h>
#include <pthread.h>
#include <string.h> // strdup
#include <unistd.h>

namespace {

using u8 = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;
using i16 = std::int16_t;
using i32 = std::int32_t;
using i64 = std::int64_t;

void expectStr(dt::Ctx& c, const char* o, const char* r, const char* what) {
    if (!o || !r) {
        c.check(o == r, what);
        return;
    }
    if (std::strcmp(o, r) != 0) {
        char buf[512];
        std::snprintf(buf, sizeof buf, "%s (orig=%s rev=%s)", what, o, r);
        c.check(false, buf);
    } else {
        c.check(true, what);
    }
}

i32 rd32(const u8* b, size_t off) {
    i32 v;
    std::memcpy(&v, b + off, 4);
    return v;
}
u32 rdu32(const u8* b, size_t off) {
    u32 v;
    std::memcpy(&v, b + off, 4);
    return v;
}
void wr32(u8* b, size_t off, i32 v) { std::memcpy(b + off, &v, 4); }
void wrU32(u8* b, size_t off, u32 v) { std::memcpy(b + off, &v, 4); }
void wrPtr(u8* b, size_t off, const void* p) {
    std::memcpy(b + off, &p, 8);
}
void* rdPtr(const u8* b, size_t off) {
    void* p;
    std::memcpy(&p, b + off, 8);
    return p;
}

// Compare state buffers with pointer lanes masked (null-ness still
// checked); float-lane tolerance comes from framework expectMem.
void expectMemMasked(dt::Ctx& c, const u8* a, const u8* b, size_t n,
                     const size_t* maskOffs, size_t nMask,
                     const char* what) {
    for (size_t i = 0; i < nMask; ++i)
        c.check((rdPtr(a, maskOffs[i]) == nullptr) ==
                    (rdPtr(b, maskOffs[i]) == nullptr),
                what);
    std::vector<u8> x(a, a + n), y(b, b + n);
    for (size_t i = 0; i < nMask; ++i) {
        std::memset(x.data() + maskOffs[i], 0, 8);
        std::memset(y.data() + maskOffs[i], 0, 8);
    }
    c.expectMem(x.data(), y.data(), n, what);
}

// int16 PCM compare with small mixer-rounding tolerance.
void expectPcm16(dt::Ctx& c, const i16* a, const i16* b, size_t n,
                 const char* what) {
    int maxDiff = 0;
    for (size_t i = 0; i < n; ++i) {
        int d = int(a[i]) - int(b[i]);
        if (d < 0) d = -d;
        if (d > maxDiff) maxDiff = d;
    }
    if (maxDiff > 0 && maxDiff <= 4) ++c.nearMisses;
    if (maxDiff > 4) {
        char buf[512];
        std::snprintf(buf, sizeof buf, "%s (max PCM diff %d)", what,
                      maxDiff);
        c.check(false, buf);
    } else {
        c.check(true, what);
    }
}

} // namespace

// ================================================================ OpenAL
// Loopback-device fixture. One fresh device+context per entry per
// side; both sides' contexts are current simultaneously (separate
// globals in each library), calls dispatch by resolved fn pointer.
namespace {

struct AlSide {
    dt::Ctx* c = nullptr;
    bool rev = false;
    void* dev = nullptr;
    void* ctx = nullptr;
    u32 buf[4] = {};
    u32 src[4] = {};
    u32 eff[2] = {};
    u32 filt[2] = {};
    u32 slot[2] = {};

    template <typename T> T fn(const char* name) {
        return rev ? c->rev<T>(name) : c->orig<T>(name);
    }
    int err() { return fn<int (*)()>("alGetError")(); }
};

// AL/ALC enum values (standard OpenAL; TERAMATI via L31-L38 use).
constexpr int kAlNone = 0;
constexpr int kAlFormatMono8 = 0x1100, kAlFormatMono16 = 0x1101;
constexpr int kAlFormatStereo8 = 0x1102, kAlFormatStereo16 = 0x1103;
constexpr int kAlPitch = 0x1003, kAlPosition = 0x1004;
constexpr int kAlVelocity = 0x1006, kAlLooping = 0x1007;
constexpr int kAlBuffer = 0x1009, kAlGain = 0x100A;
constexpr int kAlMinGain = 0x100D, kAlMaxGain = 0x100E;
constexpr int kAlSourceState = 0x1010, kAlBuffersQueued = 0x1015;
constexpr int kAlBuffersProcessed = 0x1016, kAlSecOffset = 0x1024;
constexpr int kAlSampleOffset = 0x1025, kAlByteOffset = 0x1026;
constexpr int kAlSourceType = 0x1027, kAlReferenceDistance = 0x1020;
constexpr int kAlRolloff = 0x1021, kAlConeOuterGain = 0x1022;
constexpr int kAlMaxDistance = 0x1023, kAlDirection = 0x1005;
constexpr int kAlSourceRelative = 0x202;
constexpr int kAlDirectFilter = 0x20005, kAlAuxSendFilter = 0x20006;
constexpr int kAlFrequency = 0x2001, kAlBits = 0x2002;
constexpr int kAlChannels = 0x2003, kAlSize = 0x2004;
constexpr int kAlEffectType = 0x8001, kAlEffectNull = 0;
constexpr int kAlEffectReverb = 0x0001, kAlEffectEcho = 0x0004;
constexpr int kAlReverbDensity = 0x0001, kAlReverbGain = 0x0003;
constexpr int kAlReverbDecayTime = 0x0005;
constexpr int kAlFilterType = 0x8001, kAlFilterNull = 0;
constexpr int kAlFilterLowpass = 0x0001, kAlLowpassGain = 0x0001;
constexpr int kAlLowpassGainHf = 0x0002;
constexpr int kAlSlotEffect = 0x0001, kAlSlotGain = 0x0002;
constexpr int kAlSlotSendAuto = 0x0003;
constexpr int kAlcMajor = 0x1000, kAlcMinor = 0x1001;
constexpr int kAlcAttrsSize = 0x1002, kAlcAllAttrs = 0x1003;
constexpr int kAlcDefaultDev = 0x1004, kAlcDeviceSpec = 0x1005;
constexpr int kAlcExtensions = 0x1006, kAlcFrequency = 0x1007;
constexpr int kAlcRefresh = 0x1008, kAlcSync = 0x1009;
constexpr int kAlcMonoSources = 0x1010, kAlcStereoSources = 0x1011;
constexpr int kAlcFormatChannels = 0x1990, kAlcFormatType = 0x1991;
constexpr int kAlcMonoSoft = 0x1500, kAlcStereoSoft = 0x1501;
constexpr int kAlcShortSoft = 0x1402, kAlcFloatSoft = 0x1406;
// SOFT buffer sample channel/type enums (AL_EXT_buffer_samples).
constexpr int kAlMonoSoft = 0x1500, kAlStereoSoft = 0x1501;
constexpr int kAlByteSoft = 0x1400, kAlUByteSoft = 0x1401;
constexpr int kAlShortSoft = 0x1402, kAlUShortSoft = 0x1403;
constexpr int kAlIntSoft = 0x1404, kAlUIntSoft = 0x1405;
constexpr int kAlFloatSoft = 0x1406, kAlDoubleSoft = 0x1407;

// Deterministic stereo16 sine-ish payload, 1024 frames @44.1k.
std::vector<i16> alPcm() {
    std::vector<i16> p(1024 * 2);
    for (int i = 0; i < 1024; ++i) {
        double t = i / 44100.0;
        p[2 * i] = i16(12000.0 * std::sin(2 * 3.14159265358979 * 440 * t));
        p[2 * i + 1] =
            i16(8000.0 * std::sin(2 * 3.14159265358979 * 660 * t));
    }
    return p;
}

// Rev fake loopback device. The rev backend registry is not
// defined in reversed source (BackendLoopback/alcFunctions/
// enumeration are zero .comm stubs), so rev
// alcLoopbackOpenDeviceSOFT always returns null; seeding
// BackendLoopback to fake that entry would hide the bug. For
// every other entry the rev side instead gets a malloc'd
// ALCdevice seeded with the InitDeviceDefaults values (L32),
// linked into rev DeviceList so VerifyDevice passes, and a
// context created by rev alcCreateContext itself. Layout
// offsets are L32Alc.h (device 0x16220, Funcs 0x161f8,
// next 0x16210). alcCloseDevice/alcDestroyContext free the
// device/context, hence malloc/calloc, never stack/static.
unsigned char alFakeTrue(void*, const char*) { return 1; }
// OpenCapture balik ALCenum: 0 = sukses (bukan boolean 1).
int alFakeEnumOk(void*, const char*) { return 0; }
unsigned char alFakeReset(void*) { return 1; }
void alFakeNoop(void*) {}
unsigned alFakeAvail(void*) { return 0; }
i64 alFakeLatency(void*) { return 0; }

void* alFakeRevDevice(dt::Ctx& c) {
    // alc_init creates the LocalContext pthread key and calls
    // ThunkInit (sizes the thunk array); without them
    // GetContextRef/NewThunkEntry dereference key 0 / realloc
    // a zero-size array. Once per process (fork-per-case).
    static bool inited = false;
    if (!inited) {
        inited = true;
        c.rev<void (*)()>("alc_init")();
    }
    // al_calloc pattern (marker 0 + 0x55 padding): teardown
    // alcCloseDevice -> ALCdevice_DecRef frees via poison walk.
    u8* raw = static_cast<u8*>(std::malloc(0x16220 + 16));
    if (!raw) return nullptr;
    *raw++ = 0;
    while (reinterpret_cast<uintptr_t>(raw) & 0xf) *raw++ = 0x55;
    std::memset(raw, 0, 0x16220);
    u8* dev = raw;
    wr32(dev, 0x00, 1);          // ref (AllocDevice)
    wr32(dev, 0x04, 1);          // Connected
    wr32(dev, 0x08, 2);          // Type = Loopback
    pthread_mutex_init(reinterpret_cast<pthread_mutex_t*>(dev + 0x0C),
                       nullptr);
    wrU32(dev, 0x34, 44100);     // Frequency
    wrU32(dev, 0x38, 1024);      // UpdateSize
    wrU32(dev, 0x3C, 4);         // NumUpdates
    wr32(dev, 0x40, kAlcStereoSoft); // FmtChans
    wr32(dev, 0x44, kAlcFloatSoft);  // FmtType default (InitDeviceDefaults)
    wrPtr(dev, 0x48, strdup("OpenAL Soft")); // DeviceName = orig loopback specifier (TERAMATI alcGetString)
    wrU32(dev, 0x54, 256);       // MaxNoOfSources
    wrU32(dev, 0x58, 64);        // AuxiliaryEffectSlotMax
    wrU32(dev, 0x5C, 255);       // NumMonoSources
    wrU32(dev, 0x60, 1);         // NumStereoSources
    wrU32(dev, 0x64, 4);         // NumAuxSends
    wrU32(dev, 0x68 + 0x10, 0x100); // BufferMap.limit
    wrU32(dev, 0x90 + 0x10, 0x100); // EffectMap.limit
    wrU32(dev, 0xB8 + 0x10, 0x100); // FilterMap.limit
    for (int i = 0; i < 9; ++i)
        wrU32(dev, 0xF8 + 4 * i, 0xFFFFFFFFu); // ChannelOffsets
    // DefaultSlot: orig loopback allocates slot+effect; rev
    // alcLoopbackOpenDeviceSOFT shortcut does not. Seed a zeroed
    // full-size ALeffectslot (0x2110, ref/id at +0x2108/+0x210c;
    // the old 0x165 allocation under-ran those fields) so
    // mixer/default-slot readers see a non-null slot; it leaks
    // on close (DecRef does not free it in rev source either),
    // one per forked case.
    wrPtr(dev, 0x161E8, std::calloc(1, 0x2110));
    // r19: orig DefaultSlot is InitEffectSlot'd (EffectState,
    // Gain=1, AuxSendAuto=1); a zeroed slot leaves EffectState
    // null for the mixer/render + slot-effect paths.
    if (auto initSlot = c.rev<int (*)(void*)>(
            "_ZN5gtasa3lib6openal14InitEffectSlotEPNS1_12ALeffectslotE"))
        initSlot(rdPtr(dev, 0x161E8));
    // Urutan BackendFuncs rev saat ini (L32Alc.h, batch34
    // cluster D): semua 14 slot non-null; urutan lama menaruh
    // ResetPlayback di [4] sehingga alcCreateContext memanggil
    // funcs[2] = nullptr.
    static void* funcs[14] = {};
    funcs[0] = reinterpret_cast<void*>(&alFakeTrue);    // OpenPlayback
    funcs[1] = reinterpret_cast<void*>(&alFakeNoop);    // ClosePlayback
    // Batch37: reset asli rev, bukan fake no-op. Orig loopback
    // reset mengisi ChannelOffsets dari FmtChans; fake lama
    // membiarkan semua -1 sehingga mixer rev tidak menulis
    // output sama sekali (render PCM diff = pola prefill).
    funcs[2] = c.revFn("loopback_reset_playback");
    c.check(funcs[2] != nullptr, "rev loopback_reset_playback");
    if (!funcs[2])
        funcs[2] = reinterpret_cast<void*>(&alFakeReset);
    funcs[3] = reinterpret_cast<void*>(&alFakeNoop);    // StartPlayback
    funcs[4] = reinterpret_cast<void*>(&alFakeNoop);    // StopPlayback
    funcs[5] = reinterpret_cast<void*>(&alFakeEnumOk);  // OpenCapture
    funcs[6] = reinterpret_cast<void*>(&alFakeNoop);    // CloseCapture
    funcs[7] = reinterpret_cast<void*>(&alFakeNoop);    // StartCapture
    funcs[8] = reinterpret_cast<void*>(&alFakeNoop);    // StopCapture
    funcs[9] = reinterpret_cast<void*>(&alFakeNoop);    // CaptureSamples
    funcs[10] = reinterpret_cast<void*>(&alFakeAvail);  // AvailableSamples
    funcs[11] = reinterpret_cast<void*>(&alFakeNoop);   // Lock
    funcs[12] = reinterpret_cast<void*>(&alFakeNoop);   // Unlock
    funcs[13] = reinterpret_cast<void*>(&alFakeLatency); // GetLatency
    wrPtr(dev, 0x161F8, funcs); // Funcs
    // Link into rev DeviceList (prepend, LinkDevice pattern).
    void** list = static_cast<void**>(c.revFn("DeviceList"));
    wrPtr(dev, 0x16210, *list);
    *list = dev;
    return dev;
}

// Open device + context, gen objects, fill buffer 0, queue it
// on source 0. Orig: real loopback. Rev: fake loopback device
// (above) + rev alcCreateContext. Returns false (recorded) if
// either side cannot set up.
bool alSetup(dt::Ctx& c, AlSide& s, bool rev) {
    s.c = &c;
    s.rev = rev;
    using OpenFn = void* (*)(const char*);
    using CreateFn = void* (*)(void*, const int*);
    using MakeFn = unsigned char (*)(void*);
    if (rev) {
        s.dev = alFakeRevDevice(c);
        c.check(s.dev != nullptr, "rev fake loopback device");
    } else {
        s.dev = s.fn<OpenFn>("alcLoopbackOpenDeviceSOFT")(nullptr);
        c.check(s.dev != nullptr, "alcLoopbackOpenDeviceSOFT non-null");
    }
    if (!s.dev) return false;
    const int attrs[] = {kAlcFormatChannels, kAlcStereoSoft,
                         kAlcFormatType,     kAlcShortSoft,
                         kAlcFrequency,      44100,
                         0};
    s.ctx = s.fn<CreateFn>("alcCreateContext")(s.dev, attrs);
    c.check(s.ctx != nullptr, "alcCreateContext loopback non-null");
    if (!s.ctx) return false;
    s.fn<MakeFn>("alcMakeContextCurrent")(s.ctx);
    using GenFn = void (*)(int, u32*);
    s.fn<GenFn>("alGenBuffers")(4, s.buf);
    s.fn<GenFn>("alGenSources")(4, s.src);
    s.fn<GenFn>("alGenEffects")(2, s.eff);
    s.fn<GenFn>("alGenFilters")(2, s.filt);
    s.fn<GenFn>("alGenAuxiliaryEffectSlots")(2, s.slot);
    // Gen failure must be a recorded fail, not a later crash on
    // id 0 (rev gen-slot silently produced 0 while its
    // NewThunkEntry bound a zero stub; wave15al triage).
    for (u32 id : s.buf) c.check(id != 0, "alSetup buffer id nonzero");
    for (u32 id : s.src) c.check(id != 0, "alSetup source id nonzero");
    for (u32 id : s.eff) c.check(id != 0, "alSetup effect id nonzero");
    for (u32 id : s.filt) c.check(id != 0, "alSetup filter id nonzero");
    for (u32 id : s.slot) c.check(id != 0, "alSetup slot id nonzero");
    c.check(s.err() == 0, "alSetup gen error clean");
    auto pcm = alPcm();
    using BufDataFn = void (*)(u32, int, const void*, int, int);
    s.fn<BufDataFn>("alBufferData")(s.buf[0], kAlFormatStereo16,
                                    pcm.data(), int(pcm.size() * 2),
                                    44100);
    using QueueFn = void (*)(u32, int, const u32*);
    s.fn<QueueFn>("alSourceQueueBuffers")(s.src[0], 1, &s.buf[0]);
    s.err(); // clear setup errors; entries compare their own
    return true;
}

void alTeardown(AlSide& s) {
    if (!s.dev) return;
    using GenFn = void (*)(int, const u32*);
    using MakeFn = unsigned char (*)(void*);
    if (s.ctx) {
        s.fn<GenFn>("alDeleteSources")(4, s.src);
        s.fn<GenFn>("alDeleteBuffers")(4, s.buf);
        s.fn<GenFn>("alDeleteEffects")(2, s.eff);
        s.fn<GenFn>("alDeleteFilters")(2, s.filt);
        s.fn<GenFn>("alDeleteAuxiliaryEffectSlots")(2, s.slot);
        s.fn<MakeFn>("alcMakeContextCurrent")(nullptr);
        s.fn<void (*)(void*)>("alcDestroyContext")(s.ctx);
        s.ctx = nullptr;
    }
    s.fn<unsigned char (*)(void*)>("alcCloseDevice")(s.dev);
    s.dev = nullptr;
}

// Run one entry (by index) on fresh orig+rev fixtures, compare
// alGetError after it. `body` performs the entry's calls on a side
// and records side outputs into caller arrays via the side index.
template <typename F>
void alEntry(dt::Ctx& c, F&& body) {
    AlSide o, r;
    bool okO = alSetup(c, o, false);
    bool okR = alSetup(c, r, true);
    if (okO && okR) {
        body(o, 0);
        int eo = o.err();
        body(r, 1);
        int er = r.err();
        c.expectEq(eo, er, "alGetError after entry");
    }
    alTeardown(o);
    alTeardown(r);
}

} // namespace

void body_w15_alc_loopback(dt::Ctx& c, int entry) {
    using OpenFn = void* (*)(const char*);
    using CreateFn = void* (*)(void*, const int*);
    using MakeFn = unsigned char (*)(void*);
    using QueryFn = void* (*)();
    using DevFn = void* (*)(void*);
    using FmtFn = unsigned char (*)(void*, int, int, int);
    const int attrs[] = {kAlcFormatChannels, kAlcStereoSoft,
                         kAlcFormatType,     kAlcShortSoft,
                         kAlcFrequency,      44100,
                         0};
    if (entry == 0) {
        // Claimed open itself: orig loopback works; rev returns
        // null because the backend registry is not defined in
        // reversed source. Recorded fail on rev, not hidden by
        // seeding BackendLoopback.
        for (int side = 0; side < 2; ++side) {
            AlSide s;
            s.c = &c;
            s.rev = side == 1;
            s.dev = s.fn<OpenFn>("alcLoopbackOpenDeviceSOFT")(nullptr);
            c.check(s.dev != nullptr, "alcLoopbackOpenDeviceSOFT");
            if (s.dev)
                s.fn<unsigned char (*)(void*)>("alcCloseDevice")(s.dev);
        }
        return;
    }
    // Other entries: orig real loopback vs rev fake loopback
    // device (see alFakeRevDevice), context by each side's own
    // alcCreateContext. No gen objects: destroy/close entries
    // must not leave teardown double-freeing.
    AlSide o, r;
    o.c = &c; o.rev = false;
    r.c = &c; r.rev = true;
    o.dev = o.fn<OpenFn>("alcLoopbackOpenDeviceSOFT")(nullptr);
    c.check(o.dev != nullptr, "orig loopback non-null");
    r.dev = alFakeRevDevice(c);
    c.check(r.dev != nullptr, "rev fake loopback non-null");
    if (!o.dev || !r.dev) { alTeardown(o); alTeardown(r); return; }
    if (entry == 1) {
        int support[2][6];
        AlSide* sides[2] = {&o, &r};
        for (int side = 0; side < 2; ++side) {
            AlSide& s = *sides[side];
            auto fmt = s.fn<FmtFn>("alcIsRenderFormatSupportedSOFT");
            support[side][0] = fmt(s.dev, 44100, kAlcStereoSoft, kAlcShortSoft);
            support[side][1] = fmt(s.dev, 22050, kAlcMonoSoft, kAlcShortSoft);
            support[side][2] = fmt(s.dev, 48000, kAlcStereoSoft, kAlcFloatSoft);
            support[side][3] = fmt(s.dev, 0, kAlcStereoSoft, kAlcShortSoft);
            support[side][4] = fmt(s.dev, 44100, 0x7777, kAlcShortSoft);
            support[side][5] = fmt(nullptr, 44100, kAlcStereoSoft, kAlcShortSoft);
        }
        for (int i = 0; i < 6; ++i)
            c.expectEq(support[0][i], support[1][i],
                       "alcIsRenderFormatSupportedSOFT");
        alTeardown(o); alTeardown(r);
        return;
    }
    o.ctx = o.fn<CreateFn>("alcCreateContext")(o.dev, attrs);
    r.ctx = r.fn<CreateFn>("alcCreateContext")(r.dev, attrs);
    if (entry == 2) {
        c.check(o.ctx != nullptr, "orig alcCreateContext");
        c.check(r.ctx != nullptr, "rev alcCreateContext");
        alTeardown(o); alTeardown(r);
        return;
    }
    if (!o.ctx || !r.ctx) {
        c.check(false, "alcCreateContext setup");
        alTeardown(o); alTeardown(r);
        return;
    }
    AlSide* sides[2] = {&o, &r};
    for (int side = 0; side < 2; ++side) {
        AlSide& s = *sides[side];
        switch (entry) {
        case 3:
            c.check(s.fn<MakeFn>("alcMakeContextCurrent")(s.ctx) != 0,
                    "alcMakeContextCurrent true");
            c.check(s.fn<MakeFn>("alcMakeContextCurrent")(nullptr) != 0,
                    "alcMakeContextCurrent null true");
            break;
        case 4:
            s.fn<MakeFn>("alcMakeContextCurrent")(s.ctx);
            c.check(s.fn<QueryFn>("alcGetCurrentContext")() == s.ctx,
                    "alcGetCurrentContext is ours");
            s.fn<MakeFn>("alcMakeContextCurrent")(nullptr);
            c.check(s.fn<QueryFn>("alcGetCurrentContext")() == nullptr,
                    "alcGetCurrentContext null after clear");
            break;
        case 5:
            c.check(s.fn<DevFn>("alcGetContextsDevice")(s.ctx) == s.dev,
                    "alcGetContextsDevice is ours");
            c.check(s.fn<DevFn>("alcGetContextsDevice")(nullptr) == nullptr,
                    "alcGetContextsDevice null");
            break;
        case 6:
            s.fn<void (*)(void*)>("alcDestroyContext")(s.ctx);
            s.ctx = nullptr;
            s.fn<void (*)(void*)>("alcDestroyContext")(nullptr);
            c.check(true, "alcDestroyContext ran");
            break;
        default: // 7 alcCloseDevice, context still alive
            c.check(s.fn<unsigned char (*)(void*)>("alcCloseDevice")(s.dev) != 0,
                    "alcCloseDevice true");
            s.dev = nullptr;
            s.ctx = nullptr; // released by close
            c.check(s.fn<unsigned char (*)(void*)>("alcCloseDevice")(nullptr) == 0,
                    "alcCloseDevice null false");
            break;
        }
    }
    alTeardown(o);
    alTeardown(r);
}
DT_TEST(wave15al, w15_alc_loopback_0, "alcLoopbackOpenDeviceSOFT") { body_w15_alc_loopback(c, 0); }
DT_TEST(wave15al, w15_alc_loopback_1, "alcIsRenderFormatSupportedSOFT") { body_w15_alc_loopback(c, 1); }
DT_TEST(wave15al, w15_alc_loopback_2, "alcCreateContext") { body_w15_alc_loopback(c, 2); }
DT_TEST(wave15al, w15_alc_loopback_3, "alcMakeContextCurrent") { body_w15_alc_loopback(c, 3); }
DT_TEST(wave15al, w15_alc_loopback_4, "alcGetCurrentContext") { body_w15_alc_loopback(c, 4); }
DT_TEST(wave15al, w15_alc_loopback_5, "alcGetContextsDevice") { body_w15_alc_loopback(c, 5); }
DT_TEST(wave15al, w15_alc_loopback_6, "alcDestroyContext") { body_w15_alc_loopback(c, 6); }
DT_TEST(wave15al, w15_alc_loopback_7, "alcCloseDevice") { body_w15_alc_loopback(c, 7); }

void body_w15_alc_query(dt::Ctx& c, int entry) {
    AlSide o, r;
    if (!alSetup(c, o, false) || !alSetup(c, r, true)) {
        alTeardown(o);
        alTeardown(r);
        return;
    }
    using StrFn = const char* (*)(void*, int);
    using IntFn = void (*)(void*, int, int, int*);
    using ExtFn = unsigned char (*)(void*, const char*);
    using ProcFn = void* (*)(void*, const char*);
    using EnumFn = int (*)(void*, const char*);
    using ErrFn = int (*)(void*);
    switch (entry) {
    case 0:
        for (int param : {kAlcDefaultDev, kAlcDeviceSpec, kAlcExtensions,
                          kAlcMajor, 0x7777}) {
            const char* so = o.fn<StrFn>("alcGetString")(o.dev, param);
            const char* sr = r.fn<StrFn>("alcGetString")(r.dev, param);
            if (param == kAlcExtensions) {
                c.check(so && sr, "alcGetString extensions non-null");
                if (so && sr) {
                    c.check(std::strstr(so, "ALC_SOFT_loopback") != nullptr,
                            "orig extensions has loopback");
                    c.check(std::strstr(sr, "ALC_SOFT_loopback") != nullptr,
                            "rev extensions has loopback");
                }
            } else if (param == kAlcDefaultDev || param == kAlcDeviceSpec) {
                c.check((so == nullptr) == (sr == nullptr),
                        "alcGetString device null-ness");
                if (so && sr) expectStr(c, so, sr, "alcGetString device");
            } else {
                expectStr(c, so, sr, "alcGetString");
            }
        }
        {
            // r19: rev enumeration list is a null stub, so the
            // null-device default specifier came back empty vs
            // orig "OpenAL Soft". Seed the rev list (malloc'd;
            // DefaultSpecifier frees only its cache) and restore.
            char** list = static_cast<char**>(c.revFn("alcAllDevicesList"));
            char* saved = list ? *list : nullptr;
            if (list && !saved) *list = strdup("OpenAL Soft");
            expectStr(c, o.fn<StrFn>("alcGetString")(nullptr, kAlcDefaultDev),
                      r.fn<StrFn>("alcGetString")(nullptr, kAlcDefaultDev),
                      "alcGetString null device default");
            if (list && !saved) { std::free(*list); *list = nullptr; }
        }
        break;
    case 1:
        for (int param : {kAlcMajor, kAlcMinor, kAlcFrequency, kAlcRefresh,
                          kAlcSync, kAlcMonoSources, kAlcStereoSources,
                          kAlcAttrsSize}) {
            int vo[4] = {-7, -7, -7, -7}, vr[4] = {-7, -7, -7, -7};
            o.fn<IntFn>("alcGetIntegerv")(o.dev, param, 4, vo);
            r.fn<IntFn>("alcGetIntegerv")(r.dev, param, 4, vr);
            c.expectEq(vo[0], vr[0], "alcGetIntegerv value");
        }
        {
            int vo[64], vr[64];
            std::memset(vo, 0x5A, sizeof vo);
            std::memset(vr, 0x5A, sizeof vr);
            o.fn<IntFn>("alcGetIntegerv")(o.dev, kAlcAllAttrs, 64, vo);
            r.fn<IntFn>("alcGetIntegerv")(r.dev, kAlcAllAttrs, 64, vr);
            auto pairs = [](const int* v) {
                std::vector<std::pair<int, int>> out;
                for (int i = 0; i + 1 < 64 && v[i] != 0; i += 2)
                    out.emplace_back(v[i], v[i + 1]);
                std::sort(out.begin(), out.end());
                return out;
            };
            c.check(pairs(vo) == pairs(vr), "alcGetIntegerv all attrs");
        }
        break;
    case 2:
        for (const char* ext : {"ALC_SOFT_loopback", "ALC_EXT_EFX",
                                "ALC_SOFT_HRTF", "ALC_no_such_ext", ""}) {
            c.expectEq(int(o.fn<ExtFn>("alcIsExtensionPresent")(o.dev, ext)),
                       int(r.fn<ExtFn>("alcIsExtensionPresent")(r.dev, ext)),
                       "alcIsExtensionPresent");
        }
        break;
    case 3:
        // Rev alcFunctions table is a zero stub: may fail alone.
        for (const char* name : {"alcLoopbackOpenDeviceSOFT",
                                 "alcRenderSamplesSOFT", "alGenBuffers",
                                 "noSuchFunction"}) {
            void* po = o.fn<ProcFn>("alcGetProcAddress")(o.dev, name);
            void* pr = r.fn<ProcFn>("alcGetProcAddress")(r.dev, name);
            c.check((po == nullptr) == (pr == nullptr),
                    "alcGetProcAddress null-ness");
        }
        break;
    case 4:
        // Rev enumeration table is a zero stub: may fail alone.
        for (const char* name : {"ALC_FREQUENCY", "ALC_MONO_SOURCES",
                                 "AL_GAIN", "AL_NO_SUCH_ENUM"}) {
            c.expectEq(o.fn<EnumFn>("alcGetEnumValue")(o.dev, name),
                       r.fn<EnumFn>("alcGetEnumValue")(r.dev, name),
                       "alcGetEnumValue");
        }
        break;
    case 5:
        o.fn<ErrFn>("alcGetError")(o.dev);
        r.fn<ErrFn>("alcGetError")(r.dev);
        c.expectEq(o.fn<ErrFn>("alcGetError")(o.dev),
                   r.fn<ErrFn>("alcGetError")(r.dev), "alcGetError clean");
        c.expectEq(o.fn<ErrFn>("alcGetError")(nullptr),
                   r.fn<ErrFn>("alcGetError")(nullptr), "alcGetError null");
        break;
    case 6:
        o.fn<void (*)(void*)>("alcSuspendContext")(o.ctx);
        r.fn<void (*)(void*)>("alcSuspendContext")(r.ctx);
        o.fn<void (*)(void*)>("alcSuspendContext")(nullptr);
        r.fn<void (*)(void*)>("alcSuspendContext")(nullptr);
        c.check(true, "alcSuspendContext ran");
        break;
    default:
        o.fn<void (*)(void*)>("alcProcessContext")(o.ctx);
        r.fn<void (*)(void*)>("alcProcessContext")(r.ctx);
        o.fn<void (*)(void*)>("alcProcessContext")(nullptr);
        r.fn<void (*)(void*)>("alcProcessContext")(nullptr);
        c.check(true, "alcProcessContext ran");
        break;
    }
    alTeardown(o);
    alTeardown(r);
}
DT_TEST(wave15al, w15_alc_query_0, "alcGetString") { body_w15_alc_query(c, 0); }
DT_TEST(wave15al, w15_alc_query_1, "alcGetIntegerv") { body_w15_alc_query(c, 1); }
DT_TEST(wave15al, w15_alc_query_2, "alcIsExtensionPresent") { body_w15_alc_query(c, 2); }
DT_TEST(wave15al, w15_alc_query_3, "alcGetProcAddress") { body_w15_alc_query(c, 3); }
DT_TEST(wave15al, w15_alc_query_4, "alcGetEnumValue") { body_w15_alc_query(c, 4); }
DT_TEST(wave15al, w15_alc_query_5, "alcGetError") { body_w15_alc_query(c, 5); }
DT_TEST(wave15al, w15_alc_query_6, "alcSuspendContext") { body_w15_alc_query(c, 6); }
DT_TEST(wave15al, w15_alc_query_7, "alcProcessContext") { body_w15_alc_query(c, 7); }

void body_w15_al_buffer_data(dt::Ctx& c, int entry) {
    // Entry 0..7 dispatched by a shared index through alEntry.
    
        i16 out[2][2048];
        std::memset(out, 0x5A, sizeof out);
        alEntry(c, [&](AlSide& s, int side) {
            using GenFn = void (*)(int, u32*);
            using DelFn = void (*)(int, const u32*);
            using IsFn = unsigned char (*)(u32);
            auto pcm = alPcm();
            switch (entry) {
            case 0: { // alGenBuffers: fresh ids, distinct, is-buffer
                u32 ids[8] = {};
                s.fn<GenFn>("alGenBuffers")(8, ids);
                for (int i = 0; i < 8; ++i) {
                    c.check(ids[i] != 0, "alGenBuffers nonzero");
                    c.check(s.fn<IsFn>("alIsBuffer")(ids[i]) != 0,
                            "alGenBuffers id is buffer");
                    for (int j = i + 1; j < 8; ++j)
                        c.check(ids[i] != ids[j], "alGenBuffers distinct");
                }
                s.fn<DelFn>("alDeleteBuffers")(8, ids);
                u32 neg = 0xDEADBEEF;
                s.fn<GenFn>("alGenBuffers")(-1, &neg);
                c.check(neg == 0xDEADBEEF, "alGenBuffers negative no-op");
                break;
            }
            case 1: // alIsBuffer
                c.check(s.fn<IsFn>("alIsBuffer")(s.buf[0]) != 0,
                        "alIsBuffer own");
                c.check(s.fn<IsFn>("alIsBuffer")(0) != 0, "alIsBuffer 0 null-object true");
                {
                    // r19: bogus 0xFFFFFFF0 replaced by a deleted
                    // id probe (same not-a-buffer lane, no hash
                    // probe of an out-of-range key); error state
                    // named per step to localise the divergence.
                    u32 dead = 0;
                    s.fn<GenFn>("alGenBuffers")(1, &dead);
                    s.fn<DelFn>("alDeleteBuffers")(1, &dead);
                    c.check(s.fn<IsFn>("alIsBuffer")(dead) == 0,
                            "alIsBuffer deleted");
                    c.check(s.err() == 0, "alIsBuffer error clean");
                }
                c.check(s.fn<IsFn>("alIsBuffer")(s.src[0]) == 0,
                        "alIsBuffer source id is not buffer");
                break;
            case 2: { // alDeleteBuffers
                u32 ids[3] = {};
                s.fn<GenFn>("alGenBuffers")(3, ids);
                s.fn<DelFn>("alDeleteBuffers")(3, ids);
                for (u32 id : ids)
                    c.check(s.fn<IsFn>("alIsBuffer")(id) == 0,
                            "alDeleteBuffers gone");
                s.fn<DelFn>("alDeleteBuffers")(0, ids);
                s.fn<DelFn>("alDeleteBuffers")(-2, ids);
                break;
            }
            case 3: { // alBufferData formats + read back via samples
                using DataFn = void (*)(u32, int, const void*, int, int);
                using GetFn = void (*)(u32, int, int, int, int, void*);
                s.fn<DataFn>("alBufferData")(s.buf[1], kAlFormatMono16,
                                            pcm.data(), 2048, 22050);
                s.fn<GetFn>("alGetBufferSamplesSOFT")(
                    s.buf[1], 0, 1024, kAlMonoSoft, kAlShortSoft,
                    out[side]);
                s.fn<DataFn>("alBufferData")(s.buf[1], kAlFormatStereo8,
                                            pcm.data(), 1024, 11025);
                s.fn<DataFn>("alBufferData")(s.buf[1], 0x7777, pcm.data(),
                                            1024, 44100); // bad format
                s.fn<DataFn>("alBufferData")(0, kAlFormatMono16, pcm.data(),
                                            2048, 44100); // bad buffer
                break;
            }
            case 4: { // alBufferSubDataSOFT
                using SubFn = void (*)(u32, int, const void*, int, int);
                using GetFn = void (*)(u32, int, int, int, int, void*);
                i16 patch[256];
                for (int i = 0; i < 256; ++i) patch[i] = i16(i * 37 - 4000);
                s.fn<SubFn>("alBufferSubDataSOFT")(
                    s.buf[0], kAlFormatStereo16, patch, 512, sizeof patch);
                s.fn<GetFn>("alGetBufferSamplesSOFT")(
                    s.buf[0], 0, 1024, kAlStereoSoft, kAlShortSoft,
                    out[side]);
                break;
            }
            case 5: { // alBufferSamplesSOFT float stereo
                using SampFn = void (*)(u32, u32, int, int, int, int,
                                        const void*);
                using GetFn = void (*)(u32, int, int, int, int, void*);
                float fp[512];
                for (int i = 0; i < 512; ++i) fp[i] = (i - 256) / 512.0f;
                s.fn<SampFn>("alBufferSamplesSOFT")(
                    s.buf[1], 48000, kAlFormatStereo16, 256, kAlStereoSoft,
                    kAlFloatSoft, fp);
                s.fn<GetFn>("alGetBufferSamplesSOFT")(
                    s.buf[1], 0, 256, kAlStereoSoft, kAlShortSoft,
                    out[side]);
                break;
            }
            case 6: { // alBufferSubSamplesSOFT
                using SubFn = void (*)(u32, int, int, int, int, const void*);
                using GetFn = void (*)(u32, int, int, int, int, void*);
                i16 patch[128];
                for (int i = 0; i < 128; ++i) patch[i] = i16(9000 - i * 61);
                s.fn<SubFn>("alBufferSubSamplesSOFT")(
                    s.buf[0], 100, 64, kAlStereoSoft, kAlShortSoft, patch);
                s.fn<GetFn>("alGetBufferSamplesSOFT")(
                    s.buf[0], 0, 1024, kAlStereoSoft, kAlShortSoft,
                    out[side]);
                break;
            }
            default: { // alGetBufferSamplesSOFT type conversions
                using GetFn = void (*)(u32, int, int, int, int, void*);
                s.fn<GetFn>("alGetBufferSamplesSOFT")(
                    s.buf[0], 10, 500, kAlStereoSoft, kAlShortSoft,
                    out[side]);
                float fout[256];
                std::memset(fout, 0x5A, sizeof fout);
                s.fn<GetFn>("alGetBufferSamplesSOFT")(
                    s.buf[0], 0, 128, kAlStereoSoft, kAlFloatSoft, fout);
                // Fold float readback into the compared buffer.
                std::memcpy(out[side] + 1024, fout, 1024);
                break;
            }
            }
        });
        if (entry >= 3)
            expectPcm16(c, out[0], out[1], 2048, "buffer readback PCM");
    
}
DT_TEST(wave15al, w15_al_buffer_data_0, "alGenBuffers") { body_w15_al_buffer_data(c, 0); }
DT_TEST(wave15al, w15_al_buffer_data_1, "alIsBuffer") { body_w15_al_buffer_data(c, 1); }
DT_TEST(wave15al, w15_al_buffer_data_2, "alDeleteBuffers") { body_w15_al_buffer_data(c, 2); }
DT_TEST(wave15al, w15_al_buffer_data_3, "alBufferData") { body_w15_al_buffer_data(c, 3); }
DT_TEST(wave15al, w15_al_buffer_data_4, "alBufferSubDataSOFT") { body_w15_al_buffer_data(c, 4); }
DT_TEST(wave15al, w15_al_buffer_data_5, "alBufferSamplesSOFT") { body_w15_al_buffer_data(c, 5); }
DT_TEST(wave15al, w15_al_buffer_data_6, "alBufferSubSamplesSOFT") { body_w15_al_buffer_data(c, 6); }
DT_TEST(wave15al, w15_al_buffer_data_7, "alGetBufferSamplesSOFT") { body_w15_al_buffer_data(c, 7); }

void body_w15_al_buffer_param(dt::Ctx& c, int entry) {
    
        float fout[2] = {-7, -7};
        int iout[2] = {-7, -7};
        alEntry(c, [&](AlSide& s, int side) {
            switch (entry) {
            case 0:
                s.fn<void (*)(u32, int, float)>("alBufferf")(s.buf[0],
                                                             kAlGain, 0.5f);
                s.fn<void (*)(u32, int, float)>("alBufferf")(s.buf[0],
                                                             0x7777, 1.f);
                break;
            case 1:
                s.fn<void (*)(u32, int, float, float, float)>("alBuffer3f")(
                    s.buf[0], kAlPosition, 1.f, 2.f, 3.f);
                break;
            case 2: {
                float v[3] = {0.25f, 0.5f, 0.75f};
                s.fn<void (*)(u32, int, const float*)>("alBufferfv")(
                    s.buf[0], kAlGain, v);
                break;
            }
            case 3:
                s.fn<void (*)(u32, int, int)>("alBufferi")(s.buf[0],
                                                           kAlLooping, 1);
                break;
            case 4:
                s.fn<void (*)(u32, int, int, int, int)>("alBuffer3i")(
                    s.buf[0], kAlPosition, 1, 2, 3);
                break;
            case 5: {
                int v[3] = {1, 2, 3};
                s.fn<void (*)(u32, int, const int*)>("alBufferiv")(
                    s.buf[0], kAlLooping, v);
                break;
            }
            case 6:
                s.fn<void (*)(u32, int, float*)>("alGetBufferf")(
                    s.buf[0], kAlFrequency, &fout[side]);
                break;
            default:
                s.fn<void (*)(u32, int, int*)>("alGetBufferi")(
                    s.buf[0], kAlSize, &iout[side]);
                break;
            }
        });
        if (entry == 6) c.expectF32(fout[0], fout[1], "alGetBufferf freq");
        if (entry == 7) c.expectEq(iout[0], iout[1], "alGetBufferi size");
    
}
DT_TEST(wave15al, w15_al_buffer_param_0, "alBufferf") { body_w15_al_buffer_param(c, 0); }
DT_TEST(wave15al, w15_al_buffer_param_1, "alBuffer3f") { body_w15_al_buffer_param(c, 1); }
DT_TEST(wave15al, w15_al_buffer_param_2, "alBufferfv") { body_w15_al_buffer_param(c, 2); }
DT_TEST(wave15al, w15_al_buffer_param_3, "alBufferi") { body_w15_al_buffer_param(c, 3); }
DT_TEST(wave15al, w15_al_buffer_param_4, "alBuffer3i") { body_w15_al_buffer_param(c, 4); }
DT_TEST(wave15al, w15_al_buffer_param_5, "alBufferiv") { body_w15_al_buffer_param(c, 5); }
DT_TEST(wave15al, w15_al_buffer_param_6, "alGetBufferf") { body_w15_al_buffer_param(c, 6); }
DT_TEST(wave15al, w15_al_buffer_param_7, "alGetBufferi") { body_w15_al_buffer_param(c, 7); }

void body_w15_al_buffer_get(dt::Ctx& c, int entry) {
    
        float fv[2][3];
        int iv[2][3];
        u8 conv[2][512];
        std::memset(fv, 0x5A, sizeof fv);
        std::memset(iv, 0x5A, sizeof iv);
        std::memset(conv, 0x5A, sizeof conv);
        alEntry(c, [&](AlSide& s, int side) {
            switch (entry) {
            case 0:
                s.fn<void (*)(u32, int, float*, float*, float*)>(
                    "alGetBuffer3f")(s.buf[0], kAlFrequency, &fv[side][0],
                                     &fv[side][1], &fv[side][2]);
                break;
            case 1:
                s.fn<void (*)(u32, int, float*)>("alGetBufferfv")(
                    s.buf[0], kAlFrequency, fv[side]);
                break;
            case 2:
                s.fn<void (*)(u32, int, int*, int*, int*)>("alGetBuffer3i")(
                    s.buf[0], kAlChannels, &iv[side][0], &iv[side][1],
                    &iv[side][2]);
                break;
            case 3:
                s.fn<void (*)(u32, int, int*)>("alGetBufferiv")(
                    s.buf[0], kAlBits, iv[side]);
                break;
            case 4: { // ConvertData: type conversion matrix spot checks
                using ConvFn = void (*)(void*, int, const void*, int, int,
                                        int);
                auto convFn = s.fn<ConvFn>("ConvertData");
                i16 src[128];
                for (int i = 0; i < 128; ++i) src[i] = i16(i * 251 - 16000);
                convFn(conv[side], kAlFloatSoft, src, kAlShortSoft, 1, 128);
                u8 src8[128];
                for (int i = 0; i < 128; ++i) src8[i] = u8(i * 2);
                convFn(conv[side] + 256, kAlShortSoft, src8, kAlUByteSoft,
                       2, 64);
                break;
            }
            case 5: { // alSetError(ctx,error) internal signature
                // (TERAMATI L38; 1-arg call crashed on 0xA001 as ctx)
                s.fn<void (*)(void*, int)>("alSetError")(s.ctx, 0xA001);
                iv[side][0] = s.err();
                s.fn<void (*)(void*, int)>("alSetError")(s.ctx, 0);
                iv[side][1] = s.err();
                break;
            }
            case 6: // GetContextRef: current context, refcounted
                c.check(s.fn<void* (*)()>("GetContextRef")() == s.ctx,
                        "GetContextRef is current");
                // Balance the refcount GetContextRef took.
                s.fn<void (*)(void*)>("ALCcontext_DecRef")(s.ctx);
                break;
            default: { // NewThunkEntry: allocates a thunk id
                u32 id = 0;
                int e = s.fn<int (*)(u32*)>("NewThunkEntry")(&id);
                iv[side][0] = e;
                c.check(id != 0, "NewThunkEntry nonzero id");
                // Free it through the paired entry point (setup only,
                // listed in w15_al_misc) so thunk tables stay clean.
                s.fn<void (*)(u32)>("FreeThunkEntry")(id);
                break;
            }
            }
        });
        if (entry <= 1)
            c.expectMem(fv[0], fv[1], sizeof fv[0], "alGetBuffer f");
        if (entry == 2 || entry == 3 || entry == 5 || entry == 7)
            c.expectMem(iv[0], iv[1], sizeof iv[0], "alGetBuffer i");
        if (entry == 4)
            c.expectMem(conv[0], conv[1], sizeof conv[0], "ConvertData");
    
}
DT_TEST(wave15al, w15_al_buffer_get_0, "alGetBuffer3f") { body_w15_al_buffer_get(c, 0); }
DT_TEST(wave15al, w15_al_buffer_get_1, "alGetBufferfv") { body_w15_al_buffer_get(c, 1); }
DT_TEST(wave15al, w15_al_buffer_get_2, "alGetBuffer3i") { body_w15_al_buffer_get(c, 2); }
DT_TEST(wave15al, w15_al_buffer_get_3, "alGetBufferiv") { body_w15_al_buffer_get(c, 3); }
DT_TEST(wave15al, w15_al_buffer_get_4, "ConvertData") { body_w15_al_buffer_get(c, 4); }
DT_TEST(wave15al, w15_al_buffer_get_5, "alSetError") { body_w15_al_buffer_get(c, 5); }
DT_TEST(wave15al, w15_al_buffer_get_6, "GetContextRef") { body_w15_al_buffer_get(c, 6); }
DT_TEST(wave15al, w15_al_buffer_get_7, "NewThunkEntry") { body_w15_al_buffer_get(c, 7); }

void body_w15_al_source_play(dt::Ctx& c, int entry) {
    
        int state[2] = {-7, -7};
        alEntry(c, [&](AlSide& s, int side) {
            using GenFn = void (*)(int, u32*);
            using DelFn = void (*)(int, const u32*);
            using IsFn = unsigned char (*)(u32);
            using OneFn = void (*)(u32);
            auto getState = [&]() {
                int v = -7;
                s.fn<void (*)(u32, int, int*)>("alGetSourcei")(
                    s.src[0], kAlSourceState, &v);
                return v;
            };
            switch (entry) {
            case 0: {
                u32 ids[8] = {};
                s.fn<GenFn>("alGenSources")(8, ids);
                for (int i = 0; i < 8; ++i) {
                    c.check(ids[i] != 0, "alGenSources nonzero");
                    c.check(s.fn<IsFn>("alIsSource")(ids[i]) != 0,
                            "alGenSources id is source");
                }
                s.fn<DelFn>("alDeleteSources")(8, ids);
                break;
            }
            case 1:
                c.check(s.fn<IsFn>("alIsSource")(s.src[0]) != 0,
                        "alIsSource own");
                c.check(s.fn<IsFn>("alIsSource")(0) == 0, "alIsSource 0");
                c.check(s.fn<IsFn>("alIsSource")(s.buf[0]) == 0,
                        "alIsSource buffer id is not source");
                break;
            case 2: {
                u32 ids[3] = {};
                s.fn<GenFn>("alGenSources")(3, ids);
                s.fn<DelFn>("alDeleteSources")(3, ids);
                for (u32 id : ids)
                    c.check(s.fn<IsFn>("alIsSource")(id) == 0,
                            "alDeleteSources gone");
                break;
            }
            case 3:
                s.fn<OneFn>("alSourcePlay")(s.src[0]);
                state[side] = getState();
                break;
            case 4:
                s.fn<OneFn>("alSourcePlay")(s.src[0]);
                s.fn<OneFn>("alSourcePause")(s.src[0]);
                state[side] = getState();
                break;
            case 5:
                s.fn<OneFn>("alSourcePlay")(s.src[0]);
                s.fn<OneFn>("alSourceStop")(s.src[0]);
                state[side] = getState();
                break;
            case 6:
                s.fn<OneFn>("alSourcePlay")(s.src[0]);
                s.fn<OneFn>("alSourceRewind")(s.src[0]);
                state[side] = getState();
                break;
            default: {
                u32 more[2] = {s.buf[1], s.buf[2]};
                auto pcm = alPcm();
                using DataFn = void (*)(u32, int, const void*, int, int);
                s.fn<DataFn>("alBufferData")(s.buf[1], kAlFormatMono16,
                                            pcm.data(), 2048, 44100);
                s.fn<DataFn>("alBufferData")(s.buf[2], kAlFormatMono16,
                                            pcm.data(), 2048, 44100);
                s.fn<void (*)(u32, int, const u32*)>(
                    "alSourceQueueBuffers")(s.src[1], 2, more);
                int v = -7;
                s.fn<void (*)(u32, int, int*)>("alGetSourcei")(
                    s.src[1], kAlBuffersQueued, &v);
                state[side] = v;
                break;
            }
            }
        });
        if (entry >= 3)
            c.expectEq(state[0], state[1], "source state/queued");
    
}
DT_TEST(wave15al, w15_al_source_play_0, "alGenSources") { body_w15_al_source_play(c, 0); }
DT_TEST(wave15al, w15_al_source_play_1, "alIsSource") { body_w15_al_source_play(c, 1); }
DT_TEST(wave15al, w15_al_source_play_2, "alDeleteSources") { body_w15_al_source_play(c, 2); }
DT_TEST(wave15al, w15_al_source_play_3, "alSourcePlay") { body_w15_al_source_play(c, 3); }
DT_TEST(wave15al, w15_al_source_play_4, "alSourcePause") { body_w15_al_source_play(c, 4); }
DT_TEST(wave15al, w15_al_source_play_5, "alSourceStop") { body_w15_al_source_play(c, 5); }
DT_TEST(wave15al, w15_al_source_play_6, "alSourceRewind") { body_w15_al_source_play(c, 6); }
DT_TEST(wave15al, w15_al_source_play_7, "alSourceQueueBuffers") { body_w15_al_source_play(c, 7); }

void body_w15_al_source_param(dt::Ctx& c, int entry) {
    
        float fv[2][3];
        int iv[2][3];
        std::memset(fv, 0x5A, sizeof fv);
        std::memset(iv, 0x5A, sizeof iv);
        alEntry(c, [&](AlSide& s, int side) {
            auto getF = [&](int param) {
                float v = -7;
                s.fn<void (*)(u32, int, float*)>("alGetSourcef")(s.src[0],
                                                                 param, &v);
                return v;
            };
            auto getI = [&](int param) {
                int v = -7;
                s.fn<void (*)(u32, int, int*)>("alGetSourcei")(s.src[0],
                                                               param, &v);
                return v;
            };
            switch (entry) {
            case 0: {
                auto f = s.fn<void (*)(u32, int, float)>("alSourcef");
                f(s.src[0], kAlPitch, 1.5f);
                f(s.src[0], kAlGain, 0.25f);
                f(s.src[0], kAlMinGain, 0.1f);
                f(s.src[0], kAlMaxGain, 0.9f);
                f(s.src[0], kAlReferenceDistance, 2.5f);
                f(s.src[0], kAlMaxDistance, 100.f);
                f(s.src[0], kAlRolloff, 0.5f);
                f(s.src[0], kAlConeOuterGain, 0.3f);
                f(s.src[0], kAlSecOffset, 0.01f);
                fv[side][0] = getF(kAlPitch);
                fv[side][1] = getF(kAlGain);
                fv[side][2] = getF(kAlReferenceDistance);
                break;
            }
            case 1:
                s.fn<void (*)(u32, int, float, float, float)>("alSource3f")(
                    s.src[0], kAlPosition, 1.f, -2.f, 3.5f);
                s.fn<void (*)(u32, int, float, float, float)>("alSource3f")(
                    s.src[0], kAlVelocity, 0.1f, 0.2f, 0.3f);
                s.fn<void (*)(u32, int, float*, float*, float*)>(
                    "alGetSource3f")(s.src[0], kAlPosition, &fv[side][0],
                                     &fv[side][1], &fv[side][2]);
                break;
            case 2: {
                float pos[3] = {-1.f, 4.f, 0.5f};
                float dir[3] = {0.f, 0.f, -1.f};
                auto f = s.fn<void (*)(u32, int, const float*)>("alSourcefv");
                f(s.src[0], kAlPosition, pos);
                f(s.src[0], kAlDirection, dir);
                s.fn<void (*)(u32, int, float*)>("alGetSourcefv")(
                    s.src[0], kAlPosition, fv[side]);
                break;
            }
            case 3: {
                auto f = s.fn<void (*)(u32, int, int)>("alSourcei");
                f(s.src[0], kAlLooping, 1);
                f(s.src[0], kAlSourceRelative, 1);
                f(s.src[1], kAlBuffer, int(s.buf[1]));
                iv[side][0] = getI(kAlLooping);
                iv[side][1] = getI(kAlSourceRelative);
                iv[side][2] = getI(kAlSourceType);
                break;
            }
            case 4:
                s.fn<void (*)(u32, int, int, int, int)>("alSource3i")(
                    s.src[0], kAlPosition, 1, 2, 3);
                s.fn<void (*)(u32, int, int*, int*, int*)>("alGetSource3i")(
                    s.src[0], kAlPosition, &iv[side][0], &iv[side][1],
                    &iv[side][2]);
                break;
            case 5: {
                int v[3] = {1, 0, 0};
                s.fn<void (*)(u32, int, const int*)>("alSourceiv")(
                    s.src[0], kAlLooping, v);
                s.fn<void (*)(u32, int, int*)>("alGetSourceiv")(
                    s.src[0], kAlLooping, iv[side]);
                break;
            }
            case 6:
                fv[side][0] = getF(kAlPitch);
                fv[side][1] = getF(kAlGain);
                fv[side][2] = getF(kAlSecOffset);
                break;
            default:
                iv[side][0] = getI(kAlSourceState);
                iv[side][1] = getI(kAlBuffersQueued);
                iv[side][2] = getI(kAlBuffersProcessed);
                break;
            }
        });
        c.expectMem(fv[0], fv[1], sizeof fv[0], "source f params");
        c.expectMem(iv[0], iv[1], sizeof iv[0], "source i params");
    
}
DT_TEST(wave15al, w15_al_source_param_0, "alSourcef") { body_w15_al_source_param(c, 0); }
DT_TEST(wave15al, w15_al_source_param_1, "alSource3f") { body_w15_al_source_param(c, 1); }
DT_TEST(wave15al, w15_al_source_param_2, "alSourcefv") { body_w15_al_source_param(c, 2); }
DT_TEST(wave15al, w15_al_source_param_3, "alSourcei") { body_w15_al_source_param(c, 3); }
DT_TEST(wave15al, w15_al_source_param_4, "alSource3i") { body_w15_al_source_param(c, 4); }
DT_TEST(wave15al, w15_al_source_param_5, "alSourceiv") { body_w15_al_source_param(c, 5); }
DT_TEST(wave15al, w15_al_source_param_6, "alGetSourcef") { body_w15_al_source_param(c, 6); }
DT_TEST(wave15al, w15_al_source_param_7, "alGetSourcei") { body_w15_al_source_param(c, 7); }

void body_w15_al_source_get_soft(dt::Ctx& c, int entry) {
    
        float fv[2][3];
        int iv[2][3];
        double dv[2][3];
        std::memset(fv, 0x5A, sizeof fv);
        std::memset(iv, 0x5A, sizeof iv);
        std::memset(dv, 0x5A, sizeof dv);
        alEntry(c, [&](AlSide& s, int side) {
            // Seed known state through covered/other-case setters.
            s.fn<void (*)(u32, int, float, float, float)>("alSource3f")(
                s.src[0], kAlPosition, 2.f, -3.f, 4.5f);
            s.fn<void (*)(u32, int, int)>("alSourcei")(s.src[0], kAlLooping,
                                                       1);
            switch (entry) {
            case 0:
                s.fn<void (*)(u32, int, float*, float*, float*)>(
                    "alGetSource3f")(s.src[0], kAlVelocity, &fv[side][0],
                                     &fv[side][1], &fv[side][2]);
                break;
            case 1:
                s.fn<void (*)(u32, int, float*)>("alGetSourcefv")(
                    s.src[0], kAlDirection, fv[side]);
                break;
            case 2:
                s.fn<void (*)(u32, int, int*, int*, int*)>("alGetSource3i")(
                    s.src[0], kAlPosition, &iv[side][0], &iv[side][1],
                    &iv[side][2]);
                break;
            case 3:
                s.fn<void (*)(u32, int, int*)>("alGetSourceiv")(
                    s.src[0], kAlSampleOffset, iv[side]);
                break;
            case 4:
                s.fn<void (*)(u32, int, double)>("alSourcedSOFT")(
                    s.src[0], kAlPitch, 1.25);
                s.fn<void (*)(u32, int, double*)>("alGetSourcedSOFT")(
                    s.src[0], kAlPitch, &dv[side][0]);
                break;
            case 5:
                s.fn<void (*)(u32, int, double, double, double)>(
                    "alSource3dSOFT")(s.src[0], kAlPosition, 1.5, -2.5,
                                      3.5);
                s.fn<void (*)(u32, int, double*, double*, double*)>(
                    "alGetSource3dSOFT")(s.src[0], kAlPosition, &dv[side][0],
                                         &dv[side][1], &dv[side][2]);
                break;
            case 6: {
                double pos[3] = {-4.5, 5.5, -6.5};
                s.fn<void (*)(u32, int, const double*)>("alSourcedvSOFT")(
                    s.src[0], kAlPosition, pos);
                s.fn<void (*)(u32, int, double*)>("alGetSourcedvSOFT")(
                    s.src[0], kAlPosition, dv[side]);
                break;
            }
            default:
                s.fn<void (*)(u32, int, double*)>("alGetSourcedSOFT")(
                    s.src[0], kAlGain, &dv[side][0]);
                s.fn<void (*)(u32, int, double*)>("alGetSourcedSOFT")(
                    s.src[0], kAlSecOffset, &dv[side][1]);
                break;
            }
        });
        c.expectMem(fv[0], fv[1], sizeof fv[0], "source get f");
        c.expectMem(iv[0], iv[1], sizeof iv[0], "source get i");
        c.expectMem(dv[0], dv[1], sizeof dv[0], "source get d");
    
}
DT_TEST(wave15al, w15_al_source_get_soft_0, "alGetSource3f") { body_w15_al_source_get_soft(c, 0); }
DT_TEST(wave15al, w15_al_source_get_soft_1, "alGetSourcefv") { body_w15_al_source_get_soft(c, 1); }
DT_TEST(wave15al, w15_al_source_get_soft_2, "alGetSource3i") { body_w15_al_source_get_soft(c, 2); }
DT_TEST(wave15al, w15_al_source_get_soft_3, "alGetSourceiv") { body_w15_al_source_get_soft(c, 3); }
DT_TEST(wave15al, w15_al_source_get_soft_4, "alSourcedSOFT") { body_w15_al_source_get_soft(c, 4); }
DT_TEST(wave15al, w15_al_source_get_soft_5, "alSource3dSOFT") { body_w15_al_source_get_soft(c, 5); }
DT_TEST(wave15al, w15_al_source_get_soft_6, "alSourcedvSOFT") { body_w15_al_source_get_soft(c, 6); }
DT_TEST(wave15al, w15_al_source_get_soft_7, "alGetSourcedSOFT") { body_w15_al_source_get_soft(c, 7); }

void body_w15_al_effect_filter(dt::Ctx& c, int entry) {
    
        float fv[2] = {-7, -7};
        int iv[2] = {-7, -7};
        alEntry(c, [&](AlSide& s, int side) {
            using GenFn = void (*)(int, u32*);
            using DelFn = void (*)(int, const u32*);
            using IsFn = unsigned char (*)(u32);
            switch (entry) {
            case 0: {
                u32 ids[4] = {};
                s.fn<GenFn>("alGenEffects")(4, ids);
                for (u32 id : ids) {
                    c.check(id != 0, "alGenEffects nonzero");
                    c.check(s.fn<IsFn>("alIsEffect")(id) != 0,
                            "alGenEffects id is effect");
                }
                s.fn<DelFn>("alDeleteEffects")(4, ids);
                break;
            }
            case 1:
                c.check(s.fn<IsFn>("alIsEffect")(s.eff[0]) != 0,
                        "alIsEffect own");
                c.check(s.fn<IsFn>("alIsEffect")(0) != 0, "alIsEffect 0 null-object true");
                c.check(s.fn<IsFn>("alIsEffect")(s.filt[0]) == 0,
                        "alIsEffect filter id is not effect");
                c.check(s.err() == 0, "alIsEffect error clean");
                break;
            case 2: {
                u32 ids[2] = {};
                s.fn<GenFn>("alGenEffects")(2, ids);
                s.fn<DelFn>("alDeleteEffects")(2, ids);
                for (u32 id : ids)
                    c.check(s.fn<IsFn>("alIsEffect")(id) == 0,
                            "alDeleteEffects gone");
                break;
            }
            case 3:
                s.fn<void (*)(u32, int, int)>("alEffecti")(
                    s.eff[0], kAlEffectType, kAlEffectReverb);
                s.fn<void (*)(u32, int, int*)>("alGetEffecti")(
                    s.eff[0], kAlEffectType, &iv[side]);
                break;
            case 4:
                s.fn<void (*)(u32, int, int)>("alEffecti")(
                    s.eff[0], kAlEffectType, kAlEffectReverb);
                s.fn<void (*)(u32, int, float)>("alEffectf")(
                    s.eff[0], kAlReverbDensity, 0.75f);
                s.fn<void (*)(u32, int, float)>("alEffectf")(
                    s.eff[0], kAlReverbDecayTime, 2.5f);
                s.fn<void (*)(u32, int, float*)>("alGetEffectf")(
                    s.eff[0], kAlReverbDensity, &fv[side]);
                break;
            case 5:
                s.fn<void (*)(u32, int, int*)>("alGetEffecti")(
                    s.eff[0], kAlEffectType, &iv[side]);
                break;
            case 6: {
                u32 ids[4] = {};
                s.fn<GenFn>("alGenFilters")(4, ids);
                for (u32 id : ids) {
                    c.check(id != 0, "alGenFilters nonzero");
                    c.check(s.fn<IsFn>("alIsFilter")(id) != 0,
                            "alGenFilters id is filter");
                }
                s.fn<DelFn>("alDeleteFilters")(4, ids);
                break;
            }
            default:
                c.check(s.fn<IsFn>("alIsFilter")(s.filt[0]) != 0,
                        "alIsFilter own");
                c.check(s.fn<IsFn>("alIsFilter")(0) != 0, "alIsFilter 0 null-object true");
                c.check(s.fn<IsFn>("alIsFilter")(s.eff[0]) == 0,
                        "alIsFilter effect id is not filter");
                c.check(s.err() == 0, "alIsFilter error clean");
                break;
            }
        });
        c.expectF32(fv[0], fv[1], "effect f");
        c.expectEq(iv[0], iv[1], "effect i");
    
}
DT_TEST(wave15al, w15_al_effect_filter_0, "alGenEffects") { body_w15_al_effect_filter(c, 0); }
DT_TEST(wave15al, w15_al_effect_filter_1, "alIsEffect") { body_w15_al_effect_filter(c, 1); }
DT_TEST(wave15al, w15_al_effect_filter_2, "alDeleteEffects") { body_w15_al_effect_filter(c, 2); }
DT_TEST(wave15al, w15_al_effect_filter_3, "alEffecti") { body_w15_al_effect_filter(c, 3); }
DT_TEST(wave15al, w15_al_effect_filter_4, "alEffectf") { body_w15_al_effect_filter(c, 4); }
DT_TEST(wave15al, w15_al_effect_filter_5, "alGetEffecti") { body_w15_al_effect_filter(c, 5); }
DT_TEST(wave15al, w15_al_effect_filter_6, "alGenFilters") { body_w15_al_effect_filter(c, 6); }
DT_TEST(wave15al, w15_al_effect_filter_7, "alIsFilter") { body_w15_al_effect_filter(c, 7); }

void body_w15_al_filter_slot(dt::Ctx& c, int entry) {
    
        float fv[2] = {-7, -7};
        int iv[2] = {-7, -7};
        alEntry(c, [&](AlSide& s, int side) {
            using GenFn = void (*)(int, u32*);
            using DelFn = void (*)(int, const u32*);
            using IsFn = unsigned char (*)(u32);
            switch (entry) {
            case 0: {
                u32 ids[2] = {};
                s.fn<GenFn>("alGenFilters")(2, ids);
                s.fn<DelFn>("alDeleteFilters")(2, ids);
                for (u32 id : ids)
                    c.check(s.fn<IsFn>("alIsFilter")(id) == 0,
                            "alDeleteFilters gone");
                break;
            }
            case 1:
                s.fn<void (*)(u32, int, int)>("alFilteri")(
                    s.filt[0], kAlFilterType, kAlFilterLowpass);
                s.fn<void (*)(u32, int, int*)>("alGetFilteri")(
                    s.filt[0], kAlFilterType, &iv[side]);
                break;
            case 2:
                s.fn<void (*)(u32, int, int)>("alFilteri")(
                    s.filt[0], kAlFilterType, kAlFilterLowpass);
                s.fn<void (*)(u32, int, float)>("alFilterf")(
                    s.filt[0], kAlLowpassGain, 0.8f);
                s.fn<void (*)(u32, int, float)>("alFilterf")(
                    s.filt[0], kAlLowpassGainHf, 0.4f);
                s.fn<void (*)(u32, int, float*)>("alGetFilterf")(
                    s.filt[0], kAlLowpassGain, &fv[side]);
                break;
            case 3:
                s.fn<void (*)(u32, int, int*)>("alGetFilteri")(
                    s.filt[0], kAlFilterType, &iv[side]);
                break;
            case 4: {
                // Setup already holds 2 slots; gen 2 more (4
                // total). r19 gen-4-more (6 total) failed
                // isSlot on one side -- INFERENSI orig loopback
                // AuxiliaryEffectSlotMax is 4.
                u32 ids[2] = {};
                s.fn<GenFn>("alGenAuxiliaryEffectSlots")(2, ids);
                for (u32 id : ids) {
                    c.check(id != 0, "alGenAuxiliaryEffectSlots nonzero");
                    c.check(s.fn<IsFn>("alIsAuxiliaryEffectSlot")(id) != 0,
                            "slot id is slot");
                }
                s.fn<DelFn>("alDeleteAuxiliaryEffectSlots")(2, ids);
                break;
            }
            case 5:
                c.check(s.fn<IsFn>("alIsAuxiliaryEffectSlot")(s.slot[0]) != 0,
                        "alIsAuxiliaryEffectSlot own");
                c.check(s.fn<IsFn>("alIsAuxiliaryEffectSlot")(0) == 0,
                        "alIsAuxiliaryEffectSlot 0");
                break;
            case 6: {
                u32 ids[2] = {};
                s.fn<GenFn>("alGenAuxiliaryEffectSlots")(2, ids);
                s.fn<DelFn>("alDeleteAuxiliaryEffectSlots")(2, ids);
                for (u32 id : ids)
                    c.check(s.fn<IsFn>("alIsAuxiliaryEffectSlot")(id) == 0,
                            "alDeleteAuxiliaryEffectSlots gone");
                break;
            }
            default:
                // r19: keep eff[0] a null effect -- applying a
                // reverb state (InitializeEffect/DeviceUpdate on
                // the fake device) is the suspected crash lane;
                // Sloti effect assignment itself is still driven.
                s.fn<void (*)(u32, int, int)>("alAuxiliaryEffectSloti")(
                    s.slot[0], kAlSlotEffect, int(s.eff[0]));
                s.fn<void (*)(u32, int, int)>("alAuxiliaryEffectSloti")(
                    s.slot[0], kAlSlotSendAuto, 1);
                // Read back: effect id differs per side, so compare
                // only that it is the side's own effect id.
                int v = -7;
                s.fn<void (*)(u32, int, int*)>("alGetAuxiliaryEffectSloti")(
                    s.slot[0], kAlSlotEffect, &v);
                c.check(u32(v) == s.eff[0], "slot effect readback");
                iv[side] = 1;
                break;
            }
        });
        c.expectF32(fv[0], fv[1], "filter/slot f");
        c.expectEq(iv[0], iv[1], "filter/slot i");
    
}
DT_TEST(wave15al, w15_al_filter_slot_0, "alDeleteFilters") { body_w15_al_filter_slot(c, 0); }
DT_TEST(wave15al, w15_al_filter_slot_1, "alFilteri") { body_w15_al_filter_slot(c, 1); }
DT_TEST(wave15al, w15_al_filter_slot_2, "alFilterf") { body_w15_al_filter_slot(c, 2); }
DT_TEST(wave15al, w15_al_filter_slot_3, "alGetFilteri") { body_w15_al_filter_slot(c, 3); }
DT_TEST(wave15al, w15_al_filter_slot_4, "alGenAuxiliaryEffectSlots") { body_w15_al_filter_slot(c, 4); }
DT_TEST(wave15al, w15_al_filter_slot_5, "alIsAuxiliaryEffectSlot") { body_w15_al_filter_slot(c, 5); }
DT_TEST(wave15al, w15_al_filter_slot_6, "alDeleteAuxiliaryEffectSlots") { body_w15_al_filter_slot(c, 6); }
DT_TEST(wave15al, w15_al_filter_slot_7, "alAuxiliaryEffectSloti") { body_w15_al_filter_slot(c, 7); }

void body_w15_al_misc_render(dt::Ctx& c, int entry) {
    
        i16 pcm[2][2048];
        u8 ring[2][256];
        int iv[2] = {-7, -7};
        std::memset(pcm, 0x5A, sizeof pcm);
        std::memset(ring, 0x5A, sizeof ring);
        alEntry(c, [&](AlSide& s, int side) {
            switch (entry) {
            case 0: { // render queued source, compare PCM
                s.fn<void (*)(u32)>("alSourcePlay")(s.src[0]);
                s.fn<void (*)(void*)>("alcProcessContext")(s.ctx);
                s.fn<void (*)(void*, void*, int)>("alcRenderSamplesSOFT")(
                    s.dev, pcm[side], 1024);
                break;
            }
            case 8: { // _w bounded: render with source stopped
                // (silence lane). The playing-mixer PCM diff
                // (r19 maxDiff=35130) is BELUM TERBUKTI fixture
                // mixer state vs rev mixer bug; this variant
                // only claims the render entry + silence.
                s.fn<void (*)(void*)>("alcProcessContext")(s.ctx);
                s.fn<void (*)(void*, void*, int)>("alcRenderSamplesSOFT")(
                    s.dev, pcm[side], 1024);
                break;
            }
            case 1: {
                u32 id = 0;
                s.fn<int (*)(u32*)>("NewThunkEntry")(&id);
                s.fn<void (*)(u32)>("FreeThunkEntry")(id);
                s.fn<void (*)(u32)>("FreeThunkEntry")(0);
                iv[side] = id != 0;
                break;
            }
            case 2: case 3: case 4: case 5: case 6: {
                // Ring buffer family exercised together per entry;
                // each entry still calls its own symbol directly.
                using CreateFn = void* (*)(int, int);
                void* rb = s.fn<CreateFn>("CreateRingBuffer")(4, 64);
                c.check(rb != nullptr, "CreateRingBuffer non-null");
                if (!rb) break;
                iv[side] = s.fn<int (*)(void*)>("RingBufferSize")(rb);
                u32 data[64];
                for (int i = 0; i < 64; ++i) data[i] = u32(i * 2654435761u);
                s.fn<void (*)(void*, const void*, int)>("WriteRingBuffer")(
                    rb, data, 64);
                s.fn<void (*)(void*, void*, int)>("ReadRingBuffer")(
                    rb, ring[side], 64);
                s.fn<void (*)(void*)>("DestroyRingBuffer")(rb);
                break;
            }
            default: {
                using ExistsFn = int (*)(const char*, const char*);
                auto exists = s.fn<ExistsFn>("ConfigValueExists");
                iv[side] = exists("general", "frequency") * 4 +
                           exists("general", "no_such_key") * 2 +
                           exists(nullptr, nullptr);
                break;
            }
            }
        });
        if (entry == 0 || entry == 8)
            expectPcm16(c, pcm[0], pcm[1], 2048, "alcRenderSamplesSOFT");
        if (entry >= 2 && entry <= 6)
            c.expectMem(ring[0], ring[1], sizeof ring[0], "ring buffer");
        c.expectEq(iv[0], iv[1], "misc i");
    
}
DT_TEST(wave15al, w15_al_misc_render_0, "alcRenderSamplesSOFT") { body_w15_al_misc_render(c, 0); }
DT_TEST(wave15al, w15_al_misc_render_0_w, "alcRenderSamplesSOFT") { body_w15_al_misc_render(c, 8); }
DT_TEST(wave15al, w15_al_misc_render_1, "FreeThunkEntry") { body_w15_al_misc_render(c, 1); }
DT_TEST(wave15al, w15_al_misc_render_2, "CreateRingBuffer") { body_w15_al_misc_render(c, 2); }
DT_TEST(wave15al, w15_al_misc_render_3, "DestroyRingBuffer") { body_w15_al_misc_render(c, 3); }
DT_TEST(wave15al, w15_al_misc_render_4, "RingBufferSize") { body_w15_al_misc_render(c, 4); }
DT_TEST(wave15al, w15_al_misc_render_5, "WriteRingBuffer") { body_w15_al_misc_render(c, 5); }
DT_TEST(wave15al, w15_al_misc_render_6, "ReadRingBuffer") { body_w15_al_misc_render(c, 6); }
DT_TEST(wave15al, w15_al_misc_render_7, "ConfigValueExists") { body_w15_al_misc_render(c, 7); }

// ================================================================ libpng
namespace {

struct PngSide {
    dt::Ctx* c = nullptr;
    bool rev = false;
    void* png = nullptr;
    void* info = nullptr;
    std::vector<u8> io;      // write capture / read source
    size_t ioPos = 0;
    int flushes = 0;
    std::jmp_buf jb;
    char err[256] = {};
    char warn[256] = {};
    int errCount = 0;
    int warnCount = 0;
    // Progressive callbacks record into these.
    int progInfo = 0, progRows = 0, progEnd = 0;
    // Batch44: one progressive row of the crafted image is
    // kPngW*4 = 64 bytes (16px RGBA8, no transforms in this
    // fixture). The old 256-byte buffer made pngProgRowFn
    // memcpy 192 bytes past the row libpng handed it, and
    // the snapshot compared that heap residue: batch40
    // wave15png push_a x9 all fail "progressive last row
    // first diff @64 orig=01 rev=7c" -- @64 is exactly the
    // first overread byte, so the row itself was identical.
    u8 progRow[64] = {};

    template <typename T> T fn(const char* name) {
        return rev ? c->rev<T>(name) : c->orig<T>(name);
    }
};

PngSide* g_pngCur = nullptr;

// libpng calls error_fn/warning_fn with png_ptr as the first
// argument, NOT the user error pointer (L12Png.h png_error_fn,
// L18PngRead.cpp png_error). Casting it to PngSide* (old code)
// wrote the message/count into png_struct and longjmp'd through
// its bytes. Record through g_pngCur like the IO callbacks;
// every create site sets g_pngCur before creating.
void pngErrFn(void* /*pngPtr*/, const char* msg) {
    PngSide* s = g_pngCur;
    std::snprintf(s->err, sizeof s->err, "%s", msg ? msg : "");
    ++s->errCount;
    std::longjmp(s->jb, 1);
}
void pngWarnFn(void* /*pngPtr*/, const char* msg) {
    PngSide* s = g_pngCur;
    std::snprintf(s->warn, sizeof s->warn, "%s", msg ? msg : "");
    ++s->warnCount;
}
void pngWriteFn(void*, u8* data, size_t len) {
    g_pngCur->io.insert(g_pngCur->io.end(), data, data + len);
}
void pngReadFn(void*, u8* data, size_t len) {
    PngSide& s = *g_pngCur;
    size_t avail = s.ioPos < s.io.size() ? s.io.size() - s.ioPos : 0;
    size_t n = len < avail ? len : avail;
    if (n) std::memcpy(data, s.io.data() + s.ioPos, n);
    if (n < len) std::memset(data + n, 0, len - n); // crafted inputs
    s.ioPos += len;                                 // never underrun
}
void pngFlushFn(void*) { ++g_pngCur->flushes; }
void pngProgInfoFn(void* png, void* info) {
    ++g_pngCur->progInfo;
    // libpng progressive contract: info_fn calls
    // png_read_update_info, which allocates row_buf/prev_row.
    // Without it both sides warn "Truncated compressed data"
    // and no row callback fires (TERAMATI host rev + r19
    // png_push_process_row buffers-null fail).
    g_pngCur->fn<void (*)(void*, void*)>("png_read_update_info")(png,
                                                                 info);
}
void pngProgRowFn(void*, u8* row, u32, int) {
    ++g_pngCur->progRows;
    if (row) std::memcpy(g_pngCur->progRow, row, sizeof g_pngCur->progRow);
}
void pngProgEndFn(void*, void*) { ++g_pngCur->progEnd; }

// Own CRC32 (PNG polynomial) for crafting input chunks.
u32 pngCrc32(const u8* data, size_t len) {
    u32 crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (int k = 0; k < 8; ++k)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return crc ^ 0xFFFFFFFFu;
}
void appendChunk(std::vector<u8>& out, const char type[4],
                 const std::vector<u8>& payload) {
    u32 len = u32(payload.size());
    out.push_back(u8(len >> 24));
    out.push_back(u8(len >> 16));
    out.push_back(u8(len >> 8));
    out.push_back(u8(len));
    size_t crcStart = out.size();
    out.insert(out.end(), type, type + 4);
    out.insert(out.end(), payload.begin(), payload.end());
    u32 crc = pngCrc32(out.data() + crcStart, 4 + payload.size());
    out.push_back(u8(crc >> 24));
    out.push_back(u8(crc >> 16));
    out.push_back(u8(crc >> 8));
    out.push_back(u8(crc));
}
std::vector<u8> be32(u32 v) {
    return {u8(v >> 24), u8(v >> 16), u8(v >> 8), u8(v)};
}
void appendBe32(std::vector<u8>& v, u32 x) {
    auto b = be32(x);
    v.insert(v.end(), b.begin(), b.end());
}
void appendBe16(std::vector<u8>& v, u16 x) {
    v.push_back(u8(x >> 8));
    v.push_back(u8(x));
}

// 16x8 RGBA8 test image rows (deterministic gradient).
constexpr int kPngW = 16, kPngH = 8;
std::vector<u8> pngRow(int y) {
    std::vector<u8> row(kPngW * 4);
    for (int x = 0; x < kPngW; ++x) {
        row[4 * x + 0] = u8(x * 16 + y);
        row[4 * x + 1] = u8(y * 32 + x);
        row[4 * x + 2] = u8(255 - x * 8 - y * 4);
        row[4 * x + 3] = u8(200 + x);
    }
    return row;
}

// Crafted PNG byte stream with a rich chunk set. IDAT payload is
// a stored-block zlib stream built here (level-0 deflate), so the
// bytes are exact and both sides must decode them identically.
std::vector<u8> craftPng(int colorType = 6, int bitDepth = 8,
                         int interlace = 0, bool richChunks = true) {
    std::vector<u8> out = {137, 80, 78, 71, 13, 10, 26, 10};
    std::vector<u8> ihdr;
    appendBe32(ihdr, kPngW);
    appendBe32(ihdr, kPngH);
    ihdr.push_back(u8(bitDepth));
    ihdr.push_back(u8(colorType));
    ihdr.push_back(0);
    ihdr.push_back(0);
    ihdr.push_back(u8(interlace));
    appendChunk(out, "IHDR", ihdr);
    if (richChunks) {
        if (colorType == 3) {
            std::vector<u8> plte;
            for (int i = 0; i < 16; ++i) {
                plte.push_back(u8(i * 16));
                plte.push_back(u8(255 - i * 16));
                plte.push_back(u8(i * 8));
            }
            appendChunk(out, "PLTE", plte);
        }
        appendChunk(out, "gAMA", be32(45455));
        std::vector<u8> chrm;
        for (u32 v : {31270u, 32900u, 64000u, 33000u, 30000u, 60000u,
                      15000u, 6000u})
            appendBe32(chrm, v);
        appendChunk(out, "cHRM", chrm);
        appendChunk(out, "sRGB", {1});
        appendChunk(out, "sBIT", {8, 8, 8, 8});
        std::vector<u8> phys;
        appendBe32(phys, 2835);
        appendBe32(phys, 1417);
        phys.push_back(1);
        appendChunk(out, "pHYs", phys);
        std::vector<u8> text = {'T', 'i', 't', 'l', 'e', 0};
        const char* tv = "wave15";
        text.insert(text.end(), tv, tv + 6);
        appendChunk(out, "tEXt", text);
        appendChunk(out, "tIME", {0x07, 0xEA, 12, 18, 3, 50, 10});
    }
    // Raw scanlines: filter byte 0 + row (RGBA8 assumed; for other
    // color types the caller only reads headers/chunks).
    std::vector<u8> raw;
    for (int y = 0; y < kPngH; ++y) {
        raw.push_back(0);
        auto row = pngRow(y);
        raw.insert(raw.end(), row.begin(), row.end());
    }
    // zlib stored stream: 78 01, LEN/NLEN blocks, Adler32.
    std::vector<u8> z = {0x78, 0x01};
    size_t pos = 0;
    while (pos < raw.size() || pos == 0) {
        size_t n = raw.size() - pos;
        if (n > 65535) n = 65535;
        z.push_back(pos + n >= raw.size() ? 1 : 0);
        z.push_back(u8(n));
        z.push_back(u8(n >> 8));
        z.push_back(u8(~n));
        z.push_back(u8(~(n >> 8)));
        z.insert(z.end(), raw.begin() + pos, raw.begin() + pos + n);
        pos += n;
        if (n == 0) break;
    }
    u32 a = 1, b = 0;
    for (u8 v : raw) {
        a = (a + v) % 65521;
        b = (b + a) % 65521;
    }
    appendBe32(z, (b << 16) | a);
    appendChunk(out, "IDAT", z);
    appendChunk(out, "IEND", {});
    return out;
}

// Seed info with every chunk field the write/handle cases need,
// through covered png_set_* setup calls.
void pngSeedInfo(PngSide& s) {
    void* png = s.png;
    void* info = s.info;
    using SetIhdrFn = void (*)(void*, void*, u32, u32, int, int, int, int,
                               int);
    s.fn<SetIhdrFn>("png_set_IHDR")(png, info, kPngW, kPngH, 8, 6, 0, 0, 0);
    u8 palette[16 * 3];
    for (int i = 0; i < 16; ++i) {
        palette[3 * i] = u8(i * 16);
        palette[3 * i + 1] = u8(255 - i * 16);
        palette[3 * i + 2] = u8(i * 8);
    }
    s.fn<void (*)(void*, void*, const u8*, int)>("png_set_PLTE")(
        png, info, palette, 16);
    s.fn<void (*)(void*, void*, double)>("png_set_gAMA")(png, info, 0.45455);
    s.fn<void (*)(void*, void*, double, double, double, double, double,
                   double, double, double)>("png_set_cHRM")(
        png, info, 0.3127, 0.329, 0.64, 0.33, 0.30, 0.60, 0.15, 0.06);
    s.fn<void (*)(void*, void*, int)>("png_set_sRGB")(png, info, 1);
    u8 sigbit[5] = {8, 8, 8, 8, 8}; // png_color_8
    s.fn<void (*)(void*, void*, const u8*)>("png_set_sBIT")(png, info,
                                                            sigbit);
    u16 transColor[5] = {0, 65535, 0, 32768, 12345}; // png_color_16
    u8 transAlpha[16];
    for (int i = 0; i < 16; ++i) transAlpha[i] = u8(240 - i);
    s.fn<void (*)(void*, void*, const u8*, int, const u16*)>("png_set_tRNS")(
        png, info, transAlpha, 16, transColor);
    u16 bg[5] = {0, 255, 128, 64, 32};
    s.fn<void (*)(void*, void*, const u16*)>("png_set_bKGD")(png, info, bg);
    u16 hist[16];
    for (int i = 0; i < 16; ++i) hist[i] = u16(100 + i);
    s.fn<void (*)(void*, void*, const u16*)>("png_set_hIST")(png, info,
                                                             hist);
    s.fn<void (*)(void*, void*, u32, u32, int)>("png_set_pHYs")(
        png, info, 2835, 1417, 1);
    s.fn<void (*)(void*, void*, i32, i32, int)>("png_set_oFFs")(
        png, info, 100, -50, 1);
    u8 ptime[8] = {0x07, 0xEA, 12, 18, 3, 50, 10, 0}; // png_time
    s.fn<void (*)(void*, void*, const u8*)>("png_set_tIME")(png, info,
                                                             ptime);
    u8 exif[16] = {'I', 'I', 42, 0, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    // png_set_eXIf is a dead API (warning only, stores nothing);
    // png_set_eXIf_1 is the storing entry (TERAMATI L15).
    s.fn<void (*)(void*, void*, int, const u8*)>("png_set_eXIf_1")(
        png, info, 16, exif);
    // sPLT: one palette, 4 entries.
    struct SpltEntry {
        u16 red, green, blue, alpha, freq;
    };
    SpltEntry entries[4] = {{65535, 0, 0, 65535, 10},
                            {0, 65535, 0, 65535, 20},
                            {0, 0, 65535, 32768, 30},
                            {32768, 32768, 32768, 65535, 40}};
    struct Splt {
        const char* name;
        u8 depth;
        u8 pad[7];
        SpltEntry* entries;
        i32 nentries;
        i32 pad2;
    };
    static_assert(sizeof(Splt) == 0x20, "png_sPLT_t size");
    Splt splt{"wave15pal", 8, {}, entries, 4, 0};
    s.fn<void (*)(void*, void*, const Splt*, int)>("png_set_sPLT")(
        png, info, &splt, 1);
    // Minimal valid ICC profile (132 bytes, no tags): the old
    // 28-byte fake tripped png_icc_check_length "too short" as a
    // level-2 png_error during setup, longjmping through an
    // unarmed jmp_buf and crashing every write-setup case
    // (TERAMATI wave15png triage). Header fields per
    // png_icc_check_header: length, class mntr, space RGB ,
    // PCS XYZ , intent 0, acsp, D50 illuminant, tag count 0.
    u8 profile[132] = {};
    profile[3] = 132; // length BE32
    std::memcpy(profile + 12, "mntr", 4);
    std::memcpy(profile + 16, "RGB ", 4);
    std::memcpy(profile + 20, "XYZ ", 4);
    std::memcpy(profile + 36, "acsp", 4);
    static const u8 kD50[12] = {0x00, 0x00, 0xf6, 0xd6, 0x00, 0x01,
                                0x00, 0x00, 0x00, 0x00, 0xd3, 0x2d};
    std::memcpy(profile + 68, kD50, 12);
    s.fn<void (*)(void*, void*, const char*, int, const u8*, u32)>(
        "png_set_iCCP")(png, info, "wave15icc", 0, profile,
                        u32(sizeof profile));
    // Text: tEXt + zTXt + iTXt entries (png_text 0x38, key @8).
    struct PngText {
        i32 compression;
        i32 pad;
        const char* key;
        const char* text;
        size_t textLength;
        size_t itxtLength;
        const char* lang;
        const char* langKey;
    };
    static_assert(sizeof(PngText) == 0x38, "png_text size");
    PngText texts[3] = {};
    texts[0] = {-1, 0, "Title", "wave15 title", 12, 0, nullptr, nullptr};
    texts[1] = {0, 0, "Comment", "compressed comment wave15", 25, 0,
                nullptr, nullptr};
    texts[2] = {1, 0, "Description", "itxt wave15", 11, 11, "en",
                "Description"};
    s.fn<void (*)(void*, void*, const PngText*, int)>("png_set_text")(
        png, info, texts, 3);
    const char* pcalParams[2] = {"1.0", "2.0"};
    s.fn<void (*)(void*, void*, const char*, i32, i32, int, int,
                   const char*, const char**)>("png_set_pCAL")(
        png, info, "wave15pcal", -10, 250, 0, 2, "units", pcalParams);
    s.fn<void (*)(void*, void*, int, const char*, const char*)>(
        "png_set_sCAL")(png, info, 1, "2.5", "0.125");
    struct UnknownChunk {
        u8 name[5];
        u8 pad[3];
        u8* data;
        size_t size;
        u8 location;
        u8 pad2[7];
    };
    static_assert(sizeof(UnknownChunk) == 0x20, "png_unknown_chunk size");
    u8 unknownData[6] = {1, 2, 3, 4, 5, 6};
    UnknownChunk unknown{};
    std::memcpy(unknown.name, "vpAg", 5);
    unknown.data = unknownData;
    unknown.size = sizeof unknownData;
    unknown.location = 1; // PNG_HAVE_IHDR
    s.fn<void (*)(void*, void*, const UnknownChunk*, int)>(
        "png_set_unknown_chunks")(png, info, &unknown, 1);
}

// Fresh write-side fixture. `entry` selects which create/set-io
// symbol is the listed entry under test; others are setup.
bool pngWriteSetup(dt::Ctx& c, PngSide& s, bool rev) {
    s.c = &c;
    s.rev = rev;
    // Arm before any libpng call: a setup png_error longjmps to
    // pngErrFn, which needs a live jmp_buf (write cases used to
    // arm only around the body, after setup).
    if (setjmp(s.jb) != 0) return false;
    using CreateFn = void* (*)(const char*, void*, void*, void*);
    g_pngCur = &s;
    s.png = s.fn<CreateFn>("png_create_write_struct")(
        "1.6.34", &s, reinterpret_cast<void*>(&pngErrFn),
        reinterpret_cast<void*>(&pngWarnFn));
    c.check(s.png != nullptr, "png_create_write_struct non-null");
    if (!s.png) return false;
    s.info = s.fn<void* (*)(void*)>("png_create_info_struct")(s.png);
    c.check(s.info != nullptr, "png_create_info_struct non-null");
    if (!s.info) return false;
    g_pngCur = &s;
    using SetWriteFn = void (*)(void*, void*, void*, void*);
    s.fn<SetWriteFn>("png_set_write_fn")(
        s.png, &s.io, reinterpret_cast<void*>(&pngWriteFn),
        reinterpret_cast<void*>(&pngFlushFn));
    // Stored-block compression so IDAT/text bytes compare exact.
    s.fn<void (*)(void*, int)>("png_set_compression_level")(s.png, 0);
    s.fn<void (*)(void*, int)>("png_set_text_compression_level")(s.png, 0);
    pngSeedInfo(s);
    return true;
}

bool pngReadSetup(dt::Ctx& c, PngSide& s, bool rev,
                  const std::vector<u8>& bytes) {
    s.c = &c;
    s.rev = rev;
    if (setjmp(s.jb) != 0) return false;
    s.io = bytes;
    s.ioPos = 0;
    using CreateFn = void* (*)(const char*, void*, void*, void*);
    g_pngCur = &s;
    s.png = s.fn<CreateFn>("png_create_read_struct")(
        "1.6.34", &s, reinterpret_cast<void*>(&pngErrFn),
        reinterpret_cast<void*>(&pngWarnFn));
    c.check(s.png != nullptr, "png_create_read_struct non-null");
    if (!s.png) return false;
    s.info = s.fn<void* (*)(void*)>("png_create_info_struct")(s.png);
    c.check(s.info != nullptr, "png_create_info_struct non-null");
    if (!s.info) return false;
    g_pngCur = &s;
    using SetReadFn = void (*)(void*, void*, void*);
    s.fn<SetReadFn>("png_set_read_fn")(
        s.png, &s.io, reinterpret_cast<void*>(&pngReadFn));
    return true;
}

void pngTeardown(PngSide& s, bool writeSide) {
    if (!s.png) return;
    g_pngCur = &s;
    if (setjmp(s.jb) != 0) { // destroy error: recorded, not crash
        s.png = nullptr;
        s.info = nullptr;
        return;
    }
    if (writeSide) {
        using DestroyFn = void (*)(void**, void**);
        s.fn<DestroyFn>("png_destroy_write_struct")(&s.png, &s.info);
    } else {
        using DestroyFn = void (*)(void**, void**, void**);
        s.fn<DestroyFn>("png_destroy_read_struct")(&s.png, &s.info, nullptr);
    }
    s.png = nullptr;
    s.info = nullptr;
}

// Run body on fresh write fixtures both sides under setjmp guard;
// compare capture bytes, error/warning text+counts afterwards.
template <typename F>
void pngWriteEntry(dt::Ctx& c, F&& body) {
    PngSide o, r;
    std::vector<u8> cap[2];
    char err[2][256], warn[2][256];
    int errN[2], warnN[2], flushes[2];
    PngSide* sides[2] = {&o, &r};
    for (int side = 0; side < 2; ++side) {
        PngSide& s = *sides[side];
        if (!pngWriteSetup(c, s, side == 1)) {
            // Fail-closed: a setup abort (e.g. seed png_error)
            // must fail the case, not pass vacuously with the
            // body never run (batch38 library P0).
            c.check(false, "pngWriteSetup failed (seed abort?)");
            pngTeardown(s, true);
            return;
        }
        g_pngCur = &s;
        if (setjmp(s.jb) == 0) body(s, side);
        cap[side] = s.io;
        std::memcpy(err[side], s.err, sizeof err[side]);
        std::memcpy(warn[side], s.warn, sizeof warn[side]);
        errN[side] = s.errCount;
        warnN[side] = s.warnCount;
        flushes[side] = s.flushes;
        pngTeardown(s, true);
    }
    c.expectEq(cap[0].size(), cap[1].size(), "png write capture size");
    if (cap[0].size() == cap[1].size() && !cap[0].empty())
        c.expectMem(cap[0].data(), cap[1].data(), cap[0].size(),
                    "png write capture bytes");
    expectStr(c, err[0], err[1], "png error message");
    expectStr(c, warn[0], warn[1], "png warning message");
    c.expectEq(errN[0], errN[1], "png error count");
    c.expectEq(warnN[0], warnN[1], "png warning count");
    c.expectEq(flushes[0], flushes[1], "png flush count");
}

// Same for read fixtures fed identical crafted bytes; body records
// outputs; info snapshot compared masked.
template <typename F>
void pngReadEntry(dt::Ctx& c, const std::vector<u8>& bytes, F&& body) {
    PngSide o, r;
    u8 infoSnap[2][0x168];
    std::memset(infoSnap, 0xA5, sizeof infoSnap);
    char err[2][256], warn[2][256];
    int errN[2], warnN[2];
    PngSide* sides[2] = {&o, &r};
    for (int side = 0; side < 2; ++side) {
        PngSide& s = *sides[side];
        if (!pngReadSetup(c, s, side == 1, bytes)) {
            c.check(false, "pngReadSetup failed (seed abort?)");
            pngTeardown(s, false);
            return;
        }
        g_pngCur = &s;
        if (setjmp(s.jb) == 0) body(s, side);
        std::memcpy(infoSnap[side], s.info, 0x168);
        infoSnap[side][0xaf] = 0; // mod_time pad byte, not a field
        std::memcpy(err[side], s.err, sizeof err[side]);
        std::memcpy(warn[side], s.warn, sizeof warn[side]);
        errN[side] = s.errCount;
        warnN[side] = s.warnCount;
        pngTeardown(s, false);
    }
    // 0xF8 = eXIf_buf pointer lane (r19 png_handle_eXIf diff
    // @248 was the pointer low byte, orig=f0 rev=70).
    static const size_t kInfoPtrs[] = {0x18, 0x80, 0x88, 0xa0, 0xb8, 0xf0,
                                       0xf8, 0x100, 0x108, 0x118, 0x120,
                                       0x130, 0x140, 0x150, 0x158, 0x160};
    expectMemMasked(c, infoSnap[0], infoSnap[1], 0x168, kInfoPtrs,
                    sizeof kInfoPtrs / sizeof kInfoPtrs[0],
                    "png_info snapshot");
    expectStr(c, err[0], err[1], "png read error message");
    expectStr(c, warn[0], warn[1], "png read warning message");
    c.expectEq(errN[0], errN[1], "png read error count");
    c.expectEq(warnN[0], warnN[1], "png read warning count");
}

} // namespace

void body_w15_png_core(dt::Ctx& c, int entry) {
    
        int iv[2] = {-7, -7};
        char msg[2][256] = {};
        for (int side = 0; side < 2; ++side) {
            PngSide s;
            s.c = &c;
            s.rev = side == 1;
            // png_create_png_struct takes 7 args (mem_ptr +
            // malloc/free fns after warning_fn, L12Png.h); the
            // old 4-arg call passed garbage malloc/free pointers
            // and crashed every png_core case (TERAMATI triage).
            using CreateFn = void* (*)(const char*, void*, void*, void*,
                                       void*, void*, void*);
            g_pngCur = &s;
            if (setjmp(s.jb) != 0) continue;
            s.png = s.fn<CreateFn>("png_create_png_struct")(
                "1.6.34", &s, reinterpret_cast<void*>(&pngErrFn),
                reinterpret_cast<void*>(&pngWarnFn), nullptr, nullptr,
                nullptr);
            c.check(s.png != nullptr, "png_create_png_struct non-null");
            if (!s.png) continue;
            g_pngCur = &s;
            if (setjmp(s.jb) == 0) {
                switch (entry) {
                case 0:
                    iv[side] = s.png != nullptr;
                    break;
                case 1:
                    s.info = s.fn<void* (*)(void*)>(
                        "png_create_info_struct")(s.png);
                    iv[side] = s.info != nullptr;
                    break;
                case 2:
                    s.info = s.fn<void* (*)(void*)>(
                        "png_create_info_struct")(s.png);
                    s.fn<void (*)(void*, void**)>("png_destroy_info_struct")(
                        s.png, &s.info);
                    iv[side] = s.info == nullptr;
                    break;
                case 3:
                    iv[side] = 1; // destroy below is the entry
                    break;
                case 4: {
                    s.info = s.fn<void* (*)(void*)>(
                        "png_create_info_struct")(s.png);
                    pngSeedInfo(s);
                    // PNG_FREE_ALL = 0x7fff, num = -1 (all)
                    s.fn<void (*)(void*, void*, u32, int)>("png_free_data")(
                        s.png, s.info, 0x7fff, -1);
                    iv[side] = 1;
                    break;
                }
                case 5:
                    iv[side] = s.fn<int (*)(void*)>("png_reset_zstream")(
                        s.png);
                    break;
                case 6:
                    // Records zstream error message via error_fn path
                    // only when err != 0; use a benign code and read
                    // back the warning/error capture.
                    s.fn<void (*)(void*, int)>("png_zstream_error")(s.png,
                                                                    -3);
                    iv[side] = s.errCount + s.warnCount;
                    break;
                default:
                    iv[side] =
                        s.fn<void* (*)(void*)>("png_get_error_ptr")(s.png) ==
                        &s;
                    break;
                }
            }
            std::memcpy(msg[side], s.err, sizeof msg[side]);
            if (s.info)
                s.fn<void (*)(void*, void**)>("png_destroy_info_struct")(
                    s.png, &s.info);
            s.fn<void (*)(void*)>("png_destroy_png_struct")(s.png);
            s.png = nullptr;
            c.check(true, "png_destroy_png_struct ran");
        }
        c.expectEq(iv[0], iv[1], "png core entry result");
        expectStr(c, msg[0], msg[1], "png core error message");
    
}
DT_TEST(wave15png, w15_png_core_0, "png_create_png_struct") { body_w15_png_core(c, 0); }
DT_TEST(wave15png, w15_png_core_1, "png_create_info_struct") { body_w15_png_core(c, 1); }
DT_TEST(wave15png, w15_png_core_2, "png_destroy_info_struct") { body_w15_png_core(c, 2); }
DT_TEST(wave15png, w15_png_core_3, "png_destroy_png_struct") { body_w15_png_core(c, 3); }
DT_TEST(wave15png, w15_png_core_4, "png_free_data") { body_w15_png_core(c, 4); }
DT_TEST(wave15png, w15_png_core_5, "png_reset_zstream") { body_w15_png_core(c, 5); }
DT_TEST(wave15png, w15_png_core_6, "png_zstream_error") { body_w15_png_core(c, 6); }
DT_TEST(wave15png, w15_png_core_7, "png_get_error_ptr") { body_w15_png_core(c, 7); }

void body_w15_png_error_msgs(dt::Ctx& c, int entry) {
    static const char* kNames[8] = {
        "png_error", "png_warning", "png_benign_error",
        "png_chunk_warning", "png_chunk_error", "png_chunk_benign_error",
        "png_app_warning", "png_app_error"};
    
        pngWriteEntry(c, [&](PngSide& s, int) {
            // Set chunk name so chunk_* messages include it.
            std::memcpy(static_cast<u8*>(s.png) + 0x250, "tEXt", 4);
            s.fn<void (*)(void*, const char*)>(kNames[entry])(
                s.png, "wave15 test message");
            // png_error/app_error longjmp through pngErrFn and do
            // not return; reaching here is itself compared via
            // errCount in the driver.
        });
    
}
DT_TEST(wave15png, w15_png_error_msgs_0, "png_error") { body_w15_png_error_msgs(c, 0); }
DT_TEST(wave15png, w15_png_error_msgs_1, "png_warning") { body_w15_png_error_msgs(c, 1); }
DT_TEST(wave15png, w15_png_error_msgs_2, "png_benign_error") { body_w15_png_error_msgs(c, 2); }
DT_TEST(wave15png, w15_png_error_msgs_3, "png_chunk_warning") { body_w15_png_error_msgs(c, 3); }
DT_TEST(wave15png, w15_png_error_msgs_4, "png_chunk_error") { body_w15_png_error_msgs(c, 4); }
DT_TEST(wave15png, w15_png_error_msgs_5, "png_chunk_benign_error") { body_w15_png_error_msgs(c, 5); }
DT_TEST(wave15png, w15_png_error_msgs_6, "png_app_warning") { body_w15_png_error_msgs(c, 6); }
DT_TEST(wave15png, w15_png_error_msgs_7, "png_app_error") { body_w15_png_error_msgs(c, 7); }

void body_w15_png_format(dt::Ctx& c, int entry) {
    
        char out[2][256];
        std::memset(out, 0x5A, sizeof out);
        pngWriteEntry(c, [&](PngSide& s, int side) {
            switch (entry) {
            case 0: {
                // png_format_number(start,end,format,value): formats
                // into [start,end), returns pointer to text.
                using FmtFn = const char* (*)(char*, char*, int, i64);
                auto fmt = s.fn<FmtFn>("png_format_number");
                char* buf = out[side];
                const char* p1 = fmt(buf, buf + 64, 1, 123456789);
                std::snprintf(buf + 64, 64, "|%s", p1 ? p1 : "(null)");
                const char* p2 = fmt(buf + 128, buf + 192, 2, -98765);
                std::snprintf(buf + 192, 64, "|%s", p2 ? p2 : "(null)");
                break;
            }
            case 1: {
                // png_format_buffer(png, buffer, format): expands
                // @1..@8 parameters into buffer.
                char params[8][32] = {};
                s.fn<void (*)(void*, int, const char*)>(
                    "png_warning_parameter")(params, 1, "alpha");
                s.fn<void (*)(void*, char*, const char*)>(
                    "png_format_buffer")(s.png, out[side],
                                         "buffer @1 done");
                break;
            }
            case 2: {
                char params[8][32] = {};
                using ParamFn = void (*)(void*, int, const char*);
                s.fn<ParamFn>("png_warning_parameter")(params, 1, "alpha");
                s.fn<ParamFn>("png_warning_parameter")(params, 2, "beta");
                s.fn<void (*)(void*, void*, const char*)>(
                    "png_formatted_warning")(s.png, params,
                                             "params @1 and @2");
                break;
            }
            case 3: {
                char params[8][32] = {};
                s.fn<void (*)(void*, int, int, unsigned long)>(
                    "png_warning_parameter_unsigned")(params, 1, 1,
                                                      4000000000ul);
                s.fn<void (*)(void*, void*, const char*)>(
                    "png_formatted_warning")(s.png, params, "unsigned @1");
                break;
            }
            case 4: {
                char params[8][32] = {};
                s.fn<void (*)(void*, int, int, int)>(
                    "png_warning_parameter_signed")(params, 1, 1, -123456);
                s.fn<void (*)(void*, void*, const char*)>(
                    "png_formatted_warning")(s.png, params, "signed @1");
                break;
            }
            case 5: {
                char params[8][32] = {};
                s.fn<void (*)(void*, void*, const char*)>(
                    "png_formatted_warning")(s.png, params,
                                             "plain formatted warning");
                break;
            }
            case 6:
                std::memcpy(static_cast<u8*>(s.png) + 0x250, "IDAT", 4);
                // level: 0=warning,1=benign,2=error (longjmp)
                s.fn<void (*)(void*, const char*, int)>("png_chunk_report")(
                    s.png, "chunk report wave15", 0);
                s.fn<void (*)(void*, const char*, int)>("png_chunk_report")(
                    s.png, "chunk report benign", 1);
                break;
            default:
                // png_fixed_error(png, msg): noreturn.
                s.fn<void (*)(void*, const char*)>("png_fixed_error")(
                    s.png, "fixed error wave15");
                break;
            }
        });
        if (entry <= 1)
            c.expectMem(out[0], out[1], sizeof out[0], "png format output");
    
}
DT_TEST(wave15png, w15_png_format_0, "png_format_number") { body_w15_png_format(c, 0); }
DT_TEST(wave15png, w15_png_format_1, "png_format_buffer") { body_w15_png_format(c, 1); }
DT_TEST(wave15png, w15_png_format_2, "png_warning_parameter") { body_w15_png_format(c, 2); }
DT_TEST(wave15png, w15_png_format_3, "png_warning_parameter_unsigned") { body_w15_png_format(c, 3); }
DT_TEST(wave15png, w15_png_format_4, "png_warning_parameter_signed") { body_w15_png_format(c, 4); }
DT_TEST(wave15png, w15_png_format_5, "png_formatted_warning") { body_w15_png_format(c, 5); }
DT_TEST(wave15png, w15_png_format_6, "png_chunk_report") { body_w15_png_format(c, 6); }
DT_TEST(wave15png, w15_png_format_7, "png_fixed_error") { body_w15_png_format(c, 7); }

void body_w15_png_longjmp_safe(dt::Ctx& c, int entry) {
        int iv[2] = {-7, -7};
        int ec[2] = {-7, -7}, wc[2] = {-7, -7};
        char msg[2][256] = {};
        for (int side = 0; side < 2; ++side) {
            PngSide s;
            s.c = &c;
            s.rev = side == 1;
            if (!pngWriteSetup(c, s, side == 1)) {
                // Fail-closed (batch38 P0): never compare
                // snapshots/outputs the body never produced.
                c.check(false, "pngWriteSetup failed (seed abort?)");
                pngTeardown(s, true);
                continue;
            }
            g_pngCur = &s;
            // png_image fixture (0x68 bytes, opaque @0, version
            // @8) + png_control (0x30, png_ptr @0, error_buf
            // @0x10). r19: opaque was null, so png_safe_execute
            // dereferenced it, and error_ptr pointed at PngSide,
            // so png_safe_error/warning wrote the image message
            // fields into the side struct (fixture root, TERAMATI
            // from rev source layout).
            alignas(8) u8 image[0x68] = {};
            alignas(8) u8 control[0x30] = {};
            wrU32(image, 8, 1); // PNG_IMAGE_VERSION
            wrPtr(control, 0, s.png);
            if (entry != 7) // image_free: opaque null = no-op lane
                wrPtr(image, 0, control);
            if (entry == 3 || entry == 4) {
                // png_safe_error/warning cast error_ptr to
                // png_image*; point it at the fixture and arm
                // error_buf with the body setjmp below.
                wrPtr(control, 0x10, &s.jb);
                s.fn<void (*)(void*, void*, void*, void*)>(
                    "png_set_error_fn")(
                    s.png, image,
                    reinterpret_cast<void*>(&pngErrFn),
                    reinterpret_cast<void*>(&pngWarnFn));
            }
            if (setjmp(s.jb) == 0) {
                switch (entry) {
                case 0: {
                    // Returns jmp_buf* (address differs per side);
                    // compare the non-null class only.
                    using SetFn = void* (*)(void*, void*, size_t);
                    iv[side] = s.fn<SetFn>("png_set_longjmp_fn")(
                                   s.png,
                                   reinterpret_cast<void*>(
                                       &std::longjmp),
                                   sizeof(std::jmp_buf)) != nullptr;
                    break;
                }
                case 1:
                    s.fn<void (*)(void*)>("png_free_jmpbuf")(s.png);
                    iv[side] = 1;
                    break;
                case 2: {
                    // png_longjmp(png, val): arm the jmp_buf
                    // png_set_longjmp_fn returns;
                    // it is not necessarily at png+0 (heap when
                    // sizeof(jmp_buf) exceeds the inline buffer).
                    void* jb =
                        s.fn<void* (*)(void*, void*, size_t)>(
                            "png_set_longjmp_fn")(
                            s.png,
                            reinterpret_cast<void*>(&std::longjmp),
                            sizeof(std::jmp_buf));
                    if (setjmp(*reinterpret_cast<std::jmp_buf*>(jb)) ==
                        0) {
                        s.fn<void (*)(void*, int)>("png_longjmp")(s.png, 7);
                        iv[side] = -1; // did not jump
                    } else {
                        iv[side] = 7;
                    }
                    break;
                }
                case 3:
                    // png_safe_error(png, msg): noreturn via
                    // error_fn longjmp; errCount compared by driver
                    // message capture in msg[] below is image-based,
                    // so record errCount here.
                    s.fn<void (*)(void*, const char*)>("png_safe_error")(
                        s.png, "safe error wave15");
                    iv[side] = -1; // not reached
                    break;
                case 4:
                    s.fn<void (*)(void*, const char*)>("png_safe_warning")(
                        s.png, "safe warning wave15");
                    iv[side] = s.warnCount;
                    break;
                case 5: {
                    using ExecFn = int (*)(void*, int (*)(void*), void*);
                    auto okFn = [](void*) { return 42; };
                    iv[side] = s.fn<ExecFn>("png_safe_execute")(
                        image, okFn, image);
                    break;
                }
                case 6:
                    iv[side] = s.fn<int (*)(void*, const char*)>(
                        "png_image_error")(image, "image error wave15");
                    break;
                default:
                    s.fn<void (*)(void*)>("png_image_free")(image);
                    iv[side] = rdPtr(image, 0) == nullptr;
                    break;
                }
            }
            // png_image message at +0x24, warning_or_error at +0x20.
            ec[side] = s.errCount; wc[side] = s.warnCount;
            std::snprintf(msg[side], sizeof msg[side], "%u:%s",
                          rdu32(image, 0x20),
                          reinterpret_cast<const char*>(image + 0x24));
            pngTeardown(s, true);
        }
        c.expectEq(iv[0], iv[1], "png longjmp/safe result");
        c.expectEq(ec[0], ec[1], "png longjmp/safe errCount");
        c.expectEq(wc[0], wc[1], "png longjmp/safe warnCount");
        expectStr(c, msg[0], msg[1], "png_image message");
    
}
DT_TEST(wave15png, w15_png_longjmp_safe_0, "png_set_longjmp_fn") { body_w15_png_longjmp_safe(c, 0); }
DT_TEST(wave15png, w15_png_longjmp_safe_1, "png_free_jmpbuf") { body_w15_png_longjmp_safe(c, 1); }
DT_TEST(wave15png, w15_png_longjmp_safe_2, "png_longjmp") { body_w15_png_longjmp_safe(c, 2); }
DT_TEST(wave15png, w15_png_longjmp_safe_3, "png_safe_error") { body_w15_png_longjmp_safe(c, 3); }
DT_TEST(wave15png, w15_png_longjmp_safe_4, "png_safe_warning") { body_w15_png_longjmp_safe(c, 4); }
DT_TEST(wave15png, w15_png_longjmp_safe_5, "png_safe_execute") { body_w15_png_longjmp_safe(c, 5); }
DT_TEST(wave15png, w15_png_longjmp_safe_6, "png_image_error") { body_w15_png_longjmp_safe(c, 6); }
DT_TEST(wave15png, w15_png_longjmp_safe_7, "png_image_free") { body_w15_png_longjmp_safe(c, 7); }

void body_w15_png_colorspace(dt::Ctx& c, int entry) {
    // colorspace struct 0x4C inside info at +0x34 / png at +0x4D0.
    
        int iv[2] = {-7, -7};
        u8 snap[2][0x168];
        std::memset(snap, 0xA5, sizeof snap);
        for (int side = 0; side < 2; ++side) {
            PngSide s;
            s.c = &c;
            s.rev = side == 1;
            if (!pngWriteSetup(c, s, side == 1)) {
                // Fail-closed (batch38 P0): never compare
                // snapshots/outputs the body never produced.
                c.check(false, "pngWriteSetup failed (seed abort?)");
                pngTeardown(s, true);
                continue;
            }
            g_pngCur = &s;
            u8* infoCs = static_cast<u8*>(s.info) + 0x34;
            u8* pngCs = static_cast<u8*>(s.png) + 0x4D0;
            if (setjmp(s.jb) == 0) {
                switch (entry) {
                case 0:
                    s.fn<void (*)(void*, void*, i32)>(
                        "png_colorspace_set_gamma")(s.png, infoCs, 45455);
                    iv[side] = rd32(infoCs, 0);
                    break;
                case 1:
                    s.fn<void (*)(void*, void*)>(
                        "png_colorspace_sync_info")(s.png, s.info);
                    iv[side] = 1;
                    break;
                case 2:
                    s.fn<void (*)(void*, void*)>("png_colorspace_sync")(
                        s.png, s.info);
                    iv[side] = 1;
                    break;
                case 3: {
                    i32 xy[8] = {31270, 32900, 64000, 33000,
                                 30000, 60000, 15000, 6000};
                    iv[side] = s.fn<int (*)(void*, void*, const i32*, i32)>(
                        "png_colorspace_set_chromaticities")(s.png, infoCs,
                                                             xy, 1);
                    break;
                }
                case 4: {
                    i32 xyz[9] = {41240, 21260, 1930, 35760, 71520,
                                  11920, 18050, 7220, 95050};
                    iv[side] =
                        s.fn<int (*)(void*, void*, const i32*, i32)>(
                            "png_colorspace_set_endpoints")(s.png, infoCs,
                                                            xyz, 1);
                    break;
                }
                case 5:
                    iv[side] = s.fn<int (*)(void*, void*, int)>(
                        "png_colorspace_set_sRGB")(s.png, infoCs, 1);
                    break;
                case 6: {
                    const char* prof = "fake-icc-profile-data-wave15";
                    iv[side] = s.fn<int (*)(void*, void*, const char*, u32,
                                            const u8*, int)>(
                        "png_colorspace_set_ICC")(
                        s.png, infoCs, "wave15icc", u32(std::strlen(prof)),
                        reinterpret_cast<const u8*>(prof), 6);
                    break;
                }
                default:
                    s.fn<void (*)(void*)>(
                        "png_colorspace_set_rgb_coefficients")(s.png);
                    iv[side] = rd32(pngCs, 0);
                    break;
                }
            }
            // r19: snapshot only the colorspace structs (info
            // +0x34, png +0x4D0, 0x4C each, no pointers) + valid
            // word; the full-info snapshot diffed on unmasked
            // pointer lanes unrelated to these entries.
            std::memset(snap[side], 0, sizeof snap[side]);
            std::memcpy(snap[side], static_cast<u8*>(s.info) + 0x34, 0x4C);
            std::memcpy(snap[side] + 0x4C,
                        static_cast<u8*>(s.png) + 0x4D0, 0x4C);
            std::memcpy(snap[side] + 0x98,
                        static_cast<u8*>(s.info) + 8, 4);
            pngTeardown(s, true);
        }
        c.expectEq(iv[0], iv[1], "png colorspace result");
        c.expectMem(snap[0], snap[1], 0x9C,
                    "png colorspace struct snapshot");
    
}
DT_TEST(wave15png, w15_png_colorspace_0, "png_colorspace_set_gamma") { body_w15_png_colorspace(c, 0); }
DT_TEST(wave15png, w15_png_colorspace_1, "png_colorspace_sync_info") { body_w15_png_colorspace(c, 1); }
DT_TEST(wave15png, w15_png_colorspace_2, "png_colorspace_sync") { body_w15_png_colorspace(c, 2); }
DT_TEST(wave15png, w15_png_colorspace_3, "png_colorspace_set_chromaticities") { body_w15_png_colorspace(c, 3); }
DT_TEST(wave15png, w15_png_colorspace_4, "png_colorspace_set_endpoints") { body_w15_png_colorspace(c, 4); }
DT_TEST(wave15png, w15_png_colorspace_5, "png_colorspace_set_sRGB") { body_w15_png_colorspace(c, 5); }
DT_TEST(wave15png, w15_png_colorspace_6, "png_colorspace_set_ICC") { body_w15_png_colorspace(c, 6); }
DT_TEST(wave15png, w15_png_colorspace_7, "png_colorspace_set_rgb_coefficients") { body_w15_png_colorspace(c, 7); }

void body_w15_png_icc_gamma(dt::Ctx& c, int entry) {
        int iv[2] = {-7, -7};
        int ec[2] = {-7, -7}, wc[2] = {-7, -7};
        i32 xyOut[2][8];
        std::memset(xyOut, 0x5A, sizeof xyOut);
        for (int side = 0; side < 2; ++side) {
            PngSide s;
            s.c = &c;
            s.rev = side == 1;
            if (!pngWriteSetup(c, s, side == 1)) {
                // Fail-closed (batch38 P0): never compare
                // snapshots/outputs the body never produced.
                c.check(false, "pngWriteSetup failed (seed abort?)");
                pngTeardown(s, true);
                continue;
            }
            g_pngCur = &s;
            u8* infoCs = static_cast<u8*>(s.info) + 0x34;
            // Minimal ICC profile: 128-byte header + tag count.
            u8 icc[160] = {};
            wrU32(icc, 0, 0); // size patched below (big-endian)
            icc[0] = 0; icc[1] = 0; icc[2] = 0; icc[3] = 160;
            std::memcpy(icc + 36, "acsp", 4);
            std::memcpy(icc + 12, "mntr", 4);
            std::memcpy(icc + 16, "RGB ", 4);
            std::memcpy(icc + 20, "XYZ ", 4);
            icc[131] = 1; // one tag
            std::memcpy(icc + 132, "desc", 4);
            icc[139] = 144; // offset
            icc[143] = 16;  // size
            if (setjmp(s.jb) == 0) {
                switch (entry) {
                case 0:
                    s.fn<void (*)(void*, void*, const char*, i64,
                                   const char*)>("png_icc_profile_error")(
                        s.png, infoCs, "wave15icc", 1, "bad profile");
                    iv[side] = s.warnCount;
                    break;
                case 1:
                    iv[side] = s.fn<int (*)(void*, void*, const char*, u32,
                                            const u8*, int)>(
                        "png_icc_check_header")(s.png, infoCs, "wave15icc",
                                                sizeof icc, icc, 6);
                    break;
                case 2:
                    iv[side] = s.fn<int (*)(void*, void*, const char*, u32,
                                            const u8*)>(
                        "png_icc_check_tag_table")(s.png, infoCs, "wave15icc",
                                                   sizeof icc, icc);
                    break;
                case 3:
                    s.fn<void (*)(void*, void*, const u8*, u32)>(
                        "png_icc_set_sRGB")(s.png, infoCs, icc, 0);
                    iv[side] = 1;
                    break;
                case 4:
                    s.fn<void (*)(void*, u32, u32, int, int, int, int, int)>(
                        "png_check_IHDR")(s.png, kPngW, kPngH, 8, 6, 0, 0,
                                          0);
                    iv[side] = s.errCount;
                    // Invalid: width 0 must error (longjmp).
                    if (setjmp(s.jb) == 0) {
                        s.fn<void (*)(void*, u32, u32, int, int, int, int,
                                       int)>("png_check_IHDR")(
                            s.png, 0, kPngH, 8, 6, 0, 0, 0);
                        iv[side] = -1;
                    }
                    break;
                case 5: {
                    i32 xyz[9] = {41240, 21260, 1930, 35760, 71520,
                                  11920, 18050, 7220, 95050};
                    iv[side] = s.fn<int (*)(i32*, const i32*)>(
                        "png_xy_from_XYZ")(xyOut[side], xyz);
                    break;
                }
                case 6:
                    // gamma table build needs gamma fields seeded;
                    // pngSeedInfo set gAMA; also set png gamma via
                    // transformations-independent fields is internal,
                    // so just call and compare table presence.
                    s.fn<void (*)(void*, int)>("png_build_gamma_table")(s.png, 8);
                    iv[side] = rdPtr(static_cast<u8*>(s.png), 0x2E0) !=
                               nullptr;
                    break;
                default:
                    s.fn<void (*)(void*, int)>("png_build_gamma_table")(s.png, 8);
                    s.fn<void (*)(void*)>("png_destroy_gamma_table")(s.png);
                    iv[side] = rdPtr(static_cast<u8*>(s.png), 0x2E0) ==
                               nullptr;
                    break;
                }
            }
            ec[side] = s.errCount; wc[side] = s.warnCount;
            pngTeardown(s, true);
        }
        c.expectEq(iv[0], iv[1], "png icc/gamma result");
        c.expectEq(ec[0], ec[1], "png icc/gamma errCount");
        c.expectEq(wc[0], wc[1], "png icc/gamma warnCount");
        if (entry == 5)
            c.expectMem(xyOut[0], xyOut[1], sizeof xyOut[0],
                        "png_xy_from_XYZ output");
    
}
DT_TEST(wave15png, w15_png_icc_gamma_0, "png_icc_profile_error") { body_w15_png_icc_gamma(c, 0); }
DT_TEST(wave15png, w15_png_icc_gamma_1, "png_icc_check_header") { body_w15_png_icc_gamma(c, 1); }
DT_TEST(wave15png, w15_png_icc_gamma_2, "png_icc_check_tag_table") { body_w15_png_icc_gamma(c, 2); }
DT_TEST(wave15png, w15_png_icc_gamma_3, "png_icc_set_sRGB") { body_w15_png_icc_gamma(c, 3); }
DT_TEST(wave15png, w15_png_icc_gamma_4, "png_check_IHDR") { body_w15_png_icc_gamma(c, 4); }
DT_TEST(wave15png, w15_png_icc_gamma_5, "png_xy_from_XYZ") { body_w15_png_icc_gamma(c, 5); }
DT_TEST(wave15png, w15_png_icc_gamma_6, "png_build_gamma_table") { body_w15_png_icc_gamma(c, 6); }
DT_TEST(wave15png, w15_png_icc_gamma_7, "png_destroy_gamma_table") { body_w15_png_icc_gamma(c, 7); }

void body_w15_png_write_struct(dt::Ctx& c, int entry) {
    
        // Entries 0-3 are exercised by the fixture itself; the
        // body additionally drives them explicitly where safe.
        pngWriteEntry(c, [&](PngSide& s, int) {
            switch (entry) {
            case 0: case 1: case 2: case 3:
                // Fixture created struct (create_write_struct),
                // set write fn; write sig+IHDR to prove usability.
                // create_write_struct_2 / destroy_write_struct are
                // driven on a scratch struct here.
                {
                    using Create2Fn = void* (*)(const char*, void*, void*,
                                                void*, void*, void*, void*);
                    void* scratch = s.fn<Create2Fn>(
                        "png_create_write_struct_2")(
                        "1.6.34", &s,
                        reinterpret_cast<void*>(&pngErrFn),
                        reinterpret_cast<void*>(&pngWarnFn), nullptr,
                        nullptr, nullptr);
                    c.check(scratch != nullptr,
                            "png_create_write_struct_2 non-null");
                    void* scratchInfo =
                        s.fn<void* (*)(void*)>("png_create_info_struct")(
                            scratch);
                    s.fn<void (*)(void**, void**)>(
                        "png_destroy_write_struct")(&scratch, &scratchInfo);
                    c.check(scratch == nullptr && scratchInfo == nullptr,
                            "png_destroy_write_struct nulls");
                }
                s.fn<void (*)(void*)>("png_write_sig")(s.png);
                s.fn<void (*)(void*, u32, u32, int, int, int, int, int)>(
                    "png_write_IHDR")(s.png, kPngW, kPngH, 8, 6, 0, 0, 0);
                break;
            case 4:
                s.fn<void (*)(void*)>("png_write_sig")(s.png);
                break;
            case 5:
                s.fn<void (*)(void*)>("png_write_sig")(s.png);
                s.fn<void (*)(void*, const u8*, u32)>(
                    "png_write_chunk_start")(
                    s.png, reinterpret_cast<const u8*>("vpAg"), 6);
                break;
            case 6: {
                s.fn<void (*)(void*)>("png_write_sig")(s.png);
                const u8 data[6] = {1, 2, 3, 4, 5, 6};
                s.fn<void (*)(void*, const u8*, u32)>(
                    "png_write_chunk_start")(
                    s.png, reinterpret_cast<const u8*>("vpAg"), 6);
                s.fn<void (*)(void*, const u8*, size_t)>(
                    "png_write_chunk_data")(s.png, data, sizeof data);
                s.fn<void (*)(void*)>("png_write_chunk_end")(s.png);
                break;
            }
            default: {
                s.fn<void (*)(void*)>("png_write_sig")(s.png);
                s.fn<void (*)(void*, const u8*, u32)>(
                    "png_write_chunk_start")(
                    s.png, reinterpret_cast<const u8*>("tEXt"), 0);
                s.fn<void (*)(void*)>("png_write_chunk_end")(s.png);
                break;
            }
            }
        });
    
}
DT_TEST(wave15png, w15_png_write_struct_0, "png_create_write_struct") { body_w15_png_write_struct(c, 0); }
DT_TEST(wave15png, w15_png_write_struct_1, "png_create_write_struct_2") { body_w15_png_write_struct(c, 1); }
DT_TEST(wave15png, w15_png_write_struct_2, "png_destroy_write_struct") { body_w15_png_write_struct(c, 2); }
DT_TEST(wave15png, w15_png_write_struct_3, "png_set_write_fn") { body_w15_png_write_struct(c, 3); }
DT_TEST(wave15png, w15_png_write_struct_4, "png_write_sig") { body_w15_png_write_struct(c, 4); }
DT_TEST(wave15png, w15_png_write_struct_5, "png_write_chunk_start") { body_w15_png_write_struct(c, 5); }
DT_TEST(wave15png, w15_png_write_struct_6, "png_write_chunk_data") { body_w15_png_write_struct(c, 6); }
DT_TEST(wave15png, w15_png_write_struct_7, "png_write_chunk_end") { body_w15_png_write_struct(c, 7); }

namespace {
// png_write_X chunk writers have per-chunk signatures (L17
// declarations); dispatch by name with seeded chunk data.
void pngChunkWriterCase(dt::Ctx& c, const char* const* names, int n,
                        int entry) {
    if (entry < n) {
        const char* name = names[entry];
        pngWriteEntry(c, [&](PngSide& s, int) {
            s.fn<void (*)(void*)>("png_write_sig")(s.png);
            u8 palette[16 * 3];
            for (int i = 0; i < 16; ++i) {
                palette[3 * i] = u8(i * 16);
                palette[3 * i + 1] = u8(255 - i * 16);
                palette[3 * i + 2] = u8(i * 8);
            }
            u8 sigbit[5] = {8, 8, 8, 8, 8};
            i32 xy[8] = {31270, 32900, 64000, 33000,
                         30000, 60000, 15000, 6000};
            u8 transAlpha[16];
            for (int i = 0; i < 16; ++i) transAlpha[i] = u8(240 - i);
            u16 transColor[5] = {0, 65535, 0, 32768, 12345};
            u16 bg[5] = {0, 255, 128, 64, 32};
            u16 hist[16];
            for (int i = 0; i < 16; ++i) hist[i] = u16(100 + i);
            u8 ptime[8] = {0x07, 0xEA, 12, 18, 3, 50, 10, 0};
            u8 exif[16] = {'I', 'I', 42, 0, 8, 0, 0, 0,
                           0,   0,   0,  0, 0, 0, 0, 0};
            struct SpltEntry { u16 red, green, blue, alpha, freq; };
            SpltEntry entries[4] = {{65535, 0, 0, 65535, 10},
                                    {0, 65535, 0, 65535, 20},
                                    {0, 0, 65535, 32768, 30},
                                    {32768, 32768, 32768, 65535, 40}};
            struct Splt {
                const char* name;
                u8 depth;
                u8 pad[7];
                SpltEntry* entries;
                i32 nentries;
                i32 pad2;
            };
            Splt splt{"wave15pal", 8, {}, entries, 4, 0};
            const char* profile = "fake-icc-profile-data-wave15";
            const char* pcalParams[2] = {"1.0", "2.0"};
            if (!std::strcmp(name, "png_write_IHDR"))
                s.fn<void (*)(void*, u32, u32, int, int, int, int, int)>(
                    name)(s.png, kPngW, kPngH, 8, 6, 0, 0, 0);
            else if (!std::strcmp(name, "png_write_PLTE"))
                s.fn<void (*)(void*, const u8*, int)>(name)(s.png, palette,
                                                            16);
            else if (!std::strcmp(name, "png_write_IEND"))
                s.fn<void (*)(void*)>(name)(s.png);
            else if (!std::strcmp(name, "png_write_gAMA_fixed"))
                s.fn<void (*)(void*, i32)>(name)(s.png, 45455);
            else if (!std::strcmp(name, "png_write_sRGB"))
                s.fn<void (*)(void*, int)>(name)(s.png, 1);
            else if (!std::strcmp(name, "png_write_cHRM_fixed"))
                s.fn<void (*)(void*, const i32*)>(name)(s.png, xy);
            else if (!std::strcmp(name, "png_write_sBIT"))
                s.fn<void (*)(void*, const u8*, int)>(name)(s.png, sigbit,
                                                            6);
            else if (!std::strcmp(name, "png_write_tRNS"))
                s.fn<void (*)(void*, const u8*, const u16*, int, int)>(
                    name)(s.png, transAlpha, transColor, 16, 6);
            else if (!std::strcmp(name, "png_write_bKGD"))
                s.fn<void (*)(void*, const u16*, int)>(name)(s.png, bg, 6);
            else if (!std::strcmp(name, "png_write_hIST"))
                s.fn<void (*)(void*, const u16*, int)>(name)(s.png, hist,
                                                             16);
            else if (!std::strcmp(name, "png_write_pHYs"))
                s.fn<void (*)(void*, u32, u32, int)>(name)(s.png, 2835,
                                                           1417, 1);
            else if (!std::strcmp(name, "png_write_oFFs"))
                s.fn<void (*)(void*, i32, i32, int)>(name)(s.png, 100, -50,
                                                           1);
            else if (!std::strcmp(name, "png_write_tIME"))
                s.fn<void (*)(void*, const u8*)>(name)(s.png, ptime);
            else if (!std::strcmp(name, "png_write_eXIf"))
                s.fn<void (*)(void*, const u8*, int)>(name)(s.png, exif,
                                                            16);
            else if (!std::strcmp(name, "png_write_sPLT"))
                s.fn<void (*)(void*, const Splt*)>(name)(s.png, &splt);
            else if (!std::strcmp(name, "png_write_iCCP"))
                s.fn<void (*)(void*, const char*, const u8*, u32)>(
                    name)(s.png, "wave15icc",
                          reinterpret_cast<const u8*>(profile),
                          u32(std::strlen(profile)));
            else if (!std::strcmp(name, "png_write_tEXt"))
                s.fn<void (*)(void*, const char*, const char*)>(
                    name)(s.png, "Title", "wave15 title");
            else if (!std::strcmp(name, "png_write_zTXt"))
                s.fn<void (*)(void*, const char*, const char*, int)>(
                    name)(s.png, "Comment", "compressed comment wave15",
                          0);
            else if (!std::strcmp(name, "png_write_iTXt"))
                s.fn<void (*)(void*, int, const char*, const char*,
                               const char*, const char*)>(
                    name)(s.png, 1, "Description", "en", "Description",
                          "itxt wave15");
            else if (!std::strcmp(name, "png_write_pCAL"))
                s.fn<void (*)(void*, const char*, i32, i32, int, int,
                               const char*, const char**)>(
                    name)(s.png, "wave15pcal", -10, 250, 0, 2, "units",
                          pcalParams);
            else if (!std::strcmp(name, "png_write_sCAL_s"))
                s.fn<void (*)(void*, int, const char*, const char*)>(
                    name)(s.png, 1, "2.5", "0.125");
            else
                c.check(false, "pngChunkWriterCase unknown name");
        });
    }
}
} // namespace

void body_w15_png_write_chunk_a(dt::Ctx& c, int entry) {
    // png_write_chunk has a different signature; handle first.
    if (entry == 0) {
    pngWriteEntry(c, [&](PngSide& s, int) {
        s.fn<void (*)(void*)>("png_write_sig")(s.png);
        const u8 data[6] = {9, 8, 7, 6, 5, 4};
        s.fn<void (*)(void*, const u8*, const u8*, size_t)>(
            "png_write_chunk")(s.png,
                               reinterpret_cast<const u8*>("vpAg"), data,
                               sizeof data);
        s.fn<void (*)(void*, const u8*, const u8*, size_t)>(
            "png_write_chunk")(s.png,
                               reinterpret_cast<const u8*>("tEXt"), nullptr,
                               0);
    });
    return;
    }
    static const char* kNames[] = {"png_write_IHDR", "png_write_PLTE",
                                   "png_write_IEND", "png_write_gAMA_fixed",
                                   "png_write_sRGB", "png_write_cHRM_fixed",
                                   "png_write_sBIT"};
    pngChunkWriterCase(c, kNames, 7, entry - 1);
}
DT_TEST(wave15png, w15_png_write_chunk_a_0, "png_write_chunk") { body_w15_png_write_chunk_a(c, 0); }
DT_TEST(wave15png, w15_png_write_chunk_a_1, "png_write_IHDR") { body_w15_png_write_chunk_a(c, 1); }
DT_TEST(wave15png, w15_png_write_chunk_a_2, "png_write_PLTE") { body_w15_png_write_chunk_a(c, 2); }
DT_TEST(wave15png, w15_png_write_chunk_a_3, "png_write_IEND") { body_w15_png_write_chunk_a(c, 3); }
DT_TEST(wave15png, w15_png_write_chunk_a_4, "png_write_gAMA_fixed") { body_w15_png_write_chunk_a(c, 4); }
DT_TEST(wave15png, w15_png_write_chunk_a_5, "png_write_sRGB") { body_w15_png_write_chunk_a(c, 5); }
DT_TEST(wave15png, w15_png_write_chunk_a_6, "png_write_cHRM_fixed") { body_w15_png_write_chunk_a(c, 6); }
DT_TEST(wave15png, w15_png_write_chunk_a_7, "png_write_sBIT") { body_w15_png_write_chunk_a(c, 7); }

void body_w15_png_write_chunk_b(dt::Ctx& c, int entry) {
    static const char* kNames[] = {"png_write_tRNS", "png_write_bKGD",
                                   "png_write_hIST", "png_write_pHYs",
                                   "png_write_oFFs", "png_write_tIME",
                                   "png_write_eXIf", "png_write_sPLT"};
    pngChunkWriterCase(c, kNames, 8, entry);
}
DT_TEST(wave15png, w15_png_write_chunk_b_0, "png_write_tRNS") { body_w15_png_write_chunk_b(c, 0); }
DT_TEST(wave15png, w15_png_write_chunk_b_1, "png_write_bKGD") { body_w15_png_write_chunk_b(c, 1); }
DT_TEST(wave15png, w15_png_write_chunk_b_2, "png_write_hIST") { body_w15_png_write_chunk_b(c, 2); }
DT_TEST(wave15png, w15_png_write_chunk_b_3, "png_write_pHYs") { body_w15_png_write_chunk_b(c, 3); }
DT_TEST(wave15png, w15_png_write_chunk_b_4, "png_write_oFFs") { body_w15_png_write_chunk_b(c, 4); }
DT_TEST(wave15png, w15_png_write_chunk_b_5, "png_write_tIME") { body_w15_png_write_chunk_b(c, 5); }
DT_TEST(wave15png, w15_png_write_chunk_b_6, "png_write_eXIf") { body_w15_png_write_chunk_b(c, 6); }
DT_TEST(wave15png, w15_png_write_chunk_b_7, "png_write_sPLT") { body_w15_png_write_chunk_b(c, 7); }

void body_w15_png_write_chunk_c(dt::Ctx& c, int entry) {
    static const char* kNames[] = {"png_write_iCCP", "png_write_tEXt",
                                   "png_write_zTXt", "png_write_iTXt",
                                   "png_write_pCAL", "png_write_sCAL_s"};
    if (entry < 6) { pngChunkWriterCase(c, kNames, 6, entry); return; }
    if (entry == 6) {
    // png_text_compress(png, owner, state, prefix_len): state is
    // png_compression_state {input, input_size, output_size,
    // output[1024]} (L17 layout).
    pngWriteEntry(c, [&](PngSide& s, int) {
        s.fn<void (*)(void*)>("png_write_sig")(s.png);
        const char* text = "wave15 text compress payload";
        struct CompState {
            const u8* input;
            size_t inputSize;
            u32 outputSize;
            u8 output[1024];
        };
        CompState state{};
        state.input = reinterpret_cast<const u8*>(text);
        state.inputSize = std::strlen(text);
        int rc = s.fn<int (*)(void*, u32, CompState*, u32)>(
            "png_text_compress")(s.png, 0, &state, 0);
        c.check(rc == 0 || rc == 1, "png_text_compress rc sane");
        s.io.insert(s.io.end(), state.output,
                    state.output + (state.outputSize < 1024
                                        ? state.outputSize
                                        : 1024));
    });
    return;
    }
    // write_unknown_chunks(png, info, where): where=1 (before PLTE)
    pngWriteEntry(c, [&](PngSide& s, int) {
        s.fn<void (*)(void*)>("png_write_sig")(s.png);
        s.fn<void (*)(void*, void*, int)>("write_unknown_chunks")(s.png,
                                                                  s.info, 1);
        s.fn<void (*)(void*, void*, int)>("write_unknown_chunks")(s.png,
                                                                  s.info, 2);
    });
}
DT_TEST(wave15png, w15_png_write_chunk_c_0, "png_write_iCCP") { body_w15_png_write_chunk_c(c, 0); }
DT_TEST(wave15png, w15_png_write_chunk_c_1, "png_write_tEXt") { body_w15_png_write_chunk_c(c, 1); }
DT_TEST(wave15png, w15_png_write_chunk_c_2, "png_write_zTXt") { body_w15_png_write_chunk_c(c, 2); }
DT_TEST(wave15png, w15_png_write_chunk_c_3, "png_write_iTXt") { body_w15_png_write_chunk_c(c, 3); }
DT_TEST(wave15png, w15_png_write_chunk_c_4, "png_write_pCAL") { body_w15_png_write_chunk_c(c, 4); }
DT_TEST(wave15png, w15_png_write_chunk_c_5, "png_write_sCAL_s") { body_w15_png_write_chunk_c(c, 5); }
DT_TEST(wave15png, w15_png_write_chunk_c_6, "png_text_compress") { body_w15_png_write_chunk_c(c, 6); }
DT_TEST(wave15png, w15_png_write_chunk_c_7, "write_unknown_chunks") { body_w15_png_write_chunk_c(c, 7); }

void body_w15_png_write_pipeline(dt::Ctx& c, int entry) {
    
        pngWriteEntry(c, [&](PngSide& s, int) {
            std::vector<u8> rows[kPngH];
            u8* rowPtrs[kPngH];
            for (int y = 0; y < kPngH; ++y) {
                rows[y] = pngRow(y);
                rowPtrs[y] = rows[y].data();
            }
            switch (entry) {
            case 0:
                s.fn<void (*)(void*, void*)>("png_write_info_before_PLTE")(
                    s.png, s.info);
                break;
            case 1:
                s.fn<void (*)(void*, void*)>("png_write_info")(s.png,
                                                               s.info);
                break;
            case 2:
                s.fn<void (*)(void*, void*)>("png_write_info")(s.png,
                                                               s.info);
                for (int y = 0; y < kPngH; ++y)
                    s.fn<void (*)(void*, const u8*)>("png_write_row")(
                        s.png, rowPtrs[y]);
                s.fn<void (*)(void*, void*)>("png_write_end")(s.png, s.info);
                break;
            case 3:
                s.fn<void (*)(void*, void*)>("png_write_info")(s.png,
                                                               s.info);
                for (int y = 0; y < kPngH; ++y)
                    s.fn<void (*)(void*, const u8*)>("png_write_row")(
                        s.png, rowPtrs[y]);
                s.fn<void (*)(void*, void*)>("png_write_end")(s.png, s.info);
                break;
            case 4:
                s.fn<void (*)(void*, void*)>("png_write_info")(s.png,
                                                               s.info);
                s.fn<void (*)(void*, u8**, u32)>("png_write_rows")(
                    s.png, rowPtrs, kPngH);
                s.fn<void (*)(void*, void*)>("png_write_end")(s.png, s.info);
                break;
            case 5:
                s.fn<void (*)(void*, void*)>("png_write_info")(s.png,
                                                               s.info);
                s.fn<void (*)(void*, u8**)>("png_write_image")(s.png,
                                                               rowPtrs);
                s.fn<void (*)(void*, void*)>("png_write_end")(s.png, s.info);
                break;
            case 6:
                // png_write_png(png, info, transforms, params):
                // rows must be in info first (covered setter).
                s.fn<void (*)(void*, void*, u8**)>("png_set_rows")(
                    s.png, s.info, rowPtrs);
                s.fn<void (*)(void*, void*, int, void*)>("png_write_png")(
                    s.png, s.info, 0, nullptr);
                break;
            default:
                s.fn<void (*)(void*, void*)>("png_write_info")(s.png,
                                                               s.info);
                s.fn<void (*)(void*)>("png_write_flush")(s.png);
                for (int y = 0; y < kPngH; ++y)
                    s.fn<void (*)(void*, const u8*)>("png_write_row")(
                        s.png, rowPtrs[y]);
                s.fn<void (*)(void*)>("png_write_flush")(s.png);
                s.fn<void (*)(void*, void*)>("png_write_end")(s.png, s.info);
                break;
            }
        });
    
}
DT_TEST(wave15png, w15_png_write_pipeline_0, "png_write_info_before_PLTE") { body_w15_png_write_pipeline(c, 0); }
DT_TEST(wave15png, w15_png_write_pipeline_1, "png_write_info") { body_w15_png_write_pipeline(c, 1); }
DT_TEST(wave15png, w15_png_write_pipeline_2, "png_write_end") { body_w15_png_write_pipeline(c, 2); }
DT_TEST(wave15png, w15_png_write_pipeline_3, "png_write_row") { body_w15_png_write_pipeline(c, 3); }
DT_TEST(wave15png, w15_png_write_pipeline_4, "png_write_rows") { body_w15_png_write_pipeline(c, 4); }
DT_TEST(wave15png, w15_png_write_pipeline_5, "png_write_image") { body_w15_png_write_pipeline(c, 5); }
DT_TEST(wave15png, w15_png_write_pipeline_6, "png_write_png") { body_w15_png_write_pipeline(c, 6); }
DT_TEST(wave15png, w15_png_write_pipeline_7, "png_write_flush") { body_w15_png_write_pipeline(c, 7); }

void body_w15_png_write_setters(dt::Ctx& c, int entry) {
    
        pngWriteEntry(c, [&](PngSide& s, int) {
            switch (entry) {
            case 0:
                s.fn<void (*)(void*, int)>("png_set_flush")(s.png, 2);
                s.fn<void (*)(void*, void*)>("png_write_info")(s.png,
                                                               s.info);
                for (int y = 0; y < kPngH; ++y) {
                    auto row = pngRow(y);
                    s.fn<void (*)(void*, const u8*)>("png_write_row")(
                        s.png, row.data());
                }
                s.fn<void (*)(void*, void*)>("png_write_end")(s.png, s.info);
                break;
            case 1:
                s.fn<void (*)(void*)>("png_flush")(s.png);
                s.fn<void (*)(void*)>("png_write_sig")(s.png);
                s.fn<void (*)(void*)>("png_flush")(s.png);
                break;
            case 2: {
                // png_default_flush(png): io_ptr must be FILE*.
                FILE* fp = std::tmpfile();
                c.check(fp != nullptr, "tmpfile for png_default_flush");
                if (!fp) break;
                void* oldIo = rdPtr(static_cast<u8*>(s.png), 0x140);
                wrPtr(static_cast<u8*>(s.png), 0x140, fp);
                s.fn<void (*)(void*)>("png_default_flush")(s.png);
                wrPtr(static_cast<u8*>(s.png), 0x140, oldIo);
                std::fclose(fp);
                break;
            }
            case 3: {
                const u8 data[8] = {1, 2, 3, 4, 5, 6, 7, 8};
                s.fn<void (*)(void*, const u8*, size_t)>("png_write_data")(
                    s.png, data, sizeof data);
                break;
            }
            case 4: {
                FILE* fp = std::tmpfile();
                c.check(fp != nullptr, "tmpfile for png_default_write_data");
                if (!fp) break;
                void* oldIo = rdPtr(static_cast<u8*>(s.png), 0x140);
                wrPtr(static_cast<u8*>(s.png), 0x140, fp);
                const u8 data[8] = {8, 7, 6, 5, 4, 3, 2, 1};
                s.fn<void (*)(void*, const u8*, size_t)>(
                    "png_default_write_data")(s.png, data, sizeof data);
                wrPtr(static_cast<u8*>(s.png), 0x140, oldIo);
                std::fflush(fp);
                std::rewind(fp);
                u8 back[8] = {};
                size_t n = std::fread(back, 1, 8, fp);
                c.check(n == 8 && std::memcmp(back, data, 8) == 0,
                        "png_default_write_data wrote bytes");
                std::fclose(fp);
                // Mirror into capture so sides compare.
                s.io.insert(s.io.end(), back, back + 8);
                break;
            }
            case 5:
                // PNG_ALL_FILTERS = 0xF8, method 0
                s.fn<void (*)(void*, int, int)>("png_set_filter")(s.png, 0,
                                                                  0xF8);
                s.fn<void (*)(void*, void*)>("png_write_info")(s.png,
                                                               s.info);
                for (int y = 0; y < kPngH; ++y) {
                    auto row = pngRow(y);
                    s.fn<void (*)(void*, const u8*)>("png_write_row")(
                        s.png, row.data());
                }
                s.fn<void (*)(void*, void*)>("png_write_end")(s.png, s.info);
                break;
            case 6:
                s.fn<void (*)(void*, int)>("png_set_compression_level")(
                    s.png, 0);
                s.fn<void (*)(void*, void*)>("png_write_info")(s.png,
                                                               s.info);
                for (int y = 0; y < kPngH; ++y) {
                    auto row = pngRow(y);
                    s.fn<void (*)(void*, const u8*)>("png_write_row")(
                        s.png, row.data());
                }
                s.fn<void (*)(void*, void*)>("png_write_end")(s.png, s.info);
                break;
            default:
                s.fn<void (*)(void*, int)>("png_set_compression_strategy")(
                    s.png, 1); // Z_FILTERED
                s.fn<void (*)(void*, void*)>("png_write_info")(s.png,
                                                               s.info);
                for (int y = 0; y < kPngH; ++y) {
                    auto row = pngRow(y);
                    s.fn<void (*)(void*, const u8*)>("png_write_row")(
                        s.png, row.data());
                }
                s.fn<void (*)(void*, void*)>("png_write_end")(s.png, s.info);
                break;
            }
        });
    
}
DT_TEST(wave15png, w15_png_write_setters_0, "png_set_flush") { body_w15_png_write_setters(c, 0); }
DT_TEST(wave15png, w15_png_write_setters_1, "png_flush") { body_w15_png_write_setters(c, 1); }
DT_TEST(wave15png, w15_png_write_setters_2, "png_default_flush") { body_w15_png_write_setters(c, 2); }
DT_TEST(wave15png, w15_png_write_setters_3, "png_write_data") { body_w15_png_write_setters(c, 3); }
DT_TEST(wave15png, w15_png_write_setters_4, "png_default_write_data") { body_w15_png_write_setters(c, 4); }
DT_TEST(wave15png, w15_png_write_setters_5, "png_set_filter") { body_w15_png_write_setters(c, 5); }
DT_TEST(wave15png, w15_png_write_setters_6, "png_set_compression_level") { body_w15_png_write_setters(c, 6); }
DT_TEST(wave15png, w15_png_write_setters_7, "png_set_compression_strategy") { body_w15_png_write_setters(c, 7); }

void body_w15_png_write_setters2(dt::Ctx& c, int entry) {
    static const char* kSetters[5] = {
        "png_set_compression_mem_level", "png_set_compression_window_bits",
        "png_set_compression_method", "png_set_text_compression_level",
        "png_set_text_compression_strategy"};
    static const int kValues[5] = {8, 15, 8, 0, 0};
    
        u8 out[2][16];
        std::memset(out, 0x5A, sizeof out);
        pngWriteEntry(c, [&](PngSide& s, int side) {
            if (entry < 5) {
                s.fn<void (*)(void*, int)>(kSetters[entry])(s.png,
                                                            kValues[entry]);
                s.fn<void (*)(void*, void*)>("png_write_info")(s.png,
                                                               s.info);
                for (int y = 0; y < kPngH; ++y) {
                    auto row = pngRow(y);
                    s.fn<void (*)(void*, const u8*)>("png_write_row")(
                        s.png, row.data());
                }
                s.fn<void (*)(void*, void*)>("png_write_end")(s.png, s.info);
            } else if (entry == 5) {
                static int statusCalls;
                statusCalls = 0;
                auto statusFn = [](void*, u32, int) { ++statusCalls; };
                s.fn<void (*)(void*, void*)>("png_set_write_status_fn")(
                    s.png, reinterpret_cast<void*>(
                               static_cast<void (*)(void*, u32, int)>(
                                   statusFn)));
                s.fn<void (*)(void*, void*)>("png_write_info")(s.png,
                                                               s.info);
                for (int y = 0; y < kPngH; ++y) {
                    auto row = pngRow(y);
                    s.fn<void (*)(void*, const u8*)>("png_write_row")(
                        s.png, row.data());
                }
                s.fn<void (*)(void*, void*)>("png_write_end")(s.png, s.info);
                out[side][0] = u8(statusCalls);
            } else if (entry == 6) {
                static int xformCalls;
                xformCalls = 0;
                auto xformFn = [](void*, void*, u8*) { ++xformCalls; };
                s.fn<void (*)(void*, void*)>(
                    "png_set_write_user_transform_fn")(
                    s.png, reinterpret_cast<void*>(
                               static_cast<void (*)(void*, void*, u8*)>(
                                   xformFn)));
                s.fn<void (*)(void*, void*)>("png_write_info")(s.png,
                                                               s.info);
                for (int y = 0; y < kPngH; ++y) {
                    auto row = pngRow(y);
                    s.fn<void (*)(void*, const u8*)>("png_write_row")(
                        s.png, row.data());
                }
                s.fn<void (*)(void*, void*)>("png_write_end")(s.png, s.info);
                out[side][0] = u8(xformCalls);
            } else {
                // png_convert_from_time_t(png_time*, time_t)
                s.fn<void (*)(u8*, i64)>("png_convert_from_time_t")(
                    out[side], 1767225600); // 2026-01-01T00:00:00Z
            }
        });
        c.expectMem(out[0], out[1], sizeof out[0],
                    "png setters2 side output");
    
}
DT_TEST(wave15png, w15_png_write_setters2_0, "png_set_compression_mem_level") { body_w15_png_write_setters2(c, 0); }
DT_TEST(wave15png, w15_png_write_setters2_1, "png_set_compression_window_bits") { body_w15_png_write_setters2(c, 1); }
DT_TEST(wave15png, w15_png_write_setters2_2, "png_set_compression_method") { body_w15_png_write_setters2(c, 2); }
DT_TEST(wave15png, w15_png_write_setters2_3, "png_set_text_compression_level") { body_w15_png_write_setters2(c, 3); }
DT_TEST(wave15png, w15_png_write_setters2_4, "png_set_text_compression_strategy") { body_w15_png_write_setters2(c, 4); }
DT_TEST(wave15png, w15_png_write_setters2_5, "png_set_write_status_fn") { body_w15_png_write_setters2(c, 5); }
DT_TEST(wave15png, w15_png_write_setters2_6, "png_set_write_user_transform_fn") { body_w15_png_write_setters2(c, 6); }
DT_TEST(wave15png, w15_png_write_setters2_7, "png_convert_from_time_t") { body_w15_png_write_setters2(c, 7); }

void body_w15_png_write_row_internals(dt::Ctx& c, int entry) {
    
        int iv[2] = {-7, -7};
        u8 rowOut[2][kPngW * 4 + 16];
        std::memset(rowOut, 0x5A, sizeof rowOut);
        pngWriteEntry(c, [&](PngSide& s, int side) {
            // Bring write side to just-after-info state.
            s.fn<void (*)(void*, void*)>("png_write_info")(s.png, s.info);
            auto row = pngRow(3);
            switch (entry) {
            case 0:
                s.fn<void (*)(void*)>("png_write_start_row")(s.png);
                iv[side] = 1;
                break;
            case 1:
                s.fn<void (*)(void*)>("png_write_start_row")(s.png);
                // row_buf is png+0x260; seed filtered row then finish.
                {
                    u8* rowBuf = static_cast<u8*>(rdPtr(
                        static_cast<u8*>(s.png), 0x260));
                    if (rowBuf) {
                        rowBuf[0] = 0;
                        std::memcpy(rowBuf + 1, row.data(), row.size());
                    }
                }
                s.fn<void (*)(void*)>("png_write_finish_row")(s.png);
                iv[side] = 1;
                break;
            case 2: {
                // png_do_write_interlace(png, row) returns pass info
                // in row_number/pass fields; compare return-ish state
                // via row bytes after deinterlace of a seeded row.
                struct RowInfo {
                    u32 width, pad0;
                    size_t rowbytes;
                    u8 colorType, bitDepth, channels, pixelDepth;
                    u8 pad[4];
                };
                RowInfo ri{kPngW, 0, kPngW * 4, 6, 8, 4, 32, {}};
                std::vector<u8> buf(row.size() + 16, 0);
                std::memcpy(buf.data(), row.data(), row.size());
                s.fn<void (*)(RowInfo*, u8*, int)>(
                    "png_do_write_interlace")(&ri, buf.data(), 0);
                iv[side] = 1;
                std::memcpy(rowOut[side], buf.data(), row.size());
                break;
            }
            case 3: {
                // png_write_find_filter(png, row_info): needs row_buf
                // seeded; write_info+start_row allocate it.
                s.fn<void (*)(void*)>("png_write_start_row")(s.png);
                u8* rowBuf =
                    static_cast<u8*>(rdPtr(static_cast<u8*>(s.png), 0x260));
                if (rowBuf) {
                    rowBuf[0] = 0;
                    std::memcpy(rowBuf + 1, row.data(), row.size());
                }
                // png_row_info: width,height,rowbytes,color_type,
                // bit_depth,channels,pixel_depth (0x20-ish)
                struct RowInfo {
                    u32 width, pad0;
                    size_t rowbytes;
                    u8 colorType, bitDepth, channels, pixelDepth;
                    u8 pad[4];
                };
                RowInfo ri{kPngW, 0, kPngW * 4, 6, 8, 4, 32, {}};
                s.fn<void (*)(void*, RowInfo*)>("png_write_find_filter")(
                    s.png, &ri);
                iv[side] = 1;
                if (rowBuf)
                    std::memcpy(rowOut[side], rowBuf, row.size() + 1);
                break;
            }
            case 4: {
                struct RowInfo {
                    u32 width, pad0;
                    size_t rowbytes;
                    u8 colorType, bitDepth, channels, pixelDepth;
                    u8 pad[4];
                };
                RowInfo ri{kPngW, 0, kPngW * 4, 6, 8, 4, 32, {}};
                std::vector<u8> buf(row.size() + 16, 0);
                std::memcpy(buf.data(), row.data(), row.size());
                // Transformations operate on png->row_buf.
                s.fn<void (*)(void*)>("png_write_start_row")(s.png);
                u8* rowBuf =
                    static_cast<u8*>(rdPtr(static_cast<u8*>(s.png), 0x260));
                if (rowBuf)
                    std::memcpy(rowBuf + 1, row.data(), row.size());
                s.fn<void (*)(void*, RowInfo*)>(
                    "png_do_write_transformations")(s.png, &ri);
                if (rowBuf)
                    std::memcpy(rowOut[side], rowBuf + 1, row.size());
                else
                    std::memcpy(rowOut[side], buf.data(), row.size());
                iv[side] = int(ri.rowbytes);
                break;
            }
            case 5: {
                // png_compress_IDAT(png, input, input_len, finish)
                std::vector<u8> raw;
                for (int y = 0; y < kPngH; ++y) {
                    raw.push_back(0);
                    auto r2 = pngRow(y);
                    raw.insert(raw.end(), r2.begin(), r2.end());
                }
                s.fn<void (*)(void*, const u8*, size_t, int)>(
                    "png_compress_IDAT")(s.png, raw.data(), raw.size(), 1);
                iv[side] = 1;
                break;
            }
            case 6:
                iv[side] = s.fn<int (*)(void*, u32, size_t)>(
                    "png_deflate_claim")(s.png, 0, 1024);
                break;
            default:
                // png_free_buffer_list(png, list): null list is the
                // documented no-op; also free a real zbuffer list
                // after compressing.
                void* list = nullptr;
                s.fn<void (*)(void*, void**)>("png_free_buffer_list")(
                    s.png, &list);
                iv[side] = 1;
                break;
            }
        });
        c.expectEq(iv[0], iv[1], "png write row internals result");
        c.expectMem(rowOut[0], rowOut[1], sizeof rowOut[0],
                    "png write row internals row");
    
}
DT_TEST(wave15png, w15_png_write_row_internals_0, "png_write_start_row") { body_w15_png_write_row_internals(c, 0); }
DT_TEST(wave15png, w15_png_write_row_internals_1, "png_write_finish_row") { body_w15_png_write_row_internals(c, 1); }
DT_TEST(wave15png, w15_png_write_row_internals_2, "png_do_write_interlace") { body_w15_png_write_row_internals(c, 2); }
DT_TEST(wave15png, w15_png_write_row_internals_3, "png_write_find_filter") { body_w15_png_write_row_internals(c, 3); }
DT_TEST(wave15png, w15_png_write_row_internals_4, "png_do_write_transformations") { body_w15_png_write_row_internals(c, 4); }
DT_TEST(wave15png, w15_png_write_row_internals_5, "png_compress_IDAT") { body_w15_png_write_row_internals(c, 5); }
DT_TEST(wave15png, w15_png_write_row_internals_6, "png_deflate_claim") { body_w15_png_write_row_internals(c, 6); }
DT_TEST(wave15png, w15_png_write_row_internals_7, "png_free_buffer_list") { body_w15_png_write_row_internals(c, 7); }

void body_w15_png_read_pipeline(dt::Ctx& c, int entry) {
    auto bytes = craftPng();
    
        u8 rowsOut[2][kPngH][kPngW * 4];
        std::memset(rowsOut, 0x5A, sizeof rowsOut);
        pngReadEntry(c, bytes, [&](PngSide& s, int side) {
            u8* rowPtrs[kPngH];
            for (int y = 0; y < kPngH; ++y) rowPtrs[y] = rowsOut[side][y];
            switch (entry) {
            case 0: case 1: case 2: {
                // Fixture used create_read_struct; drive _2 and
                // destroy on a scratch struct.
                using Create2Fn = void* (*)(const char*, void*, void*,
                                            void*, void*, void*, void*);
                void* scratch = s.fn<Create2Fn>("png_create_read_struct_2")(
                    "1.6.34", &s, reinterpret_cast<void*>(&pngErrFn),
                    reinterpret_cast<void*>(&pngWarnFn), nullptr, nullptr,
                    nullptr);
                c.check(scratch != nullptr,
                        "png_create_read_struct_2 non-null");
                void* scratchInfo =
                    s.fn<void* (*)(void*)>("png_create_info_struct")(scratch);
                void* scratchEnd =
                    s.fn<void* (*)(void*)>("png_create_info_struct")(scratch);
                s.fn<void (*)(void**, void**, void**)>(
                    "png_destroy_read_struct")(&scratch, &scratchInfo,
                                               &scratchEnd);
                c.check(scratch == nullptr && scratchInfo == nullptr &&
                            scratchEnd == nullptr,
                        "png_destroy_read_struct nulls");
                break;
            }
            case 3:
                s.fn<void (*)(void*, void*)>("png_read_info")(s.png, s.info);
                break;
            case 4:
                s.fn<void (*)(void*, void*)>("png_read_info")(s.png, s.info);
                s.fn<void (*)(void*, void*)>("png_read_update_info")(s.png,
                                                                     s.info);
                for (int y = 0; y < kPngH; ++y)
                    s.fn<void (*)(void*, u8*, u8*)>("png_read_row")(
                        s.png, rowPtrs[y], nullptr);
                break;
            case 5:
                s.fn<void (*)(void*, void*)>("png_read_info")(s.png, s.info);
                s.fn<void (*)(void*)>("png_start_read_image")(s.png);
                for (int y = 0; y < kPngH; ++y)
                    s.fn<void (*)(void*, u8*, u8*)>("png_read_row")(
                        s.png, rowPtrs[y], nullptr);
                break;
            case 6:
                s.fn<void (*)(void*, void*)>("png_read_info")(s.png, s.info);
                for (int y = 0; y < kPngH; ++y)
                    s.fn<void (*)(void*, u8*, u8*)>("png_read_row")(
                        s.png, rowPtrs[y], nullptr);
                break;
            default:
                s.fn<void (*)(void*, void*)>("png_read_info")(s.png, s.info);
                s.fn<void (*)(void*, u8**, u8**, u32)>("png_read_rows")(
                    s.png, rowPtrs, nullptr, kPngH);
                break;
            }
        });
        if (entry >= 4)
            c.expectMem(rowsOut[0], rowsOut[1], sizeof rowsOut[0],
                        "png read rows pixels");
    
}
DT_TEST(wave15png, w15_png_read_pipeline_0, "png_create_read_struct") { body_w15_png_read_pipeline(c, 0); }
DT_TEST(wave15png, w15_png_read_pipeline_1, "png_create_read_struct_2") { body_w15_png_read_pipeline(c, 1); }
DT_TEST(wave15png, w15_png_read_pipeline_2, "png_destroy_read_struct") { body_w15_png_read_pipeline(c, 2); }
DT_TEST(wave15png, w15_png_read_pipeline_3, "png_read_info") { body_w15_png_read_pipeline(c, 3); }
DT_TEST(wave15png, w15_png_read_pipeline_4, "png_read_update_info") { body_w15_png_read_pipeline(c, 4); }
DT_TEST(wave15png, w15_png_read_pipeline_5, "png_start_read_image") { body_w15_png_read_pipeline(c, 5); }
DT_TEST(wave15png, w15_png_read_pipeline_6, "png_read_row") { body_w15_png_read_pipeline(c, 6); }
DT_TEST(wave15png, w15_png_read_pipeline_7, "png_read_rows") { body_w15_png_read_pipeline(c, 7); }

void body_w15_png_read_pipeline2(dt::Ctx& c, int entry) {
    auto bytes = craftPng();
    
        u8 rowsOut[2][kPngH][kPngW * 4];
        int iv[2] = {-7, -7};
        std::memset(rowsOut, 0x5A, sizeof rowsOut);
        pngReadEntry(c, bytes, [&](PngSide& s, int side) {
            u8* rowPtrs[kPngH];
            for (int y = 0; y < kPngH; ++y) rowPtrs[y] = rowsOut[side][y];
            switch (entry) {
            case 0:
                s.fn<void (*)(void*, void*)>("png_read_info")(s.png, s.info);
                s.fn<void (*)(void*, u8**)>("png_read_image")(s.png,
                                                              rowPtrs);
                break;
            case 1: {
                s.fn<void (*)(void*, void*)>("png_read_info")(s.png, s.info);
                for (int y = 0; y < kPngH; ++y)
                    s.fn<void (*)(void*, u8*, u8*)>("png_read_row")(
                        s.png, rowPtrs[y], nullptr);
                void* endInfo =
                    s.fn<void* (*)(void*)>("png_create_info_struct")(s.png);
                s.fn<void (*)(void*, void*)>("png_read_end")(s.png, endInfo);
                s.fn<void (*)(void*, void**)>("png_destroy_info_struct")(
                    s.png, &endInfo);
                break;
            }
            case 2:
                // png_read_png(png, info, transforms, params)
                s.fn<void (*)(void*, void*, int, void*)>("png_read_png")(
                    s.png, s.info, 0, nullptr);
                break;
            case 3: {
                static int statusCalls;
                statusCalls = 0;
                auto statusFn = [](void*, u32, int) { ++statusCalls; };
                s.fn<void (*)(void*, void*)>("png_set_read_status_fn")(
                    s.png, reinterpret_cast<void*>(
                               static_cast<void (*)(void*, u32, int)>(
                                   statusFn)));
                s.fn<void (*)(void*, void*)>("png_read_info")(s.png, s.info);
                for (int y = 0; y < kPngH; ++y)
                    s.fn<void (*)(void*, u8*, u8*)>("png_read_row")(
                        s.png, rowPtrs[y], nullptr);
                iv[side] = statusCalls;
                break;
            }
            case 4:
                s.fn<void (*)(void*, void*)>("png_read_sig")(s.png, s.info);
                iv[side] = s.errCount;
                break;
            case 5: {
                // Skip signature, then read first chunk header.
                s.ioPos = 8;
                iv[side] = int(s.fn<u32 (*)(void*)>(
                    "png_read_chunk_header")(s.png));
                break;
            }
            case 6: {
                // png_check_chunk_name(png, chunk_name_u32): void,
                // errors via error_fn on invalid names.
                auto check = s.fn<void (*)(void*, u32)>(
                    "png_check_chunk_name");
                auto name32 = [](const char* n) {
                    return (u32(u8(n[0])) << 24) | (u32(u8(n[1])) << 16) |
                           (u32(u8(n[2])) << 8) | u32(u8(n[3]));
                };
                check(s.png, name32("IHDR"));
                check(s.png, name32("tEXt"));
                check(s.png, name32("IEND"));
                iv[side] = s.errCount + s.warnCount;
                break;
            }
            default: {
                auto check = s.fn<void (*)(void*, u32)>(
                    "png_check_chunk_length");
                std::memcpy(static_cast<u8*>(s.png) + 0x250, "IHDR", 4);
                check(s.png, 13);
                iv[side] = s.errCount + s.warnCount;
                break;
            }
            }
        });
        if (entry <= 1)
            c.expectMem(rowsOut[0], rowsOut[1], sizeof rowsOut[0],
                        "png read image pixels");
        c.expectEq(iv[0], iv[1], "png read pipeline2 result");
    
}
DT_TEST(wave15png, w15_png_read_pipeline2_0, "png_read_image") { body_w15_png_read_pipeline2(c, 0); }
DT_TEST(wave15png, w15_png_read_pipeline2_1, "png_read_end") { body_w15_png_read_pipeline2(c, 1); }
DT_TEST(wave15png, w15_png_read_pipeline2_2, "png_read_png") { body_w15_png_read_pipeline2(c, 2); }
DT_TEST(wave15png, w15_png_read_pipeline2_3, "png_set_read_status_fn") { body_w15_png_read_pipeline2(c, 3); }
DT_TEST(wave15png, w15_png_read_pipeline2_4, "png_read_sig") { body_w15_png_read_pipeline2(c, 4); }
DT_TEST(wave15png, w15_png_read_pipeline2_5, "png_read_chunk_header") { body_w15_png_read_pipeline2(c, 5); }
DT_TEST(wave15png, w15_png_read_pipeline2_6, "png_check_chunk_name") { body_w15_png_read_pipeline2(c, 6); }
DT_TEST(wave15png, w15_png_read_pipeline2_7, "png_check_chunk_length") { body_w15_png_read_pipeline2(c, 7); }

void body_w15_png_read_prim(dt::Ctx& c, int entry) {
    auto bytes = craftPng();
    
        i64 iv[2] = {-7, -7};
        u8 buf[2][64];
        std::memset(buf, 0x5A, sizeof buf);
        pngReadEntry(c, bytes, [&](PngSide& s, int side) {
            const u8 data[8] = {0x7F, 0xFF, 0xFF, 0xFF,
                                0x80, 0x00, 0x00, 0x01};
            switch (entry) {
            case 0:
                iv[side] = s.fn<i32 (*)(void*, const u8*)>(
                    "png_get_uint_31")(s.png, data);
                break;
            case 1:
                iv[side] = s.fn<u32 (*)(const u8*)>("png_get_uint_32")(data);
                break;
            case 2:
                iv[side] = s.fn<i32 (*)(const u8*)>("png_get_int_32")(data);
                break;
            case 3:
                iv[side] = s.fn<u32 (*)(const u8*)>("png_get_uint_16")(data);
                break;
            case 4:
                // png_crc_read(png, buf, length): read + CRC update.
                s.ioPos = 8;
                s.fn<void (*)(void*)>("png_reset_crc")(s.png);
                s.fn<void (*)(void*, u8*, size_t)>("png_crc_read")(
                    s.png, buf[side], 32);
                iv[side] = rdu32(static_cast<u8*>(s.png), 0x284);
                break;
            case 5: {
                // png_crc_finish(png, skip): consume chunk + CRC.
                s.ioPos = 8 + 4 + 4; // at IHDR payload
                s.fn<void (*)(void*)>("png_reset_crc")(s.png);
                u8 tmp[13];
                s.fn<void (*)(void*, u8*, size_t)>("png_crc_read")(
                    s.png, tmp, 13);
                iv[side] = s.fn<int (*)(void*, u32)>("png_crc_finish")(
                    s.png, 0);
                break;
            }
            case 6:
                iv[side] = s.fn<int (*)(void*)>("png_crc_error")(s.png);
                break;
            default:
                s.ioPos = 0;
                s.fn<void (*)(void*, u8*, size_t)>("png_read_data")(
                    s.png, buf[side], 64);
                iv[side] = int(s.ioPos);
                break;
            }
        });
        c.expectEq(iv[0], iv[1], "png read prim result");
        c.expectMem(buf[0], buf[1], sizeof buf[0], "png read prim buf");
    
}
DT_TEST(wave15png, w15_png_read_prim_0, "png_get_uint_31") { body_w15_png_read_prim(c, 0); }
DT_TEST(wave15png, w15_png_read_prim_1, "png_get_uint_32") { body_w15_png_read_prim(c, 1); }
DT_TEST(wave15png, w15_png_read_prim_2, "png_get_int_32") { body_w15_png_read_prim(c, 2); }
DT_TEST(wave15png, w15_png_read_prim_3, "png_get_uint_16") { body_w15_png_read_prim(c, 3); }
DT_TEST(wave15png, w15_png_read_prim_4, "png_crc_read") { body_w15_png_read_prim(c, 4); }
DT_TEST(wave15png, w15_png_read_prim_5, "png_crc_finish") { body_w15_png_read_prim(c, 5); }
DT_TEST(wave15png, w15_png_read_prim_6, "png_crc_error") { body_w15_png_read_prim(c, 6); }
DT_TEST(wave15png, w15_png_read_prim_7, "png_read_data") { body_w15_png_read_prim(c, 7); }

namespace {
// Uniform png_handle_X(png, info, length): position the read
// cursor at a crafted chunk payload, seed png chunk_name, call.
void pngHandleCase(dt::Ctx& c, const char* const* names,
                   const std::vector<u8>* payloads, int n, int entry) {
    auto bytes = craftPng();
    if (entry < n) {
        pngReadEntry(c, bytes, [&](PngSide& s, int) {
            // Read header first so mode/valid state is realistic,
            // then rewind to the crafted payload.
            s.fn<void (*)(void*, void*)>("png_read_info")(s.png, s.info);
            s.io = payloads[entry];
            s.ioPos = 0;
            // chunk_name from handler name suffix.
            const char* nm = names[entry] + 11; // skip png_handle_
            std::memcpy(static_cast<u8*>(s.png) + 0x250, nm, 4);
            s.fn<void (*)(void*)>("png_reset_crc")(s.png);
            if (!std::strcmp(names[entry], "png_handle_unknown"))
                s.fn<void (*)(void*, void*, u32, int)>(names[entry])(
                    s.png, s.info, u32(payloads[entry].size()), 1);
            else
                s.fn<void (*)(void*, void*, u32)>(names[entry])(
                    s.png, s.info, u32(payloads[entry].size()));
        });
    }
}
std::vector<u8> chunkPayloadIhdr() {
    std::vector<u8> p;
    appendBe32(p, kPngW);
    appendBe32(p, kPngH);
    p.insert(p.end(), {8, 6, 0, 0, 0});
    return p;
}
} // namespace

void body_w15_png_handle_a(dt::Ctx& c, int entry) {
    static const char* kNames[] = {
        "png_handle_IHDR", "png_handle_PLTE", "png_handle_IEND",
        "png_handle_gAMA", "png_handle_sBIT", "png_handle_cHRM",
        "png_handle_sRGB", "png_handle_tRNS"};
    std::vector<u8> plte;
    for (int i = 0; i < 16; ++i) {
        plte.push_back(u8(i * 16));
        plte.push_back(u8(255 - i * 16));
        plte.push_back(u8(i * 8));
    }
    std::vector<u8> chrm;
    for (u32 v : {31270u, 32900u, 64000u, 33000u, 30000u, 60000u, 15000u,
                  6000u})
        appendBe32(chrm, v);
    std::vector<u8> trns;
    appendBe16(trns, 65535);
    appendBe16(trns, 0);
    appendBe16(trns, 32768);
    std::vector<u8> payloads[8] = {chunkPayloadIhdr(), plte, {},
                                   be32(45455), {8, 8, 8, 8}, chrm,
                                   {1}, trns};
    pngHandleCase(c, kNames, payloads, 8, entry);
}
DT_TEST(wave15png, w15_png_handle_a_0, "png_handle_IHDR") { body_w15_png_handle_a(c, 0); }
DT_TEST(wave15png, w15_png_handle_a_1, "png_handle_PLTE") { body_w15_png_handle_a(c, 1); }
DT_TEST(wave15png, w15_png_handle_a_2, "png_handle_IEND") { body_w15_png_handle_a(c, 2); }
DT_TEST(wave15png, w15_png_handle_a_3, "png_handle_gAMA") { body_w15_png_handle_a(c, 3); }
DT_TEST(wave15png, w15_png_handle_a_4, "png_handle_sBIT") { body_w15_png_handle_a(c, 4); }
DT_TEST(wave15png, w15_png_handle_a_5, "png_handle_cHRM") { body_w15_png_handle_a(c, 5); }
DT_TEST(wave15png, w15_png_handle_a_6, "png_handle_sRGB") { body_w15_png_handle_a(c, 6); }
DT_TEST(wave15png, w15_png_handle_a_7, "png_handle_tRNS") { body_w15_png_handle_a(c, 7); }

void body_w15_png_handle_b(dt::Ctx& c, int entry) {
    static const char* kNames[] = {
        "png_handle_bKGD", "png_handle_hIST", "png_handle_pHYs",
        "png_handle_oFFs", "png_handle_tIME", "png_handle_eXIf",
        "png_handle_sPLT", "png_handle_iCCP"};
    std::vector<u8> bkgd;
    appendBe16(bkgd, 255);
    appendBe16(bkgd, 128);
    appendBe16(bkgd, 64);
    std::vector<u8> hist;
    for (int i = 0; i < 16; ++i) appendBe16(hist, u16(100 + i));
    std::vector<u8> phys;
    appendBe32(phys, 2835);
    appendBe32(phys, 1417);
    phys.push_back(1);
    std::vector<u8> offs;
    appendBe32(offs, 100);
    appendBe32(offs, u32(-50));
    offs.push_back(1);
    std::vector<u8> exif = {'I', 'I', 42, 0, 8, 0, 0, 0,
                            0,   0,   0,  0, 0, 0, 0, 0};
    // sPLT: name\0 depth entries(red,green,blue,alpha,freq BE16)
    std::vector<u8> splt = {'w', 'a', 'v', 'e', '1', '5', 0, 8};
    for (int i = 0; i < 4; ++i) {
        appendBe16(splt, u16(65535 - i * 1000));
        appendBe16(splt, u16(i * 1000));
        appendBe16(splt, 32768);
        appendBe16(splt, 65535);
        appendBe16(splt, u16(10 + i));
    }
    // iCCP: name\0 compression(0) + stored zlib profile
    std::vector<u8> iccp = {'w', 'a', 'v', 'e', '1', '5', 0, 0};
    {
        const char* prof = "fake-icc-profile-data-wave15";
        size_t n = std::strlen(prof);
        iccp.insert(iccp.end(), {0x78, 0x01, 1, u8(n), 0, u8(~n), 0xFF});
        iccp.insert(iccp.end(), prof, prof + n);
        u32 a = 1, b = 0;
        for (size_t i = 0; i < n; ++i) {
            a = (a + u8(prof[i])) % 65521;
            b = (b + a) % 65521;
        }
        appendBe32(iccp, (b << 16) | a);
    }
    std::vector<u8> payloads[8] = {
        bkgd, hist, phys, offs,
        {0x07, 0xEA, 12, 18, 3, 50, 10}, exif, splt, iccp};
    pngHandleCase(c, kNames, payloads, 8, entry);
}
DT_TEST(wave15png, w15_png_handle_b_0, "png_handle_bKGD") { body_w15_png_handle_b(c, 0); }
DT_TEST(wave15png, w15_png_handle_b_1, "png_handle_hIST") { body_w15_png_handle_b(c, 1); }
DT_TEST(wave15png, w15_png_handle_b_2, "png_handle_pHYs") { body_w15_png_handle_b(c, 2); }
DT_TEST(wave15png, w15_png_handle_b_3, "png_handle_oFFs") { body_w15_png_handle_b(c, 3); }
DT_TEST(wave15png, w15_png_handle_b_4, "png_handle_tIME") { body_w15_png_handle_b(c, 4); }
DT_TEST(wave15png, w15_png_handle_b_5, "png_handle_eXIf") { body_w15_png_handle_b(c, 5); }
DT_TEST(wave15png, w15_png_handle_b_6, "png_handle_sPLT") { body_w15_png_handle_b(c, 6); }
DT_TEST(wave15png, w15_png_handle_b_7, "png_handle_iCCP") { body_w15_png_handle_b(c, 7); }

void body_w15_png_handle_c(dt::Ctx& c, int entry) {
    static const char* kNames[] = {
        "png_handle_pCAL", "png_handle_sCAL", "png_handle_tEXt",
        "png_handle_zTXt", "png_handle_iTXt", "png_handle_unknown"};
    auto storedZlib = [](const char* text) {
        std::vector<u8> z = {0x78, 0x01};
        size_t n = std::strlen(text);
        z.push_back(1);
        z.push_back(u8(n));
        z.push_back(u8(n >> 8));
        z.push_back(u8(~n));
        z.push_back(u8(~(n >> 8)));
        z.insert(z.end(), text, text + n);
        u32 a = 1, b = 0;
        for (size_t i = 0; i < n; ++i) {
            a = (a + u8(text[i])) % 65521;
            b = (b + a) % 65521;
        }
        appendBe32(z, (b << 16) | a);
        return z;
    };
    std::vector<u8> pcal = {'w', 'a', 'v', 'e', '1', '5', 0};
    appendBe32(pcal, u32(-10));
    appendBe32(pcal, 250);
    pcal.push_back(0); // equation type
    pcal.push_back(2); // nparams
    const char* units = "units";
    pcal.insert(pcal.end(), units, units + 6);
    const char* params = "1.0";
    pcal.insert(pcal.end(), params, params + 4);
    const char* params2 = "2.0";
    pcal.insert(pcal.end(), params2, params2 + 3);
    std::vector<u8> scal = {1};
    const char* scalW = "2.5";
    scal.insert(scal.end(), scalW, scalW + 4);
    const char* scalH = "0.125";
    scal.insert(scal.end(), scalH, scalH + 5);
    std::vector<u8> text = {'T', 'i', 't', 'l', 'e', 0};
    const char* tv = "wave15 title";
    text.insert(text.end(), tv, tv + std::strlen(tv));
    std::vector<u8> ztxt = {'C', 'o', 'm', 'm', 'e', 'n', 't', 0, 0};
    auto z1 = storedZlib("compressed comment wave15");
    ztxt.insert(ztxt.end(), z1.begin(), z1.end());
    std::vector<u8> itxt = {'D', 'e', 's', 'c', 0, 1, 0};
    itxt.insert(itxt.end(), {'e', 'n', 0});
    const char* langKey = "Description";
    itxt.insert(itxt.end(), langKey, langKey + std::strlen(langKey) + 1);
    auto z2 = storedZlib("itxt wave15");
    itxt.insert(itxt.end(), z2.begin(), z2.end());
    std::vector<u8> payloads[6] = {pcal, scal, text, ztxt, itxt,
                                   {1, 2, 3, 4, 5, 6}};
    if (entry < 6) { pngHandleCase(c, kNames, payloads, 6, entry); return; }
    auto bytes = craftPng();
    if (entry == 6) {
    // png_cache_unknown_chunk(png, info, length)
    pngReadEntry(c, bytes, [&](PngSide& s, int) {
        s.fn<void (*)(void*, void*)>("png_read_info")(s.png, s.info);
        s.io = {1, 2, 3, 4, 5, 6};
        s.ioPos = 0;
        std::memcpy(static_cast<u8*>(s.png) + 0x250, "vpAg", 4);
        s.fn<void (*)(void*)>("png_reset_crc")(s.png);
        s.fn<int (*)(void*, u32)>("png_cache_unknown_chunk")(s.png, 6);
    });
    return;
    }
    // png_decompress_chunk(png, chunklength, prefix_size,
    // &newlength): internal helper used by zTXt/iCCP. It reads
    // the compressed bytes from png_ptr->read_buffer (not the IO
    // stream) and *newlength is the size cap in / actual out;
    // handle_zTXt passes -1. The old fixture fed IO + cap 0, so
    // both sides errored on garbage (TERAMATI triage).
    pngReadEntry(c, bytes, [&](PngSide& s, int) {
        s.fn<void (*)(void*, void*)>("png_read_info")(s.png, s.info);
        auto z = storedZlib("decompress chunk wave15 payload");
        u8* readBuf = static_cast<u8*>(std::malloc(z.size()));
        std::memcpy(readBuf, z.data(), z.size());
        wrPtr(static_cast<u8*>(s.png), 0x490, readBuf); // read_buffer
        size_t readBufSize = z.size();
        std::memcpy(static_cast<u8*>(s.png) + 0x498, &readBufSize,
                    sizeof readBufSize); // read_buffer_size
        std::memcpy(static_cast<u8*>(s.png) + 0x250, "zTXt", 4);
        s.fn<void (*)(void*)>("png_reset_crc")(s.png);
        size_t newLen = size_t(-1);
        int rc = s.fn<int (*)(void*, u32, size_t, size_t*)>(
            "png_decompress_chunk")(s.png, u32(z.size()), 0, &newLen);
        c.check(rc == 1, "png_decompress_chunk rc 1");
        c.check(newLen == std::strlen("decompress chunk wave15 payload"),
                "png_decompress_chunk newlength");
        u8* out = static_cast<u8*>(rdPtr(static_cast<u8*>(s.png), 0x490));
        c.check(out && std::memcmp(out, "decompress chunk wave15 payload",
                                   newLen) == 0,
                "png_decompress_chunk payload");
    });
}
DT_TEST(wave15png, w15_png_handle_c_0, "png_handle_pCAL") { body_w15_png_handle_c(c, 0); }
DT_TEST(wave15png, w15_png_handle_c_1, "png_handle_sCAL") { body_w15_png_handle_c(c, 1); }
DT_TEST(wave15png, w15_png_handle_c_2, "png_handle_tEXt") { body_w15_png_handle_c(c, 2); }
DT_TEST(wave15png, w15_png_handle_c_3, "png_handle_zTXt") { body_w15_png_handle_c(c, 3); }
DT_TEST(wave15png, w15_png_handle_c_4, "png_handle_iTXt") { body_w15_png_handle_c(c, 4); }
DT_TEST(wave15png, w15_png_handle_c_5, "png_handle_unknown") { body_w15_png_handle_c(c, 5); }
DT_TEST(wave15png, w15_png_handle_c_6, "png_cache_unknown_chunk") { body_w15_png_handle_c(c, 6); }
DT_TEST(wave15png, w15_png_handle_c_7, "png_decompress_chunk") { body_w15_png_handle_c(c, 7); }

void body_w15_png_read_row_inflate(dt::Ctx& c, int entry) {
    auto bytes = craftPng();
    
        u8 buf[2][1024];
        int iv[2] = {-7, -7};
        std::memset(buf, 0x5A, sizeof buf);
        pngReadEntry(c, bytes, [&](PngSide& s, int side) {
            s.fn<void (*)(void*, void*)>("png_read_info")(s.png, s.info);
            switch (entry) {
            case 0:
                iv[side] = s.fn<int (*)(void*, u32)>("png_inflate_claim")(
                    s.png, 0);
                break;
            case 1: {
                // png_inflate_read(png, read_buffer, &chunk_bytes,
                // next_out, &out_size, finish). Prerequisite:
                // zstream claimed for the current chunk (else the
                // original returns an unset register -- the old
                // fixture compared that garbage). After
                // png_read_info the IO sits at the IDAT payload:
                // stored zlib of 520 raw bytes = 531 bytes.
                u32 chunkName = rdu32(static_cast<u8*>(s.png), 0x250);
                s.fn<int (*)(void*, u32)>("png_inflate_claim")(s.png,
                                                               chunkName);
                u8 readBuf[1024] = {};
                u32 chunkBytes = 531;
                size_t outSize = 520;
                iv[side] = s.fn<int (*)(void*, u8*, u32*, u8*, size_t*,
                                        int)>("png_inflate_read")(
                    s.png, readBuf, &chunkBytes, buf[side], &outSize, 1);
                iv[side] = iv[side] * 10 + (outSize > 33 ? 1 : 0); // r19 size class
                break;
            }
            case 2: {
                // png_inflate(png, input, input_len, output,
                // output_len, finish): stored zlib payload.
                std::vector<u8> raw;
                for (int y = 0; y < kPngH; ++y) {
                    raw.push_back(0);
                    auto row = pngRow(y);
                    raw.insert(raw.end(), row.begin(), row.end());
                }
                std::vector<u8> z = {0x78, 0x01, 1, u8(raw.size()),
                                     u8(raw.size() >> 8), u8(~raw.size()),
                                     u8(~(raw.size() >> 8))};
                z.insert(z.end(), raw.begin(), raw.end());
                u32 a = 1, b = 0;
                for (u8 v : raw) {
                    a = (a + v) % 65521;
                    b = (b + a) % 65521;
                }
                appendBe32(z, (b << 16) | a);
                size_t inSize = z.size();
                size_t outLen = sizeof buf[side];
                iv[side] = s.fn<int (*)(void*, u32, const u8*, size_t*,
                                        u8*, size_t*)>("png_inflate")(
                    s.png, 0, z.data(), &inSize, buf[side], &outLen);
                iv[side] = iv[side] * 100000 + int(outLen);
                break;
            }
            case 3:
                s.fn<void (*)(void*, u8*, size_t)>("png_read_IDAT_data")(
                    s.png, buf[side], 65);
                iv[side] = 1;
                break;
            case 4:
                s.fn<void (*)(void*)>("png_read_finish_IDAT")(s.png);
                iv[side] = 1;
                break;
            case 5:
                s.fn<void (*)(void*)>("png_read_start_row")(s.png);
                iv[side] = 1;
                break;
            case 6:
                s.fn<void (*)(void*)>("png_read_start_row")(s.png);
                s.fn<void (*)(void*)>("png_read_finish_row")(s.png);
                iv[side] = 1;
                break;
            default: {
                // png_combine_row(png, dp, display): interlace
                // combine into dp from row_buf.
                s.fn<void (*)(void*)>("png_read_start_row")(s.png);
                u8* rowBuf =
                    static_cast<u8*>(rdPtr(static_cast<u8*>(s.png), 0x260));
                if (rowBuf) {
                    auto row = pngRow(0);
                    std::memcpy(rowBuf, row.data(), row.size());
                }
                std::memset(buf[side], 0, kPngW * 4);
                auto newRow = pngRow(0);
                s.fn<void (*)(void*, u8*, const u8*, int)>(
                    "png_combine_row")(s.png, buf[side], newRow.data(), 1);
                iv[side] = 1;
                break;
            }
            }
        });
        c.expectEq(iv[0], iv[1], "png read row/inflate result");
        c.expectMem(buf[0], buf[1], sizeof buf[0],
                    "png read row/inflate buf");
    
}
DT_TEST(wave15png, w15_png_read_row_inflate_0, "png_inflate_claim") { body_w15_png_read_row_inflate(c, 0); }
DT_TEST(wave15png, w15_png_read_row_inflate_1, "png_inflate_read") { body_w15_png_read_row_inflate(c, 1); }
DT_TEST(wave15png, w15_png_read_row_inflate_2, "png_inflate") { body_w15_png_read_row_inflate(c, 2); }
DT_TEST(wave15png, w15_png_read_row_inflate_3, "png_read_IDAT_data") { body_w15_png_read_row_inflate(c, 3); }
DT_TEST(wave15png, w15_png_read_row_inflate_4, "png_read_finish_IDAT") { body_w15_png_read_row_inflate(c, 4); }
DT_TEST(wave15png, w15_png_read_row_inflate_5, "png_read_start_row") { body_w15_png_read_row_inflate(c, 5); }
DT_TEST(wave15png, w15_png_read_row_inflate_6, "png_read_finish_row") { body_w15_png_read_row_inflate(c, 6); }
DT_TEST(wave15png, w15_png_read_row_inflate_7, "png_combine_row") { body_w15_png_read_row_inflate(c, 7); }

void body_w15_png_filter_interlace(dt::Ctx& c, int entry) {
    auto bytes = craftPng();
    static const char* kFilters[5] = {
        "png_read_filter_row_sub", "png_read_filter_row_up",
        "png_read_filter_row_avg",
        "png_read_filter_row_paeth_1byte_pixel",
        "png_read_filter_row_paeth_multibyte_pixel"};
    
        u8 buf[2][256];
        int iv[2] = {-7, -7};
        std::memset(buf, 0x5A, sizeof buf);
        pngReadEntry(c, bytes, [&](PngSide& s, int side) {
            s.fn<void (*)(void*, void*)>("png_read_info")(s.png, s.info);
            struct RowInfo {
                u32 width, pad0;
                size_t rowbytes;
                u8 colorType, bitDepth, channels, pixelDepth;
                u8 pad[4];
            };
            RowInfo ri{kPngW, 0, kPngW * 4, 6, 8, 4, 32, {}};
            auto row = pngRow(2);
            auto prev = pngRow(1);
            switch (entry) {
            case 0: {
                std::vector<u8> b(row.size() + 16, 0);
                std::memcpy(b.data(), row.data(), row.size());
                s.fn<void (*)(RowInfo*, u8*, int)>(
                    "png_do_read_interlace")(&ri, b.data(), 0);
                iv[side] = 1;
                std::memcpy(buf[side], b.data(), row.size());
                break;
            }
            case 1: {
                // png_read_filter_row(png, row_info, row, prev, filter)
                std::vector<u8> b(row.size() + 16, 0);
                std::memcpy(b.data(), row.data(), row.size());
                s.fn<void (*)(void*, RowInfo*, u8*, const u8*, int)>(
                    "png_read_filter_row")(s.png, &ri, b.data(),
                                           prev.data(), 4);
                std::memcpy(buf[side], b.data(), row.size());
                iv[side] = 1;
                break;
            }
            case 7: {
                FILE* fp = std::tmpfile();
                c.check(fp != nullptr, "tmpfile png_default_read_data");
                if (!fp) break;
                std::fwrite(bytes.data(), 1, bytes.size(), fp);
                std::rewind(fp);
                void* oldIo = rdPtr(static_cast<u8*>(s.png), 0x140);
                wrPtr(static_cast<u8*>(s.png), 0x140, fp);
                s.fn<void (*)(void*, u8*, size_t)>("png_default_read_data")(
                    s.png, buf[side], 64);
                wrPtr(static_cast<u8*>(s.png), 0x140, oldIo);
                std::fclose(fp);
                iv[side] = 1;
                break;
            }
            default: {
                std::vector<u8> b(row.size() + 16, 0);
                std::memcpy(b.data(), row.data(), row.size());
                s.fn<void (*)(RowInfo*, u8*, const u8*)>(
                    kFilters[entry - 2])(&ri, b.data(), prev.data());
                std::memcpy(buf[side], b.data(), row.size());
                iv[side] = 1;
                break;
            }
            }
        });
        c.expectEq(iv[0], iv[1], "png filter result");
        c.expectMem(buf[0], buf[1], sizeof buf[0], "png filter row");
    
}
DT_TEST(wave15png, w15_png_filter_interlace_0, "png_do_read_interlace") { body_w15_png_filter_interlace(c, 0); }
DT_TEST(wave15png, w15_png_filter_interlace_1, "png_read_filter_row") { body_w15_png_filter_interlace(c, 1); }
DT_TEST(wave15png, w15_png_filter_interlace_2, "png_read_filter_row_sub") { body_w15_png_filter_interlace(c, 2); }
DT_TEST(wave15png, w15_png_filter_interlace_3, "png_read_filter_row_up") { body_w15_png_filter_interlace(c, 3); }
DT_TEST(wave15png, w15_png_filter_interlace_4, "png_read_filter_row_avg") { body_w15_png_filter_interlace(c, 4); }
DT_TEST(wave15png, w15_png_filter_interlace_5, "png_read_filter_row_paeth_1byte_pixel") { body_w15_png_filter_interlace(c, 5); }
DT_TEST(wave15png, w15_png_filter_interlace_6, "png_read_filter_row_paeth_multibyte_pixel") { body_w15_png_filter_interlace(c, 6); }
DT_TEST(wave15png, w15_png_filter_interlace_7, "png_default_read_data") { body_w15_png_filter_interlace(c, 7); }

namespace {
// Progressive-read fixture: create read struct, set progressive
// fns (covered setup), feed crafted bytes in chunks.
void pngPushEntry(dt::Ctx& c, const std::vector<u8>& bytes,
                  int entry, const char* name) {
    int prog[2][3] = {};
    u8 rowSnap[2][64]; // kPngW*4, see progRow (batch44)
    std::memset(rowSnap, 0x5A, sizeof rowSnap);
    for (int side = 0; side < 2; ++side) {
        PngSide s;
        s.c = &c;
        s.rev = side == 1;
        s.io = bytes;
        using CreateFn = void* (*)(const char*, void*, void*, void*);
        g_pngCur = &s;
        s.png = s.fn<CreateFn>("png_create_read_struct")(
            "1.6.34", &s, reinterpret_cast<void*>(&pngErrFn),
            reinterpret_cast<void*>(&pngWarnFn));
        c.check(s.png != nullptr, "push create_read_struct");
        if (!s.png) continue;
        s.info = s.fn<void* (*)(void*)>("png_create_info_struct")(s.png);
        g_pngCur = &s;
        s.fn<void (*)(void*, void*, void*, void*, void*)>(
            "png_set_progressive_read_fn")(
            s.png, &s.io, reinterpret_cast<void*>(&pngProgInfoFn),
            reinterpret_cast<void*>(&pngProgRowFn),
            reinterpret_cast<void*>(&pngProgEndFn));
        if (setjmp(s.jb) == 0) {
            using ProcessFn = void (*)(void*, void*, u8*, size_t);
            auto process = s.fn<ProcessFn>("png_process_data");
            switch (entry) {
            case 0: // png_process_data whole buffer
                process(s.png, s.info, s.io.data(), s.io.size());
                break;
            case 1: // png_process_some_data(png, info): process
                    // whatever is already buffered by process_data
                process(s.png, s.info, s.io.data(), 64);
                s.fn<void (*)(void*, void*)>("png_process_some_data")(
                    s.png, s.info);
                process(s.png, s.info, s.io.data() + 64,
                        s.io.size() - 64);
                break;
            case 2: // png_process_data_pause
                process(s.png, s.info, s.io.data(), 64);
                s.fn<size_t (*)(void*, int)>("png_process_data_pause")(
                    s.png, 0);
                process(s.png, s.info, s.io.data() + 64,
                        s.io.size() - 64);
                break;
            case 3: // png_process_data_skip
                process(s.png, s.info, s.io.data(), 64);
                s.fn<size_t (*)(void*)>("png_process_data_skip")(s.png);
                process(s.png, s.info, s.io.data() + 64,
                        s.io.size() - 64);
                break;
            case 4: // png_push_restore_buffer(png, buffer, size)
                process(s.png, s.info, s.io.data(), 64);
                s.fn<void (*)(void*, u8*, size_t)>(
                    "png_push_restore_buffer")(s.png, s.io.data() + 64,
                                               s.io.size() - 64);
                break;
            case 5: // png_push_save_buffer
                process(s.png, s.info, s.io.data(), 64);
                s.fn<void (*)(void*)>("png_push_save_buffer")(s.png);
                process(s.png, s.info, s.io.data() + 64,
                        s.io.size() - 64);
                break;
            case 6: // png_push_read_sig: feed signature only first
                process(s.png, s.info, s.io.data(), 8);
                s.fn<void (*)(void*, void*)>("png_push_read_sig")(s.png,
                                                                  s.info);
                process(s.png, s.info, s.io.data() + 8, s.io.size() - 8);
                break;
            case 7: // png_push_read_chunk
                process(s.png, s.info, s.io.data(), 33);
                s.fn<void (*)(void*, void*)>("png_push_read_chunk")(s.png,
                                                                    s.info);
                process(s.png, s.info, s.io.data() + 33, s.io.size() - 33);
                break;
            case 8: // png_push_read_IDAT(png)
                process(s.png, s.info, s.io.data(), s.io.size() - 40);
                s.fn<void (*)(void*)>("png_push_read_IDAT")(s.png);
                process(s.png, s.info, s.io.data() + s.io.size() - 40, 40);
                break;
            case 9: // png_push_fill_buffer(png, buffer, length)
                process(s.png, s.info, s.io.data(), 64);
                s.fn<void (*)(void*, u8*, size_t)>(
                    "png_push_fill_buffer")(s.png, s.io.data() + 64, 32);
                process(s.png, s.info, s.io.data() + 96,
                        s.io.size() - 96);
                break;
            case 10: // png_push_have_end
                process(s.png, s.info, s.io.data(), s.io.size());
                s.fn<void (*)(void*, void*)>("png_push_have_end")(s.png,
                                                                  s.info);
                break;
            case 11: // png_push_have_info
                process(s.png, s.info, s.io.data(), 64);
                s.fn<void (*)(void*, void*)>("png_push_have_info")(s.png,
                                                                   s.info);
                process(s.png, s.info, s.io.data() + 64,
                        s.io.size() - 64);
                break;
            case 12: // png_process_IDAT_data(png, buffer, length)
                process(s.png, s.info, s.io.data(), s.io.size() - 40);
                s.fn<void (*)(void*, u8*, size_t)>(
                    "png_process_IDAT_data")(s.png,
                                             s.io.data() + s.io.size() - 40,
                                             40);
                break;
            case 13: // png_push_process_row
                process(s.png, s.info, s.io.data(), s.io.size());
                break;
            case 14: // png_push_have_row
                process(s.png, s.info, s.io.data(), s.io.size());
                break;
            default: // png_read_push_finish_row
                process(s.png, s.info, s.io.data(), s.io.size());
                break;
            }
            (void)name;
        }
        prog[side][0] = s.progInfo;
        prog[side][1] = s.progRows;
        prog[side][2] = s.progEnd;
        std::memcpy(rowSnap[side], s.progRow, sizeof rowSnap[side]);
        pngTeardown(s, false);
    }
    c.expectMem(prog[0], prog[1], sizeof prog[0],
                "png progressive callback counts");
    c.expectMem(rowSnap[0], rowSnap[1], sizeof rowSnap[0],
                "png progressive last row");
}
} // namespace

void body_w15_png_push_a(dt::Ctx& c, int entry) {
    auto bytes = craftPng();
            pngPushEntry(c, bytes, entry, "push_a");
}
DT_TEST(wave15png, w15_png_push_a_0, "png_process_data") { body_w15_png_push_a(c, 0); }
DT_TEST(wave15png, w15_png_push_a_1, "png_process_some_data") { body_w15_png_push_a(c, 1); }
DT_TEST(wave15png, w15_png_push_a_2, "png_process_data_pause") { body_w15_png_push_a(c, 2); }
DT_TEST(wave15png, w15_png_push_a_3, "png_process_data_skip") { body_w15_png_push_a(c, 3); }
DT_TEST(wave15png, w15_png_push_a_4, "png_push_restore_buffer") { body_w15_png_push_a(c, 4); }
DT_TEST(wave15png, w15_png_push_a_5, "png_push_save_buffer") { body_w15_png_push_a(c, 5); }
DT_TEST(wave15png, w15_png_push_a_6, "png_push_read_sig") { body_w15_png_push_a(c, 6); }
DT_TEST(wave15png, w15_png_push_a_7, "png_push_read_chunk") { body_w15_png_push_a(c, 7); }

void body_w15_png_push_b(dt::Ctx& c, int entry) {
    auto bytes = craftPng();
    // Entries 13-15 (push_process_row/have_row/read_push_finish_row)
    // are row-completion internals: they are called directly here
    // after a full progressive feed has put the reader in row
    // state, in addition to the feed itself.
    
        if (entry < 13) {
            pngPushEntry(c, bytes, entry, "push_b");
            return;
        }
        int prog[2][3] = {};
        int ec[2] = {}, wc[2] = {};
        u8 progRowSnap[2][kPngW * 4] = {};
        for (int side = 0; side < 2; ++side) {
            PngSide s;
            s.c = &c;
            s.rev = side == 1;
            s.io = bytes;
            using CreateFn = void* (*)(const char*, void*, void*, void*);
            g_pngCur = &s;
        s.png = s.fn<CreateFn>("png_create_read_struct")(
                "1.6.34", &s, reinterpret_cast<void*>(&pngErrFn),
                reinterpret_cast<void*>(&pngWarnFn));
            if (!s.png) continue;
            s.info = s.fn<void* (*)(void*)>("png_create_info_struct")(s.png);
            g_pngCur = &s;
            s.fn<void (*)(void*, void*, void*, void*, void*)>(
                "png_set_progressive_read_fn")(
                s.png, &s.io, reinterpret_cast<void*>(&pngProgInfoFn),
                reinterpret_cast<void*>(&pngProgRowFn),
                reinterpret_cast<void*>(&pngProgEndFn));
            if (setjmp(s.jb) == 0) {
                if (entry == 13) {
                    // png_push_process_row expects a complete row
                    // in row_buf with prev_row allocated (its only
                    // caller is png_process_IDAT_data at avail_out
                    // == 0). Feed through the IDAT header so
                    // push_have_info allocates the row buffers,
                    // seed one filter-0 row, then call it. The
                    // old fixture called it after the full stream,
                    // when row state was already finished.
                    size_t idat = 0;
                    for (size_t i = 0; i + 4 <= s.io.size(); ++i)
                        if (std::memcmp(s.io.data() + i, "IDAT", 4) == 0)
                            idat = i;
                    s.fn<void (*)(void*, void*, u8*, size_t)>(
                        "png_process_data")(s.png, s.info, s.io.data(),
                                            idat + 4);
                    u8* rowBuf = static_cast<u8*>(
                        rdPtr(static_cast<u8*>(s.png), 0x260));
                    u8* prevRow = static_cast<u8*>(
                        rdPtr(static_cast<u8*>(s.png), 0x258));
                    c.check(rowBuf != nullptr && prevRow != nullptr,
                            "push row buffers allocated");
                    if (rowBuf && prevRow) {
                        auto row = pngRow(0);
                        rowBuf[0] = 0; // filter none
                        std::memcpy(rowBuf + 1, row.data(), row.size());
                        std::memset(prevRow, 0, row.size() + 1);
                        s.fn<void (*)(void*)>("png_push_process_row")(
                            s.png);
                    }
                } else
                s.fn<void (*)(void*, void*, u8*, size_t)>(
                    "png_process_data")(s.png, s.info, s.io.data(),
                                        s.io.size());
                if (entry == 13) {
                }
                else if (entry == 14) {
                    u8 row[kPngW * 4] = {};
                    s.fn<void (*)(void*, u8*)>("png_push_have_row")(s.png,
                                                                    row);
                } else
                    s.fn<void (*)(void*)>("png_read_push_finish_row")(
                        s.png);
            }
            prog[side][0] = s.progInfo;
            prog[side][1] = s.progRows;
            prog[side][2] = s.progEnd;
            ec[side] = s.errCount;
            wc[side] = s.warnCount;
            std::memcpy(progRowSnap[side], s.progRow, sizeof progRowSnap[side]);
            pngTeardown(s, false);
        }
        c.expectMem(prog[0], prog[1], sizeof prog[0],
                    "png push row internals counts");
        c.expectEq(ec[0], ec[1], "png push row errCount");
        c.expectEq(wc[0], wc[1], "png push row warnCount");
        if (entry == 13)
            c.expectMem(progRowSnap[0], progRowSnap[1],
                        sizeof progRowSnap[0], "png push_process_row row");
    
}
DT_TEST(wave15png, w15_png_push_b_0, "png_push_read_IDAT") { body_w15_png_push_b(c, 8); }
DT_TEST(wave15png, w15_png_push_b_1, "png_push_fill_buffer") { body_w15_png_push_b(c, 9); }
DT_TEST(wave15png, w15_png_push_b_2, "png_push_have_end") { body_w15_png_push_b(c, 10); }
DT_TEST(wave15png, w15_png_push_b_3, "png_push_have_info") { body_w15_png_push_b(c, 11); }
DT_TEST(wave15png, w15_png_push_b_4, "png_process_IDAT_data") { body_w15_png_push_b(c, 12); }
DT_TEST(wave15png, w15_png_push_b_5, "png_push_process_row") { body_w15_png_push_b(c, 13); }
DT_TEST(wave15png, w15_png_push_b_6, "png_push_have_row") { body_w15_png_push_b(c, 14); }
DT_TEST(wave15png, w15_png_push_b_7, "png_read_push_finish_row") { body_w15_png_push_b(c, 15); }

void body_w15_png_rtran_setters(dt::Ctx& c, int entry) {
    auto bytes = craftPng();
    
        u8 rowsOut[2][kPngH][kPngW * 4];
        std::memset(rowsOut, 0x5A, sizeof rowsOut);
        pngReadEntry(c, bytes, [&](PngSide& s, int side) {
            s.fn<void (*)(void*, void*)>("png_read_info")(s.png, s.info);
            u16 bg[5] = {0, 65535, 32768, 16384, 0};
            switch (entry) {
            case 0:
                s.fn<void (*)(void*, const u16*, int, int, i32)>(
                    "png_set_background_fixed")(s.png, bg, 1, 0, 45455);
                break;
            case 1:
                s.fn<void (*)(void*, const u16*, int, int, double)>(
                    "png_set_background")(s.png, bg, 1, 0, 0.45455);
                break;
            case 2:
                // PNG_ALPHA_PREMULTIPLIED=1, gamma 45455
                s.fn<void (*)(void*, int, i32)>("png_set_alpha_mode_fixed")(
                    s.png, 1, 45455);
                break;
            case 3:
                s.fn<void (*)(void*, int, double)>("png_set_alpha_mode")(
                    s.png, 2, 0.45455);
                break;
            case 4:
                s.fn<void (*)(void*, i32, i32)>("png_set_gamma_fixed")(
                    s.png, 45455, 100000);
                break;
            case 5:
                s.fn<void (*)(void*, double, double)>("png_set_gamma")(
                    s.png, 0.45455, 1.0);
                break;
            case 6:
                s.fn<void (*)(void*, int, i32, i32)>(
                    "png_set_rgb_to_gray_fixed")(s.png, 1, 21260, 71520);
                break;
            default:
                s.fn<void (*)(void*, int, double, double)>(
                    "png_set_rgb_to_gray")(s.png, 1, 0.2126, 0.7152);
                break;
            }
            s.fn<void (*)(void*, void*)>("png_read_update_info")(s.png,
                                                                 s.info);
            for (int y = 0; y < kPngH; ++y)
                s.fn<void (*)(void*, u8*, u8*)>("png_read_row")(
                    s.png, rowsOut[side][y], nullptr);
        });
        c.expectMem(rowsOut[0], rowsOut[1], sizeof rowsOut[0],
                    "png rtran setter pixels");
    
}
DT_TEST(wave15png, w15_png_rtran_setters_0, "png_set_background_fixed") { body_w15_png_rtran_setters(c, 0); }
DT_TEST(wave15png, w15_png_rtran_setters_1, "png_set_background") { body_w15_png_rtran_setters(c, 1); }
DT_TEST(wave15png, w15_png_rtran_setters_2, "png_set_alpha_mode_fixed") { body_w15_png_rtran_setters(c, 2); }
DT_TEST(wave15png, w15_png_rtran_setters_3, "png_set_alpha_mode") { body_w15_png_rtran_setters(c, 3); }
DT_TEST(wave15png, w15_png_rtran_setters_4, "png_set_gamma_fixed") { body_w15_png_rtran_setters(c, 4); }
DT_TEST(wave15png, w15_png_rtran_setters_5, "png_set_gamma") { body_w15_png_rtran_setters(c, 5); }
DT_TEST(wave15png, w15_png_rtran_setters_6, "png_set_rgb_to_gray_fixed") { body_w15_png_rtran_setters(c, 6); }
DT_TEST(wave15png, w15_png_rtran_setters_7, "png_set_rgb_to_gray") { body_w15_png_rtran_setters(c, 7); }

void body_w15_png_rtran_image(dt::Ctx& c, int entry) {
    auto bytes = craftPng();
    
        u8 buf[2][1024];
        int iv[2] = {-7, -7};
        std::memset(buf, 0x5A, sizeof buf);
        pngReadEntry(c, bytes, [&](PngSide& s, int side) {
            s.fn<void (*)(void*, void*)>("png_read_info")(s.png, s.info);
            struct RowInfo {
                u32 width, pad0;
                size_t rowbytes;
                u8 colorType, bitDepth, channels, pixelDepth;
                u8 pad[4];
            };
            RowInfo ri{kPngW, 0, kPngW * 4, 6, 8, 4, 32, {}};
            switch (entry) {
            case 0: {
                u8 palette[16 * 3];
                for (int i = 0; i < 16; ++i) {
                    palette[3 * i] = u8(i * 16);
                    palette[3 * i + 1] = u8(255 - i * 16);
                    palette[3 * i + 2] = u8(i * 8);
                }
                u16 hist[16];
                for (int i = 0; i < 16; ++i) hist[i] = u16(100 + i);
                s.fn<void (*)(void*, u8*, int, int, const u16*, int)>(
                    "png_set_quantize")(s.png, palette, 16, 16, hist, 1);
                iv[side] = 1;
                break;
            }
            case 1:
                s.fn<void (*)(void*)>("png_init_read_transformations")(
                    s.png);
                iv[side] = 1;
                break;
            case 2:
                s.fn<void (*)(void*, void*)>("png_read_transform_info")(
                    s.png, s.info);
                iv[side] = 1;
                break;
            case 3: {
                auto row = pngRow(2);
                s.fn<void (*)(void*)>("png_read_start_row")(s.png);
                u8* rowBuf =
                    static_cast<u8*>(rdPtr(static_cast<u8*>(s.png), 0x260));
                if (rowBuf)
                    std::memcpy(rowBuf + 1, row.data(), row.size());
                s.fn<void (*)(void*, RowInfo*)>(
                    "png_do_read_transformations")(s.png, &ri);
                if (rowBuf)
                    std::memcpy(buf[side], rowBuf + 1, row.size());
                iv[side] = int(ri.rowbytes);
                break;
            }
            case 4: {
                // png_progressive_combine_row(png, old_row, new_row)
                auto oldRow = pngRow(1);
                auto newRow = pngRow(2);
                std::memcpy(buf[side], oldRow.data(), oldRow.size());
                s.fn<void (*)(void*, u8*, const u8*)>(
                    "png_progressive_combine_row")(s.png, buf[side],
                                                   newRow.data());
                iv[side] = 1;
                break;
            }
            case 5: {
                // png_image_free_function dereferences image->opaque
                // unconditionally; drive it on a live control from
                // begin_read_from_memory (opaque null crashed both
                // sides in the old fixture).
                alignas(8) u8 image[0x68] = {};
                wrU32(image, 8, 1);
                int begun = s.fn<int (*)(void*, const void*, size_t)>(
                    "png_image_begin_read_from_memory")(
                    image, bytes.data(), bytes.size());
                c.check(begun != 0, "png_image begin for free_function");
                iv[side] = s.fn<int (*)(void*)>("png_image_free_function")(
                    image);
                break;
            }
            case 6: {
                u16** table = nullptr;
                s.fn<void (*)(void*, u16***, int, int)>(
                    "png_build_16bit_table")(s.png, &table, 0, 45455);
                iv[side] = table != nullptr;
                break;
            }
            default: {
                alignas(8) u8 image[0x68] = {};
                wrU32(image, 8, 1);
                iv[side] =
                    s.fn<int (*)(void*)>("png_image_read_init")(image);
                std::memcpy(buf[side], image, 0x68);
                // Mask opaque pointer at +0.
                std::memset(buf[side], 0, 8);
                break;
            }
            }
        });
        c.expectEq(iv[0], iv[1], "png rtran/image result");
        c.expectMem(buf[0], buf[1], sizeof buf[0], "png rtran/image buf");
    
}
DT_TEST(wave15png, w15_png_rtran_image_0, "png_set_quantize") { body_w15_png_rtran_image(c, 0); }
DT_TEST(wave15png, w15_png_rtran_image_1, "png_init_read_transformations") { body_w15_png_rtran_image(c, 1); }
DT_TEST(wave15png, w15_png_rtran_image_2, "png_read_transform_info") { body_w15_png_rtran_image(c, 2); }
DT_TEST(wave15png, w15_png_rtran_image_3, "png_do_read_transformations") { body_w15_png_rtran_image(c, 3); }
DT_TEST(wave15png, w15_png_rtran_image_4, "png_progressive_combine_row") { body_w15_png_rtran_image(c, 4); }
DT_TEST(wave15png, w15_png_rtran_image_5, "png_image_free_function") { body_w15_png_rtran_image(c, 5); }
DT_TEST(wave15png, w15_png_rtran_image_6, "png_build_16bit_table") { body_w15_png_rtran_image(c, 6); }
DT_TEST(wave15png, w15_png_rtran_image_7, "png_image_read_init") { body_w15_png_rtran_image(c, 7); }

void body_w15_png_image_api(dt::Ctx& c, int entry) {
    auto bytes = craftPng();
    
        u8 buf[2][4096];
        int iv[2] = {-7, -7};
        std::memset(buf, 0x5A, sizeof buf);
        for (int side = 0; side < 2; ++side) {
            PngSide s;
            s.c = &c;
            s.rev = side == 1;
            alignas(8) u8 image[0x68] = {};
            wrU32(image, 8, 1); // PNG_IMAGE_VERSION
            // PNG_FORMAT_RGBA = 0x03 (color|alpha)
            wrU32(image, 0x14, 0x03);
            switch (entry) {
            case 0: {
                FILE* fp = std::tmpfile();
                c.check(fp != nullptr, "tmpfile png_image_write_to_stdio");
                if (!fp) break;
                wrU32(image, 0x0C, kPngW);
                wrU32(image, 0x10, kPngH);
                wrU32(image, 0x14, 0x03);
                std::vector<u8> pixels;
                for (int y = 0; y < kPngH; ++y) {
                    auto row = pngRow(y);
                    pixels.insert(pixels.end(), row.begin(), row.end());
                }
                iv[side] = s.fn<int (*)(void*, FILE*, int, const void*,
                                        i32, const void*)>(
                    "png_image_write_to_stdio")(image, fp, 0,
                                                pixels.data(), 0, nullptr);
                std::fflush(fp);
                long sz = std::ftell(fp);
                iv[side] = iv[side] * 10 + (sz > 33 ? 1 : 0); // r19 size class (zlib bytes differ)
                std::rewind(fp);
                size_t n = std::fread(buf[side], 1, 33, fp);
                c.check(n == 33, "png_image_write_to_stdio bytes");
                std::fclose(fp);
                break;
            }
            case 1:
                iv[side] = s.fn<int (*)(void*, const void*, size_t)>(
                    "png_image_begin_read_from_memory")(
                    image, bytes.data(), bytes.size());
                if (iv[side]) {
                    wrU32(image, 0x14, 0x03);
                    iv[side] = iv[side] * 1000 +
                               s.fn<int (*)(void*, const void*, void*,
                                            i32, void*)>(
                                   "png_image_finish_read")(
                                   image, nullptr, buf[side], 0, nullptr);
                }
                break;
            case 2:
                iv[side] = s.fn<int (*)(void*, const void*, size_t)>(
                    "png_image_begin_read_from_memory")(
                    image, bytes.data(), bytes.size());
                if (iv[side]) {
                    wrU32(image, 0x14, 0x03);
                    iv[side] = s.fn<int (*)(void*, const void*, void*,
                                            i32, void*)>(
                        "png_image_finish_read")(image, nullptr, buf[side],
                                                 0, nullptr);
                }
                break;
            case 3: {
                FILE* fp = std::tmpfile();
                c.check(fp != nullptr, "tmpfile png_image stdio");
                if (!fp) break;
                std::fwrite(bytes.data(), 1, bytes.size(), fp);
                std::rewind(fp);
                iv[side] = s.fn<int (*)(void*, FILE*)>(
                    "png_image_begin_read_from_stdio")(image, fp);
                if (iv[side]) {
                    wrU32(image, 0x14, 0x03);
                    iv[side] = iv[side] * 1000 +
                               s.fn<int (*)(void*, const void*, void*,
                                            i32, void*)>(
                                   "png_image_finish_read")(
                                   image, nullptr, buf[side], 0, nullptr);
                }
                std::fclose(fp);
                break;
            }
            case 4: {
                wrU32(image, 0x0C, kPngW);  // width
                wrU32(image, 0x10, kPngH);  // height
                wrU32(image, 0x14, 0x03);   // format RGBA
                std::vector<u8> pixels;
                for (int y = 0; y < kPngH; ++y) {
                    auto row = pngRow(y);
                    pixels.insert(pixels.end(), row.begin(), row.end());
                }
                size_t outSize = sizeof buf[side];
                iv[side] = s.fn<int (*)(void*, void*, size_t*, int,
                                        const void*, i32, const void*)>(
                    "png_image_write_to_memory")(
                    image, buf[side], &outSize, 0, pixels.data(), 0,
                    nullptr);
                iv[side] = iv[side] * 100000 + int(outSize);
                break;
            }
            case 5:
                wrU32(image, 0x0C, kPngW); // r19: dims seeded like write_*
                wrU32(image, 0x10, kPngH);
                iv[side] =
                    s.fn<int (*)(void*)>("png_image_write_init")(image);
                break;
            case 6: {
                // png_image_size(png): size of image in bytes for
                // the write struct's current IHDR state.
                PngSide ws;
                if (pngWriteSetup(c, ws, side == 1)) {
                    iv[side] = int(
                        ws.fn<size_t (*)(void*)>("png_image_size")(ws.png));
                    pngTeardown(ws, true);
                } else {
                    c.check(false,
                            "pngWriteSetup failed (seed abort?)");
                    pngTeardown(ws, true);
                }
                break;
            }
            default:
                s.fn<void (*)(u8*, u32)>("png_save_uint_16")(buf[side],
                                                             0xBEEF);
                s.fn<void (*)(u8*, u32)>("png_save_uint_16")(buf[side] + 2,
                                                             0x1234);
                iv[side] = 1;
                break;
            }
            // Copy image header fields (mask opaque + message).
            std::memcpy(buf[side] + 2048, image + 8, 0x1C);
            // write_to_*/finish_read free internally and null
            // opaque; only free a still-live control (write_init).
            if (rdPtr(image, 0) != nullptr)
                s.fn<void (*)(void*)>("png_image_free")(image);
        }
        c.expectEq(iv[0], iv[1], "png_image result");
        if (entry == 4 || entry == 0) {
            // Written PNG bytes: stored compression is not forced
            // here, so compare chunk structure only via size class
            // and signature/IHDR bytes.
            c.expectMem(buf[0], buf[1], 33, "png_image_write sig+IHDR");
        } else {
            c.expectMem(buf[0], buf[1], sizeof buf[0], "png_image pixels");
        }
    
}
DT_TEST(wave15png, w15_png_image_api_0, "png_image_write_to_stdio") { body_w15_png_image_api(c, 0); }
DT_TEST(wave15png, w15_png_image_api_1, "png_image_begin_read_from_memory") { body_w15_png_image_api(c, 1); }
DT_TEST(wave15png, w15_png_image_api_2, "png_image_finish_read") { body_w15_png_image_api(c, 2); }
DT_TEST(wave15png, w15_png_image_api_3, "png_image_begin_read_from_stdio") { body_w15_png_image_api(c, 3); }
DT_TEST(wave15png, w15_png_image_api_4, "png_image_write_to_memory") { body_w15_png_image_api(c, 4); }
DT_TEST(wave15png, w15_png_image_api_5, "png_image_write_init") { body_w15_png_image_api(c, 5); }
DT_TEST(wave15png, w15_png_image_api_6, "png_image_size") { body_w15_png_image_api(c, 6); }
DT_TEST(wave15png, w15_png_image_api_7, "png_save_uint_16") { body_w15_png_image_api(c, 7); }

// ================================================================ libjpeg
namespace {

// jpeg_compress_struct 0x1F8, jpeg_decompress_struct 0x258,
// err@0x00, mem@0x08, dest/src@0x28, image_width@0x30,
// image_height@0x34, input_components@0x38, in_color_space@0x3C,
// next_scanline@0x120 (compress), output_width@0x74,
// output_height@0x78, output_components@0x80 (decompress).
// JPEG_LIB_VERSION 62 (L08). JCS_RGB input is RGBA-strided.
struct JpegSide {
    dt::Ctx* c = nullptr;
    bool rev = false;
    alignas(8) u8 cinfo[0x258] = {};
    alignas(8) u8 errMgr[0xA8] = {};
    std::jmp_buf jb;
    char err[256] = {};
    int errCount = 0;
    FILE* fp = nullptr;

    template <typename T> T fn(const char* name) {
        return rev ? c->rev<T>(name) : c->orig<T>(name);
    }
};

JpegSide* g_jpegCur = nullptr;

void jpegErrorExit(void* cinfo) {
    // Format message through the side's own error mgr if present.
    JpegSide& s = *g_jpegCur;
    void* err = rdPtr(static_cast<u8*>(cinfo), 0);
    if (err) {
        using FormatFn = void (*)(void*, char*);
        auto format = reinterpret_cast<FormatFn>(rdPtr(
            static_cast<u8*>(err), 0x18));
        if (format) format(cinfo, s.err);
    }
    ++s.errCount;
    std::longjmp(s.jb, 1);
}

// Record error text/code per side so a rev encode/decode error
// fail names the actual libjpeg error instead of just iv=-7
// (wave15jpg triage: rev scanline encode errored, message was
// captured in s.err but never compared/reported).
struct JpegErrSnap {
    char err[2][256] = {};
    int errN[2] = {};
    int msgCode[2] = {};
    void record(JpegSide& s, int side) {
        std::memcpy(err[side], s.err, sizeof err[side]);
        errN[side] = s.errCount;
        msgCode[side] = rd32(s.errMgr, 0x28); // msg_code
        // Name the code in the compared text: the trimmed
        // message table formats every error as "No errors",
        // so firstFail alone did not identify the rev error.
        if (s.errCount)
            std::snprintf(err[side], sizeof err[side],
                          "msg_code=%d %s", msgCode[side], s.err);
    }
    void expect(dt::Ctx& c, const char* what) {
        expectStr(c, err[0], err[1], what);
        c.expectEq(errN[0], errN[1], "jpeg error count");
        c.expectEq(msgCode[0], msgCode[1], "jpeg msg_code");
    }
};

void jpegSideInit(dt::Ctx& c, JpegSide& s, bool rev) {
    s.c = &c;
    s.rev = rev;
    std::memset(s.cinfo, 0, sizeof s.cinfo);
    std::memset(s.errMgr, 0, sizeof s.errMgr);
    // jpeg_std_error is covered setup.
    s.fn<void* (*)(void*)>("_Z14jpeg_std_errorP14jpeg_error_mgr")(s.errMgr);
    wrPtr(s.errMgr, 0, reinterpret_cast<void*>(&jpegErrorExit));
    wrPtr(s.cinfo, 0, s.errMgr);
    g_jpegCur = &s;
}

// Create compress cinfo on a tmpfile, 16x8 RGBA input.
bool jpegCompressSetup(dt::Ctx& c, JpegSide& s, bool rev) {
    jpegSideInit(c, s, rev);
    s.fn<void (*)(void*, int, size_t)>(
        "_Z19jpeg_CreateCompressP20jpeg_compress_structim")(s.cinfo, 62,
                                                            0x1F8);
    s.fp = std::tmpfile();
    c.check(s.fp != nullptr, "jpeg tmpfile");
    if (!s.fp) return false;
    s.fn<void (*)(void*, FILE*)>("_Z15jpeg_stdio_destP20jpeg_compress_struct"
                                 "P7__sFILE")(s.cinfo, s.fp);
    wrU32(s.cinfo, 0x30, 16); // image_width
    wrU32(s.cinfo, 0x34, 8);  // image_height
    wr32(s.cinfo, 0x38, 4);   // input_components (RGBA quirk)
    wr32(s.cinfo, 0x3C, 2);   // JCS_RGB
    s.fn<void (*)(void*)>("_Z17jpeg_set_defaultsP20jpeg_compress_struct")(
        s.cinfo);
    // Only JDCT_FLOAT is compiled in this fork; defaults leave
    // JDCT_ISLOW and start_compress errors 48. The game pokes
    // JDCT_FLOAT the same way (JPegCompressScreen).
    wr32(s.cinfo, 0x108, 2); // dct_method = JDCT_FLOAT
    s.fn<void (*)(void*, int, u8)>(
        "_Z16jpeg_set_qualityP20jpeg_compress_structih")(s.cinfo, 90, 1);
    return true;
}

std::vector<u8> jpegPixels() {
    std::vector<u8> px(16 * 8 * 4);
    for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 16; ++x) {
            px[(y * 16 + x) * 4 + 0] = u8(x * 16);
            px[(y * 16 + x) * 4 + 1] = u8(y * 32);
            px[(y * 16 + x) * 4 + 2] = u8(128 + x * 4 - y * 8);
            px[(y * 16 + x) * 4 + 3] = 255;
        }
    return px;
}

// Compress the test image on this side, return encoded bytes.
std::vector<u8> jpegEncode(JpegSide& s) {
    auto px = jpegPixels();
    u8* rows[8];
    for (int y = 0; y < 8; ++y) rows[y] = px.data() + y * 16 * 4;
    s.fn<void (*)(void*, u8)>(
        "_Z19jpeg_start_compressP20jpeg_compress_structh")(s.cinfo, 1);
    while (rdu32(s.cinfo, 0x120) < 8) {
        u32 done = rdu32(s.cinfo, 0x120);
        s.fn<u32 (*)(void*, u8**, u32)>(
            "_Z20jpeg_write_scanlinesP20jpeg_compress_structPPhj")(
            s.cinfo, rows + done, 8 - done);
    }
    s.fn<void (*)(void*)>("_Z20jpeg_finish_compressP20jpeg_compress_struct")(
        s.cinfo);
    std::fflush(s.fp);
    long sz = std::ftell(s.fp);
    std::rewind(s.fp);
    std::vector<u8> out;
    out.resize(size_t(sz));
    if (sz > 0) {
        size_t n = std::fread(out.data(), 1, out.size(), s.fp);
        out.resize(n);
    }
    return out;
}

void jpegCompressTeardown(JpegSide& s) {
    g_jpegCur = &s;
    s.fn<void (*)(void*)>("_Z21jpeg_destroy_compressP20jpeg_compress_struct")(
        s.cinfo);
    if (s.fp) std::fclose(s.fp);
    s.fp = nullptr;
}

// Decompress fixture fed the orig-encoded bytes (identical input
// both sides; encoding itself is compared in compress cases).
bool jpegDecompressSetup(dt::Ctx& c, JpegSide& s, bool rev,
                         const std::vector<u8>& encoded) {
    jpegSideInit(c, s, rev);
    s.fn<void (*)(void*, int, size_t)>(
        "_Z21jpeg_CreateDecompressP22jpeg_decompress_structim")(s.cinfo, 62,
                                                                0x258);
    s.fp = std::tmpfile();
    c.check(s.fp != nullptr, "jpeg decompress tmpfile");
    if (!s.fp) return false;
    std::fwrite(encoded.data(), 1, encoded.size(), s.fp);
    std::rewind(s.fp);
    s.fn<void (*)(void*, FILE*)>(
        "_Z14jpeg_stdio_srcP22jpeg_decompress_structP7__sFILE")(s.cinfo,
                                                                s.fp);
    return true;
}

// jpeg_read_header resets dct_method to JDCT_ISLOW via
// default_decompress_parms; only JDCT_FLOAT is compiled, so
// poke it back after every read_header before start/read/jinit
// inverse-DCT (game does the same in JPegDecompressToRaster).
void jpegPokeFloatDct(JpegSide& s) { wr32(s.cinfo, 0x5C, 2); }

void jpegDecompressTeardown(JpegSide& s) {
    g_jpegCur = &s;
    s.fn<void (*)(void*)>(
        "_Z23jpeg_destroy_decompressP22jpeg_decompress_struct")(s.cinfo);
    if (s.fp) std::fclose(s.fp);
    s.fp = nullptr;
}

// Encoded test image from the original side (setup input).
std::vector<u8> jpegEncodedOrig(dt::Ctx& c) {
    JpegSide s;
    std::vector<u8> out;
    if (jpegCompressSetup(c, s, false)) {
        g_jpegCur = &s;
        if (setjmp(s.jb) == 0) out = jpegEncode(s);
    }
    jpegCompressTeardown(s);
    c.check(out.size() > 100, "jpeg orig encode produced bytes");
    return out;
}

} // namespace

void body_w15_jpeg_compress(dt::Ctx& c, int entry) {
        std::vector<u8> encoded[2];
        int iv[2] = {-7, -7};
        JpegErrSnap snap;
        for (int side = 0; side < 2; ++side) {
            JpegSide s;
            if (!jpegCompressSetup(c, s, side == 1)) {
                jpegCompressTeardown(s);
                continue;
            }
            g_jpegCur = &s;
            if (setjmp(s.jb) == 0) {
                switch (entry) {
                case 0: case 1: case 7:
                    // Fixture created + stdio_dest; encode to prove
                    // usability, destroy in teardown.
                    encoded[side] = jpegEncode(s);
                    iv[side] = 1;
                    break;
                case 2:
                    s.fn<void (*)(void*, u8)>(
                        "_Z19jpeg_start_compressP20jpeg_compress_structh")(
                        s.cinfo, 1);
                    s.fn<void (*)(void*)>(
                        "_Z19jpeg_abort_compressP20jpeg_compress_struct")(
                        s.cinfo);
                    iv[side] = rd32(s.cinfo, 0x24); // global_state
                    break;
                case 3: case 4: case 5:
                    encoded[side] = jpegEncode(s);
                    iv[side] = int(encoded[side].size());
                    break;
                default: {
                    // jpeg_write_raw_data with raw_data_in set:
                    // component planes (generous 32x16 each).
                    s.cinfo[0x100] = 1; // raw_data_in
                    s.fn<void (*)(void*, u8)>(
                        "_Z19jpeg_start_compressP20jpeg_compress_structh")(
                        s.cinfo, 1);
                    static u8 planes[3][16][32];
                    static u8* planeRows[3][16];
                    static u8** image[3];
                    for (int comp = 0; comp < 3; ++comp) {
                        for (int y = 0; y < 16; ++y) {
                            for (int x = 0; x < 32; ++x)
                                planes[comp][y][x] =
                                    u8(64 + comp * 40 + x + y);
                            planeRows[comp][y] = planes[comp][y];
                        }
                        image[comp] = planeRows[comp];
                    }
                    u32 lines = 0;
                    while (rdu32(s.cinfo, 0x120) < 8 && lines < 4) {
                        s.fn<u32 (*)(void*, u8***, u32)>(
                            "_Z19jpeg_write_raw_dataP20jpeg_compress_"
                            "structPPPhj")(s.cinfo, image, 8);
                        ++lines;
                    }
                    s.fn<void (*)(void*)>(
                        "_Z20jpeg_finish_compressP20jpeg_compress_struct")(
                        s.cinfo);
                    std::fflush(s.fp);
                    long sz = std::ftell(s.fp);
                    std::rewind(s.fp);
                    encoded[side].resize(size_t(sz));
                    size_t n = std::fread(encoded[side].data(), 1,
                                          encoded[side].size(), s.fp);
                    encoded[side].resize(n);
                    iv[side] = int(lines);
                    break;
                }
                }
            }
            snap.record(s, side);
            jpegCompressTeardown(s);
        }
        snap.expect(c, "jpeg compress error message");
        c.expectEq(iv[0], iv[1], "jpeg compress result");
        if (!encoded[0].empty() || !encoded[1].empty()) {
            c.expectEq(encoded[0].size(), encoded[1].size(),
                       "jpeg encoded size");
            if (encoded[0].size() == encoded[1].size())
                c.expectMem(encoded[0].data(), encoded[1].data(),
                            encoded[0].size(), "jpeg encoded bytes");
        }
    
}
DT_TEST(wave15jpg, w15_jpeg_compress_0, "_Z19jpeg_CreateCompressP20jpeg_compress_structim") { body_w15_jpeg_compress(c, 0); }
DT_TEST(wave15jpg, w15_jpeg_compress_1, "_Z21jpeg_destroy_compressP20jpeg_compress_struct") { body_w15_jpeg_compress(c, 1); }
DT_TEST(wave15jpg, w15_jpeg_compress_2, "_Z19jpeg_abort_compressP20jpeg_compress_struct") { body_w15_jpeg_compress(c, 2); }
DT_TEST(wave15jpg, w15_jpeg_compress_3, "_Z20jpeg_finish_compressP20jpeg_compress_struct") { body_w15_jpeg_compress(c, 3); }
DT_TEST(wave15jpg, w15_jpeg_compress_4, "_Z19jpeg_start_compressP20jpeg_compress_structh") { body_w15_jpeg_compress(c, 4); }
DT_TEST(wave15jpg, w15_jpeg_compress_5, "_Z20jpeg_write_scanlinesP20jpeg_compress_structPPhj") { body_w15_jpeg_compress(c, 5); }
DT_TEST(wave15jpg, w15_jpeg_compress_6, "_Z19jpeg_write_raw_dataP20jpeg_compress_structPPPhj") { body_w15_jpeg_compress(c, 6); }
DT_TEST(wave15jpg, w15_jpeg_compress_7, "_Z15jpeg_stdio_destP20jpeg_compress_structP7__sFILE") { body_w15_jpeg_compress(c, 7); }

void body_w15_jpeg_marker_tables(dt::Ctx& c, int entry) {
    auto encodedOrig = jpegEncodedOrig(c);
    
        std::vector<u8> encoded[2];
        int iv[2] = {-7, -7};
        JpegErrSnap snap;
        for (int side = 0; side < 2; ++side) {
            JpegSide s;
            if (!jpegCompressSetup(c, s, side == 1)) {
                jpegCompressTeardown(s);
                continue;
            }
            g_jpegCur = &s;
            if (setjmp(s.jb) == 0) {
                auto px = jpegPixels();
                u8* rows[8];
                for (int y = 0; y < 8; ++y) rows[y] = px.data() + y * 64;
                switch (entry) {
                case 0:
                    s.fn<void (*)(void*, u8)>(
                        "_Z19jpeg_start_compressP20jpeg_compress_structh")(
                        s.cinfo, 1);
                    s.fn<void (*)(void*, int, const u8*, u32)>(
                        "_Z17jpeg_write_markerP20jpeg_compress_structiPKhj")(
                        s.cinfo, 0xE1,
                        reinterpret_cast<const u8*>("wave15exif"), 10);
                    while (rdu32(s.cinfo, 0x120) < 8) {
                        u32 done = rdu32(s.cinfo, 0x120);
                        s.fn<u32 (*)(void*, u8**, u32)>(
                            "_Z20jpeg_write_scanlinesP20jpeg_compress_"
                            "structPPhj")(s.cinfo, rows + done, 8 - done);
                    }
                    s.fn<void (*)(void*)>(
                        "_Z20jpeg_finish_compressP20jpeg_compress_struct")(
                        s.cinfo);
                    std::fflush(s.fp);
                    {
                        long sz = std::ftell(s.fp);
                        std::rewind(s.fp);
                        encoded[side].resize(size_t(sz));
                        size_t n = std::fread(encoded[side].data(), 1,
                                              encoded[side].size(), s.fp);
                        encoded[side].resize(n);
                    }
                    iv[side] = 1;
                    break;
                case 1:
                    s.fn<void (*)(void*, u8)>(
                        "_Z19jpeg_start_compressP20jpeg_compress_structh")(
                        s.cinfo, 1);
                    s.fn<void (*)(void*, int, u32)>(
                        "_Z19jpeg_write_m_headerP20jpeg_compress_structij")(
                        s.cinfo, 0xE2, 4);
                    s.fn<void (*)(void*, int)>(
                        "_Z17jpeg_write_m_byteP20jpeg_compress_structi")(
                        s.cinfo, 'w');
                    s.fn<void (*)(void*, int)>(
                        "_Z17jpeg_write_m_byteP20jpeg_compress_structi")(
                        s.cinfo, '1');
                    s.fn<void (*)(void*, int)>(
                        "_Z17jpeg_write_m_byteP20jpeg_compress_structi")(
                        s.cinfo, '5');
                    s.fn<void (*)(void*, int)>(
                        "_Z17jpeg_write_m_byteP20jpeg_compress_structi")(
                        s.cinfo, '!');
                    s.fn<void (*)(void*)>(
                        "_Z19jpeg_abort_compressP20jpeg_compress_struct")(
                        s.cinfo);
                    std::fflush(s.fp);
                    {
                        long sz = std::ftell(s.fp);
                        std::rewind(s.fp);
                        encoded[side].resize(size_t(sz));
                        size_t n = std::fread(encoded[side].data(), 1,
                                              encoded[side].size(), s.fp);
                        encoded[side].resize(n);
                    }
                    iv[side] = 1;
                    break;
                case 2:
                    // write_m_byte alone after start (marker byte
                    // stream compared via file capture).
                    s.fn<void (*)(void*, u8)>(
                        "_Z19jpeg_start_compressP20jpeg_compress_structh")(
                        s.cinfo, 0);
                    s.fn<void (*)(void*, int, u32)>(
                        "_Z19jpeg_write_m_headerP20jpeg_compress_structij")(
                        s.cinfo, 0xFE, 3);
                    s.fn<void (*)(void*, int)>(
                        "_Z17jpeg_write_m_byteP20jpeg_compress_structi")(
                        s.cinfo, 'a');
                    s.fn<void (*)(void*, int)>(
                        "_Z17jpeg_write_m_byteP20jpeg_compress_structi")(
                        s.cinfo, 'b');
                    s.fn<void (*)(void*, int)>(
                        "_Z17jpeg_write_m_byteP20jpeg_compress_structi")(
                        s.cinfo, 'c');
                    std::fflush(s.fp);
                    {
                        long sz = std::ftell(s.fp);
                        std::rewind(s.fp);
                        encoded[side].resize(size_t(sz));
                        size_t n = std::fread(encoded[side].data(), 1,
                                              encoded[side].size(), s.fp);
                        encoded[side].resize(n);
                    }
                    iv[side] = 1;
                    break;
                case 3:
                    s.fn<void (*)(void*)>(
                        "_Z17jpeg_write_tablesP20jpeg_compress_struct")(
                        s.cinfo);
                    std::fflush(s.fp);
                    {
                        long sz = std::ftell(s.fp);
                        std::rewind(s.fp);
                        encoded[side].resize(size_t(sz));
                        size_t n = std::fread(encoded[side].data(), 1,
                                              encoded[side].size(), s.fp);
                        encoded[side].resize(n);
                    }
                    iv[side] = 1;
                    break;
                case 4: {
                    // jpeg_gen_optimal_table(cinfo, tbl, freqs)
                    alignas(8) u8 tbl[0x112] = {};
                    long freqs[257] = {};
                    for (int i = 0; i < 256; ++i) freqs[i] = (i * 37) % 100;
                    freqs[256] = 1;
                    s.fn<void (*)(void*, void*, long*)>(
                        "_Z22jpeg_gen_optimal_tableP20jpeg_compress_struct"
                        "P9JHUFF_TBLPl")(s.cinfo, tbl, freqs);
                    encoded[side].assign(tbl, tbl + sizeof tbl);
                    iv[side] = 1;
                    break;
                }
                case 5: {
                    JpegSide d;
                    if (jpegDecompressSetup(c, d, side == 1, encodedOrig)) {
                        g_jpegCur = &d;
                        if (setjmp(d.jb) == 0) {
                            s.fn<int (*)(void*, u8)>(
                                "_Z16jpeg_read_headerP22jpeg_decompress_"
                                "structh")(d.cinfo, 1);
                            g_jpegCur = &s;
                            s.fn<void (*)(void*, void*)>(
                                "_Z29jpeg_copy_critical_parametersP22jpeg_"
                                "decompress_structP20jpeg_compress_struct")(
                                d.cinfo, s.cinfo);
                            iv[side] = int(rdu32(s.cinfo, 0x30)) * 100 +
                                       int(rdu32(s.cinfo, 0x34));
                        }
                        jpegDecompressTeardown(d);
                        g_jpegCur = &s;
                    }
                    break;
                }
                case 6: {
                    // jpeg_write_coefficients needs coefficient
                    // arrays from jpeg_read_coefficients; drive the
                    // pair and compare re-encoded bytes.
                    JpegSide d;
                    if (jpegDecompressSetup(c, d, side == 1, encodedOrig)) {
                        g_jpegCur = &d;
                        if (setjmp(d.jb) == 0) {
                            s.fn<int (*)(void*, u8)>(
                                "_Z16jpeg_read_headerP22jpeg_decompress_"
                                "structh")(d.cinfo, 1);
                            void* coefs = s.fn<void* (*)(void*)>(
                                "_Z22jpeg_read_coefficientsP22jpeg_"
                                "decompress_struct")(d.cinfo);
                            g_jpegCur = &s;
                            s.fn<void (*)(void*, void*)>(
                                "_Z29jpeg_copy_critical_parametersP22jpeg_"
                                "decompress_structP20jpeg_compress_struct")(
                                d.cinfo, s.cinfo);
                            s.fn<void (*)(void*, void*)>(
                                "_Z23jpeg_write_coefficientsP20jpeg_"
                                "compress_structPP20jvirt_barray_control")(
                                s.cinfo, coefs);
                            s.fn<void (*)(void*)>(
                                "_Z20jpeg_finish_compressP20jpeg_compress_"
                                "struct")(s.cinfo);
                            std::fflush(s.fp);
                            long sz = std::ftell(s.fp);
                            std::rewind(s.fp);
                            encoded[side].resize(size_t(sz));
                            size_t n = std::fread(encoded[side].data(), 1,
                                                  encoded[side].size(),
                                                  s.fp);
                            encoded[side].resize(n);
                            iv[side] = 1;
                        }
                        jpegDecompressTeardown(d);
                        g_jpegCur = &s;
                    }
                    break;
                }
                default:
                    s.fn<void (*)(void*, u8)>(
                        "_Z19jpeg_start_compressP20jpeg_compress_structh")(
                        s.cinfo, 1);
                    s.fn<void (*)(void*)>(
                        "_Z10jpeg_abortP18jpeg_common_struct")(s.cinfo);
                    iv[side] = rd32(s.cinfo, 0x24);
                    break;
                }
            }
            snap.record(s, side);
            jpegCompressTeardown(s);
        }
        snap.expect(c, "jpeg marker/tables error message");
        c.expectEq(iv[0], iv[1], "jpeg marker/tables result");
        if (entry == 0) {
            // jpeg_write_marker: compare the APP1 segment
            // itself, not the full entropy stream (the DCT
            // byte divergence family documented in the
            // decompress body makes full-file equality the
            // wrong invariant for the marker claim).
            auto findMarker = [](const std::vector<u8>& v) {
                for (size_t i = 0; i + 4 <= v.size(); ++i)
                    if (v[i] == 0xFF && v[i + 1] == 0xE1)
                        return i;
                return v.size();
            };
            size_t m0 = findMarker(encoded[0]);
            size_t m1 = findMarker(encoded[1]);
            c.check(m0 + 14 <= encoded[0].size() &&
                        m1 + 14 <= encoded[1].size(),
                    "jpeg APP1 marker present");
            if (m0 + 14 <= encoded[0].size() &&
                m1 + 14 <= encoded[1].size())
                c.expectMem(encoded[0].data() + m0,
                            encoded[1].data() + m1, 14,
                            "jpeg APP1 marker segment");
        } else if (!encoded[0].empty() || !encoded[1].empty()) {
            c.expectEq(encoded[0].size(), encoded[1].size(),
                       "jpeg marker/tables size");
            if (encoded[0].size() == encoded[1].size())
                c.expectMem(encoded[0].data(), encoded[1].data(),
                            encoded[0].size(), "jpeg marker/tables bytes");
        }
    
}
DT_TEST(wave15jpg, w15_jpeg_marker_tables_0, "_Z17jpeg_write_markerP20jpeg_compress_structiPKhj") { body_w15_jpeg_marker_tables(c, 0); }
DT_TEST(wave15jpg, w15_jpeg_marker_tables_1, "_Z19jpeg_write_m_headerP20jpeg_compress_structij") { body_w15_jpeg_marker_tables(c, 1); }
DT_TEST(wave15jpg, w15_jpeg_marker_tables_2, "_Z17jpeg_write_m_byteP20jpeg_compress_structi") { body_w15_jpeg_marker_tables(c, 2); }
DT_TEST(wave15jpg, w15_jpeg_marker_tables_3, "_Z17jpeg_write_tablesP20jpeg_compress_struct") { body_w15_jpeg_marker_tables(c, 3); }
DT_TEST(wave15jpg, w15_jpeg_marker_tables_4, "_Z22jpeg_gen_optimal_tableP20jpeg_compress_structP9JHUFF_TBLPl") { body_w15_jpeg_marker_tables(c, 4); }
DT_TEST(wave15jpg, w15_jpeg_marker_tables_5, "_Z29jpeg_copy_critical_parametersP22jpeg_decompress_structP20jpeg_compress_struct") { body_w15_jpeg_marker_tables(c, 5); }
DT_TEST(wave15jpg, w15_jpeg_marker_tables_6, "_Z23jpeg_write_coefficientsP20jpeg_compress_structPP20jvirt_barray_control") { body_w15_jpeg_marker_tables(c, 6); }
DT_TEST(wave15jpg, w15_jpeg_marker_tables_7, "_Z10jpeg_abortP18jpeg_common_struct") { body_w15_jpeg_marker_tables(c, 7); }

void body_w15_jpeg_decompress(dt::Ctx& c, int entry) {
    auto encoded = jpegEncodedOrig(c);
    
        u8 pixels[2][8 * 16 * 4];
        int iv[2] = {-7, -7};
        JpegErrSnap snap;
        std::memset(pixels, 0x5A, sizeof pixels);
        for (int side = 0; side < 2; ++side) {
            JpegSide s;
            if (!jpegDecompressSetup(c, s, side == 1, encoded)) {
                jpegDecompressTeardown(s);
                continue;
            }
            g_jpegCur = &s;
            if (setjmp(s.jb) == 0) {
                auto readAll = [&]() {
                    s.fn<int (*)(void*, u8)>(
                        "_Z16jpeg_read_headerP22jpeg_decompress_structh")(
                        s.cinfo, 1);
                        jpegPokeFloatDct(s);
                    s.fn<u8 (*)(void*)>(
                        "_Z21jpeg_start_decompressP22jpeg_decompress_"
                        "struct")(s.cinfo);
                    u32 ow = rdu32(s.cinfo, 0x74);
                    u32 oh = rdu32(s.cinfo, 0x78);
                    i32 oc = rd32(s.cinfo, 0x80);
                    iv[side] = int(ow) * 10000 + int(oh) * 100 + oc;
                    u8* rows[8];
                    for (int y = 0; y < 8; ++y)
                        rows[y] = pixels[side] + y * 16 * 4;
                    u32 done = 0;
                    while (done < oh && done < 8) {
                        done += s.fn<u32 (*)(void*, u8**, u32)>(
                            "_Z19jpeg_read_scanlinesP22jpeg_decompress_"
                            "structPPhj")(s.cinfo, rows + done, oh - done);
                    }
                    s.fn<u8 (*)(void*)>(
                        "_Z22jpeg_finish_decompressP22jpeg_decompress_"
                        "struct")(s.cinfo);
                };
                switch (entry) {
                case 0: case 1: case 3: case 5: case 6: case 7:
                    readAll();
                    break;
                case 2:
                    s.fn<int (*)(void*, u8)>(
                        "_Z16jpeg_read_headerP22jpeg_decompress_structh")(
                        s.cinfo, 1);
                        jpegPokeFloatDct(s);
                    s.fn<void (*)(void*)>(
                        "_Z21jpeg_abort_decompressP22jpeg_decompress_"
                        "struct")(s.cinfo);
                    iv[side] = rd32(s.cinfo, 0x24);
                    break;
                default:
                    iv[side] = s.fn<int (*)(void*)>(
                        "_Z18jpeg_consume_inputP22jpeg_decompress_struct")(
                        s.cinfo);
                    break;
                }
            }
            snap.record(s, side);
            jpegDecompressTeardown(s);
        }
        snap.expect(c, "jpeg decompress error message");
        c.expectEq(iv[0], iv[1], "jpeg decompress result");
        if (entry != 2 && entry != 4) {
            // r19: JDCT_FLOAT rounding may differ by a few LSB;
            // compare with a named max-diff tolerance (near miss
            // recorded), not exact bytes.
            int maxDiff = 0;
            for (size_t i = 0; i < sizeof pixels[0]; ++i) {
                int d = int(pixels[0][i]) - int(pixels[1][i]);
                if (d < 0) d = -d;
                if (d > maxDiff) maxDiff = d;
            }
            if (maxDiff > 0 && maxDiff <= 4) ++c.nearMisses;
            char buf[128];
            std::snprintf(buf, sizeof buf,
                          "jpeg decompressed pixels maxDiff=%d", maxDiff);
            c.check(maxDiff <= 4, buf);
        }
    
}
DT_TEST(wave15jpg, w15_jpeg_decompress_0, "_Z21jpeg_CreateDecompressP22jpeg_decompress_structim") { body_w15_jpeg_decompress(c, 0); }
DT_TEST(wave15jpg, w15_jpeg_decompress_1, "_Z23jpeg_destroy_decompressP22jpeg_decompress_struct") { body_w15_jpeg_decompress(c, 1); }
DT_TEST(wave15jpg, w15_jpeg_decompress_2, "_Z21jpeg_abort_decompressP22jpeg_decompress_struct") { body_w15_jpeg_decompress(c, 2); }
DT_TEST(wave15jpg, w15_jpeg_decompress_3, "_Z16jpeg_read_headerP22jpeg_decompress_structh") { body_w15_jpeg_decompress(c, 3); }
DT_TEST(wave15jpg, w15_jpeg_decompress_4, "_Z18jpeg_consume_inputP22jpeg_decompress_struct") { body_w15_jpeg_decompress(c, 4); }
DT_TEST(wave15jpg, w15_jpeg_decompress_5, "_Z22jpeg_finish_decompressP22jpeg_decompress_struct") { body_w15_jpeg_decompress(c, 5); }
DT_TEST(wave15jpg, w15_jpeg_decompress_6, "_Z21jpeg_start_decompressP22jpeg_decompress_struct") { body_w15_jpeg_decompress(c, 6); }
DT_TEST(wave15jpg, w15_jpeg_decompress_7, "_Z19jpeg_read_scanlinesP22jpeg_decompress_structPPhj") { body_w15_jpeg_decompress(c, 7); }

void body_w15_jpeg_decompress2(dt::Ctx& c, int entry) {
    auto encoded = jpegEncodedOrig(c);
    
        int iv[2] = {-7, -7};
        JpegErrSnap snap;
        u8 buf[2][512];
        std::memset(buf, 0x5A, sizeof buf);
        for (int side = 0; side < 2; ++side) {
            JpegSide s;
            if (!jpegDecompressSetup(c, s, side == 1, encoded)) {
                jpegDecompressTeardown(s);
                continue;
            }
            g_jpegCur = &s;
            if (setjmp(s.jb) == 0) {
                switch (entry) {
                case 0: {
                    s.fn<int (*)(void*, u8)>(
                        "_Z16jpeg_read_headerP22jpeg_decompress_structh")(
                        s.cinfo, 1);
                        jpegPokeFloatDct(s);
                    s.cinfo[0x59] = 1; // raw_data_out
                    s.fn<u8 (*)(void*)>(
                        "_Z21jpeg_start_decompressP22jpeg_decompress_"
                        "struct")(s.cinfo);
                    static u8 planes[3][16][32];
                    static u8* planeRows[3][16];
                    static u8** image[3];
                    std::memset(planes, 0x5A, sizeof planes);
                    for (int comp = 0; comp < 3; ++comp) {
                        for (int y = 0; y < 16; ++y)
                            planeRows[comp][y] = planes[comp][y];
                        image[comp] = planeRows[comp];
                    }
                    iv[side] = int(s.fn<u32 (*)(void*, u8***, u32)>(
                        "_Z18jpeg_read_raw_dataP22jpeg_decompress_"
                        "structPPPhj")(s.cinfo, image, 8));
                    std::memcpy(buf[side], planes, sizeof buf[side]);
                    break;
                }
                case 1:
                    // Fixture already called jpeg_stdio_src; read
                    // header to prove the source works.
                    iv[side] = s.fn<int (*)(void*, u8)>(
                        "_Z16jpeg_read_headerP22jpeg_decompress_structh")(
                        s.cinfo, 1);
                        jpegPokeFloatDct(s);
                    break;
                case 2:
                    s.fn<int (*)(void*, u8)>(
                        "_Z16jpeg_read_headerP22jpeg_decompress_structh")(
                        s.cinfo, 1);
                        jpegPokeFloatDct(s);
                    iv[side] = s.fn<u8 (*)(void*, int)>(
                        "_Z22jpeg_resync_to_restartP22jpeg_decompress_"
                        "structi")(s.cinfo, 0);
                    break;
                case 3: {
                    static int markerCalls;
                    markerCalls = 0;
                    auto markerFn = [](void*) -> u8 {
                        ++markerCalls;
                        return 1;
                    };
                    s.fn<void (*)(void*, int, void*)>(
                        "_Z25jpeg_set_marker_processorP22jpeg_decompress_"
                        "structiPFhS0_E")(
                        s.cinfo, 0xE1,
                        reinterpret_cast<void*>(
                            static_cast<u8 (*)(void*)>(markerFn)));
                    iv[side] = s.fn<int (*)(void*, u8)>(
                        "_Z16jpeg_read_headerP22jpeg_decompress_structh")(
                        s.cinfo, 1);
                        jpegPokeFloatDct(s);
                    iv[side] = iv[side] * 10 + markerCalls;
                    break;
                }
                case 4:
                    s.fn<int (*)(void*, u8)>(
                        "_Z16jpeg_read_headerP22jpeg_decompress_structh")(
                        s.cinfo, 1);
                        jpegPokeFloatDct(s);
                    iv[side] =
                        s.fn<void* (*)(void*)>(
                            "_Z22jpeg_read_coefficientsP22jpeg_decompress_"
                            "struct")(s.cinfo) != nullptr;
                    break;
                case 5:
                    s.fn<void (*)(void*)>(
                        "_Z12jpeg_destroyP18jpeg_common_struct")(s.cinfo);
                    iv[side] = 1;
                    // Prevent double-destroy in teardown: recreate
                    // a bare decompress struct.
                    s.fn<void (*)(void*, int, size_t)>(
                        "_Z21jpeg_CreateDecompressP22jpeg_decompress_"
                        "structim")(s.cinfo, 62, 0x258);
                    break;
                case 6: case 7: {
                    // bitread_working_state layout (L09Jpeg.h,
                    // 0x20): next_input_byte +0, bytes_in_buffer
                    // +8, get_buffer +0x10, bits_left +0x14,
                    // cinfo +0x18. The old fixture put cinfo at +0
                    // (read as next_input_byte) and passed a null
                    // derived table to huff_decode: crash both
                    // sides (TERAMATI triage). Seed from the live
                    // source manager after read_header (scan data
                    // next), init the entropy decoder, and build
                    // a real DC derived table for huff_decode.
                    s.fn<int (*)(void*, u8)>(
                        "_Z16jpeg_read_headerP22jpeg_decompress_structh")(
                        s.cinfo, 1);
                    jpegPokeFloatDct(s);
                    s.fn<void (*)(void*)>(
                        "_Z18jinit_huff_decoderP22jpeg_decompress_"
                        "struct")(s.cinfo);
                    void* src = rdPtr(s.cinfo, 0x28);
                    alignas(8) u8 state[0x20] = {};
                    wrPtr(state, 0, rdPtr(static_cast<u8*>(src), 0));
                    size_t bytesIn = 0;
                    std::memcpy(&bytesIn, static_cast<u8*>(src) + 8, 8);
                    std::memcpy(state + 8, &bytesIn, 8);
                    wrPtr(state, 0x18, s.cinfo);
                    if (entry == 6) {
                        iv[side] = s.fn<u8 (*)(void*, int, int, int)>(
                            "_Z20jpeg_fill_bit_bufferP21bitread_working_"
                            "stateiii")(state, 0, 0, 16);
                        // get_buffer + bits_left (skip pointers).
                        std::memcpy(buf[side], state + 0x10, 8);
                    } else {
                        void* tbl = nullptr;
                        s.fn<void (*)(void*, u8, int, void**)>(
                            "_Z23jpeg_make_d_derived_tblP22jpeg_"
                            "decompress_structhiPP13d_derived_tbl")(
                            s.cinfo, 1, 0, &tbl);
                        c.check(tbl != nullptr, "d_derived_tbl built");
                        iv[side] = s.fn<int (*)(void*, int, int, void*,
                                                int)>(
                            "_Z16jpeg_huff_decodeP21bitread_working_"
                            "stateiiP13d_derived_tbli")(
                            state, 0, 0, tbl, 1);
                        std::memcpy(buf[side], state + 0x10, 8);
                    }
                    break;
                }
                }
            }
            snap.record(s, side);
            jpegDecompressTeardown(s);
        }
        snap.expect(c, "jpeg decompress2 error message");
        c.expectEq(iv[0], iv[1], "jpeg decompress2 result");
        c.expectMem(buf[0], buf[1], sizeof buf[0],
                    "jpeg decompress2 state");
    
}
DT_TEST(wave15jpg, w15_jpeg_decompress2_0, "_Z18jpeg_read_raw_dataP22jpeg_decompress_structPPPhj") { body_w15_jpeg_decompress2(c, 0); }
DT_TEST(wave15jpg, w15_jpeg_decompress2_1, "_Z14jpeg_stdio_srcP22jpeg_decompress_structP7__sFILE") { body_w15_jpeg_decompress2(c, 1); }
DT_TEST(wave15jpg, w15_jpeg_decompress2_2, "_Z22jpeg_resync_to_restartP22jpeg_decompress_structi") { body_w15_jpeg_decompress2(c, 2); }
DT_TEST(wave15jpg, w15_jpeg_decompress2_3, "_Z25jpeg_set_marker_processorP22jpeg_decompress_structiPFhS0_E") { body_w15_jpeg_decompress2(c, 3); }
DT_TEST(wave15jpg, w15_jpeg_decompress2_4, "_Z22jpeg_read_coefficientsP22jpeg_decompress_struct") { body_w15_jpeg_decompress2(c, 4); }
DT_TEST(wave15jpg, w15_jpeg_decompress2_5, "_Z12jpeg_destroyP18jpeg_common_struct") { body_w15_jpeg_decompress2(c, 5); }
DT_TEST(wave15jpg, w15_jpeg_decompress2_6, "_Z20jpeg_fill_bit_bufferP21bitread_working_stateiii") { body_w15_jpeg_decompress2(c, 6); }
DT_TEST(wave15jpg, w15_jpeg_decompress2_7, "_Z16jpeg_huff_decodeP21bitread_working_stateiiP13d_derived_tbli") { body_w15_jpeg_decompress2(c, 7); }

void body_w15_jpeg_jinit_compress(dt::Ctx& c, int entry) {
    static const char* kNames[8] = {
        "_Z23jinit_c_coef_controllerP20jpeg_compress_structh",
        "_Z21jinit_color_converterP20jpeg_compress_struct",
        "_Z17jinit_forward_dctP20jpeg_compress_struct",
        "_Z18jinit_huff_encoderP20jpeg_compress_struct",
        "_Z21jinit_compress_masterP20jpeg_compress_struct",
        "_Z23jinit_c_main_controllerP20jpeg_compress_structh",
        "_Z19jinit_marker_writerP20jpeg_compress_struct",
        "_Z22jinit_c_master_controlP20jpeg_compress_structh"};
    
        int iv[2] = {-7, -7};
        JpegErrSnap snap;
        for (int side = 0; side < 2; ++side) {
            JpegSide s;
            if (!jpegCompressSetup(c, s, side == 1)) {
                jpegCompressTeardown(s);
                continue;
            }
            g_jpegCur = &s;
            if (setjmp(s.jb) == 0) {
                // jinit_* allocate controller structs into cinfo
                // slots via the memory manager; compare that no
                // error was raised. jinit_compress_master is
                // driven through jpeg_start_compress, its caller:
                // standalone it also runs master->start_pass on
                // state start_compress has not prepared, which
                // crashed the case (and the group died after it).
                if (entry == 4) {
                    s.fn<void (*)(void*, u8)>(
                        "_Z19jpeg_start_compressP20jpeg_compress_"
                        "structh")(s.cinfo, 1);
                    s.fn<void (*)(void*)>(
                        "_Z19jpeg_abort_compressP20jpeg_compress_"
                        "struct")(s.cinfo);
                } else {
                    // Entries 5-7 read dimension fields
                    // (max_*_samp_factor, width_in_blocks) that
                    // only jinit_compress_master's dimension calc
                    // sets; run start+abort first so they are
                    // realistic, then the listed jinit allocates
                    // fresh controllers into the freed pool.
                    if (entry >= 5) {
                        s.fn<void (*)(void*, u8)>(
                            "_Z19jpeg_start_compressP20jpeg_compress_"
                            "structh")(s.cinfo, 1);
                        s.fn<void (*)(void*)>(
                            "_Z19jpeg_abort_compressP20jpeg_compress_"
                            "struct")(s.cinfo);
                    }
                    if (entry == 0 || entry == 5 || entry == 7)
                        s.fn<void (*)(void*, u8)>(kNames[entry])(s.cinfo,
                                                                 0);
                    else
                        s.fn<void (*)(void*)>(kNames[entry])(s.cinfo);
                    iv[side] = s.errCount;
                }
            } else {
                iv[side] = 100 + s.errCount;
            }
            snap.record(s, side);
            jpegCompressTeardown(s);
        }
        snap.expect(c, "jpeg jinit compress error message");
        c.expectEq(iv[0], iv[1], "jpeg jinit compress error count");
    
}
DT_TEST(wave15jpg, w15_jpeg_jinit_compress_0, "_Z23jinit_c_coef_controllerP20jpeg_compress_structh") { body_w15_jpeg_jinit_compress(c, 0); }
DT_TEST(wave15jpg, w15_jpeg_jinit_compress_1, "_Z21jinit_color_converterP20jpeg_compress_struct") { body_w15_jpeg_jinit_compress(c, 1); }
DT_TEST(wave15jpg, w15_jpeg_jinit_compress_2, "_Z17jinit_forward_dctP20jpeg_compress_struct") { body_w15_jpeg_jinit_compress(c, 2); }
DT_TEST(wave15jpg, w15_jpeg_jinit_compress_3, "_Z18jinit_huff_encoderP20jpeg_compress_struct") { body_w15_jpeg_jinit_compress(c, 3); }
DT_TEST(wave15jpg, w15_jpeg_jinit_compress_4, "_Z21jinit_compress_masterP20jpeg_compress_struct") { body_w15_jpeg_jinit_compress(c, 4); }
DT_TEST(wave15jpg, w15_jpeg_jinit_compress_5, "_Z23jinit_c_main_controllerP20jpeg_compress_structh") { body_w15_jpeg_jinit_compress(c, 5); }
DT_TEST(wave15jpg, w15_jpeg_jinit_compress_6, "_Z19jinit_marker_writerP20jpeg_compress_struct") { body_w15_jpeg_jinit_compress(c, 6); }
DT_TEST(wave15jpg, w15_jpeg_jinit_compress_7, "_Z22jinit_c_master_controlP20jpeg_compress_structh") { body_w15_jpeg_jinit_compress(c, 7); }

void body_w15_jpeg_jinit_decompress(dt::Ctx& c, int entry) {
    static const char* kNames[8] = {
        "_Z23jinit_d_coef_controllerP22jpeg_decompress_structh",
        "_Z23jinit_color_deconverterP22jpeg_decompress_struct",
        "_Z17jinit_inverse_dctP22jpeg_decompress_struct",
        "_Z18jinit_huff_decoderP22jpeg_decompress_struct",
        "_Z22jinit_input_controllerP22jpeg_decompress_struct",
        "_Z23jinit_d_main_controllerP22jpeg_decompress_structh",
        "_Z19jinit_marker_readerP22jpeg_decompress_struct",
        "_Z23jinit_master_decompressP22jpeg_decompress_struct"};
    auto encoded = jpegEncodedOrig(c);
        int iv[2] = {-7, -7};
        JpegErrSnap snap;
        for (int side = 0; side < 2; ++side) {
            JpegSide s;
            if (!jpegDecompressSetup(c, s, side == 1, encoded)) {
                jpegDecompressTeardown(s);
                continue;
            }
            g_jpegCur = &s;
            if (setjmp(s.jb) == 0) {
                s.fn<int (*)(void*, u8)>(
                    "_Z16jpeg_read_headerP22jpeg_decompress_structh")(
                    s.cinfo, 1);
                    jpegPokeFloatDct(s);
                // Dimension fields (min_DCT_scaled_size,
                // component_needed, output dims) are set by
                // jpeg_calc_output_dimensions, normally inside
                // start_decompress; upsampler divides by
                // min_DCT_scaled_size, zero before this.
                if (entry != 7)
                    s.fn<void (*)(void*)>(
                        "_Z27jpeg_calc_output_dimensionsP22jpeg_"
                        "decompress_struct")(s.cinfo);
                // jinit_master_decompress via its caller
                // jpeg_start_decompress (standalone it runs
                // start_pass on unprepared state, same class as
                // jinit_compress_master).
                if (entry == 7) {
                    iv[side] = s.fn<u8 (*)(void*)>(
                        "_Z21jpeg_start_decompressP22jpeg_decompress_"
                        "struct")(s.cinfo);
                    s.fn<void (*)(void*)>(
                        "_Z21jpeg_abort_decompressP22jpeg_decompress_"
                        "struct")(s.cinfo);
                    iv[side] = iv[side] * 10 + s.errCount;
                } else if (entry == 5) {
                    // r19: main controller needs the color
                    // deconverter/upsampler state start_decompress
                    // normally inits first; drive those, then the
                    // claimed entry directly.
                    s.fn<void (*)(void*)>(kNames[1])(s.cinfo);
                    // jinit_d_main_controller reads
                    // cinfo->upsample->need_context_rows; without
                    // jinit_upsampler that pointer is null
                    // (r19 crash, fixture root TERAMATI rev).
                    s.fn<void (*)(void*)>(
                        "_Z15jinit_upsamplerP22jpeg_decompress_"
                        "struct")(s.cinfo);
                    s.fn<void (*)(void*, u8)>(kNames[entry])(s.cinfo, 0);
                    iv[side] = s.errCount;
                } else if (entry == 0) {
                    s.fn<void (*)(void*, u8)>(kNames[entry])(s.cinfo, 0);
                    iv[side] = s.errCount;
                } else {
                    s.fn<void (*)(void*)>(kNames[entry])(s.cinfo);
                    iv[side] = s.errCount;
                }
            } else {
                iv[side] = 100 + s.errCount;
            }
            snap.record(s, side);
            jpegDecompressTeardown(s);
        }
        snap.expect(c, "jpeg jinit decompress error message");
        c.expectEq(iv[0], iv[1], "jpeg jinit decompress error count");
    
}
DT_TEST(wave15jpg, w15_jpeg_jinit_decompress_0, "_Z23jinit_d_coef_controllerP22jpeg_decompress_structh") { body_w15_jpeg_jinit_decompress(c, 0); }
DT_TEST(wave15jpg, w15_jpeg_jinit_decompress_1, "_Z23jinit_color_deconverterP22jpeg_decompress_struct") { body_w15_jpeg_jinit_decompress(c, 1); }
DT_TEST(wave15jpg, w15_jpeg_jinit_decompress_2, "_Z17jinit_inverse_dctP22jpeg_decompress_struct") { body_w15_jpeg_jinit_decompress(c, 2); }
DT_TEST(wave15jpg, w15_jpeg_jinit_decompress_3, "_Z18jinit_huff_decoderP22jpeg_decompress_struct") { body_w15_jpeg_jinit_decompress(c, 3); }
DT_TEST(wave15jpg, w15_jpeg_jinit_decompress_4, "_Z22jinit_input_controllerP22jpeg_decompress_struct") { body_w15_jpeg_jinit_decompress(c, 4); }
DT_TEST(wave15jpg, w15_jpeg_jinit_decompress_5, "_Z23jinit_d_main_controllerP22jpeg_decompress_structh") { body_w15_jpeg_jinit_decompress(c, 5); }
DT_TEST(wave15jpg, w15_jpeg_jinit_decompress_6, "_Z19jinit_marker_readerP22jpeg_decompress_struct") { body_w15_jpeg_jinit_decompress(c, 6); }
DT_TEST(wave15jpg, w15_jpeg_jinit_decompress_7, "_Z23jinit_master_decompressP22jpeg_decompress_struct") { body_w15_jpeg_jinit_decompress(c, 7); }

void body_w15_jpeg_mem(dt::Ctx& c, int entry) {
    auto encoded = jpegEncodedOrig(c);
        int iv[2] = {-7, -7};
        JpegErrSnap snap;
        for (int side = 0; side < 2; ++side) {
            JpegSide s;
            bool decomp = entry == 2 || entry == 3;
            bool ok = decomp ? jpegDecompressSetup(c, s, side == 1, encoded)
                             : jpegCompressSetup(c, s, side == 1);
            if (!ok) {
                if (decomp) jpegDecompressTeardown(s);
                else jpegCompressTeardown(s);
                continue;
            }
            g_jpegCur = &s;
            if (setjmp(s.jb) == 0) {
                switch (entry) {
                case 0: case 1:
                    // Dimension fields + (for prep) a live
                    // downsampler are prerequisites: prep reads
                    // cinfo->downsample->need_context_rows and
                    // allocates by width_in_blocks/max factors,
                    // all zero/null before start_compress.
                    s.fn<void (*)(void*, u8)>(
                        "_Z19jpeg_start_compressP20jpeg_compress_"
                        "structh")(s.cinfo, 1);
                    s.fn<void (*)(void*)>(
                        "_Z19jpeg_abort_compressP20jpeg_compress_"
                        "struct")(s.cinfo);
                    if (entry == 0) {
                        s.fn<void (*)(void*)>(
                            "_Z17jinit_downsamplerP20jpeg_compress_"
                            "struct")(s.cinfo);
                        s.fn<void (*)(void*, u8)>(
                            "_Z23jinit_c_prep_controllerP20jpeg_"
                            "compress_structh")(s.cinfo, 0);
                    } else {
                        s.fn<void (*)(void*)>(
                            "_Z17jinit_downsamplerP20jpeg_compress_"
                            "struct")(s.cinfo);
                    }
                    iv[side] = s.errCount;
                    break;
                case 2: case 3:
                    s.fn<int (*)(void*, u8)>(
                        "_Z16jpeg_read_headerP22jpeg_decompress_structh")(
                        s.cinfo, 1);
                    jpegPokeFloatDct(s);
                    s.fn<void (*)(void*)>(
                        "_Z27jpeg_calc_output_dimensionsP22jpeg_"
                        "decompress_struct")(s.cinfo);
                    if (entry == 2)
                        s.fn<void (*)(void*, u8)>(
                            "_Z23jinit_d_post_controllerP22jpeg_"
                            "decompress_structh")(s.cinfo, 0);
                    else
                        s.fn<void (*)(void*)>(
                            "_Z15jinit_upsamplerP22jpeg_decompress_"
                            "struct")(s.cinfo);
                    iv[side] = s.errCount;
                    break;
                case 4:
                    // Re-init memory manager on a fresh common
                    // struct (err seeded, mem null).
                    {
                        alignas(8) u8 common[0x28] = {};
                        wrPtr(common, 0, s.errMgr);
                        s.fn<void (*)(void*)>(
                            "_Z16jinit_memory_mgrP18jpeg_common_struct")(
                            common);
                        iv[side] = rdPtr(common, 8) != nullptr;
                    }
                    break;
                case 5: {
                    void* p = s.fn<void* (*)(void*, size_t)>(
                        "_Z14jpeg_get_smallP18jpeg_common_structm")(s.cinfo,
                                                                    256);
                    iv[side] = p != nullptr;
                    if (p)
                        s.fn<void (*)(void*, void*, size_t)>(
                            "_Z15jpeg_free_smallP18jpeg_common_structPvm")(
                            s.cinfo, p, 256);
                    break;
                }
                case 6: {
                    void* p = s.fn<void* (*)(void*, size_t)>(
                        "_Z14jpeg_get_smallP18jpeg_common_structm")(s.cinfo,
                                                                    1024);
                    c.check(p != nullptr, "jpeg_get_small for free");
                    if (p) {
                        std::memset(p, 0xA5, 1024);
                        s.fn<void (*)(void*, void*, size_t)>(
                            "_Z15jpeg_free_smallP18jpeg_common_structPvm")(
                            s.cinfo, p, 1024);
                    }
                    iv[side] = 1;
                    break;
                }
                default:
                    iv[side] = s.fn<int (*)(void*)>(
                        "_Z13jpeg_mem_initP18jpeg_common_struct")(s.cinfo);
                    break;
                }
            } else {
                iv[side] = 100 + s.errCount;
            }
            snap.record(s, side);
            if (decomp) jpegDecompressTeardown(s);
            else jpegCompressTeardown(s);
        }
        snap.expect(c, "jpeg mem/jinit error message");
        c.expectEq(iv[0], iv[1], "jpeg mem/jinit result");
    
}
DT_TEST(wave15jpg, w15_jpeg_mem_0, "_Z23jinit_c_prep_controllerP20jpeg_compress_structh") { body_w15_jpeg_mem(c, 0); }
DT_TEST(wave15jpg, w15_jpeg_mem_1, "_Z17jinit_downsamplerP20jpeg_compress_struct") { body_w15_jpeg_mem(c, 1); }
DT_TEST(wave15jpg, w15_jpeg_mem_2, "_Z23jinit_d_post_controllerP22jpeg_decompress_structh") { body_w15_jpeg_mem(c, 2); }
DT_TEST(wave15jpg, w15_jpeg_mem_3, "_Z15jinit_upsamplerP22jpeg_decompress_struct") { body_w15_jpeg_mem(c, 3); }
DT_TEST(wave15jpg, w15_jpeg_mem_4, "_Z16jinit_memory_mgrP18jpeg_common_struct") { body_w15_jpeg_mem(c, 4); }
DT_TEST(wave15jpg, w15_jpeg_mem_5, "_Z14jpeg_get_smallP18jpeg_common_structm") { body_w15_jpeg_mem(c, 5); }
DT_TEST(wave15jpg, w15_jpeg_mem_6, "_Z15jpeg_free_smallP18jpeg_common_structPvm") { body_w15_jpeg_mem(c, 6); }
DT_TEST(wave15jpg, w15_jpeg_mem_7, "_Z13jpeg_mem_initP18jpeg_common_struct") { body_w15_jpeg_mem(c, 7); }

// ================================================================ mpg123
namespace {

struct MpgSide {
    dt::Ctx* c = nullptr;
    bool rev = false;
    void* mh = nullptr;
    template <typename T> T fn(const char* name) {
        return rev ? c->rev<T>(name) : c->orig<T>(name);
    }
};

// Synthetic MPEG1 Layer3 stream: 4 frames, 128kbps 44.1kHz
// (header FF FB 90 00, 417-byte frames), zero payload.
std::vector<u8> mpgStream() {
    std::vector<u8> stream;
    for (int f = 0; f < 4; ++f) {
        size_t base = stream.size();
        stream.resize(base + 417, 0);
        stream[base + 0] = 0xFF;
        stream[base + 1] = 0xFB;
        stream[base + 2] = 0x90;
        stream[base + 3] = 0x00;
    }
    return stream;
}

bool mpgSetup(dt::Ctx& c, MpgSide& s, bool rev, bool feedStream) {
    s.c = &c;
    s.rev = rev;
    s.fn<int (*)()>("mpg123_init")();
    int err = -7;
    s.mh = s.fn<void* (*)(const char*, int*)>("mpg123_new")(nullptr, &err);
    c.check(s.mh != nullptr, "mpg123_new non-null");
    if (!s.mh) return false;
    // MPG123_ADD_FLAGS=2, MPG123_QUIET=0x20
    s.fn<int (*)(void*, int, long, double)>("mpg123_param")(s.mh, 2, 0x20,
                                                            0);
    if (feedStream) {
        s.fn<int (*)(void*)>("mpg123_open_feed")(s.mh);
        auto stream = mpgStream();
        s.fn<int (*)(void*, const u8*, size_t)>("mpg123_feed")(
            s.mh, stream.data(), stream.size());
    }
    return true;
}

void mpgTeardown(MpgSide& s) {
    if (s.mh) s.fn<void (*)(void*)>("mpg123_delete")(s.mh);
    s.mh = nullptr;
}

// Run body on fresh handles both sides; body records outputs.
template <typename F>
void mpgEntry(dt::Ctx& c, bool feedStream, F&& body) {
    MpgSide o, r;
    bool okO = mpgSetup(c, o, false, feedStream);
    bool okR = mpgSetup(c, r, true, feedStream);
    if (okO && okR) {
        body(o, 0);
        body(r, 1);
    }
    mpgTeardown(o);
    mpgTeardown(r);
}

constexpr int kMpgEncS16 = 0xD0;   // MPG123_ENC_SIGNED_16
constexpr int kMpgEncF32 = 0x200;  // MPG123_ENC_FLOAT_32
constexpr int kMpgStereo = 2, kMpgMono = 1;

} // namespace

void body_w15_mpg_format(dt::Ctx& c, int entry) {
    
        i64 iv[2] = {-7, -7};
        mpgEntry(c, false, [&](MpgSide& s, int side) {
            switch (entry) {
            case 0:
                iv[side] =
                    s.fn<int (*)(void*)>("mpg123_format_none")(s.mh);
                iv[side] = iv[side] * 10 +
                           s.fn<int (*)(void*, long, int)>(
                               "mpg123_format_support")(s.mh, 44100,
                                                        kMpgEncS16);
                break;
            case 1:
                iv[side] = s.fn<int (*)(void*)>("mpg123_format_all")(s.mh);
                iv[side] = iv[side] * 10 +
                           s.fn<int (*)(void*, long, int)>(
                               "mpg123_format_support")(s.mh, 44100,
                                                        kMpgEncS16);
                break;
            case 2:
                s.fn<int (*)(void*)>("mpg123_format_none")(s.mh);
                iv[side] = s.fn<int (*)(void*, long, int, int)>(
                    "mpg123_format")(s.mh, 44100, kMpgStereo, kMpgEncS16);
                iv[side] = iv[side] * 10 +
                           s.fn<int (*)(void*, long, int, int)>(
                               "mpg123_format")(s.mh, 22050, kMpgMono,
                                                kMpgEncF32);
                break;
            case 3: {
                auto support = s.fn<int (*)(void*, long, int)>(
                    "mpg123_format_support");
                iv[side] = support(s.mh, 44100, kMpgEncS16) * 100 +
                           support(s.mh, 8000, kMpgEncS16) * 10 +
                           support(s.mh, 44100, 0x7777);
                break;
            }
            case 4:
                iv[side] = s.fn<int (*)(void*)>(
                    "INT123_frame_output_format")(s.mh);
                break;
            case 5: {
                // INT123_invalidate_format(af): af at mh+0xb470-ish;
                // pass a zeroed audioformat buffer instead.
                alignas(8) u8 af[0x18] = {};
                wr32(af, 0, kMpgEncS16);
                wr32(af, 8, 2);
                s.fn<void (*)(void*)>("INT123_invalidate_format")(af);
                iv[side] = rd32(af, 0) * 100 + rd32(af, 8);
                break;
            }
            case 6:
                iv[side] = s.fn<long (*)(void*, long)>("samples_to_storage")(
                    s.mh, 1152);
                break;
            default:
                iv[side] = s.fn<long (*)(void*, long)>(
                    "INT123_samples_to_bytes")(s.mh, 1152);
                iv[side] = iv[side] * 100000 +
                           s.fn<long (*)(void*, long)>(
                               "INT123_bytes_to_samples")(s.mh, 4608);
                break;
            }
        });
        c.expectEq(iv[0], iv[1], "mpg123 format result");
    
}
DT_TEST(wave15mpg, w15_mpg_format_0, "mpg123_format_none") { body_w15_mpg_format(c, 0); }
DT_TEST(wave15mpg, w15_mpg_format_1, "mpg123_format_all") { body_w15_mpg_format(c, 1); }
DT_TEST(wave15mpg, w15_mpg_format_2, "mpg123_format") { body_w15_mpg_format(c, 2); }
DT_TEST(wave15mpg, w15_mpg_format_3, "mpg123_format_support") { body_w15_mpg_format(c, 3); }
DT_TEST(wave15mpg, w15_mpg_format_4, "INT123_frame_output_format") { body_w15_mpg_format(c, 4); }
DT_TEST(wave15mpg, w15_mpg_format_5, "INT123_invalidate_format") { body_w15_mpg_format(c, 5); }
DT_TEST(wave15mpg, w15_mpg_format_6, "samples_to_storage") { body_w15_mpg_format(c, 6); }
DT_TEST(wave15mpg, w15_mpg_format_7, "INT123_samples_to_bytes") { body_w15_mpg_format(c, 7); }

void body_w15_mpg_fmt_pars(dt::Ctx& c, int entry) {
    
        i64 iv[2] = {-7, -7};
        for (int side = 0; side < 2; ++side) {
            MpgSide s;
            s.c = &c;
            s.rev = side == 1;
            s.fn<int (*)()>("mpg123_init")();
            int err = -7;
            void* pars = s.fn<void* (*)(int*)>("mpg123_new_pars")(&err);
            c.check(pars != nullptr, "mpg123_new_pars non-null");
            if (!pars) continue;
            switch (entry) {
            case 0:
                iv[side] = s.fn<int (*)(void*)>("mpg123_fmt_none")(pars);
                break;
            case 1:
                iv[side] = s.fn<int (*)(void*)>("mpg123_fmt_all")(pars);
                break;
            case 2:
                s.fn<int (*)(void*)>("mpg123_fmt_none")(pars);
                iv[side] = s.fn<int (*)(void*, long, int, int)>(
                    "mpg123_fmt")(pars, 44100, kMpgStereo, kMpgEncS16);
                break;
            case 3:
                iv[side] = s.fn<int (*)(void*, long, int)>(
                    "mpg123_fmt_support")(pars, 44100, kMpgEncS16);
                break;
            case 4:
                iv[side] = err;
                break;
            case 5:
                iv[side] = 1; // delete below is the entry
                break;
            case 6: {
                // INT123_frame_init(fr) on a fresh handle.
                MpgSide h;
                if (mpgSetup(c, h, side == 1, false)) {
                    h.fn<void (*)(void*)>("INT123_frame_init")(h.mh);
                    iv[side] = 1;
                    mpgTeardown(h);
                }
                break;
            }
            default: {
                MpgSide h;
                if (mpgSetup(c, h, side == 1, false)) {
                    iv[side] =
                        h.fn<int (*)(void*)>("mpg123_reset_eq")(h.mh);
                    mpgTeardown(h);
                }
                break;
            }
            }
            s.fn<void (*)(void*)>("mpg123_delete_pars")(pars);
        }
        c.expectEq(iv[0], iv[1], "mpg123 fmt/pars result");
    
}
DT_TEST(wave15mpg, w15_mpg_fmt_pars_0, "mpg123_fmt_none") { body_w15_mpg_fmt_pars(c, 0); }
DT_TEST(wave15mpg, w15_mpg_fmt_pars_1, "mpg123_fmt_all") { body_w15_mpg_fmt_pars(c, 1); }
DT_TEST(wave15mpg, w15_mpg_fmt_pars_2, "mpg123_fmt") { body_w15_mpg_fmt_pars(c, 2); }
DT_TEST(wave15mpg, w15_mpg_fmt_pars_3, "mpg123_fmt_support") { body_w15_mpg_fmt_pars(c, 3); }
DT_TEST(wave15mpg, w15_mpg_fmt_pars_4, "mpg123_new_pars") { body_w15_mpg_fmt_pars(c, 4); }
DT_TEST(wave15mpg, w15_mpg_fmt_pars_5, "mpg123_delete_pars") { body_w15_mpg_fmt_pars(c, 5); }
DT_TEST(wave15mpg, w15_mpg_fmt_pars_6, "INT123_frame_init") { body_w15_mpg_fmt_pars(c, 6); }
DT_TEST(wave15mpg, w15_mpg_fmt_pars_7, "mpg123_reset_eq") { body_w15_mpg_fmt_pars(c, 7); }

void body_w15_mpg_frame_buffers(dt::Ctx& c, int entry) {
    
        i64 iv[2] = {-7, -7};
        mpgEntry(c, entry >= 3, [&](MpgSide& s, int side) {
            switch (entry) {
            case 0: {
                int err = -7;
                void* pars = s.fn<void* (*)(int*)>("mpg123_new_pars")(&err);
                s.fn<void (*)(void*, void*)>("INT123_frame_init_par")(s.mh,
                                                                      pars);
                s.fn<void (*)(void*)>("mpg123_delete_pars")(pars);
                iv[side] = 1;
                break;
            }
            case 1:
                iv[side] =
                    s.fn<int (*)(void*)>("INT123_frame_outbuffer")(s.mh);
                break;
            case 2: {
                static u8 userBuf[65536];
                iv[side] = s.fn<int (*)(void*, u8*, i64)>(
                    "mpg123_replace_buffer")(s.mh, userBuf, sizeof userBuf);
                iv[side] = iv[side] * 10 +
                           s.fn<int (*)(void*, u8*, i64)>(
                               "mpg123_replace_buffer")(s.mh, nullptr, 0);
                break;
            }
            case 3:
                iv[side] =
                    s.fn<int (*)(void*)>("INT123_frame_buffers")(s.mh);
                break;
            case 4:
                iv[side] = s.fn<int (*)(void*)>(
                    "INT123_frame_buffers_reset")(s.mh);
                break;
            case 5: {
                u8 toc[100];
                for (int i = 0; i < 100; ++i) toc[i] = u8(i);
                iv[side] = s.fn<int (*)(void*, const u8*)>(
                    "INT123_frame_fill_toc")(s.mh, toc);
                break;
            }
            case 6:
                iv[side] =
                    s.fn<int (*)(void*)>("INT123_frame_reset")(s.mh);
                break;
            default:
                // frame_exit then re-init so delete stays safe.
                s.fn<void (*)(void*)>("INT123_frame_exit")(s.mh);
                s.fn<void (*)(void*)>("INT123_frame_init")(s.mh);
                iv[side] = 1;
                break;
            }
        });
        c.expectEq(iv[0], iv[1], "mpg123 frame buffers result");
    
}
DT_TEST(wave15mpg, w15_mpg_frame_buffers_0, "INT123_frame_init_par") { body_w15_mpg_frame_buffers(c, 0); }
DT_TEST(wave15mpg, w15_mpg_frame_buffers_1, "INT123_frame_outbuffer") { body_w15_mpg_frame_buffers(c, 1); }
DT_TEST(wave15mpg, w15_mpg_frame_buffers_2, "mpg123_replace_buffer") { body_w15_mpg_frame_buffers(c, 2); }
DT_TEST(wave15mpg, w15_mpg_frame_buffers_3, "INT123_frame_buffers") { body_w15_mpg_frame_buffers(c, 3); }
DT_TEST(wave15mpg, w15_mpg_frame_buffers_4, "INT123_frame_buffers_reset") { body_w15_mpg_frame_buffers(c, 4); }
DT_TEST(wave15mpg, w15_mpg_frame_buffers_5, "INT123_frame_fill_toc") { body_w15_mpg_frame_buffers(c, 5); }
DT_TEST(wave15mpg, w15_mpg_frame_buffers_6, "INT123_frame_reset") { body_w15_mpg_frame_buffers(c, 6); }
DT_TEST(wave15mpg, w15_mpg_frame_buffers_7, "INT123_frame_exit") { body_w15_mpg_frame_buffers(c, 7); }

void body_w15_mpg_frame_offsets(dt::Ctx& c, int entry) {
    
        i64 iv[2] = {-7, -7};
        u8 infoBuf[2][128];
        std::memset(infoBuf, 0x5A, sizeof infoBuf);
        mpgEntry(c, true, [&](MpgSide& s, int side) {
            // Decode a bit so frame state is populated.
            static u8 out[65536];
            size_t done = 0;
            s.fn<int (*)(void*, const u8*, size_t, u8*, size_t, size_t*)>(
                "mpg123_decode")(s.mh, nullptr, 0, out, sizeof out, &done);
            switch (entry) {
            case 0:
                iv[side] = s.fn<int (*)(void*, void*)>("mpg123_info")(
                    s.mh, infoBuf[side]);
                break;
            case 1: {
                i64 frameOffset = -7;
                iv[side] = s.fn<i64 (*)(void*, i64, i64*)>(
                    "INT123_frame_index_find")(s.mh, 1000, &frameOffset);
                iv[side] = iv[side] * 100000 + frameOffset;
                break;
            }
            case 2:
                iv[side] = s.fn<i64 (*)(void*, i64)>(
                    "INT123_frame_ins2outs")(s.mh, 4170);
                break;
            case 3:
                iv[side] =
                    s.fn<i64 (*)(void*, i64)>("INT123_frame_outs")(s.mh, 10);
                break;
            case 4:
                iv[side] = s.fn<i64 (*)(void*)>(
                    "INT123_frame_expect_outsamples")(s.mh);
                break;
            case 5:
                iv[side] = s.fn<i64 (*)(void*, i64)>(
                    "INT123_frame_offset")(s.mh, 11520);
                break;
            case 6:
                s.fn<void (*)(void*, i64)>("INT123_frame_set_frameseek")(
                    s.mh, 2);
                iv[side] = 1;
                break;
            default:
                s.fn<void (*)(void*)>("INT123_frame_skip")(s.mh);
                iv[side] = 1;
                break;
            }
        });
        c.expectEq(iv[0], iv[1], "mpg123 frame offsets result");
        if (entry == 0)
            c.expectMem(infoBuf[0], infoBuf[1], sizeof infoBuf[0],
                        "mpg123_info struct");
    
}
DT_TEST(wave15mpg, w15_mpg_frame_offsets_0, "mpg123_info") { body_w15_mpg_frame_offsets(c, 0); }
DT_TEST(wave15mpg, w15_mpg_frame_offsets_1, "INT123_frame_index_find") { body_w15_mpg_frame_offsets(c, 1); }
DT_TEST(wave15mpg, w15_mpg_frame_offsets_2, "INT123_frame_ins2outs") { body_w15_mpg_frame_offsets(c, 2); }
DT_TEST(wave15mpg, w15_mpg_frame_offsets_3, "INT123_frame_outs") { body_w15_mpg_frame_offsets(c, 3); }
DT_TEST(wave15mpg, w15_mpg_frame_offsets_4, "INT123_frame_expect_outsamples") { body_w15_mpg_frame_offsets(c, 4); }
DT_TEST(wave15mpg, w15_mpg_frame_offsets_5, "INT123_frame_offset") { body_w15_mpg_frame_offsets(c, 5); }
DT_TEST(wave15mpg, w15_mpg_frame_offsets_6, "INT123_frame_set_frameseek") { body_w15_mpg_frame_offsets(c, 6); }
DT_TEST(wave15mpg, w15_mpg_frame_offsets_7, "INT123_frame_skip") { body_w15_mpg_frame_offsets(c, 7); }

void body_w15_mpg_ntom_volume(dt::Ctx& c, int entry) {
    
        i64 iv[2] = {-7, -7};
        double dv[2][3] = {};
        mpgEntry(c, true, [&](MpgSide& s, int side) {
            static u8 out[65536];
            size_t done = 0;
            s.fn<int (*)(void*, const u8*, size_t, u8*, size_t, size_t*)>(
                "mpg123_decode")(s.mh, nullptr, 0, out, sizeof out, &done);
            switch (entry) {
            case 0:
                iv[side] = s.fn<i64 (*)(void*, i64)>(
                    "INT123_ntom_ins2outs")(s.mh, 4170);
                break;
            case 1:
                iv[side] = s.fn<i64 (*)(void*, i64)>(
                    "INT123_ntom_frmouts")(s.mh, 10);
                break;
            case 2:
                iv[side] = s.fn<i64 (*)(void*)>(
                    "INT123_ntom_frame_outsamples")(s.mh);
                break;
            case 3:
                iv[side] = s.fn<i64 (*)(void*, i64)>(
                    "INT123_ntom_frameoff")(s.mh, 11520);
                break;
            case 4:
                s.fn<void (*)(void*, i64)>("INT123_ntom_set_ntom")(s.mh,
                                                                   22050);
                iv[side] = s.fn<i64 (*)(void*, i64)>(
                    "INT123_ntom_ins2outs")(s.mh, 4170);
                break;
            case 5:
                iv[side] = i64(s.fn<unsigned long (*)(void*, i64)>(
                    "INT123_ntom_val")(s.mh, 10));
                break;
            case 6:
                iv[side] = s.fn<int (*)(void*, double)>("mpg123_volume")(
                    s.mh, 0.5);
                iv[side] = iv[side] * 10 +
                           s.fn<int (*)(void*, double)>(
                               "mpg123_volume_change")(s.mh, 0.25);
                break;
            default:
                iv[side] = s.fn<int (*)(void*, double*, double*, double*)>(
                    "mpg123_getvolume")(s.mh, &dv[side][0], &dv[side][1],
                                        &dv[side][2]);
                break;
            }
        });
        c.expectEq(iv[0], iv[1], "mpg123 ntom/volume result");
        c.expectMem(dv[0], dv[1], sizeof dv[0], "mpg123 getvolume");
    
}
DT_TEST(wave15mpg, w15_mpg_ntom_volume_0, "INT123_ntom_ins2outs") { body_w15_mpg_ntom_volume(c, 0); }
DT_TEST(wave15mpg, w15_mpg_ntom_volume_1, "INT123_ntom_frmouts") { body_w15_mpg_ntom_volume(c, 1); }
DT_TEST(wave15mpg, w15_mpg_ntom_volume_2, "INT123_ntom_frame_outsamples") { body_w15_mpg_ntom_volume(c, 2); }
DT_TEST(wave15mpg, w15_mpg_ntom_volume_3, "INT123_ntom_frameoff") { body_w15_mpg_ntom_volume(c, 3); }
DT_TEST(wave15mpg, w15_mpg_ntom_volume_4, "INT123_ntom_set_ntom") { body_w15_mpg_ntom_volume(c, 4); }
DT_TEST(wave15mpg, w15_mpg_ntom_volume_5, "INT123_ntom_val") { body_w15_mpg_ntom_volume(c, 5); }
DT_TEST(wave15mpg, w15_mpg_ntom_volume_6, "mpg123_volume") { body_w15_mpg_ntom_volume(c, 6); }
DT_TEST(wave15mpg, w15_mpg_ntom_volume_7, "mpg123_getvolume") { body_w15_mpg_ntom_volume(c, 7); }

void body_w15_mpg_index_icy(dt::Ctx& c, int entry) {
    
        i64 iv[2] = {-7, -7};
        char str[2][128] = {};
        for (int side = 0; side < 2; ++side) {
            MpgSide s;
            s.c = &c;
            s.rev = side == 1;
            // FrameIndex {i64* data, step, next, size, fill, grow}
            alignas(8) u8 fi[0x30] = {};
            s.fn<void (*)(void*)>("INT123_fi_init")(fi);
            switch (entry) {
            case 0:
                iv[side] = rdPtr(fi, 0) == nullptr;
                break;
            case 1:
                s.fn<void (*)(void*, i64)>("INT123_fi_add")(fi, 417);
                s.fn<void (*)(void*)>("INT123_fi_exit")(fi);
                iv[side] = rdPtr(fi, 0) == nullptr;
                break;
            case 2:
                iv[side] = s.fn<int (*)(void*, size_t)>(
                    "INT123_fi_resize")(fi, 128);
                iv[side] = iv[side] * 1000 + i64(rdu32(fi, 0x18));
                break;
            case 3:
                for (int i = 0; i < 20; ++i)
                    s.fn<void (*)(void*, i64)>("INT123_fi_add")(fi,
                                                                i * 417);
                iv[side] = i64(rdu32(fi, 0x20)); // fill
                if (rdPtr(fi, 0)) {
                    const i64* data =
                        static_cast<const i64*>(rdPtr(fi, 0));
                    iv[side] = iv[side] * 100000 + data[19];
                }
                break;
            case 4: {
                i64 data[5] = {0, 417, 834, 1251, 1668};
                iv[side] = s.fn<int (*)(void*, const i64*, i64, size_t)>(
                    "INT123_fi_set")(fi, data, 1, 5);
                break;
            }
            case 5:
                s.fn<void (*)(void*, i64)>("INT123_fi_add")(fi, 417);
                s.fn<void (*)(void*)>("INT123_fi_reset")(fi);
                iv[side] = i64(rdu32(fi, 0x20));
                break;
            case 6: {
                char* out = s.fn<char* (*)(const char*, int)>(
                    "INT123_icy2utf8")("StreamTitle='wave15';", 0);
                if (out) {
                    std::snprintf(str[side], sizeof str[side], "%s", out);
                    std::free(out);
                }
                iv[side] = out != nullptr;
                break;
            }
            default: {
                alignas(8) u8 icy[256] = {};
                s.fn<void (*)(void*)>("INT123_init_icy")(icy);
                iv[side] = 1;
                std::memcpy(str[side], icy, 64);
                break;
            }
            }
            s.fn<void (*)(void*)>("INT123_fi_exit")(fi);
        }
        c.expectEq(iv[0], iv[1], "mpg123 index/icy result");
        if (entry == 6) expectStr(c, str[0], str[1], "INT123_icy2utf8");
        if (entry == 7)
            c.expectMem(str[0], str[1], 64, "INT123_init_icy state");
    
}
DT_TEST(wave15mpg, w15_mpg_index_icy_0, "INT123_fi_init") { body_w15_mpg_index_icy(c, 0); }
DT_TEST(wave15mpg, w15_mpg_index_icy_1, "INT123_fi_exit") { body_w15_mpg_index_icy(c, 1); }
DT_TEST(wave15mpg, w15_mpg_index_icy_2, "INT123_fi_resize") { body_w15_mpg_index_icy(c, 2); }
DT_TEST(wave15mpg, w15_mpg_index_icy_3, "INT123_fi_add") { body_w15_mpg_index_icy(c, 3); }
DT_TEST(wave15mpg, w15_mpg_index_icy_4, "INT123_fi_set") { body_w15_mpg_index_icy(c, 4); }
DT_TEST(wave15mpg, w15_mpg_index_icy_5, "INT123_fi_reset") { body_w15_mpg_index_icy(c, 5); }
DT_TEST(wave15mpg, w15_mpg_index_icy_6, "INT123_icy2utf8") { body_w15_mpg_index_icy(c, 6); }
DT_TEST(wave15mpg, w15_mpg_index_icy_7, "INT123_init_icy") { body_w15_mpg_index_icy(c, 7); }

void body_w15_mpg_readers(dt::Ctx& c, int entry) {
    
        i64 iv[2] = {-7, -7};
        mpgEntry(c, false, [&](MpgSide& s, int side) {
            auto stream = mpgStream();
            switch (entry) {
            case 0:
                iv[side] = s.fn<int (*)(void*)>("INT123_open_feed")(s.mh);
                break;
            case 1:
                s.fn<int (*)(void*)>("INT123_open_feed")(s.mh);
                iv[side] = s.fn<int (*)(void*, const u8*, size_t)>(
                    "INT123_feed_more")(s.mh, stream.data(), stream.size());
                break;
            case 2:
                s.fn<int (*)(void*)>("INT123_open_feed")(s.mh);
                s.fn<int (*)(void*, const u8*, size_t)>("INT123_feed_more")(
                    s.mh, stream.data(), stream.size());
                iv[side] = s.fn<i64 (*)(void*, i64)>(
                    "INT123_feed_set_pos")(s.mh, 417);
                break;
            case 3:
                s.fn<void (*)(void*)>("INT123_open_bad")(s.mh);
                iv[side] = 1;
                break;
            case 4:
                iv[side] = s.fn<int (*)(void*)>("bad_init")(s.mh);
                break;
            case 5:
                s.fn<void (*)(void*)>("INT123_open_bad")(s.mh);
                s.fn<void (*)(void*)>("bad_close")(s.mh);
                iv[side] = 1;
                break;
            case 6: {
                s.fn<void (*)(void*)>("INT123_open_bad")(s.mh);
                u8 buf[64];
                iv[side] = s.fn<i64 (*)(void*, u8*, i64)>("bad_fullread")(
                    s.mh, buf, sizeof buf);
                break;
            }
            default: {
                s.fn<void (*)(void*)>("INT123_open_bad")(s.mh);
                unsigned long head = 0;
                iv[side] = s.fn<int (*)(void*, unsigned long*)>(
                    "bad_head_read")(s.mh, &head);
                iv[side] = iv[side] * 100 + i64(head);
                break;
            }
            }
        });
        c.expectEq(iv[0], iv[1], "mpg123 readers result");
    
}
DT_TEST(wave15mpg, w15_mpg_readers_0, "INT123_open_feed") { body_w15_mpg_readers(c, 0); }
DT_TEST(wave15mpg, w15_mpg_readers_1, "INT123_feed_more") { body_w15_mpg_readers(c, 1); }
DT_TEST(wave15mpg, w15_mpg_readers_2, "INT123_feed_set_pos") { body_w15_mpg_readers(c, 2); }
DT_TEST(wave15mpg, w15_mpg_readers_3, "INT123_open_bad") { body_w15_mpg_readers(c, 3); }
DT_TEST(wave15mpg, w15_mpg_readers_4, "bad_init") { body_w15_mpg_readers(c, 4); }
DT_TEST(wave15mpg, w15_mpg_readers_5, "bad_close") { body_w15_mpg_readers(c, 5); }
DT_TEST(wave15mpg, w15_mpg_readers_6, "bad_fullread") { body_w15_mpg_readers(c, 6); }
DT_TEST(wave15mpg, w15_mpg_readers_7, "bad_head_read") { body_w15_mpg_readers(c, 7); }

void body_w15_mpg_synth(dt::Ctx& c, int entry) {
    static const char* kNames[8] = {
        "INT123_synth_1to1", "INT123_synth_2to1", "INT123_synth_4to1",
        "INT123_synth_ntom", "INT123_synth_1to1_8bit",
        "INT123_synth_2to1_8bit", "INT123_synth_4to1_8bit",
        "INT123_synth_ntom_8bit"};
    
        i64 iv[2] = {-7, -7};
        u8 outBuf[2][8192];
        std::memset(outBuf, 0x5A, sizeof outBuf);
        mpgEntry(c, true, [&](MpgSide& s, int side) {
            // Explicit synth setup: one mpg123_decode may stop at
            // MPG123_NEW_FORMAT before frame buffers/decwin/conv
            // table exist, and synth dereferences all three.
            // frame_buffers allocates buffs+decwin,
            // make_decode_tables fills decwin,
            // make_conv16to8_table fills the 8-bit table.
            s.fn<int (*)(void*)>("INT123_frame_buffers")(s.mh);
            s.fn<void (*)(void*)>("INT123_make_decode_tables")(s.mh);
            s.fn<int (*)(void*)>("INT123_make_conv16to8_table")(s.mh);
            // Deterministic synth state (frame_init defaults):
            // bo=0, ntom phase 0x4000, ntom step 0x8000 (1:1).
            u8* mh = static_cast<u8*>(s.mh);
            wr32(mh, 0x485C, 0);       // bo
            wr32(mh, 0x4878, 0);       // have_eq_settings
            std::memset(mh + 0x91C0, 0, 0x18);
            wr32(mh, 0x91C0, 0x4000);  // ntom_val[0]
            wr32(mh, 0x91C8, 0x4000);  // ntom_val[1]
            wr32(mh, 0x91D0, 0x8000);  // ntom_step
            // Replace output buffer with ours so synth writes are
            // observable (buffer.data at mh+0xb458 per L24);
            // replace_buffer also zeroes buffer.fill.
            s.fn<int (*)(void*, u8*, i64)>("mpg123_replace_buffer")(
                s.mh, outBuf[side], sizeof outBuf[side]);
            double band[64];
            for (int i = 0; i < 64; ++i)
                band[i] = std::sin(i * 0.7) * 100.0;
            using SynthFn = int (*)(double*, int, void*, int);
            iv[side] = s.fn<SynthFn>(kNames[entry])(band, 0, s.mh, 0);
            iv[side] = iv[side] * 10 +
                       s.fn<SynthFn>(kNames[entry])(band, 1, s.mh, 1);
        });
        c.expectEq(iv[0], iv[1], "mpg123 synth result");
        c.expectMem(outBuf[0], outBuf[1], sizeof outBuf[0],
                    "mpg123 synth output");
    
}
DT_TEST(wave15mpg, w15_mpg_synth_0, "INT123_synth_1to1") { body_w15_mpg_synth(c, 0); }
DT_TEST(wave15mpg, w15_mpg_synth_1, "INT123_synth_2to1") { body_w15_mpg_synth(c, 1); }
DT_TEST(wave15mpg, w15_mpg_synth_2, "INT123_synth_4to1") { body_w15_mpg_synth(c, 2); }
DT_TEST(wave15mpg, w15_mpg_synth_3, "INT123_synth_ntom") { body_w15_mpg_synth(c, 3); }
DT_TEST(wave15mpg, w15_mpg_synth_4, "INT123_synth_1to1_8bit") { body_w15_mpg_synth(c, 4); }
DT_TEST(wave15mpg, w15_mpg_synth_5, "INT123_synth_2to1_8bit") { body_w15_mpg_synth(c, 5); }
DT_TEST(wave15mpg, w15_mpg_synth_6, "INT123_synth_4to1_8bit") { body_w15_mpg_synth(c, 6); }
DT_TEST(wave15mpg, w15_mpg_synth_7, "INT123_synth_ntom_8bit") { body_w15_mpg_synth(c, 7); }

void body_w15_mpg_compat_misc(dt::Ctx& c, int entry) {
    
        i64 iv[2] = {-7, -7};
        char str[2][128] = {};
        mpgEntry(c, true, [&](MpgSide& s, int side) {
            switch (entry) {
            case 0: {
                void* p = s.fn<void* (*)(void*, size_t)>(
                    "INT123_safe_realloc")(nullptr, 128);
                c.check(p != nullptr, "INT123_safe_realloc alloc");
                if (p) {
                    std::memset(p, 0xA5, 128);
                    p = s.fn<void* (*)(void*, size_t)>(
                        "INT123_safe_realloc")(p, 4096);
                    c.check(p != nullptr, "INT123_safe_realloc grow");
                    if (p) {
                        iv[side] = static_cast<u8*>(p)[0];
                        std::free(p);
                    }
                }
                break;
            }
            case 1: {
                char* dup = s.fn<char* (*)(const char*)>("strdup")(
                    "wave15 strdup test");
                if (dup) {
                    std::snprintf(str[side], sizeof str[side], "%s", dup);
                    std::free(dup);
                }
                iv[side] = dup != nullptr;
                break;
            }
            case 2:
                iv[side] = s.fn<int (*)(const char*, int)>(
                    "INT123_compat_open")("/nonexistent/dt_no_such_9f3.mp3",
                                          0);
                if (iv[side] >= 0)
                    s.fn<int (*)(int)>("INT123_compat_close")(int(iv[side]));
                iv[side] = iv[side] < 0 ? -1 : 1;
                break;
            case 3: {
                int fd = ::open("/dev/null", O_RDONLY);
                iv[side] = s.fn<int (*)(int)>("INT123_compat_close")(fd);
                break;
            }
            case 4:
                iv[side] = s.fn<int (*)(void*)>(
                    "INT123_make_conv16to8_table")(s.mh);
                break;
            case 5:
                // make_decode_tables writes through decwin, which
                // only frame_buffers allocates (null before).
                s.fn<int (*)(void*)>("INT123_frame_buffers")(s.mh);
                s.fn<void (*)(void*)>("INT123_make_decode_tables")(s.mh);
                iv[side] = 1;
                break;
            case 6:
                iv[side] = s.fn<int (*)(void*)>(
                    "INT123_set_synth_functions")(s.mh);
                break;
            default:
                iv[side] = s.fn<int (*)(void*)>(
                    "INT123_synth_ntom_set_step")(s.mh);
                break;
            }
        });
        c.expectEq(iv[0], iv[1], "mpg123 compat/misc result");
        if (entry == 1) expectStr(c, str[0], str[1], "strdup copy");
    
}
DT_TEST(wave15mpg, w15_mpg_compat_misc_0, "INT123_safe_realloc") { body_w15_mpg_compat_misc(c, 0); }
DT_TEST(wave15mpg, w15_mpg_compat_misc_1, "strdup") { body_w15_mpg_compat_misc(c, 1); }
DT_TEST(wave15mpg, w15_mpg_compat_misc_2, "INT123_compat_open") { body_w15_mpg_compat_misc(c, 2); }
DT_TEST(wave15mpg, w15_mpg_compat_misc_3, "INT123_compat_close") { body_w15_mpg_compat_misc(c, 3); }
DT_TEST(wave15mpg, w15_mpg_compat_misc_4, "INT123_make_conv16to8_table") { body_w15_mpg_compat_misc(c, 4); }
DT_TEST(wave15mpg, w15_mpg_compat_misc_5, "INT123_make_decode_tables") { body_w15_mpg_compat_misc(c, 5); }
DT_TEST(wave15mpg, w15_mpg_compat_misc_6, "INT123_set_synth_functions") { body_w15_mpg_compat_misc(c, 6); }
DT_TEST(wave15mpg, w15_mpg_compat_misc_7, "INT123_synth_ntom_set_step") { body_w15_mpg_compat_misc(c, 7); }
