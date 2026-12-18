# Audit putaran 2: `used but never defined` (67→65) + `initialized and declared 'extern'` (17)

HEAD `330856e`, 2026-12-19. Lanjutan `batch10/wall-host.md`
(67 + 17 di target `gtarev`, `-O3 -Wall`) dan
`batch10/never-defined.md` (inventaris 67 di HEAD `2ad80d5`,
tanpa cek lib asli). Host saja, tidak ada edit source/commit/ADB.
Hijau host BUKAN verified; audit ini tidak menaikkan verified.
Klaim dilabeli TERAMATI / INFERENSI / BELUM TERBUKTI.

Binary yang dicek (baca saja):
`~/workspace/samptest/app/src/main/jniLibs/arm64-v8a/libGTASA.so`
SHA-256 `ab39a4ce…3355`, 49.783.136 byte, not stripped + DWARF
(TERAMATI). Hash-nya beda dari target terkunci `12527bfd…` di
`docs/TARGET.md`; alamat di bawah adalah alamat file ini
(nama/linkage/tipe simbol INFERENSI sama di kedua build,
BELUM TERBUKTI untuk file terkunci).

`DT_NEEDED` libGTASA asli (TERAMATI `readelf -dW`, urutan persis):
`libSCAnd.so`, `libandroid.so`, `libc.so`, `libm.so`,
`liblog.so`, `libEGL.so`, `libGLESv2.so`, `libOpenSLES.so`,
`libOpenAL64.so`, `libstdc++.so`, `libdl.so`.

## Putusan ringkas

| Kelompok | Import sah (libc/libSCAnd/OpenAL/dll) | Definisi hilang nyata (kelas E baru) | Deklarasi mati | Lain |
|---|---:|---:|---:|---|
| `used but never defined` 65 deklarasi / 62 label unik | **0** | **0** | **0** | 65 artefak anonymous-namespace+asm-label; definisinya ada |
| `initialized and declared 'extern'` 17 | **0** | **0** | **0** | 17 definisi nyata (warning kosmetik): 4 data asli + 13 anchor test |

Tidak ada definisi yang perlu dibuat. Satu-satunya patch yang
diusulkan adalah kosmetik penyenyap 17 warning extern-init
(draft di bawah, belum diterapkan). 65 warning never-defined
dibiarkan: menyenyapkannya butuh memindah deklarasi keluar
anonymous namespace / header bersama (keputusan integrator,
sudah dicatat `never-defined.md`), dan menghapus deklarasinya
akan mematahkan pemanggil yang hidup.

## Reproduksi sapuan (TERAMATI)

```sh
# Sapuan penuh: semua TU source, flag host persis kecuali -O1
# (wall-host memakai -O3; 3 file emitter dicek ulang di -O3)
find source -name '*.cpp'   # 1.323 TU
c++ -O1 -DNDEBUG -std=gnu++17 -Wall -Wno-invalid-offsetof \
    -Isource -c <file> -o /tmp/...   # -P4, 0 gagal
# 'used but never defined': 65 baris, 3 file emitter
# 'initialized and declared': 17 baris, 17 file

# Konfirmasi -O3 persis wall-host pada 3 file emitter:
c++ -O3 -DNDEBUG -std=gnu++17 -Wall -Wno-invalid-offsetof \
    -Isource -c source/game/Vehicles/Automobile.cpp   # 41
c++ ... -c source/game/Core/Rope.cpp                  # 15
c++ ... -c source/game/Audio/AEVehicleAudioEntity.cpp #  9
```

Delta dari 67 (batch10) ke 65: `be1fed3` ("Fix 9 simbol asm
salah Automobile/Bike + pool GetAt lokal") mendefinisikan
`PedPoolGetAt`/`ObjectPoolGetAt` sebagai helper lokal
(`Automobile.cpp:2791,2797`, dari layout pool; di asli
`CPool<T,U>::GetAt` inline, tanpa simbol out-of-line — komentar
baris 2781-2790), jadi 2 warning hilang dan Automobile
43→41. Tujuh label kelas B batch10
(`PhysicalAddToMovingList`, `PedDamageCalcCtor/Dtor/Compute`,
`BikeDamageKnockOffRider`, `TakeRemoteControlledCar`,
`FatMuscleModifier`) kini berlabel benar dan ter-resolve ke
definisi asli (lihat tabel; semuanya terdefinisi di arsip host
dan di lib asli). Tidak ada emitter baru di 1.320 TU lain.

## 65 `used but never defined`: bukan import, bukan hilang, bukan mati

Semua 65 adalah deklarasi helper anonymous-namespace berlabel
`asm("<mangled asli>")`; GCC memperingatkan karena deklarasi
internal-linkage itu tak punya definisi di TU yang sama, tanpa
tahu label asm mengarah ke simbol eksternal TU lain (mekanisme
sudah dibuktikan `never-defined.md`). Cek putaran ini menambah
sisi lib asli + DT_NEEDED (TERAMATI):

- **62 label unik** (3 label dipakai 2×: `CObject::operator new`,
  `CObject::CObject(int,bool)`, `CPed::IsPlayer() const`).
- **61/62 terdefinisi di libGTASA asli** sebagai `FUNC`
  GLOBAL (60) / WEAK (1: `CCamera::IsSphereVisible`) di
  `.text`, **0 yang `UND`** — jadi tidak satu pun import dari
  `libSCAnd.so`/`libOpenAL64.so`/libc/libm/dll. Kesemuanya
  fungsi game/RenderWare milik libGTASA sendiri.
- **1/62 ABSENT di lib asli**: `_ZN19CEventVehicleDamageC1E…`
  (ctor C1). Pasangannya C2 terdefinisi di asli 0x44AD3C
  (120 B, ledger `verified`); C1 adalah alias yang di-emit
  bersama C2 oleh definisi ctor kita. Bukan import dan bukan
  definisi hilang: di arsip host C1 terdefinisi (`T`).
- **62/62 terdefinisi di `build-host/libgtarev.a`**
  (`nm --defined-only`, TERAMATI) — tidak ada kelas E baru.
- Ledger: 46 `verified` + 15 `reversed` + 1 C1-alias di atas.
- **0 deklarasi mati**: warning-nya sendiri mensyaratkan
  pemakaian, dan referensinya dipertahankan di objek
  (batch10 membuktikan `nm -u` di `-O3`/`-O0`; label yang sama
  kini ter-resolve definisi, bukan stub test bersimbol salah).

Risiko sisa sama seperti vonis batch10 kelas A: rendah.
Link error keras (ketahuan saat build) hanya bila definisi
tujuan dihapus/di-rename tanpa memperbarui label asm.
Kesetiaan ABI signature `void*`-style helper terhadap definisi
asli di luar cakupan audit ini (BELUM TERBUKTI, tanpa bukti
penyimpangan).


### `source/game/Vehicles/Automobile.cpp`

| Helper (baris) | Label asm | Lib asli | Ledger |
|---|---|---|---|
| `EventEditableResponseCtor` (509) | `_ZN22CEventEditableResponseC2Ev` | 0x442208 GLOBAL FUNC 36B | verified |
| `EventEditableResponseDtor` (511) | `_ZN22CEventEditableResponseD2Ev` | 0x44C380 GLOBAL FUNC 4B | verified |
| `PhysicalSkipPhysics` (1104) | `_ZN9CPhysical11SkipPhysicsEv` | 0x4E25E0 GLOBAL FUNC 136B | verified |
| `PhysicalApplyMoveSpeed` (1106) | `_ZN9CPhysical14ApplyMoveSpeedEv` | 0x4E1104 GLOBAL FUNC 104B | verified |
| `PhysicalApplyTurnSpeed` (1108) | `_ZN9CPhysical14ApplyTurnSpeedEv` | 0x4E116C GLOBAL FUNC 404B | verified |
| `PhysicalCheckCollision` (1110) | `_ZN9CPhysical14CheckCollisionEv` | 0x4E2E30 GLOBAL FUNC 416B | reversed |
| `PhysicalRemoveFromMovingList` (1837) | `_ZN9CPhysical20RemoveFromMovingListEv` | 0x4E0C18 GLOBAL FUNC 124B | verified |
| `PhysicalAddToMovingList` (1839) | `_ZN9CPhysical15AddToMovingListEv` | 0x4E0BBC GLOBAL FUNC 92B | reversed |
| `CameraCamShake` (2378) | `_ZN7CCamera8CamShakeEffff` | 0x4B96E0 GLOBAL FUNC 192B | verified |
| `SetClumpForAllAtomicsFlag` (2380) | `_ZN18CVisibilityPlugins25SetClumpForAllAtomicsFlagEP7RpClumpi` | 0x6F9CE8 GLOBAL FUNC 16B | reversed |
| `EventVehicleOnFireCtor` (2520) | `_ZN19CEventVehicleOnFireC1EP8CVehicle` | 0x44A338 GLOBAL FUNC 60B | verified |
| `EventVehicleOnFireDtor` (2522) | `_ZN19CEventVehicleOnFireD1Ev` | 0x44A374 GLOBAL FUNC 40B | verified |
| `EventDangerCtor` (2527) | `_ZN12CEventDangerC1EP7CEntityf` | 0x44C070 GLOBAL FUNC 100B | verified |
| `EventDangerDtor` (2529) | `_ZN12CEventDangerD1Ev` | 0x44C0D4 GLOBAL FUNC 40B | verified |
| `ObjectOperatorNew` (2751) | `_ZN7CObjectnwEm` | 0x53C0C0 GLOBAL FUNC 132B | reversed |
| `ObjectCtor` (2753) | `_ZN7CObjectC1Ev` | 0x53B828 GLOBAL FUNC 64B | reversed |
| `ObjectCtorModel` (2754) | `_ZN7CObjectC1Eib` | 0x53BC64 GLOBAL FUNC 96B | reversed |
| `PedDamageCalcCtor` (2756) | `_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb` | 0x443B58 GLOBAL FUNC 24B | verified |
| `PedDamageCalcDtor` (2759) | `_ZN28CPedDamageResponseCalculatorD1Ev` | 0x443B70 GLOBAL FUNC 4B | verified |
| `PedDamageCalcCompute` (2761) | `_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb` | 0x443B74 GLOBAL FUNC 904B | verified |
| `EventDamageCtor` (2764) | `_ZN12CEventDamageC1EP7CEntityj11eWeaponType14ePedPieceTypeshbb` | 0x444628 GLOBAL FUNC 160B | verified |
| `EventDamageDtor` (2768) | `_ZN12CEventDamageD1Ev` | 0x4446C8 GLOBAL FUNC 40B | verified |
| `EventDamageAffectsPed` (2769) | `_ZNK12CEventDamage10AffectsPedEP4CPed` | 0x444BAC GLOBAL FUNC 948B | verified |
| `EventKnockOffBikeCtor` (2771) | `_ZN18CEventKnockOffBikeC1EP8CVehicleRK7CVectorS4_ff11eWeaponTypeaiP4CPedbb` | 0x448640 GLOBAL FUNC 196B | verified |
| `EventKnockOffBikeDtor` (2777) | `_ZN18CEventKnockOffBikeD1Ev` | 0x448944 GLOBAL FUNC 84B | verified |
| `EventGroupAdd` (2779) | `_ZN11CEventGroup3AddER6CEventb` | 0x4409A4 GLOBAL FUNC 544B | verified |
| `WeaponCtor` (2803) | `_ZN7CWeaponC1E11eWeaponTypei` | 0x7009C0 GLOBAL FUNC 108B | verified |
| `WeaponFireInstantHit` (2805) | `_ZN7CWeapon14FireInstantHitEP7CEntityP7CVectorS3_S1_S3_S3_bb` | 0x701494 GLOBAL FUNC 5772B | reversed |
| `WeaponAddGunshell` (2809) | `_ZN7CWeapon11AddGunshellEP7CEntityRK7CVectorRK9CVector2Df` | 0x70572C GLOBAL FUNC 424B | reversed |
| `WeaponDoTankDoomAiming` (2812) | `_ZN7CWeapon16DoTankDoomAimingEP7CEntityS1_P7CVectorS3_` | 0x707284 GLOBAL FUNC 1196B | reversed |
| `TaskManagerFindActive` (2815) | `_ZNK12CTaskManager20FindActiveTaskByTypeEi` | 0x64E348 GLOBAL FUNC 532B | verified |
| `TaskManagerSimplest` (2817) | `_ZNK12CTaskManager21GetSimplestActiveTaskEv` | 0x64E2A4 GLOBAL FUNC 100B | verified |
| `BikeDamageKnockOffRider` (4673) | `_ZN5CBike19DamageKnockOffRiderEP8CVehicleftP7CEntityR7CVectorS5_` | 0x681D48 GLOBAL FUNC 1344B | verified |
| `EventVehicleDamageCtor` (4677) | `_ZN19CEventVehicleDamageC1EP8CVehicleP7CEntity11eWeaponType` | ABSENT (alias C1, lihat teks) | — (C1 dari C2 verified) |
| `EventVehicleDamageDtor` (4680) | `_ZN19CEventVehicleDamageD1Ev` | 0x44ADB4 GLOBAL FUNC 84B | verified |
| `FindPlayerSpeedRaw` (5049) | `_Z15FindPlayerSpeedi` | 0x4F0378 GLOBAL FUNC 68B | verified |
| `FindPlayerCoorsRaw` (5050) | `_Z15FindPlayerCoorsi` | 0x4EFEA8 GLOBAL FUNC 112B | verified |
| `TakeRemoteControlledCar` (5051) | `_ZN7CRemote33TakeRemoteControlledCarFromPlayerEb` | 0x3ECAB0 GLOBAL FUNC 256B | reversed |
| `FindPlayerSlotRemote` (5053) | `_ZN6CWorld38FindPlayerSlotWithRemoteVehiclePointerEPv` | 0x511D58 GLOBAL FUNC 48B | verified |
| `FatMuscleModifier` (5055) | `_ZN6CStats23GetFatAndMuscleModifierE17eStatModAbilities` | 0x4FF82C GLOBAL FUNC 1348B | verified |
| `CameraLookingForwardFirstPerson` (5061) | `_ZN7CCamera28GetLookingForwardFirstPersonEv` | 0x4B9E18 GLOBAL FUNC 60B | verified |

### `source/game/Core/Rope.cpp`

| Helper (baris) | Label asm | Lib asli | Ledger |
|---|---|---|---|
| `IsSphereVisible` (53) | `_ZN7CCamera15IsSphereVisibleERK7CVectorf` | 0x3C0430 WEAK FUNC 548B | verified |
| `DefinedState` (56) | `_Z12DefinedStatev` | 0x6F4EC4 GLOBAL FUNC 236B | reversed |
| `RwRenderStateSet` (59) | `_Z16RwRenderStateSet13RwRenderStatePv` | 0x27D668 GLOBAL FUNC 80B | verified |
| `RwIm3DTransform` (73) | `_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj` | 0x275D54 GLOBAL FUNC 204B | reversed |
| `RwIm3DRenderIndexedPrimitive` (77) | `_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti` | 0x275E70 GLOBAL FUNC 360B | reversed |
| `RwIm3DEnd` (80) | `_Z9RwIm3DEndv` | 0x275E20 GLOBAL FUNC 80B | reversed |
| `ObjectNew` (82) | `_ZN7CObjectnwEm` | 0x53C0C0 GLOBAL FUNC 132B | reversed |
| `ObjectCtor` (83) | `_ZN7CObjectC1Eib` | 0x53BC64 GLOBAL FUNC 96B | reversed |
| `FindGroundZ` (85) | `_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity` | 0x50F408 GLOBAL FUNC 156B | verified |
| `GetPad` (88) | `_ZN4CPad6GetPadEi` | 0x4DB628 GLOBAL FUNC 20B | verified |
| `GetCarGunUpDown` (89) | `_ZN4CPad15GetCarGunUpDownEbP11CAutomobilefb` | 0x4DC824 GLOBAL FUNC 700B | verified |
| `CraneReleaseJustDown` (92) | `_ZN4CPad20CraneReleaseJustDownEv` | 0x4DD4C0 GLOBAL FUNC 52B | verified |
| `IsTouched` (94) | `_ZN15CTouchInterface9IsTouchedENS_9WidgetIDsEP9CVector2Di` | 0x36FC60 GLOBAL FUNC 188B | verified |
| `ReportMissionAudioEvent` (96) | `_ZN12CAudioEngine23ReportMissionAudioEventEtP9CPhysicalff` | 0x49BABC GLOBAL FUNC 8B | reversed |
| `PedIsPlayer` (99) | `_ZNK4CPed8IsPlayerEv` | 0x595400 GLOBAL FUNC 28B | verified |

### `source/game/Audio/AEVehicleAudioEntity.cpp`

| Helper (baris) | Label asm | Lib asli | Ledger |
|---|---|---|---|
| `RequestNewSound` (60) | `_ZN15CAESoundManager15RequestNewSoundEP8CAESound` | 0x484A2C GLOBAL FUNC 256B | verified |
| `CancelSoundsInBankSlot` (62) | `_ZN15CAESoundManager22CancelSoundsInBankSlotEsh` | 0x484D8C GLOBAL FUNC 140B | verified |
| `AreSoundsPlayingInBankSlot` (64) | `_ZN15CAESoundManager26AreSoundsPlayingInBankSlotEs` | 0x484B2C GLOBAL FUNC 80B | verified |
| `AreSoundsOfThisEventPlayingForThisEntity` (66) | `_ZN15CAESoundManager40AreSoundsOfThisEventPlayingForThisEntityEsP14CAEAudioEntity` | 0x484B7C GLOBAL FUNC 96B | verified |
| `PedIsAlive` (102) | `_ZNK4CPed7IsAliveEv` | 0x59AFC8 GLOBAL FUNC 20B | verified |
| `PedIsPlayer` (103) | `_ZNK4CPed8IsPlayerEv` | 0x595400 GLOBAL FUNC 28B | verified |
| `GetPadFromPlayer` (104) | `_ZN10CPlayerPed16GetPadFromPlayerEv` | 0x5C1F9C GLOBAL FUNC 40B | verified |
| `VehicleUsesSiren` (106) | `_ZNK8CVehicle9UsesSirenEv` | 0x6A8B3C GLOBAL FUNC 120B | verified |
| `GetWheelStatus` (108) | `_ZNK14CDamageManager14GetWheelStatusEi` | 0x6909C4 GLOBAL FUNC 12B | verified |

## 17 `initialized and declared 'extern'`: semuanya definisi

Di C++ `extern T x = …;` adalah definisi (initializer
membatalkannya sebagai deklarasi murni); GCC hanya
memperingatkan bentuknya. Jadi kelompok ini secara definisi
tidak bisa berisi "definisi hilang" — yang diaudit adalah
apakah simbolnya import/mati/tidak-asli. Grep
`^\s*extern\b[^;]*=[^=]` di `source/` memberi tepat 17 baris
dan kompilasi 17 file-nya memancarkan tepat 17 warning
(TERAMATI). Triase batch10 mencatat 70 untuk source+tests;
53 sisanya di `tests/` (terbanyak `collision_stubs.cpp` 29)
di luar cakupan angka wall-host/`gtarev` tugas ini.

### 4 data asli (terdefinisi di lib asli, nilai cocok)

| Simbol (definisi kita) | Lib asli (TERAMATI) | Nilai awal | Pemakai |
|---|---|---|---|
| `MAX_CUTJUMP_TIME` (`Core/CutsceneCameraFree2.cpp:9`, `float = 32.0f`) | GLOBAL OBJECT 4 B `.data` 0x88B7A8 | 32.0f persis (baca byte .data) | `CutsceneCameraFree2.cpp:54,109` |
| `frameTKList` (`Renderer/RwFrame.cpp:91`, `PluginRegistryStorage = {0xC8,0xC8,0,0,nullptr,nullptr}`) | GLOBAL OBJECT 32 B `.data` 0x85A628 | u32 {200,200,0,0,0,0,0,0} persis | `RwFrame.cpp:110,232`; extern di `RwBinFrame.h:81` |
| `VehicleNames` (`Vehicles/HandlingDataMgr.cpp:24`, `char[210][14]`) | GLOBAL OBJECT 2.940 B `.data` 0x88D090 (=210×14) | `LANDSTAL\0…`,`BRAVURA\0…`,`BUFFALO\0…` persis | `HandlingDataMgr.cpp:113` (`GetHandlingId`) |
| `INT123_pnts` (`library/mpg123/L26MpgMisc.cpp:414`, `double*[5]`) | GLOBAL OBJECT 40 B `.data` 0x85C0F8 (=5×8) | asli: 5 pointer nol di .data (diisi `prepare_decode_tables`); kita: pre-init ke `pnts_storage[0..4]` lalu diisi `INT123_prepare_decode_tables` baris 443-447 | `L26MpgMisc.cpp:333-369` (decode) |

Keempatnya terdefinisi juga di arsip host (`D`, TERAMATI),
bukan `UND` di lib asli (bukan import DT_NEEDED mana pun),
dan dipakai — bukan deklarasi mati. Satu beda perilaku yang
dicatat, bukan difix di sini: `INT123_pnts` kita valid
sebelum `prepare_decode_tables` (menunjuk storage nol),
sedangkan aslinya null sampai prepare jalan; sesudah prepare
keduanya terisi tabel yang sama (INFERENSI dari kode pengisi;
kesetaraan isi tabel BELUM TERBUKTI di tugas ini). Mengubahnya
ke nol-init persis asli akan mematahkan pengisi kita yang
menulis lewat pointer itu, jadi bentuk sekarang disengaja
secara struktural.

### 13 anchor test (simbol invented, disengaja)

`wave_br_script{,2,3,4,6,7,8,9,10,11,12,13}free_anchor`
(12, di `Core/Script*Free.cpp`) +
`wave_ao_save_screen_dtor_anchor` (`HUD/SaveScreenDtor.cpp:40`),
semua `extern "C" int … = 1;` dengan komentar "Anchor: pulls
this TU into its host test despite weak … stubs in
collision_stubs.cpp" (TERAMATI, mis. `ScriptFree.cpp:193-195`).

- ABSENT di libGTASA asli (TERAMATI symtab) dan bukan import:
  ini simbol ekstra kita, kebalikan kelas E (terdefinisi tapi
  tidak asli), bukan definisi hilang.
- Tidak mati: 13 file test meng-`extern` + memeriksa
  `== 1` (TERAMATI grep `tests/`: 13 referensi di 13 file),
  dan itulah mekanisme penarik TU-nya. Menghapusnya berisiko
  test menarik stub weak `collision_stubs.cpp` alih-alih TU
  asli — jangan hapus.
- Di build device mereka menjadi 13 simbol `int` ekstra
  terdefinisi; tidak ada bukti mengganggu adapter dua-sisi
  (BELUM TERBUKTI, di luar cakupan). Bila integrator mengejar
  paritas simbol persis, jalur bersihnya `#ifndef` host-only
  di 13 definisi + 13 referensi test — perubahan perilaku
  build, bukan kosmetik, keputusan integrator; tidak
  diusulkan sebagai patch di sini.

## Draft patch (kosmetik saja; tidak ada definisi hilang)

Karena definisi hilang nyata = 0, tidak ada patch definisi.
Satu-satunya draft adalah penyenyap 17 warning extern-init
dengan bentuk blok `extern "C" { … }` (linkage dan simbol
identik, tanpa `extern`+initializer). Tidak ada flag pragma
untuk warning ini di GCC 13 (`-Wextern-initializer` tidak
dikenal, TERAMATI snippet) — bentuk blok adalah caranya.

Verifikasi draft (TERAMATI, patch TIDAK diterapkan):
`git apply --check` lulus terhadap HEAD `330856e` (17 file);
salinan tertransformasi 5 file sampel (keempat data +
`ScriptFree.cpp`; 12 anchor lain pola identik) terkompilasi
`-O1 -Wall` exit 0 dengan 0 warning extern-init, dan `nm`
menunjukkan simbol yang sama (`D MAX_CUTJUMP_TIME`,
`D frameTKList`, `D VehicleNames`, `D INT123_pnts`,
`D wave_br_scriptfree_anchor`). Sesudah patch, sapuan
extern-init di `source/` harus 17→0; never-defined tetap 65
(artefak, dibiarkan). Ctest tidak dijalankan untuk draft
kosmetik yang belum diterapkan — integrator menjalankannya
bila menerapkan.

```diff
--- a/source/game/Core/CutsceneCameraFree2.cpp
+++ b/source/game/Core/CutsceneCameraFree2.cpp
@@ -6,7 +6,7 @@
 // rev mengikat objek libGTASA.so asli dan rev_<nama>
 // adapter tidak ada. Ukuran/alamat/init symtab+.data asli
 // persis (TERAMATI); .bss nol.
-extern "C" float MAX_CUTJUMP_TIME = 32.0f; // 0x88B7A8 .data
+extern "C" { float MAX_CUTJUMP_TIME = 32.0f; } // 0x88B7A8 .data
 
 // Bodies from the arm64 disassembly (see the header for the
 // path layout, marker rules and quirks). Reversed, NOT
--- a/source/game/Core/Script10Free.cpp
+++ b/source/game/Core/Script10Free.cpp
@@ -2122,4 +2122,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script10free_anchor = 1;
+extern "C" { int wave_br_script10free_anchor = 1; }
--- a/source/game/Core/Script11Free.cpp
+++ b/source/game/Core/Script11Free.cpp
@@ -2235,4 +2235,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script11free_anchor = 1;
+extern "C" { int wave_br_script11free_anchor = 1; }
--- a/source/game/Core/Script12Free.cpp
+++ b/source/game/Core/Script12Free.cpp
@@ -3008,4 +3008,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script12free_anchor = 1;
+extern "C" { int wave_br_script12free_anchor = 1; }
--- a/source/game/Core/Script13Free.cpp
+++ b/source/game/Core/Script13Free.cpp
@@ -2137,4 +2137,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script13free_anchor = 1;
+extern "C" { int wave_br_script13free_anchor = 1; }
--- a/source/game/Core/Script2Free.cpp
+++ b/source/game/Core/Script2Free.cpp
@@ -1149,4 +1149,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script2free_anchor = 1;
+extern "C" { int wave_br_script2free_anchor = 1; }
--- a/source/game/Core/Script3Free.cpp
+++ b/source/game/Core/Script3Free.cpp
@@ -1568,4 +1568,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script3free_anchor = 1;
+extern "C" { int wave_br_script3free_anchor = 1; }
--- a/source/game/Core/Script4Free.cpp
+++ b/source/game/Core/Script4Free.cpp
@@ -2099,4 +2099,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script4free_anchor = 1;
+extern "C" { int wave_br_script4free_anchor = 1; }
--- a/source/game/Core/Script6Free.cpp
+++ b/source/game/Core/Script6Free.cpp
@@ -1386,4 +1386,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script6free_anchor = 1;
+extern "C" { int wave_br_script6free_anchor = 1; }
--- a/source/game/Core/Script7Free.cpp
+++ b/source/game/Core/Script7Free.cpp
@@ -1505,4 +1505,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script7free_anchor = 1;
+extern "C" { int wave_br_script7free_anchor = 1; }
--- a/source/game/Core/Script8Free.cpp
+++ b/source/game/Core/Script8Free.cpp
@@ -2398,4 +2398,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script8free_anchor = 1;
+extern "C" { int wave_br_script8free_anchor = 1; }
--- a/source/game/Core/Script9Free.cpp
+++ b/source/game/Core/Script9Free.cpp
@@ -2275,4 +2275,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_script9free_anchor = 1;
+extern "C" { int wave_br_script9free_anchor = 1; }
--- a/source/game/Core/ScriptFree.cpp
+++ b/source/game/Core/ScriptFree.cpp
@@ -192,4 +192,4 @@
 
 // Anchor: pulls this TU into its host test despite weak
 // ProcessCommands stubs in collision_stubs.cpp.
-extern "C" int wave_br_scriptfree_anchor = 1;
+extern "C" { int wave_br_scriptfree_anchor = 1; }
--- a/source/game/HUD/SaveScreenDtor.cpp
+++ b/source/game/HUD/SaveScreenDtor.cpp
@@ -37,4 +37,4 @@
 
 // Wave AO: anchor so host test pulls this TU (implicit weak D0 in
 // test TU would otherwise satisfy the reference locally).
-extern "C" int wave_ao_save_screen_dtor_anchor = 1;
+extern "C" { int wave_ao_save_screen_dtor_anchor = 1; }
--- a/source/game/Renderer/RwFrame.cpp
+++ b/source/game/Renderer/RwFrame.cpp
@@ -88,8 +88,8 @@
 // Global (unmangled) in the binary, 0x85A628: RwBinFrame.cpp
 // references it as extern "C"; a TU-static definition would leave
 // that reference to resolve against libGTASA.so at runtime.
-extern "C" PluginRegistryStorage frameTKList = {0xC8, 0xC8, 0, 0,
-                                                nullptr, nullptr};
+extern "C" { PluginRegistryStorage frameTKList = {0xC8, 0xC8, 0, 0,
+                                                nullptr, nullptr}; }
 static int32 _rwFrameFreeListBlockSize = 50;
 static int32 _rwFrameFreeListPreallocBlocks = 1;
 alignas(8) static unsigned char frameFreeListStorage[0x38];
--- a/source/game/Vehicles/HandlingDataMgr.cpp
+++ b/source/game/Vehicles/HandlingDataMgr.cpp
@@ -21,7 +21,7 @@
 // rev_VehicleNames adapter tidak ada dan GetHandlingId rev
 // membaca tabel libGTASA.so asli. Isi awal persis tabel
 // .data asli (nama model, nol-pad ke 14 byte), TERAMATI.
-extern "C" char VehicleNames[210][14] = {
+extern "C" { char VehicleNames[210][14] = {
     "LANDSTAL", "BRAVURA", "BUFFALO", "LINERUN", "PEREN", "SENTINEL",
     "DUMPER", "FIRETRUK", "TRASH", "STRETCH", "MANANA", "INFERNUS",
     "VOODOO", "PONY", "MULE", "CHEETAH", "AMBULAN", "MOONBEAM",
@@ -57,7 +57,7 @@
     "SHAMAL", "HYDRA", "NEVADA", "AT400", "ANDROM", "DODO",
     "SPARROW", "SEASPAR", "MAVERICK", "COASTMAV", "POLMAV", "HUNTER",
     "LEVIATHN", "CARGOBOB", "RAINDANC", "RCBARON", "RCGOBLIN", "RCRAIDER",
-};
+}; }
 
 // 0x69332C. Quirk TERAMATI: constructs all 210 transmissions
 // first, then memsets the whole manager to zero, wiping them
--- a/source/library/mpg123/L26MpgMisc.cpp
+++ b/source/library/mpg123/L26MpgMisc.cpp
@@ -411,9 +411,9 @@
 
 // pnts storage (data symbol in the original; prepare_decode_tables fills it)
 static double pnts_storage[5][16];
-extern "C" double* INT123_pnts[5] = {pnts_storage[0], pnts_storage[1],
+extern "C" { double* INT123_pnts[5] = {pnts_storage[0], pnts_storage[1],
                                      pnts_storage[2], pnts_storage[3],
-                                     pnts_storage[4]};
+                                     pnts_storage[4]}; }
 
 // ================= tabinit.c =================
 
```

## Batas

- Alamat/ukuran dari file `ab39a4ce…` yang ditunjuk tugas, bukan target terkunci `12527bfd…` (lihat kepala laporan).
- Audit memeriksa keberadaan/linkage/definisi simbol, bukan kesetiaan ABI signature helper, isi tabel `INT123_pnts`/`VehicleNames` di luar sampel yang dicek, atau perilaku perangkat. Tidak ada klaim verified baru.
- `tests/` (53 extern-init tambahan per triase) dan warning kelas lain wall-host di luar cakupan.
