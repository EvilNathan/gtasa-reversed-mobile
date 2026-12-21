# Batch45 WAVE15/AUDIO — pad RwObject, heap tak sejajar, MeshopStatic, bank-slot static

HEAD `3d981ae`, verified 14.952/18.265 pada penugasan.
Host saja: tanpa run perangkat, tanpa commit/push, tanpa
klaim kenaikan verified. Label: TERAMATI / INFERENSI /
BELUM TERBUKTI.

Baseline batch44 (TERAMATI, jsonl di
`~/workspace/gtasa-results/2026-12-21-batch44/`, dua baris
header/metadata per file dikecualikan): `wave15` 380 pass /
85 fail / 34 crash / 1 timeout; `animation_wave15` 549/8/79;
`batch2` 5/11/12/1; `batch3` 8/23/21/1; `batch4` 15/10/9;
`batch_audio` 24/12/1 (pass/fail/crash[/timeout]).

Kaveat bukti biner: disassembly lokal memakai
`device-test/build/lib/arm64-v8a/libGTASA.so` SHA-256
`ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355`,
bukan build terkunci `12527bfd…`. Kesimpulan byte-level di
bawah perlu dibaca dengan kaveat itu; rerun perangkat pada
build terkunci yang menentukan.

## 1. Wave15: akar terbesar — pad `RwObject` byte 4–7 (TERAMATI)

43 dari 85 fail wave15 batch44 hanya punya `failures=1`,
didominasi pola yang sama: `world @4 orig=65 rev=00`,
`dict2 @6 orig=00 rev=68`, `geom @4 orig=37/65 rev=00`, dan
diag s20 `dict @7 orig=00 rev=41` di 7 dari 8 family.

Layout `RwObject`: byte 0–3 =
`type/subType/flags/privateFlags`, byte 4–7 = `pad04`,
pointer parent di `+8`. Disassembly creator asli:
`RpWorldCreate` (0x2C6714) hanya menulis kata 4 byte
`str w8=7,[x19]` dan parent nol di `+8`;
`RwTexDictionaryCreate` (0x273C78) hanya `str w8=6,[x19]`,
parent nol, dan link list. Byte 4–7 tidak pernah ditulis,
jadi isinya residu heap/freelist per sisi (`0x65`, `0x68`,
`0x41`, …), bukan state semantik.

Fix fixture `test_wave15_rw.cpp`: `maskPad04()` menolkan
byte 4–7 sebelum komparasi untuk head objek berlayout
`RwObject`/sector — atomic, geom, clump, frame, dict,
dict2, cam, light, world, sector — baik di snapshot normal
maupun komparasi seed diag s20. Head material/texture tidak
dimask karena lane 0-nya pointer asli; aux juga tidak.

Pool harapan ±40 kasus single-failure, tetapi itu
BELUM TERBUKTI sampai rerun: sebagian bisa membuka failure
kedua yang selama ini tertutup failure pertama.

## 2. Wave15: pointer heap asing tak sejajar 8 (TERAMATI)

Return heap beberapa kasus kongruen 4 mod 8 di kedua sisi,
mis. `RpSkinGeometryGetSkin` orig `543515667844` vs rev
`543515660116`, `RpSkinCreate`, dan
`_rpUVAnimCustomDataStreamRead`. `ptrLike()` lama menuntut
sejajar 8, jadi alamat mentah dibandingkan alih-alih kelas
heap asing `0xB003`.

Fix: `heapLike()` mengklasifikasikan lane >4 GiB, <2^47,
dan sejajar 4 sebagai pointer heap. Dipakai di `ptrClass()`,
`normBytes()`, dan guard `appendHeap()`. Rasionalnya: lane
scalar/float-pair tidak plausibel jatuh di rentang itu
dengan alignment itu; return integer kecil tetap eksak.

## 3. Wave15 source: `MeshopStatic.meshTristripMethod` (TERAMATI)

Kasus `rw15_world_02` (`RpMeshGetTriStripMethod`):
orig callback non-null (kelas pointer asing), rev null.
`RpMeshGetTriStripMethod` asli (0x2C4660) menyalin
`MeshopStatic+0x18` ke out-param callback dan `+0x20` ke
data. Byte `.data` statik itu nol, tetapi relokasi
`R_AARCH64_ABS64` di 0x85BF58 menargetkan
`RpBuildMeshGenerateDefaultTriStrip` (0x2C03B8) — relokasi
itulah initializer-nya.

Fix `source/game/Renderer/RwMeshOp.cpp`:
`MeshopStatic = {{}, RpBuildMeshGenerateDefaultTriStrip, nullptr}`
dan komentar lama “zero-initialised” dikoreksi. Deklarasi
fungsi diambil dari `RwMeshOp.h` (forward-decl lokal di
anonymous namespace sempat membuat overload ambigu dan
dihapus; compile-check di bawah membuktikan bersih).

## 4. Wave15: `DefinedState` dan rantai pipeline (INFERENSI + diag baru)

`rw15_handy_22/23`: log stub render-state orig 16/14
panggilan, rev 0. Badan rev `DefinedState()` punya 16
`SetState` yang sama; `RwRenderStateSet` rev mengambil
jalur error current-camera-null atau slot
`fpRenderStateSet` tertimpa. Fixture memang men-seed
`eng+0=cam`, `eng+8=world`, `eng+0x30=stubFor(30)`, tetapi
enrich family berjalan sesudah seed umum dan merupakan
satu-satunya penulis di antaranya (INFERENSI).

Fix fixture: sesudah `seedFixture`, seed ulang current
camera/world dan slot device `eng+0x30/+0x38` (kecuali
kasus `PluginAttach`). Ini memulihkan precondition entri
yang dimaksud fixture; apakah enrich memang penimpa-nya
BELUM TERBUKTI — diag s19 kini juga mengecek slot freelist
pipeline per sisi.

Rev `WorldOpen` masih return null dan slot pipeline
atomic/sector rev tetap null di diag s19 semua family,
sementara rantai asli
`WorldOpen → _rpWorldPipelineOpen → create material/atomic/
sector` dan struktur source rev sudah dicocokkan langkah
demi langkah. Langkah persis yang gagal di sisi rev
BELUM TERBUKTI (kandidat: `RxHeapCreate`, freelist pipes,
`RxPipelineCreate/Lock`, node-definition getter,
`RxLockedPipeAddFragment/Unlock`, `_rwOpenGLLightsOpen`).
Satu-satunya `rev_RwEngineInstance` dan
`rev__rxPipelineGlobalsOffset` di `libdtrev.so` sudah
dicek, jadi split global ganda tidak terbukti.

Ditambah diag s21 (0 klaim, `rw15diag_matfx_s21` +
`rw15diag_world_s21`): rantai pipeline dijalankan per sisi
dengan check berlabel `diag-pipe-<step>-orig/rev` untuk
render-pipeline-open, freelist, create, lock,
node-definition atomic, add-fragment, unlock, lights-open,
create-atomic, create-sector, dan world-open. Langkah null
melewati dependannya di sisi itu saja (tercatat, bukan
crash). **Integrator wajib regen `cases.inc`** agar dua
case s21 baru ikut rerun; file itu tidak disentuh slice ini.

Konsekuensi terkait yang belum terbukti satu per satu:
`_rpSkinOpenGLPipelineCreate` orig non-null vs rev null,
dan selisih 20 byte `RpWorldStreamGetSize` (orig 240 vs
rev 220) / posisi stream `RpWorldStreamWrite` (252 vs 232)
— INFERENSI: ukuran plugin-registry/pipeline-rights sector
dan world berbeda karena slot pipeline rev null.

## 5. Audio: nama mangled fixture salah (TERAMATI)

Di `test_batch_audio.cpp`, lima global statistik radio
punya prefix panjang mangling yang salah terhadap `nm`
library asli; dikoreksi: `stat12` Ryder2 21→20, `stat14`
SCrash1 20→21, `stat15` Strap4 21→20, `stat17` Truth2
21→20, `stat18` VCrash2 22→21. Ini akar kegagalan
setup/GOT `ba_radio_mission_stats` untuk kelima global itu.

Di `test_batch2/3/4_audioweap.cpp`, `fireTrucks` dideklarasikan
`_ZN8CCarCtrl16NumFireTrucksOnDutyE`; simbol asli
`_ZN8CCarCtrl19NumFireTrucksOnDutyE` (0x976838). Dikoreksi
di ketiga file. Dampaknya tergantung klaim mana yang
mengaktifkan global itu; tidak diklaim pool tertentu.

## 6. Audio source: bank-slot adalah static (TERAMATI)

Kasus `ba_vehicle_request_bank`: log orig
`LoadSoundBank(..., 506514896, 7)` vs rev `(..., 42, 7)`;
`506514896 = 0x1E30CDD0` adalah 32 bit rendah pointer
`this` fixture. Disassembly asli: `RequestBankSlot`
(0x488C94) memakai `w0` sebagai bank (`mov w19,w0`), bukan
`w1`; `DemandBankSlot` (0x489154), `StoppedUsingBankSlot`
(0x4890E0), dan `DoesBankSlotContainThisBank` (0x48911C)
semuanya juga mengambil argumen pertama di `w0` tanpa
`this`. Keempatnya static di aslinya; mangling static sama
dengan member, jadi nama tidak membocorkannya.

Fix `source/game/Audio/AEVehicleAudioEntity.h`: keempat
deklarasi ditandai `static`. Deklarasi member lama menggeser
semua argumen satu register di call site rev. Sintaks
panggilan member yang ada tetap valid untuk static.

Fixture diselaraskan ke ABI static yang sama:
`test_batch_audio.cpp` invoke `RequestBankSlot` kini
`Fn(int16)` tanpa `this`, dan seed `b2_demand_bank` di
`test_batch2_audioweap.cpp` kini `argVal(0, bank)` (sebelumnya
`argThis(0)` + `argVal(1, bank)`, sehingga orig membaca
bank = low32(this)). Semantik klaim tidak berubah: bank
yang dimaksud script (42 / 11 / 12) kini sampai di `w0`
kedua sisi.

## 7. Audio: residu register float di log virtual (TERAMATI)

`virtStub` audioweap mencatat `f0/f1` tanpa syarat, padahal
hanya sebagian signature virtual yang benar-benar menerima
float. Contoh batch44: `virt5` orig `f0=0x41/0x51` (bit
integer kecil) vs rev `f0=0x6B6E6973` (residu ASCII
“sink”); panggilan BeachToy slot 5 di source rev tidak
punya argumen float sama sekali.

Fix di `test_batch2/3/4_audioweap.cpp`: pola residu yang
jelas — bit `< 0x10000` atau tepat `0x6B6E6973` —
dinormalisasi ke 0 sebelum dicatat. Argumen float yang
plausibel tetap dibandingkan eksak seperti sebelumnya.
Ini normalisasi register sampah, bukan masking argumen
float semantik yang terbukti. File coremath yang punya
pola serupa berada di slice lain dan tidak disentuh.

## 8. Yang sengaja tidak diubah

Audit ukuran global audio menunjukkan banyak deklarasi
head lebih kecil dari objek asli (mis. `aeHW` dideklarasikan
0x40 vs asli 0xD98, `aeSoundMgr` 0x40 vs 0x9AE0). Itu bisa
jadi seeding head-only yang disengaja; memperbesar massal
ke ukuran penuh berisiko mengubah field pointer yang tadinya
nol menjadi pola sampah dan menimbulkan crash baru.
Tidak diubah tanpa analisis per-global.

## Compile-check (TERAMATI)

NDK `aarch64-linux-android26-clang++ -std=c++17 -fPIC -O2
-fsyntax-only`, file test dengan `-Idevice-test/native
-Isource`, file source dengan `-Isource`. Semua OK:

- `device-test/native/tests/test_wave15_rw.cpp`
- `device-test/native/tests/test_batch_audio.cpp`
- `device-test/native/tests/test_batch2_audioweap.cpp`
- `device-test/native/tests/test_batch3_audioweap.cpp`
- `device-test/native/tests/test_batch4_audioweap.cpp`
- `source/game/Renderer/RwMeshOp.cpp`
- `source/game/Audio/AEVehicleAudioEntity.cpp`

File slice yang diubah hanya tujuh di atas (header audio
menggantikan `.cpp`-nya di daftar edit; `.cpp` ikut
di-compile-check). File bersama (`CMakeLists`, `ledger/*`,
`docs/PROGRESS.md`, `README`, `cases.inc`), `samptest`, dan
`TARGET.md` tidak disentuh. Dirty file lain di tree adalah
milik slice paralel.

## BELUM TERBUKTI / rerun yang diminta integrator

Rerun perangkat: grup `wave15` penuh (termasuk diag s19/s20
dan s21 baru sesudah regen `cases.inc`), `batch_audio`,
`batch2`, `batch3`, `batch4`. Tidak ada kenaikan verified
yang diklaim dari pekerjaan host ini.

Sisa frontier yang belum terdiagnosis tuntas:

- Wave15 crash terkonsentrasi di render/stream/destroy,
  skin prepare/split, hanim, world tristrip/render/tie, txd.
- MatFX bump (`rw15_matfx_20/29/36/38`): first-fail
  `orig=0 rev=17847` belum teratribusi (kelas return,
  lane pointer, argumen log, atau kelas probe).
- `RpMTEffectWrite` orig 0 vs rev tag aux; dugaan asimetri
  buka stream filename di working directory aplikasi.
- `RwTexDictionaryGtaStreamRead2` orig 0 vs rev tag dict;
  dugaan counter/branch state rev berbeda.
- Selisih byte stream `RpUVAnimKeyFrameStreamWrite` @92 dan
  `RpHAnimKeyFrameStreamWrite` @44; `RpUVAnimParamKeyFrameApply`
  aux @44.
- Animation wave15: 79 crash (manager/cutscene/heap/
  ikchain/ikmanager) dan 8 fail ctor — `CCutsceneObject`
  self @445 orig `40` rev `00` (4 kasus), `IKChainManager_c`
  `_v` @96 orig `00` rev `03`, `BoneNodeManager_c` `_v` @96
  orig `03` rev `00`. Disassembly ketiga ctor sudah dibaca
  (cutscene: base `CObject` + `SetIsStatic(false)` +
  `0x3F000000` di +0x188; IK/BoneNode: loop ctor
  `ListItem_c`/`List_c`), tetapi pemetaan offset snapshot
  ke field belum terbukti, jadi tidak ada fix yang dipaksakan.
- Audio: crash CObject/projectile/weapon-fire/break/vehicle
  service/hardware service/OAL/MP3-streaming; beda urutan
  sink weapon fire/update dan fire M16/car; volume
  `CAESound::Initialise` player-engine; selisih 1–2 ULP
  argumen `AudioLog10`; branch `b3_mp3_get_data_stream`;
  model return `b4_has_load_task`,
  `b4_request_player_conversation`, OALBuffer ctor;
  state/log speech, radio stop, vehicle update/just-got-out,
  beat info, load-task try. Library batch2/3/4
  (alc/nv/png/mpg123/zlib/DSP/Android/JPEG) dianggap slice
  lain.
