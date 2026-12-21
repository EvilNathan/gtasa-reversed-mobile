// L36_openal implementation. See header for provenance/labels.
// All logic below is from the arm64 disassembly of the 53 assigned
// functions; upstream OpenAL Soft was used only to name things.

#include "L36AlConfigListener.h"

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <csignal>
#include <unistd.h>

// ---- globals defined by this chunk ----
CfgBlock* cfgBlocks = nullptr;
unsigned int cfgCount = 0;
char buffer[1024];
void* javaVM = nullptr;
void* env = nullptr;
void* cAudioTrack = nullptr;
void* mAudioTrack = nullptr;
void* mGetMinBufferSize = nullptr;
void* mPlay = nullptr;
void* mPause = nullptr;
void* mStop = nullptr;
void* mRelease = nullptr;
void* mWrite = nullptr;
unsigned char audioTrackPlaying = 0;
const char android_device[] = "Android Default";
const char opensl_device[] = "OpenSL";

namespace {

// SetError inlined everywhere in alListener.c (TERAMATI): if
// TrapALError, raise(5) first; then atomically store the error only
// if LastError is still 0 (ldaxr/stlxr loop).
void SetALError(ALCcontext* context, ALenum error) {
    if (TrapALError)
        raise(5);  // SIGTRAP
    int expected = 0;
    __atomic_compare_exchange_n(const_cast<int*>(&context->LastError),
                                &expected, error, false,
                                __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE);
}

// fabsf(v) == INFINITY test used for every float (TERAMATI): NaN
// passes (fcmp eq/lt both false), so NaN is accepted. Quirk kept.
bool IsInfF(float v) { return std::fabs(v) == INFINITY; }

void LockDevice(ALCcontext* context) {
    ALCdevice* device = context->Device;
    device->Funcs->Lock(device);
}
void UnlockDevice(ALCcontext* context) {
    ALCdevice* device = context->Device;
    device->Funcs->Unlock(device);
}

// MOB local table scan shared shape (TERAMATI): entries are
// {int key; union value} terminated by key==0; first match wins.
const MobConfigEntry* FindMobEntry(int key) {
    const MobConfigEntry* entry = g_mob_configGlobals;
    if (!entry || entry->key == 0)
        return nullptr;
    for (;;) {
        if (entry->key == key)
            return entry;
        ++entry;
        if (entry->key == 0)
            return nullptr;
    }
}

// OpenSL result strings, table at 0x824b50 (TERAMATI via relocs),
// indexed by result-1 for results 1..16.
const char* const kSlErrorStrings[16] = {
    "Preconditions violated", "Parameter invalid", "Memory failure",
    "Resource error", "Resource lost", "I/O error",
    "Buffer insufficient", "Content corrupted", "Content unsupported",
    "Content not found", "Permission denied", "Feature unsupported",
    "Internal error", "Unknown error", "Operation aborted",
    "Control lost",
};

// opensl.c error logging shape (TERAMATI): only when LogLevel != 0.
void LogSlError(const char* func, const char* what, int result) {
    if (!LogLevel)
        return;
    const char* msg = "Unknown error code";
    unsigned int idx = static_cast<unsigned int>(result - 1);
    if (idx <= 0xf)
        msg = kSlErrorStrings[idx];
    al_print("(EE)", func, "%s: %s\n", what, msg);
}

// OpenSL object/interface vtable helpers. Offsets TERAMATI:
// object Realize +0x00, GetInterface +0x18, Destroy +0x30;
// engine CreateOutputMix +0x38, CreateAudioPlayer +0x10;
// bufferQueue Enqueue +0x00, RegisterCallback +0x18; play
// SetPlayState +0x00.
using SlRealizeFn = int (*)(void* self, unsigned int async);
using SlDestroyFn = void (*)(void* self);
using SlGetInterfaceFn = int (*)(void* self, const void* iid, void** out);

void** SlVTable(void* obj) { return *static_cast<void***>(obj); }

int SlRealize(void* obj) {
    return reinterpret_cast<SlRealizeFn>(SlVTable(obj)[0])(obj, 0);
}
void SlDestroy(void* obj) {
    reinterpret_cast<SlDestroyFn>(SlVTable(obj)[6])(obj);
}
int SlGetInterface(void* obj, const void* iid, void** out) {
    return reinterpret_cast<SlGetInterfaceFn>(SlVTable(obj)[3])(obj, iid, out);
}

// JNI vtable helpers. Indices TERAMATI from byte offsets / 8:
// JavaVM AttachCurrentThread 4, DetachCurrentThread 5;
// JNIEnv FindClass 6, PopLocalFrame 20, NewGlobalRef 21,
// DeleteGlobalRef 22, NewObject 28, GetMethodID 33,
// CallVoidMethod 91, CallIntMethod 79, GetStaticMethodID 113,
// CallStaticIntMethod 129, NewByteArray 176,
// GetByteArrayElements 222, ReleaseByteArrayElements 223,
// PushLocalFrame 19.
void** JniVTable(void* obj) { return *static_cast<void***>(obj); }

template <typename Fn>
Fn JniFn(void* obj, int index) {
    return reinterpret_cast<Fn>(JniVTable(obj)[index]);
}

// Repeated in audiotrack.c (TERAMATI, 3 sites): fetch/cache the VM
// and notify apportableOpenALFuncs+0x10 when present.
void* EnsureJavaVM() {
    if (javaVM)
        return javaVM;
    void* vm = GetJavaVM();
    javaVM = vm;
    if (apportableOpenALFuncs.onJavaVM)
        apportableOpenALFuncs.onJavaVM(vm);
    javaVM = vm;
    return vm;
}

void AttachCurrentThread(void* vm) {
    using Fn = int (*)(void* vm, void** penv, void* args);
    JniFn<Fn>(vm, 4)(vm, &env, nullptr);
}

int NumChannels(int fmtChans) {
    // TERAMATI jump tables in thread_function/opensl_start_playback.
    switch (fmtChans) {
    case DevFmtMono: return 1;
    case DevFmtStereo: return 2;
    case DevFmtQuad: return 4;
    case DevFmtX51: return 6;
    case DevFmtX61: return 7;
    case DevFmtX71: return 8;
    case DevFmtX51Side: return 6;
    default: return 0;
    }
}

int BytesPerSample(int fmtType) {
    // TERAMATI table at 0x7337a0.
    switch (fmtType) {
    case DevFmtByte:
    case DevFmtUByte: return 1;
    case DevFmtShort:
    case DevFmtUShort: return 2;
    case DevFmtInt:
    case DevFmtUInt:
    case DevFmtFloat: return 4;
    default: return 0;
    }
}

}  // namespace

extern "C" {

// ================= alConfigMob.c / alcConfig.c =================

int MOB_Local_ConfigValueStr(int key, const char** out) {
    const MobConfigEntry* e = FindMobEntry(key);
    if (!e)
        return 0;
    *out = e->value.str;
    return 1;
}

int ConfigValueStr(const char* block, const char* key, const char** out) {
    const char* value = GetConfigValue(block, key, "");
    if (!value[0])
        return 0;
    *out = value;
    return 1;
}

int MOB_Local_ConfigValueUInt(int key, unsigned int* out) {
    const MobConfigEntry* e = FindMobEntry(key);
    if (!e)
        return 0;
    *out = e->value.u;
    return 1;
}

int MOB_Local_ConfigValueInt(int key, int* out) {
    const MobConfigEntry* e = FindMobEntry(key);
    if (!e)
        return 0;
    *out = e->value.i;
    return 1;
}

void ReadALConfig() {
    cfgBlocks = static_cast<CfgBlock*>(std::calloc(1, sizeof(CfgBlock)));
    cfgBlocks[0].name = strdup("general");
    cfgCount = 1;

    if (std::FILE* f = std::fopen("/etc/openal/alsoft.conf", "r")) {
        LoadConfigFromFile(f);
        std::fclose(f);
    }
    const char* home = std::getenv("HOME");
    if (home && home[0]) {
        std::snprintf(buffer, 1024, "%s/.alsoftrc", home);
        if (std::FILE* f = std::fopen(buffer, "r")) {
            LoadConfigFromFile(f);
            std::fclose(f);
        }
    }
    const char* conf = std::getenv("ALSOFT_CONF");
    if (conf && conf[0]) {
        if (std::FILE* f = std::fopen(conf, "r")) {
            LoadConfigFromFile(f);
            std::fclose(f);
        }
    }
}

void LoadConfigFromFile(std::FILE* file) {
    CfgBlock* block = cfgBlocks;  // current block, starts at [0]
    while (std::fgets(buffer, 1024, file)) {
        char* ptr = buffer;
        while (std::isspace(static_cast<unsigned char>(*ptr)))
            ++ptr;
        if (*ptr == '\0' || *ptr == '#')
            continue;
        std::memmove(buffer, ptr, std::strlen(ptr) + 1);

        if (buffer[0] == '[') {
            // Find ']'; missing one is a bad line (TERAMATI).
            std::size_t i = 1;
            while (buffer[i] != ']' && buffer[i] != '\0')
                ++i;
            if (buffer[i] == '\0') {
                if (LogLevel)
                    al_print("(EE)", "LoadConfigFromFile",
                             "config parse error: bad line \"%s\"\n", buffer);
                continue;
            }
            buffer[i] = '\0';
            // Warn about non-comment junk after ']'.
            std::size_t j = i + 1;  // scan starts just past ']'
            while (buffer[j] && std::isspace(static_cast<unsigned char>(buffer[j])))
                ++j;
            if (buffer[j] && buffer[j] != '#' && LogLevel >= 2)
                al_print("(WW)", "LoadConfigFromFile",
                         "config warning: extra data after block: \"%s\"\n",
                         buffer + j);
            // Find or create the block (case-insensitive).
            CfgBlock* found = nullptr;
            for (unsigned int b = 0; b < cfgCount; ++b) {
                if (strcasecmp(cfgBlocks[b].name, buffer + 1) == 0) {
                    found = &cfgBlocks[b];
                    break;
                }
            }
            if (found) {
                if (LogLevel >= 3)
                    al_print("(II)", "LoadConfigFromFile",
                             "found block '%s'\n", found->name);
                block = found;
            } else {
                CfgBlock* grown = static_cast<CfgBlock*>(std::realloc(
                    cfgBlocks, sizeof(CfgBlock) * (cfgCount + 1)));
                if (!grown) {
                    if (LogLevel)
                        al_print("(EE)", "LoadConfigFromFile",
                                 "config parse error: error reallocating "
                                 "config blocks\n");
                    continue;
                }
                cfgBlocks = grown;
                block = &cfgBlocks[cfgCount++];
                block->name = strdup(buffer + 1);
                block->entries = nullptr;
                block->count = 0;
                if (LogLevel >= 3)
                    al_print("(II)", "LoadConfigFromFile",
                             "found new block '%s'\n", block->name);
            }
            continue;
        }

        // Option line: key ends at whitespace, '=' or '#'.
        std::size_t i = 0;
        while (buffer[i] && buffer[i] != '#' && buffer[i] != '=' &&
               !std::isspace(static_cast<unsigned char>(buffer[i])))
            ++i;
        if (i == 0 || buffer[i] == '#' || buffer[i] == '\0') {
            if (LogLevel)
                al_print("(EE)", "LoadConfigFromFile",
                         "config parse error: malformed option line: \"%s\"\n",
                         buffer);
            continue;
        }
        if (buffer[i] != '=') {
            buffer[i] = '\0';
            ++i;
            while (std::isspace(static_cast<unsigned char>(buffer[i])))
                ++i;
            if (buffer[i] != '=') {
                if (LogLevel)
                    al_print("(EE)", "LoadConfigFromFile",
                             "config parse error: option without a value: "
                             "\"%s\"\n",
                             buffer);
                continue;
            }
        }
        buffer[i] = '\0';
        char* value = buffer + i + 1;
        while (std::isspace(static_cast<unsigned char>(*value)))
            ++value;

        CfgEntry* entry = nullptr;
        for (unsigned int e = 0; e < block->count; ++e) {
            if (strcasecmp(block->entries[e].key, buffer) == 0) {
                entry = &block->entries[e];
                break;
            }
        }
        if (!entry) {
            CfgEntry* grown = static_cast<CfgEntry*>(std::realloc(
                block->entries, sizeof(CfgEntry) * (block->count + 1)));
            if (!grown) {
                if (LogLevel)
                    al_print("(EE)", "LoadConfigFromFile",
                             "config parse error: error reallocating "
                             "config entries\n");
                continue;
            }
            block->entries = grown;
            entry = &block->entries[block->count++];
            entry->key = strdup(buffer);
            entry->value = nullptr;
        }

        std::memmove(buffer, value, std::strlen(value) + 1);
        // Trim at '#'/newline, then trailing whitespace (TERAMATI
        // terminator set {\0, \n, #}).
        std::size_t len = 0;
        while (buffer[len] && buffer[len] != '\n' && buffer[len] != '#')
            ++len;
        while (len > 0 &&
               std::isspace(static_cast<unsigned char>(buffer[len - 1])))
            --len;
        buffer[len] = '\0';

        std::free(entry->value);
        entry->value = strdup(buffer);
        if (LogLevel > 2)
            al_print("(II)", "LoadConfigFromFile", "found '%s' = '%s'\n",
                     entry->key, entry->value);
    }
}

void FreeALConfig() {
    for (unsigned int b = 0; b < cfgCount; ++b) {
        for (unsigned int e = 0; e < cfgBlocks[b].count; ++e) {
            std::free(cfgBlocks[b].entries[e].key);
            std::free(cfgBlocks[b].entries[e].value);
        }
        std::free(cfgBlocks[b].entries);
        std::free(cfgBlocks[b].name);
    }
    std::free(cfgBlocks);
    cfgBlocks = nullptr;
    cfgCount = 0;
}

const char* GetConfigValue(const char* block, const char* key,
                           const char* def) {
    if (!key)
        return def;
    if (!block)
        block = "general";
    for (unsigned int b = 0; b < cfgCount; ++b) {
        if (strcasecmp(cfgBlocks[b].name, block) != 0)
            continue;
        for (unsigned int e = 0; e < cfgBlocks[b].count; ++e) {
            if (strcasecmp(cfgBlocks[b].entries[e].key, key) != 0)
                continue;
            const char* value = cfgBlocks[b].entries[e].value;
            if (LogLevel >= 3)
                al_print("(II)", "GetConfigValue",
                         "Found %s:%s = \"%s\"\n", block, key, value);
            // Empty value falls back to the default (TERAMATI).
            return value[0] ? value : def;
        }
    }
    if (LogLevel >= 3)
        al_print("(II)", "GetConfigValue", "Key %s:%s not found\n", block,
                 key);
    return def;
}

int ConfigValueExists(const char* block, const char* key) {
    return GetConfigValue(block, key, "")[0] != '\0';
}

int ConfigValueInt(const char* block, const char* key, int* out) {
    const char* value = GetConfigValue(block, key, "");
    if (!value[0])
        return 0;
    *out = static_cast<int>(std::strtol(value, nullptr, 0));
    return 1;
}

int ConfigValueUInt(const char* block, const char* key, unsigned int* out) {
    const char* value = GetConfigValue(block, key, "");
    if (!value[0])
        return 0;
    *out = static_cast<unsigned int>(std::strtoul(value, nullptr, 0));
    return 1;
}

int ConfigValueFloat(const char* block, const char* key, float* out) {
    const char* value = GetConfigValue(block, key, "");
    if (!value[0])
        return 0;
    *out = std::strtof(value, nullptr);
    return 1;
}

int GetConfigValueBool(const char* block, const char* key, int def) {
    const char* value = GetConfigValue(block, key, "");
    if (!value[0])
        return def != 0;
    if (strcasecmp(value, "true") == 0 || strcasecmp(value, "yes") == 0 ||
        strcasecmp(value, "on") == 0)
        return 1;
    return std::atoi(value) != 0;
}

// ================= alListener.c =================
// Param enums TERAMATI: AL_POSITION 0x1004, AL_VELOCITY 0x1006,
// AL_ORIENTATION 0x100f, AL_GAIN 0x100a, AL_METERS_PER_UNIT 0x20004.
// Errors: AL_INVALID_ENUM 0xa002, AL_INVALID_VALUE 0xa003.

void alListenerf(ALenum param, ALfloat value) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (param == 0x20004) {  // AL_METERS_PER_UNIT
        if (value < 0.0f || IsInfF(value))
            SetALError(context, 0xa003);
        else {
            context->Listener->MetersPerUnit = value;
            context->UpdateSources = 1;
        }
    } else if (param == 0x100a) {  // AL_GAIN
        if (value < 0.0f || IsInfF(value))
            SetALError(context, 0xa003);
        else {
            context->Listener->Gain = value;
            context->UpdateSources = 1;
        }
    } else {
        SetALError(context, 0xa002);
    }
    ALCcontext_DecRef(context);
}

void alListener3f(ALenum param, ALfloat v1, ALfloat v2, ALfloat v3) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    volatile ALfloat* dest = nullptr;
    if (param == 0x1006)       // AL_VELOCITY
        dest = context->Listener->Velocity;
    else if (param == 0x1004)  // AL_POSITION
        dest = context->Listener->Position;
    if (!dest) {
        SetALError(context, 0xa002);
    } else if (IsInfF(v1) || IsInfF(v2) || IsInfF(v3)) {
        SetALError(context, 0xa003);
    } else {
        LockDevice(context);
        dest[0] = v1;
        dest[1] = v2;
        dest[2] = v3;
        context->UpdateSources = 1;
        UnlockDevice(context);
    }
    ALCcontext_DecRef(context);
}

void alListenerfv(ALenum param, const ALfloat* values) {
    if (values) {
        if (param == 0x1004 || param == 0x1006) {
            alListener3f(param, values[0], values[1], values[2]);
            return;
        }
        if (param == 0x20004 || param == 0x100a) {
            alListenerf(param, values[0]);
            return;
        }
    }
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (!values) {
        SetALError(context, 0xa003);
    } else if (param != 0x100f) {  // AL_ORIENTATION
        SetALError(context, 0xa002);
    } else if (IsInfF(values[0]) || IsInfF(values[1]) || IsInfF(values[2]) ||
               IsInfF(values[3]) || IsInfF(values[4]) || IsInfF(values[5])) {
        SetALError(context, 0xa003);
    } else {
        LockDevice(context);
        for (int i = 0; i < 3; ++i)
            context->Listener->Forward[i] = values[i];
        for (int i = 0; i < 3; ++i)
            context->Listener->Up[i] = values[3 + i];
        context->UpdateSources = 1;
        UnlockDevice(context);
    }
    ALCcontext_DecRef(context);
}

void alListeneri(ALenum /*param*/, ALint /*value*/) {
    // No integer listener params exist (TERAMATI: always invalid enum).
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    SetALError(context, 0xa002);
    ALCcontext_DecRef(context);
}

void alListener3i(ALenum param, ALint v1, ALint v2, ALint v3) {
    // (param | 2) == AL_VELOCITY covers POSITION and VELOCITY.
    if ((param | 2) == 0x1006) {
        alListener3f(param, static_cast<ALfloat>(v1),
                     static_cast<ALfloat>(v2), static_cast<ALfloat>(v3));
        return;
    }
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    SetALError(context, 0xa002);
    ALCcontext_DecRef(context);
}

void alListeneriv(ALenum param, const ALint* values) {
    if (values && (param == 0x1004 || param == 0x1006)) {
        alListener3f(param, static_cast<ALfloat>(values[0]),
                     static_cast<ALfloat>(values[1]),
                     static_cast<ALfloat>(values[2]));
        return;
    }
    if (values && param == 0x100f) {
        ALfloat fvalues[6];
        for (int i = 0; i < 6; ++i)
            fvalues[i] = static_cast<ALfloat>(values[i]);
        alListenerfv(param, fvalues);
        return;
    }
    // Note: AL_GAIN/AL_METERS_PER_UNIT are NOT accepted here
    // (TERAMATI), unlike alListenerfv.
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    SetALError(context, values ? 0xa002 : 0xa003);
    ALCcontext_DecRef(context);
}

void alGetListenerf(ALenum param, ALfloat* value) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (!value)
        SetALError(context, 0xa003);
    else if (param == 0x20004)
        *value = context->Listener->MetersPerUnit;
    else if (param == 0x100a)
        *value = context->Listener->Gain;
    else
        SetALError(context, 0xa002);
    ALCcontext_DecRef(context);
}

void alGetListener3f(ALenum param, ALfloat* v1, ALfloat* v2, ALfloat* v3) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (!v1 || !v2 || !v3) {
        SetALError(context, 0xa003);
    } else if (param == 0x1006 || param == 0x1004) {
        const volatile ALfloat* src = (param == 0x1006)
                                          ? context->Listener->Velocity
                                          : context->Listener->Position;
        LockDevice(context);
        *v1 = src[0];
        *v2 = src[1];
        *v3 = src[2];
        UnlockDevice(context);
    } else {
        SetALError(context, 0xa002);
    }
    ALCcontext_DecRef(context);
}

void alGetListenerfv(ALenum param, ALfloat* values) {
    if (param == 0x1004 || param == 0x1006) {
        // TERAMATI: tail-call with values, values+1, values+2 even
        // when values is NULL (GetListener3f then errors on NULL).
        alGetListener3f(param, values, values + 1, values + 2);
        return;
    }
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (!values) {
        SetALError(context, 0xa003);
    } else if (param == 0x20004) {
        values[0] = context->Listener->MetersPerUnit;
    } else if (param == 0x100a) {
        values[0] = context->Listener->Gain;
    } else if (param == 0x100f) {
        LockDevice(context);
        for (int i = 0; i < 3; ++i)
            values[i] = context->Listener->Forward[i];
        for (int i = 0; i < 3; ++i)
            values[3 + i] = context->Listener->Up[i];
        UnlockDevice(context);
    } else {
        SetALError(context, 0xa002);
    }
    ALCcontext_DecRef(context);
}

void alGetListeneri(ALenum /*param*/, ALint* value) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    SetALError(context, value ? 0xa002 : 0xa003);
    ALCcontext_DecRef(context);
}

void alGetListener3i(ALenum param, ALint* v1, ALint* v2, ALint* v3) {
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (!v1 || !v2 || !v3) {
        SetALError(context, 0xa003);
    } else if (param == 0x1006 || param == 0x1004) {
        const volatile ALfloat* src = (param == 0x1006)
                                          ? context->Listener->Velocity
                                          : context->Listener->Position;
        LockDevice(context);
        *v1 = static_cast<ALint>(src[0]);  // fcvtzs truncation
        *v2 = static_cast<ALint>(src[1]);
        *v3 = static_cast<ALint>(src[2]);
        UnlockDevice(context);
    } else {
        SetALError(context, 0xa002);
    }
    ALCcontext_DecRef(context);
}

void alGetListeneriv(ALenum param, ALint* values) {
    if ((param | 2) == 0x1006) {
        alGetListener3i(param, values, values + 1, values + 2);
        return;
    }
    ALCcontext* context = GetContextRef();
    if (!context)
        return;
    if (!values) {
        SetALError(context, 0xa003);
    } else if (param == 0x100f) {
        LockDevice(context);
        for (int i = 0; i < 3; ++i)
            values[i] = static_cast<ALint>(context->Listener->Forward[i]);
        for (int i = 0; i < 3; ++i)
            values[3 + i] = static_cast<ALint>(context->Listener->Up[i]);
        UnlockDevice(context);
    } else {
        SetALError(context, 0xa002);
    }
    ALCcontext_DecRef(context);
}

// ================= alConfigMob.c (continued) =================

void alSetConfigMOB(MobConfigEntry* config) {
    g_mob_configGlobals = config;
}

void MOB_ReadALConfig() {}   // TERAMATI: bare ret
void MOB_FreeALConfig() {}   // TERAMATI: bare ret

int MOB_ConfigGetEnumByName(const char* block, const char* key) {
    if (!block)
        block = "root";
    // 30 pairs in g_ex_configPairs (TERAMATI loop bound 0x1d);
    // strcmp, so case-sensitive, unlike alcConfig.
    for (int i = 0; i < 30; ++i) {
        if (std::strcmp(g_ex_configPairs[i][0], block) == 0 &&
            std::strcmp(g_ex_configPairs[i][1], key) == 0)
            return i + 1;
    }
    return -1;
}

int MOB_ConfigValueStr_KeyStr(const char* block, const char* key,
                              const char** out) {
    if (!block)
        block = "root";
    for (int i = 0; i < 30; ++i) {
        if (std::strcmp(g_ex_configPairs[i][0], block) != 0 ||
            std::strcmp(g_ex_configPairs[i][1], key) != 0)
            continue;
        // QUIRK (TERAMATI): looks up the raw 0-based index i in the
        // MOB table, while MOB_ConfigGetEnumByName returns i+1.
        // Index 0 can therefore never match (key 0 is terminator).
        const MobConfigEntry* e = FindMobEntry(i);
        if (!e)
            return 0;
        *out = e->value.str;
        return 1;
    }
    return 0;
}

int MOB_Local_FindConfigValue(int key, void** out) {
    const MobConfigEntry* e = FindMobEntry(key);
    if (!e)
        return 0;
    *out = e->value.ptr;
    return 1;
}

int MOB_Local_ConfigValueExists(int key) {
    return FindMobEntry(key) != nullptr;
}

const char* MOB_Local_GetConfigValue(int key, const char* def) {
    const MobConfigEntry* e = FindMobEntry(key);
    return e ? e->value.str : def;
}

int MOB_Local_GetConfigValueBool(int key, int def) {
    const MobConfigEntry* e = FindMobEntry(key);
    return e ? (e->value.i != 0) : def;
}

int MOB_Local_ConfigValueFloat(int key, float* out) {
    const MobConfigEntry* e = FindMobEntry(key);
    if (!e)
        return 0;
    *out = e->value.f;
    return 1;
}

// ================= audiotrack.c / opensl.c registration =================
// Function tables TERAMATI from .data.rel.ro relocations: playback
// five, capture six NULL, then the three Default helpers.

}  // extern "C" (tables have C++ linkage)

BackendFuncs android_funcs = {
    android_open_playback, android_close_playback, android_reset_playback,
    android_start_playback, android_stop_playback,
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
    ALCdevice_LockDefault, ALCdevice_UnlockDefault,
    reinterpret_cast<void*>(ALCdevice_GetLatencyDefault),
};

BackendFuncs opensl_funcs = {
    opensl_open_playback, opensl_close_playback, opensl_reset_playback,
    opensl_start_playback, opensl_stop_playback,
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
    ALCdevice_LockDefault, ALCdevice_UnlockDefault,
    reinterpret_cast<void*>(ALCdevice_GetLatencyDefault),
};

extern "C" {

ALCboolean alc_audiotrack_init(BackendFuncs* funcs) {
    std::memcpy(funcs, &android_funcs, sizeof(BackendFuncs));
    return 1;
}

void alc_audiotrack_deinit() {
    void* vm = EnsureJavaVM();
    // env->DeleteGlobalRef(cAudioTrack); vm->DetachCurrentThread()
    using DeleteGlobalRefFn = void (*)(void* env, void* obj);
    JniFn<DeleteGlobalRefFn>(env, 22)(env, cAudioTrack);
    using DetachFn = int (*)(void* vm);
    JniFn<DetachFn>(vm, 5)(vm);
    cAudioTrack = nullptr;
}

void alc_audiotrack_probe(int /*type*/) {}  // TERAMATI: bare ret

ALCboolean alc_opensl_init(BackendFuncs* funcs) {
    std::memcpy(funcs, &opensl_funcs, sizeof(BackendFuncs));
    return 1;
}

void alc_opensl_deinit() {}  // TERAMATI: bare ret

void alc_opensl_probe(int type) {
    if (type != 0)
        return;
    // AppendList inlined (TERAMATI): append "OpenSL" plus the
    // terminating empty string to alcAllDevicesList.
    char* grown = static_cast<char*>(
        std::realloc(alcAllDevicesList, alcAllDevicesListSize + 8));
    if (!grown) {
        if (LogLevel)
            al_print("(EE)", "AppendList",
                     "Realloc failed to add %s!\n", opensl_device);
        return;
    }
    std::memcpy(grown + alcAllDevicesListSize, opensl_device, 7);
    alcAllDevicesList = grown;
    alcAllDevicesListSize += 7;
    alcAllDevicesList[alcAllDevicesListSize] = '\0';
}

// ================= audiotrack.c playback =================

ALCenum android_open_playback(ALCdevice* device, const char* name) {
    void* vm = EnsureJavaVM();
    AttachCurrentThread(vm);

    if (!cAudioTrack) {
        using FindClassFn = void* (*)(void* env, const char* name);
        void* cls = JniFn<FindClassFn>(env, 6)(env,
                                               "android/media/AudioTrack");
        cAudioTrack = cls;
        if (!cls) {
            if (LogLevel)
                al_print("(EE)", "android_open_playback",
                         "android.media.AudioTrack class is not found. "
                         "Are you running at least 1.5 version?");
            return 0xa004;  // ALC_INVALID_DEVICE
        }
        using NewGlobalRefFn = void* (*)(void* env, void* obj);
        cAudioTrack = JniFn<NewGlobalRefFn>(env, 21)(env, cls);
        using GetMethodIDFn = void* (*)(void* env, void* cls,
                                        const char* name, const char* sig);
        using GetStaticMethodIDFn = GetMethodIDFn;
        mAudioTrack = JniFn<GetMethodIDFn>(env, 33)(env, cAudioTrack,
                                                    "<init>", "(IIIIII)V");
        mGetMinBufferSize = JniFn<GetStaticMethodIDFn>(env, 113)(
            env, cAudioTrack, "getMinBufferSize", "(III)I");
        mPlay = JniFn<GetMethodIDFn>(env, 33)(env, cAudioTrack, "play",
                                              "()V");
        mPause = JniFn<GetMethodIDFn>(env, 33)(env, cAudioTrack, "pause",
                                               "()V");
        mStop = JniFn<GetMethodIDFn>(env, 33)(env, cAudioTrack, "stop",
                                              "()V");
        mRelease = JniFn<GetMethodIDFn>(env, 33)(env, cAudioTrack, "release",
                                                 "()V");
        mWrite = JniFn<GetMethodIDFn>(env, 33)(env, cAudioTrack, "write",
                                               "([BII)I");
    }

    if (!name)
        name = android_device;
    else if (std::strcmp(name, android_device) != 0)
        return 0xa004;

    AndroidExtra* extra =
        static_cast<AndroidExtra*>(std::calloc(1, sizeof(AndroidExtra)));
    device->DeviceName = strdup(name);
    device->ExtraData = extra;
    device->FmtChans = DevFmtStereo;
    device->FmtType = DevFmtShort;
    return 0;
}

void android_close_playback(ALCdevice* device) {
    if (device->ExtraData) {
        std::free(device->ExtraData);
        device->ExtraData = nullptr;
    }
}

ALCboolean android_reset_playback(ALCdevice* device) {
    // TERAMATI: any non-mono format collapses to stereo, mono and
    // unknown values collapse to mono. ChannelOffsets index order
    // INFERENSI: FL, FR, FC, LFE, BL, BR, SL, SR, BC.
    int chans = device->FmtChans;
    bool stereo = (chans >= DevFmtStereo && chans <= DevFmtX71 &&
                   chans != 0x1502) ||
                  chans == DevFmtX51Side;
    for (int i = 0; i < 9; ++i)
        device->ChannelOffsets[i] = static_cast<ALuint>(-1);
    if (stereo) {
        device->FmtChans = DevFmtStereo;
        device->ChannelOffsets[0] = 0;
        device->ChannelOffsets[1] = 1;
    } else {
        device->FmtChans = DevFmtMono;
        device->ChannelOffsets[2] = 0;
    }
    return 1;
}

ALCboolean android_start_playback(ALCdevice* device) {
    AndroidExtra* extra = static_cast<AndroidExtra*>(device->ExtraData);
    extra->running = 1;
    pthread_create(&extra->thread, nullptr, thread_function, device);
    return 1;  // pthread_create result ignored (TERAMATI)
}

void android_stop_playback(ALCdevice* device) {
    AndroidExtra* extra = static_cast<AndroidExtra*>(device->ExtraData);
    if (extra->running) {
        extra->running = 0;
        pthread_join(extra->thread, nullptr);
    }
}

void* thread_function(void* arg) {
    ALCdevice* device = static_cast<ALCdevice*>(arg);
    AndroidExtra* extra = static_cast<AndroidExtra*>(device->ExtraData);
    void* vm = EnsureJavaVM();
    AttachCurrentThread(vm);

    using PushLocalFrameFn = int (*)(void* env, int capacity);
    JniFn<PushLocalFrameFn>(env, 19)(env, 2);

    // Android channel config: mono=2, everything else stereo=3.
    int channelConfig = (device->FmtChans == DevFmtMono) ? 2 : 3;
    // Android encoding table at 0x733780 (TERAMATI): 8-bit formats
    // map to 3 (PCM_8BIT), the rest to 2 (PCM_16BIT).
    int encoding = 2;
    if (device->FmtType == DevFmtByte || device->FmtType == DevFmtUByte)
        encoding = 3;

    using CallStaticIntFn = int (*)(void* env, void* cls, void* method,
                                    int a, int b, int c);
    int minBuffer = JniFn<CallStaticIntFn>(env, 129)(
        env, cAudioTrack, mGetMinBufferSize,
        static_cast<int>(device->Frequency), channelConfig, encoding);
    unsigned int bufferSize = static_cast<unsigned int>(minBuffer) /
                              device->NumUpdates;

    using NewObjectFn = void* (*)(void* env, void* cls, void* method,
                                  int streamType, int sampleRate,
                                  int channelConfig, int encoding,
                                  int bufferSize, int mode);
    void* track = JniFn<NewObjectFn>(env, 28)(
        env, cAudioTrack, mAudioTrack, 3 /*STREAM_MUSIC*/,
        static_cast<int>(device->Frequency), channelConfig, encoding,
        static_cast<int>(device->NumUpdates * bufferSize),
        1 /*MODE_STREAM*/);

    // TERAMATI disasm orig 0x31a5e4: CallVoidMethod dipanggil
    // (env,track,cAudioTrack,mPlay) -- class menempati slot
    // methodID dan method asli jadi vararg pertama. Quirk
    // yang sama pada pause/stop/release/write di bawah;
    // pertahankan persis, jangan "diperbaiki".
    using CallVoidFn = void (*)(void* env, void* obj, void* cls,
                                void* method);
    JniFn<CallVoidFn>(env, 91)(env, track, cAudioTrack, mPlay);
    audioTrackPlaying = 1;

    using NewByteArrayFn = void* (*)(void* env, int length);
    void* array = JniFn<NewByteArrayFn>(env, 176)(
        env, static_cast<int>(bufferSize));

    unsigned int frames = bufferSize /
                          static_cast<unsigned int>(
                              BytesPerSample(device->FmtType) *
                              NumChannels(device->FmtChans));

    while (extra->running) {
        if (IsAndroidPaused) {
            if (audioTrackPlaying) {
                JniFn<CallVoidFn>(env, 91)(env, track,
                                           cAudioTrack, mPause);
                audioTrackPlaying = 0;
            }
            usleep(5000);
            continue;
        }
        if (!audioTrackPlaying) {
            JniFn<CallVoidFn>(env, 91)(env, track, cAudioTrack,
                                       mPlay);
            audioTrackPlaying = 1;
        }
        using GetElementsFn = void* (*)(void* env, void* array,
                                        unsigned char* isCopy);
        void* data = JniFn<GetElementsFn>(env, 222)(env, array, nullptr);
        if (!data) {
            if (LogLevel)
                al_print("(EE)", "thread_function",
                         "Failed to get pointer to array bytes");
            continue;
        }
        aluMixData(device, data, frames);
        using ReleaseElementsFn = void (*)(void* env, void* array,
                                           void* data, int mode);
        JniFn<ReleaseElementsFn>(env, 223)(env, array, data, 0);
        using CallIntFn = int (*)(void* env, void* obj, void* cls,
                                  void* method, void* array,
                                  int offset, int size);
        JniFn<CallIntFn>(env, 79)(env, track, cAudioTrack, mWrite,
                                  array, 0,
                                  static_cast<int>(bufferSize));
    }

    JniFn<CallVoidFn>(env, 91)(env, track, cAudioTrack, mStop);
    JniFn<CallVoidFn>(env, 91)(env, track, cAudioTrack, mRelease);
    audioTrackPlaying = 0;
    using PopLocalFrameFn = void* (*)(void* env, void* result);
    JniFn<PopLocalFrameFn>(env, 20)(env, nullptr);
    using DetachFn = int (*)(void* vm);
    JniFn<DetachFn>(vm, 5)(vm);
    return nullptr;
}

// ================= opensl.c playback =================

ALCenum opensl_open_playback(ALCdevice* device, const char* name) {
    if (!name)
        name = opensl_device;
    else if (std::strcmp(name, opensl_device) != 0)
        return 0xa004;

    OpenSLExtra* extra =
        static_cast<OpenSLExtra*>(std::calloc(1, sizeof(OpenSLExtra)));
    if (!extra)
        return 0xa005;  // ALC_OUT_OF_MEMORY

    int result = slCreateEngine(&extra->engineObject, 0, nullptr, 0,
                                nullptr, nullptr);
    if (result != 0)
        LogSlError("opensl_open_playback", "slCreateEngine", result);
    if (result == 0) {
        result = SlRealize(extra->engineObject);
        if (result != 0)
            LogSlError("opensl_open_playback", "engine->Realize", result);
    }
    if (result == 0) {
        result = SlGetInterface(extra->engineObject, SL_IID_ENGINE,
                                &extra->engineItf);
        if (result != 0)
            LogSlError("opensl_open_playback", "engine->GetInterface",
                       result);
    }
    if (result == 0) {
        using CreateOutputMixFn = int (*)(void* engine, void** mix,
                                          unsigned int numInterfaces,
                                          const void* ids,
                                          const unsigned char* required);
        result = reinterpret_cast<CreateOutputMixFn>(
            SlVTable(extra->engineItf)[7])(extra->engineItf,
                                           &extra->outputMix, 0, nullptr,
                                           nullptr);
        if (result != 0)
            LogSlError("opensl_open_playback", "engine->CreateOutputMix",
                       result);
    }
    if (result == 0) {
        result = SlRealize(extra->outputMix);
        if (result != 0)
            LogSlError("opensl_open_playback", "outputMix->Realize", result);
    }
    if (result != 0) {
        if (extra->outputMix)
            SlDestroy(extra->outputMix);
        if (extra->engineObject)
            SlDestroy(extra->engineObject);
        std::free(extra);
        return 0xa004;
    }

    device->DeviceName = strdup(name);
    device->ExtraData = extra;
    return 0;
}

void opensl_close_playback(ALCdevice* device) {
    OpenSLExtra* extra = static_cast<OpenSLExtra*>(device->ExtraData);
    if (extra->playerObject)
        SlDestroy(extra->playerObject);
    extra->playerObject = nullptr;
    SlDestroy(extra->outputMix);
    extra->outputMix = nullptr;
    SlDestroy(extra->engineObject);
    std::free(extra);
    device->ExtraData = nullptr;
}

ALCboolean opensl_reset_playback(ALCdevice* device) {
    OpenSLExtra* extra = static_cast<OpenSLExtra*>(device->ExtraData);
    device->FmtChans = DevFmtStereo;
    device->FmtType = DevFmtShort;
    for (int i = 0; i < 9; ++i)
        device->ChannelOffsets[i] = static_cast<ALuint>(-1);
    device->ChannelOffsets[0] = 0;
    device->ChannelOffsets[1] = 1;

    // Rescale UpdateSize to 44100 Hz, then split over 2 updates
    // (TERAMATI arithmetic, unsigned).
    unsigned int scaled = static_cast<unsigned int>(
        (static_cast<std::uint64_t>(device->UpdateSize) * 44100u) /
        device->Frequency);
    device->UpdateSize = (device->NumUpdates * scaled) >> 1;
    device->NumUpdates = 2;
    device->Frequency = 44100;

    if (extra->playerObject)
        SlDestroy(extra->playerObject);
    extra->playerObject = nullptr;

    // SLDataLocator_AndroidSimpleBufferQueue / SLDataFormat_PCM /
    // SLDataLocator_OutputMix constants TERAMATI from stack setup.
    struct {
        unsigned int locatorType;
        unsigned int numBuffers;
    } bufferQueueLocator = {0x800007bd, 2};
    struct {
        unsigned int formatType;
        unsigned int numChannels;
        unsigned int samplesPerSec;
        unsigned int bitsPerSample;
        unsigned int containerSize;
        unsigned int channelMask;
        unsigned int endianness;
    } pcmFormat = {2, 2, 44100000, 16, 16, 3, 2};
    struct {
        void* pLocator;
        void* pFormat;
    } source = {&bufferQueueLocator, &pcmFormat};
    struct {
        unsigned int locatorType;
        void* outputMix;
    } outputMixLocator = {4, extra->outputMix};
    struct {
        void* pLocator;
        void* pFormat;
    } sink = {&outputMixLocator, nullptr};

    const void* ids[1] = {SL_IID_ANDROIDSIMPLEBUFFERQUEUE};
    unsigned char required[1] = {1};
    using CreateAudioPlayerFn = int (*)(void* engine, void** player,
                                        void* source, void* sink,
                                        unsigned int numInterfaces,
                                        const void* ids,
                                        const unsigned char* required);
    int result = reinterpret_cast<CreateAudioPlayerFn>(
        SlVTable(extra->engineItf)[2])(extra->engineItf,
                                       &extra->playerObject, &source, &sink,
                                       1, ids, required);
    if (result != 0)
        LogSlError("opensl_reset_playback", "engine->CreateAudioPlayer",
                   result);
    if (result == 0) {
        result = SlRealize(extra->playerObject);
        if (result != 0)
            LogSlError("opensl_reset_playback", "bufferQueue->Realize",
                       result);
    }
    if (result != 0) {
        if (extra->playerObject)
            SlDestroy(extra->playerObject);
        extra->playerObject = nullptr;
        return 0;
    }
    return 1;
}

ALCboolean opensl_start_playback(ALCdevice* device) {
    OpenSLExtra* extra = static_cast<OpenSLExtra*>(device->ExtraData);
    void* bufferQueue = nullptr;
    int result = SlGetInterface(extra->playerObject, SL_IID_BUFFERQUEUE,
                                &bufferQueue);
    if (result != 0)
        LogSlError("opensl_start_playback", "bufferQueue->GetInterface",
                   result);

    if (result == 0) {
        using RegisterCallbackFn = int (*)(void* bq,
                                           void (*callback)(void*, void*),
                                           void* context);
        result = reinterpret_cast<RegisterCallbackFn>(
            SlVTable(bufferQueue)[3])(bufferQueue, opensl_callback, device);
        if (result != 0)
            LogSlError("opensl_start_playback",
                       "bufferQueue->RegisterCallback", result);
    }
    if (result == 0) {
        extra->frameSize = static_cast<unsigned int>(
            BytesPerSample(device->FmtType) * NumChannels(device->FmtChans));
        extra->bufferSize = device->UpdateSize * extra->frameSize;
        extra->buffer = std::calloc(1, extra->bufferSize);
        if (!extra->buffer) {
            if (LogLevel)
                al_print("(EE)", "opensl_start_playback", "%s: %s\n",
                         "calloc", "Memory failure");
            result = 3;
        }
    }
    // Enqueue the same buffer NumUpdates times (TERAMATI).
    for (unsigned int i = 0; i < device->NumUpdates; ++i) {
        if (result != 0)
            break;
        using EnqueueFn = int (*)(void* bq, const void* data,
                                  unsigned int size);
        result = reinterpret_cast<EnqueueFn>(SlVTable(bufferQueue)[0])(
            bufferQueue, extra->buffer, extra->bufferSize);
        if (result != 0)
            LogSlError("opensl_start_playback", "bufferQueue->Enqueue",
                       result);
    }
    if (result == 0) {
        void* play = nullptr;
        result = SlGetInterface(extra->playerObject, SL_IID_PLAY, &play);
        if (result != 0)
            LogSlError("opensl_start_playback", "bufferQueue->GetInterface",
                       result);
        if (result == 0) {
            using SetPlayStateFn = int (*)(void* play, unsigned int state);
            result = reinterpret_cast<SetPlayStateFn>(SlVTable(play)[0])(
                play, 3 /*SL_PLAYSTATE_PLAYING*/);
            if (result != 0)
                LogSlError("opensl_start_playback", "player->SetPlayState",
                           result);
        }
    }
    if (result != 0) {
        if (extra->playerObject)
            SlDestroy(extra->playerObject);
        extra->playerObject = nullptr;
        std::free(extra->buffer);
        extra->buffer = nullptr;
        extra->bufferSize = 0;
        return 0;
    }
    return 1;
}

void opensl_stop_playback(ALCdevice* device) {
    OpenSLExtra* extra = static_cast<OpenSLExtra*>(device->ExtraData);
    std::free(extra->buffer);
    extra->buffer = nullptr;
    extra->bufferSize = 0;
}

void opensl_callback(void* bufferQueue, void* context) {
    ALCdevice* device = static_cast<ALCdevice*>(context);
    OpenSLExtra* extra = static_cast<OpenSLExtra*>(device->ExtraData);
    aluMixData(device, extra->buffer, extra->bufferSize / extra->frameSize);
    using EnqueueFn = int (*)(void* bq, const void* data, unsigned int size);
    int result = reinterpret_cast<EnqueueFn>(SlVTable(bufferQueue)[0])(
        bufferQueue, extra->buffer, extra->bufferSize);
    if (result != 0)
        LogSlError("opensl_callback", "bq->Enqueue", result);
}

}  // extern "C"
