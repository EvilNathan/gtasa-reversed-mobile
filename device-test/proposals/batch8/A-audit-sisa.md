# Audit sisa belum terklaim — batch8 slice A (HEAD `54b569f`)

Audit HOST read-only atas repo di HEAD `54b569fd5bf69032e1e37a1a37e856a42d8553bb`
(tree tracked bersih; hanya `device-test/proposals/` untracked). Perangkat tidak
dijangkau/dicoba, tidak ada build/run/commit. Label: **TERAMATI** = hasil
parse/hitung langsung dari file di HEAD; **INFERENSI** = klasifikasi warisan
`device-test/AUDIT-BATCH.md` §7; **BELUM TERBUKTI** = kelulusan A/B perangkat.

## Metode (TERAMATI)

- Klaim adapter = string simbol di `DT_TEST(grup, nama, "simbol", ...)` pada
  233 file `device-test/native/tests/*.cpp`, regex persis
  `device-test/tools/gen_includes.py`:
  `DT_TEST\(\s*(\w+)\s*,\s*(\w+)\s*((?:\s*,\s*"[^"]*")*)\s*\)`.
- Klaim bare `mangled` memetakan ke baris `ledger/functions-arm64.csv` dengan
  `mangled` sama; klaim qualified `mangled@0xADDR` memetakan hanya ke baris
  dengan pasangan (`mangled`, `address_arm64`) persis itu. Sisa belum terklaim
  = baris ledger yang tidak terpetakan klaim unik mana pun (per baris, bukan
  per nama).
- Setiap klaim unik ter-resolve ke tepat 1 baris ledger (0 tak ter-resolve,
  0 klaim bare bernama duplikat, 0 klaim memetakan >1 baris), jadi jumlah
  klaim unik = jumlah baris terklaim dan aritmetika sisa eksak.
- Rekonsiliasi rev lama dihitung ulang dengan metode sama dari isi tree rev
  tersebut (`git ls-tree`/`git show`), bukan menyalin angka dokumen.

## Angka HEAD `54b569f` (TERAMATI)

| Besaran | Nilai |
|---|---:|
| Baris ledger | 18.265 |
| Verified | 12.636 (69,18%) |
| Reversed (belum verified) | 5.629 |
| Case `DT_TEST` ter-match regex | 16.042 |
| Grup case unik | 292 |
| Kemunculan string klaim (dengan duplikat antar-case) | 26.402 |
| Klaim unik | **18.197** (bare 18.149 + qualified `mangled@0xADDR` 48) |
| Klaim unik sudah verified | 12.636 |
| Klaim unik belum verified | **5.561** |
| Klaim unik tak ter-resolve ke ledger | 0 |
| Baris ledger terklaim | 18.197 |
| **Baris ledger belum terklaim case mana pun** | **68** (1.608 byte, semua `reversed`) |

Catatan: 3.719 string klaim muncul di >1 case (8.205 kemunculan ekstra) dan
236 case tidak membawa string klaim; keduanya tidak mengubah hitungan unik.
48 klaim qualified = 38 `__cxx_global_array_dtor*` + 6 jpeg `_ZL*` duplikat
(3 nama × 2 alamat) + 4 alias C1/C2 sealamat (`CObject`, `CProjectile`).
Plafon aritmetika bila seluruh 5.561 klaim belum-verified lulus A/B:
18.197/18.265 = 99,63% — kelulusannya sendiri BELUM TERBUKTI (perangkat
tidak terjangkau; verified tetap 12.636).

## Rekonsiliasi 79 → 74 → 68 (TERAMATI, hitung ulang per rev)

| Rev | Case | Grup | Klaim unik | Klaim belum-verified unik | Sisa belum terklaim |
|---|---:|---:|---:|---:|---:|
| `d9fc4e2` | 16.036 | 290 | 18.186 | 5.550 | **79** |
| `a34a7d9` (batch6) | 16.037 | 291 | 18.191 | 5.555 | **74** |
| `54b569f` (batch7, HEAD) | 16.042 | 292 | 18.197 | 5.561 | **68** |

Bukti selisihnya persis, tanpa sisa tak terjelaskan:

- `git diff --name-only d9fc4e2 a34a7d9 -- device-test/native/tests/` hanya
  `test_batch6_mixer.cpp` (commit antara `a888fb8`/`11f1e1d` tidak menyentuh
  tests), dan `git diff a34a7d9 54b569f` di path itu hanya
  `test_batch7_sisa.cpp`. Ledger tidak berubah `d9fc4e2..54b569f`
  (diff kosong), verified tetap 12.636 di ketiga rev.
- Batch6 (`a34a7d9`) = 1 case grup `batch6`, +5 klaim baru, semuanya dari
  sisa 79: `aluMixData` 0x2FFE3C/7.108B, `CalcSourceParams` 0x30E584/4.864B,
  `CalcNonAttnSourceParams` 0x30F884/1.792B, `MixSource` 0x3127E0/3.580B,
  `opensl_callback` 0x31B35C/188B (semua Library/CRT). 79 − 5 = 74. ✓
- Batch7 (`54b569f`) = 5 case grup `batch7`, +6 klaim baru, semuanya dari
  sisa 74: `_ZL24ClumpCollisionStreamReadP8RwStreamiPvii` 0x3A3C98/272B,
  `_ZN14CTempColModels8ShutdownEv` 0x3A67A4/332B,
  `_Z46RxRenderStateVectorGetDefaultRenderStateVectorv` 0x27C014/104B,
  `_Z9load_filePKc` 0x3315CC/320B, `_Z14NVEventAppMainiPPc` 0x31EF78/1.472B,
  `_ZL25NVEventMainLoopThreadFuncPv` 0x334FEC/88B. 74 − 6 = 68. ✓
- Jadi sisa sekarang **persis 68**, cocok 79 − 5 − 6; tidak ada selisih.

## Komposisi sisa 68 per kategori

Kategori saling lepas. Fragmen dan `__cxx_global_array_dtor` teramati dari
nama; gate-tail-skeleton adalah sisa kategori `AUDIT-BATCH.md` §7 di
`d9fc4e2` (36 baris/1.820B) dikurangi 3 yang diklaim batch7
(`ClumpCollisionStreamRead` 272B + `CTempColModels::Shutdown` 332B +
`RxRenderStateVectorGetDefaultRenderStateVector` 104B = 708B), sehingga
33 baris/1.112B — cocok persis dengan 33 baris non-fragmen non-gdtor hasil
hitung ulang (INFERENSI warisan, aritmetikanya TERAMATI). Kategori `lain`
di `d9fc4e2` (5 mixer/opensl + `NVEventAppMain`/`NVEventMainLoopThreadFunc`
+ `load_file` = 8) habis diklaim batch6+batch7, jadi `lain` sekarang 0.

| Kategori | `d9fc4e2` | Sekarang | Byte sekarang |
|---|---:|---:|---:|
| fragmen `e843419@` | 27 | **27** | 216 |
| `__cxx_global_array_dtor` duplikat | 8 | **8** | 280 |
| gate-tail-skeleton | 36 | **33** | 1.112 |
| lain (mixer/opensl/NV/load_file) | 8 | **0** | 0 |
| **Total** | **79** | **68** | **1.608** |

- Fragmen: 27 baris Game/Other, masing-masing 8B, tanpa simbol asli untuk
  di-dlsym/A/B jujur (seluruh 27 fragmen ledger ada di sisa ini).
- Gdtor: dari 46 baris `__cxx_global_array_dtor*` ledger, 38 sudah terklaim
  qualified; sisa 8 = 7 baris nama bare `__cxx_global_array_dtor` (nama itu
  muncul 32× di ledger, jadi klaim bare ditolak `gen_includes.py`; hanya
  qualified yang sah) + 1 baris `__cxx_global_array_dtor.42` 0x2324E4
  (nama bersufiksnya unik, tetapi pasangan OSWrapperInt 2×128B ditolak
  header batch4: tidak ada badan rev terpetakan). Rincian: 2×128B
  Library/CRT + 6×4B (HUD/UI 2, Ped 2, Platform/Input 1, Vehicle 1).
- Gate-tail-skeleton: 33 baris forwarding/tail/dispatcher/gate/skeleton
  yang ditolak berulang di header batch (mis. `IdleThread` 4B tak pernah
  kembali, `CPlayerSkin::RenderFrontendSkinEdit` 284B selalu deref `[0x8]`,
  `CObject::CreateRwObject` tail PLT); terbesar `RenderFrontendSkinEdit`
  284B, sisanya ≤72B. Mengklaimnya apa adanya hanya membuktikan gate/tail,
  bukan badan — jangan dinaikkan melebihi buktinya.

Per subsystem (kolom `subsystem` ledger; `scope` game 66 + library 2):

| Subsystem | Baris | Byte |
|---|---:|---:|
| Game/Other | 27 | 216 |
| World/Streaming | 14 | 704 |
| RenderWare | 8 | 136 |
| Audio | 4 | 96 |
| Vehicle | 4 | 112 |
| Collision | 2 | 60 |
| HUD/UI | 2 | 8 |
| Library/CRT | 2 | 256 |
| Ped | 2 | 8 |
| Core/Math | 1 | 4 |
| Entity/Physics | 1 | 4 |
| Platform/Input | 1 | 4 |
| **Total** | **68** | **1.608** |

## Daftar persis 68 baris belum terklaim (TERAMATI, urut alamat ledger)

| # | Alamat | Ukuran (B) | Subsystem | Scope | Status | Kategori | Mangled | Demangled |
|---:|---|---:|---|---|---|---|---|---|
| 1 | 0x232464 | 128 | Library/CRT | library | reversed | __cxx_global_array_dtor duplikat | `__cxx_global_array_dtor` | `__cxx_global_array_dtor` |
| 2 | 0x2324E4 | 128 | Library/CRT | library | reversed | __cxx_global_array_dtor duplikat | `__cxx_global_array_dtor.42` | `__cxx_global_array_dtor.42` |
| 3 | 0x2329C4 | 4 | HUD/UI | game | reversed | __cxx_global_array_dtor duplikat | `__cxx_global_array_dtor` | `__cxx_global_array_dtor` |
| 4 | 0x232C34 | 4 | HUD/UI | game | reversed | __cxx_global_array_dtor duplikat | `__cxx_global_array_dtor` | `__cxx_global_array_dtor` |
| 5 | 0x2332A0 | 4 | Platform/Input | game | reversed | __cxx_global_array_dtor duplikat | `__cxx_global_array_dtor` | `__cxx_global_array_dtor` |
| 6 | 0x236B80 | 4 | Ped | game | reversed | __cxx_global_array_dtor duplikat | `__cxx_global_array_dtor` | `__cxx_global_array_dtor` |
| 7 | 0x237320 | 4 | Ped | game | reversed | __cxx_global_array_dtor duplikat | `__cxx_global_array_dtor` | `__cxx_global_array_dtor` |
| 8 | 0x238280 | 4 | Vehicle | game | reversed | __cxx_global_array_dtor duplikat | `__cxx_global_array_dtor` | `__cxx_global_array_dtor` |
| 9 | 0x2423DC | 12 | RenderWare | game | reversed | gate-tail-skeleton | `_Z25_rwOpenGLRasterRenderFastPvS_i` | `_rwOpenGLRasterRenderFast(void*, void*, int)` |
| 10 | 0x26150C | 4 | RenderWare | game | reversed | gate-tail-skeleton | `_Z24RQ_Command_rqSwapBuffersRPc` | `RQ_Command_rqSwapBuffers(char*&)` |
| 11 | 0x261510 | 12 | RenderWare | game | reversed | gate-tail-skeleton | `_Z24RQ_Command_rqDebugMarkerRPc` | `RQ_Command_rqDebugMarker(char*&)` |
| 12 | 0x26151C | 44 | RenderWare | game | reversed | gate-tail-skeleton | `_ZN18ES2RQShaderBinding5SetupEjPKc` | `ES2RQShaderBinding::Setup(unsigned int, char const*)` |
| 13 | 0x265434 | 4 | RenderWare | game | reversed | gate-tail-skeleton | `_Z21ES2BindActiveTexturesv` | `ES2BindActiveTextures()` |
| 14 | 0x26A2C4 | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@0046_00000460_24` | `e843419@0046_00000460_24` |
| 15 | 0x33546C | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@00b4_00000ac6_6bf0` | `e843419@00b4_00000ac6_6bf0` |
| 16 | 0x3622E4 | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@00cc_00000e3e_194` | `e843419@00cc_00000e3e_194` |
| 17 | 0x38B210 | 4 | RenderWare | game | reversed | gate-tail-skeleton | `_ZL30customCarPipelineSetupAtomicCBP8RpAtomicPv` | `customCarPipelineSetupAtomicCB(RpAtomic*, void*)` |
| 18 | 0x38B4FC | 36 | RenderWare | game | reversed | gate-tail-skeleton | `_ZN23CCustomBuildingRenderer10InitialiseEv` | `CCustomBuildingRenderer::Initialise()` |
| 19 | 0x38B520 | 20 | RenderWare | game | reversed | gate-tail-skeleton | `_ZN23CCustomBuildingRenderer8ShutdownEv` | `CCustomBuildingRenderer::Shutdown()` |
| 20 | 0x39B2A0 | 8 | World/Streaming | game | reversed | gate-tail-skeleton | `_ZN10CStreaming18RequestSpecialCharEiPKci` | `CStreaming::RequestSpecialChar(int, char const*, int)` |
| 21 | 0x39C3DC | 48 | Collision | game | reversed | gate-tail-skeleton | `_ZN10CCollision25SortOutCollisionAfterLoadEv` | `CCollision::SortOutCollisionAfterLoad()` |
| 22 | 0x3A3DB4 | 12 | Collision | game | reversed | gate-tail-skeleton | `_ZN16CCollisionPlugin12SetModelInfoEP15CClumpModelInfo` | `CCollisionPlugin::SetModelInfo(CClumpModelInfo*)` |
| 23 | 0x3E9884 | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@013b_0000203f_ef0` | `e843419@013b_0000203f_ef0` |
| 24 | 0x3E988C | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@013b_0000203f_1eec` | `e843419@013b_0000203f_1eec` |
| 25 | 0x3F7510 | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@0142_000020ae_6858` | `e843419@0142_000020ae_6858` |
| 26 | 0x3F7518 | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@0142_000020ae_858` | `e843419@0142_000020ae_858` |
| 27 | 0x403848 | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@0144_00002132_2e00` | `e843419@0144_00002132_2e00` |
| 28 | 0x423750 | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@014d_000021e8_2a6c` | `e843419@014d_000021e8_2a6c` |
| 29 | 0x42AB7C | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@014e_000022a9_3d18` | `e843419@014e_000022a9_3d18` |
| 30 | 0x431374 | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@0154_00002367_3fc` | `e843419@0154_00002367_3fc` |
| 31 | 0x44F04C | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@0163_000026ab_98` | `e843419@0163_000026ab_98` |
| 32 | 0x468930 | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@0176_00002957_19a0` | `e843419@0176_00002957_19a0` |
| 33 | 0x46D234 | 20 | Audio | game | reversed | gate-tail-skeleton | `_ZN16CAEAudioHardware13LoadSoundBankEts` | `CAEAudioHardware::LoadSoundBank(unsigned short, short)` |
| 34 | 0x46D368 | 20 | Audio | game | reversed | gate-tail-skeleton | `_ZN16CAEAudioHardware9LoadSoundEtts` | `CAEAudioHardware::LoadSound(unsigned short, unsigned short, short)` |
| 35 | 0x46D38C | 24 | Audio | game | reversed | gate-tail-skeleton | `_ZN16CAEAudioHardware9PlayTrackEjijcbb` | `CAEAudioHardware::PlayTrack(unsigned int, int, unsigned int, char, bool, bool)` |
| 36 | 0x46D3A4 | 32 | Audio | game | reversed | gate-tail-skeleton | `_ZN16CAEAudioHardware18StartTrackPlaybackEv` | `CAEAudioHardware::StartTrackPlayback()` |
| 37 | 0x49C064 | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@01a1_00002c28_424` | `e843419@01a1_00002c28_424` |
| 38 | 0x4C0D1C | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@01a7_00002c7d_8168` | `e843419@01a7_00002c7d_8168` |
| 39 | 0x4CEF10 | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@01af_00002d10_299c` | `e843419@01af_00002d10_299c` |
| 40 | 0x4D7B84 | 4 | Core/Math | game | reversed | gate-tail-skeleton | `_Z10IdleThreadPv` | `IdleThread(void*)` |
| 41 | 0x4EC508 | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@01c1_00002e57_c94` | `e843419@01c1_00002e57_c94` |
| 42 | 0x5297AC | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@01de_00003046_5eec` | `e843419@01de_00003046_5eec` |
| 43 | 0x52BB88 | 64 | World/Streaming | game | reversed | gate-tail-skeleton | `_ZN10Interior_c7FurnishEv` | `Interior_c::Furnish()` |
| 44 | 0x53C74C | 4 | Entity/Physics | game | reversed | gate-tail-skeleton | `_ZN7CObject14CreateRwObjectEv` | `CObject::CreateRwObject()` |
| 45 | 0x5837F0 | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@023d_000035ea_1464` | `e843419@023d_000035ea_1464` |
| 46 | 0x5837F8 | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@023d_000035ea_460` | `e843419@023d_000035ea_460` |
| 47 | 0x5C89A0 | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@0252_00003c34_3458` | `e843419@0252_00003c34_3458` |
| 48 | 0x60886C | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@0262_00004126_7860` | `e843419@0262_00004126_7860` |
| 49 | 0x608874 | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@0262_00004126_8860` | `e843419@0262_00004126_8860` |
| 50 | 0x689748 | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@027b_00004be1_6c10` | `e843419@027b_00004be1_6c10` |
| 51 | 0x696D5C | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@0286_00004d3f_18a0` | `e843419@0286_00004d3f_18a0` |
| 52 | 0x6B5F28 | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@028d_00004ed8_6f78` | `e843419@028d_00004ed8_6f78` |
| 53 | 0x6BB94C | 72 | Vehicle | game | reversed | gate-tail-skeleton | `_ZN11CWaterLevel20HandleBeachToysStuffEv` | `CWaterLevel::HandleBeachToysStuff()` |
| 54 | 0x6BFAC8 | 4 | Vehicle | game | reversed | gate-tail-skeleton | `_ZN11CWaterLevel22RenderTransparentWaterEv` | `CWaterLevel::RenderTransparentWater()` |
| 55 | 0x6BFF48 | 32 | Vehicle | game | reversed | gate-tail-skeleton | `_ZN11CWaterLevel24ChangeWaterConfigurationEi` | `CWaterLevel::ChangeWaterConfiguration(int)` |
| 56 | 0x6C896C | 56 | World/Streaming | game | reversed | gate-tail-skeleton | `_ZL19SetCustomCarPlateCBP8RpAtomicPv` | `SetCustomCarPlateCB(RpAtomic*, void*)` |
| 57 | 0x6C89E4 | 52 | World/Streaming | game | reversed | gate-tail-skeleton | `_ZL31SetCustomCarPlateAfterUpgradeCBP8RpAtomicPv` | `SetCustomCarPlateAfterUpgradeCB(RpAtomic*, void*)` |
| 58 | 0x6CA4D4 | 4 | World/Streaming | game | reversed | gate-tail-skeleton | `_ZN13CMovingThings19Render_BeforeCloudsEv` | `CMovingThings::Render_BeforeClouds()` |
| 59 | 0x6CF214 | 8 | Game/Other | game | reversed | fragmen e843419@ | `e843419@029f_00005073_3b10` | `e843419@029f_00005073_3b10` |
| 60 | 0x6D59B4 | 16 | World/Streaming | game | reversed | gate-tail-skeleton | `_ZN11CPlayerSkin8ShutdownEv` | `CPlayerSkin::Shutdown()` |
| 61 | 0x6D5A64 | 284 | World/Streaming | game | reversed | gate-tail-skeleton | `_ZN11CPlayerSkin22RenderFrontendSkinEditEv` | `CPlayerSkin::RenderFrontendSkinEdit()` |
| 62 | 0x6D68C0 | 40 | World/Streaming | game | reversed | gate-tail-skeleton | `_ZN12CPostEffects23RasterCreatePostEffectsE6RwRect` | `CPostEffects::RasterCreatePostEffects(RwRect)` |
| 63 | 0x6D6E30 | 4 | World/Streaming | game | reversed | gate-tail-skeleton | `_ZN12CPostEffects10InitialiseEv` | `CPostEffects::Initialise()` |
| 64 | 0x6DADC0 | 40 | World/Streaming | game | reversed | gate-tail-skeleton | `_ZN12CPostEffects20NightVisionSetLightsEv` | `CPostEffects::NightVisionSetLights()` |
| 65 | 0x6DAF3C | 40 | World/Streaming | game | reversed | gate-tail-skeleton | `_ZN12CPostEffects37InfraredVisionSetLightsForHeatObjectsEv` | `CPostEffects::InfraredVisionSetLightsForHeatObjects()` |
| 66 | 0x6DB020 | 40 | World/Streaming | game | reversed | gate-tail-skeleton | `_ZN12CPostEffects41InfraredVisionRestoreLightsForHeatObjectsEv` | `CPostEffects::InfraredVisionRestoreLightsForHeatObjects()` |
| 67 | 0x6DB048 | 40 | World/Streaming | game | reversed | gate-tail-skeleton | `_ZN12CPostEffects40InfraredVisionSetLightsForDefaultObjectsEv` | `CPostEffects::InfraredVisionSetLightsForDefaultObjects()` |
| 68 | 0x6E7958 | 16 | World/Streaming | game | reversed | gate-tail-skeleton | `_Z19RemoveRefsForAtomicP7RpClump` | `RemoveRefsForAtomic(RpClump*)` |

## Kesimpulan

- Sisa belum terklaim di HEAD `54b569f` **persis 68 baris/1.608B**, terbukti
  dua jalan: hitung ulang langsung (18.265 − 18.197) dan rekonsiliasi
  79 (`d9fc4e2`) − 5 (batch6) − 6 (batch7).
- Tidak ada lagi kategori `lain`: seluruh sisa adalah 27 fragmen +
  8 gdtor duplikat + 33 gate-tail-skeleton. Adapter rutin atas sisa ini
  tidak ada yang jujur tanpa kebijakan/infra baru (qualified gdtor dengan
  badan rev terpetakan, atau penerimaan bukti gate/tail) — keputusan
  koordinator/Farhan, bukan gelombang adapter biasa.
- Kenaikan verified berikutnya hanya dari 5.561 klaim belum-verified yang
  sudah terdaftar (plafon 18.197/99,63%), dan itu pun BELUM TERBUKTI
  sampai run A/B perangkat; audit ini tidak mengubah verified (12.636).
