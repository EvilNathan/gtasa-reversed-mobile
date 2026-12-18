# Audit label `asm("...")` vs ledger/definisi source

HEAD `be1fed3`, 2026-12-19. Host saja, ADB offline, tidak ada
commit/push, tidak ada file bersama disentuh. Hijau host BUKAN
verified; audit ini tidak menaikkan verified. Klaim dilabeli
TERAMATI / INFERENSI / BELUM TERBUKTI.

## Ringkasan (TERAMATI)

Sapuan seluruh `source/**/*.cpp` (1.323 file): **15.333 deklarasi**
berlabel, **5.232 label unik**.

| Kategori | Label unik | Deklarasi |
|---|---:|---:|
| Match ledger `functions-arm64.csv` (mangled persis) | 3.453 | 10.495 |
| Match alias ctor ledger (C1 dari C2) | 1 | 1 |
| Tidak di ledger, terdefinisi di source (ter-emit di arsip) | 1.673 | 4.728 |
| **Tidak match ledger maupun definisi ter-emit** | **105** | **109** |
| Total | 5.232 | 15.333 |

105 label tidak-match terpilah:

| Kelas | Arti | Label | Deklarasi |
|---|---|---:|---:|
| **B** | Mangling salah, kandidat benar ada di ledger/definisi (kelas yang sama dengan 9 Automobile yang sudah difix) | **77** | 79 |
| **C** | Invented / tidak bisa resolve apa adanya, perlu definisi lokal atau jalur lain | 3 | 5 |
| **D** | Definisi tekstual ada di source tapi tidak ter-emit (unused, internal linkage) — bukan mismatch substansi | 10 | 10 |
| **E** | Extern yang labelnya masuk akal tapi definisinya belum ada di source (vtable/import/data) | 15 | 15 |

Semua 77 label kelas B dan 3 label kelas C adalah referensi hidup:
undefined (`U`) di kedua arsip `libgtarev.a` (TERAMATI `nm -u`).
Artinya jalur panggilnya tidak tereliminasi; di link penuh tanpa
stub/resolusi binary asli, simbol-simbol ini tidak akan terikat ke
definisi yang dimaksud. Ini bug laten sekelas 9 Automobile, jumlahnya
jauh lebih besar: **77 label di 19 file** (kelas B saja).

Konsentrasi kelas B: `Script12Free.cpp` (19), `WaterLevel.cpp` (16),
`Automobile.cpp` (7 lagi di luar 9 yang sudah difix),
`FileLoader.cpp` (6), `Stats.cpp` (5), `AudioEngine.cpp` (5).

## Metode

- Ekstraksi: strip komentar (string/char literal dipertahankan),
  lalu regex `asm("...")` / `__asm__("...")` termasuk konkatenasi
  string multi-baris: 13.000 deklarasi. Ditambah invokasi makro
  `EXT`/`EXTV`/`EXTA` yang mengembang ke `asm(sym)`: 2.333 deklarasi
  (1.847 + 476 + 10). Total 15.333.
- Yang dikecualikan (TERAMATI, 78 kemunculan kata kunci `asm`):
  75 badan definisi makro `asm(sym)`/`asm(mangled)` dan 3 inline
  asm volatile. Header `.h` tidak disapu (sesuai tugas `.cpp` saja);
  definisi di header tetap tertangkap lewat bukti arsip di bawah.
- Ledger: `ledger/functions-arm64.csv` 18.265 baris, 18.227 mangled
  unik (7 mangled duplikat, terbanyak `__cxx_global_array_dtor` ×32).
  Match = mangled persis; alias C1↔C2 / D0↔D1↔D2 dihitung match
  (hanya 1 label, lihat observasi di bawah).
- Definisi source: `nm --defined-only` pada
  `build-android/libgtarev.a` ∪ `build-host/libgtarev.a`
  (masing-masing 1.322 TU dari 1.323 `.cpp`; selisihnya
  `TargetHost.cpp`/`TargetAndroid.cpp` yang memang per-platform).
  Arsip android dibangun sesudah HEAD `be1fed3` dan memuat fix
  Automobile (simbol benar `T`, simbol salah hilang — TERAMATI);
  arsip host ±5 menit sebelum commit itu, dipakai hanya sebagai
  koroborasi. Semua 3.453 label ledger juga terdefinisi di arsip
  (0 pengecualian — TERAMATI).
- Rincian 1.673 label "terdefinisi saja" (bukan ledger, wajar karena
  ledger hanya fungsi): simbol C polos 784, static member data
  `_ZN…E` 581, vtable `_ZTV` 211, `_Z` lain 74, static lokal `_ZZ` 23.
- Pencarian kandidat benar untuk 105 tidak-match: (1) normalisasi
  digit (semua run angka → `#`) melawan ledger ∪ simbol terdefinisi
  — menangkap length-prefix meleset persis pola Automobile, ketemu
  56 label, semuanya kandidat unik; (2) nama demangled sama di
  ledger dengan signature beda; (3) `c++filt` + grep manual untuk
  sisanya (Rw*, vtable, `_ZL`, platform). 56 + 21 = 77 kelas B.

## Kelas B — mangling salah, kandidat benar ada (77 label, 79 deklarasi)

Per file, urut jumlah terbanyak. "Saran" adalah simbol yang sudah
ada (ledger/terdefinisi); mengganti label ke saran membuat deklarasi
terikat ke definisi asli. **Perhatian ABI**: untuk 21 label
non-length-prefix (signature/nama beda, ditandai di catatan sesudah
tabel), signature helper juga harus disesuaikan — mengganti label
saja tidak cukup.


#### `source/game/Core/Script12Free.cpp` — 19 deklarasi

| Baris | Label salah | Saran mangling benar | Bukti kandidat |
|---|---|---|---|
| 273 | `_ZN6CPools12ms_pPedPoolE` | `_ZN6CPools11ms_pPedPoolE` | terdefinisi di source (arsip `libgtarev.a`) |
| 274 | `_ZN6CPools16ms_pVehiclePoolE` | `_ZN6CPools15ms_pVehiclePoolE` | terdefinisi di source (arsip `libgtarev.a`) |
| 275 | `_ZN6CPools15ms_pObjectPoolE` | `_ZN6CPools14ms_pObjectPoolE` | terdefinisi di source (arsip `libgtarev.a`) |
| 286 | `_ZN9CGangWars33bCanTriggerGangWarWhenOnAMissionE` | `_ZN9CGangWars32bCanTriggerGangWarWhenOnAMissionE` | terdefinisi di source (arsip `libgtarev.a`) |
| 291 | `_ZN9CGangWars30TerritoryUnderControlPercentageE` | `_ZN9CGangWars31TerritoryUnderControlPercentageE` | terdefinisi di source (arsip `libgtarev.a`) |
| 296 | `_ZN10CGameLogic24bPenaltyForDeathAppliesE` | `_ZN10CGameLogic23bPenaltyForDeathAppliesE` | terdefinisi di source (arsip `libgtarev.a`) |
| 298 | `_ZN10CGameLogic25bPenaltyForArrestAppliesE` | `_ZN10CGameLogic24bPenaltyForArrestAppliesE` | terdefinisi di source (arsip `libgtarev.a`) |
| 300 | `_ZN8CRestart24ExtraHospitalRestartCoorsE` | `_ZN8CRestart25ExtraHospitalRestartCoorsE` | terdefinisi di source (arsip `libgtarev.a`) |
| 302 | `_ZN8CRestart26ExtraHospitalRestartHeadingE` | `_ZN8CRestart27ExtraHospitalRestartHeadingE` | terdefinisi di source (arsip `libgtarev.a`) |
| 304 | `_ZN8CRestart25ExtraHospitalRestartRadiusE` | `_ZN8CRestart26ExtraHospitalRestartRadiusE` | terdefinisi di source (arsip `libgtarev.a`) |
| 306 | `_ZN8CRestart29ExtraPoliceStationRestartCoorsE` | `_ZN8CRestart30ExtraPoliceStationRestartCoorsE` | terdefinisi di source (arsip `libgtarev.a`) |
| 308 | `_ZN8CRestart31ExtraPoliceStationRestartHeadingE` | `_ZN8CRestart32ExtraPoliceStationRestartHeadingE` | terdefinisi di source (arsip `libgtarev.a`) |
| 310 | `_ZN8CRestart30ExtraPoliceStationRestartRadiusE` | `_ZN8CRestart31ExtraPoliceStationRestartRadiusE` | terdefinisi di source (arsip `libgtarev.a`) |
| 312 | `_ZN9CPopCycle17m_nCurrentZoneTypeE` | `_ZN9CPopCycle18m_nCurrentZoneTypeE` | terdefinisi di source (arsip `libgtarev.a`) |
| 314 | `_ZN12CCutsceneMgr16ms_cutsceneOffsetE` | `_ZN12CCutsceneMgr17ms_cutsceneOffsetE` | terdefinisi di source (arsip `libgtarev.a`) |
| 328 | `_ZN11CTheScripts13MissionCleanUpE` | `_ZN11CTheScripts14MissionCleanUpE` | terdefinisi di source (arsip `libgtarev.a`) |
| 1313 | `_ZN6CTimer25m_snTimeInMillisecondsE` | `_ZN6CTimer22m_snTimeInMillisecondsE` | terdefinisi di source (arsip `libgtarev.a`) |
| 1325 | `_ZN11CTheScripts34NumberOfIntroRectanglesThisFrameE` | `_ZN11CTheScripts32NumberOfIntroRectanglesThisFrameE` | terdefinisi di source (arsip `libgtarev.a`) |
| 2080 | `_ZN15CClumpModelInfo20SetAtomicRendererCBEP8RpAtomicPv` | `_ZN15CClumpModelInfo19SetAtomicRendererCBEP8RpAtomicPv` | ledger reversed 0x45BC88 |

#### `source/game/Core/WaterLevel.cpp` — 16 deklarasi

| Baris | Label salah | Saran mangling benar | Bukti kandidat |
|---|---|---|---|
| 36 | `_ZN8CFileMgr9CloseFileEPv` | `_ZN8CFileMgr9CloseFileEy` | ledger reversed 0x4D2F4C |
| 37 | `_ZN11CFileLoader8LoadLineEPv` | `_ZN11CFileLoader8LoadLineEy` | ledger reversed 0x4D007C |
| 42 | `_ZN9CTxdStore13SetCurrentTxdEiP14RwTexDictionary` | `_ZN9CTxdStore13SetCurrentTxdEiPKc` | ledger reversed 0x6F91EC |
| 44 | `RwTextureRead` | `_Z13RwTextureReadPKcS0_` | ledger verified 0x2742C8 |
| 45 | `RwTextureDestroy` | `_Z16RwTextureDestroyP9RwTexture` | ledger verified 0x273E2C |
| 46 | `RwRenderStateSet` | `_Z16RwRenderStateSet13RwRenderStatePv` | ledger verified 0x27D668 |
| 48 | `RwIm3DTransform` | `_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj` | ledger reversed 0x275D54 |
| 51 | `RwIm3DRenderIndexedPrimitive` | `_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti` | ledger reversed 0x275E70 |
| 52 | `RwIm3DRenderPrimitive` | `_Z21RwIm3DRenderPrimitive15RwPrimitiveType` | ledger reversed 0x275FD8 |
| 53 | `RwIm3DEnd` | `_Z9RwIm3DEndv` | ledger reversed 0x275E20 |
| 55 | `RwV3dTransformPoints` | `_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag` | ledger verified 0x28235C |
| 63 | `_ZN10CWorldScan9ScanWorldEPK9CVector2DiPFviiE` | `_ZN10CWorldScan9ScanWorldEP5RwV2diPFviiE` | ledger reversed 0x6F31F0 |
| 76 | `_ZN8CWeather13UnderWaternessE` | `_ZN8CWeather14UnderWaternessE` | terdefinisi di source (arsip `libgtarev.a`) |
| 82 | `_ZN12CPostEffects28m_fWaterFXStartUnderWaternessE` | `_ZN12CPostEffects29m_fWaterFXStartUnderWaternessE` | terdefinisi di source (arsip `libgtarev.a`) |
| 97 | `_ZN7CCamera9TheCameraE` | `TheCamera` | terdefinisi `source/game/Core/Camera.cpp:24` |
| 117 | `_ZN5CBoat27apFrameWakeGeneratingBoatsE` | `_ZN5CBoat26apFrameWakeGeneratingBoatsE` | terdefinisi di source (arsip `libgtarev.a`) |

#### `source/game/Vehicles/Automobile.cpp` — 7 deklarasi

| Baris | Label salah | Saran mangling benar | Bukti kandidat |
|---|---|---|---|
| 2014 | `_ZN13CMonsterTruck19DUMPER_COL_ANGLEMULTE` | `_ZN13CMonsterTruck20DUMPER_COL_ANGLEMULTE` | terdefinisi di source (arsip `libgtarev.a`) |
| 2016 | `_ZN6CPlane20ANDROM_COL_ANGLE_MULTE` | `_ZN6CPlane21ANDROM_COL_ANGLE_MULTE` | terdefinisi di source (arsip `libgtarev.a`) |
| 2383 | `_ZN7CWanted33bUseNewsHeliInAdditionToPoliceE` | `_ZN7CWanted30bUseNewsHeliInAdditionToPoliceE` | terdefinisi di source (arsip `libgtarev.a`) |
| 4683 | `_ZTV30CEventVehicleDamageCollision` | `_ZTV28CEventVehicleDamageCollision` | terdefinisi di source (arsip `libgtarev.a`) |
| 5048 | `_ZN17CVehicleRecording10bUseCarAIE` | `_ZN17CVehicleRecording9bUseCarAIE` | terdefinisi di source (arsip `libgtarev.a`) |
| 5058 | `_ZN8CVehicle25bDisableRemoteDetonationE` | `_ZN8CVehicle24bDisableRemoteDetonationE` | terdefinisi di source (arsip `libgtarev.a`) |
| 5060 | `_ZN8CVehicle34bDisableRemoteDetonationOnContactE` | `_ZN8CVehicle33bDisableRemoteDetonationOnContactE` | terdefinisi di source (arsip `libgtarev.a`) |

#### `source/game/Core/FileLoader.cpp` — 6 deklarasi

| Baris | Label salah | Saran mangling benar | Bukti kandidat |
|---|---|---|---|
| 131 | `_ZN9CPlantMgr31SetPlantFriendlyFlagInAtomicMIEP16CAtomicModelInfo` | `_ZN9CPlantMgr30SetPlantFriendlyFlagInAtomicMIEP16CAtomicModelInfo` | ledger reversed 0x390D00 |
| 1187 | `_ZN9CIplStore24GetNewIplEntityIndexArrayEi` | `_ZN9CIplStore25GetNewIplEntityIndexArrayEi` | ledger verified 0x33D304 |
| 1189 | `_ZN9CIplStore21GetIplEntityIndexArrayEi` | `_ZN9CIplStore22GetIplEntityIndexArrayEi` | ledger verified 0x33C024 |
| 1899 | `_ZN12CAnimManager27ms_numAnimAssocDefinitionsE` | `_ZN12CAnimManager26ms_numAnimAssocDefinitionsE` | terdefinisi di source (arsip `libgtarev.a`) |
| 1903 | `_ZN24CAEPedSpeechAudioEntity15GetAudioPedTypeEPc` | `_ZN23CAEPedSpeechAudioEntity15GetAudioPedTypeEPc` | ledger verified 0x477C10 |
| 1906 | `_ZN24CAEPedSpeechAudioEntity8GetVoiceEPcs` | `_ZN23CAEPedSpeechAudioEntity8GetVoiceEPcs` | ledger reversed 0x477CB8 |

#### `source/game/Audio/AudioEngine.cpp` — 5 deklarasi

| Baris | Label salah | Saran mangling benar | Bukti kandidat |
|---|---|---|---|
| 21 | `_ZN14CAEAudioUtility13m_sfLogLookupE` | `_ZN15CAEAudioUtility13m_sfLogLookupE` | terdefinisi di source (arsip `libgtarev.a`) |
| 34 | `_ZN21CAEVehicleAudioEntity32s_pVehicleAudioSettingsForRadioE` | `_ZN21CAEVehicleAudioEntity31s_pVehicleAudioSettingsForRadioE` | terdefinisi di source (arsip `libgtarev.a`) |
| 36 | `_ZN21CAEVehicleAudioEntity24s_pPlayerAttachedForRadioE` | `_ZN21CAEVehicleAudioEntity25s_pPlayerAttachedForRadioE` | terdefinisi di source (arsip `libgtarev.a`) |
| 48 | `_ZN27CAEPoliceScannerAudioEntity17s_bScannerDisabledE` | `_ZN27CAEPoliceScannerAudioEntity18s_bScannerDisabledE` | terdefinisi di source (arsip `libgtarev.a`) |
| 50 | `_ZN27CAEPoliceScannerAudioEntity21s_nScannerPlaybackStateE` | `_ZN27CAEPoliceScannerAudioEntity23s_nScannerPlaybackStateE` | terdefinisi di source (arsip `libgtarev.a`) |

#### `source/game/Core/Stats.cpp` — 5 deklarasi

| Baris | Label salah | Saran mangling benar | Bukti kandidat |
|---|---|---|---|
| 39 | `_ZN11CTagManager13ms_numTaggedE` | `_ZN11CTagManager12ms_numTaggedE` | terdefinisi di source (arsip `libgtarev.a`) |
| 40 | `_ZN11CTagManager11ms_numTagsE` | `_ZN11CTagManager10ms_numTagsE` | terdefinisi di source (arsip `libgtarev.a`) |
| 69 | `_Z12GxtCharStrcpyPtPKt` | `_Z13GxtCharStrcpyPtPKt` | ledger verified 0x6CBF58 |
| 70 | `_Z14GxtCharToAsciiPtt` | `_Z14GxtCharToAsciiPth` | ledger reversed 0x66D420 |
| 71 | `_ZN5CFont26FilterOutTokensFromStringEPt` | `_ZN5CFont25FilterOutTokensFromStringEPt` | ledger verified 0x6CEF10 |

#### `source/game/Core/GameLogic.cpp` — 4 deklarasi

| Baris | Label salah | Saran mangling benar | Bukti kandidat |
|---|---|---|---|
| 136 | `_ZN11CPopulation23m_CountDownToPedsAtStartE` | `_ZN11CPopulation24m_CountDownToPedsAtStartE` | terdefinisi di source (arsip `libgtarev.a`) |
| 139 | `_ZN11CPopulation12m_bIsHospitalE` | `_ZN11CPopulation13m_bIsHospitalE` | terdefinisi di source (arsip `libgtarev.a`) |
| 271 | `_ZN17CEntryExitManager20ms_entryExitStackPosnE` | `_ZN17CEntryExitManager21ms_entryExitStackPosnE` | terdefinisi di source (arsip `libgtarev.a`) |
| 316 | `_ZN6CCheat14m_aCheatsActiveE` | `_ZN6CCheat15m_aCheatsActiveE` | terdefinisi di source (arsip `libgtarev.a`) |

#### `source/game/ModelInfo/VehicleModelInfo.cpp` — 3 deklarasi

| Baris | Label salah | Saran mangling benar | Bukti kandidat |
|---|---|---|---|
| 36 | `_ZN18CVisibilityPlugins27ClearClumpForAllAtomicsFlagEP7RpClumpj` | `_ZN18CVisibilityPlugins27ClearClumpForAllAtomicsFlagEP7RpClumpi` | ledger reversed 0x6F9D38 |
| 86 | `_ZN9CTxdStore13SetCurrentTxdEiPv` | `_ZN9CTxdStore13SetCurrentTxdEiPKc` | ledger reversed 0x6F91EC |
| 98 | `_ZN6CCheat14m_aCheatsActiveE` | `_ZN6CCheat15m_aCheatsActiveE` | terdefinisi di source (arsip `libgtarev.a`) |

#### `source/game/Task/TaskComplexKillPedOnFootArmed.cpp` — 3 deklarasi

| Baris | Label salah | Saran mangling benar | Bukti kandidat |
|---|---|---|---|
| 53 | `_ZN6CCover23FindAndReserveCoverPointEP4CPedR7CVectorb` | `_ZN6CCover24FindAndReserveCoverPointEP4CPedR7CVectorb` | ledger verified 0x5D6474 |
| 73 | `_ZNK16CPedIntelligence12GetTaskUseGunEv` | `_ZNK16CPedIntelligence13GetTaskUseGunEv` | ledger verified 0x5BCB80 |
| 79 | `_ZN21CTaskSimpleGoToPointC1EiRK7CVectorfbb` | `_ZN20CTaskSimpleGoToPointC2EiRK7CVectorfbb`<br>`_ZN20CTaskSimpleGoToPointC1EiRK7CVectorfbb` | ledger verified 0x6319C4<br>ledger verified 0x6319C4 |

#### `source/game/Vehicles/Vehicle.cpp` — 2 deklarasi

| Baris | Label salah | Saran mangling benar | Bukti kandidat |
|---|---|---|---|
| 2267 | `_ZN6CRopes12RegisterRopeEyi7CVectorbjjP7CEntityj` | `_ZN6CRopes12RegisterRopeEyj7CVectorbhbP9CPhysicali` | ledger reversed 0x4F96D8 |
| 2554 | `_ZN5CRope22ReleasePickedUpObjectEv` | `_ZN5CRope21ReleasePickedUpObjectEv` | ledger verified 0x4FA3CC |

#### `source/game/Control/CarGenerator.cpp` — 1 deklarasi

| Baris | Label salah | Saran mangling benar | Bukti kandidat |
|---|---|---|---|
| 108 | `_ZN21CVehicleModelInfo21SetCustomCarPlateTextEPc` | `_ZN17CVehicleModelInfo21SetCustomCarPlateTextEPc` | ledger verified 0x460904 |

#### `source/game/Core/Camera.cpp` — 1 deklarasi

| Baris | Label salah | Saran mangling benar | Bukti kandidat |
|---|---|---|---|
| 343 | `_ZN13CPedModelInfo31AnimatePedColModelSkinnedWorldEP8RpClump` | `_ZN13CPedModelInfo30AnimatePedColModelSkinnedWorldEP7RpClump` | ledger reversed 0x45DAD8 |

#### `source/game/HUD/WidgetPlayerInfo.cpp` — 1 deklarasi

| Baris | Label salah | Saran mangling benar | Bukti kandidat |
|---|---|---|---|
| 63 | `RwTextureRead` | `_Z13RwTextureReadPKcS0_` | ledger verified 0x2742C8 |

#### `source/game/Peds/GroupEventHandler.cpp` — 1 deklarasi

| Baris | Label salah | Saran mangling benar | Bukti kandidat |
|---|---|---|---|
| 74 | `_ZN22CPedGroupIntelligence7SetTaskEP4CPedRK5CTaskP12CPedTaskPairib` | `_ZN21CPedGroupIntelligence7SetTaskEP4CPedRK5CTaskP12CPedTaskPairib` | ledger verified 0x5AD008 |

#### `source/game/Peds/VehiclePotentialCollisionScanner.cpp` — 1 deklarasi

| Baris | Label salah | Saran mangling benar | Bukti kandidat |
|---|---|---|---|
| 37 | `_ZNK7CEntity11GetColModelEv` | `_ZN7CEntity11GetColModelEv` | ledger verified 0x4CDCDC |

#### `source/game/Renderer/Shadows.cpp` — 1 deklarasi

| Baris | Label salah | Saran mangling benar | Bukti kandidat |
|---|---|---|---|
| 150 | `_ZN7CMatrix12CopyToRwMatrixEP11RwMatrixTag` | `_ZNK7CMatrix14CopyToRwMatrixEP11RwMatrixTag` | ledger verified 0x538248 |

#### `source/game/Scripts/TheScripts.cpp` — 1 deklarasi

| Baris | Label salah | Saran mangling benar | Bukti kandidat |
|---|---|---|---|
| 1006 | `_ZN13CPedIntelligence21RecordEventForScriptEii` | `_ZN16CPedIntelligence20RecordEventForScriptEii` | ledger verified 0x5BE484 |

#### `source/game/Task/TaskComplexGoToCarDoorAndStandStill.cpp` — 1 deklarasi

| Baris | Label salah | Saran mangling benar | Bukti kandidat |
|---|---|---|---|
| 57 | `_ZN28CTaskComplexFollowPointRouteC1EiRK11CPointRouteiiffbbb` | `_ZN28CTaskComplexFollowPointRouteC1EiRK11CPointRouteiffbbb` | ledger verified 0x633948 |

#### `source/game/Vehicles/Bike.cpp` — 1 deklarasi

| Baris | Label salah | Saran mangling benar | Bukti kandidat |
|---|---|---|---|
| 1428 | `_ZN13cTransmission29CalculateDriveAccelerationERKfRhRfS2_PfS3_hhb` | `_ZN13cTransmission26CalculateDriveAccelerationERKfRhRfS1_PfS4_hh` | ledger reversed 0x6A4CB0 |

### Catatan ABI kelas B (21 label signature/nama, bukan length-prefix)

- `WaterLevel.cpp` menyumbang 8 label Rw* polos (`RwTextureRead`,
  `RwTextureDestroy`, `RwRenderStateSet`, `RwIm3DTransform`,
  `RwIm3DRenderPrimitive`, `RwIm3DRenderIndexedPrimitive`,
  `RwIm3DEnd`, `RwV3dTransformPoints`): simbol aslinya termangling
  C++ di ledger (mis. `_Z13RwTextureReadPKcS0_` verified 0x2742C8),
  bukan C linkage. `RwTextureRead` juga di `WidgetPlayerInfo.cpp:63`.
- `WaterLevel.cpp:97` `_ZN7CCamera9TheCameraE`: `TheCamera` adalah
  global polos, terdefinisi `Camera.cpp:24`; scope `CCamera::`
  invented.
- `WaterLevel.cpp:36/37` `CloseFile(void*)`/`LoadLine(void*)` →
  ledger `CloseFile(unsigned long long)`/`LoadLine(unsigned long
  long)` (`Ey`); `WaterLevel.cpp:42` + `VehicleModelInfo.cpp:86`
  `SetCurrentTxd(int, RwTexDictionary*/void*)` → ledger
  `SetCurrentTxd(int, char const*)` (`EiPKc`). Kedua pemanggil
  `SetCurrentTxd` yang salah label mengoper `nullptr` (TERAMATI),
  jadi perbaikan label aman secara semantik di titik panggil itu.
- `WaterLevel.cpp:63` `ScanWorld(CVector2D const*, …)` → ledger
  `ScanWorld(RwV2d*, …)` (reversed 0x6F31F0): nama tipe + const
  menyimpang.
- `Stats.cpp:70` `GxtCharToAscii(unsigned short*, unsigned short)`
  (`Ptt`) → ledger `…Pth` (argumen kedua `unsigned char`).
- `VehicleModelInfo.cpp:36` `ClearClumpForAllAtomicsFlag(…, unsigned
  int)` (`j`) → ledger `…i` (int).
- `TaskComplexGoToCarDoorAndStandStill.cpp:57` ctor
  `CTaskComplexFollowPointRoute` kelebihan satu `int`
  (`iiffbbb` → ledger `iffbbb`, verified 0x633948).
- `Vehicle.cpp:2267` `CRopes::RegisterRope` signature menyimpang
  jauh dari ledger (`Eyj7CVectorbhbP9CPhysicali`, reversed
  0x4F96D8): urutan/tipe argumen helper harus ditulis ulang mengikuti
  ledger, bukan sekadar ganti label.
- `Shadows.cpp:150` `_ZN7CMatrix12CopyToRwMatrix…` → ledger
  `_ZNK7CMatrix14CopyToRwMatrixEP11RwMatrixTag` (length 12→14 +
  const `K` hilang; verified 0x538248).
- `VehiclePotentialCollisionScanner.cpp:37`
  `_ZNK7CEntity11GetColModelEv` → ledger non-const
  `_ZN7CEntity11GetColModelEv` (verified 0x4CDCDC).
- `Bike.cpp:1428` `cTransmission::CalculateDriveAcceleration`
  length 29→26, substitusi `S2_/S3_`→`S1_/S4_`, dan kelebihan
  `bool` ekor → ledger reversed 0x6A4CB0.
- Sisanya 56 label adalah length-prefix murni (nama kelas/fungsi/
  member meleset 1–4, mis. `Script12Free.cpp` `_ZN6CPools12ms_pPedPoolE`
  → `11ms_pPedPool`, `Automobile.cpp` `_ZTV30CEventVehicleDamageCollision`
  → `_ZTV28…`): ganti label saja cukup, signature helper tidak
  berubah makna.

## Kelas C — invented / tidak bisa resolve apa adanya (3 label, 5 deklarasi)

| File:baris | Label | Masalah | Saran |
|---|---|---|---|
| `Task/TaskComplexAvoidEntity.cpp:52`, `Task/TaskComplexAvoidOtherPedWhileWandering.cpp:73`, `Task/TaskSimpleGoTo.cpp:67` | `_ZL14g_PedIkDiffDot` | `extern` ke file-static (`_ZL` = internal linkage) TU asli; tidak akan terikat dari companion `.so`. Storage bernilai sama sudah ada sebagai global polos `L05GPedIkDiffDot` (`library/global_ctors/L05GlobalCtors.cpp:136`, diisi bit `0x3f6c835e` ≈ 0,9239f di baris 333) tapi simbolnya beda. | Definisikan lokal `float` berlabel itu di satu TU (nilai 0,9239f TERAMATI dari L05), atau arahkan ketiga deklarasi ke storage L05. |
| `Task/TaskComplexEnterCar.cpp:285` | `_ZL14MOVEMENT_RATES` | Sama: `extern` ke tabel file-static asli (0x75FB28; nilai 0,1/0,2/0,2 TERAMATI di komentar baris 691–693 file yang sama). | Definisikan tabel lokal `const float[3] = {0.1f, 0.2f, 0.2f}`. |
| `Vehicles/Bike.cpp:130` | `_ZNK5CTask11GetTaskTypeEv` | Mangling benar untuk `CTask::GetTaskType() const`, tapi itu pure virtual (slot 5, `Task/Task.h:64`); tidak ada definisi base di ledger (hanya override turunan) dan helper memanggilnya sebagai fungsi bebas atas `void*` (pemanggil baris 508). | Ganti jalur panggil ke dispatch virtual/vtable slot 5; label ini tidak akan pernah resolve. |

## Kelas D — definisi tekstual ada, tidak ter-emit (10 label)

Bukan mismatch substansi; tercatat agar hitungan 105 tuntas.
Kesepuluhnya definisi (bukan `extern`) yang tidak dipakai sehingga
kompiler tidak meng-emit simbolnya, dan tidak ada referensi
undefined ke labelnya (TERAMATI `nm -u` kedua arsip):

- `Core/Cam.cpp:119/120/127/128/130`: `_ZL12gLastCamMode`,
  `_ZL27gLastTime2PlayerCameraWasOK`, `_ZL26ACQUIRED_FREEAIM_DIRECTION`,
  `_ZL27ACQUIRED_FREEAIM_PEDHEADING`,
  `_ZL35ACQUIRED_FREEAIM_INCAR_IDLE_COUNTER` — definisi anonymous
  namespace; tetangga satu blok yang dipakai ter-emit normal.
- `Core/Cam.cpp:2534/2546/2557/3696/3797`: static lokal `_ZZ…`
  (`dirMove`, `fwd1`, `offsetLookAt2`, `FailedTestTwelveFramesAgo`,
  `vecWeaponTargetPos`) dengan `(void)` cast; fungsi induknya ada di
  ledger.

## Kelas E — extern masuk akal, definisi belum ada di source (15 label)

Label-label ini tidak terbukti salah; definisinya memang belum
direverse/disediakan di source, jadi wajar undefined di arsip dan
bergantung resolusi binary asli saat integrasi. Dicatat, bukan
diusulkan diubah labelnya.

Vtable kelas yang metodenya ada di ledger tapi vtable-nya tidak
ter-emit di source (key function tidak terdefinisi sebagai definisi
kelas nyata; panjang nama kelas semua benar — TERAMATI):

| File:baris | Label | Catatan |
|---|---|---|
| `HUD/MobileMenu.cpp:129` | `_ZTV10SaveScreen` | dtor SaveScreen reversed di ledger |
| `HUD/StartGameScreen.cpp:83` | `_ZTV12DeleteScreen` | dtor DeleteScreen reversed di ledger |
| `Peds/PedIntelligence.cpp:204` | `_ZTV15CVehicleScanner` | metode verified di ledger |
| `Peds/PedIntelligence.cpp:205` | `_ZTV11CPedScanner` | metode verified di ledger |
| `Peds/ObjectPotentialCollisionScanner.cpp:33` | `_ZTV14CObjectScanner` | `weak` — pola sengaja, resolve null di host |
| `Peds/Ped.cpp:610` | `_ZTV23CAEPedWeaponAudioEntity` | metode verified di ledger |

Import/data platform dan global yang storage-nya belum disediakan:

| File:baris | Label | Catatan |
|---|---|---|
| `Core/Camera.cpp:298` | `AvoidTheWallsFraction` | global float; dipakai baris 2503–2519; tidak ada di InitOverlay |
| `Core/Camera.cpp:333` | `AvoidTheWallsFractionSpeed` | idem |
| `Core/Camera.cpp:299` | `DrunkRotation` | global float; dipakai baris 3963–3978 |
| `HUD/CloudWaitScreen.cpp:43` | `GetCloudUploadResult` | komentar file: undefined import di build terkunci (TERAMATI di file) |
| `Core/GenericGameStorage.cpp:63` | `GetRockstarID` | `PcSave.cpp:67` menyatakan imported C linkage |
| `HUD/SelectScreen.cpp:105` | `SigningOutfromApp` | komentar file: `// undefined` |
| `HUD/SelectScreen.cpp:50` | `_Z15EnterSocialCLubv` | BELUM TERBUKTI: tetangga deklarasinya (BackPressed, NeedsAmazonDownload, dll.) semua ada di ledger, label ini tidak — ejaan `CLub` maupun `Club` sama-sama tidak ada di ledger; mungkin import modul lain atau nama salah |
| `Task/TaskComplexObserveTrafficLights.cpp:26` | `rand` | libc; sah |
| `Events/EventHandler.cpp:68` | `_ZN24CTaskComplexGangFollower25ms_fDistFromLeaderCanStopE` | mangling benar, `static const float` dideklarasikan `TaskComplexGangFollower.h:46` (nilai 8) tapi tak pernah didefinisikan; deklarasi extern ini mati (tidak ada referensi undefined) |

## Observasi tambahan

- Satu-satunya label alias: `Automobile.cpp:4679`
  `_ZN19CEventVehicleDamageC1EP8CVehicleP7CEntity11eWeaponType`
  (ledger mencatat C2). Di arsip host C1 terdefinisi `T`, tapi di
  arsip android C1 hanya `U` (TU definisi hanya meng-emit C2 —
  TERAMATI `nm`). Jadi di target android referensi ini bergantung
  resolusi binary asli, tidak seperti di host.
- Tidak ditemukan label kelas C sejenis `CPool::GetAt` selain 3 di
  atas; pola dominan adalah length-prefix meleset (56/105) dan
  signature helper menyimpang (21/105), terkonsentrasi di file
  "Free"/overlay dan `WaterLevel.cpp`.

## Rekomendasi urutan perbaikan (untuk integrator, bukan dikerjakan di audit ini)

1. Kelas B length-prefix (56): ganti label mekanis per tabel;
   verifikasi `nm -u` arsip sesudahnya — 56 simbol undefined hilang.
2. Kelas B signature (21): sesuaikan signature helper mengikuti
   ledger, terutama `CRopes::RegisterRope` dan
   `cTransmission::CalculateDriveAcceleration`.
3. Kelas C (3): definisi lokal `g_PedIkDiffDot`/`MOVEMENT_RATES`,
   dispatch virtual `GetTaskType`.
4. Kelas E: biarkan; `_Z15EnterSocialCLubv` perlu cek binary asli
   sebelum diubah.
