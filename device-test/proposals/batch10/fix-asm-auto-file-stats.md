# Fix label asm kelas B: Automobile (7) + FileLoader (6) + Stats (5)

HEAD awal `775114c`, 2026-12-19. Host saja, ADB offline, tidak ada
commit/push. Hijau host BUKAN verified; pekerjaan ini tidak menaikkan
verified. Klaim dilabeli TERAMATI / INFERENSI / BELUM TERBUKTI.
Sumber daftar: `asm-label-audit.md` (kelas B ketiga file ini; tidak
ada kelas C di ketiganya — TERAMATI audit).

**Catatan tree bersama**: selama pekerjaan ini worker paralel lain
mengubah banyak file di tree yang sama (WaterLevel, AudioEngine,
Script12Free, Bike, Vehicle, dll. + `tests/collision_stubs.cpp`).
Angka/diff di bawah hanya untuk 18 simbol tugas ini. Dua kegagalan
link yang muncul belakangan berasal dari hapusan stub worker lain,
bukan 18 simbol ini — lihat "Batas".

## Ringkasan

- 18 label asm salah diperbaiki ke mangling benar: 17 length-prefix
  murni (ganti label saja) + 1 signature (`Stats.cpp`
  `GxtCharToAscii` argumen kedua `uint16`→`uint8`, `Ptt`→`Pth`;
  semua pemanggil mengoper `0` — TERAMATI grep).
- Ke-18 simbol benar terdefinisi di `build-host/libgtarev.a`
  (TERAMATI `nm`): fungsi `T` (9), data `B`/`D` (8), vtable `V` (1).
  Tidak ada lagi referensi undefined bersimbol salah dari ketiga TU
  (TERAMATI `nm -u` objek arm64 + grep source/tests).
- Weak stub bersimbol salah dihapus; stub fungsional test di-rename
  ke simbol benar; 5 weak stub bersimbol benar yang menutupi
  definisi asli di `collision_stubs.cpp` dihapus, 3 dipertahankan/
  ditambah dengan alasan rantai TU (di bawah).

## Per simbol

### `source/game/Vehicles/Automobile.cpp` (7)

| Salah → Benar | Definisi asli | nm arsip |
|---|---|---|
| `_ZN13CMonsterTruck19DUMPER_COL_ANGLEMULTE` → `20…` | `CMonsterTruck::DUMPER_COL_ANGLEMULT` `MonsterTruck.cpp:64` | `D` |
| `_ZN6CPlane20ANDROM_COL_ANGLE_MULTE` → `21…` | `CPlane::ANDROM_COL_ANGLE_MULT` `Plane.cpp:185` | `D` |
| `_ZN7CWanted33bUseNewsHeliInAdditionToPoliceE` → `30…` | `CWanted::bUseNewsHeliInAdditionToPolice` `Wanted.cpp:85` | `B` |
| `_ZTV30CEventVehicleDamageCollision` → `_ZTV28…` | vtable `EventVehicleDamageCollision.cpp` (dtor defaulted) | `V` |
| `_ZN17CVehicleRecording10bUseCarAIE` → `9…` | `CVehicleRecording::bUseCarAI` (CarAI.cpp) | `B` |
| `_ZN8CVehicle25bDisableRemoteDetonationE` → `24…` | `CVehicle::bDisableRemoteDetonation` `Vehicle.cpp:248` | `B` |
| `_ZN8CVehicle34bDisableRemoteDetonationOnContactE` → `33…` | `CVehicle::bDisableRemoteDetonationOnContact` `Vehicle.cpp:249` | `B` |

### `source/game/Core/FileLoader.cpp` (6; komentar baris 129 ikut diperbaiki)

| Salah → Benar | Definisi asli / ledger | nm arsip |
|---|---|---|
| `_ZN9CPlantMgr31SetPlantFriendlyFlagInAtomicMIEP16CAtomicModelInfo` → `30…` | `CPlantMgr::SetPlantFriendlyFlagInAtomicMI` `PlantMgr.cpp:609`, ledger reversed 0x390D00 | `T` |
| `_ZN9CIplStore24GetNewIplEntityIndexArrayEi` → `25…` | `CIplStore::GetNewIplEntityIndexArray` `IplStore.cpp:1008`, verified 0x33D304 | `T` |
| `_ZN9CIplStore21GetIplEntityIndexArrayEi` → `22…` | `CIplStore::GetIplEntityIndexArray` `IplStore.cpp:598`, verified 0x33C024 | `T` |
| `_ZN12CAnimManager27ms_numAnimAssocDefinitionsE` → `26…` | `CAnimManager::ms_numAnimAssocDefinitions` `AnimManager.cpp:161` | `B` |
| `_ZN24CAEPedSpeechAudioEntity15GetAudioPedTypeEPc` → `23…` | `CAEPedSpeechAudioEntity::GetAudioPedType` `AEPedSpeechAudioEntity.cpp:1039`, verified 0x477C10 | `T` |
| `_ZN24CAEPedSpeechAudioEntity8GetVoiceEPcs` → `23…` | `CAEPedSpeechAudioEntity::GetVoice`, reversed 0x477CB8 | `T` |

### `source/game/Core/Stats.cpp` (5)

| Salah → Benar | Definisi asli / ledger | nm arsip |
|---|---|---|
| `_ZN11CTagManager13ms_numTaggedE` → `12…` | `CTagManager::ms_numTagged` `TagManager.cpp:49` | `B` |
| `_ZN11CTagManager11ms_numTagsE` → `10…` | `CTagManager::ms_numTags` `TagManager.cpp:48` | `B` |
| `_Z12GxtCharStrcpyPtPKt` → `_Z13…` | `GxtCharStrcpy` `FontFree.cpp:224`, verified 0x6CBF58 | `T` |
| `_Z14GxtCharToAsciiPtt` → `_Z14GxtCharToAsciiPth` (+ helper `uint16`→`uint8`) | `GxtCharToAscii(GxtChar*, uint8)`, reversed 0x66D420 | `T` |
| `_ZN5CFont26FilterOutTokensFromStringEPt` → `25…` | `CFont::FilterOutTokensFromString` `Font.cpp:525`, verified 0x6CEF10 | `T` |

Status ledger di atas adalah status fungsi tujuan yang sudah ada,
bukan verified baru dari tugas ini.

## Weak stub: disesuaikan

Bersimbol salah, dihapus (18 baris `collision_stubs.cpp` +
7 `test_automobile.cpp` stub_84/117/175/233/291/297/356 +
1 `test_bike.cpp` vtable_stub_5). Grep sesudahnya: simbol salah
hanya tersisa di komentar header di luar cakupan 3 file
(`MonsterTruck.h:35`, `EventVehicleDamageCollision.h:43`,
`TextFree.h:33` — tidak disentuh, sesuai batas tugas).

Stub fungsional test, di-rename ke simbol benar (semantik fake
dipertahankan; test mengassert nilai stub):

- `tests/test_stats.cpp` (5): `stubNumTagged`/`stubNumTags` storage,
  `stubGxtCpy`, `stubToAscii` (+ `uint16`→`uint8`), `stubFilter`.
- `tests/test_file_loader.cpp` (3 label): `GetAudioPedTypeStub`,
  `GetVoiceStub`, alias `.set` `ms_numAnimAssocDefinitions`.

Bersimbol benar tapi menutupi definisi asli di
`tests/collision_stubs.cpp`:

- Dihapus (5): `stub_stream_data_72` (CWanted30),
  `stub_pop_data_3` (AnimManager26), `stub_bike_5` (bUseCarAI9),
  `stub_wa_missioncleanup__27/28` (CVehicle24/33). Sesudahnya
  `test_automobile` mengikat definisi asli `B`/`D`/`V` (TERAMATI nm
  pada run pertama; lihat batas soal link belakangan).
- Dipertahankan/ditambah (3): `stub_restore_bg_fontfree_4`
  (GxtCharStrcpy13) dan `stub_restore_bq_textfree_0`
  (GxtCharToAsciiPth) sempat dihapus lalu dipulihkan, dan weak
  `stub_stats_16` (CFont25 FilterOutTokens) ditambah menggantikan
  stub data Font26 yang salah. Alasan TERAMATI: tanpa ketiganya,
  fixture yang menarik `Stats.cpp` (test_bike) segfault sebelum
  main (exit 139, tanpa output) atau gagal link karena rantai TU
  Font/Text menarik TheScripts → undefined
  `CFileMgr::CloseFile(void*)` (label kelas B lain, di luar tugas
  ini). `test_stats` menimpa ketiganya secara fungsional (kuat);
  definisi asli `T` terbukti di arsip dan di `test_file_loader`
  untuk simbol FileLoader. INFERENSI: sesudah label CloseFile/
  Rw* kelas B lain beres, ketiga weak ini bisa dihapus seperti
  pola fix Automobile sebelumnya — BELUM TERBUKTI, perlu uji suite.

## Verifikasi (TERAMATI)

Baseline sebelum perubahan: test_automobile/test_bike/
test_file_loader/test_stats hijau exit 0.

```sh
cmake --build build-host --target test_automobile test_bike \
  test_file_loader test_stats test_foundation -j4   # Built, exit 0
./build-host/test_automobile   # all checks passed, exit 0 (run pertama)
./build-host/test_bike         # all checks passed, exit 0
./build-host/test_file_loader  # all tests passed, exit 0
./build-host/test_stats        # all checks passed, exit 0
./build-host/test_foundation   # all foundation tests passed, exit 0
# terkait lain, semua exit 0: test_world test_object
# test_player_info test_ped test_cheat test_car_ai test_quad_bike
# test_heli test_script7_free test_mission_cleanup test_streaming
# test_menu_manager test_stats_screen
nm build-host/libgtarev.a      # 18/18 simbol benar terdefinisi T/B/D/V
nm build-host/test_stats       # Gxt/Font T (stub fungsional), TagManager B
nm build-host/test_file_loader # Plant/Ipl/AEPed T, AnimManager D (alias stub)
aarch64-linux-android26-clang++ (NDK 26.2.11394342) -O2 -std=gnu++17 \
  -Isource -c Automobile.cpp FileLoader.cpp Stats.cpp  # 3/3 exit 0
llvm-nm -u *.arm64.o           # 18 referensi = mangling benar, 0 salah
```

## Batas / sisa untuk integrator

- Suite penuh TIDAK dijalankan (tree bersama worker paralel;
  `collision_stubs.cpp` berubah di bawah kaki). Integrator perlu
  `cmake --build build-host && ctest --test-dir build-host`
  sesudah semua worker batch10 mendarat.
- `test_script6_free`/`test_script12_free` gagal link saat dicek
  (undefined `CFileMgr::CloseFile(void*)` dari TheScripts +
  `RwTextureDestroy` dari Radar) dan belakangan `test_automobile`
  juga gagal link (undefined `RwTextureDestroy`/`RwRenderStateSet`
  dari Radar.cpp). TERAMATI dari diff: stub weak `stub_thescr_62`/
  `stub_wl_23`/`stub_wl_22` dihapus worker paralel lain, sedangkan
  Radar.cpp/TheScripts.cpp masih mereferensi simbol polos/salah
  itu. Bukan akibat 18 simbol tugas ini (test_automobile hijau
  sebelum hapusan itu masuk build); resolusinya milik worker
  WaterLevel/TheScripts atau integrator.
- Perilaku runtime jalur-jalur ini (moving-collision offset,
  blow-up heli, vehicle damage vtable, remote detonation, IPL
  index array, ped speech voice, statistik tag/GXT) belum teruji
  di perangkat; hijau host ≠ verified.
- File berubah oleh tugas ini: `source/game/Vehicles/Automobile.cpp`,
  `source/game/Core/FileLoader.cpp`, `source/game/Core/Stats.cpp`,
  `tests/test_automobile.cpp`, `tests/test_bike.cpp` (1 baris),
  `tests/test_file_loader.cpp`, `tests/test_stats.cpp`,
  `tests/collision_stubs.cpp` (18 hapus salah + 5 hapus shadow +
  1 tambah weak Font25; file ini juga diubah worker lain),
  laporan ini. Tidak ada commit/push.
