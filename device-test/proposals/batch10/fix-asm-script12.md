# Fix label asm Script12Free — 19 label kelas B

HEAD `775114c`, 2026-12-19. Host saja, ADB offline, tidak ada
commit/push. Hijau host BUKAN verified; verified tidak naik.
Sumber: `asm-label-audit.md` bagian `Script12Free.cpp` (19 deklarasi).
Kelas C di file ini: tidak ada (TERAMATI dari audit; ketiga label
kelas C ada di file Task/Bike). Ke-19-nya kelas B length-prefix
murni — ganti label saja cukup, signature helper tidak berubah.

## Perubahan

### `source/game/Core/Script12Free.cpp` (19 label, baris audit)

| Baris | Salah | Benar |
|---|---|---|
| 273 | `_ZN6CPools12ms_pPedPoolE` | `_ZN6CPools11ms_pPedPoolE` |
| 274 | `_ZN6CPools16ms_pVehiclePoolE` | `_ZN6CPools15ms_pVehiclePoolE` |
| 275 | `_ZN6CPools15ms_pObjectPoolE` | `_ZN6CPools14ms_pObjectPoolE` |
| 286 | `_ZN9CGangWars33bCanTriggerGangWarWhenOnAMissionE` | `_ZN9CGangWars32bCanTriggerGangWarWhenOnAMissionE` |
| 291 | `_ZN9CGangWars30TerritoryUnderControlPercentageE` | `_ZN9CGangWars31TerritoryUnderControlPercentageE` |
| 296 | `_ZN10CGameLogic24bPenaltyForDeathAppliesE` | `_ZN10CGameLogic23bPenaltyForDeathAppliesE` |
| 298 | `_ZN10CGameLogic25bPenaltyForArrestAppliesE` | `_ZN10CGameLogic24bPenaltyForArrestAppliesE` |
| 300 | `_ZN8CRestart24ExtraHospitalRestartCoorsE` | `_ZN8CRestart25ExtraHospitalRestartCoorsE` |
| 302 | `_ZN8CRestart26ExtraHospitalRestartHeadingE` | `_ZN8CRestart27ExtraHospitalRestartHeadingE` |
| 304 | `_ZN8CRestart25ExtraHospitalRestartRadiusE` | `_ZN8CRestart26ExtraHospitalRestartRadiusE` |
| 306 | `_ZN8CRestart29ExtraPoliceStationRestartCoorsE` | `_ZN8CRestart30ExtraPoliceStationRestartCoorsE` |
| 308 | `_ZN8CRestart31ExtraPoliceStationRestartHeadingE` | `_ZN8CRestart32ExtraPoliceStationRestartHeadingE` |
| 310 | `_ZN8CRestart30ExtraPoliceStationRestartRadiusE` | `_ZN8CRestart31ExtraPoliceStationRestartRadiusE` |
| 312 | `_ZN9CPopCycle17m_nCurrentZoneTypeE` | `_ZN9CPopCycle18m_nCurrentZoneTypeE` |
| 314 | `_ZN12CCutsceneMgr16ms_cutsceneOffsetE` | `_ZN12CCutsceneMgr17ms_cutsceneOffsetE` |
| 328 | `_ZN11CTheScripts13MissionCleanUpE` | `_ZN11CTheScripts14MissionCleanUpE` |
| 1313 | `_ZN6CTimer25m_snTimeInMillisecondsE` | `_ZN6CTimer22m_snTimeInMillisecondsE` |
| 1325 | `_ZN11CTheScripts34NumberOfIntroRectanglesThisFrameE` | `_ZN11CTheScripts32NumberOfIntroRectanglesThisFrameE` |
| 2080 | `_ZN15CClumpModelInfo20SetAtomicRendererCBEP8RpAtomicPv` | `_ZN15CClumpModelInfo19SetAtomicRendererCBEP8RpAtomicPv` |

18 simbol data terdefinisi di source (arsip `libgtarev.a`, audit);
`SetAtomicRendererCB` di ledger reversed 0x45BC88.

### Stub test terkait

- `tests/test_script12_free.cpp`: storage kuat berlabel salah
  dihapus (13 data: `g_data9/10/46/64–69/72/74`, `g_missionCleanUp`,
  `g_canTriggerGangWar`) + stub kuat `stubSetAtomicCB` dihapus —
  simbol benar kini resolve ke definisi asli. Lima variabel yang
  dipakai test (`g_pedPoolPtr`, `g_objectPoolPtr`,
  `g_vehiclePoolPtr`, `g_timerMs`, `g_numIntroRectangles`) menjadi
  `extern` berlabel benar, jadi setup/assert test menulis storage
  asli yang sama dengan yang dibaca Script12Free. Rename storage
  kuat begitu saja akan multiple-definition melawan definisi asli
  (TERAMATI: ke-19 simbol benar sudah `B/D/T` kuat di binary test
  lama; link memakai `--allow-multiple-definition` sehingga
  duplikat lama tertutup).
- `tests/collision_stubs.cpp`: 18 pasangan weak stub
  `stub_wbn_script12free__{0,1,4,10–24}` berlabel salah dihapus
  (36 baris; pola sama dengan fix Automobile `be1fed3`). Label
  ke-19 (Territory) tidak punya weak stub batch script12free di
  file ini. Catatan: diff `collision_stubs.cpp` keseluruhan lebih
  besar karena worker paralel file lain juga mengedit file yang
  sama saat tugas ini jalan — bagian saya hanya 18 pasangan itu.

## Verifikasi (TERAMATI)

Worker paralel sedang membangun di `build-host` yang sama, jadi
verifikasi diisolasi di `/tmp/script12fix/` agar tidak tabrakan:
compile TU dengan flag CMake host (`-O3 -DNDEBUG -std=gnu++17
-Wall -Wno-invalid-offsetof -Isource`), salin `libgtarev.a`,
ganti member `Script12Free.cpp.o`, link test dengan flag link
CMake yang sama.

- Compile host `Script12Free.cpp` + `test_script12_free.cpp` +
  `collision_stubs.cpp`: OK (warning lama saja, mis. anchor
  `wave_br_script12free_anchor`).
- Compile arm64 `Script12Free.cpp` (NDK 26.2
  `aarch64-linux-android26-clang++`): OK.
- Link + run: `all script12 free tests passed`, exit 0.
  Catatan jujur: link isolasi pertama gagal undefined
  `CFileMgr::CloseFile(void*)`, `RwTextureDestroy`,
  `RwRenderStateSet` — bukan simbol Script12; itu sisa perubahan
  worker paralel (weak stub-nya sudah dihapus dari
  `collision_stubs.cpp` sementara TU arsip lain masih mereferensi
  label lama). Untuk run isolasi ditambah 3 weak stub sementara
  di `/tmp` saja (tidak masuk repo). Integrator perlu memastikan
  konsistensi akhir sesudah semua worker selesai.
- `nm` TU Script12Free (host + arm64): ke-19 simbol benar `U`,
  ke-19 simbol salah tidak ada.
- `nm` binary test: ke-19 simbol benar terdefinisi kuat —
  16 `B`, 2 `D` (`bPenaltyForDeath/ArrestApplies`), 1 `T`
  (`SetAtomicRendererCB`). Simbol salah tidak ada kecuali satu
  residu di luar scope di bawah.

## Residu di luar scope (untuk integrator)

Label salah Territory `_ZN9CGangWars30TerritoryUnderControlPercentageE`
masih ada di `tests/test_stats.cpp:33` (storage kuat
`stubTerritory`) dan `tests/collision_stubs.cpp:1140` (weak
`stub_stats_data_20`, batch Stats) — TERAMATI grep sesudah fix;
di binary test ia muncul sebagai `V` tak terpakai. Tidak disentuh
karena scope tugas ini Script12Free + stub terkaitnya; worker
Stats/integrator yang membersihkan. Sesudah itu simbol salah
terakhir hilang dari link.
