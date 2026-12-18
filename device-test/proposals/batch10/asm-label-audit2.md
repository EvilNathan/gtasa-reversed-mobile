# Audit label asm putaran 2 + fix varian natural-mangling sisa

HEAD awal `1f041e6`, 2026-12-19. Host saja, ADB offline, tidak ada
commit/push. Hijau host BUKAN verified; pekerjaan ini tidak
menaikkan verified. Klaim dilabeli TERAMATI / INFERENSI /
BELUM TERBUKTI.

## Ringkasan (TERAMATI)

Sapuan ulang `source/**/*.cpp` (1.323 file) sesudah fix 77+3,
metode sama dengan `asm-label-audit.md` (strip komentar, regex
`asm("...")`/`__asm__` + invokasi `EXT`/`EXTV`/`EXTA`), pembanding
ledger `functions-arm64.csv` ∪ simbol terdefinisi
`build-host/libgtarev.a` (arsip dibangun ulang penuh di tugas ini;
arsip android basi pra-fix, tidak dipakai):

| Kategori | Label unik |
|---|---:|
| Deklarasi berlabel total | 15.338 |
| Label unik | 5.189 |
| Match ledger | 3.466 |
| Terdefinisi di source (arsip host) | 1.699 |
| **Tidak match** | **24** |

24 tidak-match = persis sisa yang sudah dikenal, **0 kelas B/C
label-asm baru**:

- **Kelas D: 10** — sama persis daftar audit 1 (`Cam.cpp` 5×
  `_ZL…` anonymous-namespace + 5× static lokal `_ZZ…`), definisi
  tekstual tidak ter-emit, 0 referensi undefined. Bukan mismatch.
- **Kelas E: 14** (audit 1: 15) — 5 vtable
  (`_ZTV10SaveScreen`, `_ZTV12DeleteScreen`,
  `_ZTV15CVehicleScanner`, `_ZTV11CPedScanner`,
  `_ZTV23CAEPedWeaponAudioEntity`), 3 global Camera
  (`AvoidTheWallsFraction`, `AvoidTheWallsFractionSpeed`,
  `DrunkRotation`), `GetCloudUploadResult`, `GetRockstarID`,
  `SigningOutfromApp`, `_Z15EnterSocialCLubv` (tetap BELUM
  TERBUKTI, perlu cek binary asli), `rand` (libc),
  `_ZN24CTaskComplexGangFollower25ms_fDistFromLeaderCanStopE`
  (deklarasi mati). Selisih 1 dari audit 1:
  `_ZTV14CObjectScanner` kini terdefinisi weak (`w`) di arsip
  host, jadi keluar dari daftar tidak-match; pola weak-nya
  memang disengaja.

## Tiga varian yang ditugaskan

Ketiganya **bukan label asm** — mangling natural dari deklarasi
tanpa label asm, sehingga tidak tertangkap sapuan label audit 1;
tertangkap lewat `nm -u` arsip (TERAMATI):

1. `_Z16RwRenderStateSetiPv` (4 U: Automobile/Boat/Heli/
   TheScripts) — **salah**, benar
   `_Z16RwRenderStateSet13RwRenderStatePv` (ledger verified
   0x27D668). Sumber: deklarasi `int32` di `Automobile.h`
   (diwarisi Boat/Heli) + deklarasi lokal `TheScripts.cpp`.
   **Diperbaiki**: label asm benar ditambahkan di kedua tempat.
2. `_ZN8CFileMgr9CloseFileEm` (2 U: AudioEngine/L07Jpeg) —
   **salah**, benar `_ZN8CFileMgr9CloseFileEy` (ledger reversed
   0x4D2F4C). Akar: `uint64 = std::uint64_t` = `unsigned long`
   (`m`) di LP64, mangling asli `unsigned long long` (`y`).
   **Diperbaiki**: label asm pada deklarasi lokal `CFileMgr`
   di `AudioEngine.cpp` dan `L07Jpeg.h`.
3. `_Z9CloseFiley` (1 U di FxManager) — **bukan varian salah**:
   label benar, ledger reversed 0x440744, terdefinisi `T` di
   `FxUtilsFree.cpp`, referensi FxManager terikat ke definisi
   itu (TERAMATI `nm`). Catatan "varian salah" di
   `fix-asm-link.md` keliru untuk simbol ini. Tidak diubah;
   stub `CloseFileStub` berlabel sama di `test_fx_manager.cpp`
   adalah test double terkontrol, dipertahankan.

## Varian sekelas yang ikut diperbaiki (akar sama, TU sama)

Ditemukan dari sapuan `nm -u` yang sama; membiarkannya berarti
fix setengah di deklarasi yang sama:

| Varian salah | Benar | Tempat |
|---|---|---|
| `_Z16RwRenderStateGetiPv` | `_Z16RwRenderStateGet13RwRenderStatePv` (0x27D6B8) | `Automobile.h` |
| `_Z17RwMatrixTranslateP11RwMatrixTagPK5RwV3di` | `…PK5RwV3d15RwOpCombineType` (0x27EC8C) | `Automobile.h` |
| `_ZN8CFileMgr9ReadBytesEmPci` | `…EyPci` (0x4D2C8C) | `AudioEngine.cpp` |
| `_ZN8CFileMgr8Read_oldEmPci` | `…EyPci` (0x4D2C64) | `L07Jpeg.h` |
| `_ZN8CFileMgr5WriteEmPci` | `…EyPci` (0x4D2CB4) | `L07Jpeg.h` |
| `_ZN8CFileMgr4SeekEmli` | `…Eyii` (0x4D2CDC; `long`→`int` di register sama, ABI aman) | `L07Jpeg.h` |
| `_ZTV24CTaskComplexLeaveAnyCar` | `_ZTV23CTaskComplexLeaveAnyCar` (V di arsip) | identifier extern `TheScripts.cpp` |
| `_ZTV27CEventAcquaintancePedHate` | `_ZTV25CEventAcquaintancePedHate` (V di arsip) | identifier extern `Population.cpp` + komentar basi `EventAcquaintancePedHate.h` |

Total diperbaiki: **10 simbol varian** (2 dari tugas + 8
sekelas), 6 file source.

## Stub/test disesuaikan

- `tests/collision_stubs.cpp`: weak stub varian salah yang
  label benarnya sudah ter-stub di file yang sama dihapus
  (`stub_auto_1` Set-iPv, `stub_auto_2` Translate-i,
  `stub_aeeng_120/121` CloseFile/ReadBytes-Em); `stub_auto_0`
  diganti label ke Get-benar. Dua weak stub vtable berlabel
  salah (`_ZTV24…`, `_ZTV27…`) **dihapus, bukan diganti label**:
  percobaan ganti label membuat storage weak nol men-shadow
  vtable asli `V` di arsip dan `test_event_acquaintance_ped_hate`
  + `test_task_complex_leave_any_car` segfault (TERAMATI);
  sesudah dihapus keduanya hijau.
- Diganti label ke mangling benar (perilaku perekam/weak
  dipertahankan): `test_automobile.cpp` (Get/Set/Translate),
  `test_heli.cpp` + `test_boat.cpp` (perekam RenderStateSet),
  `test_population.cpp` (vtable Hate 27→25).
- Dihapus karena label benarnya sudah ada di file yang sama:
  `test_bike.cpp` `vtable_stub_3/4`.
- Definisi natural yang kini harus berlabel agar terikat:
  `test_the_scripts.cpp` (`RwRenderStateSet` + array
  `_ZTV23CTaskComplexLeaveAnyCar`), `test_audio_engine.cpp`
  (deklarasi `CFileMgr::ReadBytes/CloseFile` — tanpa ini
  `test_audio_engine` gagal karena definisi asli CFileMgr
  ter-pull menggantikan fake test, TERAMATI lalu hijau).

## Kelas F — kandidat natural-mangling lain (75, TIDAK diperbaiki)

Sapuan `nm -u` arsip host: 474 simbol undefined tidak ada di
ledger/definisi. Dari itu **75** punya kandidat nama-demangled
sama dengan signature beda di ledger/definisi (pola sama dengan
varian di atas: deklarasi stand-in disederhanakan `void*`/enum→
`int`/`uint64`→`m`/const hilang). Ini di luar cakupan label asm
dan **tidak** diganti label mekanis di tugas ini: sebagian
berbeda jumlah argumen atau by-value vs pointer (mis.
`CTaskComplexSequence::AddTask(void*)` vs `(int, CTask*)`,
`FxSystem_c::SetVelAdd(CVector)` vs `(RwV3d*)`,
`CWeapon::FireInstantHit` 3 vs 7 argumen), sebagian mungkin
overload sah yang memang tidak di ledger (sized
`operator delete`, `CRGBA()`), jadi per simbol perlu audit ABI
tersendiri (BELUM TERBUKTI satu per satu). Daftar lengkap
(simbol + TU undefined) di lampiran bawah untuk batch
berikutnya. Konsentrasi: TheScripts, Vehicle, CarCtrl, Radar,
World.

## Verifikasi (TERAMATI)

- Build host penuh `cmake --build build-host -j4`: exit 0.
- ctest penuh: **1313/1313 passed** (sesudah perbaikan stub
  vtable di atas; sebelumnya 1311/1313 dengan 2 segfault yang
  dijelaskan).
- Compile arm64 (`aarch64-linux-android26-clang++`, NDK
  26.2.11394342, `-O2 -std=gnu++17 -Isource`) 7 TU berubah/
  terdampak: Automobile, Boat, Heli, TheScripts, Population,
  AudioEngine, L07Jpeg — 7/7 OK; `llvm-nm -u` memuat mangling
  benar (Set/Get `13RwRenderStatePv`, Translate
  `15RwOpCombineType`, CFileMgr `Ey…`/`SeekEyii`), 0 varian
  salah.
- `nm build-host/libgtarev.a`: 0 undefined untuk 10 varian
  salah; definisi benar `T _Z16RwRenderStateSet13RwRenderStatePv`,
  `T _ZN8CFileMgr9CloseFileEy`, `T _Z9CloseFiley`,
  `V _ZTV23CTaskComplexLeaveAnyCar`,
  `V _ZTV25CEventAcquaintancePedHate`.
- Sapuan ulang label sesudah fix: 15.338 deklarasi, 5.189
  unik, tidak-match tetap 24 (D10 + E14), 0 B/C baru.
- Perilaku runtime di perangkat BELUM TERBUKTI (ADB offline).

## Angka sisa

- Label asm tidak-match: **24** (D 10 bukan mismatch, E 14
  definisi belum ada; B/C = **0**).
- Varian natural-mangling tertugas: **0 tersisa** (2 diperbaiki,
  1 terbukti benar), +8 sekelas diperbaiki.
- Kelas F kandidat natural-mangling: **75** simbol undefined
  (daftar lampiran), belum diaudit ABI per simbol.
- Undefined arsip host di luar ledger/definisi: 474 (termasuk
  75 kelas F + E + import/unreversed lain).

## Lampiran kelas F (75)

- `_Z11Multiply3x3P7CVectorPKvPKS_` ['TheScripts.cpp.o']
- `_Z13RwRGBAToPixelP5CRGBAi` ['L07Jpeg.cpp.o']
- `_Z14RwMatrixUpdatePv` ['Vehicle.cpp.o']
- `_Z17NVThreadSpawnProcPv` ['L39AndFileThread.cpp.o']
- `_Z23RwIm2DRenderLine_BUGFIXPviii` ['TheScripts.cpp.o']
- `_Z26RwTexDictionaryStreamWriteP15RwTexDictionaryP8RwStream` ['FileLoader.cpp.o']
- `_Z29RwTexDictionaryForAllTexturesP15RwTexDictionaryPFP9RwTextureS2_PvES3_` ['FileLoader.cpp.o']
- `_Z30RpAnimBlendClumpGetAssociationPvi` ['TheScripts.cpp.o']
- `_ZN10C3dMarkers14PlaceMarkerSetEjtRK7CVectorfhhhhtfi` ['TheScripts.cpp.o']
- `_ZN10C3dMarkers14PlaceMarkerSetEmtR7CVectorfhhhhtfs` ['Radar.cpp.o']
- `_ZN10C3dMarkers15PlaceMarkerConeEmR7CVectorfhhhhtfsh` ['Radar.cpp.o']
- `_ZN10CCollision16ProcessColModelsEPvS0_S0_S0_S0_S0_S0_b` ['TheScripts.cpp.o']
- `_ZN10CCollision17ProcessLineSphereEPKvS1_PvRf` ['CarCtrl.cpp.o']
- `_ZN10CCollision34IsStoredPolyStillValidVerticalLineERK7CVectorfPvS3_` ['CarCtrl.cpp.o']
- `_ZN10CPedGroups12GetPedsGroupEP4CPed` ['TheScripts.cpp.o']
- `_ZN10CPlayerPed8IsHiddenEv` ['Radar.cpp.o']
- `_ZN10FxSystem_c12SetConstTimeEbf` ['Vehicle.cpp.o']
- `_ZN10FxSystem_c9SetVelAddE7CVector` ['Vehicle.cpp.o']
- `_ZN11CEventGroup14GetEventOfTypeEi` ['TheScripts.cpp.o']
- `_ZN11CEventGroup3AddEPvb` ['TheScripts.cpp.o']
- `_ZN11CPopulation6AddPedEijRK7CVectorb` ['Vehicle.cpp.o']
- `_ZN11CRoadBlocks27GenerateRoadBlockPedsForCarEP8CVehicleii` ['CarCtrl.cpp.o']
- `_ZN12CCheckpoints11PlaceMarkerEjtP7CVectorS1_fhhhhtfi` ['TheScripts.cpp.o']
- `_ZN12CMenuManager10DrawWindowERK5CRectPci5CRGBAib` ['TheScripts.cpp.o']
- `_ZN12CMenuManager16DrawWindowedTextEfffPcS0_i` ['TheScripts.cpp.o']
- `_ZN13CPedModelInfo25AnimatePedColModelSkinnedEPvS0_` ['World.cpp.o']
- `_ZN16CSimpleTransform12UpdateMatrixEPv` ['TheScripts.cpp.o']
- `_ZN16CSimpleTransform14UpdateRwMatrixEPv` ['TheScripts.cpp.o']
- `_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiPvhfiih` ['Vehicle.cpp.o']
- `_ZN17CEventGlobalGroup16AddEventsToGroupEPv` ['World.cpp.o']
- `_ZN17CScriptsForBrains27StartNewStreamedScriptBrainEhP7CEntityi` ['TheScripts.cpp.o']
- `_ZN18CCustomCarPlateMgr18CreatePlateTextureEPca` ['Vehicle.cpp.o']
- `_ZN18CCustomRoadsignMgr20CreateRoadsignAtomicEffiPcS0_S0_S0_it` ['Entity.cpp.o']
- `_ZN18CEventKnockOffBikeC1EP8CVehicle7CVectorS2_ff11eWeaponTypeffPvbb` ['World.cpp.o']
- `_ZN18CMotionBlurStreaks14RegisterStreakEmhhhh7CVectorS0_` ['Entity.cpp.o']
- `_ZN18CTaskComplexWander22GetWanderTaskByPedTypeEP4CPed` ['TheScripts.cpp.o']
- `_ZN18CVisibilityPlugins13GetClumpAlphaEPv` ['CarCtrl.cpp.o']
- `_ZN19CEventScriptCommandC1EiPvb` ['TheScripts.cpp.o']
- `_ZN19CPedGroupMembership10IsFollowerEv` ['TheScripts.cpp.o']
- `_ZN19CPedGroupMembership9GetMemberEi` ['AEPedSpeechAudioEntity.cpp.o']
- `_ZN19CTaskSimpleCarDriveC1EP8CVehiclePvb` ['CarAI.cpp.o']
- `_ZN20CTaskComplexSequence7AddTaskEPv` ['TheScripts.cpp.o']
- `_ZN4CPed16SetCharCreatedByEi` ['TheScripts.cpp.o']
- `_ZN4CPed17AttachPedToEntityEP7CEntity7CVectortfi` ['CarAI.cpp.o']
- `_ZN4CPed17GiveDelayedWeaponEij` ['CarAI.cpp.o']
- `_ZN4CPed8IsPlayerEv` ['TheScripts.cpp.o']
- `_ZN4CPeddlEPvm` ['Population.cpp.o']
- `_ZN5CRGBAC1Ev` ['WidgetMissionTimers.cpp.o']
- `_ZN5CTaskdlEPvm` ['Population.cpp.o']
- `_ZN5CText4LoadEb` ['TheScripts.cpp.o']
- `_ZN6CCrime11ReportCrimeEiP7CEntityP4CPed` ['Vehicle.cpp.o']
- `_ZN6CGlass25WindowRespondsToExplosionEP7CEntityRK7CVector` ['World.cpp.o']
- `_ZN6CRopes12RegisterRopeEmj7CVectorbhbP9CPhysicali` ['Heli.cpp.o']
- `_ZN6CRopes8FindRopeEm` ['Vehicle.cpp.o']
- `_ZN6CStats13IncrementStatEif` ['Vehicle.cpp.o']
- `_ZN6CWorld19ProcessVerticalLineERK7CVectorfPvPP7CEntitybbbbbbS3_` ['TheScripts.cpp.o']
- `_ZN7CMatrix14UpdateRwMatrixEPv` ['TheScripts.cpp.o']
- `_ZN7CObjectdlEPvm` ['Population.cpp.o']
- `_ZN7CWanted16RemovePursuitCopEP4CPed` ['World.cpp.o']
- `_ZN7CWeapon11AddGunshellEP7CEntity7CVectorff` ['Vehicle.cpp.o']
- `_ZN7CWeapon14FireInstantHitEP7CEntityP7CVectorS3_` ['Vehicle.cpp.o']
- `_ZN7CWeaponC1E11eWeaponTypej` ['Vehicle.cpp.o']
- `_ZN8CCoronas14RegisterCoronaEmP7CEntityhhhhRK7CVectorffP9RwTexturehhhhfbfbfbb` ['Entity.cpp.o']
- `_ZN8CCoronas14RegisterCoronaEmP7CEntityhhhhRK7CVectorffhhhhhfbfbfbb` ['Bike.cpp.o', 'Heli.cpp.o']
- `_ZN8CFileMgr9ReadBytesEPvS0_i` ['TheScripts.cpp.o']
- `_ZN8CGarages14TriggerMessageEPKcij` ['Vehicle.cpp.o']
- `_ZN8CShadows21RenderIndicatorShadowEyhPvP7CVectorfffff` ['TheScripts.cpp.o']
- `_ZN8CShadows21StoreShadowForVehicleEP8CVehicle11eVehShdType` ['Bike.cpp.o', 'Bmx.cpp.o']
- `_ZN8CShadows21StoreShadowForVehicleEP8CVehiclei` ['Automobile.cpp.o']
- `_ZN8CVehicle11SetUpDriverEbbb` ['CarCtrl.cpp.o']
- `_ZN8CVehicle12CanBeDeletedEv` ['TheScripts.cpp.o']
- `_ZN8CVehicle22ChangeLawEnforcerStateEi` ['TheScripts.cpp.o']
- `_ZN8CVehicle23IsLawEnforcementVehicleEv` ['TheScripts.cpp.o']
- `_ZN8CVehicledlEPvm` ['Population.cpp.o']
- `_ZN9CGangWars26CanPlayerStartAGangWarHereEPv` ['Radar.cpp.o']
