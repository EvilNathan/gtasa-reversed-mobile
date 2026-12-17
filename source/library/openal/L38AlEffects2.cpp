// L38_openal implementation. Logic from disassembly of libGTASA.so
// (ab39a4ce...); upstream OpenAL Soft used only as naming reference.
// Labels: TERAMATI = observed, INFERENSI = inferred, BELUM TERBUKTI =
// not proven. Shortcuts are commented at each site.
#include "L38AlEffects2.h"
#include <algorithm>
#include <cctype>
#include <cfenv>
#include <cmath>
#include <csignal>
#include <cstdlib>
#include <cstring>
#include <sched.h>

using namespace l38;
namespace {
constexpr float kPi = 3.1415927410125732f;
constexpr float kTwoPi = 6.2831854820251465f;

void spinLock(std::atomic<int> &a) {
    // TERAMATI: exchange(1) spin with sched_yield.
    while (a.exchange(1, std::memory_order_acquire) == 1) sched_yield();
}
void spinUnlock(std::atomic<int> &a) {
    a.store(0, std::memory_order_release);
}
// ReadLock inlined in New/FreeThunkEntry (TERAMATI order).
void readLock(L38RWLock &l) {
    spinLock(l.f[3]); spinLock(l.f[2]);
    if (l.f[0].fetch_add(1) == 0) spinLock(l.f[4]);
    spinUnlock(l.f[2]); spinUnlock(l.f[3]);
}
void writeLock(L38RWLock &l) {
    if (l.f[1].fetch_add(1) == 0) spinLock(l.f[2]);
    spinLock(l.f[4]);
}
void writeUnlock(L38RWLock &l) {
    spinUnlock(l.f[4]);
    if (l.f[1].fetch_sub(1) == 1) spinUnlock(l.f[2]);
}
} // namespace

extern "C" void ReadUnlock(L38RWLock *lock) {
    // TERAMATI 0x2f7c08: decrement readCount; on reaching 0 clear +0x10.
    if (lock->f[0].fetch_sub(1) == 1) spinUnlock(lock->f[4]);
}

// ---------------------------------------------------------------- error
extern "C" void alSetError(L38Context *context, int error) {
    // TERAMATI 0x2ebfb0: TrapALError -> raise(5=SIGTRAP); first error wins
    // (compare-exchange 0 -> error at context+0x60).
    if (TrapALError) raise(5);
    int expected = 0;
    context->error.compare_exchange_strong(expected, error);
}

extern "C" int alGetError() {
    // TERAMATI 0x3069f0: no context -> trap check, return 0xa004;
    // else atomic exchange error with 0 and DecRef.
    L38Context *ctx = GetContextRef();
    if (!ctx) {
        if (TrapALError) raise(5);
        return 0xa004; // AL_INVALID_OPERATION
    }
    int err = ctx->error.exchange(0);
    ALCcontext_DecRef(ctx);
    return err;
}

// ---------------------------------------------------------------- thunk
// Single definition of the thunk globals (orig ThunkLock 0x14,
// ThunkArraySize +0x14, ThunkArray +0x18; TERAMATI). Other chunks
// used to declare their own namespace copies or extern "C" stubs,
// so New/FreeThunkEntry operated on different state per chunk and
// alGenAuxiliaryEffectSlots bound a zero stub (wave15al triage).
extern "C" {
L38RWLock ThunkLock;
unsigned ThunkArraySize = 0;
std::atomic<int> *ThunkArray = nullptr;
} // extern "C"

extern "C" void ThunkInit() {
    // TERAMATI 0x2f95cc: zero lock, size=1, array=calloc(1,4).
    for (auto &a : ThunkLock.f) a.store(0);
    ThunkArraySize = 1;
    ThunkArray = static_cast<std::atomic<int> *>(calloc(1, sizeof(int)));
}

extern "C" void ThunkExit() {
    // TERAMATI 0x311820: free array, null it, size=0 (lock untouched).
    free(ThunkArray);
    ThunkArray = nullptr;
    ThunkArraySize = 0;
}

extern "C" int NewThunkEntry(unsigned *id) {
    // TERAMATI 0x2ec114: read-lock scan exchanging entries to 1; first
    // free slot wins, *id = index+1. If none, write-lock, realloc double,
    // zero new half, take slot at old size (no rescan -- race quirk).
    // Realloc failure: log if LogLevel, return 0xa005.
    readLock(ThunkLock);
    unsigned i = 0;
    for (; i < ThunkArraySize; ++i) {
        if (ThunkArray[i].exchange(1) == 0) {
            ReadUnlock(&ThunkLock);
            *id = i + 1;
            return 0;
        }
    }
    ReadUnlock(&ThunkLock);
    writeLock(ThunkLock);
    auto *grown = static_cast<std::atomic<int> *>(
        realloc(ThunkArray, ThunkArraySize * 2 * sizeof(int)));
    if (!grown) {
        writeUnlock(ThunkLock);
        if (LogLevel)
            al_print("(EE)", "NewThunkEntry",
                     "Realloc failed to increase to %u entries!\n",
                     ThunkArraySize * 2);
        return 0xa005; // AL_OUT_OF_MEMORY
    }
    for (unsigned k = 0; k < ThunkArraySize; ++k) grown[ThunkArraySize + k].store(0);
    ThunkArray = grown;
    ThunkArray[i].store(1);
    ThunkArraySize *= 2;
    writeUnlock(ThunkLock);
    *id = i + 1;
    return 0;
}

extern "C" void FreeThunkEntry(unsigned id) {
    // TERAMATI 0x2ec6f8: read-lock; if id-1 < size (unsigned) clear entry.
    readLock(ThunkLock);
    if (id - 1 < ThunkArraySize) ThunkArray[id - 1].store(0);
    ReadUnlock(&ThunkLock);
}

// ------------------------------------------------------------- extension
extern "C" int alIsExtensionPresent(const char *name) {
    // TERAMATI 0x306a48: no context -> 0 (no error set); null name ->
    // alSetError(0xa003) inlined; else case-insensitive whole-word search
    // in context extension string (space-separated).
    L38Context *ctx = GetContextRef();
    if (!ctx) return 0;
    int result = 0;
    if (!name) {
        alSetError(ctx, 0xa003); // AL_INVALID_VALUE
    } else if (ctx->extensionString && ctx->extensionString[0]) {
        size_t len = strlen(name);
        const char *p = ctx->extensionString;
        while (p && *p) {
            if (strncasecmp(p, name, len) == 0 &&
                (p[len] == '\0' || isspace((unsigned char)p[len]))) {
                result = 1;
                break;
            }
            p = strchr(p, ' ');
            if (!p) break;
            ++p;
            while (*p && isspace((unsigned char)*p)) ++p;
        }
    }
    ALCcontext_DecRef(ctx);
    return result;
}

namespace {
// Tables extracted from .data.rel.ro at 0x822c80 (152 procs) and
// 0x823610 (259 enums); sentinel entry is {NULL,0} (TERAMATI), so an
// unknown enum returns 0, not -1. Proc addresses are not reproduced
// (shortcut): known names return a non-null sentinel pointer.
static const char *const kProcNames[152] = {
    "alcCreateContext",
    "alcMakeContextCurrent",
    "alcProcessContext",
    "alcSuspendContext",
    "alcDestroyContext",
    "alcGetCurrentContext",
    "alcGetContextsDevice",
    "alcOpenDevice",
    "alcCloseDevice",
    "alcGetError",
    "alcIsExtensionPresent",
    "alcGetProcAddress",
    "alcGetEnumValue",
    "alcGetString",
    "alcGetIntegerv",
    "alcCaptureOpenDevice",
    "alcCaptureCloseDevice",
    "alcCaptureStart",
    "alcCaptureStop",
    "alcCaptureSamples",
    "alcSetThreadContext",
    "alcGetThreadContext",
    "alcLoopbackOpenDeviceSOFT",
    "alcIsRenderFormatSupportedSOFT",
    "alcRenderSamplesSOFT",
    "alEnable",
    "alDisable",
    "alIsEnabled",
    "alGetString",
    "alGetBooleanv",
    "alGetIntegerv",
    "alGetFloatv",
    "alGetDoublev",
    "alGetBoolean",
    "alGetInteger",
    "alGetFloat",
    "alGetDouble",
    "alGetError",
    "alIsExtensionPresent",
    "alGetProcAddress",
    "alGetEnumValue",
    "alListenerf",
    "alListener3f",
    "alListenerfv",
    "alListeneri",
    "alListener3i",
    "alListeneriv",
    "alGetListenerf",
    "alGetListener3f",
    "alGetListenerfv",
    "alGetListeneri",
    "alGetListener3i",
    "alGetListeneriv",
    "alGenSources",
    "alDeleteSources",
    "alIsSource",
    "alSourcef",
    "alSource3f",
    "alSourcefv",
    "alSourcei",
    "alSource3i",
    "alSourceiv",
    "alGetSourcef",
    "alGetSource3f",
    "alGetSourcefv",
    "alGetSourcei",
    "alGetSource3i",
    "alGetSourceiv",
    "alSourcePlayv",
    "alSourceStopv",
    "alSourceRewindv",
    "alSourcePausev",
    "alSourcePlay",
    "alSourceStop",
    "alSourceRewind",
    "alSourcePause",
    "alSourceQueueBuffers",
    "alSourceUnqueueBuffers",
    "alGenBuffers",
    "alDeleteBuffers",
    "alIsBuffer",
    "alBufferData",
    "alBufferf",
    "alBuffer3f",
    "alBufferfv",
    "alBufferi",
    "alBuffer3i",
    "alBufferiv",
    "alGetBufferf",
    "alGetBuffer3f",
    "alGetBufferfv",
    "alGetBufferi",
    "alGetBuffer3i",
    "alGetBufferiv",
    "alDopplerFactor",
    "alDopplerVelocity",
    "alSpeedOfSound",
    "alDistanceModel",
    "alGenFilters",
    "alDeleteFilters",
    "alIsFilter",
    "alFilteri",
    "alFilteriv",
    "alFilterf",
    "alFilterfv",
    "alGetFilteri",
    "alGetFilteriv",
    "alGetFilterf",
    "alGetFilterfv",
    "alGenEffects",
    "alDeleteEffects",
    "alIsEffect",
    "alEffecti",
    "alEffectiv",
    "alEffectf",
    "alEffectfv",
    "alGetEffecti",
    "alGetEffectiv",
    "alGetEffectf",
    "alGetEffectfv",
    "alGenAuxiliaryEffectSlots",
    "alDeleteAuxiliaryEffectSlots",
    "alIsAuxiliaryEffectSlot",
    "alAuxiliaryEffectSloti",
    "alAuxiliaryEffectSlotiv",
    "alAuxiliaryEffectSlotf",
    "alAuxiliaryEffectSlotfv",
    "alGetAuxiliaryEffectSloti",
    "alGetAuxiliaryEffectSlotiv",
    "alGetAuxiliaryEffectSlotf",
    "alGetAuxiliaryEffectSlotfv",
    "alBufferSubDataSOFT",
    "alBufferSamplesSOFT",
    "alBufferSubSamplesSOFT",
    "alGetBufferSamplesSOFT",
    "alIsBufferFormatSupportedSOFT",
    "alDeferUpdatesSOFT",
    "alProcessUpdatesSOFT",
    "alSourcedSOFT",
    "alSource3dSOFT",
    "alSourcedvSOFT",
    "alGetSourcedSOFT",
    "alGetSource3dSOFT",
    "alGetSourcedvSOFT",
    "alSourcei64SOFT",
    "alSource3i64SOFT",
    "alSourcei64vSOFT",
    "alGetSourcei64SOFT",
    "alGetSource3i64SOFT",
    "alGetSourcei64vSOFT",
    "alSetConfigMOB",
    "alcDeviceEnableHrtfMOB",
};
static const struct { const char *name; int value; } kEnumValues[259] = {
    {"ALC_INVALID", 0},
    {"ALC_FALSE", 0},
    {"ALC_TRUE", 1},
    {"ALC_MAJOR_VERSION", 4096},
    {"ALC_MINOR_VERSION", 4097},
    {"ALC_ATTRIBUTES_SIZE", 4098},
    {"ALC_ALL_ATTRIBUTES", 4099},
    {"ALC_DEFAULT_DEVICE_SPECIFIER", 4100},
    {"ALC_DEVICE_SPECIFIER", 4101},
    {"ALC_ALL_DEVICES_SPECIFIER", 4115},
    {"ALC_DEFAULT_ALL_DEVICES_SPECIFIER", 4114},
    {"ALC_EXTENSIONS", 4102},
    {"ALC_FREQUENCY", 4103},
    {"ALC_REFRESH", 4104},
    {"ALC_SYNC", 4105},
    {"ALC_MONO_SOURCES", 4112},
    {"ALC_STEREO_SOURCES", 4113},
    {"ALC_CAPTURE_DEVICE_SPECIFIER", 784},
    {"ALC_CAPTURE_DEFAULT_DEVICE_SPECIFIER", 785},
    {"ALC_CAPTURE_SAMPLES", 786},
    {"ALC_CONNECTED", 787},
    {"ALC_EFX_MAJOR_VERSION", 131073},
    {"ALC_EFX_MINOR_VERSION", 131074},
    {"ALC_MAX_AUXILIARY_SENDS", 131075},
    {"ALC_FORMAT_CHANNELS_SOFT", 6544},
    {"ALC_FORMAT_TYPE_SOFT", 6545},
    {"ALC_MONO_SOFT", 5376},
    {"ALC_STEREO_SOFT", 5377},
    {"ALC_QUAD_SOFT", 5379},
    {"ALC_5POINT1_SOFT", 5380},
    {"ALC_6POINT1_SOFT", 5381},
    {"ALC_7POINT1_SOFT", 5382},
    {"ALC_BYTE_SOFT", 5120},
    {"ALC_UNSIGNED_BYTE_SOFT", 5121},
    {"ALC_SHORT_SOFT", 5122},
    {"ALC_UNSIGNED_SHORT_SOFT", 5123},
    {"ALC_INT_SOFT", 5124},
    {"ALC_UNSIGNED_INT_SOFT", 5125},
    {"ALC_FLOAT_SOFT", 5126},
    {"ALC_NO_ERROR", 0},
    {"ALC_INVALID_DEVICE", 40961},
    {"ALC_INVALID_CONTEXT", 40962},
    {"ALC_INVALID_ENUM", 40963},
    {"ALC_INVALID_VALUE", 40964},
    {"ALC_OUT_OF_MEMORY", 40965},
    {"AL_INVALID", -1},
    {"AL_NONE", 0},
    {"AL_FALSE", 0},
    {"AL_TRUE", 1},
    {"AL_SOURCE_RELATIVE", 514},
    {"AL_CONE_INNER_ANGLE", 4097},
    {"AL_CONE_OUTER_ANGLE", 4098},
    {"AL_PITCH", 4099},
    {"AL_POSITION", 4100},
    {"AL_DIRECTION", 4101},
    {"AL_VELOCITY", 4102},
    {"AL_LOOPING", 4103},
    {"AL_BUFFER", 4105},
    {"AL_GAIN", 4106},
    {"AL_MIN_GAIN", 4109},
    {"AL_MAX_GAIN", 4110},
    {"AL_ORIENTATION", 4111},
    {"AL_REFERENCE_DISTANCE", 4128},
    {"AL_ROLLOFF_FACTOR", 4129},
    {"AL_CONE_OUTER_GAIN", 4130},
    {"AL_MAX_DISTANCE", 4131},
    {"AL_SEC_OFFSET", 4132},
    {"AL_SAMPLE_OFFSET", 4133},
    {"AL_SAMPLE_RW_OFFSETS_SOFT", 4146},
    {"AL_BYTE_OFFSET", 4134},
    {"AL_BYTE_RW_OFFSETS_SOFT", 4145},
    {"AL_SOURCE_TYPE", 4135},
    {"AL_STATIC", 4136},
    {"AL_STREAMING", 4137},
    {"AL_UNDETERMINED", 4144},
    {"AL_METERS_PER_UNIT", 131076},
    {"AL_DIRECT_CHANNELS_SOFT", 4147},
    {"AL_DIRECT_FILTER", 131077},
    {"AL_AUXILIARY_SEND_FILTER", 131078},
    {"AL_AIR_ABSORPTION_FACTOR", 131079},
    {"AL_ROOM_ROLLOFF_FACTOR", 131080},
    {"AL_CONE_OUTER_GAINHF", 131081},
    {"AL_DIRECT_FILTER_GAINHF_AUTO", 131082},
    {"AL_AUXILIARY_SEND_FILTER_GAIN_AUTO", 131083},
    {"AL_AUXILIARY_SEND_FILTER_GAINHF_AUTO", 131084},
    {"AL_SOURCE_STATE", 4112},
    {"AL_INITIAL", 4113},
    {"AL_PLAYING", 4114},
    {"AL_PAUSED", 4115},
    {"AL_STOPPED", 4116},
    {"AL_BUFFERS_QUEUED", 4117},
    {"AL_BUFFERS_PROCESSED", 4118},
    {"AL_FORMAT_MONO8", 4352},
    {"AL_FORMAT_MONO16", 4353},
    {"AL_FORMAT_MONO_FLOAT32", 65552},
    {"AL_FORMAT_MONO_DOUBLE_EXT", 65554},
    {"AL_FORMAT_STEREO8", 4354},
    {"AL_FORMAT_STEREO16", 4355},
    {"AL_FORMAT_STEREO_FLOAT32", 65553},
    {"AL_FORMAT_STEREO_DOUBLE_EXT", 65555},
    {"AL_FORMAT_MONO_IMA4", 4864},
    {"AL_FORMAT_STEREO_IMA4", 4865},
    {"AL_FORMAT_QUAD8_LOKI", 65540},
    {"AL_FORMAT_QUAD16_LOKI", 65541},
    {"AL_FORMAT_QUAD8", 4612},
    {"AL_FORMAT_QUAD16", 4613},
    {"AL_FORMAT_QUAD32", 4614},
    {"AL_FORMAT_51CHN8", 4618},
    {"AL_FORMAT_51CHN16", 4619},
    {"AL_FORMAT_51CHN32", 4620},
    {"AL_FORMAT_61CHN8", 4621},
    {"AL_FORMAT_61CHN16", 4622},
    {"AL_FORMAT_61CHN32", 4623},
    {"AL_FORMAT_71CHN8", 4624},
    {"AL_FORMAT_71CHN16", 4625},
    {"AL_FORMAT_71CHN32", 4626},
    {"AL_FORMAT_REAR8", 4615},
    {"AL_FORMAT_REAR16", 4616},
    {"AL_FORMAT_REAR32", 4617},
    {"AL_FORMAT_MONO_MULAW", 65556},
    {"AL_FORMAT_MONO_MULAW_EXT", 65556},
    {"AL_FORMAT_STEREO_MULAW", 65557},
    {"AL_FORMAT_STEREO_MULAW_EXT", 65557},
    {"AL_FORMAT_QUAD_MULAW", 65569},
    {"AL_FORMAT_51CHN_MULAW", 65571},
    {"AL_FORMAT_61CHN_MULAW", 65572},
    {"AL_FORMAT_71CHN_MULAW", 65573},
    {"AL_FORMAT_REAR_MULAW", 65570},
    {"AL_FORMAT_MONO_ALAW_EXT", 65558},
    {"AL_FORMAT_STEREO_ALAW_EXT", 65559},
    {"AL_MONO8_SOFT", 4352},
    {"AL_MONO16_SOFT", 4353},
    {"AL_MONO32F_SOFT", 65552},
    {"AL_STEREO8_SOFT", 4354},
    {"AL_STEREO16_SOFT", 4355},
    {"AL_STEREO32F_SOFT", 65553},
    {"AL_QUAD8_SOFT", 4612},
    {"AL_QUAD16_SOFT", 4613},
    {"AL_QUAD32F_SOFT", 4614},
    {"AL_REAR8_SOFT", 4615},
    {"AL_REAR16_SOFT", 4616},
    {"AL_REAR32F_SOFT", 4617},
    {"AL_5POINT1_8_SOFT", 4618},
    {"AL_5POINT1_16_SOFT", 4619},
    {"AL_5POINT1_32F_SOFT", 4620},
    {"AL_6POINT1_8_SOFT", 4621},
    {"AL_6POINT1_16_SOFT", 4622},
    {"AL_6POINT1_32F_SOFT", 4623},
    {"AL_7POINT1_8_SOFT", 4624},
    {"AL_7POINT1_16_SOFT", 4625},
    {"AL_7POINT1_32F_SOFT", 4626},
    {"AL_MONO_SOFT", 5376},
    {"AL_STEREO_SOFT", 5377},
    {"AL_QUAD_SOFT", 5379},
    {"AL_REAR_SOFT", 5378},
    {"AL_5POINT1_SOFT", 5380},
    {"AL_6POINT1_SOFT", 5381},
    {"AL_7POINT1_SOFT", 5382},
    {"AL_BYTE_SOFT", 5120},
    {"AL_UNSIGNED_BYTE_SOFT", 5121},
    {"AL_SHORT_SOFT", 5122},
    {"AL_UNSIGNED_SHORT_SOFT", 5123},
    {"AL_INT_SOFT", 5124},
    {"AL_UNSIGNED_INT_SOFT", 5125},
    {"AL_FLOAT_SOFT", 5126},
    {"AL_DOUBLE_SOFT", 5127},
    {"AL_BYTE3_SOFT", 5128},
    {"AL_UNSIGNED_BYTE3_SOFT", 5129},
    {"AL_FREQUENCY", 8193},
    {"AL_BITS", 8194},
    {"AL_CHANNELS", 8195},
    {"AL_SIZE", 8196},
    {"AL_INTERNAL_FORMAT_SOFT", 8200},
    {"AL_BYTE_LENGTH_SOFT", 8201},
    {"AL_SAMPLE_LENGTH_SOFT", 8202},
    {"AL_SEC_LENGTH_SOFT", 8203},
    {"AL_UNUSED", 8208},
    {"AL_PENDING", 8209},
    {"AL_PROCESSED", 8210},
    {"AL_NO_ERROR", 0},
    {"AL_INVALID_NAME", 40961},
    {"AL_INVALID_ENUM", 40962},
    {"AL_INVALID_VALUE", 40963},
    {"AL_INVALID_OPERATION", 40964},
    {"AL_OUT_OF_MEMORY", 40965},
    {"AL_VENDOR", 45057},
    {"AL_VERSION", 45058},
    {"AL_RENDERER", 45059},
    {"AL_EXTENSIONS", 45060},
    {"AL_DOPPLER_FACTOR", 49152},
    {"AL_DOPPLER_VELOCITY", 49153},
    {"AL_DISTANCE_MODEL", 53248},
    {"AL_SPEED_OF_SOUND", 49155},
    {"AL_SOURCE_DISTANCE_MODEL", 512},
    {"AL_DEFERRED_UPDATES_SOFT", 49154},
    {"AL_INVERSE_DISTANCE", 53249},
    {"AL_INVERSE_DISTANCE_CLAMPED", 53250},
    {"AL_LINEAR_DISTANCE", 53251},
    {"AL_LINEAR_DISTANCE_CLAMPED", 53252},
    {"AL_EXPONENT_DISTANCE", 53253},
    {"AL_EXPONENT_DISTANCE_CLAMPED", 53254},
    {"AL_FILTER_TYPE", 32769},
    {"AL_FILTER_NULL", 0},
    {"AL_FILTER_LOWPASS", 1},
    {"AL_LOWPASS_GAIN", 1},
    {"AL_LOWPASS_GAINHF", 2},
    {"AL_EFFECT_TYPE", 32769},
    {"AL_EFFECT_NULL", 0},
    {"AL_EFFECT_REVERB", 1},
    {"AL_EFFECT_EAXREVERB", 32768},
    {"AL_EFFECT_ECHO", 4},
    {"AL_EFFECT_RING_MODULATOR", 9},
    {"AL_EFFECT_DEDICATED_LOW_FREQUENCY_EFFECT", 36864},
    {"AL_EFFECT_DEDICATED_DIALOGUE", 36865},
    {"AL_EAXREVERB_DENSITY", 1},
    {"AL_EAXREVERB_DIFFUSION", 2},
    {"AL_EAXREVERB_GAIN", 3},
    {"AL_EAXREVERB_GAINHF", 4},
    {"AL_EAXREVERB_GAINLF", 5},
    {"AL_EAXREVERB_DECAY_TIME", 6},
    {"AL_EAXREVERB_DECAY_HFRATIO", 7},
    {"AL_EAXREVERB_DECAY_LFRATIO", 8},
    {"AL_EAXREVERB_REFLECTIONS_GAIN", 9},
    {"AL_EAXREVERB_REFLECTIONS_DELAY", 10},
    {"AL_EAXREVERB_REFLECTIONS_PAN", 11},
    {"AL_EAXREVERB_LATE_REVERB_GAIN", 12},
    {"AL_EAXREVERB_LATE_REVERB_DELAY", 13},
    {"AL_EAXREVERB_LATE_REVERB_PAN", 14},
    {"AL_EAXREVERB_ECHO_TIME", 15},
    {"AL_EAXREVERB_ECHO_DEPTH", 16},
    {"AL_EAXREVERB_MODULATION_TIME", 17},
    {"AL_EAXREVERB_MODULATION_DEPTH", 18},
    {"AL_EAXREVERB_AIR_ABSORPTION_GAINHF", 19},
    {"AL_EAXREVERB_HFREFERENCE", 20},
    {"AL_EAXREVERB_LFREFERENCE", 21},
    {"AL_EAXREVERB_ROOM_ROLLOFF_FACTOR", 22},
    {"AL_EAXREVERB_DECAY_HFLIMIT", 23},
    {"AL_REVERB_DENSITY", 1},
    {"AL_REVERB_DIFFUSION", 2},
    {"AL_REVERB_GAIN", 3},
    {"AL_REVERB_GAINHF", 4},
    {"AL_REVERB_DECAY_TIME", 5},
    {"AL_REVERB_DECAY_HFRATIO", 6},
    {"AL_REVERB_REFLECTIONS_GAIN", 7},
    {"AL_REVERB_REFLECTIONS_DELAY", 8},
    {"AL_REVERB_LATE_REVERB_GAIN", 9},
    {"AL_REVERB_LATE_REVERB_DELAY", 10},
    {"AL_REVERB_AIR_ABSORPTION_GAINHF", 11},
    {"AL_REVERB_ROOM_ROLLOFF_FACTOR", 12},
    {"AL_REVERB_DECAY_HFLIMIT", 13},
    {"AL_ECHO_DELAY", 1},
    {"AL_ECHO_LRDELAY", 2},
    {"AL_ECHO_DAMPING", 3},
    {"AL_ECHO_FEEDBACK", 4},
    {"AL_ECHO_SPREAD", 5},
    {"AL_RING_MODULATOR_FREQUENCY", 1},
    {"AL_RING_MODULATOR_HIGHPASS_CUTOFF", 2},
    {"AL_RING_MODULATOR_WAVEFORM", 3},
    {"AL_DEDICATED_GAIN", 1},
};

} // namespace

extern "C" void *alGetProcAddress(const char *name) {
    // TERAMATI 0x306b48: null -> null; linear strcmp over 152 entries.
    if (!name) return nullptr;
    for (int i = 0; i < 152; ++i)
        if (strcmp(kProcNames[i], name) == 0)
            return reinterpret_cast<void *>(static_cast<uintptr_t>(i + 1));
    return nullptr;
}

extern "C" int alGetEnumValue(const char *name) {
    // TERAMATI 0x306ba8: null -> 0; linear strcmp over 259 entries;
    // not found reads sentinel value 0.
    if (!name) return 0;
    for (int i = 0; i < 259; ++i)
        if (strcmp(kEnumValues[i].name, name) == 0) return kEnumValues[i].value;
    return 0;
}

// ------------------------------------------------------------------ ring
extern "C" L38RingBuffer *CreateRingBuffer(int elemSize, int count) {
    // TERAMATI 0x304e70: calloc(1, elemSize*(count+1)+0x40); buffer at
    // +0x40; InitializeCriticalSection(&mutex).
    int size = count + 1;
    auto *ring = static_cast<L38RingBuffer *>(
        calloc(1, (size_t)(elemSize * size) + 0x40));
    if (!ring) return nullptr;
    ring->buffer = reinterpret_cast<char *>(ring) + 0x40;
    ring->elemSize = elemSize;
    ring->size = size;
    InitializeCriticalSection(&ring->mutex);
    return ring;
}

extern "C" void DestroyRingBuffer(L38RingBuffer *ring) {
    // TERAMATI 0x304ecc: null ok; mutex_destroy (assert ret==0), free.
    if (!ring) return;
    int ret = pthread_mutex_destroy(&ring->mutex);
    if (ret != 0) abort(); // __assert2 "ret == 0" in original
    free(ring);
}

extern "C" int RingBufferSize(L38RingBuffer *ring) {
    // TERAMATI 0x304f28: (writePos - readPos + size) % size under mutex.
    pthread_mutex_lock(&ring->mutex);
    int size = ring->size, read = ring->readPos, write = ring->writePos;
    pthread_mutex_unlock(&ring->mutex);
    return (write - read + size) % size;
}

extern "C" void WriteRingBuffer(L38RingBuffer *ring, const void *data,
                                int count) {
    // TERAMATI 0x304fc0: clamps to free space (size-1-used); wraps in two
    // memcpy chunks; returns void (unlock result discarded -- quirk).
    pthread_mutex_lock(&ring->mutex);
    int freeSpace = (ring->readPos - 1 - ring->writePos + ring->size) %
                    ring->size;
    if (freeSpace < count) count = freeSpace;
    if (count >= 1) {
        int first = ring->size - ring->writePos;
        const char *src = static_cast<const char *>(data);
        if (count > first) {
            memcpy(ring->buffer + ring->writePos * ring->elemSize, src,
                   first * ring->elemSize);
            memcpy(ring->buffer, src + first * ring->elemSize,
                   (count - first) * ring->elemSize);
        } else {
            memcpy(ring->buffer + ring->writePos * ring->elemSize, src,
                   count * ring->elemSize);
        }
        ring->writePos = (ring->writePos + count) % ring->size;
    }
    pthread_mutex_unlock(&ring->mutex);
}

extern "C" void ReadRingBuffer(L38RingBuffer *ring, void *data, int count) {
    // TERAMATI 0x3050ec: does NOT clamp to available data (quirk);
    // wraps in two memcpy chunks, advances readPos modulo size.
    pthread_mutex_lock(&ring->mutex);
    int first = ring->size - ring->readPos;
    char *dst = static_cast<char *>(data);
    if (count > first) {
        memcpy(dst, ring->buffer + ring->readPos * ring->elemSize,
               first * ring->elemSize);
        memcpy(dst + first * ring->elemSize, ring->buffer,
               (count - first) * ring->elemSize);
    } else {
        memcpy(dst, ring->buffer + ring->readPos * ring->elemSize,
               count * ring->elemSize);
    }
    ring->readPos = (ring->readPos + count) % ring->size;
    pthread_mutex_unlock(&ring->mutex);
}

// ---------------------------------------------------------------- thread
extern "C" void *StarterFunc(void *arg) {
    // TERAMATI 0x3052b4: result = func(arg); return null.
    auto *t = static_cast<L38Thread *>(arg);
    t->result = t->func(t->arg);
    return nullptr;
}

extern "C" L38Thread *StartThread(int (*func)(void *), void *arg) {
    // TERAMATI 0x3051f0: malloc(0x20); attr stack size 0x100000;
    // any failure frees and returns null.
    auto *t = static_cast<L38Thread *>(malloc(0x20));
    if (!t) return nullptr;
    pthread_attr_t attr;
    if (pthread_attr_init(&attr) != 0) { free(t); return nullptr; }
    if (pthread_attr_setstacksize(&attr, 0x100000) != 0) {
        pthread_attr_destroy(&attr);
        free(t);
        return nullptr;
    }
    t->func = func;
    t->arg = arg;
    int ret = pthread_create(&t->thread, &attr, StarterFunc, t);
    pthread_attr_destroy(&attr);
    if (ret != 0) { free(t); return nullptr; }
    return t;
}

extern "C" int StopThread(L38Thread *thread) {
    // TERAMATI 0x3052e0: join, return stored result, free.
    pthread_join(thread->thread, nullptr);
    int result = thread->result;
    free(thread);
    return result;
}

// ------------------------------------------------------------ disconnect
extern "C" void aluHandleDisconnect(L38Device *device) {
    // TERAMATI 0x2fcb0c: connected=0; for each context/source: playing
    // (0x1012) -> stopped (0x1014), positionSaved=position, frac/loop=0.
    device->connected = 0;
    for (L38Context *ctx = device->contexts; ctx; ctx = ctx->next) {
        for (int i = 0; i < ctx->numSources; ++i) {
            L38Source *src = ctx->sources[i];
            if (src->state == 0x1012) {
                src->state = 0x1014;
                src->positionSaved = src->position;
                src->fracOffset = 0;
                src->loopCount = 0;
            }
        }
        ctx->numSources = 0;
    }
}

// ------------------------------------------------------------------ echo
extern "C" L38EffectState *EchoCreate() {
    // TERAMATI 0x2edf54: malloc(0x90), vtable, buffer/size/delays zeroed
    // (gains/feedback/lp left uninitialised until EchoUpdate -- quirk).
    auto *s = static_cast<L38EffectState *>(malloc(0x90));
    if (!s) return nullptr;
    s->destroy = EchoDestroy; s->deviceUpdate = EchoDeviceUpdate;
    s->update = EchoUpdate; s->process = EchoProcess;
    s->echo.buffer = nullptr; s->echo.size = 0;
    s->echo.delay[0] = s->echo.delay[1] = 0; s->echo.offset = 0;
    s->echo.lp[0] = s->echo.lp[1] = 0; // +0x84..0x8c zeroed in orig
    return s;
}
extern "C" void EchoDestroy(L38EffectState *state) {
    // TERAMATI 0x303400: null ok; free buffer, free state.
    if (!state) return;
    free(state->echo.buffer);
    free(state);
}
extern "C" int EchoDeviceUpdate(L38EffectState *state, L38Device *device) {
    // TERAMATI 0x303438: size = nextPow2(int(freq*0.207)+int(freq*0.404))
    // via bit-smear (sum==-2 -> 1, exact formula kept); realloc on change
    // (failure returns 0, old buffer kept); buffer zeroed; return 1.
    float freq = (float)device->frequency;
    int sum = (int)(freq * 0.2070000022649765f) +
              (int)(freq * 0.40400001406669617f);
    int size;
    if (sum == -2) size = 1;
    else {
        int v = sum + 1;
        v |= v >> 1; v |= v >> 2; v |= v >> 4; v |= v >> 8; v |= v >> 16;
        size = v + 1;
    }
    if (size != state->echo.size) {
        float *buf = static_cast<float *>(
            realloc(state->echo.buffer, size * sizeof(float)));
        if (!buf) return 0;
        state->echo.buffer = buf;
        state->echo.size = size;
    }
    for (int i = 0; i < state->echo.size; ++i) state->echo.buffer[i] = 0;
    return 1;
}
extern "C" void EchoUpdate(L38EffectState *state, L38Device *device,
                           const L38EffectProps *props) {
    // TERAMATI 0x3034f8.
    float freq = (float)device->frequency;
    state->echo.delay[0] = (int)(props->echoDelay * freq) + 1;
    state->echo.delay[1] = state->echo.delay[0] +
                           (int)(props->echoLrDelay * freq);
    state->echo.feedback = props->echoFeedback;
    float a = cosf(31415.927734375f / freq); // 10000*pi/freq const TERAMATI
    float d = 1.0f - props->echoDamping;
    float coeff = 0;
    if (d < 0.9998999834060669f) {
        d = std::max(d, 0.0010000000474974513f);
        float inner = (1.0f - a) * (2.0f * d) - d * d * (1.0f - a * a); // fnmsub sign TERAMATI
        coeff = (1.0f - a * d - sqrtf(inner)) / (1.0f - d);
    }
    state->echo.lpCoeff = coeff;
    memset(state->echo.gains, 0, sizeof(state->echo.gains));
    state->echo.lp[0] = state->echo.lp[1] = 0;
    float pan = props->echoPan;
    float elevation = kPi - fabsf(pan) * kPi;
    ComputeAngleGains(device, state->echo.gains[0], atan2f(-pan, 0.0f),
                      elevation, props->gain);
    ComputeAngleGains(device, state->echo.gains[1], atan2f(pan, 0.0f),
                      elevation, props->gain);
}
extern "C" void EchoProcess(L38EffectState *state, unsigned samples,
                            const float *in, float *out) {
    // TERAMATI 0x303650: delay-line taps at offset-delay[0/1] masked by
    // size-1; two one-pole lowpasses; feedback into buffer.
    if (samples == 0) return; // offset stored unchanged
    int mask = state->echo.size - 1;
    for (unsigned i = 0; i < samples; ++i) {
        int off = state->echo.offset + (int)i;
        float e0 = state->echo.buffer[(off - state->echo.delay[0]) & mask];
        float e1 = state->echo.buffer[(off - state->echo.delay[1]) & mask];
        for (int ch = 0; ch < kMaxChannels; ++ch)
            out[ch * kMixChunk + i] += e0 * state->echo.gains[0][ch] +
                                       e1 * state->echo.gains[1][ch];
        float input = in[i] + e1;
        float lp0 = state->echo.lpCoeff * (state->echo.lp[0] - input) + input;
        float lp1 = state->echo.lpCoeff * (state->echo.lp[1] - lp0) + lp0;
        state->echo.lp[0] = lp0; state->echo.lp[1] = lp1;
        state->echo.buffer[off & mask] = state->echo.feedback * lp1;
    }
    state->echo.offset += (int)samples; // not masked (TERAMATI)
}

// ------------------------------------------------------------- modulator
extern "C" L38EffectState *ModulatorCreate() {
    // TERAMATI 0x2edfa8: malloc(0x58), index=0, step=1, lp=0.
    auto *s = static_cast<L38EffectState *>(malloc(0x58));
    if (!s) return nullptr;
    s->destroy = ModulatorDestroy; s->deviceUpdate = ModulatorDeviceUpdate;
    s->update = ModulatorUpdate; s->process = ModulatorProcess;
    s->mod.index = 0; s->mod.step = 1; s->mod.lp = 0;
    return s;
}
extern "C" void ModulatorDestroy(L38EffectState *state) { free(state); }
extern "C" int ModulatorDeviceUpdate(L38EffectState *, L38Device *) {
    return 1; // TERAMATI 0x3037f4
}
extern "C" void ModulatorUpdate(L38EffectState *state, L38Device *device,
                                const L38EffectProps *props) {
    // TERAMATI 0x3037fc: waveform >2 keeps old value (quirk);
    // step = int(rate*65536/freq)+1; highpass coeff from cos.
    if ((unsigned)props->modWaveform <= 2)
        state->mod.waveform = props->modWaveform;
    float freq = (float)device->frequency;
    state->mod.step = (unsigned)(int)(props->modRate * 65536.0f / freq) + 1;
    float c = 2.0f - cosf(props->modHighpass * kTwoPi / freq);
    state->mod.lpCoeff = c - sqrtf(c * c - 1.0f);
    memset(state->mod.gains, 0, sizeof(state->mod.gains));
    if (device->numChan != 0) {
        float g = props->gain / sqrtf((float)device->numChan);
        for (int i = 0; i < device->numChan; ++i)
            state->mod.gains[device->chanMap[i]] = g;
    }
}
extern "C" void ModulatorProcess(L38EffectState *state, unsigned samples,
                                 const float *in, float *out) {
    // TERAMATI 0x3038f8: waveform 0 sine, 1 triangle(saw 1-idx*2/65536),
    // 2 square; other values: no output, index untouched.
    if (state->mod.waveform < 0 || state->mod.waveform > 2) return;
    for (unsigned i = 0; i < samples; ++i) {
        state->mod.index = (state->mod.index + state->mod.step) & 0xffff;
        float mod;
        if (state->mod.waveform == 0)
            mod = in[i] * sinf((float)state->mod.index *
                               9.58738019107841e-05f); // 2pi/65536
        else if (state->mod.waveform == 1)
            mod = -in[i] * (1.0f - (float)state->mod.index *
                                      3.0517578125e-05f); // 2/65536
        else
            mod = (state->mod.index & 0x8000) ? in[i] : -in[i]; // fnmsub sign
        state->mod.lp = state->mod.lpCoeff * (state->mod.lp - mod) + mod;
        float sample = mod - state->mod.lp;
        for (int ch = 0; ch < kMaxChannels; ++ch)
            out[ch * kMixChunk + i] += state->mod.gains[ch] * sample;
    }
}

// ------------------------------------------------------------- dedicated
extern "C" L38EffectState *DedicatedCreate() {
    // TERAMATI 0x2edff8: malloc(0x48), gains zeroed.
    auto *s = static_cast<L38EffectState *>(malloc(0x48));
    if (!s) return nullptr;
    s->destroy = DedicatedDestroy; s->deviceUpdate = DedicatedDeviceUpdate;
    s->update = DedicatedUpdate; s->process = DedicatedProcess;
    memset(s->ded.gains, 0, sizeof(s->ded.gains));
    return s;
}
extern "C" void DedicatedDestroy(L38EffectState *state) { free(state); }
extern "C" int DedicatedDeviceUpdate(L38EffectState *, L38Device *) {
    return 1; // TERAMATI 0x314284
}
extern "C" void DedicatedUpdate(L38EffectState *state, L38Device *device,
                                const L38EffectProps *props) {
    // TERAMATI 0x31428c: gains zeroed; type 0x9000 (lowpass) ->
    // gains[3]=gain*dedicatedGain; 0x9001 -> ComputeAngleGains(0,0,prod);
    // other types leave gains zero.
    memset(state->ded.gains, 0, sizeof(state->ded.gains));
    float prod = props->gain * props->dedicatedGain;
    if (props->type == 0x9000) state->ded.gains[3] = prod;
    else if (props->type == 0x9001)
        ComputeAngleGains(device, state->ded.gains, 0.0f, 0.0f, prod);
}
extern "C" void DedicatedProcess(L38EffectState *state, unsigned samples,
                                 const float *in, float *out) {
    // TERAMATI 0x3142e0: OVERWRITES out[ch][i] = in[i]*gains[ch] (not +=).
    for (int ch = 0; ch < kMaxChannels; ++ch)
        for (unsigned i = 0; i < samples; ++i)
            out[ch * kMixChunk + i] = in[i] * state->ded.gains[ch];
}

// --------------------------------------------------------------- panning
extern "C" void ComputeAngleGains(L38Device *device, float *gains,
                                  float angle, float elevation, float gain) {
    // TERAMATI 0x311b3c. elevation acts as angular spread.
    int numChan = device->numChan;
    float chanAngles[kMaxChannels];
    int chanMap[kMaxChannels];
    for (int i = 0; i < numChan; ++i) {
        chanAngles[i] = device->chanAngles[i];
        chanMap[i] = device->chanMap[i];
    }
    if (elevation >= kPi || numChan == 1) {
        for (int i = 0; i < numChan; ++i) gains[chanMap[i]] = gain;
        return;
    }
    if (elevation <= 0.0f) {
        // Pair interpolation with sqrt law (exact observed formulas,
        // including wrap pair last->first+2pi).
        if (numChan <= 0) return;
        for (int i = 0; i + 1 < numChan; ++i) {
            if (chanAngles[i] <= angle && angle < chanAngles[i + 1]) {
                float t = (angle - chanAngles[i]) /
                          (chanAngles[i + 1] - chanAngles[i]);
                gains[chanMap[i]] = sqrtf(1.0f - t) * gain;
                gains[chanMap[i + 1]] = sqrtf(t) * gain;
                return;
            }
        }
        float a0 = chanAngles[0], aLast = chanAngles[numChan - 1];
        float ang = (a0 > angle) ? angle + kTwoPi : angle;
        float t = (ang - aLast) / (a0 + kTwoPi - aLast);
        gains[chanMap[numChan - 1]] = sqrtf(1.0f - t) * gain;
        gains[chanMap[0]] = sqrtf(t) * gain;
        return;
    }
    // elevation > 0: if |angle|+elevation > pi, rotate channel angles by
    // -angle (wrapped, re-sorted); otherwise angles are left as-is and
    // the spread interval is centred on 0 (TERAMATI quirk).
    if (fabsf(angle) + elevation > kPi) {
        for (int i = 0; i < numChan; ++i) {
            float a = chanAngles[i] - angle;
            while (a < -kPi) a += kTwoPi;
            while (a >= kPi) a -= kTwoPi;
            chanAngles[i] = a;
        }
        // insertion sort by angle keeping map paired (orig rotates array)
        for (int i = 1; i < numChan; ++i) {
            float a = chanAngles[i]; int m = chanMap[i]; int j = i - 1;
            while (j >= 0 && chanAngles[j] > a) {
                chanAngles[j + 1] = chanAngles[j];
                chanMap[j + 1] = chanMap[j]; --j;
            }
            chanAngles[j + 1] = a; chanMap[j + 1] = m;
        }
    }
    // Per-channel factor: 1 inside [-elevation, elevation], linear
    // falloff toward neighbours outside (observed blend formula).
    float factor[kMaxChannels] = {};
    auto blend = [](float f, float t) { return f + (1.0f - f) * (1.0f - t); };
    for (int i = 0; i < numChan; ++i) {
        float a = chanAngles[i];
        int ch = chanMap[i];
        if (a >= -elevation && a <= elevation) { factor[ch] = 1.0f; continue; }
        if (a < -elevation) {
            float next = (i + 1 < numChan) ? chanAngles[i + 1]
                                           : chanAngles[0] + kTwoPi;
            if (next > -elevation)
                factor[ch] = blend(factor[ch],
                                   (-elevation - a) / (next - a));
        }
        if (a > elevation) {
            float prev = (i > 0) ? chanAngles[i - 1]
                                 : chanAngles[numChan - 1] - kTwoPi;
            if (prev < elevation)
                factor[ch] = blend(factor[ch],
                                   (elevation - prev) / (a - prev));
        }
    }
    for (int i = 0; i < numChan; ++i)
        gains[device->chanMap[i]] =
            sqrtf(factor[device->chanMap[i]]) * gain;
}

extern "C" void aluInitPanning(L38Device *device) {
    // TERAMATI 0x313af0: channel map/angles per FmtChannels; optional
    // config layout override "name=degrees,..." then sort by angle.
    // Config lookup itself is a shortcut (L38ConfigLayoutValue stub).
    const char *layoutKey = nullptr;
    bool doConfig = true;
    auto set = [&](int num, const int *map, const float *angles) {
        device->numChan = num;
        for (int i = 0; i < num; ++i) {
            device->chanMap[i] = map[i];
            device->chanAngles[i] = angles[i];
        }
    };
    const float d30 = 0.5235987901687622f, d90 = 1.5707963705062866f;
    switch (device->fmtChannels) {
    case 0x1500: { // mono
        const int map[] = {2}; const float ang[] = {0};
        set(1, map, ang); return; // no config, no sort (TERAMATI)
    }
    case 0x1501: { // stereo
        const int map[] = {0, 1}; const float ang[] = {-d90, d90};
        set(2, map, ang); layoutKey = "layout_stereo"; break;
    }
    case 0x1503: { // quad
        const int map[] = {4, 0, 1, 5};
        const float ang[] = {-2.356194496154785f, -0.7853981852531433f,
                             0.7853981852531433f, 2.356194496154785f};
        set(4, map, ang); layoutKey = "layout_quad"; break;
    }
    case 0x1504: { // surround 5.1
        const int map[] = {4, 0, 2, 1, 5};
        const float ang[] = {-1.919862151145935f, -d30, 0, d30,
                             1.919862151145935f};
        set(5, map, ang); layoutKey = "layout_surround51"; break;
    }
    case 0x1505: { // surround 6.1
        const int map[] = {7, 0, 2, 1, 8, 6};
        const float ang[] = {-d90, -d30, 0, d30, d90, kPi};
        set(6, map, ang); layoutKey = "layout_surround61"; break;
    }
    case 0x1506: { // surround 7.1
        const int map[] = {4, 7, 0, 2, 1, 8, 5};
        const float ang[] = {-2.6179938316345215f, -d90, -d30, 0, d30, d90,
                             2.6179938316345215f};
        set(7, map, ang); layoutKey = "layout_surround71"; break;
    }
    case (int)0x80000000: { // side 5.1 (TERAMATI special value)
        const int map[] = {7, 0, 2, 1, 8};
        const float ang[] = {-d90, -d30, 0, d30, d90};
        set(5, map, ang); layoutKey = "layout_side51"; break;
    }
    default:
        return; // incl. 0x1502: untouched (TERAMATI)
    }
    if (device->type == 2) doConfig = false; // capture skips config
    const char *cfg = doConfig ? L38ConfigLayoutValue(layoutKey) : nullptr;
    if (!cfg) return; // no sort without config (TERAMATI)
    // Parse "fl=-30, front-right=30, ..." (channel names TERAMATI);
    // degrees must be in [-180,180], converted deg*pi/180.
    static const struct { const char *a; const char *b; int ch; } kNames[] = {
        {"fl", "front-left", 0}, {"fr", "front-right", 1},
        {"fc", "front-center", 2}, {"bl", "back-left", 4},
        {"br", "back-right", 5}, {"bc", "back-center", 6},
        {"sl", "side-left", 7}, {"sr", "side-right", 8},
    };
    char *copy = strdup(cfg);
    if (!copy) return;
    for (char *tok = strtok(copy, ","); tok; tok = strtok(nullptr, ",")) {
        while (isspace((unsigned char)*tok)) ++tok;
        char *eq = strchr(tok, '=');
        if (!eq || eq == tok) continue;
        char *end = eq;
        while (end > tok && isspace((unsigned char)end[-1])) --end;
        *end = '\0';
        int ch = -1;
        for (auto &n : kNames)
            if (strcmp(tok, n.a) == 0 || strcmp(tok, n.b) == 0) ch = n.ch;
        if (ch < 0) continue;
        long deg = strtol(eq + 1, nullptr, 10);
        if (deg < -180 || deg > 180) continue;
        for (int i = 0; i < device->numChan; ++i)
            if (device->chanMap[i] == ch)
                device->chanAngles[i] = (float)deg * kPi / 180.0f;
    }
    free(copy);
    // Selection sort angles ascending with map (TERAMATI).
    for (int i = 0; i + 1 < device->numChan; ++i) {
        int best = i;
        for (int j = i + 1; j < device->numChan; ++j)
            if (device->chanAngles[j] < device->chanAngles[best]) best = j;
        if (best != i) {
            std::swap(device->chanAngles[i], device->chanAngles[best]);
            std::swap(device->chanMap[i], device->chanMap[best]);
        }
    }
}

// ---------------------------------------------------------- source params
namespace {
float clampf(float v, float lo, float hi) {
    return std::min(std::max(v, lo), hi);
}
void applyGains(L38Source *voice, L38Context *ctx, float gain, float angle) {
    L38Device *device = ctx ? ctx->device : nullptr;
    memset(voice->directGains, 0, sizeof(voice->directGains));
    if (!device) return;
    if (device->hrtfEnabled) {
        // TERAMATI: GetLerped/GetMovingHrtfCoeffs called from Calc*.
        float cl[2] = {}, cr[2] = {}; int dl = 0, dr = 0;
        GetLerpedHrtfCoeffs(device, angle, 0, 0, cl, cr, &dl, &dr);
        voice->hrtf = true;
        voice->hrtfGainL = cl[0] * gain;
        voice->hrtfGainR = cr[0] * gain;
        voice->directGains[0] = voice->hrtfGainL;
        voice->directGains[1] = voice->hrtfGainR;
    } else {
        voice->hrtf = false;
        ComputeAngleGains(device, voice->directGains, angle, 0.0f, gain);
    }
}
} // namespace

extern "C" void CalcNonAttnSourceParams(L38Source *voice, L38Source *source) {
    // TERAMATI 0x30f884: no distance/cone attenuation; gain clamped to
    // [minGain,maxGain]*listenerGain, pan from position angle (atan2 with
    // ZScale), HRTF coeffs if enabled. Simplified field model (shortcut):
    // original also fills send/filter/HRTF-delay state per aux send.
    L38Context *ctx = source->context;
    float gain = clampf(source->gain, source->minGain, source->maxGain);
    if (ctx) gain *= ctx->listenerGain;
    float dx = source->pos[0], dz = source->pos[2];
    if (ctx && !source->relative) {
        dx -= ctx->listenerPos[0]; dz -= ctx->listenerPos[2];
    }
    float dist = sqrtf(dx * dx + dz * dz);
    float angle = 0;
    if (dist > 0.0001f) angle = atan2f(dx / dist, -dz * ZScale / dist);
    voice->step = source->pitch;
    voice->filterCoeff = source->filterCoeff;
    applyGains(voice, ctx, gain, angle);
    for (int i = 0; i < 4; ++i) voice->sendGains[i] = source->sendGains[i] * gain;
}

extern "C" void CalcSourceParams(L38Source *voice, L38Source *source) {
    // TERAMATI 0x30e584: distance model attenuation (powf), cone
    // attenuation (acosf), doppler pitch shift, air-absorption style
    // lowpass, then panning/HRTF. Field model simplified (shortcut);
    // formulas follow the observed branches/constants.
    L38Context *ctx = source->context;
    float rel[3] = {source->pos[0], source->pos[1], source->pos[2]};
    float lpos[3] = {0, 0, 0}, lvel[3] = {0, 0, 0};
    if (ctx && !source->relative) {
        for (int i = 0; i < 3; ++i) {
            rel[i] -= ctx->listenerPos[i];
            lpos[i] = ctx->listenerPos[i];
            lvel[i] = ctx->listenerVel[i];
        }
    }
    (void)lpos;
    float dist = sqrtf(rel[0] * rel[0] + rel[1] * rel[1] + rel[2] * rel[2]);
    float gain = source->gain;
    int model = ctx ? ctx->distanceModel : source->distanceModel;
    float ref = std::max(source->refDist, 0.0001f);
    float maxd = std::max(source->maxDist, ref);
    float roll = source->rolloff;
    switch (model) {
    case 1: // inverse
        gain *= ref / (ref + roll * (std::max(dist, ref) - ref)); break;
    case 2: // inverse clamped
        gain *= ref / (ref + roll * (clampf(dist, ref, maxd) - ref)); break;
    case 3: // linear
        gain *= clampf(1.0f - roll * (dist - ref) / (maxd - ref), 0, 1);
        break;
    case 4: // linear clamped
        gain *= clampf(1.0f - roll * (clampf(dist, ref, maxd) - ref) /
                                   (maxd - ref), 0, 1);
        break;
    case 5: // exponent
        gain *= powf(std::max(dist, ref) / ref, -roll); break;
    case 6: // exponent clamped
        gain *= powf(clampf(dist, ref, maxd) / ref, -roll); break;
    default: break; // none
    }
    // Cone attenuation.
    float dirLen = sqrtf(source->dir[0] * source->dir[0] +
                         source->dir[1] * source->dir[1] +
                         source->dir[2] * source->dir[2]);
    if (dirLen > 0 && dist > 0 && source->coneInner < 360.0f) {
        float cosang = -(source->dir[0] * rel[0] + source->dir[1] * rel[1] +
                         source->dir[2] * rel[2]) / (dirLen * dist);
        float ang = acosf(clampf(cosang, -1, 1)) * 180.0f / kPi;
        float inner = source->coneInner * 0.5f;
        float outer = source->coneOuter * 0.5f;
        if (ang >= outer) gain *= source->coneOuterGain;
        else if (ang > inner && outer > inner) {
            float t = (ang - inner) / (outer - inner);
            gain *= 1.0f + t * (source->coneOuterGain - 1.0f);
        }
    }
    gain = clampf(gain, source->minGain, source->maxGain);
    if (ctx) gain *= ctx->listenerGain;
    // Doppler: pitch *= (c - doppler*listenerVel·n)/(c - doppler*srcVel·n)
    float pitch = source->pitch;
    if (ctx && dist > 0) {
        float n[3] = {rel[0] / dist, rel[1] / dist, rel[2] / dist};
        float lv = lvel[0] * n[0] + lvel[1] * n[1] + lvel[2] * n[2];
        float sv = source->vel[0] * n[0] + source->vel[1] * n[1] +
                   source->vel[2] * n[2];
        float c = ctx->speedOfSound;
        float denom = c - ctx->dopplerFactor * sv;
        if (denom > 0.0001f)
            pitch *= clampf((c - ctx->dopplerFactor * lv) / denom, 0.5f, 2.0f);
    }
    voice->step = pitch;
    // Distance lowpass (INFERENSI simplification of observed filter calc).
    voice->filterCoeff = source->filterCoeff;
    float angle = 0;
    float horiz = sqrtf(rel[0] * rel[0] + rel[2] * rel[2]);
    if (horiz > 0.0001f) angle = atan2f(rel[0] / horiz, -rel[2] * ZScale / horiz);
    if (ctx && ctx->device && ctx->device->hrtfEnabled) {
        float cl[2] = {}, cr[2] = {}; int dl = 0, dr = 0;
        float elev = dist > 0 ? asinf(clampf(rel[1] / dist, -1, 1)) : 0;
        GetMovingHrtfCoeffs(ctx->device, angle, elev, 0, cl, cr, &dl, &dr);
    }
    applyGains(voice, ctx, gain, angle);
    for (int i = 0; i < 4; ++i) voice->sendGains[i] = source->sendGains[i] * gain;
}

// --------------------------------------------------------------- mixing
extern "C" void MixSource(L38Source *source, L38Device *device, int samples) {
    // TERAMATI 0x3127e0: resamples buffer (fixed-point step, resampler
    // padding), applies direct/send gains + filters into device buffers,
    // advances position, stops at end unless looping. Shortcut: linear
    // interpolation instead of the original polyphase resampler, mono
    // float data model.
    if (!source->data || samples <= 0) return;
    if (source->state != 0x1012) return; // only playing sources mix
    double pos = source->position + source->fracOffset / 16384.0;
    double step = source->step > 0 ? source->step : 1.0;
    for (int i = 0; i < samples; ++i) {
        if (pos >= source->dataLength) {
            if (source->looping && source->dataLength > 0) {
                pos = fmod(pos, (double)source->dataLength);
            } else {
                source->state = 0x1014; // stopped
                break;
            }
        }
        int idx = (int)pos;
        float frac = (float)(pos - idx);
        float s0 = source->data[idx];
        int next = idx + 1;
        if (next >= source->dataLength)
            next = source->looping ? 0 : idx;
        float sample = s0 + frac * (source->data[next] - s0);
        if (source->filterCoeff > 0) {
            source->filterState += source->filterCoeff *
                                   (sample - source->filterState);
            sample = source->filterState;
        }
        for (int ch = 0; ch < kMaxChannels; ++ch) {
            if (device->mixBuffers[ch] && source->directGains[ch] != 0)
                device->mixBuffers[ch][i] += sample * source->directGains[ch];
        }
        if (source->context) {
            for (int s = 0; s < source->context->numEffects && s < 4; ++s) {
                L38AuxEffect *aux = source->context->effects[s];
                if (aux && aux->input && source->sendGains[s] != 0)
                    aux->input[i] += sample * source->sendGains[s];
            }
        }
        pos += step;
    }
    source->position = (int)pos;
    source->fracOffset = (int)((pos - source->position) * 16384.0);
}

extern "C" void aluMixData(L38Device *device, void *out, int samples) {
    // TERAMATI 0x2ffe3c: fesetround(FE_TOWARDZERO=3) restored at end;
    // chunks of <=2048; zero 9 mix buffers; mix playing sources; run aux
    // effects into mix buffers; interleave/clamp to output format.
    // Shortcut: backend lock/unlock vtable + capture/HRTF-device paths
    // omitted; outType mapping INFERENSI.
    int oldRound = fegetround();
    fesetround(3); // FE_TOWARDZERO on aarch64 (TERAMATI literal 3)
    if (samples < 1) { fesetround(oldRound); return; }
    int done = 0;
    while (done < samples) {
        int chunk = std::min(samples - done, kMixChunk);
        for (int ch = 0; ch < kMaxChannels; ++ch)
            if (device->mixBuffers[ch])
                memset(device->mixBuffers[ch], 0, chunk * sizeof(float));
        for (L38Context *ctx = device->contexts; ctx; ctx = ctx->next) {
            for (int i = 0; i < ctx->numSources; ++i)
                MixSource(ctx->sources[i], device, chunk);
            for (int i = 0; i < ctx->numEffects; ++i) {
                L38AuxEffect *aux = ctx->effects[i];
                if (aux && aux->state && aux->input) {
                    // Effects write into a 9-channel scratch view of the
                    // mix buffers: build contiguous staging (shortcut).
                    static thread_local float staging[kMaxChannels * kMixChunk];
                    for (int ch = 0; ch < kMaxChannels; ++ch)
                        if (device->mixBuffers[ch])
                            memcpy(staging + ch * kMixChunk,
                                   device->mixBuffers[ch],
                                   chunk * sizeof(float));
                    aux->state->process(aux->state, chunk, aux->input, staging);
                    for (int ch = 0; ch < kMaxChannels; ++ch)
                        if (device->mixBuffers[ch])
                            memcpy(device->mixBuffers[ch],
                                   staging + ch * kMixChunk,
                                   chunk * sizeof(float));
                    memset(aux->input, 0, chunk * sizeof(float));
                }
            }
        }
        // Interleave mapped channels with clamping.
        for (int i = 0; i < chunk; ++i) {
            for (int c = 0; c < device->outChannels; ++c) {
                int ch = (c < device->numChan) ? device->chanMap[c] : c;
                float v = (ch >= 0 && ch < kMaxChannels &&
                           device->mixBuffers[ch])
                              ? device->mixBuffers[ch][i] * device->gain
                              : 0.0f;
                v = clampf(v, -1.0f, 1.0f);
                size_t o = ((size_t)(done + i) * device->outChannels + c);
                if (device->outType == 1)
                    static_cast<int16_t *>(out)[o] = (int16_t)(v * 32767.0f);
                else if (device->outType == 2)
                    static_cast<uint8_t *>(out)[o] =
                        (uint8_t)((v * 0.5f + 0.5f) * 255.0f);
                else
                    static_cast<float *>(out)[o] = v;
            }
        }
        done += chunk;
    }
    fesetround(oldRound);
}

// ------------------------------------------------------------------ HRTF
namespace {
template <typename T> T &rawAt(void *base, size_t off) {
    return *reinterpret_cast<T *>(static_cast<char *>(base) + off);
}
void mixDirectHrtfImpl(L38HrtfVoice *voice, const float *data, unsigned chan,
                       unsigned offset, unsigned total, unsigned samples) {
    // TERAMATI 0x3148e4 / 0x315020 (identical bodies): interpolated
    // delay-line HRTF convolution. Coeffs lerp from current toward
    // current+delta over the IR; accumulators flushed to outL/outR
    // (stride 2048); final sample to tail buffer when offset+samples
    // reaches total. Raw offsets per header notes.
    float *outL = rawAt<float *>(voice, 0x00);
    float *outR = rawAt<float *>(voice, 0x08);
    float *tail = rawAt<float *>(voice, 0x10);
    L38HrtfDevice *device = rawAt<L38HrtfDevice *>(voice, 0x2890);
    unsigned irSize = rawAt<unsigned>(voice, 0x2880);
    unsigned devIr = rawAt<unsigned>(device, 0x04);
    unsigned devOffset = rawAt<unsigned>(device, 0x2d10);
    int delay0 = rawAt<int>(voice, 0x2830 + chan * 8);
    int delay1 = rawAt<int>(voice, 0x2834 + chan * 8);
    int step0 = rawAt<int>(voice, 0x2878);
    int step1 = rawAt<int>(voice, 0x287c);
    // tmp coeffs on stack (orig: 0x400-byte stack buffer, pairs).
    float tmp[256];
    int back = (int)std::min(devIr, offset) - (int)offset; // <= 0
    for (unsigned i = 0; i < irSize && i < 128; ++i) {
        float curL = rawAt<float>(voice, 0x30 + chan * 0x400 + i * 8);
        float curR = rawAt<float>(voice, 0x34 + chan * 0x400 + i * 8);
        float dL = rawAt<float>(voice, 0x2430 + i * 8);
        float dR = rawAt<float>(voice, 0x2434 + i * 8);
        tmp[i * 2] = curL - dL * (float)back;
        tmp[i * 2 + 1] = curR - dR * (float)back;
    }
    int d0 = delay0 - step0 * back;
    int d1 = delay1 - step1 * back;
    float *history = &rawAt<float>(device, 0x10 + chan * 0x100);
    float *accum = &rawAt<float>(device, 0x910 + chan * 0x400);
    const float kFrac = 9.5367431640625e-07f; // 1/1048576 TERAMATI
    auto delayed = [&](int delayFixed, unsigned at) {
        unsigned idx = (at - (unsigned)(delayFixed >> 20)) & 0x3f;
        unsigned idxPrev = (idx + 0x3f) & 0x3f;
        float frac = (float)(delayFixed & 0xfffff) * kFrac;
        return history[idxPrev] + frac * (history[idx] - history[idxPrev]);
    };
    unsigned outPos = offset;
    for (unsigned i = 0; i < samples; ++i) {
        unsigned at = devOffset + offset + i;
        history[at & 0x3f] = data[i];
        accum[((at + irSize) & 0x7f) * 2] = 0;
        accum[((at + irSize) & 0x7f) * 2 + 1] = 0;
        float sL = delayed(d0, at);
        float sR = delayed(d1, at);
        for (unsigned k = 0; k < irSize && k < 128; ++k) {
            float *a = &accum[((at + 1 + k) & 0x7f) * 2];
            a[0] += sL * tmp[k * 2];
            a[1] += sR * tmp[k * 2 + 1];
            tmp[k * 2] += rawAt<float>(voice, 0x2430 + k * 8);
            tmp[k * 2 + 1] += rawAt<float>(voice, 0x2434 + k * 8);
        }
        d0 += step0; d1 += step1;
        float *a = &accum[(at & 0x7f) * 2];
        if (outPos == total && tail) {
            tail[0] += a[0]; tail[1] += a[1];
        } else {
            if (outL) outL[outPos] += a[0];
            if (outR) outR[outPos] += a[1];
        }
        ++outPos;
    }
}
} // namespace

extern "C" void MixDirect_Hrtf_C(L38HrtfVoice *voice, const float *data,
                                 unsigned chan, unsigned offset,
                                 unsigned total, unsigned samples) {
    mixDirectHrtfImpl(voice, data, chan, offset, total, samples);
}
extern "C" void MixDirect_Hrtf_SUFFIX(L38HrtfVoice *voice, const float *data,
                                      unsigned chan, unsigned offset,
                                      unsigned total, unsigned samples) {
    // TERAMATI: body identical to MixDirect_Hrtf_C in this build.
    mixDirectHrtfImpl(voice, data, chan, offset, total, samples);
}
