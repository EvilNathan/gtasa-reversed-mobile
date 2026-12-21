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
extern "C" void aluHandleDisconnect(MixDevice *device) {
    // TERAMATI 0x2fcb0c DWARF: Connected=0; ContextList +0x161f0;
    // playing source -> stopped, BuffersPlayed=BuffersInQueue,
    // position=position_fraction=0; ActiveSourceCount=0 per context.
    device->connected = 0;
    for (MixContext *ctx = device->contextList; ctx; ctx = ctx->next) {
        for (int i = 0; i < ctx->activeSourceCount; ++i) {
            MixSourceState *src = ctx->activeSources[i];
            if (src->state == 0x1012) {
                src->state = 0x1014;
                src->buffersPlayed = src->buffersInQueue;
                src->positionSamples = 0;
                src->positionFraction = 0;
            }
        }
        ctx->activeSourceCount = 0;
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
    ComputeAngleGains(device, atan2f(-pan, 0.0f), elevation, props->gain,
                      state->echo.gains[0]);
    ComputeAngleGains(device, atan2f(pan, 0.0f), elevation, props->gain,
                      state->echo.gains[1]);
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
    // Exact-size L38ModulatorState (0x58); allocation unchanged, cast
    // to the generic state type only at the return boundary.
    auto *s = static_cast<L38ModulatorState *>(malloc(0x58));
    if (!s) return nullptr;
    s->destroy = ModulatorDestroy; s->deviceUpdate = ModulatorDeviceUpdate;
    s->update = ModulatorUpdate; s->process = ModulatorProcess;
    s->index = 0; s->step = 1; s->lp = 0;
    return reinterpret_cast<L38EffectState *>(s);
}
extern "C" void ModulatorDestroy(L38EffectState *state) {
    free(reinterpret_cast<L38ModulatorState *>(state));
}
extern "C" int ModulatorDeviceUpdate(L38EffectState *, L38Device *) {
    return 1; // TERAMATI 0x3037f4
}
extern "C" void ModulatorUpdate(L38EffectState *state, L38Device *device,
                                const L38EffectProps *props) {
    // TERAMATI 0x3037fc: waveform >2 keeps old value (quirk);
    // step = int(rate*65536/freq)+1; highpass coeff from cos.
    auto *s = reinterpret_cast<L38ModulatorState *>(state);
    if ((unsigned)props->modWaveform <= 2)
        s->waveform = props->modWaveform;
    float freq = (float)device->frequency;
    s->step = (unsigned)(int)(props->modRate * 65536.0f / freq) + 1;
    float c = 2.0f - cosf(props->modHighpass * kTwoPi / freq);
    s->lpCoeff = c - sqrtf(c * c - 1.0f);
    memset(s->gains, 0, sizeof(s->gains));
    if (device->numChan != 0) {
        float g = props->gain / sqrtf((float)device->numChan);
        for (int i = 0; i < device->numChan; ++i)
            s->gains[device->chanMap[i]] = g;
    }
}
extern "C" void ModulatorProcess(L38EffectState *state, unsigned samples,
                                 const float *in, float *out) {
    // TERAMATI 0x3038f8: waveform 0 sine, 1 triangle(saw 1-idx*2/65536),
    // 2 square; other values: no output, index untouched.
    auto *s = reinterpret_cast<L38ModulatorState *>(state);
    if (s->waveform < 0 || s->waveform > 2) return;
    for (unsigned i = 0; i < samples; ++i) {
        s->index = (s->index + s->step) & 0xffff;
        float mod;
        if (s->waveform == 0)
            mod = in[i] * sinf((float)s->index *
                               9.58738019107841e-05f); // 2pi/65536
        else if (s->waveform == 1)
            mod = -in[i] * (1.0f - (float)s->index *
                                      3.0517578125e-05f); // 2/65536
        else
            mod = (s->index & 0x8000) ? in[i] : -in[i]; // fnmsub sign
        s->lp = s->lpCoeff * (s->lp - mod) + mod;
        float sample = mod - s->lp;
        for (int ch = 0; ch < kMaxChannels; ++ch)
            out[ch * kMixChunk + i] += s->gains[ch] * sample;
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
        ComputeAngleGains(device, 0.0f, 0.0f, prod, state->ded.gains);
}
extern "C" void DedicatedProcess(L38EffectState *state, unsigned samples,
                                 const float *in, float *out) {
    // TERAMATI 0x3142e0: OVERWRITES out[ch][i] = in[i]*gains[ch] (not +=).
    for (int ch = 0; ch < kMaxChannels; ++ch)
        for (unsigned i = 0; i < samples; ++i)
            out[ch * kMixChunk + i] = in[i] * state->ded.gains[ch];
}

// --------------------------------------------------------------- panning
extern "C" void ComputeAngleGains(const L38Device *device, float angle,
                                  float hwidth, float ingain, float *gains) {
    // TERAMATI 0x311b3c DWARF ABI (device,angle,hwidth,ingain,gains).
    int numChan = device->numChan;
    float chanAngles[kMaxChannels];
    int chanMap[kMaxChannels];
    for (int i = 0; i < numChan; ++i) {
        chanAngles[i] = device->chanAngles[i];
        chanMap[i] = device->chanMap[i];
    }
    if (hwidth >= kPi || numChan == 1) {
        for (int i = 0; i < numChan; ++i) gains[chanMap[i]] = ingain;
        return;
    }
    if (hwidth <= 0.0f) {
        // Pair interpolation with sqrt law (exact observed formulas,
        // including wrap pair last->first+2pi).
        if (numChan <= 0) return;
        for (int i = 0; i + 1 < numChan; ++i) {
            if (chanAngles[i] <= angle && angle < chanAngles[i + 1]) {
                float t = (angle - chanAngles[i]) /
                          (chanAngles[i + 1] - chanAngles[i]);
                gains[chanMap[i]] = sqrtf(1.0f - t) * ingain;
                gains[chanMap[i + 1]] = sqrtf(t) * ingain;
                return;
            }
        }
        float a0 = chanAngles[0], aLast = chanAngles[numChan - 1];
        float ang = (a0 > angle) ? angle + kTwoPi : angle;
        float t = (ang - aLast) / (a0 + kTwoPi - aLast);
        gains[chanMap[numChan - 1]] = sqrtf(1.0f - t) * ingain;
        gains[chanMap[0]] = sqrtf(t) * ingain;
        return;
    }
    // hwidth > 0: transkripsi batch52 dari disasm orig
    // 0x311b3c. Model batch49 (rotate semua sudut relatif
    // -angle) cocok elev-gain batch48 tetapi gagal fixture
    // batch51 neg (angle=-2,hwidth=1): orig gain kanal
    // terakhir 0.7788278, model lama 0.9448. Orig hanya
    // merotasi array bila |angle|+hwidth>pi; selain itu
    // center=angle dan chanAngles/chanMap apa adanya.
    // factors diindeks nilai chanMap, kandidat luar interval
    // di-blend f=c*(1-f)+f (bukan overwrite), dan output
    // dibaca lewat chanMap device asli.
    if (numChan <= 0) return;
    float angles[kMaxChannels];
    int maps[kMaxChannels];
    float factors[kMaxChannels] = {};
    float center;
    if (fabsf(angle) + hwidth <= kPi) {
        center = angle;
        for (int i = 0; i < numChan; ++i) {
            angles[i] = chanAngles[i];
            maps[i] = chanMap[i];
        }
    } else {
        center = 0.0f;
        int out = 0;
        if (angle > 0.0f) {
            int start = 0;
            while (start < numChan &&
                   chanAngles[start] - angle < -kPi)
                ++start;
            if (start == numChan) start = 0;
            for (int i = start; i < numChan; ++i) {
                angles[out] = chanAngles[i] - angle;
                maps[out++] = chanMap[i];
            }
            for (int i = 0; i < start; ++i) {
                angles[out] = chanAngles[i] - angle + kTwoPi;
                maps[out++] = chanMap[i];
            }
        } else {
            int w = numChan - 1;
            while (w >= 0 && chanAngles[w] - angle > kPi) --w;
            if (w < 0) {
                for (int i = 0; i < numChan; ++i) {
                    angles[out] =
                        chanAngles[i] - angle - kTwoPi;
                    maps[out++] = chanMap[i];
                }
            } else {
                int start = w + 2;
                if (start > numChan) start = numChan;
                for (int i = start; i < numChan; ++i) {
                    angles[out] =
                        chanAngles[i] - angle - kTwoPi;
                    maps[out++] = chanMap[i];
                }
                for (int i = 0; i < start; ++i) {
                    angles[out] = chanAngles[i] - angle;
                    maps[out++] = chanMap[i];
                }
            }
        }
    }
    const float lo = center - hwidth;
    const float hi = center + hwidth;
    auto blend = [&](int map, float candidate) {
        factors[map] =
            candidate * (1.0f - factors[map]) + factors[map];
    };
    for (int i = 0; i < numChan; ++i) {
        const float a = angles[i];
        const int map = maps[i];
        if (a >= lo && a <= hi) {
            factors[map] = 1.0f;
            continue;
        }
        if (a < lo) {
            if (i + 1 < numChan) {
                if (angles[i + 1] > lo)
                    blend(map, 1.0f - (lo - a) /
                                           (angles[i + 1] - a));
            } else {
                blend(map, 1.0f - (lo - a) /
                                       (angles[0] + kTwoPi - a));
            }
        } else if (i > 0 && angles[i - 1] < hi) {
            blend(map, (hi - angles[i - 1]) /
                           (a - angles[i - 1]));
        }
        // Kandidat wrap tambahan ujung array (TERAMATI):
        // elemen pertama menerima wrap-prev bila ia di atas
        // hi atau elemen terakhir di bawah hi; elemen
        // terakhir di atas hi menerima wrap-next bila
        // elemen pertama di atas lo.
        if (i == 0 && (a > hi || angles[numChan - 1] < hi)) {
            blend(map, (hi + kTwoPi - angles[numChan - 1]) /
                           (angles[0] + kTwoPi -
                            angles[numChan - 1]));
        }
        if (i == numChan - 1 && a > hi && angles[0] > lo) {
            blend(map, 1.0f - (lo + kTwoPi - a) /
                                   (angles[0] + kTwoPi - a));
        }
    }
    for (int i = 0; i < numChan; ++i) {
        const int map = device->chanMap[i];
        gains[map] = sqrtf(factors[map]) * ingain;
    }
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
    if (*reinterpret_cast<const int*>(reinterpret_cast<const char*>(device) + 8) == 2) doConfig = false; // Type +0x08, capture skips config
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
// Batch6 full mixer port. TERAMATI: DWARF layouts + disassembly
// CalcNonAttnSourceParams 0x30f884, CalcSourceParams 0x30e584,
// MixSource 0x3127e0, aluMixData 0x2ffe3c in ab39a4ce lib.
// No ALvoice type exists; Params/Hrtf are embedded in ALsource.
// Resamplers are point/linear/cubic function pointers, not polyphase.
namespace {
constexpr int kFmtMono = 0x1500, kFmtStereo = 0x1501, kFmtRear = 0x1502;
constexpr int kFmtQuad = 0x1503, kFmt51 = 0x1504, kFmt61 = 0x1505;
constexpr int kFmt71 = 0x1506;
constexpr int kPlaying = 0x1012, kStopped = 0x1014, kStatic = 0x1028;
const int kResamplerPadding[3] = {0, 1, 2};    // orig 0x725550
const int kResamplerPrePadding[3] = {0, 0, 1}; // orig 0x72555c

float fmaxnm_(float a, float b) { return std::fmax(a, b); }
float fminnm_(float a, float b) { return std::fmin(a, b); }
float clampGain_(float v, float lo, float hi) {
    return fminnm_(fmaxnm_(lo, v), hi);
}
template <typename T> T &rawAt_(void *base, size_t off) {
    return *reinterpret_cast<T *>(static_cast<char *>(base) + off);
}
template <typename T> T rawVal_(const void *base, size_t off) {
    return *reinterpret_cast<const T *>(static_cast<const char *>(base) + off);
}
int atomicExchange_(int *p, int v) {
    return __atomic_exchange_n(p, v, __ATOMIC_ACQ_REL);
}
MixBuffer *firstBuffer_(MixSourceState *src) {
    for (MixBufferItem *item = src->queue; item; item = item->next)
        if (item->buffer) return item->buffer;
    return nullptr;
}
void setStepResample_(MixSourceState *src, MixBuffer *buffer, float pitch,
                      float deviceFreq) {
    int resampler = src->resampler;
    int padding = kResamplerPadding[resampler];
    int pre = kResamplerPrePadding[resampler];
    int maxStep = (0x7ff - padding) - pre;
    if (maxStep >= 0x1ffff) maxStep = 0x1ffff;
    float stepF = pitch * (float)buffer->frequency / deviceFreq;
    int step;
    if (stepF > (float)maxStep) step = maxStep << 14;
    else step = (int)(stepF * 16384.0f); // fcvtzs #14 trunc toward zero
    if (step == 0) step = 1;
    src->params.step = step;
    src->params.resample =
        step == 0x4000 ? Resample_copy32_C
        : resampler == 1 ? Resample_lerp32_C
        : resampler == 2 ? Resample_cubic32_C
                         : Resample_point32_C;
}
float filterCoeff_(float gainHF, float cosw) {
    if (gainHF >= 0.9998999834060669f) return 0.0f;
    float g = fmaxnm_(gainHF, 0.0010000000474974513f);
    float inner = 2.0f * g * (1.0f - cosw) -
                  (g * g - cosw * cosw * (g * g));
    // Preserve disasm FMA shape as closely as C++ allows.
    inner = std::fma(2.0f * g, 1.0f - cosw,
                     -std::fma(-(cosw * cosw), g * g, g * g));
    float numer = std::fma(-g, cosw, 1.0f);
    return (numer - sqrtf(inner)) / (1.0f - g);
}
MixEffectSlot *resolveSlot_(MixSourceState *src, MixDevice *device, int i) {
    MixEffectSlot *slot = src->send[i].slot;
    if (i == 0 && !slot) slot = device->defaultSlot;
    if (slot && rawVal_<int>(slot, 0) == 0) slot = nullptr;
    return slot;
}
void setDirectPointers_(MixSourceState *src, MixDevice *device) {
    src->params.direct.outBuffer = device->dryBuffer;
    src->params.direct.clickRemoval = device->clickRemoval;
    src->params.direct.pendingClicks = device->pendingClicks;
}
} // namespace

extern "C" void CalcNonAttnSourceParams(MixSourceState *src,
                                        const MixContext *context) {
    MixDevice *device = context->device;
    bool enableHrtf = device->ex.enableHrtf != 0;
    unsigned numAuxSends = device->numAuxSends;
    unsigned freq = device->frequency;
    float listenerGain = context->listener->gain;
    MixBuffer *buffer = firstBuffer_(src);
    int chans = kFmtMono;
    if (buffer) {
        // Orig converts device freq with scvtf (signed) here.
        setStepResample_(src, buffer, src->pitch, (float)(int)freq);
        chans = buffer->fmtChannels;
    }
    src->params.dryMix = (!src->directChannels && enableHrtf)
                             ? reinterpret_cast<MixDryFn>(MixDirect_Hrtf_C)
                             : MixDirect_C;
    src->params.wetMix = MixSend_C;
    float gain = clampGain_(src->gain, src->minGain, src->maxGain);
    float tempGain[4], tempHF[4];
    for (unsigned i = 0; i < numAuxSends; ++i) {
        tempGain[i] = gain * (listenerGain * src->send[i].gain);
        tempHF[i] = src->send[i].gainHF;
    }
    memset(src->params.direct.gains, 0, sizeof(src->params.direct.gains));
    float directGain = gain * (listenerGain * src->directGain);
    struct ChanAngle { int chan; float angle; };
    static const ChanAngle kMono[] = {{2, 0.0f}};
    static const ChanAngle kStereoA[] = {{0, -0.5235987901687622f},
                                         {1, 0.5235987901687622f}};
    static const ChanAngle kStereoB[] = {{0, -1.5707963705062866f},
                                         {1, 1.5707963705062866f}};
    static const ChanAngle kRear[] = {{4, -2.6179940700531006f},
                                      {5, 2.6179940700531006f}};
    static const ChanAngle kQuad[] = {{0, -0.7853981852531433f},
                                      {1, 0.7853981852531433f},
                                      {4, -2.356194496154785f},
                                      {5, 2.356194496154785f}};
    static const ChanAngle k51[] = {{0, -0.5235987901687622f},
                                    {1, 0.5235987901687622f}, {2, 0}, {3, 0},
                                    {4, -1.919862151145935f},
                                    {5, 1.919862151145935f}};
    static const ChanAngle k61[] = {{0, -0.5235987901687622f},
                                    {1, 0.5235987901687622f}, {2, 0}, {3, 0},
                                    {6, 3.1415927410125732f},
                                    {7, -1.5707963705062866f},
                                    {8, 1.5707963705062866f}};
    static const ChanAngle k71[] = {{0, -0.5235987901687622f},
                                    {1, 0.5235987901687622f}, {2, 0}, {3, 0},
                                    {4, -2.6179940700531006f},
                                    {5, 2.6179940700531006f},
                                    {7, -1.5707963705062866f},
                                    {8, 1.5707963705062866f}};
    const ChanAngle *table = nullptr;
    int num = 0;
    float width = 0.0f;
    switch (chans) {
    case kFmtMono: table = kMono; num = 1; break;
    case kFmtStereo:
        num = 2;
        if (device->flags & 0x10000u) {
            width = 1.0471975803375244f; table = kStereoB;
        } else {
            table = (device->fmtChans == kFmtStereo && !enableHrtf)
                        ? kStereoA : kStereoB;
        }
        break;
    case kFmtRear: table = kRear; num = 2; break;
    case kFmtQuad: table = kQuad; num = 4; break;
    case kFmt51: table = k51; num = 6; break;
    case kFmt61: table = k61; num = 7; break;
    case kFmt71: table = k71; num = 8; break;
    default: break;
    }
    if (src->directChannels) {
        for (int i = 0; i < num; ++i) {
            for (unsigned j = 0; j < device->numChan; ++j) {
                if (device->speaker2Chan[j] == table[i].chan) {
                    src->params.direct.gains[i][table[i].chan] = directGain;
                    break;
                }
            }
        }
    } else if (enableHrtf) {
        for (int i = 0; i < num; ++i) {
            if (table[i].chan == 3) {
                memset(src->params.direct.hrtf.params.coeffs[i], 0, 0x400);
                src->params.direct.hrtf.params.delay[i][0] = 0;
                src->params.direct.hrtf.params.delay[i][1] = 0;
            } else {
                GetLerpedHrtfCoeffs(device->hrtf, 0.0f, table[i].angle,
                                    directGain,
                                    src->params.direct.hrtf.params.coeffs[i],
                                    src->params.direct.hrtf.params.delay[i]);
            }
        }
        src->hrtf.counter = 0;
        src->params.direct.hrtf.params.irSize = device->hrtf->irSize;
        src->params.direct.hrtf.state = &src->hrtf;
    } else {
        float scale = 1.0f / sqrtf((float)device->numChan);
        float w = width / kPi;
        float adj = std::fma(-scale, w, w);
        directGain = std::fma(adj, directGain, directGain);
        for (int i = 0; i < num; ++i) {
            if (table[i].chan == 3)
                src->params.direct.gains[i][3] = directGain;
            else
                ComputeAngleGains(reinterpret_cast<const L38Device *>(device),
                                  table[i].angle, width, directGain,
                                  src->params.direct.gains[i]);
        }
    }
    setDirectPointers_(src, device);
    for (unsigned i = 0; i < numAuxSends; ++i) {
        src->params.send[i].slot = resolveSlot_(src, device, (int)i);
        src->params.send[i].gain = tempGain[i];
    }
    float cosw = cosf(31415.927734375f / (float)freq);
    src->params.direct.iirCoeff = filterCoeff_(src->directGainHF, cosw);
    for (unsigned i = 0; i < numAuxSends; ++i)
        src->params.send[i].iirCoeff = filterCoeff_(tempHF[i], cosw);
}

extern "C" void CalcSourceParams(MixSourceState *src,
                                 const MixContext *context) {
    MixDevice *device = context->device;
    bool enableHrtf = device->ex.enableHrtf != 0;
    unsigned numAuxSends = device->numAuxSends;
    unsigned freq = device->frequency;
    MixListener *listener = context->listener;
    float listenerGain = listener->gain;
    float metersPerUnit = listener->metersPerUnit;
    setDirectPointers_(src, device);
    float room[4], air[4], decay[4];
    for (unsigned i = 0; i < numAuxSends; ++i) {
        MixEffectSlot *slot = resolveSlot_(src, device, (int)i);
        src->params.send[i].slot = slot;
        if (!slot) {
            room[i] = 0.0f; air[i] = 0.0f; decay[i] = 1.0f;
        } else if (!slot->auxSendAuto) {
            decay[i] = 0.9942600131034851f;
            room[i] = src->rollOffFactor; air[i] = 0.0f;
        } else {
            room[i] = src->roomRolloffFactor;
            int type = rawVal_<int>(slot, 0);
            if (type == 1 || type == 0x8000) {
                room[i] = src->roomRolloffFactor + rawVal_<float>(slot, 0x30);
                air[i] = rawVal_<float>(slot, 0x14) * 343.29998779296875f;
                decay[i] = rawVal_<float>(slot, 0x2c);
            } else {
                air[i] = 0.0f; decay[i] = 1.0f;
            }
        }
    }
    float pos[3] = {src->position[0], src->position[1], src->position[2]};
    float ori[3] = {src->orientation[0], src->orientation[1],
                    src->orientation[2]};
    float vel[3] = {src->velocity[0], src->velocity[1], src->velocity[2]};
    if (src->headRelative) {
        for (int i = 0; i < 3; ++i) vel[i] += listener->params.velocity[i];
    } else {
        const float *m = listener->params.matrix; // row-vector * matrix
        float p[3], o[3], v[3];
        for (int i = 0; i < 3; ++i) {
            p[i] = std::fma(pos[0], m[i],
                            std::fma(pos[2], m[8 + i],
                                     std::fma(pos[1], m[4 + i], m[12 + i])));
            o[i] = std::fma(ori[0], m[i],
                            std::fma(ori[2], m[8 + i], ori[1] * m[4 + i]));
            v[i] = std::fma(vel[0], m[i],
                            std::fma(vel[2], m[8 + i], vel[1] * m[4 + i]));
        }
        for (int i = 0; i < 3; ++i) { pos[i] = p[i]; ori[i] = o[i]; vel[i] = v[i]; }
    }
    float dist2 = std::fma(pos[2], pos[2],
                           std::fma(pos[1], pos[1], pos[0] * pos[0]));
    float dist = sqrtf(dist2);
    float dir[3];
    if (dist2 > 0.0f) {
        for (int i = 0; i < 3; ++i) dir[i] = -pos[i] / dist;
    } else {
        for (int i = 0; i < 3; ++i) dir[i] = -pos[i];
    }
    float oriLen2 = std::fma(ori[2], ori[2],
                             std::fma(ori[1], ori[1], ori[0] * ori[0]));
    if (oriLen2 > 0.0f) {
        float inv = 1.0f / sqrtf(oriLen2);
        for (int i = 0; i < 3; ++i) ori[i] *= inv;
    }
    float sendFactor[4], airFactor[4];
    for (unsigned i = 0; i < numAuxSends; ++i) sendFactor[i] = 1.0f;
    for (int i = 0; i < 4; ++i) airFactor[i] = 1.0f;
    int model = context->sourceDistanceModel ? src->distanceModel
                                             : context->distanceModel;
    float ref = src->refDistance, maxd = src->maxDistance;
    float roll = src->rollOffFactor;
    float s14 = dist, att = 1.0f;
    auto inverse = [&]() {
        float denom = std::fma(roll, s14 - ref, ref);
        att = denom > 0.0f ? ref / denom : 1.0f;
        for (unsigned i = 0; i < numAuxSends; ++i) {
            float d = std::fma(room[i], s14 - ref, ref);
            if (d > 0.0f) sendFactor[i] = ref / d;
        }
    };
    auto linear = [&]() {
        att = fmaxnm_(1.0f - roll * (s14 - ref) / (maxd - ref), 0.0f);
        for (unsigned i = 0; i < numAuxSends; ++i)
            sendFactor[i] =
                fmaxnm_(1.0f - room[i] * (s14 - ref) / (maxd - ref), 0.0f);
    };
    auto exponent = [&]() {
        att = powf(s14 / ref, -roll);
        for (unsigned i = 0; i < numAuxSends; ++i)
            sendFactor[i] = powf(s14 / ref, -room[i]);
    };
    switch (model) {
    case 0: s14 = ref; break;
    case 0xd001: // InverseDistance
        s14 = dist; if (ref > 0.0f) inverse(); break;
    case 0xd002: // InverseDistanceClamped
        s14 = fminnm_(fmaxnm_(ref, dist), maxd);
        if (ref > 0.0f && maxd >= ref) inverse();
        break;
    case 0xd003: s14 = dist; linear(); break;
    case 0xd004:
        s14 = fminnm_(fmaxnm_(ref, dist), maxd);
        if (maxd >= ref && maxd != ref) linear();
        break;
    case 0xd005:
        s14 = dist;
        if (ref > 0.0f && s14 > 0.0f) exponent();
        break;
    case 0xd006:
        s14 = fminnm_(fmaxnm_(ref, dist), maxd);
        if (maxd >= ref && ref > 0.0f && s14 > 0.0f) exponent();
        break;
    default: s14 = dist; break;
    }
    float directBase = src->gain * att;
    for (unsigned i = 0; i < numAuxSends; ++i) sendFactor[i] *= src->gain;
    float directAir = 1.0f;
    if (src->airAbsorptionFactor > 0.0f && s14 > ref) {
        float e = src->airAbsorptionFactor *
                  (metersPerUnit * fmaxnm_(s14 - ref, 0.0f));
        directAir = powf(0.9942600131034851f, e);
        for (unsigned i = 0; i < numAuxSends; ++i)
            airFactor[i] *= powf(0.9942600131034851f, e * decay[i]);
    }
    if (src->wetGainAuto && numAuxSends >= 1) {
        float s8 = 1.0f / fmaxnm_(att, 9.999999747378752e-06f) - 1.0f;
        for (unsigned i = 0; i < numAuxSends; ++i)
            if (air[i] > 0.0f)
                sendFactor[i] *=
                    powf(0.0010000000474974513f, s8 / air[i]);
    }
    float dot = std::fma(dir[2], ori[2],
                         std::fma(dir[1], ori[1], dir[0] * ori[0]));
    float angle = acosf(dot) * ConeScale * 114.591552734375f;
    float coneGain, coneGainHF;
    if (angle <= src->innerAngle) {
        coneGain = 1.0f; coneGainHF = 1.0f;
    } else if (angle > src->outerAngle) {
        coneGain = src->outerGain; coneGainHF = src->outerGainHF;
    } else {
        float t = (angle - src->innerAngle) /
                  (src->outerAngle - src->innerAngle);
        coneGain = std::fma(t, src->outerGain - 1.0f, 1.0f);
        coneGainHF = std::fma(t, src->outerGainHF - 1.0f, 1.0f);
    }
    if (src->wetGainAuto)
        for (unsigned i = 0; i < numAuxSends; ++i) sendFactor[i] *= coneGain;
    float directHFBase = src->dryGainHFAuto ? directAir * coneGainHF
                                            : directAir;
    if (src->wetGainHFAuto)
        for (unsigned i = 0; i < numAuxSends; ++i) airFactor[i] *= coneGainHF;
    for (unsigned i = 0; i < numAuxSends; ++i) {
        sendFactor[i] = clampGain_(sendFactor[i], src->minGain, src->maxGain);
        sendFactor[i] = sendFactor[i] * (listenerGain * src->send[i].gain);
        airFactor[i] = src->send[i].gainHF * airFactor[i];
    }
    float pitch = src->pitch;
    float doppler = context->dopplerFactor * src->dopplerFactor;
    if (doppler > 0.0f) {
        float speed = context->speedOfSound * context->dopplerVelocity;
        if (speed < 1.0f) { doppler *= 1.0f / speed; speed = 1.0f; }
        const float *lv = listener->params.velocity;
        float ldot = std::fma(lv[2], dir[2],
                              std::fma(lv[1], dir[1], lv[0] * dir[0]));
        float sdot = std::fma(vel[2], dir[2],
                              std::fma(vel[1], dir[1], vel[0] * dir[0]));
        auto clampSpeed = [&](float x) {
            return fminnm_(fmaxnm_(x, 1.0f), 2.0f * speed - 1.0f);
        };
        pitch *= clampSpeed(speed - doppler * ldot) /
                 clampSpeed(speed - doppler * sdot);
    }
    if (MixBuffer *buffer = firstBuffer_(src))
        setStepResample_(src, buffer, pitch, (float)freq); // ucvtf here
    float directGain = clampGain_(directBase * coneGain, src->minGain,
                                  src->maxGain) *
                       (listenerGain * src->directGain);
    if (enableHrtf) {
        src->params.dryMix = reinterpret_cast<MixDryFn>(MixDirect_Hrtf_C);
        src->params.wetMix = MixSend_C;
        float npos[3] = {pos[0], pos[1], pos[2]};
        float elevation = 0.0f, azimuth = 0.0f;
        if (dist > 1.1920928955078125e-07f) {
            for (int i = 0; i < 3; ++i) npos[i] = pos[i] / dist;
            elevation = asinf(fminnm_(fmaxnm_(npos[1], -1.0f), 1.0f));
            azimuth = atan2f(npos[0], -(npos[2] * ZScale));
        }
        bool storeDir = true;
        if (src->hrtf.moving) {
            float oldGain = src->params.direct.hrtf.params.gain;
            float gainDelta = fabsf(-0.25f * log10f(
                fmaxnm_(directGain, 9.999999747378752e-05f) /
                fmaxnm_(oldGain, 9.999999747378752e-05f)));
            float angleDelta = 0.0f;
            const float *oldDir = src->params.direct.hrtf.params.dir;
            if ((directGain > 9.999999747378752e-05f ||
                 gainDelta > 9.999999747378752e-05f) &&
                (oldDir[0] != npos[0] || oldDir[1] != npos[1] ||
                 oldDir[2] != npos[2])) {
                float d = std::fma(oldDir[2], npos[2],
                                   std::fma(oldDir[0], npos[0],
                                            oldDir[1] * npos[1]));
                angleDelta = 25.0f * acosf(d) / kPi;
            }
            float delta = fminnm_(
                2.0f * fmaxnm_(angleDelta, gainDelta), 1.0f);
            if (delta > 0.0010000000474974513f) {
                src->hrtf.counter = GetMovingHrtfCoeffs(
                    device->hrtf, elevation, azimuth, directGain, delta,
                    src->hrtf.counter,
                    src->params.direct.hrtf.params.coeffs[0],
                    src->params.direct.hrtf.params.delay[0],
                    src->params.direct.hrtf.params.coeffStep,
                    src->params.direct.hrtf.params.delayStep);
            } else {
                storeDir = false;
            }
        } else {
            GetLerpedHrtfCoeffs(device->hrtf, elevation, azimuth, directGain,
                                src->params.direct.hrtf.params.coeffs[0],
                                src->params.direct.hrtf.params.delay[0]);
            src->hrtf.counter = 0;
            src->hrtf.moving = 1;
        }
        if (storeDir) {
            src->params.direct.hrtf.params.gain = directGain;
            for (int i = 0; i < 3; ++i)
                src->params.direct.hrtf.params.dir[i] = npos[i];
        }
        src->params.direct.hrtf.params.irSize = device->hrtf->irSize;
        src->params.direct.hrtf.state = &src->hrtf;
    } else {
        src->params.dryMix = MixDirect_C;
        src->params.wetMix = MixSend_C;
        memset(src->params.direct.gains, 0,
               sizeof(src->params.direct.gains));
        float spread = 0.0f;
        if (dist > 1.1920928955078125e-07f) {
            float nx = pos[0] / dist, nz = pos[2] / dist;
            float azimuth = atan2f(nx, -(nz * ZScale));
            spread = sqrtf(nx * nx + nz * nz);
            ComputeAngleGains(reinterpret_cast<const L38Device *>(device),
                              azimuth, 0.0f, spread * directGain,
                              src->params.direct.gains[0]);
        }
        if (device->numChan >= 1) {
            float base = directGain / sqrtf((float)device->numChan);
            float floorGain = std::fma(-spread, base, base);
            for (unsigned i = 0; i < device->numChan; ++i) {
                int chan = device->speaker2Chan[i];
                src->params.direct.gains[0][chan] =
                    fmaxnm_(src->params.direct.gains[0][chan], floorGain);
            }
        }
    }
    for (unsigned i = 0; i < numAuxSends; ++i)
        src->params.send[i].gain = sendFactor[i];
    float cosw = cosf(31415.927734375f / (float)freq);
    src->params.direct.iirCoeff =
        filterCoeff_(directHFBase * src->directGainHF, cosw);
    for (unsigned i = 0; i < numAuxSends; ++i)
        src->params.send[i].iirCoeff = filterCoeff_(airFactor[i], cosw);
}

// --------------------------------------------------------------- mixing
namespace {
void convertSamples_(float *dst, unsigned dstOff, MixBuffer *buffer,
                     unsigned srcOff, unsigned count, unsigned numChannels,
                     unsigned chan, unsigned sampleSize) {
    if (count == 0) return;
    const char *data = static_cast<const char *>(buffer->data);
    for (unsigned k = 0; k < count; ++k) {
        size_t elem = ((size_t)(srcOff + k) * numChannels + chan) * sampleSize;
        if (buffer->fmtType == 0x1406) { // float
            float v; memcpy(&v, data + elem, 4); dst[dstOff + k] = v;
        } else if (buffer->fmtType == 0x1402) { // short
            int16_t v; memcpy(&v, data + elem, 2);
            dst[dstOff + k] = (float)v * 3.0518509447574615e-05f;
        } else if (buffer->fmtType == 0x1400) { // byte
            int8_t v; memcpy(&v, data + elem, 1);
            dst[dstOff + k] = (float)v * 0.007874015718698502f;
        }
        // other FmtType: orig leaves SampleData1 unchanged
    }
}
void filterSamples_(const float *in, float *out, unsigned samples,
                    float coeff, float *history) {
    float hist0 = history[0], hist1 = history[1];
    float stage = std::fma(coeff, hist0 - in[0], in[0]);
    float result = std::fma(coeff, hist1 - stage, stage);
    if (samples > 0) {
        out[0] = result;
        float prevStage = stage, prevOut = result;
        for (unsigned i = 1; i < samples; ++i) {
            stage = std::fma(coeff, prevStage - in[i], in[i]);
            result = std::fma(coeff, prevOut - stage, stage);
            out[i] = result;
            prevStage = stage; prevOut = result;
        }
        history[0] = prevStage; history[1] = prevOut;
        stage = std::fma(coeff, prevStage - in[samples], in[samples]);
        result = std::fma(coeff, prevOut - stage, stage);
        out[samples] = result;
    } else {
        out[0] = result; // extra sample only; history unchanged
    }
}
} // namespace

extern "C" void MixSource(MixSourceState *src, MixDevice *device,
                          unsigned samplesToDo) {
    int state = src->state;
    unsigned buffersPlayed = src->buffersPlayed;
    unsigned position = src->positionSamples;
    unsigned fraction = src->positionFraction;
    bool looping = src->looping != 0;
    int step = src->params.step;
    unsigned numChannels = src->numChannels;
    unsigned sampleSize = src->sampleSize;
    int resamplerIndex = step == 0x4000 ? 0 : src->resampler;
    int padding = kResamplerPadding[resamplerIndex];
    int prePadding = kResamplerPrePadding[resamplerIndex];
    MixBufferItem *item = src->queue;
    for (unsigned i = 0; i < buffersPlayed; ++i) item = item->next;
    float *sampleData1 = device->sampleData1;
    float *sampleData2 = device->sampleData2;
    unsigned samplesDone = 0;
    // Orig loop is do-while: first iteration unconditional, repeat while
    // state==PLAYING && SamplesDone<SamplesToDo (TERAMATI 0x313550).
    for (;;) {
        unsigned remaining = samplesToDo - samplesDone;
        int64_t want = (int64_t)(padding + prePadding) +
                       (int64_t)(((uint64_t)(remaining + 1) *
                                      (uint32_t)step +
                                  fraction + 0x3fffu) >> 14);
        unsigned dataSize = want < 2048 ? (unsigned)want : 2048u;
        int64_t samples64 =
            ((int64_t)prePadding - (int64_t)fraction +
             ((int64_t)dataSize - (padding + prePadding)) * 16384) / step;
        unsigned samples = remaining < (unsigned)samples64
                               ? remaining : (unsigned)samples64;
        if (samplesDone + samples < samplesToDo) samples &= ~3u;
        for (unsigned chan = 0; chan < numChannels; ++chan) {
            unsigned firstCount = (unsigned)prePadding - position;
            if (firstCount > dataSize) firstCount = dataSize;
            bool flag = position >= (unsigned)prePadding || firstCount == 0;
            if (src->sourceType == kStatic) {
                MixBuffer *buffer = src->queue->buffer;
                if (looping && position < (unsigned)buffer->loopEnd) {
                    if (position >= (unsigned)buffer->loopStart) {
                        int offsetInLoop =
                            (int)position - buffer->loopStart;
                        while (offsetInLoop < prePadding)
                            offsetInLoop += buffer->loopEnd - buffer->loopStart;
                        unsigned srcStart = (unsigned)(buffer->loopStart -
                                                       prePadding +
                                                       offsetInLoop);
                        unsigned filled = 0;
                        unsigned count = std::min(
                            dataSize, (unsigned)buffer->loopEnd - srcStart);
                        convertSamples_(sampleData1, 0, buffer, srcStart,
                                        count, numChannels, chan, sampleSize);
                        filled += count;
                        while (filled < dataSize) {
                            count = std::min(dataSize - filled,
                                             (unsigned)(buffer->loopEnd -
                                                        buffer->loopStart));
                            convertSamples_(sampleData1, filled, buffer,
                                            (unsigned)buffer->loopStart, count,
                                            numChannels, chan, sampleSize);
                            filled += count;
                        }
                    } else if (flag) {
                        unsigned srcStart = position - (unsigned)prePadding;
                        unsigned filled = 0;
                        unsigned count = std::min(
                            dataSize, (unsigned)buffer->loopEnd - srcStart);
                        convertSamples_(sampleData1, 0, buffer, srcStart,
                                        count, numChannels, chan, sampleSize);
                        filled += count;
                        while (filled < dataSize) {
                            count = std::min(dataSize - filled,
                                             (unsigned)(buffer->loopEnd -
                                                        buffer->loopStart));
                            convertSamples_(sampleData1, filled, buffer,
                                            (unsigned)buffer->loopStart, count,
                                            numChannels, chan, sampleSize);
                            filled += count;
                        }
                    } else {
                        memset(sampleData1, 0, firstCount * sizeof(float));
                        unsigned filled = firstCount;
                        unsigned count = std::min(dataSize - filled,
                                                  (unsigned)buffer->loopEnd);
                        convertSamples_(sampleData1, filled, buffer, 0, count,
                                        numChannels, chan, sampleSize);
                        filled += count;
                        while (filled < dataSize) {
                            count = std::min(dataSize - filled,
                                             (unsigned)(buffer->loopEnd -
                                                        buffer->loopStart));
                            convertSamples_(sampleData1, filled, buffer,
                                            (unsigned)buffer->loopStart, count,
                                            numChannels, chan, sampleSize);
                            filled += count;
                        }
                    }
                } else {
                    unsigned filled;
                    if (flag) {
                        unsigned srcStart = position - (unsigned)prePadding;
                        unsigned count = std::min(
                            dataSize,
                            (unsigned)buffer->sampleLen - srcStart);
                        convertSamples_(sampleData1, 0, buffer, srcStart,
                                        count, numChannels, chan, sampleSize);
                        filled = count;
                    } else {
                        memset(sampleData1, 0, firstCount * sizeof(float));
                        unsigned count = std::min(dataSize - firstCount,
                                                  (unsigned)buffer->sampleLen);
                        convertSamples_(sampleData1, firstCount, buffer, 0,
                                        count, numChannels, chan, sampleSize);
                        filled = firstCount + count;
                    }
                    if (filled < dataSize) {
                        memset(sampleData1 + filled, 0,
                               (dataSize - filled) * sizeof(float));
                        looping = false;
                    }
                }
            } else {
                MixBufferItem *cur = item;
                unsigned offset, filled = 0;
                if (position < (unsigned)prePadding) {
                    unsigned remainingPre = (unsigned)prePadding - position;
                    for (;;) {
                        MixBufferItem *prev = cur->prev;
                        if (!prev && looping) {
                            prev = cur;
                            while (prev->next) prev = prev->next;
                        }
                        if (!prev) {
                            unsigned z = std::min(remainingPre, dataSize);
                            memset(sampleData1, 0, z * sizeof(float));
                            filled = z; offset = 0; cur = item;
                            break;
                        }
                        if (!prev->buffer) { cur = prev; continue; }
                        if ((unsigned)prev->buffer->sampleLen <= remainingPre) {
                            remainingPre -= (unsigned)prev->buffer->sampleLen;
                            cur = prev;
                            continue;
                        }
                        offset = (unsigned)prev->buffer->sampleLen - remainingPre;
                        cur = prev;
                        break;
                    }
                } else {
                    offset = position - (unsigned)prePadding;
                }
                while (filled < dataSize && cur) {
                    MixBuffer *buffer = cur->buffer;
                    if (!buffer) {
                        // advance below
                    } else if ((unsigned)buffer->sampleLen <= offset) {
                        offset -= (unsigned)buffer->sampleLen;
                    } else {
                        unsigned count = std::min(
                            dataSize - filled,
                            (unsigned)buffer->sampleLen - offset);
                        convertSamples_(sampleData1, filled, buffer, offset,
                                        count, numChannels, chan, sampleSize);
                        filled += count;
                        offset = 0;
                    }
                    if (cur->next) cur = cur->next;
                    else if (looping) cur = src->queue;
                    else cur = nullptr;
                }
                if (filled < dataSize) {
                    memset(sampleData1 + filled, 0,
                           (dataSize - filled) * sizeof(float));
                    looping = false;
                }
            }
            src->params.resample(sampleData1 + prePadding, fraction,
                                 (unsigned)step, sampleData2, samples);
            filterSamples_(sampleData2, sampleData1, samples,
                           src->params.direct.iirCoeff,
                           &src->params.direct.history[chan * 2]);
            src->params.dryMix(&src->params.direct, sampleData1, chan,
                               samplesDone, samplesToDo, samples);
            for (unsigned send = 0; send < device->numAuxSends; ++send) {
                if (!src->params.send[send].slot) continue;
                filterSamples_(sampleData2, sampleData1, samples,
                               src->params.send[send].iirCoeff,
                               &src->params.send[send].history[chan * 2]);
                src->params.wetMix(&src->params.send[send], sampleData1,
                                   samplesDone, samplesToDo, samples);
            }
        }
        for (unsigned i = 0; i < samples; ++i) {
            fraction += (unsigned)step;
            position += fraction >> 14;
            fraction &= 0x3fffu;
        }
        samplesDone += samples;
        for (;;) {
            MixBuffer *buffer = item ? item->buffer : nullptr;
            unsigned loopEnd = buffer ? (unsigned)buffer->loopEnd : 0;
            unsigned sampleLen = buffer ? (unsigned)buffer->sampleLen : 0;
            unsigned loopStart = buffer ? (unsigned)buffer->loopStart : 0;
            if (loopEnd > position) break;
            if (looping && src->sourceType == kStatic) {
                position = loopStart +
                           (position - loopStart) % (loopEnd - loopStart);
                break;
            }
            if (position < sampleLen) break;
            unsigned oldPosition = position;
            item = item ? item->next : nullptr;
            if (item) {
                ++buffersPlayed;
                position = oldPosition - sampleLen;
                continue;
            }
            if (looping) {
                item = src->queue;
                buffersPlayed = 0;
                position = oldPosition - sampleLen;
                continue;
            }
            buffersPlayed = src->buffersInQueue;
            position = 0; fraction = 0; state = kStopped;
            break;
        }
        if (!(state == kPlaying && samplesDone < samplesToDo)) break;
    }
    src->state = state;
    src->buffersPlayed = buffersPlayed;
    src->positionSamples = position;
    src->positionFraction = fraction;
    src->hrtf.offset += (int)samplesDone;
    if (state == kPlaying) {
        int counter = src->hrtf.counter;
        if (counter < (int)samplesDone) counter = (int)samplesDone;
        src->hrtf.counter = counter - (int)samplesDone;
    } else {
        src->hrtf.counter = 0;
        src->hrtf.moving = 0;
    }
}

namespace {
void clickRemoval_(float *buffer, unsigned chunk, float *clickRemoval,
                   float *pendingClicks) {
    float click = *clickRemoval;
    float after;
    if (click < 3.0517578125e-05f) {
        after = 0.0f;
    } else {
        after = click;
        for (unsigned i = 0; i < chunk; ++i) {
            buffer[i] += after;
            after = std::fma(after, -0.00390625f, after);
        }
    }
    *clickRemoval = after + *pendingClicks;
    *pendingClicks = 0.0f;
}
void processSlot_(MixEffectSlot *slot, MixDevice *device, unsigned chunk,
                  bool deferUpdates) {
    float *wet = &rawAt_<float>(slot, 0x100);
    clickRemoval_(wet, chunk, &rawAt_<float>(slot, 0x2100),
                  &rawAt_<float>(slot, 0x2104));
    if (!deferUpdates &&
        atomicExchange_(&rawAt_<int>(slot, 0xe8), 0) != 0) {
        MixEffectState *st = rawVal_<MixEffectState *>(slot, 0xf0);
        st->update(st, device, slot);
    }
    MixEffectState *st = rawVal_<MixEffectState *>(slot, 0xf0);
    st->process(st, chunk, wet, device->dryBuffer[0]);
    memset(wet, 0, chunk * sizeof(float));
}
int32_t clampToInt32_(float x) {
    float y = ((x + 1.0f) - fabsf(x - 1.0f) - 2.0f +
               fabsf(((x + 1.0f) - fabsf(x - 1.0f)) + 2.0f)) * 0.25f;
    float scaled = (float)((double)y * 2147483647.0);
    return (int32_t)scaled; // fcvtzs trunc; orig formula bounds y
}
unsigned outputChannels_(int fmtChans) {
    switch (fmtChans) {
    case kFmtMono: return 1;
    case kFmtStereo: return 2;
    case kFmtQuad: return 4;
    case kFmt51: return 6;
    case kFmt61: return 7;
    case kFmt71: return 8;
    case (int)0x80000000: return 6;
    default: return 0;
    }
}
} // namespace

extern "C" void aluMixData(MixDevice *device, void *buffer, int size) {
    int oldRound = fegetround();
    fesetround(3); // FE_TOWARDZERO literal TERAMATI
    if (size < 1) { fesetround(oldRound); return; }
    unsigned char *out = static_cast<unsigned char *>(buffer);
    while (size > 0) {
        unsigned chunk = size < kMixChunk ? (unsigned)size : (unsigned)kMixChunk;
        for (int chan = 0; chan < kMaxChannels; ++chan)
            memset(device->dryBuffer[chan], 0, chunk * sizeof(float));
        device->funcs->lock(device);
        for (MixContext *ctx = device->contextList; ctx; ctx = ctx->next) {
            int defer = ctx->deferUpdates;
            int updateSources = 0;
            if (!defer) {
                updateSources = atomicExchange_(&ctx->updateSources, 0);
                if (updateSources != 0) {
                    MixListener *lis = ctx->listener;
                    float f[3] = {lis->forward[0], lis->forward[1],
                                  lis->forward[2]};
                    float u[3] = {lis->up[0], lis->up[1], lis->up[2]};
                    auto normalize = [](float v[3]) {
                        float len2 = std::fma(v[2], v[2],
                                              std::fma(v[1], v[1], v[0] * v[0]));
                        if (len2 > 0.0f) {
                            float inv = 1.0f / sqrtf(len2);
                            v[0] *= inv; v[1] *= inv; v[2] *= inv;
                        }
                    };
                    // Orig length order y*y+x*x+z*z; normalize() above
                    // uses z/y/x FMA order -- value-equivalent, ULP may
                    // differ. Keep explicit orig order:
                    auto normalizeOrig = [](float v[3]) {
                        float len2 = std::fma(v[2], v[2],
                                              std::fma(v[0], v[0], v[1] * v[1]));
                        if (len2 > 0.0f) {
                            float inv = 1.0f / sqrtf(len2);
                            v[0] *= inv; v[1] *= inv; v[2] *= inv;
                        }
                    };
                    (void)normalize;
                    normalizeOrig(f);
                    normalizeOrig(u);
                    float r[3];
                    r[0] = std::fma(-f[2], u[1], f[1] * u[2]);
                    r[1] = std::fma(-f[0], u[2], f[2] * u[0]);
                    r[2] = std::fma(-f[1], u[0], f[0] * u[1]);
                    normalizeOrig(r);
                    float *m = lis->params.matrix;
                    m[0] = r[0]; m[1] = u[0]; m[2] = -f[0]; m[3] = 0;
                    m[4] = r[1]; m[5] = u[1]; m[6] = -f[1]; m[7] = 0;
                    m[8] = r[2]; m[9] = u[2]; m[10] = -f[2]; m[11] = 0;
                    const float *p = lis->position;
                    m[12] = -std::fma(r[2], p[2],
                                      std::fma(r[0], p[0], r[1] * p[1]));
                    m[13] = -std::fma(u[2], p[2],
                                      std::fma(u[0], p[0], u[1] * p[1]));
                    m[14] = std::fma(f[2], p[2],
                                     std::fma(f[0], p[0], f[1] * p[1]));
                    m[15] = 1.0f;
                    const float *v = lis->velocity;
                    lis->params.velocity[0] =
                        std::fma(r[2], v[2], std::fma(r[0], v[0], r[1] * v[1]));
                    lis->params.velocity[1] =
                        std::fma(u[2], v[2], std::fma(u[0], v[0], u[1] * v[1]));
                    lis->params.velocity[2] =
                        -std::fma(f[2], v[2], std::fma(f[0], v[0], f[1] * v[1]));
                }
            }
            if (ctx->activeSourceCount != 0) {
                MixSourceState **cur = ctx->activeSources;
                MixSourceState **end =
                    cur + ctx->activeSourceCount;
                while (cur != end) {
                    MixSourceState *src = *cur;
                    if (src->state != kPlaying) {
                        ctx->activeSourceCount--;
                        --end;
                        *cur = *end;
                        continue;
                    }
                    if (!defer) {
                        int needs = atomicExchange_(&src->needsUpdate, 0);
                        if ((needs | updateSources) != 0)
                            src->update(src, ctx);
                    }
                    ++cur;
                    MixSource(src, device, chunk);
                }
            }
            for (int i = 0; i < ctx->activeEffectSlotCount; ++i)
                processSlot_(ctx->activeEffectSlots[i], device, chunk,
                             defer != 0);
        }
        if (device->defaultSlot)
            processSlot_(device->defaultSlot, device, chunk, false);
        device->funcs->unlock(device);
        if (device->fmtChans == kFmtMono) {
            clickRemoval_(device->dryBuffer[2], chunk,
                          &device->clickRemoval[2],
                          &device->pendingClicks[2]);
        } else if (device->fmtChans == kFmtStereo) {
            clickRemoval_(device->dryBuffer[0], chunk,
                          &device->clickRemoval[0],
                          &device->pendingClicks[0]);
            clickRemoval_(device->dryBuffer[1], chunk,
                          &device->clickRemoval[1],
                          &device->pendingClicks[1]);
            if (device->bs2b && chunk > 0) {
                MixBs2b *b = device->bs2b;
                for (unsigned i = 0; i < chunk; ++i) {
                    double inL = device->dryBuffer[0][i];
                    double inR = device->dryBuffer[1][i];
                    double lo0 = std::fma(b->a0_lo, inL, b->b1_lo * b->lo[0]);
                    double lo1 = std::fma(b->a0_lo, inR, b->b1_lo * b->lo[1]);
                    double hi0 = std::fma(b->b1_hi, b->hi[0],
                                          std::fma(b->a0_hi, inL,
                                                   b->a1_hi * b->asis[0]));
                    double hi1 = std::fma(b->b1_hi, b->hi[1],
                                          std::fma(b->a0_hi, inR,
                                                   b->a1_hi * b->asis[1]));
                    b->lo[0] = lo0; b->lo[1] = lo1;
                    b->hi[0] = hi0; b->hi[1] = hi1;
                    b->asis[0] = inL; b->asis[1] = inR;
                    device->dryBuffer[0][i] =
                        (float)(hi0 + lo1) * b->gain;
                    device->dryBuffer[1][i] =
                        (float)(hi1 + lo0) * b->gain;
                }
            }
        } else {
            for (int chan = 0; chan < kMaxChannels; ++chan)
                clickRemoval_(device->dryBuffer[chan], chunk,
                              &device->clickRemoval[chan],
                              &device->pendingClicks[chan]);
        }
        unsigned channels = 0;
        unsigned elemSize = 0;
        if (out) {
            channels = outputChannels_(device->fmtChans);
            switch (device->fmtType) {
            case 0x1400: case 0x1401: elemSize = 1; break;
            case 0x1402: case 0x1403: elemSize = 2; break;
            case 0x1404: case 0x1405: case 0x1406: elemSize = 4; break;
            default: channels = 0; elemSize = 0; break;
            }
            if (elemSize != 0) {
                for (int chan = 0; chan < kMaxChannels; ++chan) {
                    int offset = device->channelOffsets[chan];
                    if (offset == -1) continue;
                    for (unsigned i = 0; i < chunk; ++i) {
                        float x = device->dryBuffer[chan][i];
                        unsigned char *dst =
                            out + ((size_t)i * channels + (unsigned)offset) *
                                      elemSize;
                        if (device->fmtType == 0x1406) {
                            memcpy(dst, &x, 4);
                        } else {
                            int32_t v = clampToInt32_(x);
                            switch (device->fmtType) {
                            case 0x1400: dst[0] = (unsigned char)(v >> 24); break;
                            case 0x1401:
                                dst[0] = (unsigned char)((v >> 24) + 0x80); break;
                            case 0x1402: {
                                int16_t s = (int16_t)(v >> 16);
                                memcpy(dst, &s, 2); break;
                            }
                            case 0x1403: {
                                uint16_t s = (uint16_t)((v >> 16) + 0x8000);
                                memcpy(dst, &s, 2); break;
                            }
                            case 0x1404: memcpy(dst, &v, 4); break;
                            case 0x1405: {
                                uint32_t u = (uint32_t)v ^ 0x80000000u;
                                memcpy(dst, &u, 4); break;
                            }
                            }
                        }
                    }
                }
            }
            out += (size_t)chunk * channels * elemSize;
        }
        size -= (int)chunk;
    }
    fesetround(oldRound);
}

// ------------------------------------------------------------------ HRTF
namespace {
template <typename T> T &rawAt(void *base, size_t off) {
    return *reinterpret_cast<T *>(static_cast<char *>(base) + off);
}
void mixDirectHrtfImpl(const MixDirectParams *voice, const float *data, unsigned chan,
                       unsigned offset, unsigned total, unsigned samples) {
    // TERAMATI 0x3148e4 / 0x315020 (identical bodies): interpolated
    // delay-line HRTF convolution. Coeffs lerp from current toward
    // current+delta over the IR; accumulators flushed to outL/outR
    // (stride 2048); final sample to tail buffer when offset+samples
    // reaches total. Raw offsets per header notes.
    // DirectParams DWARF: OutBuffer +0x00 ([2048] rows), ClickRemoval
    // +0x08, PendingClicks +0x10, Hrtf.Params +0x20 (coeffs +0x30,
    // coeffStep +0x2430, delay +0x2830, delayStep +0x2878, irSize
    // +0x2880), Hrtf.State +0x2890.
    float *outL = rawAt<float *>(const_cast<MixDirectParams*>(voice), 0x00);
    float *outR = outL + 2048;
    float *click = rawAt<float *>(const_cast<MixDirectParams*>(voice), 0x08);
    float *tail = rawAt<float *>(const_cast<MixDirectParams*>(voice), 0x10);
    L38HrtfDevice *device = rawAt<L38HrtfDevice *>(const_cast<MixDirectParams*>(voice), 0x2890);
    unsigned irSize = rawAt<unsigned>(const_cast<MixDirectParams*>(voice), 0x2880);
    unsigned devIr = rawAt<unsigned>(device, 0x04); // HrtfState.Counter
    unsigned devOffset = rawAt<unsigned>(device, 0x2d10);
    int delay0 = rawAt<int>(const_cast<MixDirectParams*>(voice), 0x2830 + chan * 8);
    int delay1 = rawAt<int>(const_cast<MixDirectParams*>(voice), 0x2834 + chan * 8);
    int step0 = rawAt<int>(const_cast<MixDirectParams*>(voice), 0x2878);
    int step1 = rawAt<int>(const_cast<MixDirectParams*>(voice), 0x287c);
    // tmp coeffs on stack (orig: 0x400-byte stack buffer, pairs).
    float tmp[256];
    int back = (int)std::min(devIr, offset) - (int)offset; // <= 0
    for (unsigned i = 0; i < irSize && i < 128; ++i) {
        float curL = rawAt<float>(const_cast<MixDirectParams*>(voice), 0x30 + chan * 0x400 + i * 8);
        float curR = rawAt<float>(const_cast<MixDirectParams*>(voice), 0x34 + chan * 0x400 + i * 8);
        float dL = rawAt<float>(const_cast<MixDirectParams*>(voice), 0x2430 + i * 8);
        float dR = rawAt<float>(const_cast<MixDirectParams*>(voice), 0x2434 + i * 8);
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
    for (unsigned i = 0; i <= samples; ++i) {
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
            tmp[k * 2] += rawAt<float>(const_cast<MixDirectParams*>(voice), 0x2430 + k * 8);
            tmp[k * 2 + 1] += rawAt<float>(const_cast<MixDirectParams*>(voice), 0x2434 + k * 8);
        }
        d0 += step0; d1 += step1;
        float *a = &accum[(at & 0x7f) * 2];
        if (i == 0 && offset == 0 && click) {
            click[0] -= a[0]; click[1] -= a[1];
        }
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

extern "C" void MixDirect_Hrtf_C(const MixDirectParams *voice, const float *data,
                                 unsigned chan, unsigned offset,
                                 unsigned total, unsigned samples) {
    mixDirectHrtfImpl(voice, data, chan, offset, total, samples);
}
extern "C" void MixDirect_Hrtf_SUFFIX(const MixDirectParams *voice, const float *data,
                                      unsigned chan, unsigned offset,
                                      unsigned total, unsigned samples) {
    // TERAMATI: body identical to MixDirect_Hrtf_C in this build.
    mixDirectHrtfImpl(voice, data, chan, offset, total, samples);
}
