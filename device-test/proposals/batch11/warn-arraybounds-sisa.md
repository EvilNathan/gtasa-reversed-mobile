# Triase sisa `-Warray-bounds` (di luar `Core/Entity.cpp`) — HEAD `ca90ee9`

Tanggal: 2026-12-19 ±03:32–03:55 WIB. Kerja HOST saja; tidak ada
edit source/file bersama, tidak commit/push/ADB. Hijau host bukan
verified; tidak menaikkan verified.

## Metode (TERAMATI)

`wall-host.md` (batch10) hanya menyebut konsentrasi
(`Entity.cpp:435` 14×, `EmuLighting.cpp:47-53` 30×), jadi daftar
direproduksi penuh: 1.322 TU target `gtarev` (daftar dari
`CMakeLists.txt` + `source/hook/TargetHost.cpp`) dikompilasi ulang
di luar tree dengan flag persis build host,

```sh
g++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall -Wno-invalid-offsetof \
    -c <file> -o /dev/null   # -P4, saring baris array-bounds
# g++ (Ubuntu 13.3.0) 13.3.0
```

Hasil: **88 baris**, sama persis dengan angka `wall-host.md`.
`Core/Entity.cpp` menyumbang 16 baris pada HEAD ini
(`437` 14× + `1053` + `1060`; di HEAD wall-host barisnya 435) dan
**dikeluarkan** sesuai tugas (worker lain). Sisa yang ditriase di
sini: **72 baris, 38 lokasi unik, 9 file**.

## Ringkasan vonis

| Kelompok | Lokasi | Baris | Vonis |
|---|---:|---:|---|
| A. `Peds/Ped.cpp` buffer `groundPoint` | 2 | 2 | **Bug nyata** |
| B. `Vehicles/Automobile.cpp` MI harvester | 2 | 2 | **Bug nyata** |
| C. `Renderer/EmuLighting.cpp` `SetVec4` | 6 | 36 | Quirk asli terdokumentasi |
| D. Offset `TheCamera` via stand-in `CCamera` | 11 | 15 | Noise tipe parsial |
| E. Stand-in lain (`Fx_c`, `CInterestingEvents`, vtable) | 7 | 7 | Noise tipe parsial |
| F. Indeks `handlingId` ke `mod_HandlingManager` | 7 | 7 | Noise untuk data valid / quirk asli |
| G. `library/openal/L38AlEffects2.cpp` union state | 3 | 3 | Noise tipe bersama |

Hanya kelompok A+B yang layak patch (draft di bawah, belum
diterapkan). Sisanya jangan "diperbaiki": mengubahnya berarti
menyimpang dari perilaku asli atau mengaburkan korespondensi
offset TERAMATI.

## A. Bug nyata — `Peds/Ped.cpp:5613, 5682` (akar: 5537)

```cpp
uint8 groundPoint[0x2C];                    // 5537, satu CColPoint
...
count = ext_ProcessColModels(..., colPoints, groundPoint, scale, boolArg);
...
float headZ = fieldAt<float>(groundPoint, 0x34);  // 5613, 5682
```

Bukti:

- `CColPoint` berukuran `0x2C` (`Collision/ColPrimitives.h:149`
  `VALIDATE_SIZE(CColPoint, 0x2C)`), jadi baca `float` di `+0x34`
  adalah 8 byte **di luar** buffer stack 44 byte — persis kata
  warning-nya (`subscript 13 is outside array bounds of
  'uint8 [44]'`).
- `0x34 = 0x2C + 0x8`: itu `m_vecPosition.z` milik titik **kedua**.
  Memang itu maksudnya: `scale[2]` per-disc, dan cabang kepala
  menyetel jumlah line/disc ke 2 (`fieldAt<uint8>(colData, 0x6) = 2`,
  baris 5561) lalu membaca `scale[1]` + `headZ` dari titik kedua.
- `CCollision::ProcessColModels` menulis `aColPoints2[i]` per
  line/disc (`Collision/Collision.cpp:1346-1366, 1376-1419`;
  kontraknya di `Collision.h:263-271`), jadi dengan 2 disc ia juga
  **menulis** titik kedua melewati akhir `groundPoint[0x2C]` —
  overflow stack saat tulis, bukan hanya baca sampah saat baca.
  Di asli buffernya pasti menampung 2 titik; yang salah adalah
  ukuran deklarasi hasil reverse di sini.

Fix: besarkan buffer jadi 2 titik. `memset(..., sizeof(groundPoint))`
di baris 5538 otomatis ikut. Perilaku untuk jalur 1-disc tidak
berubah.

## B. Bug nyata — `Vehicles/Automobile.cpp:3471, 3474`

```cpp
case 2:
    bodyPartModel = At<int32>(&MI_HARVESTERBODYPART1, 8);   // 3471
case 5:
    bodyPartModel = At<int32>(&MI_HARVESTERBODYPART1, 12);  // 3474
```

Bukti:

- Keempat global itu `uint16`/`int16` **berurutan stride 2**:
  `MI_HARVESTERBODYPART1..4` di `0x8862c8, 0x8862ca, 0x8862cc,
  0x8862ce` (`Core/InitOverlay.cpp:386-389`, definisi storage-nya;
  deklarasi `int16` di `Automobile.h:604-607`,
  `uint16` di `Core/FileLoaderOverlay.cpp:102-103`).
- Jadi `At<int32>(+8)` membaca `int32` di `0x8862d0` =
  `MI_GRASSHOUSE | MI_GASSTATION << 16`, dan `+12` membaca
  `MI_GRASSPLANT | MI_CRANE_HARNESS << 16` — bukan bodypart 3/4.
  Hasilnya indeks model sampah raksasa yang lolos cek
  `bodyPartModel >= 0` (baris 3479) dan masuk `ObjectCtorModel`.
  Offset 8/12 hanya masuk akal untuk array `int32` stride 4;
  layout aslinya stride 2, jadi ini salah transkripsi reverse,
  bukan quirk asli (asli tidak mungkin men-spawn grasshouse
  sebagai potongan badan harvester).
- Pemetaan case-nya sendiri konsisten dengan urutan 1,2,3,4:
  case 0/6 → PART1, 1/3 → PART2, jadi 2 → PART3 dan 5 → PART4
  (INFERENSI dari pola switch + urutan array di
  `Core/Streaming.cpp:3721-3724`).

Fix: pakai globalnya langsung (sudah terdeklarasi di
`Automobile.h:606-607`). Catatan terkait di luar warning ini:
`Core/Streaming.cpp:207-210` mendeklarasikan keempatnya `int32`,
tidak konsisten dengan storage `uint16` — layak dicek integrator,
tidak masuk draft patch di sini.

## C. Quirk asli — `Renderer/EmuLighting.cpp:47,48,51,52,53` (36 baris)

Enam lokasi `src[1..3]` di `SetVec4` (47:44, 48:24, 48:44, 51:19,
52:19, 53:19), masing-masing 6× dari 5 situs `SetVec4` di
`emu_glMaterialfv` + … yang ter-inline dengan `src = &param`
(`float [1]`). Akarnya `emu_glMaterialf` (baris 307-312)
meneruskan `&param` skalar **tanpa gate pname**, jadi pname vektor
membaca melewati satu float — dan komentar di kode sudah mencatat
ini TERAMATI sebagai perilaku asli ("for vector pnames
emu_glMaterialfv reads past the single float, as in the
original"). Bandingkan `emu_glLightf`/`emu_glLighti` yang memang
punya gate `pname - 0x1205 > 4` dan tidak memancarkan warning.
Vonis: quirk asli terdokumentasi; jangan difix (menambah gate
mengubah perilaku dari aslinya). Bila noise ingin dibuang, itu
keputusan suppression integrator, bukan perbaikan.

## D. Noise stand-in `CCamera` — 11 lokasi, 15 baris

Semua akses offset mentah ke `TheCamera` dari TU yang hanya
melihat deklarasi parsial `CCamera` (stand-in 0xF8 byte di
`ModelInfo/BaseModelInfo.h:80-86`, atau kelas kosong 1 byte di
`Collision/Collision.h:393-396`), sedangkan objek aslinya
`0xDB0` byte (`Core/Camera.h:879` `VALIDATE_SIZE(CCamera, 0xDB0)`,
storage `Storage<3504>` di `library/global_ctors/L04GlobalCtors.h:219`).
Semua offset di bawah jauh di dalam `0xDB0`:

| Lokasi | Akses | Bukti di dalam objek asli |
|---|---|---|
| `Automobile.cpp:3545, 3708, 4264, 5920` | `At<uint16>(&TheCamera, 0x2B8)` (subscript 348) | 0x2B8 < 0xDB0 |
| `Automobile.cpp:3554, 3719` (3× tiap) | `At<CVector>(&TheCamera, 0x2C0)` (subscript 58) | 0x2C0+0xC < 0xDB0 |
| `Vehicle.cpp:4223` | `At<int16>(cam, 0x186)`, `cam = camera + ActiveCam*0x228` | `Cams[3]` di 0x178, `CCam` 0x228, `Mode` di +0xE (`Camera.h:179,366,531`): 0x178+0xE=0x186 terlipat ke rumus; `ActiveCam` valid 0–2 ⇒ maks 0x186+2·0x228=0x5D6 < 0xDB0. GCC hanya tahu `uint8` 0–255 |
| `Vehicle.cpp:4228, 4229` | `At<uint8>(cam, 0x180/0x181)` LookingLeft/Right | 0x178+0x8/0x9 terlipat sama; maks 0x5D1 < 0xDB0 |
| `Vehicle.cpp:4318` | `At<int32>(cam, 0x198)` DirectionWasLooking | 0x178+0x20=0x198 (`Camera.h:184`); maks 0x5E8 < 0xDB0 |
| `Collision.cpp:212` | `At<CVector>(&TheCamera, 0x9A0)` posisi kamera | Di dalam `m_cameraMatrix` 0x970..0x9C0 (`Camera.h:567-568`); 0x9A0+0xC < 0xDB0 |

Catatan jujur: vonis ini hanya "bukan OOB". Kebenaran **semantik**
offset `0x2B8/0x2C0` di Automobile (dibandingkan dengan nilai mode
3/0x34/0x35) tidak bisa dibuktikan dari warning dan tidak dicek
ulang ke disassembly di tugas ini.

## E. Noise stand-in lain — 7 lokasi, 7 baris

| Lokasi | Akses | Bukti |
|---|---|---|
| `Automobile.cpp:2190, 2611, 3501, 5607` | `At<FxSystem_c*>(&g_fx, 0x10)` (subscript 2 dari `Fx_c [1]`) | Stand-in `Fx_c` kosong di `Automobile.h:389-397`; aslinya `VALIDATE_SIZE(Fx_c, 0xA8)` (`Fx/Fx.h:214`), offset 0x10 di dalam |
| `Heli.cpp:731` | `At<uint8>(&g_InterestingEvents, 0x14C)` (subscript 332) | Stand-in kosong `Automobile.h:524-529`; aslinya `VALIDATE_SIZE(CInterestingEvents, 0x178)` (`Peds/InterestingEvents.h:139`), 0x14C < 0x178 |
| `PedGroup.cpp:250, 291` | `&ext_AttackVtable + 0x10`, `&ext_NoneVtable + 0x10` (subscript 16 dari `char [1]`) | Ekstern dideklarasikan `char` (`PedGroup.cpp:114-116`); +0x10 adalah address-point vtable Itanium standar, tabel aslinya jauh lebih besar |

## F. Indeks handling — 7 lokasi, 7 baris

`Automobile.cpp:100` (konstruktor), `Automobile.cpp:931-934`
(pembacaan field `handling->…` dari pointer yang sama),
`Boat.cpp:131`, `Bike.cpp:177`: semuanya
`char*(&mod_HandlingManager) + 0x14 + handlingId * 0xE0` dengan
`handlingId` `uint8`, jadi GCC melihat rentang [0,255] dan offset
maks 0x14+255·0xE0 = 0xDF3C melewati `sizeof(cHandlingDataMgr)`
0xC624. Untuk data valid tidak pernah terjadi:
`m_aHandlingData[210]` di +0x14 (`HandlingDataMgr.h:214,258`),
`VehicleNames[210][14]`, id terbang 186–209 dan perahu 175–186
(`HandlingDataMgr.h:246-249`) — semua id sah < 210, dan rumus
offsetnya TERAMATI (komentar di tiap situs). Asli juga tidak
mengecek batas di sini. Vonis: noise untuk data valid, quirk
asli untuk data rusak; menambah clamp akan menyimpang dari asli
tanpa bukti kebutuhan.

## G. Union state OpenAL — `L38AlEffects2.cpp:837` (3 kolom, 3 baris)

`s->mod.index/step/lp = …` sesudah `malloc(0x58)` (baris 833,
TERAMATI 0x2edfa8). Tipe bersama `L38EffectState` berukuran 0x90
karena union-nya menampung varian echo (`L38AlEffects2.h:56-79`),
jadi GCC mengeluh aksesnya "partly outside" alokasi 88 byte.
Field modulator yang disentuh semuanya di dalam 0x58:
waveform +0x20, index +0x24, step +0x28, gains +0x2c..0x4f,
lpCoeff +0x50, lp +0x54 (`L38AlEffects2.h:63-64`) — ujungnya
persis 0x58. Varian lain konsisten: echo `malloc(0x90)`,
dedicated `malloc(0x48)` dengan gains berakhir 0x44. Vonis:
noise tipe bersama; alokasi dan aksesnya sama-sama setia asli.

## Draft patch (bug nyata saja, BELUM diterapkan)

```diff
--- a/source/game/Peds/Ped.cpp
+++ b/source/game/Peds/Ped.cpp
@@ -5534,7 +5534,10 @@ int32 CPed::ProcessEntityCollision(CEntity* entity,
     bool simplePath =
         (fieldAt<uint32>(this, 0x64) & 0x19000) ||
         m_pAttachToEntity || entityType == 3;
-    uint8 groundPoint[0x2C];
+    // Two per-disc points: ProcessColModels writes aColPoints2[i]
+    // per line/disc (up to 2 here, see colData+6 below) and the
+    // head check reads point[1].m_vecPosition.z at +0x34.
+    uint8 groundPoint[2 * 0x2C];
     std::memset(groundPoint, 0, sizeof(groundPoint));
--- a/source/game/Vehicles/Automobile.cpp
+++ b/source/game/Vehicles/Automobile.cpp
@@ -3468,10 +3468,10 @@ void CAutomobile::ProcessHarvester() {
         bodyPartModel = MI_HARVESTERBODYPART2;
         break;
     case 2:
-        bodyPartModel = At<int32>(&MI_HARVESTERBODYPART1, 8);
+        bodyPartModel = MI_HARVESTERBODYPART3;
         break;
     case 5:
-        bodyPartModel = At<int32>(&MI_HARVESTERBODYPART1, 12);
+        bodyPartModel = MI_HARVESTERBODYPART4;
         break;
     default:
         break;
```

## Bukti draft patch (TERAMATI, salinan di /tmp, tree tidak disentuh)

```sh
# salinan Ped.cpp/Automobile.cpp + patch di atas, flag yang sama:
g++ -O3 -DNDEBUG -std=gnu++17 -Isource -Isource/game/Peds \
    -Wall -Wno-invalid-offsetof -c /tmp/abtest/Ped.cpp -o /dev/null
# exit 0, array-bounds: 2 -> 0
g++ -O3 -DNDEBUG -std=gnu++17 -Isource -Isource/game/Vehicles \
    -Wall -Wno-invalid-offsetof -c /tmp/abtest/Automobile.cpp -o /dev/null
# exit 0, array-bounds: 21 -> 19 (3471/3474 hilang; sisa 19 = kelompok D/E/F)
```

Belum terverifikasi: perilaku runtime kedua fix (butuh tes host
terkait / perangkat oleh integrator), dan pemetaan case
harvester 2→PART3, 5→PART4 masih INFERENSI pola, bukan dibaca
ulang dari disassembly di tugas ini.

## Status tree

Tidak ada file source diubah; satu-satunya tulisan tugas ini
adalah berkas proposal ini. `git status` bersih selain
`device-test/proposals/batch11/` untracked (milik bersama worker
batch11).
