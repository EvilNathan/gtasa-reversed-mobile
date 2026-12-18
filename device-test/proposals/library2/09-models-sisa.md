# Proposal adapter A/B — library2 slice 09: Models sisa

Status: DRAFT proposal (respawn slice yang dulu error 429).
Draft kode: `09-models-sisa.cpp`.

## Cakupan (TERAMATI)

`subsystem=Models`, `status != verified`: **85 fungsi**
(VehicleModelInfo.cpp 51, ClumpModelInfo.cpp 13,
PedWeaponTimeModelInfo.cpp 11, BaseModelInfo.cpp 6,
ModelInfo.cpp 4). Nol diklaim `DT_TEST` existing;
test_models_misc.cpp secara eksplisit menyisakan jalur RW/render/
rand ini.

| Kelas | Jumlah |
|---|---:|
| langsung | 13 |
| parsial | 58 |
| tidak | 14 |

## Definisi kelas

- **langsung** — A/B di harness sekarang (fork-per-case): badan utama
  dijalankan kedua sisi dengan fixture adapter (buffer crafted, fake
  pool/global di-seed + restore, fake JNIEnv argumen-eksplisit,
  tmpfile, srand identik), output/efek dibandingkan. Hanya kelas ini
  yang masuk daftar `DT_TEST` draft; simbol klaim benar-benar
  dipanggil di badan case.
- **parsial** — hanya sub-jalur (guard/empty-state/taskType tertentu)
  atau butuh fake JavaVM/global Java, file/APK/TXD, pohon RW, atau
  state world/player yang tak bisa disamakan jujur. **Tidak** boleh
  naik `verified` dari bukti ini saja (preseden integrator wave20:
  parsial dipangkas dari daftar klaim).
- **tidak** — trap, main/event loop, atau inti perilaku butuh state
  hidup (ped/vehicle/world/anim/RW skin) sehingga A/B isolasi tidak
  bermakna meski fork menahan crash.

Label: TERAMATI = dibaca dari ledger/source/harness di disk;
INFERENSI/BELUM TERBUKTI ditandai. Draft belum di-build/dijalankan
di perangkat; tidak ada file bersama/ledger/source disentuh.

## Fakta yang menentukan klasifikasi (TERAMATI)

1. Langsung: matematika/field murni — ChooseComponent keluarga
   (rand di-reseed identik; RandFraction=(rand()&0xFFFF)/65536),
   GetMaximumNumberOfPassengers (seed ms_modelInfoPtrs + byte
   handling mod_HandlingManager; modelId -1 tidak diuji karena
   asli membaca ptrs[-1] dulu), callback material/atomic field
   (alpha byte +0x0B, objectFlags +0x02, plugin id di offset
   ter-seed), SetupLightFlags (byte vehicle +0x720 ->
   ms_lightsOn[4] sweep 256).
2. Parsial: callback pohon RwFrame (Find/Fill/GetFrame*) butuh
   layout frame + plugin offset node-name/hierarchy yang belum
   difabrikasi jujur di draft ini; SetClump/SetAtomicRendererCB/
   env-map/TXD/accelerator-file hanya sub-jalur crafted.
3. Tidak: 9 D0 4-byte trap; Animate/CreateHitColModelSkinned,
   CreateInstance, PreprocessHierarchy (clump/skin/hierarchy RW
   hidup).
4. Risiko draft: `MoveObjectsCB` hanya lane frame +0x08 yang
   dibandingkan (link list RW RpAtomicSetFrame tidak diklaim);
   simbol global ms_compsToUse/ms_lightsOn/plugin-offset harus
   ter-dlsym kedua sisi, bila tidak case gagal tercatat.

## Tabel klasifikasi (85)

| Fungsi | Alamat | Ukuran | Kelas | Alasan |
|---|---|---:|---|---|
| `AttachAtomicsFromListCB(RpAtomic*, void*)` | 0x45D798 | 116 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CAtomicModelInfo::SetAtomic(RpAtomic*)` | 0x45AA6C | 264 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CAtomicModelInfo::~CAtomicModelInfo()` | 0x45B374 | 4 | tidak | D0 4-byte trap, atau skin/clump-instance/hierarchy RW hidup yang tak bisa difabrikasi jujur di harness |
| `CBaseModelInfo::~CBaseModelInfo()` | 0x45B710 | 4 | tidak | D0 4-byte trap, atau skin/clump-instance/hierarchy RW hidup yang tak bisa difabrikasi jujur di harness |
| `CClumpModelInfo::FillFrameArray(RpClump*, RwFrame**)` | 0x45BEAC | 28 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CClumpModelInfo::FillFrameArrayCB(RwFrame*, void*)` | 0x45BDF4 | 76 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CClumpModelInfo::FindFrameFromIdCB(RwFrame*, void*)` | 0x45BD90 | 100 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CClumpModelInfo::FindFrameFromNameCB(RwFrame*, void*)` | 0x45BCAC | 108 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CClumpModelInfo::FindFrameFromNameWithoutIdCB(RwFrame*, void*)` | 0x45BD18 | 120 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CClumpModelInfo::GetFrameFromId(RpClump*, int)` | 0x45BE40 | 56 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CClumpModelInfo::GetFrameFromName(RpClump*, char const*)` | 0x45BE78 | 52 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CClumpModelInfo::SetAtomicRendererCB(RpAtomic*, void*)` | 0x45BC88 | 36 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CClumpModelInfo::SetClump(RpClump*)` | 0x45B7F8 | 524 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CClumpModelInfo::SetFrameIds(RwObjectNameIdAssocation*)` | 0x45BEC8 | 128 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CClumpModelInfo::~CClumpModelInfo()` | 0x45BF48 | 4 | tidak | D0 4-byte trap, atau skin/clump-instance/hierarchy RW hidup yang tak bisa difabrikasi jujur di harness |
| `CDamageAtomicModelInfo::SetDamagedAtomic(RpAtomic*)` | 0x45B164 | 92 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CDamageAtomicModelInfo::~CDamageAtomicModelInfo()` | 0x45B3B4 | 4 | tidak | D0 4-byte trap, atau skin/clump-instance/hierarchy RW hidup yang tak bisa difabrikasi jujur di harness |
| `CLodAtomicModelInfo::~CLodAtomicModelInfo()` | 0x45BF70 | 4 | tidak | D0 4-byte trap, atau skin/clump-instance/hierarchy RW hidup yang tak bisa difabrikasi jujur di harness |
| `CLodTimeModelInfo::~CLodTimeModelInfo()` | 0x45D1B4 | 4 | tidak | D0 4-byte trap, atau skin/clump-instance/hierarchy RW hidup yang tak bisa difabrikasi jujur di harness |
| `CModelInfoAccelerator::Begin(char*)` | 0x45D3FC | 156 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CModelInfoAccelerator::End(char*)` | 0x45D498 | 124 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CModelInfoAccelerator::EndOfLoadPhase()` | 0x45D2AC | 92 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CModelInfoAccelerator::GetModelInfoIdFile()` | 0x45D1F4 | 136 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CPedModelInfo::AnimatePedColModelSkinned(RpClump*)` | 0x45D8D0 | 520 | tidak | D0 4-byte trap, atau skin/clump-instance/hierarchy RW hidup yang tak bisa difabrikasi jujur di harness |
| `CPedModelInfo::AnimatePedColModelSkinnedWorld(RpClump*)` | 0x45DAD8 | 376 | tidak | D0 4-byte trap, atau skin/clump-instance/hierarchy RW hidup yang tak bisa difabrikasi jujur di harness |
| `CPedModelInfo::CreateHitColModelSkinned(RpClump*)` | 0x45D578 | 460 | tidak | D0 4-byte trap, atau skin/clump-instance/hierarchy RW hidup yang tak bisa difabrikasi jujur di harness |
| `CPedModelInfo::SetClump(RpClump*)` | 0x45D514 | 100 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CPedModelInfo::~CPedModelInfo()` | 0x45DCE4 | 72 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CTimeModelInfo::~CTimeModelInfo()` | 0x45D1A0 | 4 | tidak | D0 4-byte trap, atau skin/clump-instance/hierarchy RW hidup yang tak bisa difabrikasi jujur di harness |
| `CVehicleModelInfo::ChooseComponent()` | 0x45EEDC | 288 | langsung | lihat desain adapter draft |
| `CVehicleModelInfo::ChooseSecondComponent()` | 0x45EFFC | 360 | langsung | lihat desain adapter draft |
| `CVehicleModelInfo::ClearAtomicFlagCB(RwObject*, void*)` | 0x45F97C | 36 | langsung | lihat desain adapter draft |
| `CVehicleModelInfo::CollapseFramesCB(RwFrame*, void*)` | 0x45F2E4 | 80 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::CreateInstance()` | 0x45ECD0 | 524 | tidak | D0 4-byte trap, atau skin/clump-instance/hierarchy RW hidup yang tak bisa difabrikasi jujur di harness |
| `CVehicleModelInfo::DisableEnvMap()` | 0x45F19C | 28 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::FindEditableMaterialList()` | 0x45EAEC | 344 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::FindTextureCB(char const*)` | 0x45DED0 | 48 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::GetEditableMaterialListCB(RpAtomic*, void*)` | 0x46049C | 56 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::GetEditableMaterialListCB(RpMaterial*, void*)` | 0x460434 | 104 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::GetMatFXEffectMaterialCB(RpMaterial*, void*)` | 0x460800 | 60 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::GetMaximumNumberOfPassengersFromNumberOfDoors(int)` | 0x46092C | 344 | langsung | lihat desain adapter draft |
| `CVehicleModelInfo::GetOriginalCompPosition(CVector&, int)` | 0x45FC40 | 72 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::GetWheelPosn(int, CVector&, bool)` | 0x45FB68 | 216 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::HasAlphaMaterialCB(RpMaterial*, void*)` | 0x45F400 | 28 | langsung | lihat desain adapter draft |
| `CVehicleModelInfo::HideAllComponentsAtomicCB(RpAtomic*, void*)` | 0x45F3C4 | 60 | langsung | lihat desain adapter draft |
| `CVehicleModelInfo::HideDamagedAtomicCB(RpAtomic*, void*)` | 0x45F358 | 108 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::LoadEnvironmentMaps()` | 0x46075C | 100 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::MoveObjectsCB(RwObject*, void*)` | 0x45F334 | 36 | langsung | lihat desain adapter draft |
| `CVehicleModelInfo::PreprocessHierarchy()` | 0x45E3B0 | 1508 | tidak | D0 4-byte trap, atau skin/clump-instance/hierarchy RW hidup yang tak bisa difabrikasi jujur di harness |
| `CVehicleModelInfo::ReduceMaterialsInVehicle()` | 0x45E994 | 344 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::SetAtomicFlagCB(RwObject*, void*)` | 0x45F958 | 36 | langsung | lihat desain adapter draft |
| `CVehicleModelInfo::SetAtomicRenderCallbacks()` | 0x45E2A8 | 140 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::SetAtomicRendererCB(RpAtomic*, void*)` | 0x45F41C | 240 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::SetAtomicRendererCB_BigVehicle(RpAtomic*, void*)` | 0x45F63C | 212 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::SetAtomicRendererCB_Boat(RpAtomic*, void*)` | 0x45F710 | 244 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::SetAtomicRendererCB_Heli(RpAtomic*, void*)` | 0x45F804 | 128 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::SetAtomicRendererCB_RealHeli(RpAtomic*, void*)` | 0x45F50C | 304 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::SetAtomicRendererCB_Train(RpAtomic*, void*)` | 0x45F884 | 212 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::SetCarCustomPlate()` | 0x45EC44 | 140 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::SetClump(RpClump*)` | 0x45E07C | 556 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::SetEditableMaterials(RpClump*)` | 0x4603B0 | 60 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::SetEditableMaterialsCB(RpAtomic*, void*)` | 0x460350 | 96 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::SetEditableMaterialsCB(RpMaterial*, void*)` | 0x460010 | 752 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::SetEnvMapCoeff(float)` | 0x45F1B8 | 40 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::SetEnvMapCoeffAtomicCB(RpAtomic*, void*)` | 0x45F1E0 | 56 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::SetEnvMapCoeffCB(RpMaterial*, void*)` | 0x4608B8 | 72 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::SetEnvironmentMapAtomicCB(RpAtomic*, void*)` | 0x45F164 | 56 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::SetEnvironmentMapCB(RpMaterial*, void*)` | 0x46083C | 124 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::SetRenderPipelines()` | 0x45E334 | 124 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::SetRenderPipelinesCB(RpAtomic*, void*)` | 0x460900 | 4 | langsung | lihat desain adapter draft |
| `CVehicleModelInfo::SetVehicleComponentFlags(RwFrame*, unsigned int)` | 0x45F9E8 | 384 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::SetupLightFlags(CVehicle*)` | 0x460AFC | 48 | langsung | lihat desain adapter draft |
| `CVehicleModelInfo::ShutdownEnvironmentMaps()` | 0x4607C0 | 64 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::StopUsingCommonVehicleTexDicationary()` | 0x45DF28 | 40 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::UseCommonVehicleTexDicationary()` | 0x45DF00 | 40 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CVehicleModelInfo::~CVehicleModelInfo()` | 0x460B2C | 4 | tidak | D0 4-byte trap, atau skin/clump-instance/hierarchy RW hidup yang tak bisa difabrikasi jujur di harness |
| `CWeaponModelInfo::SetClump(RpClump*)` | 0x460BA0 | 124 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `CWeaponModelInfo::~CWeaponModelInfo()` | 0x460C1C | 4 | tidak | D0 4-byte trap, atau skin/clump-instance/hierarchy RW hidup yang tak bisa difabrikasi jujur di harness |
| `ChooseComponent(int, int)` | 0x45FEA4 | 336 | langsung | lihat desain adapter draft |
| `FindPedFrameFromNameCB(RwFrame*, void*)` | 0x45D81C | 112 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `GetOkAndDamagedAtomicCB(RwObject*, void*)` | 0x45F9A0 | 72 | langsung | lihat desain adapter draft |
| `RemoveWindowAlphaCB(RpMaterial*, void*)` | 0x460300 | 80 | langsung | lihat desain adapter draft |
| `SetAtomicPipeCB(RpAtomic*, void*)` | 0x45BA04 | 72 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `SetHierarchyForSkinAtomic(RpAtomic*, void*)` | 0x45BA4C | 72 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |
| `UseReducedMaterialListCB(RpAtomic*, void*)` | 0x460A84 | 120 | parsial | butuh pohon RwFrame/clump/material RW + plugin offset (node-name/hierarchy/visibility/MatFX) atau TXD/file: hanya sub-jalur crafted yang terisolasi |

