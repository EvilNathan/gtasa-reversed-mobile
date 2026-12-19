# Batch36 — Events/Tasks/Models/SaveLoad/Entity/Camera/MobileUI + tanpa-case

HEAD 17e5cb5, verified 14.098/18.265. HOST saja (ADB offline).
Hasil: `~/workspace/gtasa-results/2026-12-19-58cd5be/*.jsonl` +
`2026-12-19-batch34` (rerun menimpa label sama). Audit statis:
APK batch35 `device-test/build/lib/arm64-v8a/{libGTASA.so
(ab39a4ce),libdtrev.so}` (nm/readelf/llvm-objdump NDK 26).
Label: TERAMATI = jsonl/source/disasm/dynsym yang dibaca;
INFERENSI = deduksi; BELUM TERBUKTI = butuh rerun device.
Tidak commit/push; file bersama/TARGET/samptest tidak disentuh.
File diubah worker ini: `test_wave19.cpp`, `test_wave47.cpp`,
`test_models_misc.cpp`, `source/game/Renderer/EmuImmRendering.cpp`,
`source/library/openal/L32Alc.cpp`, file ini.

## Koreksi angka tanpa-case: 66, bukan 79 (TERAMATI)

Definisi: baris ledger `status=reversed` yang tidak terklaim
case mana pun di kedua direktori hasil (klaim polos = nama
unik di ledger; klaim `mangled@0xADDR` = baris persis itu).
Hasil hitung ulang: **66** (Library/CRT 35, Game/Other 28,
Core/Math 1, World/Streaming 1, Platform/Input 1). Angka
tugas 79 (36/34/4/2/1/1/1) tidak ter-reproduksi dari definisi
wajar mana pun yang dicoba: eksklusif results 66; inventaris
DT_TEST source HEAD tak terklaim 29; norun non-eksklusif +
unclaimed 77. Koordinator perlu menyebut definisi 79 bila
masih dipakai; daftar di bawah adalah 66 yang terverifikasi.

Klasifikasi 66 (eksklusif, TERAMATI):

| Kelas | n | Isi | Jalur |
|---|---:|---|---|
| A. Case ada, belum jalan (libalc macet) | 35 | OpenAL: AppendAll/CaptureDeviceList, alc_*_probe/init/deinit, backend open/close, HRTF (AudioSetHRTF, alcDeviceEnableHrtfMOB, GetLerped/MovingHrtfCoeffs, GetHrtfIrSize), reverb (ReverbCreate/Destroy/DeviceUpdate, VerbProcess, LateReverb, MixDirect_C, MixSend_C), PauseOpenSLES, NullProc | Fix AppendList batch36 (di bawah) membuka macet; rerun libalc utuh |
| B. Case ada, belum jalan (wave47 macet) | 2 | OS_ApplicationTick 0x70AF48, RsKeyToOSWKey 0x70B7B0 | Cap anti-macet batch36; rerun wave47 |
| C. Tak terklaim, fragmen | 27 | `e843419@…` 8 byte, Game/Other | Tidak ada adapter jujur; keputusan reklasifikasi koordinator (sisa-inventaris batch34 §d) |
| D. Tak terklaim, khusus | 2 | IdleThread(void*) 4 B Core/Math; CPlayerSkin::RenderFrontendSkinEdit() 284 B World | IdleThread: reklasifikasi; RenderFrontendSkinEdit: butuh infra sink render, bukan case rutin |

35 libalc per case pemilik (TERAMATI DT_TEST test_wave19.cpp):
alc1_append_device_lists 5 (AppendAll, AppendCapture,
alc_opensl/audiotrack/loopback_probe), alc1_null_probe_list 1
(alc_null_probe), alc1_backend_tables 14, alc1_opensl_close 1
(opensl_close_playback), alc1_pause_opensles 1, alc1_hrtf 5,
alc1_reverb_mix 7, alc1_null_proc 1. Total 35.

Case BARU batch36 (file milik worker, klaim duplikat simbol
yang sudah terklaim — bukan klaim baru atas 66):
`emuimm/append_short3_pad` (4 simbol Short3) dan
`libalc/alc1_append_terminator` (AppendAll/CaptureDeviceList),
keduanya mengisolasi fix rev di bawah. Untuk 29 tak terklaim
tidak ada case baru yang jujur host-side (kelas C/D).

## Fix rev nyata (bukti disasm + diff device)

### 1. EmuImm Short3 pad 0x7FFF — append_w19_c/d/e/f

TERAMATI: keempat case fail firstFail sama
`imm snapshot #43 (first diff @2178: ff vs a5)`. Snapshot #43
= emu_glTexCoord3sv; offset 2178 = header ImmSnap 84 +
bytes[1] (texCoord) 2048 + 46. Disasm orig
emu_glTexCoord3sv 0x24b138: init count=4/stride=8/format=3
dan `strh 0x7fff,[slot,#6]` — Short3 menulis komponen ke-4
0x7FFF. Pola sama Vertex3sv/Normal3sv/Color3sv + scalar
TexCoord3s/Vertex3s (TERAMATI disasm); Normal3b count3
tanpa pad, TexCoord2sv tanpa pad, float3 count3.
Rev lama: TexCoord/Vertex/Normal Short3 (scalar+v, 6 fungsi)
count3 tanpa pad; Color3 sudah benar. Fix
`EmuImmRendering.cpp`: 6 fungsi pad 0x7FFF count4.
INFERENSI kuat ini akar keempat case (diff pertama persis
byte pad; kegagalan berikutnya berantai dari stride/used).

### 2. OpenAL AppendList terminator — libalc macet

TERAMATI disasm orig AppendAllDevicesList 0x2f9834:
realloc(size+strlen+2), memcpy strlen+1, size+=strlen+1,
`strb wzr,[list+size]` — byte terminator kosong ditulis,
tidak dihitung di size. Rev `AppendList` (L32Alc.cpp) lama:
realloc(size+len) tanpa terminator, jadi daftar rev tidak
berakhir string kosong; `expectDevList` adapter memindai
tanpa batas melewati alokasi (INFERENSI akar macet
alc1_append_device_lists; sisi orig benar). Fix rev:
realloc +1 dan tulis `tmp[*size]='\0'`. Fix fixture:
`expectDevList` scan dibatasi 65536, gagal eksplisit
bukan macet. Catatan: alc_opensl_probe rev (L36) sudah
menulis terminator dengan pola yang sama.

## Fix adapter (file milik worker)

- `test_models_misc.cpp` camera/ctor_accessors_setters fail
  1/167 `DontProcessObbeCinemaCamera (orig=0 rev=1)`:
  adapter mengasumsikan rev menulis global orig; TERAMATI
  nm tiap DSO punya storage sendiri (orig 0xBBA8C5, rev
  rev_bDidWeProcessAnyCinemaCam). Adapter kini seed/compare
  per sisi + cek nilai 0.
- `test_models_misc.cpp` saveload/workbuffer_fence fail
  `_LoadData TotalLoadSize (orig=64 rev=0)`: asumsi sama
  salah; rev_TotalLoadSize ada (TERAMATI nm). Adapter kini
  delta per sisi (termasuk LoadSomeStaticSettings).
- `test_wave47.cpp` w47_app_tick macet: busy-wait
  `while(!OS_ThreadIsRunning) OS_ThreadSleep(1000)` tidak
  keluar bila antrean preset habis (fallback 0) dan log
  tumbuh tanpa batas (INFERENSI mekanisme; titik persis
  BELUM TERBUKTI). Recorder kini cap 16 panggilan -> true +
  log `OS_ThreadIsRunning(CAP)->true`, mengubah hang jadi
  fail terbaca. Queue launch {0,0,1} -> {0,1} sesuai model
  log yang dinyatakan case (false,Sleep,true).
- `test_wave19.cpp` expectDevList bounded (di atas) + 2
  case fokus baru.

## Sudah difix batch35, menunggu rerun (tidak diubah lagi)

- w32_war_* 7 fail `global war_media tidak ter-resolve`:
  batch35 anchor s_event_globalThiz orig 0x8B60C0 dari
  TheCamera + diag per global. Verifikasi batch36 TERAMATI:
  nm orig `_ZL18s_event_globalThiz` persis 0x8b60c0, satu
  salinan; rev 4 salinan (plain/L41/L42/anon) tetapi fungsi
  klaim w32 keluarga L40 memakai plain (relokasi GOT
  AND_StopMovie -> rev_s_event_globalThiz), jadi seeding
  adapter benar. Sisa risiko log MovieInit BELUM TERBUKTI.
- w31_fx_info_load_1..4 (+interp/prim/systembp) crash:
  diag batch35 w31_diag_* (4 case tanpa klaim) sudah ada;
  urutan rerun: diag dulu, jangan ubah konten sintetis
  sebelum hasil diag (save-wave31.md §2).
- save_wave15 234 crash/9 fail: diag _w batch35 sudah ada;
  analisis save-wave31.md §1 tetap berlaku.

## Triase read-only di luar file milik worker

- events/events_compute_simple crash (test_wave25.cpp,
  bukan file worker ini): 23 Compute*Response satu driver,
  fixture FakeTaskPool/event fabrikasi. Sisi/titik crash
  BELUM TERBUKTI (payload signal 11 saja). Usulan pemilik
  file: split per fungsi orig-saja/rev-saja (23 case diag
  tanpa klaim atau script per entri dengan checkpoint),
  mulai AreaCodes/CarUpsideDown/ChatPartner; jangan tebak
  seeding sebelum split.
- entity object_small_setters/object_special_collision
  crash, object_building_pools fail 1
  (`CObject pool ops orig=0 rev=4`), object_a_rope_getters
  fail 8/12 `carried A`; models_max_passengers +
  models_material_atomic_cb crash: semua di
  test_wave18/test_wave25, bukan file worker ini; tidak
  diubah. Sisa slice terhitung (TERAMATI ledger): Events
  57, Tasks 39, Models 47, SaveLoad 40, Entity/Physics
  100, Camera 2, Mobile UI 1 reversed.
- test_events.cpp 54/54 pass, test_entity.cpp 6 pass +
  2 norun, test_models_misc.cpp 46 pass + 2 fail (keduanya
  difix di atas) + 1 norun (TERAMATI join case->file).
- test_wave19.cpp nonpass lain (gl2 lighting diff@45,
  mpg123 synth/id3, rwstuff, coremath g05, libalc
  config/mob/refcount crash + channel_order fail) di luar
  slice tugas ini; tidak disentuh selain append/libalc
  terminator. alc1_channel_order_reset fail 28
  `SetDefaultWFXChannelOrder first diff @0 orig=ff rev=00`
  dicatat untuk pemilik slice library.

## Kompilasi cek (TERAMATI)

- `aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC
  -fsyntax-only` bersih: test_wave19.cpp, test_wave47.cpp,
  test_models_misc.cpp, EmuImmRendering.cpp, L32Alc.cpp.
- Host: `cmake --build build-host --target
  test_emu_imm_rendering` + run = `all ok`.
- gen_includes/APK tidak dijalankan (file bersama,
  integrator); 2 case baru perlu masuk cases.inc saat
  build berikutnya. Verified tidak naik dari kerja host
  ini; kenaikan menunggu rerun device (append c/d/e/f,
  libalc, wave47, camera, saveload).
