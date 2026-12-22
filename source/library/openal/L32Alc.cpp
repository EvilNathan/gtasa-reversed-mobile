// L32_openal ALc.c — lihat header untuk label bukti.
// Shortcut berkomentar: log al_print disederhanakan (level gate sama: -- >=4,
// II >=3, WW >=2, EE >=1 TERAMATI); assert helpers.c -> abort via assert().
#include "L32Alc.h"
#include <cassert>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <strings.h>
#include <csignal>
#include <sched.h>
#include <fenv.h>

extern "C" {
ALCdevice *volatile DeviceList = nullptr;
ALCcontext *volatile GlobalContext = nullptr;
pthread_key_t LocalContext = 0;
pthread_mutex_t ListLock = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP;
volatile ALCenum LastNullDeviceError = ALC_NO_ERROR;
ALCchar *alcAllDevicesList = nullptr;
ALCchar *alcCaptureDeviceList = nullptr;
std::size_t alcAllDevicesListSize = 0; // 8 byte TERAMATI orig 0x8b40c8
std::size_t alcCaptureDeviceListSize = 0; // 8 byte TERAMATI orig 0x8b40d8
ALCchar *alcDefaultAllDevicesSpecifier = nullptr;
ALCchar *alcCaptureDefaultDeviceSpecifier = nullptr;
pthread_once_t alc_config_once = PTHREAD_ONCE_INIT;
alignas(16) unsigned char DefaultEffect[0xe0] = {}; // 0x8b4108 .bss
// Batch66: definisi tunggal LoadedHrtfs 0x8b4640.
// Sebelumnya tak terdefinisi di source (stub build lokal)
// sementara L37 gHrtfList anon-namespace adalah list yang
// sama di orig; fixture men-seed gHrtfList sehingga rev
// alc_deinit tak pernah free node LoadedHrtfs (batch65
// @14 free thunk vs orig free node+0x10). L37 kini alias
// ke simbol ini.
void *LoadedHrtfs = nullptr;
}

namespace {
// CRITICAL_SECTION helpers (helpers.c inlined di mana-mana, TERAMATI)
void EnterCS(pthread_mutex_t *m) { int ret = pthread_mutex_lock(m); assert(ret == 0); (void)ret; }
void LeaveCS(pthread_mutex_t *m) { int ret = pthread_mutex_unlock(m); assert(ret == 0); (void)ret; }
void LockLists() { EnterCS(&ListLock); }

// Byte TrapAlcError orig 0x8b4648 (TrapALError 0x8b45fd);
// alc_initconfig penulisnya (ALSOFT_TRAP_ALC_ERROR /
// ALSOFT_TRAP_ERROR), helper error ALC pembacanya.
unsigned char TrapAlcError = 0;

// SetError inlined ALC: TrapAlcError -> raise(5) dulu, lalu
// LastError/LastNullDeviceError. Batch57: helper ini dulu
// membaca TrapALError (byte AL 0x8b45fd). TERAMATI disasm
// alcOpenDevice 0x2fd860-0x2fd89c: OpenPlayback gagal ->
// mutex destroy + free device, load byte 0x8b4648, raise(5)
// bila nonzero, baru simpan LastNullDeviceError. Batch56
// alcOpenDevice kind2 (ALSOFT_TRAP_ALC_ERROR=true dari
// initconfig kind1 bertahan): orig raise(5)=0 @8 vs rev
// langsung open berikutnya tanpa raise.
void SetDeviceError(ALCdevice *dev, ALCenum err) {
    if (TrapAlcError) raise(5);
    if (dev) dev->LastError = err; else LastNullDeviceError = err;
}
void SetNullError(ALCenum err) { // error konteks: selalu LastNullDeviceError TERAMATI
    if (TrapAlcError) raise(5);
    LastNullDeviceError = err;
}

// VerifyDevice inlined: cari di DeviceList di bawah ListLock, IncRef bila ketemu
ALCdevice *VerifyDevice(ALCdevice *dev) {
    if (!dev) return nullptr;
    LockLists();
    ALCdevice *found = nullptr;
    for (ALCdevice *d = DeviceList; d; d = d->next)
        if (d == dev) { found = d; break; }
    if (found) ALCdevice_IncRef(found);
    UnlockLists();
    return found;
}

// UIntMap deinit: spinlock writer+readers (pola ldaxr/stlxr + sched_yield TERAMATI)
void UIntMapDeinit(UIntMap *map) {
    // ambil writer lock bila belum ada reader aktif (disederhanakan, shortcut)
    while (__sync_lock_test_and_set(&map->lock, 1)) sched_yield();
    while (map->readCount != 0) sched_yield();
    free(map->array);
    map->array = nullptr; map->size = 0; map->maxsize = 0;
    __sync_lock_release(&map->lock);
}

void AppendList(ALCchar **list, std::size_t *size, const ALCchar *name) {
    // TERAMATI orig AppendAllDevicesList 0x2f9834 (batch36):
    // realloc(list, size+strlen+2), memcpy strlen+1 di offset
    // size, size += strlen+1, lalu byte terminator kosong
    // ditulis di list[size] (tidak dihitung di size) sehingga
    // daftar selalu berakhir string kosong. Rev lama tidak
    // menulis terminator itu: expectDevList A/B membaca
    // melewati alokasi dan case libalc macet.
    size_t len = strlen(name) + 1;
    if (len == 1) return; // orig AppendAll 0x2f9854 cbz strlen -> no-op nama kosong
    ALCchar *tmp = (ALCchar *)realloc(*list, *size + len + 1);
    if (!tmp) {
        if (LogLevel >= 1) al_print("(EE)", "AppendList", "Realloc failed to add %s!\n", name);
        return;
    }
    memcpy(tmp + *size, name, len);
    *list = tmp;
    *size += len;
    tmp[*size] = '\0';
}

// MOB config (g_mob_configGlobals): pointer langsung ke entry
// stride 16 {int key; int pad; union value di +8}, terminator
// key 0 (TERAMATI MOB_Local_FindConfigValue 0x3159dc dan
// MobConfigEntry L36). Helper lama men-deref pointer itu
// sekali lagi -- membaca {key,pad} entry pertama sebagai
// alamat -- jadi jalur config non-null tidak pernah benar.
const unsigned char *MobConfigValuePtr(int key) {
    if (!g_mob_configGlobals) return nullptr;
    const unsigned char *e =
        static_cast<const unsigned char *>(g_mob_configGlobals);
    for (; *reinterpret_cast<const int *>(e) != 0; e += 16)
        if (*reinterpret_cast<const int *>(e) == key) return e + 8;
    return nullptr;
}
bool MobConfigValue(int key, int *out) {
    const unsigned char *v = MobConfigValuePtr(key);
    if (!v) return false;
    *out = *reinterpret_cast<const int *>(v);
    return true;
}
bool MobConfigString(int key, const char **out) {
    const unsigned char *v = MobConfigValuePtr(key);
    if (!v) return false;
    *out = *reinterpret_cast<const char *const *>(v);
    return true;
}
bool MobConfigFloat(int key, float *out) {
    const unsigned char *v = MobConfigValuePtr(key);
    if (!v) return false;
    *out = *reinterpret_cast<const float *>(v);
    return true;
}
// al_calloc/al_free pola helpers.c (TERAMATI L35 + ekor
// ALCdevice_DecRef orig 0x2fa2a8: mundur melewati padding
// 0x55 sampai byte penanda, lalu free basisnya). Device yang
// dialokasi calloc polos akan di-free dari alamat salah.
void *AllocDeviceMem(std::size_t size) {
    unsigned char *raw = (unsigned char *)malloc(size + 16);
    if (!raw) return nullptr;
    *raw++ = 0;
    while ((std::uintptr_t)raw & 0xf) *raw++ = 0x55;
    memset(raw, 0, size);
    return raw;
}
void FreeDeviceMem(void *ptr) {
    if (!ptr) return;
    unsigned char *p = (unsigned char *)ptr;
    while (*--p == 0x55) {
    }
    free(p);
}

ALCdevice *AllocDevice(DeviceType type, BackendFuncs *funcs, bool withDefaultSlot = false) {
    // Playback asli al_calloc(16, 0x1833f): ALCdevice 0x16220 +
    // ALeffectslot embedded 0x2110 + 0xf align (0x2fd064).
    std::size_t size = sizeof(ALCdevice) + (withDefaultSlot ? 0x2110 + 0xf : 0);
    ALCdevice *dev = (ALCdevice *)AllocDeviceMem(size);
    if (!dev) return nullptr;
    dev->ref = 1;
    dev->Connected = ALC_TRUE;
    dev->Type = type;
    pthread_mutex_init(dev->MutexPtr(), nullptr); // InitializeCriticalSection
    dev->Funcs = funcs;
    return dev;
}
void LinkDevice(ALCdevice *dev) { // prepend ke DeviceList (INFERENSI; CAS loop TERAMATI di create ctx)
    LockLists();
    dev->next = DeviceList;
    DeviceList = dev;
    UnlockLists();
}
void UnlinkDevice(ALCdevice *dev) {
    LockLists();
    ALCdevice **pp = (ALCdevice **)&DeviceList;
    while (*pp && *pp != dev) pp = (ALCdevice **)&(*pp)->next;
    if (*pp) *pp = dev->next;
    UnlockLists();
}
} // namespace

extern "C" {

void UnlockLists() { LeaveCS(&ListLock); }

void ALCdevice_IncRef(ALCdevice *device) {
    unsigned int ref = __sync_add_and_fetch(&device->ref, 1);
    if (LogLevel >= 4)
        al_print("(--)", "ALCdevice_IncRef", "%p increasing refcount to %u\n", device, ref);
}
void ALCcontext_IncRef(ALCcontext *context) {
    unsigned int ref = __sync_add_and_fetch(&context->ref, 1);
    if (LogLevel >= 4)
        al_print("(--)", "ALCcontext_IncRef", "%p increasing refcount to %u\n", context, ref);
}

ALCcontext *GetContextRef() {
    ALCcontext *ctx = (ALCcontext *)pthread_getspecific(LocalContext);
    if (ctx) { ALCcontext_IncRef(ctx); return ctx; }
    LockLists();
    ctx = GlobalContext;
    if (ctx) ALCcontext_IncRef(ctx);
    UnlockLists();
    return ctx;
}

void ALCcontext_DecRef(ALCcontext *context) {
    unsigned int ref = __sync_sub_and_fetch(&context->ref, 1);
    if (LogLevel >= 4)
        al_print("(--)", "ALCcontext_DecRef", "%p decreasing refcount to %u\n", context, ref);
    if (ref != 0) return;
    if (LogLevel >= 3) al_print("(II)", "FreeContext", "%p\n", context);
    if (context->SourceMap.size >= 1) {
        if (LogLevel >= 2)
            al_print("(WW)", "FreeContext", "(%p) Deleting %d Source(s)\n", context,
                     context->SourceMap.size);
        ReleaseALSources(context);
    }
    UIntMapDeinit(&context->SourceMap);
    if (context->EffectSlotMap.size >= 1) {
        if (LogLevel >= 2)
            al_print("(WW)", "FreeContext", "(%p) Deleting %d AuxiliaryEffectSlot(s)\n",
                     context, context->EffectSlotMap.size);
        ReleaseALAuxiliaryEffectSlots(context);
    }
    UIntMapDeinit(&context->EffectSlotMap);
    free(context->ActiveSources); context->ActiveSources = nullptr;
    context->ActiveSourceCount = 0; context->MaxActiveSources = 0;
    free(context->ActiveEffectSlots); context->ActiveEffectSlots = nullptr;
    context->ActiveEffectSlotCount = 0; context->MaxActiveEffectSlots = 0;
    // TERAMATI: Listener TIDAK di-free di sini (quirk; hanya context)
    ALCdevice_DecRef(context->Device);
    free(context);
}

void ALCdevice_DecRef(ALCdevice *device) {
    unsigned int ref = __sync_sub_and_fetch(&device->ref, 1);
    if (LogLevel >= 4)
        al_print("(--)", "ALCdevice_DecRef", "%p decreasing refcount to %u\n", device, ref);
    if (ref != 0) return;
    if (LogLevel >= 3) al_print("(II)", "FreeDevice", "%p\n", device);
    // TERAMATI orig 0x2f9f18-0x2f9f40: backend ditutup dulu —
    // Type==Capture(1) -> Funcs[6] CloseCapture, selain itu
    // Funcs[1] ClosePlayback, dipanggil dengan device. Rev lama
    // melewatkan ini (dan fixture tanpa Funcs crash di orig).
    if (device->Type == Capture)
        device->Funcs->CloseCapture(device);
    else
        device->Funcs->ClosePlayback(device);
    // TERAMATI 0x2f9f44: DefaultSlot -> EffectState->Destroy, lalu
    // EffectState=NULL; slot embedded, tidak di-free terpisah.
    if (device->DefaultSlot) {
        void *state = *(void **)((char *)device->DefaultSlot + 0xf0);
        ((void (*)(void *))*(void **)state)(state);
        *(void **)((char *)device->DefaultSlot + 0xf0) = nullptr;
    }
    if (device->BufferMap.size >= 1) {
        if (LogLevel >= 2)
            al_print("(WW)", "FreeDevice", "(%p) Deleting %d Buffer(s)\n", device,
                     device->BufferMap.size);
        ReleaseALBuffers(device);
    }
    UIntMapDeinit(&device->BufferMap);
    if (device->EffectMap.size >= 1) {
        if (LogLevel >= 2)
            al_print("(WW)", "FreeDevice", "(%p) Deleting %d Effect(s)\n", device,
                     device->EffectMap.size);
        ReleaseALEffects(device);
    }
    UIntMapDeinit(&device->EffectMap);
    if (device->FilterMap.size >= 1) {
        if (LogLevel >= 2)
            al_print("(WW)", "FreeDevice", "(%p) Deleting %d Filter(s)\n", device,
                     device->FilterMap.size);
        ReleaseALFilters(device);
    }
    UIntMapDeinit(&device->FilterMap);
    free(device->DeviceName);
    free(device->Bs2b);
    int ret = pthread_mutex_destroy(device->MutexPtr());
    assert(ret == 0);
    (void)ret; // assert mati di NDEBUG
    FreeDeviceMem(device); // al_free poison-walk, bukan free polos
}

ALCboolean alcDeviceEnableHrtfMOB(ALCdevice *device, ALCboolean enable) {
    // TERAMATI: tanpa VerifyDevice; enable && !Hrtf -> GetHrtf di bawah ListLock
    if (enable && !device->Hrtf) {
        LockLists();
        device->Hrtf = GetHrtf(device);
        UnlockLists();
        if (!device->Hrtf) return ALC_FALSE; // ex.EnableHrtf tidak diubah
        device->ex.EnableHrtf = ALC_TRUE;
        return ALC_TRUE;
    }
    device->ex.EnableHrtf = enable ? ALC_TRUE : ALC_FALSE;
    // quirk TERAMATI: jalur disable / Hrtf sudah ada tetap return ALC_TRUE,
    // dan w8 (nilai tersimpan) = 1 bila Hrtf ada, = enable byte bila disable
    if (enable) device->ex.EnableHrtf = ALC_TRUE;
    return ALC_TRUE;
}
ALCboolean AudioSetHRTF(ALCdevice *device, ALCboolean enable) {
    if (LogLevel >= 3) al_print("(II)", "AudioSetHRTF", "AudioSetHRTF %d", enable);
    return alcDeviceEnableHrtfMOB(device, enable);
}

void PauseOpenSLES(ALCdevice *device, ALCboolean pause) {
    // ExtraData OpenSL: +0x18 player object, +0x20 buffer, +0x28 size (TERAMATI)
    struct OpenSLData { char pad[0x18]; void *player; void *buffer; unsigned int bufSize; };
    OpenSLData *data = (OpenSLData *)device->ExtraData;
    void *play = nullptr;
    // player vtable slot 0x18 = GetInterface(player, SL_IID_PLAY, &play)
    typedef int (*GetInterfaceFn)(void *, const void *, void **);
    void **vtable = *(void ***)data->player;
    int res = ((GetInterfaceFn)vtable[3])(data->player, SL_IID_PLAY, &play);
    if (res != 0) {
        if (LogLevel >= 1)
            al_print("(EE)", "alc_opensl_pause_player", "%s: %s\n",
                     "bufferQueue->GetInterface", "Unknown error code");
    } else {
        // play vtable slot 0 = SetPlayState; pause==1 -> PAUSED(2), selain itu PLAYING(3)
        typedef int (*SetPlayStateFn)(void *, unsigned int);
        void **pv = *(void ***)play;
        res = ((SetPlayStateFn)pv[0])(play, pause == 1 ? 2 : 3);
        if (res == 0) return;
        if (LogLevel >= 1)
            al_print("(EE)", "alc_opensl_pause_player", "%s: %s\n",
                     "player->SetPlayState", "Unknown error code");
    }
    // jalur error TERAMATI: Destroy player (vtable 0x30), free buffer, nolkan field
    if (data->player) {
        typedef void (*DestroyFn)(void *);
        void **vt = *(void ***)data->player;
        ((DestroyFn)vt[6])(data->player);
    }
    data->player = nullptr;
    free(data->buffer);
    data->buffer = nullptr;
    data->bufSize = 0;
}

void ReleaseThreadCtx(ALCcontext *context) {
    if (LogLevel >= 2)
        al_print("(WW)", "ReleaseThreadCtx", "%p current for thread being destroyed\n", context);
    ALCcontext_DecRef(context);
}

void alc_init() {
    LogFile = stderr;
    const char *env = getenv("__ALSOFT_HALF_ANGLE_CONES");
    if (env && (strcasecmp(env, "true") == 0 || strtol(env, nullptr, 0) == 1))
        ConeScale *= 0.5f;
    env = getenv("__ALSOFT_REVERSE_Z");
    if (env && (strcasecmp(env, "true") == 0 || strtol(env, nullptr, 0) == 1))
        ZScale *= -1.0f; // INFERENSI tanda; TERAMATI perkalian float global
    pthread_key_create(&LocalContext, (void (*)(void *))ReleaseThreadCtx);
    // TERAMATI log batch40 case_batch2_alc: orig memanggil
    // pthread_mutex_init(ListLock, attr) sesudah key_create,
    // sebelum calloc ThunkInit; rev lama shortcut statis.
    {
        pthread_mutexattr_t attr;
        pthread_mutexattr_init(&attr);
        pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
        pthread_mutex_init(&ListLock, &attr);
        pthread_mutexattr_destroy(&attr);
    }
    // Thunk state: ThunkLock is a 0x14 RWLock, not a pthread_mutex;
    // pthread_mutex_init(&ThunkLock) here overflowed the global
    // (TERAMATI wave15al triage). ThunkInit zeroes the lock and
    // callocs the 1-entry array (0x2f95cc).
    ThunkInit();
}

void alc_cleanup() {
    // Urutan orig 0x2f9750 (disasm ab39a4ce): free empat
    // daftar + nolkan size pasangan pertama, exchange
    // DeviceList -> null, hitung, log terakhir.
    free(alcAllDevicesList); alcAllDevicesList = nullptr; alcAllDevicesListSize = 0;
    free(alcCaptureDeviceList); alcCaptureDeviceList = nullptr; alcCaptureDeviceListSize = 0;
    free(alcDefaultAllDevicesSpecifier); alcDefaultAllDevicesSpecifier = nullptr;
    free(alcCaptureDefaultDeviceSpecifier); alcCaptureDefaultDeviceSpecifier = nullptr;
    ALCdevice *list = __sync_lock_test_and_set(&DeviceList, nullptr);
    unsigned int count = 0;
    for (ALCdevice *d = list; d; d = d->next) count++;
    if (count && LogLevel >= 1)
        al_print("(EE)", "alc_cleanup", "%u device%s not closed\n", count,
                 count == 1 ? "" : "s");
}

void alc_deinit() {
    // Urutan orig 0x2f9618 (disasm ab39a4ce) dalam model
    // pointer Backend rev: cleanup, memset Playback/Capture
    // backend, deinit BackendList sampai deinit null,
    // deinit loopback, cleanup lagi, LoadedHrtfs list,
    // ThunkExit, mutex_destroy, key_delete, fclose LogFile,
    // LogFile=null. Orig memset struct inline 0x90; rev
    // Backend 0x20 (divergensi model, diungkap di tes A/B).
    // Pointer deinit disimpan sebelum memset karena model
    // rev Playback/Capture menunjuk entri BackendList yang
    // sama (orig salinan inline terpisah).
    void (*deinits[8])() = {};
    int nDeinit = 0;
    for (int i = 0; i < 8 && BackendList[i]; ++i) {
        if (!BackendList[i]->deinit) break;
        deinits[nDeinit++] = BackendList[i]->deinit;
    }
    void (*loopbackDeinit)() =
        BackendLoopback ? BackendLoopback->deinit : nullptr;
    alc_cleanup();
    // Batch63: orig memanggil memset GOT (Playback 0x8b3fa0
    // lalu Capture 0x8b4030, n=0x90). Panggilan lewat
    // pointer volatile agar compiler tidak meng-inline
    // memset 0x20 rev jadi store (log A/B hilang).
    {
        void *(*volatile memsetFn)(void *, int, size_t) = &memset;
        if (PlaybackBackend)
            memsetFn(PlaybackBackend, 0, sizeof(Backend));
        if (CaptureBackend)
            memsetFn(CaptureBackend, 0, sizeof(Backend));
    }
    for (int i = 0; i < nDeinit; ++i) deinits[i]();
    if (loopbackDeinit) loopbackDeinit();
    alc_cleanup();
    // LoadedHrtfs: node {..; free +0x10/+0x18/+0x20/+0x28;
    // next +0x30} TERAMATI disasm.
    for (unsigned char *node = (unsigned char *)LoadedHrtfs; node;) {
        unsigned char *next = *(unsigned char **)(node + 0x30);
        free(*(void **)(node + 0x10));
        free(*(void **)(node + 0x18));
        free(*(void **)(node + 0x20));
        free(*(void **)(node + 0x28));
        free(node);
        node = next;
    }
    LoadedHrtfs = nullptr;
    ThunkExit();
    int ret = pthread_mutex_destroy(&ListLock);
    assert(ret == 0);
    (void)ret; // assert mati di NDEBUG
    pthread_key_delete(LocalContext);
    if (LogFile && LogFile != stderr) fclose(LogFile);
    LogFile = nullptr;
}

void AppendAllDevicesList(const ALCchar *name) {
    AppendList(&alcAllDevicesList, &alcAllDevicesListSize, name);
}
void AppendCaptureDeviceList(const ALCchar *name) {
    AppendList(&alcCaptureDeviceList, &alcCaptureDeviceListSize, name);
}

const char *DevFmtTypeString(DevFmtType type) {
    static const char *names[] = {"Signed Byte", "Unsigned Byte", "Signed Short",
                                  "Unsigned Short", "Signed Int", "Unsigned Int", "Float"};
    unsigned int idx = (unsigned int)(type - DevFmtByte);
    if (idx > 6) return "(unknown type)";
    return names[idx];
}
const char *DevFmtChannelsString(DevFmtChannels chans) {
    switch (chans) {
    case DevFmtMono: return "Mono";
    case DevFmtStereo: return "Stereo";
    case DevFmtQuad: return "Quadraphonic";
    case DevFmtX51: return "5.1 Surround";
    case DevFmtX51Side: return "5.1 Side";
    case DevFmtX61: return "6.1 Surround";
    case DevFmtX71: return "7.1 Surround";
    default: return "(unknown channels)"; // termasuk DevFmtRear TERAMATI
    }
}
ALuint BytesFromDevFmt(DevFmtType type) {
    static const ALuint bytes[] = {1, 1, 2, 2, 4, 4, 4};
    unsigned int idx = (unsigned int)(type - DevFmtByte);
    if (idx > 6) return 0;
    return bytes[idx];
}
ALuint ChannelsFromDevFmt(DevFmtChannels chans) {
    switch (chans) {
    case DevFmtMono: return 1;
    case DevFmtStereo: return 2;
    case DevFmtQuad: return 4;
    case DevFmtX51: case DevFmtX51Side: return 6;
    case DevFmtX61: return 7;
    case DevFmtX71: return 8;
    default: return 0; // DevFmtRear -> 0 TERAMATI
    }
}

void ALCdevice_LockDefault(ALCdevice *device) { EnterCS(device->MutexPtr()); }
void ALCdevice_UnlockDefault(ALCdevice *device) { LeaveCS(device->MutexPtr()); }
int64_t ALCdevice_GetLatencyDefault(ALCdevice *) { return 0; }

void SetDefaultWFXChannelOrder(ALCdevice *device) {
    // TERAMATI disasm orig 0x2f9bf0: SEMUA 9 ChannelOffsets
    // di-preset -1 dulu (str [0x118] + stp x10 [0x108] +
    // stp x10 [0xf8]), baru slot format diisi. Rev lama hanya
    // [8] -> alc1_channel_order_reset fail 28.
    ALuint *o = device->ChannelOffsets;
    for (int i = 0; i < 9; i++) o[i] = (ALuint)-1;
    switch (device->FmtChans) {
    case DevFmtMono: o[FrontCenter] = 0; break;
    case DevFmtStereo: o[FrontLeft] = 0; o[FrontRight] = 1; break;
    case DevFmtQuad: o[FrontLeft] = 0; o[FrontRight] = 1; o[BackLeft] = 2; o[BackRight] = 3; break;
    case DevFmtX51: o[0] = 0; o[1] = 1; o[2] = 2; o[3] = 3; o[BackLeft] = 4; o[BackRight] = 5; break;
    case DevFmtX51Side: o[0] = 0; o[1] = 1; o[2] = 2; o[3] = 3; o[SideLeft] = 4; o[SideRight] = 5; break;
    case DevFmtX61: o[0] = 0; o[1] = 1; o[2] = 2; o[3] = 3; o[BackCenter] = 4; o[SideLeft] = 5; o[SideRight] = 6; break; // orig str [0x110]=4,5 + [0x118]=6
    case DevFmtX71: o[0] = 0; o[1] = 1; o[2] = 2; o[3] = 3; o[BackLeft] = 4; o[BackRight] = 5; o[SideLeft] = 6; o[SideRight] = 7; break;
    default: break; // Rear/unknown: tidak diubah
    }
}
void SetDefaultChannelOrder(ALCdevice *device) {
    // TERAMATI disasm orig 0x2f9cf0: sama, semua 9 preset -1.
    ALuint *o = device->ChannelOffsets;
    for (int i = 0; i < 9; i++) o[i] = (ALuint)-1;
    switch (device->FmtChans) {
    case DevFmtMono: o[FrontCenter] = 0; break;
    case DevFmtStereo: o[FrontLeft] = 0; o[FrontRight] = 1; break;
    case DevFmtQuad: o[FrontLeft] = 0; o[FrontRight] = 1; o[BackLeft] = 2; o[BackRight] = 3; break;
    case DevFmtX51: o[FrontLeft] = 0; o[FrontRight] = 1; o[FrontCenter] = 4; o[LFE] = 5; o[BackLeft] = 2; o[BackRight] = 3; break;
    case DevFmtX51Side: o[0] = 0; o[1] = 1; o[2] = 2; o[3] = 3; o[SideLeft] = 4; o[SideRight] = 5; break;
    case DevFmtX61: o[0] = 0; o[1] = 1; o[2] = 2; o[3] = 3; o[BackCenter] = 4; o[SideLeft] = 5; o[SideRight] = 6; break; // orig str [0x110]=4,5 + [0x118]=6
    case DevFmtX71: o[FrontLeft] = 0; o[FrontRight] = 1; o[FrontCenter] = 4; o[LFE] = 5; o[BackLeft] = 2; o[BackRight] = 3; o[SideLeft] = 6; o[SideRight] = 7; break;
    default: break;
    }
}
ALCboolean null_reset_playback(ALCdevice *device) {
    for (int i = 0; i < 9; i++) device->ChannelOffsets[i] = (ALuint)-1;
    SetDefaultWFXChannelOrder(device);
    return ALC_TRUE;
}
ALCboolean loopback_reset_playback(ALCdevice *device) {
    for (int i = 0; i < 9; i++) device->ChannelOffsets[i] = (ALuint)-1;
    SetDefaultWFXChannelOrder(device);
    return ALC_TRUE;
}

// Backend registry was declared but never defined (zero stubs:
// alcLoopbackOpenDeviceSOFT always null, TERAMATI r17). Define
// the loopback backend; playback/capture stay null (no driver).
// TERAMATI disasm ab39a4ce alcOpenDevice 0x2fd860 /
// alcCaptureOpenDevice 0x2fec90: OpenPlayback/OpenCapture
// mengembalikan ALCenum (0 = sukses, nonzero = kode error yang
// disimpan ke LastNullDeviceError), BUKAN boolean.
static ALCenum LoopbackOpenPlayback(ALCdevice *device, const ALCchar *) {
    if (!device->DeviceName) device->DeviceName = strdup("OpenAL Soft");
    return ALC_NO_ERROR;
}
static void LoopbackClosePlayback(ALCdevice *) {}
static void LoopbackStartPlayback(ALCdevice *) {}
// Urutan slot orig (BackendFuncs DWARF): OpenPlayback,
// ClosePlayback, ResetPlayback, StartPlayback, StopPlayback,
// OpenCapture, CloseCapture, StartCapture, StopCapture,
// CaptureSamples, AvailableSamples, Lock, Unlock, GetLatency.
static BackendFuncs gLoopbackFuncs = {
    &LoopbackOpenPlayback, &LoopbackClosePlayback,
    &loopback_reset_playback, &LoopbackStartPlayback, nullptr,
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
    &ALCdevice_LockDefault, &ALCdevice_UnlockDefault,
    &ALCdevice_GetLatencyDefault};
static Backend gLoopbackBackend = {"loopback", &gLoopbackFuncs, nullptr,
                                   nullptr};
// Orig BackendList inline 4 backend 0x85d968 (0x240/0x90);
// model rev array pointer butuh slot terminator sesudah
// entri terakhir agar loop alc_initconfig/alc_cleanup tidak
// membaca keluar storage (dulu 1 slot {nullptr}).
Backend *BackendList[8] = {nullptr};
Backend *PlaybackBackend = nullptr;
Backend *CaptureBackend = nullptr;
Backend *BackendLoopback = &gLoopbackBackend;

ALCenum alcGetError(ALCdevice *device) {
    ALCdevice *dev = VerifyDevice(device);
    if (!dev) { // termasuk device NULL TERAMATI
        return __sync_lock_test_and_set(&LastNullDeviceError, ALC_NO_ERROR);
    }
    ALCenum err = __sync_lock_test_and_set(&dev->LastError, ALC_NO_ERROR);
    ALCdevice_DecRef(dev);
    return err;
}
void alcSuspendContext(ALCcontext *) {}
void alcProcessContext(ALCcontext *) {}

namespace {
// ProbeDevices inlined: refresh list lewat backend probe(1) di bawah ListLock
void ProbePlayback() {
    pthread_once(&alc_config_once, alc_initconfig);
    LockLists();
    free(alcAllDevicesList); alcAllDevicesList = nullptr; alcAllDevicesListSize = 0;
    if (PlaybackBackend && PlaybackBackend->probe) PlaybackBackend->probe(1);
    UnlockLists();
}
void ProbeCapture() {
    pthread_once(&alc_config_once, alc_initconfig);
    LockLists();
    free(alcCaptureDeviceList); alcCaptureDeviceList = nullptr; alcCaptureDeviceListSize = 0;
    if (CaptureBackend && CaptureBackend->probe) CaptureBackend->probe(1);
    UnlockLists();
}
const ALCchar *DefaultSpecifier(ALCchar **cache, const ALCchar *list, ALCdevice *dev) {
    free(*cache);
    *cache = strdup(list ? list : "");
    if (!*cache) SetDeviceError(dev, ALC_OUT_OF_MEMORY);
    return *cache;
}
} // namespace

const ALCchar *alcGetString(ALCdevice *device, ALCenum param) {
    switch (param) {
    case ALC_NO_ERROR: return "No Error";
    case ALC_INVALID_DEVICE: return "Invalid Device";
    case ALC_INVALID_CONTEXT: return "Invalid Context";
    case ALC_INVALID_ENUM: return "Invalid Enum";
    case ALC_INVALID_VALUE: return "Invalid Value";
    case ALC_OUT_OF_MEMORY: return "Out of Memory";
    case ALC_DEVICE_SPECIFIER: {
        if (!device) { // TERAMATI: NULL -> "OpenAL Soft"
            return "OpenAL Soft";
        }
        ALCdevice *dev = VerifyDevice(device);
        if (!dev) { SetNullError(ALC_INVALID_DEVICE); return nullptr; }
        const ALCchar *name = dev->DeviceName;
        ALCdevice_DecRef(dev);
        return name;
    }
    case ALC_CAPTURE_DEVICE_SPECIFIER: {
        if (!alcCaptureDeviceList) ProbeCapture();
        if (!device) return alcCaptureDeviceList;
        ALCdevice *dev = VerifyDevice(device);
        if (!dev) { // TERAMATI: default specifier + ALC_OUT_OF_MEMORY quirk di jalur ini
            const ALCchar *s = DefaultSpecifier(&alcCaptureDefaultDeviceSpecifier,
                                                alcCaptureDeviceList, nullptr);
            SetNullError(ALC_OUT_OF_MEMORY);
            return s;
        }
        const ALCchar *s = DefaultSpecifier(&alcCaptureDefaultDeviceSpecifier,
                                            alcCaptureDeviceList, dev);
        ALCdevice_DecRef(dev);
        return s;
    }
    case ALC_CAPTURE_DEFAULT_DEVICE_SPECIFIER: {
        if (!alcCaptureDeviceList) ProbeCapture();
        if (!device) {
            return DefaultSpecifier(&alcCaptureDefaultDeviceSpecifier,
                                    alcCaptureDeviceList, nullptr);
        }
        ALCdevice *dev = VerifyDevice(device);
        if (!dev) { SetNullError(ALC_INVALID_DEVICE); return nullptr; }
        const ALCchar *name = dev->DeviceName;
        ALCdevice_DecRef(dev);
        return name;
    }
    case ALC_DEFAULT_DEVICE_SPECIFIER: {
        if (!device) {
            if (!alcAllDevicesList) ProbePlayback();
            return DefaultSpecifier(&alcDefaultAllDevicesSpecifier, alcAllDevicesList, nullptr);
        }
        ALCdevice *dev = VerifyDevice(device);
        if (!dev) { SetNullError(ALC_INVALID_DEVICE); return nullptr; }
        const ALCchar *name = dev->DeviceName;
        ALCdevice_DecRef(dev);
        return name;
    }
    case ALC_ALL_DEVICES_SPECIFIER: {
        if (!alcAllDevicesList) ProbePlayback();
        if (!device) return alcAllDevicesList;
        ALCdevice *dev = VerifyDevice(device);
        if (!dev) {
            const ALCchar *s = DefaultSpecifier(&alcDefaultAllDevicesSpecifier,
                                                alcAllDevicesList, nullptr);
            SetNullError(ALC_OUT_OF_MEMORY); // quirk sama seperti capture
            return s;
        }
        const ALCchar *s = DefaultSpecifier(&alcDefaultAllDevicesSpecifier,
                                            alcAllDevicesList, dev);
        ALCdevice_DecRef(dev);
        return s;
    }
    case ALC_DEFAULT_ALL_DEVICES_SPECIFIER: {
        if (!alcAllDevicesList) ProbePlayback();
        if (!device)
            return DefaultSpecifier(&alcDefaultAllDevicesSpecifier, alcAllDevicesList, nullptr);
        ALCdevice *dev = VerifyDevice(device);
        if (!dev) { SetNullError(ALC_INVALID_DEVICE); return nullptr; }
        const ALCchar *name = dev->DeviceName;
        ALCdevice_DecRef(dev);
        return name;
    }
    case ALC_EXTENSIONS: {
        if (!device)
            return "ALC_ENUMERATE_ALL_EXT ALC_ENUMERATION_EXT ALC_EXT_CAPTURE "
                   "ALC_EXT_thread_local_context ALC_SOFT_loopback";
        ALCdevice *dev = VerifyDevice(device);
        if (!dev) { SetNullError(ALC_INVALID_DEVICE); return nullptr; }
        ALCdevice_DecRef(dev);
        return "ALC_ENUMERATE_ALL_EXT ALC_ENUMERATION_EXT ALC_EXT_CAPTURE "
               "ALC_EXT_DEDICATED ALC_EXT_disconnect ALC_EXT_EFX "
               "ALC_EXT_thread_local_context ALC_SOFT_loopback";
    }
    default: {
        ALCdevice *dev = VerifyDevice(device);
        SetDeviceError(dev, ALC_INVALID_ENUM);
        if (dev) ALCdevice_DecRef(dev);
        return nullptr;
    }
    }
}

void alcGetIntegerv(ALCdevice *device, ALCenum param, ALCsizei size, ALCint *values) {
    ALCdevice *dev = VerifyDevice(device);
    if (size == 0 || !values) { SetDeviceError(dev, ALC_INVALID_VALUE); goto done; }
    if (!dev) {
        if (param == ALC_MAJOR_VERSION || param == ALC_MINOR_VERSION) {
            values[0] = 1; // major=minor=1 TERAMATI
        } else if (param == ALC_ATTRIBUTES_SIZE || param == ALC_ALL_ATTRIBUTES ||
                   param == ALC_FREQUENCY || param == ALC_REFRESH || param == ALC_SYNC ||
                   param == ALC_MONO_SOURCES || param == ALC_STEREO_SOURCES ||
                   param == ALC_FORMAT_CHANNELS_SOFT || param == ALC_FORMAT_TYPE_SOFT ||
                   param == ALC_CAPTURE_SAMPLES) {
            SetNullError(ALC_INVALID_DEVICE);
        } else {
            SetNullError(ALC_INVALID_ENUM);
        }
        return;
    }
    if (dev->Type == Capture) {
        if (param == ALC_CONNECTED) values[0] = dev->Connected;
        else if (param == ALC_CAPTURE_SAMPLES) {
            dev->Funcs->Lock(dev);
            values[0] = (ALCint)dev->Funcs->AvailableSamples(dev);
            dev->Funcs->Unlock(dev);
        } else SetDeviceError(dev, ALC_INVALID_ENUM);
        goto done;
    }
    switch (param) {
    case ALC_MAJOR_VERSION: case ALC_MINOR_VERSION: values[0] = 1; break;
    case ALC_ATTRIBUTES_SIZE: values[0] = 13; break;
    case ALC_ALL_ATTRIBUTES: {
        if (size <= 12) { SetDeviceError(dev, ALC_INVALID_VALUE); break; }
        int i = 0;
        values[i++] = ALC_FREQUENCY; values[i++] = (ALCint)dev->Frequency;
        if (dev->Type == Loopback) {
            values[i++] = ALC_FORMAT_CHANNELS_SOFT; values[i++] = dev->FmtChans;
            values[i++] = ALC_FORMAT_TYPE_SOFT; values[i++] = dev->FmtType;
        } else {
            values[i++] = ALC_REFRESH;
            values[i++] = (ALCint)(dev->Frequency / dev->UpdateSize);
            values[i++] = ALC_SYNC; values[i++] = 0;
        }
        values[i++] = ALC_MONO_SOURCES; values[i++] = (ALCint)dev->NumMonoSources;
        values[i++] = ALC_STEREO_SOURCES; values[i++] = (ALCint)dev->NumStereoSources;
        values[i++] = ALC_MAX_AUXILIARY_SENDS; values[i++] = (ALCint)dev->NumAuxSends;
        values[i++] = 0;
        break;
    }
    case ALC_FREQUENCY: values[0] = (ALCint)dev->Frequency; break;
    case ALC_REFRESH:
        if (dev->Type == Loopback) SetDeviceError(dev, ALC_INVALID_DEVICE);
        else values[0] = (ALCint)(dev->Frequency / dev->UpdateSize);
        break;
    case ALC_SYNC:
        if (dev->Type == Loopback) SetDeviceError(dev, ALC_INVALID_DEVICE);
        else values[0] = 0;
        break;
    case ALC_MONO_SOURCES: values[0] = (ALCint)dev->NumMonoSources; break;
    case ALC_STEREO_SOURCES: values[0] = (ALCint)dev->NumStereoSources; break;
    case ALC_CONNECTED: values[0] = dev->Connected; break;
    case ALC_FORMAT_CHANNELS_SOFT:
        if (dev->Type != Loopback) SetDeviceError(dev, ALC_INVALID_DEVICE);
        else values[0] = dev->FmtChans;
        break;
    case ALC_FORMAT_TYPE_SOFT:
        if (dev->Type != Loopback) SetDeviceError(dev, ALC_INVALID_DEVICE);
        else values[0] = dev->FmtType;
        break;
    case ALC_EFX_MAJOR_VERSION: values[0] = 1; break;
    case ALC_EFX_MINOR_VERSION: values[0] = 0; break;
    case ALC_MAX_AUXILIARY_SENDS: values[0] = (ALCint)dev->NumAuxSends; break;
    default: SetDeviceError(dev, ALC_INVALID_ENUM); break;
    }
done:
    if (dev) ALCdevice_DecRef(dev);
}

// alcFunctions/enumeration were declared but never defined in
// reversed source (zero stub at runtime: alcGetProcAddress /
// alcGetEnumValue always failed, TERAMATI r17 wave15al).
// Define the ALC proc table + enum table (standard values).
void alGenBuffers(int, unsigned int*);
const AlcFuncEntry alcFunctions[] = {
    {"alcCreateContext", (void *)&alcCreateContext},
    {"alcMakeContextCurrent", (void *)&alcMakeContextCurrent},
    {"alcProcessContext", (void *)&alcProcessContext},
    {"alcSuspendContext", (void *)&alcSuspendContext},
    {"alcDestroyContext", (void *)&alcDestroyContext},
    {"alcGetCurrentContext", (void *)&alcGetCurrentContext},
    {"alcGetContextsDevice", (void *)&alcGetContextsDevice},
    {"alcOpenDevice", (void *)&alcOpenDevice},
    {"alcCloseDevice", (void *)&alcCloseDevice},
    {"alcGetError", (void *)&alcGetError},
    {"alcIsExtensionPresent", (void *)&alcIsExtensionPresent},
    {"alcGetProcAddress", (void *)&alcGetProcAddress},
    {"alcGetEnumValue", (void *)&alcGetEnumValue},
    {"alcGetString", (void *)&alcGetString},
    {"alcGetIntegerv", (void *)&alcGetIntegerv},
    {"alcCaptureOpenDevice", (void *)&alcCaptureOpenDevice},
    {"alcCaptureCloseDevice", (void *)&alcCaptureCloseDevice},
    {"alcCaptureStart", (void *)&alcCaptureStart},
    {"alcCaptureStop", (void *)&alcCaptureStop},
    {"alcCaptureSamples", (void *)&alcCaptureSamples},
    {"alcSetThreadContext", (void *)&alcSetThreadContext},
    {"alcGetThreadContext", (void *)&alcGetThreadContext},
    {"alcLoopbackOpenDeviceSOFT", (void *)&alcLoopbackOpenDeviceSOFT},
    {"alcIsRenderFormatSupportedSOFT",
     (void *)&alcIsRenderFormatSupportedSOFT},
    {"alcRenderSamplesSOFT", (void *)&alcRenderSamplesSOFT},
    {"alGenBuffers", (void *)&alGenBuffers},
    {nullptr, nullptr},
};
const AlcEnumEntry enumeration[] = {
    {"ALC_FALSE", 0}, {"ALC_TRUE", 1},
    {"ALC_FREQUENCY", 0x1007}, {"ALC_REFRESH", 0x1008},
    {"ALC_SYNC", 0x1009}, {"ALC_MONO_SOURCES", 0x1010},
    {"ALC_STEREO_SOURCES", 0x1011}, {"ALC_ATTRIBUTES_SIZE", 0x1002},
    {"ALC_ALL_ATTRIBUTES", 0x1003},
    {"ALC_DEFAULT_DEVICE_SPECIFIER", 0x1004},
    {"ALC_DEVICE_SPECIFIER", 0x1005}, {"ALC_EXTENSIONS", 0x1006},
    {"ALC_MAJOR_VERSION", 0x1000}, {"ALC_MINOR_VERSION", 0x1001},
    {"ALC_CAPTURE_DEVICE_SPECIFIER", 0x310},
    {"ALC_CAPTURE_DEFAULT_DEVICE_SPECIFIER", 0x311},
    {"ALC_CAPTURE_SAMPLES", 0x312},
    {"AL_GAIN", 0x100A}, {"AL_POSITION", 0x1004},
    {"AL_VELOCITY", 0x1006}, {"AL_ORIENTATION", 0x100F},
    {"AL_BUFFER", 0x1009}, {"AL_SOURCE_STATE", 0x1010},
    {"AL_FORMAT_MONO8", 0x1100}, {"AL_FORMAT_MONO16", 0x1101},
    {"AL_FORMAT_STEREO8", 0x1102}, {"AL_FORMAT_STEREO16", 0x1103},
    {nullptr, 0},
};

ALCboolean alcIsExtensionPresent(ALCdevice *device, const ALCchar *extName) {
    const ALCchar *exts = alcGetString(device, ALC_EXTENSIONS);
    if (!extName || !exts) {
        ALCdevice *dev = VerifyDevice(device);
        SetDeviceError(dev, ALC_INVALID_VALUE);
        if (dev) ALCdevice_DecRef(dev);
        return ALC_FALSE;
    }
    size_t len = strlen(extName);
    if (len == 0) return ALC_FALSE; // orig: "" is not present
    const char *p = exts;
    while ((p = strchr(p, extName[0])) != nullptr) {
        if ((p == exts || isspace((unsigned char)p[-1])) &&
            strncasecmp(p, extName, len) == 0 &&
            (p[len] == '\0' || isspace((unsigned char)p[len])))
            return ALC_TRUE;
        p++;
    }
    return ALC_FALSE;
}

void *alcGetProcAddress(ALCdevice *device, const ALCchar *funcName) {
    ALCdevice *dev = VerifyDevice(device);
    void *func = nullptr;
    if (funcName) {
        for (const AlcFuncEntry *e = alcFunctions; e->name; e++)
            if (strcmp(e->name, funcName) == 0) { func = e->func; break; }
    }
    if (!func) SetDeviceError(dev, ALC_INVALID_VALUE);
    if (dev) ALCdevice_DecRef(dev);
    return func;
}

ALCenum alcGetEnumValue(ALCdevice *device, const ALCchar *enumName) {
    ALCdevice *dev = VerifyDevice(device);
    ALCenum value = 0;
    if (enumName) {
        for (const AlcEnumEntry *e = enumeration; e->name; e++)
            if (strcmp(e->name, enumName) == 0) { value = e->value; break; }
    }
    if (!value) SetDeviceError(dev, ALC_INVALID_VALUE);
    if (dev) ALCdevice_DecRef(dev);
    return value;
}

ALCcontext *VerifyContext(ALCcontext *context) {
    LockLists();
    ALCcontext *found = nullptr;
    for (ALCdevice *dev = DeviceList; dev && !found; dev = dev->next)
        for (ALCcontext *ctx = dev->ContextList; ctx; ctx = ctx->next)
            if (ctx == context) { found = ctx; break; }
    if (found) ALCcontext_IncRef(found);
    UnlockLists();
    return found;
}

void ReleaseContext(ALCcontext *context, ALCdevice *device) {
    // lepas dari thread-local
    if (pthread_getspecific(LocalContext) == context) {
        if (LogLevel >= 2)
            al_print("(WW)", "ReleaseContext", "%p released while current on thread\n", context);
        pthread_setspecific(LocalContext, nullptr);
        ALCcontext_DecRef(context);
    }
    // lepas dari global (CAS TERAMATI)
    if (__sync_bool_compare_and_swap(&GlobalContext, context, (ALCcontext *)nullptr))
        ALCcontext_DecRef(context);
    // unlink dari device ContextList di bawah Funcs->Lock
    device->Funcs->Lock(device);
    ALCcontext **pp = (ALCcontext **)&device->ContextList;
    while (*pp && *pp != context) pp = (ALCcontext **)&(*pp)->next;
    if (*pp) *pp = context->next;
    device->Funcs->Unlock(device);
    ALCcontext_DecRef(context);
}

void alcDestroyContext(ALCcontext *context) {
    LockLists();
    ALCcontext *ctx = VerifyContext(context);
    if (!ctx) {
        SetNullError(ALC_INVALID_CONTEXT);
    } else {
        ALCdevice *dev = ctx->Device;
        ALCcontext_DecRef(ctx); // ref dari VerifyContext
        if (dev) {
            ReleaseContext(context, dev);
            if (!dev->ContextList) { // konteks terakhir: ResetPlayback, clear running
                dev->Funcs->ResetPlayback(dev);
                dev->Flags &= ~0x80000000u;
            }
        }
    }
    UnlockLists();
}

ALCdevice *alcGetContextsDevice(ALCcontext *context) {
    ALCcontext *ctx = VerifyContext(context);
    if (!ctx) { SetNullError(ALC_INVALID_CONTEXT); return nullptr; }
    ALCdevice *dev = ctx->Device;
    ALCcontext_DecRef(ctx);
    return dev;
}

ALCcontext *alcGetCurrentContext() {
    ALCcontext *ctx = (ALCcontext *)pthread_getspecific(LocalContext);
    return ctx ? ctx : GlobalContext;
}
ALCcontext *alcGetThreadContext() {
    return (ALCcontext *)pthread_getspecific(LocalContext);
}

ALCboolean alcMakeContextCurrent(ALCcontext *context) {
    ALCcontext *ctx = context ? VerifyContext(context) : nullptr;
    if (context && !ctx) { SetNullError(ALC_INVALID_CONTEXT); return ALC_FALSE; }
    ALCcontext *old = __sync_lock_test_and_set(&GlobalContext, ctx);
    if (old) ALCcontext_DecRef(old);
    ALCcontext *threadCtx = (ALCcontext *)pthread_getspecific(LocalContext);
    if (threadCtx) {
        pthread_setspecific(LocalContext, nullptr);
        ALCcontext_DecRef(threadCtx);
    }
    return ALC_TRUE;
}

ALCboolean alcSetThreadContext(ALCcontext *context) {
    ALCcontext *ctx = context ? VerifyContext(context) : nullptr;
    if (context && !ctx) { SetNullError(ALC_INVALID_CONTEXT); return ALC_FALSE; }
    ALCcontext *old = (ALCcontext *)pthread_getspecific(LocalContext);
    pthread_setspecific(LocalContext, ctx);
    if (old) ALCcontext_DecRef(old);
    return ALC_TRUE;
}

namespace {
// DecomposeDevFormat inlined (alcCaptureOpenDevice): AL_FORMAT_* -> chans/type
bool DecomposeFormat(ALCenum format, DevFmtChannels *chans, DevFmtType *type) {
    // Tabel orig DecomposeFormat.list 0x726234 stride 12,
    // 18 entri (disasm alcCaptureOpenDevice 0x2fec90 switch
    // 0x1100-0x1103/0x1204-0x1212/0x10010/0x10011). Batch4:
    // tabel lama rev salah (0x1200-0x120b + byte/ushort/int/
    // uint yang tidak ada di orig).
    struct E { ALCenum fmt; DevFmtChannels c; DevFmtType t; };
    static const E table[] = {
        {0x1100, DevFmtMono, DevFmtUByte}, {0x1101, DevFmtMono, DevFmtShort},
        {0x10010, DevFmtMono, DevFmtFloat},
        {0x1102, DevFmtStereo, DevFmtUByte}, {0x1103, DevFmtStereo, DevFmtShort},
        {0x10011, DevFmtStereo, DevFmtFloat},
        {0x1204, DevFmtQuad, DevFmtUByte}, {0x1205, DevFmtQuad, DevFmtShort},
        {0x1206, DevFmtQuad, DevFmtFloat},
        {0x120A, DevFmtX51, DevFmtUByte}, {0x120B, DevFmtX51, DevFmtShort},
        {0x120C, DevFmtX51, DevFmtFloat},
        {0x120D, DevFmtX61, DevFmtUByte}, {0x120E, DevFmtX61, DevFmtShort},
        {0x120F, DevFmtX61, DevFmtFloat},
        {0x1210, DevFmtX71, DevFmtUByte}, {0x1211, DevFmtX71, DevFmtShort},
        {0x1212, DevFmtX71, DevFmtFloat},
    };
    for (const E &e : table)
        if (e.fmt == format) { *chans = e.c; *type = e.t; return true; }
    return false;
}

void InitDeviceDefaults(ALCdevice *dev) {
    // TERAMATI pola init di alcOpenDevice/loopback: FmtType Float, NumAuxSends 4,
    // UIntMap limit 0x100 (x9 0x100000004: limit@+0x10=0x100, lock fields)
    dev->FmtChans = DevFmtStereo;
    dev->FmtType = DevFmtFloat;
    dev->Frequency = 44100;
    dev->UpdateSize = 1024;
    dev->NumUpdates = 4;
    dev->MaxNoOfSources = 256;
    // Batch53: default orig 4, bukan 64 (TERAMATI batch52
    // alcOpenDevice 0 auxMax orig=4 rev=64, config kosong;
    // config "slots" tetap boleh menaikkan 1..64 di bawah).
    dev->AuxiliaryEffectSlotMax = 4;
    dev->NumMonoSources = 255;
    dev->NumStereoSources = 1;
    dev->NumAuxSends = 4;
    dev->BufferMap.limit = dev->EffectMap.limit = dev->FilterMap.limit = 0x100;
    for (int i = 0; i < 9; i++) dev->ChannelOffsets[i] = (ALuint)-1;
}

// UpdateDeviceParams inlined di alcCreateContext (non-loopback)
ALCenum UpdateDeviceParams(ALCdevice *dev, const ALCint *attrList) {
    if (dev->Flags & 0x80000000u) { // running: ResetPlayback dulu TERAMATI
        dev->Funcs->ResetPlayback(dev);
        dev->Flags &= ~0x80000000u;
    }
    ALuint freq = dev->Frequency, numAux = dev->NumAuxSends;
    ALuint mono = dev->NumMonoSources, stereo = dev->NumStereoSources;
    unsigned int flags = 0; // bit1 freq, bit2 chans, bit3 type (dari log '*')
    if (attrList) {
        for (int i = 0; attrList[i]; i += 2) {
            switch (attrList[i]) {
            case ALC_FREQUENCY: freq = (ALuint)attrList[i + 1]; flags |= 2; break;
            case ALC_MAX_AUXILIARY_SENDS: numAux = (ALuint)attrList[i + 1]; break;
            case ALC_STEREO_SOURCES: {
                ALuint v = (ALuint)attrList[i + 1];
                if (v > dev->MaxNoOfSources) v = dev->MaxNoOfSources;
                stereo = v; mono = dev->MaxNoOfSources - v;
                break;
            }
            case ALC_MONO_SOURCES: {
                ALuint v = (ALuint)attrList[i + 1];
                if (v > dev->MaxNoOfSources) v = dev->MaxNoOfSources;
                mono = v; stereo = dev->MaxNoOfSources - v;
                break;
            }
            default: break;
            }
        }
    }
    int mob;
    if (MobConfigValue(9, &mob)) freq = (ALuint)mob;      // MOB override TERAMATI
    if (MobConfigValue(8, &mob)) numAux = (ALuint)mob;
    if (freq < 8000) freq = 8000;                          // clamp TERAMATI 0x1f40
    // UpdateSize diskala proporsional freq, dibulatkan ke kelipatan 4 bila CPUCap SSE
    ALuint updateSize = (ALuint)((uint64_t)dev->UpdateSize * freq / dev->Frequency);
    if (numAux < 4) numAux = 4;                            // TERAMATI csel lo -> 4
    if (CPUCapFlags & 1) updateSize = (updateSize + 3) & ~3u;
    dev->UpdateSize = updateSize;
    dev->Frequency = freq;
    dev->NumMonoSources = mono;
    dev->NumStereoSources = stereo;
    dev->NumAuxSends = numAux;
    dev->Flags = (dev->Flags & 0x80000000u) | flags;
    if (LogLevel >= 3)
        al_print("(II)", "UpdateDeviceParams",
                 "Pre-reset: %s%s, %s%s, %s%uhz, %u update size x%d\n",
                 (flags & 4) ? "*" : "", DevFmtChannelsString(dev->FmtChans),
                 (flags & 8) ? "*" : "", DevFmtTypeString(dev->FmtType),
                 (flags & 2) ? "*" : "", dev->Frequency, dev->UpdateSize,
                 dev->NumUpdates);
    if (!dev->Funcs->ResetPlayback(dev)) return ALC_INVALID_DEVICE;
    // HRTF: config key 10 / ex.EnableHrtf (INFERENSI); stereo saja
    dev->Hrtf = nullptr;
    int hrtfCfg = 0;
    bool wantHrtf = dev->ex.EnableHrtf || (MobConfigValue(10, &hrtfCfg) && hrtfCfg);
    if (wantHrtf && dev->FmtChans == DevFmtStereo) {
        dev->Hrtf = GetHrtf(dev);
        if (LogLevel >= 3)
            al_print("(II)", "UpdateDeviceParams", "HRTF %s\n",
                     dev->Hrtf ? "enabled" : "disabled");
    }
    // BS2B: level config key 11; tanpa HRTF + stereo -> alokasi bs2b (0x68 byte TERAMATI)
    if (!dev->Hrtf && dev->FmtChans == DevFmtStereo) {
        int level = dev->Bs2bLevel;
        if (MobConfigValue(11, &mob)) level = mob;
        dev->Bs2bLevel = level;
        if (level != 0) {
            if (!dev->Bs2b) dev->Bs2b = (bs2b *)calloc(1, 0x68);
            if (dev->Bs2b) {
                // koefisien bs2b dihitung exp() di aslinya (shortcut: simpan level+freq)
                int *fields = (int *)dev->Bs2b;
                fields[1] = (int)dev->Frequency;
                if (LogLevel >= 3)
                    al_print("(II)", "UpdateDeviceParams", "BS2B level %d\n", level);
            }
        } else {
            free(dev->Bs2b); dev->Bs2b = nullptr;
            if (LogLevel >= 3) al_print("(II)", "UpdateDeviceParams", "BS2B disabled\n");
        }
    } else {
        free(dev->Bs2b); dev->Bs2b = nullptr;
    }
    if ((CPUCapFlags & 1) && (dev->UpdateSize & 3) && LogLevel >= 2)
        al_print("(WW)", "UpdateDeviceParams",
                 "SSE performs best with multiple of 4 update sizes (%u)\n", dev->UpdateSize);
    aluInitPanning(dev);
    return ALC_NO_ERROR;
}
} // namespace

ALCcontext *alcCreateContext(ALCdevice *device, const ALCint *attrList) {
    LockLists();
    ALCdevice *dev = VerifyDevice(device);
    if (!dev) {
        UnlockLists();
        SetNullError(ALC_INVALID_DEVICE);
        return nullptr;
    }
    if (dev->Type == Capture || !dev->Connected) {
        UnlockLists();
        SetDeviceError(dev, ALC_INVALID_DEVICE);
        ALCdevice_DecRef(dev);
        return nullptr;
    }
    dev->LastError = ALC_NO_ERROR;
    ALCenum err = ALC_NO_ERROR;
    if (dev->Type == Loopback) {
        // attr wajib: frequency + format channels/type (flags 1|2|4 TERAMATI)
        unsigned int flags = 0;
        ALuint freq = dev->Frequency, numAux = dev->NumAuxSends;
        ALuint mono = dev->NumMonoSources, stereo = dev->NumStereoSources;
        DevFmtChannels chans = dev->FmtChans;
        DevFmtType type = dev->FmtType;
        if (!attrList) {
            if (LogLevel >= 2)
                al_print("(WW)", "UpdateDeviceParams",
                         "Missing attributes for loopback device\n");
            err = ALC_INVALID_VALUE;
        } else {
            for (int i = 0; attrList[i]; i += 2) {
                switch (attrList[i]) {
                case ALC_FREQUENCY:
                    if ((ALuint)attrList[i + 1] >> 6 < 125) err = ALC_INVALID_VALUE;
                    freq = (ALuint)attrList[i + 1]; flags |= 1; break;
                case ALC_FORMAT_CHANNELS_SOFT: {
                    unsigned int v = (unsigned int)(attrList[i + 1] - DevFmtMono);
                    if (v > 6 || v == 2) err = ALC_INVALID_VALUE; // Rear ditolak TERAMATI
                    chans = (DevFmtChannels)attrList[i + 1]; flags |= 2; break;
                }
                case ALC_FORMAT_TYPE_SOFT: {
                    unsigned int v = (unsigned int)(attrList[i + 1] - DevFmtByte);
                    if (v > 6) err = ALC_INVALID_VALUE;
                    type = (DevFmtType)attrList[i + 1]; flags |= 4; break;
                }
                case ALC_MAX_AUXILIARY_SENDS: numAux = (ALuint)attrList[i + 1]; break;
                case ALC_STEREO_SOURCES: {
                    ALuint v = (ALuint)attrList[i + 1];
                    if (v > dev->MaxNoOfSources) v = dev->MaxNoOfSources;
                    stereo = v; mono = dev->MaxNoOfSources - v; break;
                }
                default: break;
                }
            }
            if (flags != 7) {
                if (LogLevel >= 2)
                    al_print("(WW)", "UpdateDeviceParams",
                             "Missing format for loopback device\n");
                err = ALC_INVALID_VALUE;
            }
        }
        if (err == ALC_NO_ERROR) {
            dev->Frequency = freq; dev->FmtChans = chans; dev->FmtType = type;
            dev->NumAuxSends = numAux; dev->NumMonoSources = mono;
            dev->NumStereoSources = stereo;
            if (!dev->Funcs->ResetPlayback(dev)) err = ALC_INVALID_DEVICE;
            else aluInitPanning(dev);
        }
    } else {
        err = UpdateDeviceParams(dev, attrList);
    }
    if (err != ALC_NO_ERROR) {
        // jalur gagal TERAMATI: Connected=false, stop sumber konteks lain, error
        dev->Funcs->Lock(dev);
        dev->Connected = ALC_FALSE;
        for (ALCcontext *ctx = dev->ContextList; ctx; ctx = ctx->next) {
            ctx->ActiveSourceCount = 0;
            for (int i = 0; i < ctx->MaxActiveSources; i++) {
                void *src = ctx->ActiveSources ? ctx->ActiveSources[i] : nullptr;
                if (!src) continue;
                int *state = (int *)((char *)src + 0x80);
                if (*state == 0x1012) *state = 0x1014; // PLAYING -> STOPPED TERAMATI
                *(int *)((char *)src + 0x8c) = *(int *)((char *)src + 0x98);
                *(int *)((char *)src + 0x88) = 0;
                *(int *)((char *)src + 0x8c) = 0;
            }
        }
        dev->Funcs->Unlock(dev);
        UnlockLists();
        SetDeviceError(dev, err);
        ALCdevice_DecRef(dev);
        return nullptr;
    }
    // alokasi konteks + listener (0x14b byte TERAMATI) + ActiveSources
    ALCcontext *ctx = (ALCcontext *)calloc(1, sizeof(ALCcontext));
    void *listener = calloc(1, 0x14b);
    if (ctx) {
        ctx->MaxActiveSources = (ALsizei)dev->MaxNoOfSources;
        ctx->ActiveSources = (void **)malloc(sizeof(void *) * ctx->MaxActiveSources);
        ctx->MaxActiveEffectSlots = (ALsizei)dev->AuxiliaryEffectSlotMax;
        ctx->ActiveEffectSlots =
            (ALeffectslot **)calloc(ctx->MaxActiveEffectSlots, sizeof(void *));
    }
    if (!ctx || !listener || !ctx->ActiveSources) {
        free(listener);
        if (ctx) { free(ctx->ActiveSources); free(ctx->ActiveEffectSlots); free(ctx); }
        if (!dev->ContextList) {
            dev->Funcs->ResetPlayback(dev);
            dev->Flags &= ~0x80000000u;
        }
        UnlockLists();
        SetDeviceError(dev, ALC_OUT_OF_MEMORY);
        ALCdevice_DecRef(dev);
        return nullptr;
    }
    ctx->ref = 1;
    ctx->Listener = (ALlistener *)listener;
    ctx->Device = dev; // ref VerifyDevice dipindah ke konteks
    ctx->SourceMap.limit = dev->MaxNoOfSources;
    ctx->EffectSlotMap.limit = dev->AuxiliaryEffectSlotMax;
    ctx->DistanceModel = 0xD002; // AL_INVERSE_DISTANCE_CLAMPED
    ctx->DopplerFactor = 1.0f;
    ctx->DopplerVelocity = 1.0f;
    ctx->SpeedOfSound = 343.3f;
    ctx->ExtensionList =
        "AL_EXT_ALAW AL_EXT_DOUBLE AL_EXT_EXPONENT_DISTANCE AL_EXT_FLOAT32 "
        "AL_EXT_IMA4 AL_EXT_LINEAR_DISTANCE AL_EXT_MCFORMATS AL_EXT_MULAW "
        "AL_EXT_MULAW_MCFORMATS AL_EXT_OFFSET AL_EXT_source_distance_model "
        "AL_LOKI_quadriphonic AL_SOFT_buffer_samples AL_SOFT_buffer_sub_data "
        "AL_SOFTX_deferred_updates AL_SOFT_direct_channels AL_SOFT_loop_points "
        "AL_SOFT_source_latency";
    // listener default: gain 1 di beberapa field (pola str 1.0f TERAMATI, shortcut)
    float *lf = (float *)listener;
    lf[0x30 / 4] = lf[0x34 / 4] = lf[0x28 / 4] = lf[0x38 / 4] = 1.0f;
    lf[0x4c / 4] = lf[0x60 / 4] = lf[0x74 / 4] = 1.0f;
    // link ke ContextList (prepend, CAS di aslinya)
    dev->Funcs->Lock(dev);
    ctx->next = dev->ContextList;
    dev->ContextList = ctx;
    dev->Funcs->Unlock(dev);
    if (!(dev->Flags & 0x80000000u)) {
        dev->Funcs->StartPlayback(dev);
        dev->Flags |= 0x80000000u;
    }
    UnlockLists();
    if (LogLevel >= 3) al_print("(II)", "alcCreateContext", "Created context %p\n", ctx);
    return ctx;
}

ALCdevice *alcOpenDevice(const ALCchar *deviceName) {
    pthread_once(&alc_config_once, alc_initconfig);
    if (!PlaybackBackend || !PlaybackBackend->funcs) {
        // Batch59: backend playback kosong ->
        // ALC_INVALID_VALUE (0xa004), bukan INVALID_DEVICE.
        // TERAMATI disasm alcOpenDevice 0x2fd024-0x2fd028
        // cbz PlaybackBackend.name -> 0x2fd1c0 mov w9,#0xa004
        // + batch58 alcOpenDevice 4 (playback NULL, capture
        // ada) lastNull orig=0000a004 rev=0000a001. Jalur
        // capture (alcCaptureOpenDevice) sudah a004.
        SetNullError(ALC_INVALID_VALUE);
        return nullptr;
    }
    // Batch54: normalisasi nama sebelum alokasi, pola
    // alcCaptureOpenDevice. TERAMATI batch53
    // alcOpenDevice1 ("Fab Device"): log pertama orig
    // strcasecmp("Fab Device","OpenAL Soft")=-9, rev
    // langsung malloc device. Nama kosong/"OpenAL Soft"/
    // "openal-soft" -> null untuk OpenPlayback.
    // Batch55: cek kedua juga strcasecmp (TERAMATI
    // batch54 alcOpenDevice1 log @2 orig
    // strcasecmp("Fab Device","openal-soft")=-9 vs rev
    // malloc; strcmp lama tak terlog recorder).
    if (deviceName &&
        (deviceName[0] == '\0' ||
         strcasecmp(deviceName, "OpenAL Soft") == 0 ||
         strcasecmp(deviceName, "openal-soft") == 0))
        deviceName = nullptr;
    ALCdevice *dev = AllocDevice(Playback, PlaybackBackend->funcs, true);
    if (!dev) { SetNullError(ALC_OUT_OF_MEMORY); return nullptr; }
    InitDeviceDefaults(dev);
    // config "openal-soft": channels/sample-type/format/frequency/dll (GetConfigValue)
    const char *cfg;
    if ((cfg = GetConfigValue("openal-soft", "channels", nullptr)) != nullptr) {
        struct E { const char *name; DevFmtChannels c; };
        static const E table[] = {{"mono", DevFmtMono}, {"stereo", DevFmtStereo},
                                  {"quad", DevFmtQuad}, {"surround51", DevFmtX51},
                                  {"surround61", DevFmtX61}, {"surround71", DevFmtX71}};
        bool ok = false;
        for (const E &e : table)
            if (strcasecmp(cfg, e.name) == 0) { dev->FmtChans = e.c; ok = true; break; }
        if (!ok && LogLevel >= 1)
            al_print("(EE)", "alcOpenDevice", "Unsupported channels: %s\n", cfg);
        else dev->Flags |= 0x14; // TERAMATI flags sesudah config channels
    }
    if ((cfg = GetConfigValue("openal-soft", "sample-type", nullptr)) != nullptr) {
        struct E { const char *name; DevFmtType t; };
        static const E table[] = {{"int8", DevFmtByte}, {"uint8", DevFmtUByte},
                                  {"int16", DevFmtShort}, {"uint16", DevFmtUShort},
                                  {"int32", DevFmtInt}, {"uint32", DevFmtUInt},
                                  {"float32", DevFmtFloat}};
        bool ok = false;
        for (const E &e : table)
            if (strcasecmp(cfg, e.name) == 0) { dev->FmtType = e.t; ok = true; break; }
        if (!ok && LogLevel >= 1)
            al_print("(EE)", "alcOpenDevice", "Unsupported sample-type: %s\n", cfg);
        else dev->Flags |= 0x14;
    }
    if ((cfg = GetConfigValue("openal-soft", "format", nullptr)) != nullptr) {
        if (LogLevel >= 2)
            al_print("(WW)", "alcOpenDevice",
                     "Option 'format' is deprecated, please use 'channels' and "
                     "'sample-type'\n");
        // AL_FORMAT_*32/16/8 x mono/stereo/quad/51/61/71 (string TERAMATI)
        static const char *chans[] = {"MONO", "STEREO", "QUAD", "51CHN", "61CHN", "71CHN"};
        static const DevFmtChannels cvals[] = {DevFmtMono, DevFmtStereo, DevFmtQuad,
                                               DevFmtX51, DevFmtX61, DevFmtX71};
        bool ok = false;
        for (int i = 0; i < 6 && !ok; i++) {
            char buf[32];
            snprintf(buf, sizeof(buf), "AL_FORMAT_%s32", chans[i]);
            if (strcasecmp(cfg, buf) == 0) { dev->FmtChans = cvals[i]; dev->FmtType = DevFmtFloat; ok = true; }
            snprintf(buf, sizeof(buf), "AL_FORMAT_%s16", chans[i]);
            if (strcasecmp(cfg, buf) == 0) { dev->FmtChans = cvals[i]; dev->FmtType = DevFmtShort; ok = true; }
            snprintf(buf, sizeof(buf), "AL_FORMAT_%s8", chans[i]);
            if (strcasecmp(cfg, buf) == 0) { dev->FmtChans = cvals[i]; dev->FmtType = DevFmtUByte; ok = true; }
        }
        if (!ok && LogLevel >= 1)
            al_print("(EE)", "alcOpenDevice", "Unsupported format: %s\n", cfg);
        else dev->Flags |= 0x28;
    }
    if ((cfg = GetConfigValue("openal-soft", "frequency", nullptr)) != nullptr) {
        long freq = strtol(cfg, nullptr, 0);
        if (freq < 8000) {
            if (LogLevel >= 1)
                al_print("(EE)", "alcOpenDevice", "%uhz request clamped to %uhz minimum\n",
                         (unsigned)freq, 8000u);
            freq = 8000;
        }
        dev->Frequency = (ALuint)freq;
        dev->Flags |= 2;
    }
    if ((cfg = GetConfigValue("openal-soft", "periods", nullptr)) != nullptr) {
        long v = strtol(cfg, nullptr, 0);
        if (v >= 2 && v <= 16) dev->NumUpdates = (ALuint)v;
    }
    if ((cfg = GetConfigValue("openal-soft", "period_size", nullptr)) != nullptr) {
        long v = strtol(cfg, nullptr, 0);
        if (v >= 64 && v <= 8192) dev->UpdateSize = (ALuint)v;
    }
    if ((cfg = GetConfigValue("openal-soft", "sources", nullptr)) != nullptr) {
        long v = strtol(cfg, nullptr, 0);
        if (v >= 8 && v <= 1024) {
            dev->MaxNoOfSources = (ALuint)v;
            dev->NumMonoSources = (ALuint)v - 1;
            dev->NumStereoSources = 1;
        }
    }
    if ((cfg = GetConfigValue("openal-soft", "slots", nullptr)) != nullptr) {
        long v = strtol(cfg, nullptr, 0);
        if (v >= 1 && v <= 64) dev->AuxiliaryEffectSlotMax = (ALuint)v;
    }
    if ((cfg = GetConfigValue("openal-soft", "sends", nullptr)) != nullptr) {
        long v = strtol(cfg, nullptr, 0);
        if (v >= 1 && v <= 16) dev->NumAuxSends = (ALuint)v;
    }
    if (ALCenum err = dev->Funcs->OpenPlayback(dev, deviceName)) {
        // Batch56: jalur gagal TANPA DecRef/ClosePlayback.
        // TERAMATI disasm 0x2fd864-0x2fd8ac + batch55
        // alcOpenDevice2 log @7 orig free(H+0) vs rev
        // ClosePlayback: mutex_destroy, al_free poison-
        // walk, baru SetNullError (pola capture).
        pthread_mutex_destroy(dev->MutexPtr());
        FreeDeviceMem(dev);
        SetNullError(err);
        return nullptr;
    }
    // Batch58: TANPA strdup nama default sesudah OpenPlayback
    // sukses. TERAMATI disasm alcOpenDevice 0x2fd864-0x2fd8b0:
    // cbz w20 -> langsung cek DefaultEffect, tidak ada cek
    // DeviceName/strdup; batch57 alcOpenDevice 3 (backend tak
    // mengisi nama) orig langsung open dev=1 vs rev
    // strdup("OpenAL Soft"). Nama null dibiarkan null.
    // Default slot hanya bila DefaultEffect.type != 0 (TERAMATI
    // 0x2fd8b4 cbz -> LinkDevice). Slot embedded sesudah ALCdevice;
    // InitEffectSlot ter-inline asli 0x2fd8d8-0x2fd938, lalu
    // InitializeEffect(dev, slot, &DefaultEffect) 0x2fd94c return
    // ALenum: 0 sukses; nonzero -> Destroy EffectState,
    // DefaultSlot=NULL, log, device TETAP dibuka (0x2fd950 cbz).
    if (*(ALenum *)DefaultEffect != 0) {
        dev->DefaultSlot = (ALeffectslot *)(((std::uintptr_t)dev + sizeof(ALCdevice) + 0xf) & ~(std::uintptr_t)0xf);
        if (InitEffectSlot(dev->DefaultSlot) != 0) {
            dev->DefaultSlot = nullptr;
            if (LogLevel != 0)
                al_print("(EE)", "alcOpenDevice", "Failed to initialize the default effect slot\n");
        } else if (InitializeEffect(dev, dev->DefaultSlot, DefaultEffect) != 0) {
            void *state = *(void **)((char *)dev->DefaultSlot + 0xf0);
            ((void (*)(void *))*(void **)state)(state);
            dev->DefaultSlot = nullptr;
            if (LogLevel != 0)
                al_print("(EE)", "alcOpenDevice", "Failed to initialize the default effect\n");
        }
    }
    LinkDevice(dev);
    if (LogLevel >= 3)
        al_print("(II)", "alcOpenDevice", "Created device %p, \"%s\"\n", dev, dev->DeviceName);
    return dev;
}

ALCboolean alcCloseDevice(ALCdevice *device) {
    ALCdevice *dev = VerifyDevice(device);
    if (!dev) { SetNullError(ALC_INVALID_DEVICE); return ALC_FALSE; }
    if (dev->Type == Capture) { // TERAMATI cmp Type,1 -> invalid
        SetDeviceError(dev, ALC_INVALID_DEVICE);
        ALCdevice_DecRef(dev);
        return ALC_FALSE;
    }
    UnlinkDevice(dev);
    while (dev->ContextList) {
        ALCcontext *ctx = dev->ContextList;
        if (LogLevel >= 2) al_print("(WW)", "alcCloseDevice", "Releasing context %p\n", ctx);
        ReleaseContext(ctx, dev);
    }
    // TERAMATI orig 0x2feab0: hanya StopPlayback (Funcs[4])
    // bila Flags bit31 running, lalu flag dibersihkan;
    // ClosePlayback terjadi sekali di ALCdevice_DecRef ref->0.
    // Rev lama memanggil ClosePlayback eksplisit di sini juga
    // (double-close sesudah DecRef diperbaiki batch37).
    if (dev->Flags & 0x80000000u)
        dev->Funcs->StopPlayback(dev);
    dev->Flags &= ~0x80000000u;
    ALCdevice_DecRef(dev); // ref VerifyDevice
    ALCdevice_DecRef(dev); // ref pemilik
    return ALC_TRUE;
}

ALCint alcGetDeviceReferenceCount(ALCdevice *device) {
    // Batch47 (batch46 A/B): device playback terdaftar
    // return ref-nya (4,2 cocok), device tak terdaftar
    // return -1 DAN LastNullDeviceError=0xa001 di orig
    // (globals lastNull orig 0000a001, rev 0; satu-satunya
    // failure case_batch2_alc). Batch45 strayErr yang
    // dibaca adalah LastError device (+0x50), bukan error
    // null global. Capture terdaftar juga -1 (batch45),
    // jadi capture diperlakukan tidak ketemu.
    LockLists();
    ALCdevice *found = nullptr;
    for (ALCdevice *d = DeviceList; d; d = d->next)
        if (d == device) {
            if (d->Type != Capture) found = d;
            break;
        }
    ALCint ref = found ? (ALCint)found->ref : -1;
    UnlockLists();
    if (!found) SetNullError(ALC_INVALID_DEVICE);
    return ref;
}

ALCdevice *alcCaptureOpenDevice(const ALCchar *deviceName, ALCuint frequency,
                                ALCenum format, ALCsizei buffersize) {
    // Urutan orig disasm 0x2fec90 (batch4): pthread_once;
    // CaptureBackend.name null / buffersize<=0 ->
    // ALC_INVALID_VALUE; nama null/kosong/"OpenAL Soft"/
    // "openal-soft" dinormalisasi null; alokasi+memset;
    // Flags|=0xe; Frequency apa adanya (0 diterima); format
    // didekomposisi SESUDAH alokasi (invalid -> bebas device,
    // ALC_INVALID_ENUM); UpdateSize=buffersize, NumUpdates=1;
    // OpenCapture(Funcs+0x28) nonzero -> bebas device, error
    // disimpan; DeviceName TIDAK diisi bila backend kosong;
    // prepend DeviceList; log LogLevel>=3.
    // Model rev Backend pointer (orig inline 0x90) diungkap
    // di test batch4; field device layout orig.
    pthread_once(&alc_config_once, alc_initconfig);
    if (!CaptureBackend || !CaptureBackend->name ||
        !CaptureBackend->funcs || buffersize <= 0) {
        SetNullError(ALC_INVALID_VALUE);
        return nullptr;
    }
    if (deviceName &&
        (deviceName[0] == '\0' ||
         strcmp(deviceName, "OpenAL Soft") == 0 ||
         strcmp(deviceName, "openal-soft") == 0))
        deviceName = nullptr;
    ALCdevice *dev = AllocDevice(Capture, CaptureBackend->funcs);
    if (!dev) { SetNullError(ALC_OUT_OF_MEMORY); return nullptr; }
    dev->BufferMap.limit = dev->EffectMap.limit =
        dev->FilterMap.limit = -1;
    dev->Flags |= 0xe;
    dev->Frequency = frequency;
    DevFmtChannels chans; DevFmtType type;
    if (!DecomposeFormat(format, &chans, &type)) {
        pthread_mutex_destroy(dev->MutexPtr());
        FreeDeviceMem(dev);
        SetNullError(ALC_INVALID_ENUM);
        return nullptr;
    }
    dev->UpdateSize = (ALuint)buffersize;
    dev->NumUpdates = 1;
    dev->FmtChans = chans;
    dev->FmtType = type;
    if (ALCenum err = dev->Funcs->OpenCapture(dev, deviceName)) {
        pthread_mutex_destroy(dev->MutexPtr());
        FreeDeviceMem(dev);
        SetNullError(err);
        return nullptr;
    }
    LinkDevice(dev);
    if (LogLevel >= 3)
        al_print("(II)", "alcCaptureOpenDevice", "Created device %p, \"%s\"\n", dev,
                 dev->DeviceName);
    return dev;
}

ALCboolean alcCaptureCloseDevice(ALCdevice *device) {
    // TERAMATI disasm ab39a4ce 0x2ff0c0: cari di DeviceList di
    // bawah ListLock TANPA IncRef, unlink di lock yang sama,
    // unlock, ALCdevice_DecRef SEKALI, return 1. CloseCapture
    // tidak dipanggil. Tidak ketemu -> LastNullDeviceError
    // A001; ketemu tapi Type != Capture -> dev->LastError A001.
    LockLists();
    ALCdevice **pp = (ALCdevice **)&DeviceList;
    while (*pp && *pp != device)
        pp = (ALCdevice **)&(*pp)->next;
    ALCdevice *dev = *pp;
    if (!dev || dev->Type != Capture) {
        SetDeviceError(dev, ALC_INVALID_DEVICE);
        UnlockLists();
        return ALC_FALSE;
    }
    *pp = dev->next;
    UnlockLists();
    ALCdevice_DecRef(dev);
    return ALC_TRUE;
}

void alcCaptureStart(ALCdevice *device) {
    ALCdevice *dev = VerifyDevice(device);
    if (!dev || dev->Type != Capture) {
        SetDeviceError(dev, ALC_INVALID_DEVICE);
        if (dev) ALCdevice_DecRef(dev);
        return;
    }
    dev->Funcs->Lock(dev);
    if (dev->Connected && !(dev->Flags & 0x80000000u)) {
        dev->Funcs->StartCapture(dev);
        dev->Flags |= 0x80000000u;
    }
    dev->Funcs->Unlock(dev);
    ALCdevice_DecRef(dev);
}
void alcCaptureStop(ALCdevice *device) {
    ALCdevice *dev = VerifyDevice(device);
    if (!dev || dev->Type != Capture) {
        SetDeviceError(dev, ALC_INVALID_DEVICE);
        if (dev) ALCdevice_DecRef(dev);
        return;
    }
    dev->Funcs->Lock(dev);
    if (dev->Flags & 0x80000000u) dev->Funcs->StopCapture(dev);
    dev->Flags &= ~0x80000000u;
    dev->Funcs->Unlock(dev);
    ALCdevice_DecRef(dev);
}
void alcCaptureSamples(ALCdevice *device, ALCvoid *buffer, ALCsizei samples) {
    ALCdevice *dev = VerifyDevice(device);
    if (!dev || dev->Type != Capture) {
        SetDeviceError(dev, ALC_INVALID_DEVICE);
        if (dev) ALCdevice_DecRef(dev);
        return;
    }
    // TERAMATI disasm ab39a4ce 0x2FF574: Lock dulu, tanpa
    // cek buffer null; samples<0 atau avail<samples ->
    // ALC_INVALID_VALUE tanpa CaptureSamples (bukan clamp);
    // return CaptureSamples adalah kode error. Error
    // disimpan sesudah Unlock (batch42 alcCaptureSamples).
    dev->Funcs->Lock(dev);
    ALCenum err;
    if (samples < 0) {
        err = ALC_INVALID_VALUE;
    } else {
        ALCuint avail = dev->Funcs->AvailableSamples(dev);
        err = avail < (ALCuint)samples
                  ? ALC_INVALID_VALUE
                  : dev->Funcs->CaptureSamples(dev, buffer,
                                                (ALCuint)samples);
    }
    dev->Funcs->Unlock(dev);
    if (err) SetDeviceError(dev, err);
    ALCdevice_DecRef(dev);
}

ALCdevice *alcLoopbackOpenDeviceSOFT(const ALCchar *deviceName) {
    pthread_once(&alc_config_once, alc_initconfig);
    if (deviceName && strcmp(deviceName, "Loopback") != 0 &&
        strcmp(deviceName, "OpenAL Soft") != 0) {
        SetNullError(ALC_INVALID_VALUE);
        return nullptr;
    }
    if (!BackendLoopback || !BackendLoopback->funcs) {
        SetNullError(ALC_INVALID_DEVICE);
        return nullptr;
    }
    ALCdevice *dev = AllocDevice(Loopback, BackendLoopback->funcs);
    if (!dev) { SetNullError(ALC_OUT_OF_MEMORY); return nullptr; }
    InitDeviceDefaults(dev);
    if (dev->Funcs->OpenPlayback &&
        dev->Funcs->OpenPlayback(dev, deviceName) != ALC_NO_ERROR) {
        SetNullError(ALC_INVALID_DEVICE);
        ALCdevice_DecRef(dev);
        return nullptr;
    }
    if (!dev->DeviceName) dev->DeviceName = strdup("Loopback");
    LinkDevice(dev);
    if (LogLevel >= 3)
        al_print("(II)", "alcLoopbackOpenDeviceSOFT", "Created device %p\n", dev);
    return dev;
}

ALCboolean alcIsRenderFormatSupportedSOFT(ALCdevice *device, ALCsizei freq,
                                          ALCenum channels, ALCenum type) {
    ALCdevice *dev = VerifyDevice(device);
    if (!dev || dev->Type != Loopback) {
        SetDeviceError(dev, ALC_INVALID_DEVICE);
        if (dev) ALCdevice_DecRef(dev);
        return ALC_FALSE;
    }
    ALCboolean ok = ALC_TRUE;
    if (freq < 8000) ok = ALC_FALSE;
    unsigned int c = (unsigned int)(channels - DevFmtMono);
    if ((c > 6 && channels != DevFmtX51Side) || channels == DevFmtRear) ok = ALC_FALSE;
    unsigned int t = (unsigned int)(type - DevFmtByte);
    if (t > 6) ok = ALC_FALSE;
    if (!ok) SetDeviceError(dev, ALC_INVALID_VALUE);
    ALCdevice_DecRef(dev);
    return ok;
}

void alcRenderSamplesSOFT(ALCdevice *device, ALCvoid *buffer, ALCsizei samples) {
    ALCdevice *dev = VerifyDevice(device);
    if (!dev || dev->Type != Loopback) {
        SetDeviceError(dev, ALC_INVALID_DEVICE);
        if (dev) ALCdevice_DecRef(dev);
        return;
    }
    if (samples < 0 || !buffer) {
        SetDeviceError(dev, ALC_INVALID_VALUE);
        ALCdevice_DecRef(dev);
        return;
    }
    dev->Funcs->Lock(dev);
    aluMixData(dev, buffer, samples);
    dev->Funcs->Unlock(dev);
    ALCdevice_DecRef(dev);
}

void alc_initconfig() {
    // Transkripsi batch52 dari disasm orig 0x2fdb94.
    // Koreksi inferensi batch51: LogLevel TIDAK di-reset
    // ke 1 bila env absen (mutasi fixture 1^0x10=17 pada
    // getenv pertama membuat gate >=3 orig aktif), dan
    // Supported backends dicetak segera sesudah LOGFILE
    // dengan gate >=3, bukan di akhir dengan gate >=1.
    // Config cpu/resampler/trap/drivers/boost/emulate
    // dibaca dari tabel MOB g_mob_configGlobals (id dari
    // g_ex_configPairs index+1), bukan GetConfigValue
    // "openal-soft"; hanya excludefx yang lewat
    // GetConfigValue(nullptr,"excludefx","").
    const char *env = getenv("ALSOFT_LOGLEVEL");
    if (env) {
        long level = strtol(env, nullptr, 0);
        if (static_cast<unsigned long>(level) <= 4)
            LogLevel = static_cast<int>(level);
    }
    env = getenv("ALSOFT_LOGFILE");
    if (env && env[0]) {
        FILE *f = fopen(env, "wat");
        if (f) LogFile = f;
        else if (LogLevel != 0)
            al_print("(EE)", "alc_initconfig",
                     "Failed to open log file '%s'\n", env);
    }
    if (LogLevel >= 3) {
        char buf[1024] = {};
        std::size_t off = 0;
        bool first = true;
        for (int i = 0; i < 8 && BackendList[i]; ++i) {
            const char *name = BackendList[i]->name
                                   ? BackendList[i]->name : "";
            int n = snprintf(buf + off, sizeof(buf) - off,
                             first ? "%s" : ", %s", name);
            if (n < 0) break;
            if (static_cast<std::size_t>(n) >= sizeof(buf) - off) {
                off = sizeof(buf) - 1;
                break;
            }
            off += static_cast<std::size_t>(n);
            first = false;
        }
        al_print("(II)", "alc_initconfig",
                 "Supported backends: %s\n", buf);
    }
    // id1 disable_cpu_exts: parse token koma, skip spasi
    // awal token; token valid tepat sse/neon. Parsing ini
    // tidak mengubah CPUCapFlags (TERAMATI).
    const char *cfg = nullptr;
    if (MobConfigString(1, &cfg) && cfg &&
        strcasecmp(cfg, "all") != 0) {
        const char *ptr = cfg;
        while (*ptr) {
            while (*ptr == ' ') ++ptr;
            if (!*ptr) break;
            const char *comma = strchr(ptr, ',');
            std::size_t len = comma
                ? static_cast<std::size_t>(comma - ptr)
                : strlen(ptr);
            bool valid =
                (len == 3 && strncasecmp(ptr, "sse", 3) == 0) ||
                (len == 4 && strncasecmp(ptr, "neon", 4) == 0);
            if (!valid && LogLevel >= 2) {
                char token[256];
                std::size_t copy = len < sizeof(token) - 1
                                       ? len : sizeof(token) - 1;
                memcpy(token, ptr, copy);
                token[copy] = '\0';
                al_print("(WW)", "alc_initconfig",
                         "Invalid CPU extension \"%s\"\n", token);
            }
            if (!comma) break;
            ptr = comma + 1;
        }
    }
    // FillCPUCaps ter-inline: argumen tetap "",""," -none-"
    // pada jalur ini (TERAMATI), lalu dua global dinolkan.
    if (LogLevel >= 3)
        al_print("(II)", "FillCPUCaps", "Got caps:%s%s%s\n",
                 "", "", " -none-");
    RTPrioLevel = 0;
    CPUCapFlags = 0;
    int mobInt = 0;
    if (MobConfigValue(2, &mobInt)) RTPrioLevel = mobInt;
    // id3 resampler: urutan strcasecmp point/none/linear/
    // cubic, lalu jalur numerik strtol 0..2 tanpa sisa.
    cfg = nullptr;
    if (MobConfigString(3, &cfg) && cfg) {
        if (strcasecmp(cfg, "point") == 0)
            DefaultResampler = 0;
        else if (strcasecmp(cfg, "none") == 0)
            DefaultResampler = 0;
        else if (strcasecmp(cfg, "linear") == 0)
            DefaultResampler = 1;
        else if (strcasecmp(cfg, "cubic") == 0)
            DefaultResampler = 2;
        else {
            char *end = nullptr;
            long value = strtol(cfg, &end, 0);
            if (static_cast<unsigned long>(value) <= 2 &&
                end && *end == '\0')
                DefaultResampler = static_cast<int>(value);
            else if (LogLevel >= 2)
                al_print("(WW)", "alc_initconfig",
                         "Invalid resampler: %s\n", cfg);
        }
    }
    // Trap: ALSOFT_TRAP_ERROR true/1 menyetel keduanya dan
    // melewati env/config per-jenis. Selain itu env
    // menyetel, lalu config id4/id5 menimpa bila ada.
    auto envTrue = [](const char *value) {
        return value &&
               (strcasecmp(value, "true") == 0 ||
                strtol(value, nullptr, 0) == 1);
    };
    env = getenv("ALSOFT_TRAP_ERROR");
    if (envTrue(env)) {
        TrapALError = 1;
        TrapAlcError = 1;
    } else {
        env = getenv("ALSOFT_TRAP_AL_ERROR");
        if (envTrue(env)) TrapALError = 1;
        if (MobConfigValue(4, &mobInt))
            TrapALError = mobInt != 0;
        env = getenv("ALSOFT_TRAP_ALC_ERROR");
        if (envTrue(env)) TrapAlcError = 1;
        if (MobConfigValue(5, &mobInt))
            TrapAlcError = mobInt != 0;
    }
    // id27 reverb boost float: kalikan, bukan assignment.
    float mobFloat = 0.0f;
    if (MobConfigFloat(27, &mobFloat))
        ReverbBoost *= powf(10.0f, mobFloat / 20.0f);
    // id28 emulate_eax: selalu diset, absen -> 0.
    EmulateEAXReverb =
        MobConfigValue(28, &mobInt) ? (mobInt != 0) : 0;
    // Drivers: env, fallback config id6. Token "-nama"
    // menghapus backend; token biasa memindahkan backend
    // cocok (case-sensitive, panjang tepat) ke posisi
    // terpilih berikutnya. Daftar diterminasi di posisi
    // terpilih sesudah string diproses, match atau tidak.
    const char *drivers = getenv("ALSOFT_DRIVERS");
    if (!drivers || !drivers[0]) {
        cfg = nullptr;
        drivers = MobConfigString(6, &cfg) ? cfg : nullptr;
    }
    if (drivers && drivers[0]) {
        int count = 0;
        while (count < 8 && BackendList[count]) ++count;
        int selected = 0;
        const char *ptr = drivers;
        while (*ptr) {
            const char *comma = strchr(ptr, ',');
            std::size_t len = comma
                ? static_cast<std::size_t>(comma - ptr)
                : strlen(ptr);
            if (len > 1 && ptr[0] == '-') {
                for (int i = 0; i < count; ++i) {
                    const char *name = BackendList[i]->name;
                    if (name && strlen(name) == len - 1 &&
                        strncmp(name, ptr + 1, len - 1) == 0) {
                        for (int j = i + 1; j < count; ++j)
                            BackendList[j - 1] = BackendList[j];
                        --count;
                        if (i < selected) --selected;
                        break;
                    }
                }
            } else if (len > 0) {
                for (int i = selected; i < count; ++i) {
                    const char *name = BackendList[i]->name;
                    if (name && strlen(name) == len &&
                        strncmp(name, ptr, len) == 0) {
                        Backend *chosen = BackendList[i];
                        for (int j = i; j > selected; --j)
                            BackendList[j] = BackendList[j - 1];
                        BackendList[selected++] = chosen;
                        break;
                    }
                }
            }
            if (!comma) break;
            ptr = comma + 1;
        }
        if (selected < 8) BackendList[selected] = nullptr;
    }
    // Backend init loop: orig init di Backend+8, funcs
    // inline +0x20 (OpenPlayback +0x20, OpenCapture
    // +0x48); model rev memakai probe(0) sebagai init dan
    // funcs pointer. Berhenti bila init null atau
    // Playback+Capture keduanya sudah terisi.
    for (int i = 0; i < 8 && BackendList[i]; ++i) {
        Backend *backend = BackendList[i];
        if (!backend->probe) break;
        if (PlaybackBackend && CaptureBackend) break;
        if (!backend->probe(0)) {
            if (LogLevel >= 2)
                al_print("(WW)", "alc_initconfig",
                         "Failed to initialize backend \"%s\"\n",
                         backend->name);
            continue;
        }
        if (LogLevel >= 3)
            al_print("(II)", "alc_initconfig",
                     "Initialized backend \"%s\"\n",
                     backend->name);
        if (!PlaybackBackend && backend->funcs &&
            backend->funcs->OpenPlayback) {
            PlaybackBackend = backend;
            if (LogLevel >= 3)
                al_print("(II)", "alc_initconfig",
                         "Added \"%s\" for playback\n",
                         backend->name);
        }
        if (!CaptureBackend && backend->funcs &&
            backend->funcs->OpenCapture) {
            CaptureBackend = backend;
            if (LogLevel >= 3)
                al_print("(II)", "alc_initconfig",
                         "Added \"%s\" for capture\n",
                         backend->name);
        }
    }
    // Loopback init orig tanpa null check; guard rev
    // karena probe loopback rev null (model pointer).
    if (BackendLoopback && BackendLoopback->probe)
        BackendLoopback->probe(0);
    // excludefx: byte array DisabledEffects[0..4] =
    // eaxreverb/reverb/echo/modulator/dedicated, token
    // koma case-sensitive panjang tepat (bukan bitmask).
    cfg = GetConfigValue(nullptr, "excludefx", "");
    if (cfg) {
        static const struct { const char *name; int index; }
            table[] = {{"eaxreverb", 0}, {"reverb", 1},
                       {"echo", 2}, {"modulator", 3},
                       {"dedicated", 4}};
        unsigned char *disabled =
            reinterpret_cast<unsigned char *>(&DisabledEffects);
        const char *ptr = cfg;
        while (*ptr) {
            const char *comma = strchr(ptr, ',');
            std::size_t len = comma
                ? static_cast<std::size_t>(comma - ptr)
                : strlen(ptr);
            for (const auto &entry : table) {
                if (strlen(entry.name) == len &&
                    strncmp(ptr, entry.name, len) == 0)
                    disabled[entry.index] = 1;
            }
            if (!comma) break;
            ptr = comma + 1;
        }
    }
    InitEffect(DefaultEffect); // ter-inline asli, type=0
    env = getenv("ALSOFT_DEFAULT_REVERB");
    if (env && env[0]) {
        LoadReverbPreset(env, DefaultEffect);
    } else {
        cfg = nullptr;
        if (MobConfigString(7, &cfg) && cfg)
            LoadReverbPreset(cfg, DefaultEffect);
    }
}

} // extern "C"

// ---- audit storage rev tak terdefinisi (undefined-only arsip rev,
// 636 objek global symtab asli; sisa sesudah wave32/33) ----
// Definisi storage 12 simbol yang sebelumnya hanya extern di
// semua TU: referensi rev mengikat objek libGTASA.so asli dan
// rev_<nama> adapter tidak ada. Ukuran/alamat/init persis
// symtab+.data/.rodata asli (TERAMATI dari ELF target); .bss
// nol. Objek .data berrelokasi pointer diisi string literal /
// alamat callback yang sama dengan target relokasi aslinya.
// Storage byte (bukan tipe canonical) agar layout header tidak
// berubah; alignas(16) >= alignment alamat asli mana pun.
// CPUCapFlags 0x8b4104 B 4 B (adapter)
alignas(16) unsigned char revstor_13_CPUCapFlags[4] asm("CPUCapFlags");
// ConeScale 0x85d95c D 4 B (adapter)
alignas(16) unsigned char revstor_16_ConeScale[4] asm("ConeScale") = {
    0,0,128,63,
};
// DefaultResampler 0x85dc3c D 4 B (adapter)
alignas(16) char revstor_22_DefaultResampler[4] asm("DefaultResampler") =
    "\001";
// DisabledEffects 0xd3de80 B 15 B (adapter)
alignas(16) unsigned char revstor_23_DisabledEffects[15] asm("DisabledEffects");
// EmulateEAXReverb 0x8b45fc B 1 B (adapter)
alignas(16) unsigned char revstor_28_EmulateEAXReverb[1] asm("EmulateEAXReverb");
// LogFile 0xd3de70 B 8 B (adapter)
alignas(16) unsigned char revstor_60_LogFile[8] asm("LogFile");
// LogLevel 0x85d958 D 4 B (adapter)
alignas(16) char revstor_61_LogLevel[4] asm("LogLevel") =
    "\001";
// ReverbBoost 0x85dc38 D 4 B (adapter)
alignas(16) unsigned char revstor_80_ReverbBoost[4] asm("ReverbBoost") = {
    0,0,128,63,
};
// ZScale 0x85d960 D 4 B (adapter)
alignas(16) unsigned char revstor_125_ZScale[4] asm("ZScale") = {
    0,0,128,63,
};
// apportableOpenALFuncs 0xd3de58 B 24 B (source-only)
alignas(16) unsigned char revstor_152_apportableOpenALFuncs[24] asm("apportableOpenALFuncs");
// g_ex_configPairs 0x824810 D 480 B (adapter)
alignas(16) unsigned long long revstor_255_g_ex_configPairs[60] asm("g_ex_configPairs") = {
    reinterpret_cast<unsigned long long>(""), 0x0ULL, reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("disable_cpu_exts"),
    reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("rt_prio"), reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("resampler"),
    reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("trap_al_error"), reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("trap_alc_error"),
    reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("drivers"), reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("default_reverb"),
    reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("sends"), reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("frequency"),
    reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("hrtf"), reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("wide_stereo"),
    reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("channels"), reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("sample_type"),
    reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("periods"), reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("period_size"),
    reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("sources"), reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("slots"),
    reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("cf_level"), reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("hrtf_tables"),
    reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("layout"), reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("layout_stereo"),
    reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("layout_quad"), reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("layout_surround51"),
    reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("layout_side51"), reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("layout_surround61"),
    reinterpret_cast<unsigned long long>("root"), reinterpret_cast<unsigned long long>("layout_surround71"), reinterpret_cast<unsigned long long>("reverb"), reinterpret_cast<unsigned long long>("boost"),
    reinterpret_cast<unsigned long long>("reverb"), reinterpret_cast<unsigned long long>("emulate_eax"), reinterpret_cast<unsigned long long>("wave"), reinterpret_cast<unsigned long long>("file"),
};
// g_mob_configGlobals 0xd3de50 B 8 B (adapter)
alignas(16) unsigned char revstor_256_g_mob_configGlobals[8] asm("g_mob_configGlobals");
