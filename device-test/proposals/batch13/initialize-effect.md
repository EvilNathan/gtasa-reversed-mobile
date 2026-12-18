# InitializeEffect vs InitEffect — verifikasi disasm Patch B

Tanggal: 2026-12-19 ±04:08 WIB. HEAD `e263084`. Host saja; tidak ada
edit source, commit/push, atau ADB. Hijau host bukan verified;
dokumen ini tidak menaikkan verified.

Bahan: `batch12/warn-attribute-alias.md` Patch B (draf: ganti
pemanggil L32 `InitializeEffect(effect,0)` menjadi `InitEffect(effect)`
tanpa cek return). Lib dibaca saja:
`~/workspace/samptest/app/src/main/jniLibs/arm64-v8a/libGTASA.so`
SHA-256 `ab39a4ce…355` (TERAMATI; bukan target terkunci
`12527bfd…` di `docs/TARGET.md`, tetapi alamat di bawah cocok
ledger yang memang berbasis `ab39a4ce`). Disasm `llvm-objdump`
NDK 26.2.11394342.

## Vonis

**Patch B SALAH arah — jangan terapkan.** `alcOpenDevice` asli
memang memanggil **`InitializeEffect`** 3-argumen (0x2ED3F8,
alAuxEffectSlot.c), bukan `InitEffect` (0x305678, alEffect.c).
Yang salah di rev bukan nama fungsinya, melainkan seluruh model
blok default-slot di `L32Alc.cpp:1254-1274`: argumen, alokasi,
gerbang, dan semantik kegagalan semuanya beda dari asli.
`InitEffect` memang muncul di jalur ini, tetapi di
`alc_initconfig` (ter-inline pada global `DefaultEffect`), bukan
di `alcOpenDevice`.

## Bukti disasm `alcOpenDevice` 0x2FCFF0 (TERAMATI)

Sesudah `OpenPlayback` sukses (`blr` 0x2FD860, `cbz w20` 0x2FD868):

| Alamat | Instruksi | Makna |
|---|---|---|
| 0x2FD8B0-B8 | `ldr w8,[0x8B4108]; cbz w8,0x2FD9C8` | `DefaultEffect.type==0` → lewati default slot sama sekali, langsung LinkDevice. `DefaultSlot` tetap NULL (memset alokasi). |
| 0x2FD8BC-D4 | `x21=align16(dev+0x1622F)`, `x20=dev+0x161E8`, `str x21,[x20]` | Slot **embedded** sesudah `ALCdevice` (0x16220), bukan calloc terpisah; `dev->DefaultSlot` (+0x161E8) menunjuk ke sana. Alokasi playback `malloc(0x1834F)` 0x2FD064 = `al_calloc(16,0x1833F)` = 0x16220+0x2110+0xF. Capture/loopback hanya `malloc(0x16230)` (tanpa slot). |
| 0x2FD8D8-938 | `calloc(1,0x20)` PLT 0x2296F0; vtable `NoneDestroy/DeviceUpdate/Update/Process` 0x2EDDE0/DE4/DEC/DF0; `str x0,[x21,#0xF0]`; `Gain=1.0f` +0xE0, `AuxSendAuto=1` +0xE4, `NeedsUpdate=0` +0xE8; `memset(slot+0x100,0,0x200C)` | `InitEffectSlot` **ter-inline** persis badan 0x2EC070 (instruksi sama). 0x200C di rev adalah ukuran memset WetBuffer ini, bukan alokasi effect. |
| 0x2FD8EC, 994-9C4 | calloc NULL → `slot->EffectState=NULL`, `DefaultSlot=NULL`, log `(EE) Failed to initialize the default effect slot`, lanjut LinkDevice | Kegagalan slot **tidak** menggagalkan device; tidak ada `ClosePlayback`/`ALC_OUT_OF_MEMORY`/`return NULL`. |
| 0x2FD93C-94C | `x1=[x20]` (slot), `x2=0x8B4108` (`&DefaultEffect`), `x0=x19` (dev), `bl 0x2ED3F8 <InitializeEffect>` | Argumen persis `(device, slot, &DefaultEffect)`. Tidak ada `bl InitEffect` di seluruh `alcOpenDevice`. |
| 0x2FD950 | `cbz w0,0x2FD9C8` | Return ALenum: **0 = sukses** lanjut; nonzero = gagal. Kebalikan cek rev `!InitializeEffect(...)`. |
| 0x2FD954-9C4 | `x0=slot->EffectState; blr [x0]` (Destroy); `DefaultSlot=NULL`; log `(EE) Failed to initialize the default effect` bila `LogLevel!=0`; lanjut LinkDevice | Kegagalan effect juga **tidak** menggagalkan device. Quirk: `slot->EffectState` tidak di-NULL-kan di jalur ini. |

`InitializeEffect` asli 0x2ED3F8 (TERAMATI): `x0=device`
(lock via `Funcs+0x58`), `x1=slot`, `x2=effect` (NULL diterima,
type dianggap 0); return `w0=0` sukses, `0xA005` bila alokasi
state gagal (0x2ED710). Cocok tanda tangan L35
`ALenum InitializeEffect(ALCdevice*,ALeffectslot*,const ALeffect*)`
(L35AlHelpers.cpp:415) dan alias nama polosnya — alias itu benar,
pemanggil L32 yang salah.

`InitEffect` asli 0x305678 (TERAMATI): 1 argumen `x0=effect`,
mengisi handler null +0x98..+0xD8, `type=0` di +0, return 0.
Di `alc_initconfig` 0x2FDB94 badan itu ter-inline pada
`DefaultEffect` 0x8B4108 (0x2FE680-6F0, ukuran global 0xE0 =
`sizeof(ALeffect)`), lalu `getenv("ALSOFT_DEFAULT_REVERB")`
0x2FE6F4; bila non-kosong `LoadReverbPreset(env,&DefaultEffect)`
0x2FE740, bila tidak, nilai config (kunci enum 7 di tabel
cfgBlocks, 0x2FE704-734) diteruskan ke `LoadReverbPreset` yang
sama. Preset itulah yang membuat `DefaultEffect.type` nonzero
(1/0x8000) dan membuka gerbang di `alcOpenDevice`; tanpa preset
type=0 dan device dibuka tanpa default slot (mixer L38 sudah
menangani `defaultSlot==NULL`, L38AlEffects2.cpp:1997).

Cleanup asli `ALCdevice_DecRef` 0x2F9E74 (TERAMATI 0x2F9F44-68):
bila `DefaultSlot`, `EffectState->Destroy(state)` lalu
`EffectState=NULL`; slot embedded tidak di-free terpisah. Rev
belum punya ini (komentar shortcut lama di L32Alc.cpp:201 salah:
slot default tidak lewat EffectSlotMap konteks).

## Selisih rev saat ini (TERAMATI source HEAD e263084)

1. `L32Alc.h:289` deklarasi `ALboolean InitializeEffect(void*,ALenum)`
   + `L32Alc.cpp:1265` `InitializeEffect(effect,0)`: mengikat alias
   L35 3-argumen dengan `device`=calloc 0x200C, `slot`=0,
   `effect`=register sampah → deref slot null/garbage di badan L35,
   dan return sukses 0 dibaca gagal. Jalur buka-device rev rusak
   (sudah dicatat batch12; disasm kini membuktikan perbaikan
   Patch B bukan jawabannya).
2. `calloc(1,0x165)` slot + `calloc(1,0x200C)` effect +
   `*(void**)DefaultSlot=effect` tidak punya padanan asli
   (0x165 di asli adalah nomor baris assert 0x2FDB8C, bukan ukuran).
3. Kegagalan rev = `ClosePlayback`+OOM+`return NULL`; asli =
   log + `DefaultSlot=NULL` + device tetap dibuka.
4. `DefaultEffect` belum didefinisikan di mana pun di rev
   (grep source/tests kosong); `AllocDevice` hanya mengalokasi
   `sizeof(ALCdevice)` sehingga tidak ada ruang slot embedded.
5. Terkait, keluarga salah-tanda-tangan yang sama:
   `L32Alc.h:293` `LoadReverbPreset(ALenum)` +
   `L32Alc.cpp:1558` `LoadReverbPreset((ALenum)strtol(env,0,0))`
   meneruskan integer sebagai `const char* name` dan argumen
   effect sampah ke badan L31 `LoadReverbPreset(const char*,ALeffect*)`
   0x3065CC. Tanpa perbaikan ini gerbang `DefaultEffect.type`
   tidak pernah terbuka dengan benar. Cabang config kunci-enum-7
   asli **tidak** dimasukkan draft: nama kunci string-nya tidak
   ada di binary (`strings` tanpa `default-reverb`), model
   `GetConfigValue` rev berbasis string, jadi memasukkan kunci
   tebakan = mengarang (BELUM TERBUKTI). Jalur env saja yang
   TERAMATI persis.

## Draft patch pengganti (bukan Patch B)

Isi: deklarasi 3-argumen + `InitEffect`/`InitEffectSlot`/
`LoadReverbPreset` bertipe asli, storage `DefaultEffect[0xE0]`,
alokasi playback +slot embedded, blok default-slot persis gerbang/
argumen/semantik gagal asli (memanggil `InitEffectSlot` rev L35
alih-alih inline — hasil teramati sama: return 0xA005 + EffectState
NULL saat calloc state gagal), Destroy di DecRef, `InitEffect` +
env preset di `alc_initconfig`, alias nama polos `InitEffectSlot`
di L35 (pola alias batch12; tanpa alias referensi L32 undefined
di arsip dan mengikat lib asli), stub + asersi test_l32
(type=0 tanpa slot; type=1 slot embedded di `dev+sizeof(ALCdevice)`;
gagal InitializeEffect/InitEffectSlot device tetap buka,
`DefaultSlot=NULL`).

Catatan kesetiaan: rev `calloc` menggantikan `al_calloc`
(byte offset/0x55) seperti `AllocDevice` yang sudah ada;
`LogLevel!=0` mengikuti `cbz` asli, bukan konvensi `>=1` file ini.

Validasi draft (TERAMATI, salinan /tmp, source tidak disentuh):
`git apply --check` lolos di HEAD `e263084`; L32+L35 terkompilasi
`-O2 -Wall` bersih dari error; `nm` L32 `U InitEffect/InitEffectSlot/
InitializeEffect/LoadReverbPreset` + `B DefaultEffect`, L35
`T InitEffectSlot/InitializeEffect`; test_l32 terpatch lulus
(`test_lib_l32_openal OK`, ASan+UBSan `detect_leaks=0`; leak
sanitizer yang tersisa pre-existing, baseline juga bocor lebih
banyak). Belum ada A/B perangkat; verified tidak berubah.

```diff
--- a/source/library/openal/L32Alc.h
+++ b/source/library/openal/L32Alc.h
@@ -286,11 +286,14 @@
 void ReleaseALBuffers(ALCdevice *device);
 void ReleaseALEffects(ALCdevice *device);
 void ReleaseALFilters(ALCdevice *device);
-ALboolean InitializeEffect(void *effect, ALenum type);
+ALenum InitEffect(void *effect); // 0x305678 alEffect.c
+ALenum InitEffectSlot(ALeffectslot *slot); // 0x2ec070, alias nama polos di L35
+ALenum InitializeEffect(ALCdevice *device, ALeffectslot *slot, const void *effect); // 0x2ed3f8
+extern unsigned char DefaultEffect[0xe0]; // 0x8b4108 ALeffect, type @+0
 const char *GetConfigValue(const char *section, const char *key, const char *def);
 void aluInitPanning(ALCdevice *device);
 void aluMixData(ALCdevice *device, ALvoid *buffer, ALsizei samples);
-void LoadReverbPreset(ALenum type);
+void LoadReverbPreset(const char *name, void *effect); // 0x3065cc
 extern unsigned int CPUCapFlags;
 extern float ConeScale, ZScale;
 extern int DefaultResampler, EmulateEAXReverb, RTPrioLevel;
--- a/source/library/openal/L32Alc.cpp
+++ b/source/library/openal/L32Alc.cpp
@@ -25,6 +25,7 @@
 ALCchar *alcDefaultAllDevicesSpecifier = nullptr;
 ALCchar *alcCaptureDefaultDeviceSpecifier = nullptr;
 pthread_once_t alc_config_once = PTHREAD_ONCE_INIT;
+alignas(16) unsigned char DefaultEffect[0xe0] = {}; // 0x8b4108 .bss
 }
 
 namespace {
@@ -90,8 +91,11 @@
     return false;
 }
 
-ALCdevice *AllocDevice(DeviceType type, BackendFuncs *funcs) {
-    ALCdevice *dev = (ALCdevice *)calloc(1, sizeof(ALCdevice));
+ALCdevice *AllocDevice(DeviceType type, BackendFuncs *funcs, bool withDefaultSlot = false) {
+    // Playback asli al_calloc(16, 0x1833f): ALCdevice 0x16220 +
+    // ALeffectslot embedded 0x2110 + 0xf align (0x2fd064).
+    std::size_t size = sizeof(ALCdevice) + (withDefaultSlot ? 0x2110 + 0xf : 0);
+    ALCdevice *dev = (ALCdevice *)calloc(1, size);
     if (!dev) return nullptr;
     dev->ref = 1;
     dev->Connected = ALC_TRUE;
@@ -175,6 +179,13 @@
         al_print("(--)", "ALCdevice_DecRef", "%p decreasing refcount to %u\n", device, ref);
     if (ref != 0) return;
     if (LogLevel >= 3) al_print("(II)", "FreeDevice", "%p\n", device);
+    // TERAMATI 0x2f9f44: DefaultSlot -> EffectState->Destroy, lalu
+    // EffectState=NULL; slot embedded, tidak di-free terpisah.
+    if (device->DefaultSlot) {
+        void *state = *(void **)((char *)device->DefaultSlot + 0xf0);
+        ((void (*)(void *))*(void **)state)(state);
+        *(void **)((char *)device->DefaultSlot + 0xf0) = nullptr;
+    }
     if (device->BufferMap.size >= 1) {
         if (LogLevel >= 2)
             al_print("(WW)", "FreeDevice", "(%p) Deleting %d Buffer(s)\n", device,
@@ -198,7 +209,6 @@
     UIntMapDeinit(&device->FilterMap);
     free(device->DeviceName);
     free(device->Bs2b);
-    // DefaultSlot/effect slot default dibebaskan lewat EffectSlotMap konteks (shortcut)
     int ret = pthread_mutex_destroy(device->MutexPtr());
     assert(ret == 0);
     free(device);
@@ -1157,7 +1167,7 @@
         SetNullError(ALC_INVALID_DEVICE);
         return nullptr;
     }
-    ALCdevice *dev = AllocDevice(Playback, PlaybackBackend->funcs);
+    ALCdevice *dev = AllocDevice(Playback, PlaybackBackend->funcs, true);
     if (!dev) { SetNullError(ALC_OUT_OF_MEMORY); return nullptr; }
     InitDeviceDefaults(dev);
     // config "openal-soft": channels/sample-type/format/frequency/dll (GetConfigValue)
@@ -1251,27 +1261,26 @@
         return nullptr;
     }
     if (!dev->DeviceName) dev->DeviceName = strdup("OpenAL Soft");
-    // default effect slot + effect (InitializeEffect TERAMATI)
-    dev->DefaultSlot = (ALeffectslot *)calloc(1, 0x165);
-    if (!dev->DefaultSlot) {
-        if (LogLevel >= 1)
-            al_print("(EE)", "alcOpenDevice", "Failed to initialize the default effect slot\n");
-        dev->Funcs->ClosePlayback(dev);
-        SetNullError(ALC_OUT_OF_MEMORY);
-        ALCdevice_DecRef(dev);
-        return nullptr;
-    }
-    void *effect = calloc(1, 0x200c);
-    if (!effect || !InitializeEffect(effect, 0)) {
-        if (LogLevel >= 1)
-            al_print("(EE)", "alcOpenDevice", "Failed to initialize the default effect\n");
-        free(effect);
-        dev->Funcs->ClosePlayback(dev);
-        SetNullError(ALC_OUT_OF_MEMORY);
-        ALCdevice_DecRef(dev);
-        return nullptr;
+    // Default slot hanya bila DefaultEffect.type != 0 (TERAMATI
+    // 0x2fd8b4 cbz -> LinkDevice). Slot embedded sesudah ALCdevice;
+    // InitEffectSlot ter-inline asli 0x2fd8d8-0x2fd938, lalu
+    // InitializeEffect(dev, slot, &DefaultEffect) 0x2fd94c return
+    // ALenum: 0 sukses; nonzero -> Destroy EffectState,
+    // DefaultSlot=NULL, log, device TETAP dibuka (0x2fd950 cbz).
+    if (*(ALenum *)DefaultEffect != 0) {
+        dev->DefaultSlot = (ALeffectslot *)(((std::uintptr_t)dev + sizeof(ALCdevice) + 0xf) & ~(std::uintptr_t)0xf);
+        if (InitEffectSlot(dev->DefaultSlot) != 0) {
+            dev->DefaultSlot = nullptr;
+            if (LogLevel != 0)
+                al_print("(EE)", "alcOpenDevice", "Failed to initialize the default effect slot\n");
+        } else if (InitializeEffect(dev, dev->DefaultSlot, DefaultEffect) != 0) {
+            void *state = *(void **)((char *)dev->DefaultSlot + 0xf0);
+            ((void (*)(void *))*(void **)state)(state);
+            dev->DefaultSlot = nullptr;
+            if (LogLevel != 0)
+                al_print("(EE)", "alcOpenDevice", "Failed to initialize the default effect\n");
+        }
     }
-    *(void **)dev->DefaultSlot = effect; // slot->effect INFERENSI offset 0
     LinkDevice(dev);
     if (LogLevel >= 3)
         al_print("(II)", "alcOpenDevice", "Created device %p, \"%s\"\n", dev, dev->DeviceName);
@@ -1554,8 +1563,9 @@
         EmulateEAXReverb = (strcasecmp(cfg, "true") == 0);
     if ((cfg = GetConfigValue("openal-soft", "rt-prio", nullptr)) != nullptr)
         RTPrioLevel = (int)strtol(cfg, nullptr, 0);
+    InitEffect(DefaultEffect); // ter-inline asli 0x2fe680, type=0
     env = getenv("ALSOFT_DEFAULT_REVERB");
-    if (env) LoadReverbPreset((ALenum)strtol(env, nullptr, 0));
+    if (env && env[0]) LoadReverbPreset(env, DefaultEffect);
     // backend selection: ALSOFT_DRIVERS / config drivers; BackendList diisi eksternal
     const char *drivers = getenv("ALSOFT_DRIVERS");
     if (!drivers) drivers = GetConfigValue("openal-soft", "drivers", nullptr);
--- a/source/library/openal/L35AlHelpers.cpp
+++ b/source/library/openal/L35AlHelpers.cpp
@@ -1058,6 +1058,7 @@
 // (alias, bukan salinan).
 extern "C" void InitializeCriticalSection(gtasa::lib::openal::CRITICAL_SECTION*) __attribute__((alias("_ZN5gtasa3lib6openal25InitializeCriticalSectionEP15pthread_mutex_t")));
 extern "C" gtasa::lib::openal::ALenum InitializeEffect(gtasa::lib::openal::ALCdevice*, gtasa::lib::openal::ALeffectslot*, const gtasa::lib::openal::ALeffect*) __attribute__((alias("_ZN5gtasa3lib6openal16InitializeEffectEPNS1_9ALCdeviceEPNS1_12ALeffectslotEPKNS1_8ALeffectE")));
+extern "C" gtasa::lib::openal::ALenum InitEffectSlot(gtasa::lib::openal::ALeffectslot*) __attribute__((alias("_ZN5gtasa3lib6openal14InitEffectSlotEPNS1_12ALeffectslotE")));
 extern "C" void ReleaseALAuxiliaryEffectSlots(gtasa::lib::openal::ALCcontext*) __attribute__((alias("_ZN5gtasa3lib6openal29ReleaseALAuxiliaryEffectSlotsEPNS1_10ALCcontextE")));
 extern "C" void alDistanceModel(gtasa::lib::openal::ALenum) __attribute__((alias("_ZN5gtasa3lib6openal15alDistanceModelEi")));
 extern "C" void al_print(const char*, const char*, const char*, ...) __attribute__((alias("_ZN5gtasa3lib6openal8al_printEPKcS3_S3_z")));
--- a/tests/test_lib_l32_openal.cpp
+++ b/tests/test_lib_l32_openal.cpp
@@ -49,7 +49,20 @@
 void ReleaseALBuffers(ALCdevice *) {}
 void ReleaseALEffects(ALCdevice *) {}
 void ReleaseALFilters(ALCdevice *) {}
-ALboolean InitializeEffect(void *, ALenum) { return 1; }
+static int initEffectCalls = 0, initSlotCalls = 0, initializeCalls = 0, loadPresetCalls = 0;
+static ALenum initSlotRet = 0, initializeRet = 0;
+static void fakeStateDestroy(void *s) { free(s); }
+ALenum InitEffect(void *effect) { initEffectCalls++; *(ALenum *)effect = 0; return 0; }
+ALenum InitEffectSlot(ALeffectslot *slot) {
+    initSlotCalls++;
+    if (initSlotRet) { *(void **)((char *)slot + 0xf0) = nullptr; return initSlotRet; }
+    void *state = calloc(1, 0x20);
+    *(void **)state = (void *)fakeStateDestroy;
+    *(void **)((char *)slot + 0xf0) = state;
+    return 0;
+}
+ALenum InitializeEffect(ALCdevice *, ALeffectslot *, const void *) { initializeCalls++; return initializeRet; }
+void LoadReverbPreset(const char *, void *) { loadPresetCalls++; }
 const char *GetConfigValue(const char *, const char *, const char *def) { return def; }
 void aluInitPanning(ALCdevice *) {}
 static int mixCalls = 0;
@@ -57,7 +70,6 @@
     mixCalls++;
     memset(buffer, 0, samples);
 }
-void LoadReverbPreset(ALenum) {}
 // Tabel alcFunctions L32 menunjuk alGenBuffers (milik L34). Tanpa
 // stub ini, link melawan libgtarev.a menarik L34 dan cascade-nya
 // sampai global ctor game (CMenuManager -> Fx_c::SetFxQuality
@@ -120,6 +132,23 @@
     // channel order
     ALCdevice *dev = alcOpenDevice(nullptr);
     assert(dev && strcmp(dev->DeviceName, "Fake Device") == 0);
+    // DefaultEffect.type==0: asli melewati default slot sama sekali
+    assert(dev->DefaultSlot == nullptr && initSlotCalls == 0 && initializeCalls == 0);
+    *(ALenum *)DefaultEffect = 1;
+    ALCdevice *dev2 = alcOpenDevice(nullptr);
+    assert(dev2 && dev2->DefaultSlot ==
+           (ALeffectslot *)((char *)dev2 + sizeof(ALCdevice)));
+    assert(initSlotCalls == 1 && initializeCalls == 1);
+    assert(alcCloseDevice(dev2) == ALC_TRUE); // DecRef: Destroy state
+    initializeRet = 0xa005;
+    ALCdevice *dev3 = alcOpenDevice(nullptr);
+    assert(dev3 && dev3->DefaultSlot == nullptr); // gagal effect: device tetap buka
+    assert(alcCloseDevice(dev3) == ALC_TRUE);
+    initializeRet = 0; initSlotRet = 0xa005;
+    ALCdevice *dev4 = alcOpenDevice(nullptr);
+    assert(dev4 && dev4->DefaultSlot == nullptr && initializeCalls == 2);
+    assert(alcCloseDevice(dev4) == ALC_TRUE);
+    initSlotRet = 0; *(ALenum *)DefaultEffect = 0;
     assert(alcGetDeviceReferenceCount(dev) == 1);
     dev->FmtChans = DevFmtX51;
     for (int i = 0; i < 9; i++) dev->ChannelOffsets[i] = (ALuint)-1;

```

## Status tree

Hanya berkas ini yang ditambah
(`device-test/proposals/batch13/initialize-effect.md`).
Source tidak diedit, tidak ada commit/push/ADB.
