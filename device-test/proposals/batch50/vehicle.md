# Batch50 vehicle

Basis: HEAD `1e15657`, verified 15.271/18.265.
Batch49: `vehicle_wave14` 336 pass / 75 fail / 583 crash
(994 case). Tidak ada klaim verified di sini; verified
hanya dari rerun A/B di perangkat oleh integrator
sesudah regen `cases.inc`. `libGTASA.so` lokal yang
dibaca untuk disasm ber-hash `ab39a4ce...`, bukan target
terkunci `12527bfd...`; target tidak diubah dari slice
ini. Tidak ada run perangkat/commit/push dari slice ini;
syntax-check host saja (di bawah).

## Triase batch49 (TERAMATI dari jsonl)

- 994 case: base 330 (208 pass/12 fail/110 crash),
  `_v` 146 (24/11/111), `_w` 133 (11/11/111),
  `_x` 165 (44/13/108), `_y` 48 (23/6/19),
  `_z` 106 (22/21/63), `_aa` 65 (3/1/61), plus case
  grup `veh_w14_5` pass. Per simbol `e<indeks>`:
  404 entry terdaftar, 281 all-pass, 24 pass-tapi-
  terveto varian non-pass, 99 belum pernah pass
  (case grup membuat total grup 405/282 all-pass).
- Mode 6 (`_aa`) hanya membuka 3 simbol: e56
  `SetupDamageAfterLoad`, e71 `CBike::BurstTyre`,
  e305 `SetTransmissionRotation` pass; e297
  `SetComponentRotation` fail (2 failure, diff aux);
  61 sisanya crash.
- Gerakan batch48->49 pada case lama (TERAMATI):
  e297 crash->fail di semua varian, e305
  crash->pass di semua varian, e348
  `CBoat::PreRender` crash->pass hanya base+`_x`,
  e369 `CPlane::PreRender` crash->fail di
  base/`_v`/`_w`/`_x` tapi tetap crash `_z`/`_aa`.
  Jadi fix source batch49 bekerja sebagian, dan lane
  mode-5/6 justru merusak e348/e369 yang pass/fail
  di lane lama -- pensiun veto harus mempertahankan
  klaim pass tiap simbol, bukan lane terbaru.
- 24 simbol veto: 11, 27, 37, 56, 71, 74, 80, 81,
  86, 90, 124, 125, 173, 258, 263, 272, 291, 293,
  328, 348, 378, 407, 409, 410. Sembilan belas di
  antaranya pass hanya `_z`; e56/e71 pass hanya
  `_aa`; e348 pass base+`_x`. Total 98 varian
  non-pass dipensiunkan, 25 case pass dipertahankan
  sebagai klaim tunggal (e348 dua klaim).
- Keputusan cakupan `_ab`: tepat 60 simbol crash
  `_aa` yang belum pernah pass di varian mana pun
  (61 crash `_aa` dikurangi e348 yang sudah punya
  pass dan ditangani pensiun veto). Simbol frontier
  fail (varian terakhir fail, termasuk e297 dan
  keluarga ctor/suspension) tidak dapat `_ab`,
  sesuai tugas "simbol crash belum pass"; mereka
  hanya merasakan fix source + lane `expectNorm`
  di varian yang sudah ada.
- Cluster 60 simbol `_ab` (TERAMATI): ProcessControl
  9 + ProcessControlCollisionCheck 3, PreRender 7,
  Render 3, upgrade/component 6
  (219/221/222/241/242/296), driving/rider anims 6
  (85/87/89/101/161/281), Teleport 4, BlowUpCar 4
  (322/323/335/346), train 5 (203/209/380/381/389),
  heli 5 (127/128/354/357/361),
  winch/bomb/missile/gun/fill 6
  (276/277/288/390/392/393), misc 4
  (68/136/150/248).
- Frontier fail yang tidak disentuh `_ab` (TERAMATI
  diff batch49): keluarga ctor diff pertama self
  @1192, `SetupSuspensionLines` self @2724
  (automobile/quad/trailer), monster @2742, bike
  @2434, `SetUpWheelColModel`, head/tail light
  effect, `ProcessBikeWheel`, heli/plane PreRender
  aux @7648, `UpdateWheelMatrix` aux @7250,
  `IsVertexAffectedByWake`, ctor `CVehicle` @1314,
  `FlyingControl`, `ProcessBoatControl`. Diff
  panjang garis suspensi (@2724 = `m_fLineLength`)
  adalah diff komputasi nyata, bukan lane pointer;
  tidak diubah slice ini.

## Akar masalah (label jujur)

- TERAMATI (BSS stub rev, MatFX): `RpMatFXMaterial
  GetEffects/SetEffects/SetEnvMapFrame/
  SetEnvMapCoefficient` dideklarasikan `extern "C"`
  di `source/game/ModelInfo/VehicleModelInfo.h`
  dengan komentar "C symbols", padahal simbol nyata
  di kedua lib C++-mangled
  (`_Z25RpMatFXMaterialGetEffectsPK10RpMaterial`,
  `_Z25RpMatFXMaterialSetEffectsP10RpMaterial20RpMatFXMaterialFlags`,
  `_Z29RpMatFXMaterialSetEnvMapFrameP10RpMaterialP7RwFrame`,
  `_Z35RpMatFXMaterialSetEnvMapCoefficientP10RpMaterialf`).
  Jalur crash PreRender: `CVehicle::PreRender` ->
  `SetEnvMapCoeff` -> `RpClumpForAllAtomics` ->
  material geometry -> `RpMatFXMaterialGetEffects`
  (alamat BSS di rev). Fix: alias asm ke simbol
  mangled nyata. File ini di luar `Vehicles/` tapi
  terkait vehicle langsung; ditandai di laporan.
- TERAMATI (BSS stub rev, ctor/dtor):
  `_ZN18CTaskComplexWanderC1Eihbf` dan
  `_ZN19CEventVehicleDamageC1EP8CVehicleP7CEntity11eWeaponType`
  adalah slot BSS; kedua lib hanya punya C2.
  Deklarasi di `Heli.h` (dipanggil `SendDownSwat`),
  `Automobile.cpp` (extern ctor), dan kelas lokal
  `Vehicle.cpp` dialias ke C2. `_ZN7CWeaponD1Ev`
  juga BSS (tidak ada simbol dtor `CWeapon` di
  orig, trivial/inlined); deklarasi lokal di
  `Vehicle.cpp` kini definisi inline kosong,
  menutup crash scope-exit `FirePlaneGuns`.
- TERAMATI (gate bit salah): `BlowUpCarImpl` dan
  `CAutomobile::VehicleDamage` menguji
  `At<uint8>(...,0x56A) & 1`. Disasm orig
  `CAutomobile::BlowUpCar` 0x67D3AC: `ldrb` byte
  0x56A lalu `tbz` bit 5, cocok layout flags
  `Vehicle.h` (0x568+2 bit 5 = `bCanBeDamaged`).
  Kedua situs kini `& 0x20`. Fixture men-seed bit
  itu sehingga orig masuk jalur ledakan/FX (crash)
  sedangkan rev return dini. Lane mode-7 BlowUp
  membersihkan bit 5: kedua sisi early-return
  (gate jujur; tail ledakan live-world tetap
  BELUM TERBUKTI). `CBike`/`CBoat::BlowUpCar`
  sudah memakai `m_nVehicleFlags.bCanBeDamaged`.
- TERAMATI (posisi komponen): orig
  `SetComponentRotation` 0x6AC308 menyimpan posisi
  frame, menolkan posisi sebelum `Rotate*` (atau
  `SetRotate*` yang menolkan), lalu menambahkan
  posisi tersimpan kembali -- posisi dipertahankan.
  Rev lama merotasi posisi utuh (`RotateX` memutar
  ty/tz) dan `SetRotateXOnly` meninggalkan posisi;
  itu diff aux lane posisi e297. Fix di
  `Vehicle.cpp`: simpan posisi, `setRotate` ->
  `SetRotateX/Y/Z`, selain itu nolkan posisi +
  `RotateX/Y/Z`, posisi += tersimpan, `UpdateRW`.
  `SetTransmissionRotation` yang sudah pass tidak
  disentuh.
- TERAMATI (lane `expectNorm`): fail ctor @1192 =
  0x4A8 `pHandling`. Ctor mengisi
  `&mod_HandlingManager+0x14+handlingId*0xE0`,
  handlingId 0. Pointer manager orig berakhiran
  0x44 sehingga pHandling `...58` (8-aligned),
  rev berakhiran 0x50 sehingga `...64` (4-mod-8).
  `ptrLike()` menuntut `(v&7)==0`, jadi sisi rev
  ditolak dan normalisasi near-lib tidak pernah
  jalan, padahal kedua nilai pointer image lib
  dalam jendela +-0x8000000 yang sudah ada. Fix
  sempit di test file: pada offset 8-aligned, nilai
  4-aligned di rentang pointer yang dekat fungsi
  lib masing-masing dinormalisasi apa pun alignment
  4-mod-8-nya. Berlaku semua mode; INFERENSI ini
  bisa mengubah ctor 4-failure
  (automobile/boat/train/heli/plane/quad) jadi
  pass di `_y`/`_z` yang ada, sedangkan ctor
  8-failure (bike/bmx/monster/trailer) punya diff
  kedua. Hasil pass-nya BELUM TERBUKTI sampai rerun.
- TERAMATI (id rope winch): `RopeOf()` di
  `Vehicle.cpp` mencari rope id `(uint64)this+0x1D`;
  fixture seed 16 mendaftarkan `self+1` dan mode 3
  membersihkan registrasi kecuali keluarga winch.
  `FindRope` gagal -> idx -1 -> `RopeOf` =
  `aRopes-0x340` -> deref di PickUp/Release.
  Mode 7 mendaftarkan `self+0x1D` di slot 0
  `aRopes` (+0x300), carried +0x328 = veh slot 1
  untuk PickUp (argumen mode>=5 veh slot 1;
  `CRope::PickUpObject` early-return bila
  carried == entity), carried null + hook +0x320
  veh slot 2 untuk Release (hook di-deref tanpa
  cek, `m_WinchDisabled=60` tetap diset).
- TERAMATI (ClumpOffset BSS nol): global
  `ClumpOffset` BSS di kedua lib (plugin anim-blend
  tidak pernah terdaftar di proses test), jadi
  `RpAnimBlend` HeadLink membaca `*(clump+0)`
  sebagai `CAnimBlendClumpData*` -> deref sampah.
  Ini akar cluster anim + `SetRemoveAnimFlags`.
  Mode 7 me-resolve `ClumpOffset` langsung (pola
  dummySlots, save/restore), seed 0x60 (lewat
  ukuran RpClump 0x60; clumpBuf 0x400),
  `clump+0x60` -> lane clump-data di entBuf spare
  +0x800, `m_list` terisi rantai 7 association
  stride 0x60 di entBuf+0x860 (m_list +0x08,
  hierarchy +0x28, blendAmount +0x30, blendDelta
  +0x34, currentTime +0x38, animId int16 +0x44,
  bitsFlag +0x46), hierarchy entBuf+0x830 dengan
  totalTime float +0x18 = 1.0. Id rider
  0xC3 sit/0xC4 leanLeft/0xC5 leanRight/0xC6/0xC7/
  0xC8/0xCA pedal; bmx 196/197/199/202/206/207/208.
  Tipe ped `ped+0x720` diset 2 (civilian) untuk
  entry anim: `CVehicle::ProcessDrivingAnims`
  early-return (!IsPlayer), rider anims jalur
  non-player (tanpa AddAnimation leanFwd/Back),
  sit hadir blend 1 delta 0 + kecepatan nol
  (mode 3) melewati blendSit, leanLeft/Right hadir
  melewati AddAnimation. Jalur pembuatan
  BlendAnimation/AddAnimation live tetap
  BELUM TERBUKTI.
- TERAMATI (stub `DoHeadLightBeam`): rev
  `Vehicle.cpp` badan kosong `{}`; orig 0x6B4744
  ~0x3C4 byte. Gate orig: side == 1 dan dummy
  structure di `structure+(side<<1)*0xC`
  (structure = mi+0x90) vektor nol -> return.
  Mode 7: argumen side 1 (tweak runEntry mode>=7)
  + structure+0x18..0x23 nol. Badan beam/corona
  tetap stub BELUM TERBUKTI, dinyatakan apa adanya.
- INFERENSI (reuse atomic upgrade): CreateInstance
  mode-5 mengembalikan atomic cl+0x100 yang sudah
  di dalam clump dengan frame node 0;
  `CreateReplacementAtomic` memanggil
  `RpClumpAddAtomic` lagi + `RpAtomicSetFrame` +
  `RwFrameDestroy(node0 root)`, merusak/menghancur-
  kan fixture. Mode 7: `fakeCreateInstance`
  bergilir dua set spare atomic di entBuf spare
  (stride 0x280 mulai +0xB00: atomic, geometry
  +0xC0, material +0x100, array material +0x130,
  frame spare +0x140 hierarchy id 5, objectList
  hanya atomic itu, parent/child/next null,
  modelling identity), tidak di daftar clump.
  `RwFrameDestroy(spare)` -> `_rwFrameDeInit` +
  freeListFree engine palsu (no-op) diharapkan
  aman. `AddUpgrade` juga melewati
  `RpClumpForAllAtomics` RemoveUpgradeCB,
  `CreateUpgradeAtomic` x2 (kedua damaged,
  parentCompId 5 != 1), dan
  `SetupClumpAfterVehicleUpgrade` dengan material
  plate mi+0x50 null / tipe mi+0x61.
  `AddVehicleUpgrade`: modId entBuf[0x23]=5, jalur
  replacement entBuf[0x24]=1 (lane mode 5),
  `GetReplacementUpgrade(5)` sudah pass `_z`.
  `SetComponentAtomicAlpha` e296: argumen atomic
  cl+0x100, geometry+material lane mode 6;
  `SetCompAlphaCB` hanya menulis alpha material.
- INFERENSI (gate mode-7 lain, tail tidak diklaim):
  `FillVehicleWithPeds` e392 maxPassengers
  self[0x5EC]=0 + driver hadir (occupant mode 5)
  sehingga loop hanya kursi -1 dan continue;
  menghindari jalur AddPed/clothes. Kenapa ia
  crash sekarang meski lane occupied adalah
  BELUM TERBUKTI. `PossiblyDropFreeFallBomb` e277 /
  `FireHeatSeakingMissile` e393: badan rev hanya
  gate rate-limit, orig penuh; mode 7 menyet
  `m_LastTimePrimary/SecondaryFired` (0x688/0x68C)
  = sekarang dan argumen bool rateLimit 1
  (mode>=7; mode>=5 memaksa 0) -> early return
  kedua sisi. `DoPlaneGunFireFX` e390:
  `s_bPlaneGunsEjectShellCasings` diset 0 lewat
  globPtr (kGlobs seed 3 = 1) -> rev no-op; gate
  orig perlu verifikasi rerun. Render/PreRender:
  fix MatFX akar utama, lane live-clump/lampu-mati
  mode 6 dipertahankan; tail `CEntity::Render`
  (`CStreaming::RenderEntity` lastRenderedLink
  self+0x40) dan RenderEffects adalah kandidat
  crash bila masih crash. Gate trivial
  `CMirrors::TypeOfMirror==3` tidak dipakai.
  ProcessControl/PCCheck: status 3 idle + tanpa
  occupant/tow dipertahankan, bike/bmx status 2;
  fix C2 `CEventVehicleDamage` bisa membantu heli
  ProcessControl kedalaman-3. Teleport:
  `CWorld::Remove/Add` sektor nol (zeroBig
  mode>=2), akar crash BELUM TERBUKTI, lane mode 6
  dipertahankan tanpa mengarang lane baru.
  Train/heli generation, SearchLightCone/
  SendDownSwat (fix wander C2 membantu swat),
  MonsterTruck ProcessEntityCollision (colData
  nol), Plane ProcessFlyingCarStuff (node
  12..24 null), dmgDrawCarCollidingParticles
  (bOffscreen): gate yang terbukti dari source
  saja; sisanya lane generik mode 7 + mode 6.
  `AddExhaustParticles`/`AddWaterSplashParticles`
  rev adalah stub gate sederhana vs orig penuh --
  kandidat crash FX sisi orig di PreRender; mesin
  mati + health 1000 lane mode 6 sudah ada. Badan
  tidak ditulis ulang slice ini.
- BELUM TERBUKTI / di luar scope:
  `RwTexDictionaryCreate` plain-name BSS dari
  `source/game/Peds/Clothes.cpp` (nyata
  `_Z21RwTexDictionaryCreatev`), tercapai
  kedalaman-3 dari FillVehicleWithPeds. Di luar
  scope edit slice ini, tidak disentuh; lane gate
  Fill menghindari pembuatan ped. BSS caller
  non-vehicle lain dari scan call-graph rev
  (CRGBA dtor, radar RwIm2D, cheat/event, OpenAL,
  script tasks) juga di luar scope. Nama dummy
  kGlobs audio yang salah
  (`_ZN20CAEVehicleAudioEntity...`, nyata 21)
  sengaja tidak "diperbaiki": mengubah perilaku
  snapshot semua mode (kehati-hatian integrator
  batch47); dummySlots sudah di-resolve langsung.

## Perubahan

- `source/game/ModelInfo/VehicleModelInfo.h`:
  empat deklarasi MatFX `extern "C"` -> alias asm
  simbol C++-mangled nyata.
- `source/game/Vehicles/Heli.h`: ctor
  `CTaskComplexWander` alias asm C2.
- `source/game/Vehicles/Automobile.cpp`: extern
  `EventVehicleDamageCtor` C1 -> C2; gate
  `bCanBeDamaged` `&1` -> `&0x20` di `BlowUpCarImpl`
  dan `VehicleDamage`.
- `source/game/Vehicles/Vehicle.cpp`: ctor lokal
  `CEventVehicleDamage` alias asm C2; dtor lokal
  `CWeapon` definisi inline kosong;
  `SetComponentRotation` mempertahankan posisi.
- `device-test/native/tests/test_wave14.cpp`:
  header batch50; `expectNorm` lane near-lib
  4-mod-8; resolve/save/restore `ClumpOffset`;
  `fakeCreateInstance` bergilir spare atomic;
  `seedVariant7` + dispatch mode 7; tweak argumen
  mode>=7 (DoHeadLightBeam side 1, bomb/missile
  rateLimit 1); 98 case veto dipensiunkan; 60 case
  `_ab` baru. Seeding/argumen mode<7 tidak berubah
  (lane `expectNorm` berlaku semua mode).
- `device-test/proposals/batch50/vehicle.md` --
  file ini.

Tidak ada file bersama (`cases.inc`, CMake, ledger,
`docs/PROGRESS.md`, `RESULTS.md`), tidak
commit/push/perangkat. File kotor lain di tree
adalah milik worker lain, tidak disentuh.

## Case baru (registration lines persis untuk integrator)

60 case `veh_w14_e<indeks>_ab`, indeks:
68, 85, 87, 89, 101, 127, 128, 136, 150, 161, 203, 209, 219, 221, 222, 241, 242, 248, 276, 277, 281, 288, 296, 322, 323, 327, 330, 331, 333, 334, 335, 336, 338, 339, 341, 342, 343, 345, 346, 349, 351, 352, 354, 357, 361, 362, 363, 364, 369, 370, 373, 375, 377, 379, 380, 381, 389, 390, 392, 393

```cpp
DT_TEST(vehicle_wave14, veh_w14_e68_ab, "_ZN11CAutomobile28dmgDrawCarCollidingParticlesERK7CVectorf11eWeaponType") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[68], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e85_ab, "_ZN5CBike19ProcessDrivingAnimsEP4CPedh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[85], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e87_ab, "_ZN5CBike17ProcessRiderAnimsEP4CPedP8CVehicleP13CRideAnimDataP17tBikeHandlingDatas") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[87], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e89_ab, "_ZN5CBike18SetRemoveAnimFlagsEP4CPed") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[89], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e101_ab, "_ZN4CBmx19ProcessDrivingAnimsEP4CPedh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[101], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e127_ab, "_ZN5CHeli15SearchLightConeEi7CVectorS0_ffhhPS0_S1_S1_bffff") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[127], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e128_ab, "_ZN5CHeli12SendDownSwatEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[128], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e136_ab, "_ZN13CMonsterTruck22ProcessEntityCollisionEP7CEntityP9CColPoint") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[136], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e150_ab, "_ZN6CPlane21ProcessFlyingCarStuffEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[150], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e161_ab, "_ZN9CQuadBike19ProcessDrivingAnimsEP4CPedh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[161], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e203_ab, "_ZN6CTrain21RemoveOneMissionTrainEPS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[203], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e209_ab, "_ZN6CTrain24SkipToNextAllowedStationEPS_") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[209], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e219_ab, "_ZN8CVehicle21AddReplacementUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[219], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e221_ab, "_ZN8CVehicle10AddUpgradeEii") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[221], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e222_ab, "_ZN8CVehicle17AddVehicleUpgradeEi") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[222], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e241_ab, "_ZN8CVehicle23CreateReplacementAtomicEP14CBaseModelInfoP7RwFrameibb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[241], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e242_ab, "_ZN8CVehicle19CreateUpgradeAtomicEP14CBaseModelInfoPK15UpgradePosnDescP7RwFrameb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[242], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e248_ab, "_ZN8CVehicle15DoHeadLightBeamEiR7CMatrixh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[248], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e276_ab, "_ZN8CVehicle21PickUpEntityWithWinchEP7CEntity") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[276], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e277_ab, "_ZN8CVehicle33PossiblyDropFreeFallBombForPlayerE13eOrdnanceTypeb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[277], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e281_ab, "_ZN8CVehicle19ProcessDrivingAnimsEP4CPedh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[281], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e288_ab, "_ZN8CVehicle30ReleasePickedUpEntityWithWinchEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[288], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e296_ab, "_ZN8CVehicle23SetComponentAtomicAlphaEP8RpAtomici") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[296], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e322_ab, "_ZN11CAutomobile9BlowUpCarEP7CEntityh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[322], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e323_ab, "_ZN11CAutomobile25BlowUpCarCutSceneNoExtrasEbbbb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[323], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e327_ab, "_ZN11CAutomobile9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[327], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e330_ab, "_ZN11CAutomobile14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[330], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e331_ab, "_ZN11CAutomobile28ProcessControlCollisionCheckEb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[331], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e333_ab, "_ZN11CAutomobile6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[333], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e334_ab, "_ZN11CAutomobile8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[334], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e335_ab, "_ZN5CBike9BlowUpCarEP7CEntityh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[335], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e336_ab, "_ZN5CBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[336], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e338_ab, "_ZN5CBike14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[338], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e339_ab, "_ZN5CBike28ProcessControlCollisionCheckEb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[339], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e341_ab, "_ZN5CBike6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[341], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e342_ab, "_ZN5CBike8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[342], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e343_ab, "_ZN4CBmx9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[343], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e345_ab, "_ZN4CBmx14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[345], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e346_ab, "_ZN5CBoat9BlowUpCarEP7CEntityh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[346], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e349_ab, "_ZN5CBoat14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[349], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e351_ab, "_ZN5CBoat6RenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[351], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e352_ab, "_ZN5CBoat8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[352], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e354_ab, "_ZN5CHeli12GenerateHeliEP4CPedb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[354], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e357_ab, "_ZN5CHeli14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[357], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e361_ab, "_ZN5CHeli11UpdateHelisEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[361], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e362_ab, "_ZN13CMonsterTruck9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[362], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e363_ab, "_ZN13CMonsterTruck14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[363], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e364_ab, "_ZN13CMonsterTruck28ProcessControlCollisionCheckEb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[364], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e369_ab, "_ZN6CPlane9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[369], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e370_ab, "_ZN6CPlane14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[370], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e373_ab, "_ZN9CQuadBike9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[373], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e375_ab, "_ZN9CQuadBike14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[375], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e377_ab, "_ZN8CTrailer9PreRenderEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[377], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e379_ab, "_ZN8CTrailer14ProcessControlEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[379], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e380_ab, "_ZN6CTrain18CreateMissionTrainE7CVectorbjPPS_S2_iib") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[380], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e381_ab, "_ZN6CTrain27DoTrainGenerationAndRemovalEv") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[381], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e389_ab, "_ZN6CTrain8TeleportE7CVectorh") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[389], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e390_ab, "_ZN8CVehicle16DoPlaneGunFireFXEP7CWeaponR7CVectorS3_i") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[390], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e392_ab, "_ZN8CVehicle19FillVehicleWithPedsEb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[392], g, 7);
}
DT_TEST(vehicle_wave14, veh_w14_e393_ab, "_ZN8CVehicle22FireHeatSeakingMissileEP7CEntity13eOrdnanceTypeb") {
    Guards g;
    if (!g.install(c)) return;
    runEntry(c, kEntries[393], g, 7);
}
```

## Case dipensiunkan (98, persis)

Klaim pass yang dipertahankan (25):
veh_w14_e11_z, veh_w14_e27_z, veh_w14_e37_z, veh_w14_e56_aa, veh_w14_e71_aa, veh_w14_e74_z, veh_w14_e80_z, veh_w14_e81_z, veh_w14_e86_z, veh_w14_e90_z, veh_w14_e124_z, veh_w14_e125_z, veh_w14_e173_z, veh_w14_e258_z, veh_w14_e263_z, veh_w14_e272_z, veh_w14_e291_z, veh_w14_e293_z, veh_w14_e328_z, veh_w14_e348, veh_w14_e348_x, veh_w14_e378_z, veh_w14_e407_z, veh_w14_e409_z, veh_w14_e410_z

```text
veh_w14_e11
veh_w14_e11_v
veh_w14_e11_w
veh_w14_e11_x
veh_w14_e27
veh_w14_e27_v
veh_w14_e27_w
veh_w14_e27_x
veh_w14_e37
veh_w14_e37_v
veh_w14_e37_w
veh_w14_e37_x
veh_w14_e56
veh_w14_e56_v
veh_w14_e56_w
veh_w14_e56_x
veh_w14_e56_z
veh_w14_e71
veh_w14_e71_v
veh_w14_e71_w
veh_w14_e71_x
veh_w14_e71_z
veh_w14_e74
veh_w14_e74_v
veh_w14_e74_w
veh_w14_e74_x
veh_w14_e80
veh_w14_e80_v
veh_w14_e80_w
veh_w14_e80_x
veh_w14_e81
veh_w14_e81_v
veh_w14_e81_w
veh_w14_e81_x
veh_w14_e86
veh_w14_e86_v
veh_w14_e86_w
veh_w14_e86_x
veh_w14_e90
veh_w14_e90_v
veh_w14_e90_w
veh_w14_e90_x
veh_w14_e124
veh_w14_e124_v
veh_w14_e124_w
veh_w14_e124_x
veh_w14_e125
veh_w14_e125_v
veh_w14_e125_w
veh_w14_e125_x
veh_w14_e173
veh_w14_e173_v
veh_w14_e173_w
veh_w14_e173_x
veh_w14_e258
veh_w14_e258_v
veh_w14_e258_w
veh_w14_e258_x
veh_w14_e263
veh_w14_e263_v
veh_w14_e263_w
veh_w14_e263_x
veh_w14_e272
veh_w14_e272_v
veh_w14_e272_w
veh_w14_e272_x
veh_w14_e291
veh_w14_e291_v
veh_w14_e291_w
veh_w14_e291_x
veh_w14_e293
veh_w14_e293_v
veh_w14_e293_w
veh_w14_e293_x
veh_w14_e328
veh_w14_e328_v
veh_w14_e328_w
veh_w14_e328_x
veh_w14_e348_v
veh_w14_e348_w
veh_w14_e348_z
veh_w14_e348_aa
veh_w14_e378
veh_w14_e378_v
veh_w14_e378_w
veh_w14_e378_x
veh_w14_e407
veh_w14_e407_v
veh_w14_e407_w
veh_w14_e407_x
veh_w14_e409
veh_w14_e409_v
veh_w14_e409_w
veh_w14_e409_x
veh_w14_e410
veh_w14_e410_v
veh_w14_e410_w
veh_w14_e410_x
```

## Cek host + ekspektasi rerun

- Syntax-check host TERAMATI lolos (bukan bukti
  verified): NDK clang++
  `aarch64-linux-android26-clang++ -O2 -std=c++17
  -fPIC -fsyntax-only` untuk
  `device-test/native/tests/test_wave14.cpp`,
  `source/game/Vehicles/Vehicle.cpp`,
  `source/game/Vehicles/Automobile.cpp` (11 warning
  undefined-internal lama), `Heli.cpp`, dan
  `VehicleModelInfo.cpp` (source dengan `-Isource`).
- Self-check TERAMATI: total case 956 =
  994 - 98 pensiun + 60 `_ab`; tidak ada nama case
  duplikat; 98 nama pensiun tidak ada lagi; 25 klaim
  pass veto tetap ada; 60 `_ab` ada dan simbol +
  indeks `kEntries` cocok.
- Ekspektasi rerun (INFERENSI): integrator regen
  `cases.inc` dulu. Verified hanya naik dari rerun
  A/B di perangkat. Pass `_ab` saja tidak menaikkan
  verified selama varian lama simbol itu masih ada;
  pensiun veto bisa menaikkan verified bila klaim
  pass yang dipertahankan rerun pass. Fix source
  (MatFX/C2/gate/posisi) dan lane `expectNorm` bisa
  mengubah hasil varian lama juga -- itu disengaja
  dan harus dibaca dari jsonl rerun, bukan diklaim
  di sini. Frontier jujur tersisa: tail ledakan/
  FX/pembuatan anim-blend/world/streaming,
  stub `DoHeadLightBeam`, `RwTexDictionaryCreate`
  di luar scope, hash lib lokal `ab39a4ce` !=
  target terkunci.
