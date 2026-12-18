# Fix label asm kelas B/C sisa (di luar Script12Free/WaterLevel/Automobile/FileLoader/Stats)

HEAD awal `775114c`, 2026-12-19. Host saja, ADB offline, tidak ada
commit/push. Hijau host BUKAN verified; pekerjaan ini tidak
menaikkan verified. Klaim dilabeli TERAMATI / INFERENSI / BELUM
TERBUKTI. Lima file terlarang tidak disentuh worker ini (modifikasi
pada kelimanya di tree yang sama adalah worker paralel).

## Ringkasan

- Kelas B: **26 deklarasi / 25 label unik** diperbaiki di 14 file
  (`AudioEngine.cpp` 5, `GameLogic.cpp` 4, `VehicleModelInfo.cpp` 3,
  `TaskComplexKillPedOnFootArmed.cpp` 3, `Vehicle.cpp` 2, dan 1
  masing-masing di `CarGenerator.cpp`, `Camera.cpp`,
  `WidgetPlayerInfo.cpp`, `GroupEventHandler.cpp`,
  `VehiclePotentialCollisionScanner.cpp`, `Shadows.cpp`,
  `TheScripts.cpp`, `TaskComplexGoToCarDoorAndStandStill.cpp`,
  `Bike.cpp`; label `CCheat::m_aCheatsActive` muncul di 2 file).
- Kelas C: **5 deklarasi / 3 label** diselesaikan (definisi lokal
  `g_PedIkDiffDot` + `MOVEMENT_RATES`, dispatch virtual
  `GetTaskType` di Bike).
- Weak stub: 27 baris weak berlabel salah dihapus dari
  `tests/collision_stubs.cpp`; shadow/definisi test-spesifik
  diganti labelnya ke mangling benar (perilaku perekam test
  dipertahankan); weak stub `CTask::GetTaskType` di
  `tests/test_bike.cpp` dihapus; definisi yatim `MOVEMENT_RATES`
  di `tests/test_task_complex_enter_car.cpp` dihapus.
- Komentar basi yang menyebut label salah diperbarui di
  `AEAudioUtility.h`, `Cheat.h`, `Transmission.h`.
- Verifikasi (TERAMATI): build host `gtarev` + 18 test terkait
  hijau (ctest 18/18); 16 TU source yang diubah ter-compile
  arm64 (`aarch64-linux-android26-clang++ -std=c++17`);
  `nm build-host/libgtarev.a`: 16 fungsi tujuan `T`, 9 data `B`,
  `_ZL14g_PedIkDiffDot` `D`, `_ZL14MOVEMENT_RATES` `r` (lokal,
  sesuai linkage file-static aslinya); tidak ada label salah
  tersisa sebagai undefined di arsip.

## Kelas B per file

Length-prefix murni (ganti label saja): AudioEngine 5
(`CAEAudioUtility` 14→15, `s_pVehicleAudioSettingsForRadio`
32→31, `s_pPlayerAttachedForRadio` 24→25, `s_bScannerDisabled`
17→18, `s_nScannerPlaybackState` 21→23), GameLogic 4
(`m_CountDownToPedsAtStart` 23→24, `m_bIsHospital` 12→13,
`ms_entryExitStackPosn` 20→21, `m_aCheatsActive` 14→15),
VehicleModelInfo `m_aCheatsActive` 14→15, KillPedOnFootArmed 3
(`FindAndReserveCoverPoint` 23→24, `GetTaskUseGun` 12→13,
`CTaskSimpleGoToPoint` 21→20), Vehicle `ReleasePickedUpObject`
22→21, CarGenerator `CVehicleModelInfo` 21→17, Camera
`AnimatePedColModelSkinnedWorld` 31→30 + `RpClump` 8→7,
GroupEventHandler `CPedGroupIntelligence` 22→21, TheScripts
`CPedIntelligence` 13→16 + `RecordEventForScript` 21→20.

Signature/nama disesuaikan mengikuti ledger:

| File | Perubahan |
|---|---|
| `VehicleModelInfo.cpp` | `ClearClumpForAllAtomicsFlag(RpClump*, uint32)` → `int32` (`...EP7RpClumpi`); `SetCurrentTxd(int32, void*)` → `const char*` (`EiPKc`, kedua pemanggil mengoper `nullptr`, TERAMATI) |
| `WidgetPlayerInfo.cpp` | `asm("RwTextureRead")` → `_Z13RwTextureReadPKcS0_` |
| `VehiclePotentialCollisionScanner.cpp` | `_ZNK7CEntity11GetColModelEv` → non-const `_ZN7CEntity11GetColModelEv` |
| `Shadows.cpp` | `_ZN7CMatrix12CopyToRwMatrix...` → `_ZNK7CMatrix14CopyToRwMatrixEP11RwMatrixTag` |
| `TaskComplexGoToCarDoorAndStandStill.cpp` | ctor `CTaskComplexFollowPointRoute` kelebihan satu `int` dibuang (`iiffbbb`→`iffbbb`); pemanggil mengoper `0, 0` → `0` (mode) |
| `Vehicle.cpp` | `CRopes::RegisterRope` ditulis ulang mengikuti ledger `Eyj7CVectorbhbP9CPhysicali`: `(uint64, uint32, CVector, bool, uint8, bool, CPhysical*, int32)`; pemanggil: `segCount` di-cast `uint8` (truncation sesuai ABI parameter asli), `1`→`true`, `this` (`CVehicle : CPhysical`) apa adanya, `20000` `int32`. Konsisten dengan pemanggil benar di `Object.cpp`/`Heli.cpp` (TERAMATI) |
| `Bike.cpp` | `cTransmission::CalculateDriveAcceleration` 29→26, `S2_/S3_`→`S1_/S4_`, `bool cheat` ekor dibuang; argumen `0` sisipan di pemanggil dibuang dan `CCheat::m_aCheatsActive[0x23]` diteruskan sebagai `uint8 cheatType` 1/0 (INFERENSI dari semantik `cheatType` di `Transmission.cpp`: 1 = cheat aktif, 2 = nitros; pemetaan persis di disassembly Bike BELUM TERBUKTI ulang di tugas ini) |

## Kelas C

- `g_PedIkDiffDot` (3 deklarasi extern `_ZL14g_PedIkDiffDot`):
  storage didefinisikan di `TaskComplexAvoidEntity`/
  `TaskComplexAvoidOtherPedWhileWandering` tetap extern;
  definisi di `TaskSimpleGoTo.cpp` berlabel sama, nilai
  `0.9238795f` (bit `0x3f6c835e` persis, TERAMATI dari
  inisialiser L05). `nm`: `D` di arsip dan objek arm64.
  Definisi test `pedIkDiffDot = 0.5f` di 3 test terkait
  dipertahankan sebagai shadow terkontrol.
- `MOVEMENT_RATES` (`TaskComplexEnterCar.cpp`): tabel lokal
  `const float[3] = {0.1f, 0.2f, 0.2f}` berlabel
  `_ZL14MOVEMENT_RATES`, ter-emit `r` (internal linkage seperti
  aslinya; hanya TU ini yang memakai). Indeks pilihan 3 tidak
  mencapai pembacaan tabel (return lebih dulu, TERAMATI alur
  `GetCameraStickModifier`).
- `CTask::GetTaskType` (`Bike.cpp`): helper asm-label dihapus,
  diganti dispatch vtable slot 5 lokal (pola sama seperti
  `TaskComplexLeaveCarAndFlee.cpp`/`CarAI.cpp`, TERAMATI);
  pemanggil kini menerima `int32` langsung. Di `test_bike`,
  `GetActiveTask` weak mengembalikan null sehingga jalur ini
  tidak teruji host (BELUM TERBUKTI runtime).

## Weak stub / test

- `tests/collision_stubs.cpp`: 27 baris weak berlabel salah
  scope ini dihapus. Weak berlabel **benar** yang sudah ada
  (mis. `CEntity::GetColModel`, `CTxdStore::SetCurrentTxd`,
  `CCheat::m_aCheatsActive`, `CPedIntelligence::GetTaskUseGun`)
  sengaja dipertahankan: menghapusnya mengubah perilaku
  ratusan test yang mengandalkan stub itu, di luar scope
  verifikasi tugas ini. Konsekuensi: di binary test yang
  memakai shadow/stub itu simbol tampil `W`/shadow, bukan `T`;
  bukti `T`/`B` diambil dari arsip `libgtarev.a`.
- Test-spesifik diganti label (bukan dihapus) agar perekam/
  storage terkontrol tetap bekerja: `test_audio_engine`,
  `test_game_logic`, `test_vehicle_model_info` (+signature stub
  `ClearClumpForAllAtomicsFlag` `uint32`→`int32`),
  `test_task_complex_kill_ped_on_foot_armed`, `test_vehicle`,
  `test_car_generator`, `test_camera`, `test_group_event_handler`,
  `test_vehicle_potential_collision_scanner`, `test_shadows`,
  `test_the_scripts`, `test_widget_player_info`, `test_bike`
  (weak `CalculateDriveAcceleration` diganti label benar;
  weak `GetTaskType` dihapus),
  `test_task_complex_go_to_car_door_and_stand_still` (stub
  `StubFollow` kehilangan satu `int`, `g_followB` kini 0).

## Verifikasi

- `cmake --build build-host` target `gtarev` + 18 test:
  `test_audio_engine`, `test_game_logic`,
  `test_vehicle_model_info`,
  `test_task_complex_kill_ped_on_foot_armed`, `test_vehicle`,
  `test_car_generator`, `test_camera`, `test_widget_player_info`,
  `test_group_event_handler`,
  `test_vehicle_potential_collision_scanner`, `test_shadows`,
  `test_the_scripts`,
  `test_task_complex_go_to_car_door_and_stand_still`, `test_bike`,
  `test_task_complex_avoid_entity`,
  `test_task_complex_avoid_other_ped_while_wandering`,
  `test_task_simple_go_to`, `test_task_complex_enter_car` —
  ctest **18/18 passed** (TERAMATI; satu percobaan build pertama
  gagal karena tabrakan `ar` dengan worker paralel di
  `build-host` yang sama, ulangan bersih).
- Compile arm64 16 TU source berubah: bersih, tanpa error.
- `nm --defined-only build-host/libgtarev.a` (TERAMATI):
  `T` untuk ClearClumpForAllAtomicsFlag, SetCurrentTxd,
  FindAndReserveCoverPoint, GetTaskUseGun,
  CTaskSimpleGoToPoint C1, RegisterRope, ReleasePickedUpObject,
  SetCustomCarPlateText, AnimatePedColModelSkinnedWorld,
  RwTextureRead, CPedGroupIntelligence::SetTask, GetColModel,
  CopyToRwMatrix, RecordEventForScript,
  CTaskComplexFollowPointRoute C1, CalculateDriveAcceleration;
  `B` untuk 5 data AudioEngine + 4 data GameLogic/CCheat;
  `D _ZL14g_PedIkDiffDot`, `r _ZL14MOVEMENT_RATES`.
  `nm -u` arsip: 0 label salah scope ini tersisa (termasuk
  `RwTextureRead` polos dan `_ZNK5CTask11GetTaskTypeEv`).
- Suite host penuh (1.313 test) tidak dijalankan; hanya test
  terkait di atas. Perilaku runtime di perangkat BELUM
  TERBUKTI (ADB offline), terutama pemetaan `cheatType` Bike
  dan dispatch `GetTaskType` slot 5 di jalur DamageKnockOffRider.
