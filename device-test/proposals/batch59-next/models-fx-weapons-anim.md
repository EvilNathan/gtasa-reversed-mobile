# Batch59-next: MODELS + FX + WEAPONS + ANIMATION (pemetaan)

Basis: HEAD `6a89b52` (batch57, verified 15.566/18.265).
Tree kotor batch58 (22 file, hud/vehicle/ped/coremath/
library) TIDAK dihitung di sini. Read-only: tidak ada
edit source/test/ledger, tidak commit, tidak perangkat.
Tidak ada klaim verified; verified hanya dari rerun A/B
perangkat oleh integrator.

Sisa `reversed` (belum verified) dari `docs/PROGRESS.md`
+ `ledger/functions-arm64.csv`, cocok persis tugas:
Models 47/223, FX 44/437, Weapons 43/101,
Animation 22/277. Total 156 baris (155 nama unik:
`__cxx_global_array_dtor` 2 baris Weapons).

## Fakta kunci (TERAMATI)

- Ke-156 simbol TIDAK PERNAH pass di seluruh jsonl
  `~/workspace/gtasa-results/**` (scan semua run).
  Status terakhir per simbol: Models fail 22/crash 25;
  FX fail 2/crash 42; Weapons fail 29/crash 12/
  belum-pernah-run 2 (gdtor); Animation fail 2/crash 20.
- Adapter/case SUDAH ADA untuk 154/156 baris
  (`cases.inc` 15.232 case): Models 47 case/47 simbol,
  FX 44/44, Weapons 41/43, Animation 42 case-ref/22
  simbol. Jadi ini bukan pekerjaan klaim baru, melainkan
  perbaikan fixture/adapter + fix source pada case lama.
- Models/FX/Weapons tepat 1 case per simbol, TANPA
  varian mode (beda hud/vehicle/ped yang sudah mode
  14-20). Animation punya varian `_v`, keduanya crash.
- Grup Models/FX/Animation TIDAK ikut rerun 12-grup
  batch48-57. Hasil terakhirnya basi: Models+FX
  2026-12-19 (`58cd5be`/`batch34`), Animation
  batch44/45 (549 pass/79 crash/8 fail dari 636 —
  grup sehat, 20 sisa ini crash di tengah grup sehat).
  Weapons sebagian hidup di batch2/3/4 (23 simbol,
  fail 11/crash 12 di batch57, identik batch55-57:
  tidak ada yang bergerak 3 batch).
- Konsekuensi: batch59 wajib menambah grup rerun
  `models wave25 wave31 wave57 wave58 wave80 wave86
  wave88 wave89 wave90 wave91 wave98 wave108 wave126
  wave130 wave131 wave132 wave133 wave134 wave135
  wave162 fx10 fclass weapon_ai animation_wave15
  batch_small batch2_small` (atau subset per cluster
  yang dikerjakan), kalau tidak fix apa pun tidak
  terukur. Ini keputusan integrator, bukan worker.

## Cluster + adapter + fix

### FX 44 — leverage tertinggi, kerjakan pertama

| Cluster | n | Adapter sekarang | Status terakhir | Fix yang dibutuhkan |
|---|---:|---|---|---|
| FxInfo*::Load thunk 8B (+FxInfoSize 24B) | 31 | `test_wave31.cpp` 4 case multi-simbol `w31_fx_info_load_1..4`, fixture bersama `runInfoLoad` | semua crash | Satu akar fixture bersama (INFERENSI: handle file/pool `g_fxMan+0x100`/`FxInterpInfo::Load` sink belum termodel; badan rev cuma tail-call `m_interpInfo.Load(file)`). Perbaiki fixture sekali -> 31 simbol. Pecah case per simbol/varian supaya 1 crash tidak memveto 7 simbol lain. |
| FxInterpInfo*::Load (Float/U255/32/255) | 4 | 1 case `w31_fx_interp_load` multi | crash | Sama: model baca file (count/keys) di fixture; ini dependensi cluster di atas, kerjakan bersamanya. |
| Load komposit: FxPrimBP/FxEmitterBP/FxInfoManager/FxSystemBP/LoadFxSystemBP | 5 | `w31_fx_prim_emitter_infomgr_load`, `w31_fx_systembp_load` multi | crash | Sesudah interp beres: seeding stream BP (nama/tekstur/kind) + pecah case. Badan besar (204-2.484B), jangan duluan. |
| FxManager LoadFxProject/FreeUpParticle | 2 | `wave80 w80_load_fx`, `fx10 w21_fx_free_up_particle` | fail GOT `FxSystemBP_c::Load`; crash | GOT-sink pola Models di bawah; FreeUpParticle seeding list partikel. |
| FxEmitterBP Render/RenderHeatHaze (3.700+2.284B) | 2 | `wave91/wave90` | fail GOT `RenderHeatHaze`; crash | Terakhir: render/RW-state live, GOT self-sink. Risiko tertinggi, hasil 2. |

### MODELS 47 — GOT data + pecah case multi

| Cluster | n | Adapter sekarang | Status terakhir | Fix yang dibutuhkan |
|---|---:|---|---|---|
| Env-map/TXD GOT: DisableEnvMap, SetEnvMapCoeff(+AtomicCB/+CB), SetEnvironmentMapAtomicCB/CB, ShutdownEnvironmentMaps, SetEditableMaterials, Use/StopUsingCommonVehicleTexDicationary | 10 | `test_wave57/58/131.cpp`, `fclass models_common_texd`; perekam GOT `findGotSlots(anchor=DisableEnvMap)` | fail `slot GOT data orig _ZL19pMatFxIdentityFrame` / `gStoredMaterials` / rev `RpMatFXMaterialSetEnvMapCoefficient` / `FindTextureCB` | Akar adapter, bukan badan: slot data static orig (`_ZL...`) dan nama rev tidak ketemu dari anchor tunggal. Fix: kandidat nama + anchor per fungsi (pola hud mode-20 batch58), atau ekspor global rev. Satu fix adapter -> sampai 10 simbol. |
| Callback kecil: `models_material_atomic_cb` 9 simbol (Clear/SetAtomicFlagCB, HasAlpha, HideAll, MoveObjects, SetRenderPipelinesCB 4B, SetupLightFlags, GetOkAndDamaged, RemoveWindowAlpha) + GetMaximumNumberOfPassengers | 10 | `test_wave25.cpp` 1 case 9-simbol + 1 case | semua crash | Pecah jadi case per simbol dulu (crash pertama menyembunyikan 8 sisanya), lalu seeding plugin-offset/material/atomic per callback. Badan 4-344B, murni — kandidat pass cepat sesudah pecah. |
| Editable-material CB: GetEditableMaterialListCB atomic+material, GetMatFXEffectMaterialCB | 3 | wave57/58 | crash | Seeding stored-material cursor + material fabrikasi; gabung lane GOT di atas. |
| Renderer CB: SetAtomicRendererCB + BigVehicle/Boat/RealHeli/Train, SetRenderPipelines, SetAtomicRenderCallbacks | 7 | wave133/134/135, batch2_small, batch_small | crash 5, fail log-divergensi 2 | Seeding atomic/geometry/material + label callback; fail = urutan sink fabrikasi, cek source vs disasm. |
| Clump/hierarchy besar: CVehicleModelInfo SetClump/PreprocessHierarchy (1.508B)/CreateInstance/ReduceMaterials/FindEditableMaterialList/SetEditableMaterialsCB (752B)/SetCarCustomPlate/SetVehicleComponentFlags/GetWheelPosn | 9 | batch2_small/batch_small/wave132 | crash 3, fail 6 (`model absen dilanggar: asing`, log beda) | Fixture clump/frame/material utuh; fail `asing` = model-check adapter, bukan bukti badan salah. Urutan sesudah cluster kecil. |
| Ped/clump/weapon model: CClumpModelInfo::SetClump, SetAtomicPipeCB, FindPedFrameFromNameCB, CPedModelInfo SetClump/CreateHit/AnimateSkinned/AnimateWorld, CWeaponModelInfo::SetClump | 8 | wave59/98/108/126/130 | crash 4, fail 4 (pipe-cb absen, transform-points beda, prefix nama) | Seeding clump skinned + col-model; FindPedFrame fail-nya spesifik (diff prefix) — cek source dulu, murah. |

### ANIMATION 22 — grup sehat, crash per cluster

| Cluster | n | Adapter sekarang | Status terakhir | Fix yang dibutuhkan |
|---|---:|---|---|---|
| CMemoryHeap MoveHeapBlock/WhereShouldMemoryMove/MoveMemory x2 | 4 | `test_wave15_anim.cpp` entry-table `anim_w15_heap_*` (+`_v`) | crash 18x run | Paling murni: seeding heap block desc/free-list fabrikasi. Kerjakan pertama di Animation. |
| Dtor: CAnimBlendAssociation::~, CAnimatedBuilding::~ | 2 | batch_small `bs_canim_assoc_d0`, `bs_canimated_building_d0` | fail log (removeAnimBlockRef id -3; entityDtor hash) | Kecil (120/100B): seeding refcount/id valid + cek urutan dtor source. |
| CAnimManager LoadAnimFiles/LoadAnimFile x2 + CreateAssociations | 4 | `anim_w15_manager_29/57/58/59` | crash | Model file/stream (RwStream, daftar nama) + global anim-block; LoadAnimFile stream 4.004B terakhir di cluster ini. |
| CCutsceneMgr 12: LoadCutsceneData + preload (3.236B)/loading/postload/overlay, CreateCutsceneObject, AttachObjectToBone, BuildCutscenePlayer, Skip/Finish, LoadEverything/RemoveEverything | 12 | `anim_w15_cutscene_*` | crash semua | Seeding global cutscene (objek/player/file) per fungsi; mulai dari yang kecil (BuildCutscenePlayer 68B, AttachObjectToBone 72B, LoadCutsceneData 112B), preload terakhir. Butuh mode/varian baru di entry-table, bukan case baru. |

### WEAPONS 43 — badan terbesar, sink-log divergensi

Total 50.856B (Models 10.076, FX 14.116, Animation
12.244). Fail-nya kebanyakan log sink beda urutan/isi,
artinya campuran fix source (urutan panggilan orig)
dan model fixture — harus dibedakan per simbol dari
disasm, jangan asal sesuaikan fixture ke rev.

| Cluster | n | Adapter sekarang | Status terakhir | Fix yang dibutuhkan |
|---|---:|---|---|---|
| Aim/target murni: TargetWeaponRangeMultiplier, Evaluate/PickTargetForHeatSeeking, SetUpPelletCol, ProcessLineOfSight, LaserScopeDot | 6 | `weapon_ai weapon_pure` (4 simbol 1 case), wave162, batch laser | fail semua; 4 simbol berbagi firstFail sama `SetUpPelletCol matrix @6 orig=00 rev=80` | Pecah `weapon_pure`; satu diff matrix itu kemungkinan 1 fix source/fixture untuk 4 simbol. Mulai dari sini. |
| Aim crash: DoDoomAiming, DoTankDoomAiming, DoDriveByAutoAiming, FindNearestTargetEntityWithScreenCoors | 4 | `batch2 b2_weapon_aim` 1 case 4-simbol | crash 18x run | Pecah case, seeding ped/vehicle/camera per fungsi. |
| Vehicle guns: DoDriveByShootings, DoFixedMachineGuns, FireFixedMachineGuns | 3 | batch4 | fail log (`FindObjectsInRange` asing, state hash) | Hati-hati tabrakan: badan di `Vehicle.cpp` yang sedang disentuh worker vehicle batch58. Tunggu batch58 mendarat. |
| Projectile/explosion/bullet/shot: Add/Update/Remove x4 ProjectileInfo, BulletInfo::Update, Explosion Add/Update, ShotInfo::Update | 10 | batch3/batch/wave86/88/89/90 | crash 2 (Add/Update), fail 8 (GOT `gaShotInfo`, audio-event, InflictDamage arg) | Seeding array global (projectile/shot/bullet) + GOT data; Remove* fail `asing` = model-check. |
| Fire family: Fire, FireInstantHit (5.772B), FireSniper, FireM16_1stPerson, FireProjectile, FireAreaEffect, FireFromCar, FireInstantHitFromCar(+2), TakePhotograph, Update, FireOneInstantHitRound | 12 | batch2/3, wave81 | fail 8, crash 4; pola `orig GetWeaponSkill vs rev GetTaskUseGun`, `model hilang: AddBullet/FindObjectsInRange` | Terakhir & termahal: urutan sink orig vs rev per fungsi (fix source Weapon.cpp) + seeding ped/weapon-info/world. Satu-satu, jangan batch. |
| Impact/effect: DoBulletImpact, GenerateDamageEvent, CheckForShootingVehicleOccupant, AddGunshell, DoWeaponEffect, CWeaponEffects::Render | 6 | batch3/batch/wave90 | crash 3, fail 3 | Sesudah fire family (dependensi sink sama). Render 3.508B paling akhir. |
| `__cxx_global_array_dtor` 0x239EEC + 0x239F08 (4B bare-ret) | 2 | TIDAK ada case (nama duplikat) | belum pernah run | Klaim qualified `mangled@0xADDR` pola `test_batch8_gdtor.cpp`/wave30 bare-ret. Murah, tapi 2 simbol saja; jangan dahulukan. |

## Urutan usulan batch59 (per worker slice)

1. FX fixture `runInfoLoad` + interp (35 simbol
   berpotensi dari 1-2 akar) — yield/simbol tertinggi.
2. Models GOT-data adapter (10) + pecah
   `models_material_atomic_cb` (10) — adapter murni,
   badan kecil.
3. Animation heap (4) + dtor (2), lalu cutscene kecil.
4. Weapons pecah `weapon_pure`/`b2_weapon_aim` (10)
   + diff matrix SetUpPelletCol.
5. Sisa besar (Models clump/hierarchy, FX komposit/
   render, Animation preload/LoadAnimFile stream,
   Weapons fire/impact/render) — satu cluster per
   batch, sesudah 1-4 membuktikan grup rerun jalan.

Syarat integrator sebelum worker mulai: grup rerun
di atas masuk daftar rerun batch59 (tanpa itu hasil
tidak terukur, seperti batch48-57), dan slice Weapons
vehicle-guns menunggu Vehicle.cpp batch58 mendarat.
Estimasi jujur: BELUM TERBUKTI berapa yang pass —
semua status di atas dari run basi 19 Des (Models/FX)
atau grup yang tidak bergerak (Weapons); fix pertama
di tiap cluster adalah probe, bukan janji angka.
