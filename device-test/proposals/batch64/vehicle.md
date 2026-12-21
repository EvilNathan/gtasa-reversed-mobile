# Vehicle batch64 (worker slice)

Basis: HEAD `acce3f9`, verified 15.890/18.265 (RESULTS.md ekor batch63:
15.864 → 15.890). Hasil batch63 `vehicle_wave14.jsonl`: 600 case,
520 pass / 3 fail / 73 crash / 4 timeout; 405 simbol/entry, 401 sudah
pass, 4 belum pernah pass, 0 pass-but-vetoed.

Semua non-pass batch63 berasal dari 4 simbol never-pass:

- `e127` `CHeli::SearchLightCone`: 17 crash, 3 fail
  (`_am`/`_an` aux @514 orig `00` rev `80`; `_ao` aux @512 orig `00`
  rev `f6`, checks 180, failures 4).
- `e209` `CTrain::SkipToNextAllowedStation`: 20 crash.
- `e354` `CHeli::GenerateHeli`: 20 crash.
- `e380` `CTrain::CreateMissionTrain`: 16 crash, 4 timeout
  (timeout hanya varian lama `_ah`–`_ak`).

Tidak ada varian non-pass milik simbol yang sudah pass, jadi
**pensiun veto: 0**. Delta case: **600 → 604** (+4 varian `_ap`,
mode 21, untuk tepat 4 simbol never-pass). Plafon potensi +4 verified
hanya bila keempatnya pass pada rerun A/B integrator; worker tidak
mengklaim verified.

Disasm baca-saja: lib samptest
`~/workspace/samptest/app/src/main/jniLibs/arm64-v8a/libGTASA.so`,
SHA-256 `ab39a4ce9f3e83ef8a54e7772b42fd86772ab720e30eb4f50ce38fb79a073355`
(beda dari target terkunci AGENTS.md `12527bfd…`; offset simbol
relevan cocok dengan komentar rev, pola batch sebelumnya).

## Akar + fix

### e127 SearchLightCone — dua bug source rev + dua bug fixture (TERAMATI)

1. **Clip `t` salah komponen (source rev).** Disasm orig
   `SearchLightCone` di `0x695E04`: `t` membaca lane `.s[1]` dari
   pasangan packed y/z, yaitu komponen **z**:
   `t = (small.z - end.z) / (small.z - large.z)` (clip ke bidang
   `z = end.z`). Rev membaca `small.y`/`large.y`. Dengan lane `_ao`
   yang sebenarnya berjalan (radius/startRadius 0, lihat poin 3),
   titik clipped orig tepat `end` dan vektor ellipse nol — cocok
   dengan aux @512 orig byte `00` vs rev `f6` (host float32
   memprediksi rev `ellipseForward.x` bits `f66c57c1`). Fix di
   `source/game/Vehicles/Heli.cpp`: `t` memakai komponen z.
2. **Tanda CrossProduct (source rev).** `CrossProduct` orig di
   `0x538EC4` memakai bentuk `fnmsub` dan menghasilkan **b × a**;
   rev `Maths.cpp` mendefinisikan standar a × b. Orig memanggil
   `CrossProduct(dir, z)` lalu `CrossProduct(axisA, dir)`, sehingga
   dengan definisi rev `axisA` terbalik tanda (dampak utama
   `ellipseSide` i=30). Fix hanya di `Heli.cpp`: tukar urutan
   argumen kedua call (`axisA = CrossProduct(z, dir)`,
   `axisB = CrossProduct(dir, axisA)`). Definisi global
   `CrossProduct` tidak diubah; pemakaian lain di `Heli.cpp` tidak
   diubah tanpa bukti terpisah.
3. **Gate F mode20 tertimpa (fixture).** Di `runEntry` case `'F'`,
   gate mode≥20 (radius 5, brightness 1, startRadius 0.05) ditimpa
   rantai `if` berikutnya cabang mode≥12 yang menolkan `v`. Jadi
   `_ao` sebenarnya berjalan radius/brightness/startRadius semua 0,
   bukan lane non-degenerat maksud batch63. Fix: gate penol dibatasi
   `mode >= 12 && mode < 21`; lane mode<21 tidak berubah (`_ao`
   tetap degenerat, dan dengan fix `t` seharusnya kini pass).
4. **startRadius slot stack salah (fixture).** `startRadius` adalah
   float pertama yang jatuh ke stack pada ABI asli (8 register x +
   8 register s mendahului); adapter generik `FnI` menaruh `xa[8]`
   di slot stack itu, bukan `sa[8]`, jadi kedua sisi selalu menerima
   `startRadius = 0` (caller orig `RenderAllHeliSearchLights`
   menaruh bits `0.05f` di `[sp]`). Fix mode≥21: `xa[8]` diisi bit
   pattern `0.05f` khusus SearchLightCone sebelum dispatch.

### e209 SkipToNextAllowedStation — typo mangling fixture (TERAMATI)

Batch63 direct-resolve memakai nama salah
`_ZN15CStreamingInfo13ms_pArrayBaseE`; nama benar
`_ZN14CStreamingInfo13ms_pArrayBaseE` (`CStreamingInfo` 14 karakter;
`nm -D` lib orig: `0x8F2178`, nama `15` tidak ada). Akibatnya
`arrayBaseO/R` tetap null, `seedVariant20` tidak pernah memasang
`CStreamingInfo::ms_pArrayBase`, dan loop requested-list
`CStreaming::LoadScene` membentuk `&ms_pArrayBase[26314]` dari base
null (sentinel akhir `m_prevIndex=26314`) → crash `_ao` walau lane
empty-state batch63 sudah ada. Fix: nama `14` untuk orig dan rev.
Hanya `seedVariant20` yang membaca `arrayBaseO/R`, jadi perubahan
efektif hanya mode≥20. Nama direct-resolve batch63 lain sudah dicek
ada di lib orig (`ms_aInfoForModel`, loaded/requested list start/end,
`CIplStore::ms_pPool/ms_pQuadTree`, `gRadarTextures`, `TheCamera`,
`ms_channel`, `aCoronas`, `gpCoronaTexture`).

BELUM TERBUKTI: ekor `LoadScene` sesudah typo diperbaiki
(`LoadIpls` orig atas fake pool/quadtree tebakan layout batch63,
`StreamRadarSections`, `LoadSceneForPathNodes`, `PassTime`, dll.)
bisa memunculkan crash berikutnya. `_ap` e209 = lane mode20 yang
sama + typo fix; tidak ada lane mode21 tambahan yang dikarang.

Catatan INFERENSI: source rev tidak ditemukan mendefinisikan storage
`CIplStore::ms_pPool/ms_pQuadTree`; `LoadIpls` rev extern asm,
kemungkinan mengikat implementasi orig yang sama di proses test.

### e354 GenerateHeli / e380 CreateMissionTrain — akar BELUM TERBUKTI

Fakta pembanding (TERAMATI batch63): ctor heli pass `_af`, ctor train
pass `_ae`, Teleport pass `_ae`, `CTrain::ProcessControl` pass `_x`;
generasi crash di semua mode. Keadaan khusus generasi: objek hasil
alokasi di slot pool nol (bukan slot 0 ter-seed), model 497/449,
createdBy 4/0, embedded audio entity nol (slot 0 punya lane vtable
generik di `+0x198`). Callee orig sudah ditelusur (ctor
CAutomobile `0x66E500`/CTrain `0x69FDF8`, `CWorld::Add` `0x507518`,
`CPhysical::Add` `0x4E0608`, AudioInitialise `0x48928C`, virtual
ProcessControl train), tetapi akar crash belum terisolasi; area
tersisa: AudioInitialise atas audio entity nol,
CreateRwObject/SetupModelNodes/FillFrameArray, handling/colour,
UpdateCarCount, sector insert + ptr-node pool, matrix store,
ProcessControl sesudah AudioService.

Lane `_ap` (INFERENSI, bukan klaim fix akar): `seedVariant21`
mengarahkan alokasi generasi ke **slot 1 yang ter-seed**
(`veh.pool.freeIndex = 0`, `flags[1] = 0x80` bebas; operator new
memindai dari `freeIndex+1`), sehingga ctor berjalan di atas keadaan
yang sama dengan entry ctor yang pass, dan objek hasil generasi
ikut snapshot-compared di slot 1 (tetap diskriminatif, bukan
masking). Bila `_ap` pass, akar ada di keadaan slot nol/model;
bila tetap crash, akar di ekor generasi (world/audio/ProcessControl)
dan perlu isolasi per-callee di batch berikutnya.

## File diubah (hanya slice vehicle)

- `device-test/native/tests/test_wave14.cpp`
  - header batch64;
  - fix nama `ms_pArrayBase` `15` → `14` (2 tempat);
  - `seedVariant21` + gate `mode >= 21` di `runEntry`;
  - gate F penol dibatasi `mode < 21`;
  - `xa[8]` = bits `0.05f` untuk SearchLightCone mode≥21;
  - 4 `DT_TEST` `_ap` mode 21 (e127/e209/e354/e380) di akhir file.
- `source/game/Vehicles/Heli.cpp`
  - clip `t` komponen z; tukar urutan argumen dua CrossProduct
    SearchLightCone; komentar TERAMATI.
- `device-test/proposals/batch64/vehicle.md` (file ini).

Tidak diubah: file bersama (CMakeLists, ledger, PROGRESS, README,
RESULTS), seeding/argumen mode<21 selain fix nama `ms_pArrayBase`
(mode≥20 saja). `cases.inc` regen oleh integrator.

## Verifikasi worker

Syntax-check NDK 26.2.11394342
`aarch64-linux-android26-clang++ -std=c++17 -fsyntax-only -Isource
-Idevice-test/native` untuk `test_wave14.cpp` dan `Heli.cpp`:
keduanya lolos (exit 0). Tidak ada build APK, akses perangkat/ADB,
atau commit/push.

## Risiko

- e127: beda urutan FMA small/large/clipped rev vs orig bisa
  menghasilkan diff float kecil di aux; framework near-miss
  menoleransi float dekat, tetapi bit-exact BELUM TERBUKTI.
  LOS/corona/RwIm3D lane `_ap` (radius 5, brightness 1,
  startRadius 0.05 sungguhan) belum pernah berjalan di perangkat.
- e209: ekor LoadScene sesudah typo fix belum terbukti (di atas).
- e354/e380: lane slot-1 INFERENSI; crash bisa tetap, atau berubah
  jadi fail karena field objek generasi orig/rev beda (itu hasil
  yang berguna: diff pertama menunjuk field-nya).
- Hash lib disasm beda dari target terkunci; offset cocok, tetapi
  klaim disasm tetap pada lib samptest `ab39a4ce…`.
