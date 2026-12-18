# Fix kelas F slice 3 — natural-mangling di luar TheScripts/Radar/Vehicle/Bike/Bmx/Heli/CarCtrl

HEAD awal `ee7381b`, 2026-12-19. Host saja, ADB offline, tidak ada
commit/push. Hijau host BUKAN verified; pekerjaan ini tidak
menaikkan verified. Klaim dilabeli TERAMATI / INFERENSI /
BELUM TERBUKTI.

Cakupan: 22 simbol kelas F dari lampiran `asm-label-audit2.md`
yang TU undefined-nya bukan TheScripts/Radar/Vehicle/Bike/Bmx/
Heli/CarCtrl. Semua 22 diperbaiki; 0 ditinggal. Pembanding:
ledger `functions-arm64.csv` + definisi di arsip host (TERAMATI
per simbol di bawah).

## Tabel fix (simbol salah → benar, alamat ledger)

| TU | Salah | Benar (ledger) | Perbaikan deklarasi |
|---|---|---|---|
| L07Jpeg | `_Z13RwRGBAToPixelP5CRGBAi` | `_Z13RwRGBAToPixelP6RwRGBAi` 0x271F94 verified | param `CRGBA*`→`RwRGBA*` (fwd decl), call cast `reinterpret_cast<RwRGBA*>(&rgba)` ×2 |
| L39AndFileThread | `_Z17NVThreadSpawnProcPv` | `_ZL17NVThreadSpawnProcPv` 0x332040 reversed (static) | asm label `_ZL…` di header, sama seperti L28NvEventQuat.h yang sudah begitu |
| FileLoader | `_Z26RwTexDictionaryStreamWriteP15RwTexDictionaryP8RwStream` | `…PK15RwTexDictionary…` 0x26C988 verified | tambah `const` |
| FileLoader | `_Z29RwTexDictionaryForAllTexturesP15RwTexDictionaryPFP9RwTextureS2_PvES3_` | `…PK15RwTexDictionaryPFP9RwTextureS3_PvES4_` 0x273DCC verified | tambah `const` |
| World | `_ZN13CPedModelInfo25AnimatePedColModelSkinnedEPvS0_` | `…EP7RpClump` 0x45D8D0 reversed | static 2×`void*` → method `CColModel* AnimatePedColModelSkinned(RpClump*)`; call via `reinterpret_cast<CPedModelInfo*>(ModelInfo(e))->…` |
| World | `_ZN17CEventGlobalGroup16AddEventsToGroupEPv` | `…EP9CPedGroup` 0x4411CC verified | `void*`→`CPedGroup*` (fwd decl), call cast dari `ms_groups + i*0x4A0` |
| Entity | `_ZN18CCustomRoadsignMgr20CreateRoadsignAtomicEffiPcS0_S0_S0_it` | `…_ih` 0x6C9B48 reversed | param terakhir `uint16`→`uint8` (palette; nilai dari `Roadsign_GetPaletteIDFromFlags` terpotong ke byte, INFERENSI aman: palette id kecil) |
| World | `_ZN18CEventKnockOffBikeC1EP8CVehicle7CVectorS2_ff11eWeaponTypeffPvbb` | `…RK7CVectorS4_ff11eWeaponTypeaiP4CPedbb` 0x448640 verified | signature penuh disamakan header kanonis `EventKnockOffBike.h`: `const CVector&`×2, `int8 dirn, int32 downTime, CPed* draggingPed`; call site `0.0f, 0.0f, nullptr` → `int8(0), 0, nullptr` (nilai sama) |
| Entity | `_ZN18CMotionBlurStreaks14RegisterStreakEmhhhh7CVectorS0_` | `…Eyhhhh…` 0x6E4978 verified | `uint64` (`m`)→`unsigned long long` (`y`) |
| AEPedSpeechAudioEntity | `_ZN19CPedGroupMembership9GetMemberEi` | `_ZNK19CPedGroupMembership9GetMemberEi` 0x5AB910 verified | tambah `const` |
| CarAI | `_ZN19CTaskSimpleCarDriveC1EP8CVehiclePvb` | `…P28CTaskUtilityLineUpPedWithCarb` 0x6049F4 verified | `void*`→`CTaskUtilityLineUpPedWithCar*` (fwd decl); call `nullptr` tetap |
| CarAI | `_ZN4CPed17AttachPedToEntityEP7CEntity7CVectortfi` | `…tf11eWeaponType` 0x59E630 reversed | `int32`→`eWeaponType` (fwd enum baru di CarAI.cpp), call cast 22 |
| CarAI | `_ZN4CPed17GiveDelayedWeaponEij` | `…E11eWeaponTypej` 0x59B62C reversed | `int32`→`eWeaponType`, call cast 25 ×2 |
| Population | `_ZN4CPeddlEPvm` | `_ZN4CPeddlEPv` 0x59571C verified | sized delete → unsized (lihat catatan) |
| WidgetMissionTimers (via Widget.h) | `_ZN5CRGBAC1Ev` | tidak ada simbol di binary; hanya `_ZN5CRGBAC1Ehhhh` 0x6C5998 verified | `CRGBA();` external → `CRGBA() = default;` (inlined kosong di asli, TERAMATI dari RGBA.h/Font.h/Sprite2d.h) |
| Population | `_ZN5CTaskdlEPvm` | `_ZN5CTaskdlEPv` 0x5D7498 verified | sized → unsized |
| World | `_ZN6CGlass25WindowRespondsToExplosionEP7CEntityRK7CVector` | `…EP7CEntity7CVector` 0x6D1970 reversed | `const CVector&`→`CVector` by value (ABI beda nyata: pointer vs composite; call site sudah lvalue `pos`) |
| Population | `_ZN7CObjectdlEPvm` | `_ZN7CObjectdlEPv` 0x53C078 reversed | sized → unsized |
| World | `_ZN7CWanted16RemovePursuitCopEP4CPed` | `…EP7CCopPed` 0x506A80 verified | `CPed*`→`CCopPed*` (fwd decl), call cast |
| Entity | `_ZN8CCoronas14RegisterCoronaEmP7CEntityhhhhRK7CVectorffP9RwTexturehhhhfbfbfbb` | `…Ey…` 0x6C71D0 verified | `uint64`→`unsigned long long` |
| Automobile | `_ZN8CShadows21StoreShadowForVehicleEP8CVehiclei` | `…EP8CVehicle12VEH_SHD_TYPE` 0x6DDE2C reversed | `int32`→`VEH_SHD_TYPE` (fwd enum di Automobile.h), call cast 0 |
| Population | `_ZN8CVehicledlEPvm` | `_ZN8CVehicledlEPv` 0x6A579C verified | sized → unsized |

Catatan per kasus:

- **Sized operator delete ×4 (Population)**: deklarasi stand-in
  eksplisit `operator delete(void*, std::size_t)`; tidak ada
  delete-expression di TU — referensi datang dari deleting
  destructor kelas turunan stand-in. Binary hanya punya unsized
  `dlEPv` (+ `dlEPvi` untuk CPed/CVehicle). Deklarasi diubah ke
  unsized; `nm` Population.o kini `U dlEPv` ×4, 0 `dlEPvm`
  (TERAMATI).
- **CRGBA()**: akar di `Widget.h` bersama, bukan di
  WidgetMissionTimers.cpp (array `CRGBA labelColour[5]` pemicu).
  `= default` menyamakan Font.h/Sprite2d.h ("inlined empty, no
  symbol"). Konsekuensi: 61 file test widget yang mendefinisikan
  `CRGBA::CRGBA()` sendiri dihapus definisinya (sekarang
  redefinition); 3 file dengan CRGBA sendiri
  (adjustable_hud/menu_manager/touch_interface) tidak disentuh.
  `m_Color` CWidget diinisialisasi eksplisit (255,255,255,0)
  jadi tidak bergantung ctor default (TERAMATI Widget.cpp:83).
- **World AnimatePedColModelSkinned**: caller lama membaca
  `Field<CColModel*>(return, 0x30)` — itu `m_pColData` dari
  CColModel hasil return, bukan CColModel. Diperbaiki jadi
  `colModel = …->AnimatePedColModelSkinned(…)` langsung
  (INFERENSI dari return type kanonis + caller Weapon.cpp yang
  memakai return sebagai `hitCol` langsung). Ini perubahan
  semantik di luar mangling, ditandai untuk integrator.
- **NVThreadSpawnProc**: definisi asli `static` di L30NvMisc.cpp
  ter-emit `t` lokal; referensi `_ZL…` dari TU lain (L28 sudah
  begitu, sekarang L39 juga) tidak terikat ke definisi lokal itu
  di arsip — sama seperti keadaan L28 sebelum tugas ini.
  Mangling kini benar; pengikatan lintas-TU tetap pekerjaan
  integrasi (BELUM TERBUKTI di link final).
- **KnockOffBike**: argumen `float c, float d` lama ternyata
  `int8 dirn, int32 downTime`; call site mengoper 0.0f/0.0f
  sehingga nilai 0/0 identik. ABI register berubah (FP→GP)
  sesuai asli.

## Stub/test disesuaikan

- `tests/collision_stubs.cpp` (weak): diganti label ke benar —
  `stub_fl_25` (StreamWrite PK), `stub_world_26` (RpClump),
  `stub_world_34` (CPedGroup), `stub_ent_38` (roadsign `ih`),
  `stub_carai__6` (Attach eWeaponType), `stub_pop_21`
  (CPed dlEPv), `stub_world_55` (Glass by-value),
  `stub_world_59` (CCopPed), `stub_ent_60` (Corona Ey).
  Dihapus karena label benar sudah ter-stub di file sama —
  `stub_fl_28`, `stub_world_36`, `stub_ent_40`, `stub_aeps_6`,
  `stub_carai__0`, `stub_carai__7`, `stub_pop_22/26/31`,
  `stub_auto_79`. Dihapus karena simbol tidak ada di asli —
  `stub_font_11` (`_ZN5CRGBAC1Ev`).
- Diganti label/signature di test spesifik: `test_entity.cpp`
  (streak Ey, corona Ey, roadsign uint8+`ih`),
  `test_world.cpp` (KnockOffBike signature penuh, Animate
  RpClump + return `nullptr`, AddEventsToGroup CPedGroup,
  Glass by-value, RemovePursuitCop CCopPed),
  `test_car_ai.cpp` (CarDrive/Attach/GiveDelayedWeapon),
  `test_automobile.cpp` (VEH_SHD_TYPE),
  `test_ae_ped_speech.cpp` (GetMember const),
  `test_lib_l07_jpeg.cpp` (stub `RwRGBA*`),
  `test_lib_l39_os_android.cpp` (stub asm `_ZL…`),
  `test_population.cpp` (4 stub delete sized→unsized, tetap
  `free`).
- 61 test widget: definisi `CRGBA::CRGBA()` dihapus (lihat di
  atas).

## Verifikasi (TERAMATI)

- Compile host (`c++ -std=gnu++17 -O1 -Isource`) 11 TU sumber
  terdampak: L07Jpeg, L39AndFileThread, FileLoader, Entity,
  AEPedSpeechAudioEntity, World, CarAI, Automobile, Population,
  WidgetMissionTimers, Widget — 11/11 OK. `nm -u` memuat 22
  mangling benar, 0 varian salah.
- Compile arm64 (`aarch64-linux-android26-clang++`, NDK
  26.2.11394342, `-O2 -std=gnu++17 -Isource`) 11 TU sama:
  11/11 OK; `llvm-nm -u` 0 `dlEPvm`/`CRGBAC1Ev`/
  `RegisterCoronaEm`/`RegisterStreakEm`/StoreShadow-`i`.
- Build host terpisah `/tmp/build-f3` (agar tidak tabrakan
  build-host worker slice lain; snapshot tree bersama termasuk
  edit slice 1/2 yang sedang jalan): `gtarev` + target test
  terkait exit 0. `nm libgtarev.a`: 0 undefined untuk 22 simbol
  salah.
- Test terkait hijau 11/11: test_lib_l07_jpeg,
  test_lib_l39_os_android, test_file_loader, test_entity,
  test_ae_ped_speech, test_world, test_car_ai, test_automobile,
  test_population, test_widget_mission_timers, test_widget.
- 61 test widget yang definisi CRGBA()-nya dihapus: build +
  jalan 61/61 hijau.
- Perilaku runtime di perangkat BELUM TERBUKTI (ADB offline).
  ctest penuh tidak dijalankan di slice ini (tree bersama
  sedang diubah slice 1/2; integrator yang menjalankan penuh).

## File berubah (slice 3)

12 file sumber/header: `L07Jpeg.cpp`, `L39AndFileThread.h`,
`FileLoader.cpp`, `Entity.cpp`, `World.cpp`,
`AEPedSpeechAudioEntity.cpp`, `CarAI.cpp`, `Automobile.cpp`,
`Automobile.h`, `Population.cpp`, `Widget.h` (+
WidgetMissionTimers.cpp tidak diubah, fix di header).
Test: `collision_stubs.cpp`, 8 test spesifik di atas, 61 test
widget. Total 81 file, +122/−236 (TERAMATI `git diff --stat`
subset slice 3).

## Angka sisa

- Kelas F slice 3: **22/22 diperbaiki, 0 tersisa**.
- Di luar cakupan slice ini: simbol TU TheScripts/Radar/
  Vehicle/Bike/Bmx/Heli/CarCtrl (slice 1/2), pengikatan
  `_ZL17NVThreadSpawnProcPv` lintas TU, dedupe CRGBA antar
  header HUD (AdjustableHUD/MenuManager/TouchInterface masih
  deklarasi external sendiri).
