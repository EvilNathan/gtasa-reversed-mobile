# 01-cvehicle — draft adapter A/B CVehicle (Vehicle)

> Proposal worker slice PED+VEHICLE kelompok 01-cvehicle. Hanya file ini + `01-cvehicle.cpp` draft yang ditulis; tidak ada file bersama/ledger/source yang diubah, tidak commit/push, tidak perangkat/ADB.

## Temuan utama: wave14 sudah mengadapter 132/133

- Ledger persis: `subsystem=Vehicle, class=CVehicle` = 200 baris, 67 `verified`, **133 belum-verified** (`reversed`), 131 alamat unik (ctor C1/C2 dan dtor D1/D2 berbagi alamat).

- `device-test/native/tests/test_ped_vehicle_audio.cpp` sudah memverifikasi 67 fungsi CVehicle lain (buffer 0x758 + `kFixVeh`: m_pMat/pHandling/pDriver/m_remapTxdName/modelIndex/vehicleType). Tidak ada satu pun dari 133 ini di file itu.

- **`test_wave14.cpp` (untracked, HEAD 509dabf, belum ada hasil device di RESULTS.md) sudah punya Entry A/B untuk 132/133** — semua kecuali D0 `_ZN8CVehicleD0Ev` yang sengaja dikecualikan (deleting dtor membebaskan slot fixture). CVehicle ada di entry index 212..411, case `veh_w14_26` (4), `veh_w14_27..39` (8/case), `veh_w14_40` (2), `veh_w14_48` (2), `veh_w14_49..50` (8/case), `veh_w14_51` (4); render/process/generation di ekor.

- Karena itu draft ini **bukan adapter baru yang menduplikasi wave14**, melainkan audit klasifikasi + daftar varian kaya/global-reset yang harus ditambah integrator sebelum hasil wave14 bisa dipercaya sebagai `verified` bermakna. Menulis adapter kedua untuk simbol yang sama akan menduplikasi DT_TEST dan mengaburkan atribusi pass/fail.

## Klasifikasi

- **Langsung (L): 26** — Entry wave14 apa adanya menggerakkan badan utama secara deterministik dengan seed fixture; return + state dibandingkan.

- **Parsial (P): 81** — Entry ada, tetapi hanya gate/default/no-op, cabang penting belum terpicu, global yang dibaca/ditulis belum di-reset/snapshot, return tidak dibandingkan, atau state di luar window 0x758. Pass di sini hanya membuktikan rezim seed itu.

- **Tidak-bisa isolated bermakna (T): 26** — efek utama adalah render/GL, texture/clump RW, FX/partikel, generasi populasi, projectile/weapon-hit, scan sector/dunia, atau D0. Gate-nya mungkin lolos, tetapi itu bukan bukti perilaku fungsi.

- Total 26+81+26 = 133 baris ledger.

## Fixture wave14 yang diasumsikan (seed self CVehicle)

- Self = vehicle-pool slot0 stride 0xC68, window banding 0x758, vtable asli CVehicle per sisi; slot1 = kendaraan argumen (CAutomobile-seeded), slot2 = operator-delete/train; ped pool slot0 driver/arg, slot1 passenger; task/allocator/shared pools; entBuf = entity+CVehicleModelInfo untuk semua `ms_modelInfoPtrs[0..4095]`; clumpBuf multi-view RW kosong; aux = handling/flying/frame/col/out-arg/string; matBuf identity+posisi.

- Seed self: modelIndex=400, base/vehicleType=0, health=1000-100*iter (700..1000), flags engine+freebies+canBeDamaged, driver=ped0, passenger[0]=ped1, numPassengers=1, maxPassengers=3, upgrades=-1, m_pFire=nullptr, BombOnBoard=0, CarAlarmState=0, DelayedExplosion=0, WinchType=0, m_nSpecialColModel=-1, fxSys=aux+0xC00, plate/remap texture=clump+0x100, remapTxdName=aux+0x700 ("test"), pHandling=aux+0x1400, pFlyingHandling=aux+0x1500, stored coll polys valid tetapi lighting nol, dummy seat/gas/gun/ordnance di modelInfo nol.

- Argumen generik: skalar kecil 0,1,2,1; bool bergantian; float 0.5+; CVector posisi; pointer menurut kinds (p/e/n/a/h/x/y/z/c/s/m/k/f). 4 iterasi. Return void/ctor tidak dibandingkan; float/CVector/int/pointer dibandingkan; self/veh1/veh2/ped0/ped1/ent/aux/mat/clump/assoc/global-snapshot/pool flags+freeIndex/reference nodes dibandingkan dengan normalisasi pointer.

- Global yang sudah di-reset+snapshot per sisi: TheCamera, AudioEngine, Pads, semua static CVehicle + subclass, CWorld::Players/PlayerInFocus, CTimer time/frame/step, work buffer, anim assoc groups, ms_modelInfoPtrs, pools, pEmptyList; `srand(4242+iter)` per sisi.

## Kebutuhan state utama (gap integrator, urut risiko)

1. **Rope/winch**: daftarkan rope untuk `(uint64)this+1` di `CRopes::aRopes` (stride 0x340, height +0x2E8, picked +0x2F0) sebelum 5 fungsi RopeOf; tanpa itu FindRope=-1 berisiko deref `aRopes-0x340` di kedua sisi. Reset/snapshot aRopes + registry.

2. **Global belum di-reset/snapshot**: CCarCtrl counts (ctor/dtor/ChangeLawEnforcerState/SetVehicleCreatedBy), CStats, CTheScripts::pActiveScripts, CClock, CWeather Rain/SunGlare/Foggyness/WetRoads, CCullZones::CamNoRain + gang-area, CRopes, g_fxMan/g_fx, g_surfaceInfos, CStreaming::ms_aInfoForModel, CPopulation, CGarages, CDarkel/CRadar, g_ikChainMan, MI_HYDRAULICS/MI_NITRO_*/MI_STEREO_UPGRADE/MI_OFFROAD_WHEEL, CVehicleModelInfo::ms_linkedUpgrades/ms_compsUsed/ms_pRemapTexture, CCustomBuildingDNPipeline::m_fDNBalanceParam, CMirrors::TypeOfMirror, MobileSettings::settings, carLodLerp, gpShadowHeadLightsTex/CShadows, WS_*/fBurst*/fTweakBikeWheelTurnForce/mod_HandlingManager, g_createDamagedVersion. Global yang hanya ada di orig dan dimutasi sisi orig akan dilihat sisi rev (false fail) atau sebaliknya menutupi beda.

3. **Sweep model/type**: modelIndex {400,407,416,417,425,441,447,457,464,476,487,497,520,523,548,564,576,596} x base/vehicleType {0,3,4,5,6,9,11} untuk plane/heli/boat/bike/train/freebies/siren/law/door/weapon; seed sekarang hampir selalu default model400/type0.

4. **Sweep state pemicu**: health {0,100,249,250,300,649,650,1000}, BombOnBoard {0,1,2,3,4}, CarAlarmState {0,1,100,0xFFFF}, DelayedExplosion>0, WinchType {0,1,3}, m_pFire non-null, pedState +0x54C=0x32, passenger arg=ped1 untuk RemovePassenger, component 10..13, modId 9/10/11, flightModel semua enum, in-water flag +0x65, bFadeOut, special-col slot bebas, upgrades terisi, remap count/nama, dummy seat/gas/gun non-nol, col bbox positif realistis.

5. **Window banding**: beberapa badan menulis tail subclass di luar 0x758 (InflictDamage/ExtinguishCarFire damage manager +0x8A0/+0xA68/+0xA60, SetFiringRateMultiplier +0x9A0). Untuk self CVehicle murni itu di luar objek; integrator harus memutuskan seed subclass (CAutomobile/CPlane/CHeli) + window lebih besar, atau tandai parsial.

6. **Return flags salah**: `DoHeadLightEffect` dan `DoTailLightEffect` return bool tetapi Entry flags=16 (void) sehingga return tidak dibandingkan. Perbaiki ke flags=0. `SpecialEntityCalcCollisionSteps` return uint8 flags=0 sudah benar. Shutdown/operator delete static flags=17 benar.

7. **Static-local persisten**: ProcessWheel/ProcessBikeWheel bBraking/bDriving/bAlreadySkidding(/bReversing) tidak di-reset antar sisi/iterasi; urutan orig->rev bisa mengubah hasil rev. Perlu reset simbol lokal `_ZZ...` per sisi atau urutan/iterasi yang membuktikan tidak berpengaruh.

8. **Pecah case saat triase** (pelajaran wave12/13): case wave14 berisi 8 entry; satu crash memblokir 8 simbol. Sesudah run pertama, pecah case crash/fail per entry + varian kaya `_v`, jangan pecah yang sudah pass.

## Tabel per fungsi

Kolom wave14 = case/kinds/flags Entry existing (`-` = tidak ada). L/P/T sesuai definisi di atas.

| Addr | Fungsi | Kelas | wave14 | Alasan + state yang harus disiapkan |
|---|---|---|---|---|
| 0x68A7A8 | `CVehicle::AddMovingCollisionSpeed(CVector&)` | L | veh_w14_27 `x` f8 | base return CVector(0,0,0); return HFA dibandingkan (flags=8) |
| 0x68F238 | `CVehicle::GetHeightAboveRoad() const` | L | veh_w14_32 `-` f4 | modelInfo[400]=entBuf, m_pColModel=aux+0xC00, bbox-min-z lane; perlu varian bbox negatif/positif |
| 0x6A509C | `CVehicle::CVehicle(unsigned char)` | P | veh_w14_28 `I` f18 | rand+CTimer sudah di-reseed/reset, tetapi CCarCtrl::UpdateCarCount + base/audio ctor + lane tak-diinisialisasi belum di-snapshot; createdBy kecil saja |
| 0x6A509C | `CVehicle::CVehicle(unsigned char)` | P | veh_w14_28 `I` f18 | rand+CTimer sudah di-reseed/reset, tetapi CCarCtrl::UpdateCarCount + base/audio ctor + lane tak-diinisialisasi belum di-snapshot; createdBy kecil saja |
| 0x6A5420 | `CVehicle::~CVehicle()` | P | veh_w14_40 `-` f16 | D1/D2: DeleteRwObject/clump kosong, radar, driver/passenger generic-vtable, fx=aux (g_fxMan asli), plate texture fake, CRopes::aRopes & CCarCtrl counts belum di-seed/reset; health seed >250 jadi Darkel tidak terpicu |
| 0x6A5420 | `CVehicle::~CVehicle()` | P | veh_w14_40 `-` f16 | D1/D2: DeleteRwObject/clump kosong, radar, driver/passenger generic-vtable, fx=aux (g_fxMan asli), plate texture fake, CRopes::aRopes & CCarCtrl counts belum di-seed/reset; health seed >250 jadi Darkel tidak terpicu |
| 0x6A569C | `CVehicle::DeleteRwObject()` | T | veh_w14_30 `-` f16 | penghancuran clump/atomic RW asli tidak bisa dibandingkan; fake clump wave14 berisiko free fixture |
| 0x6A5704 | `CVehicle::CustomCarPlate_TextureDestroy()` | T | veh_w14_30 `-` f16 | RwTextureDestroy pada texture fake (clump+0x100); hanya varian nullptr yang aman/parsial |
| 0x6A5730 | `CVehicle::~CVehicle()` | T | - | D1/D2: DeleteRwObject/clump kosong, radar, driver/passenger generic-vtable, fx=aux (g_fxMan asli), plate texture fake, CRopes::aRopes & CCarCtrl counts belum di-seed/reset; health seed >250 jadi Darkel tidak terpicu |
| 0x6A579C | `CVehicle::operator delete(void*)` | L | veh_w14_39 `o` f17 | pool kendaraan stride 0xC68, arg slot2; flags/freeIndex dibandingkan |
| 0x6A57EC | `CVehicle::Shutdown()` | P | veh_w14_51 `-` f17 | static; m_aSpecialColModel di-reset nol di kGlobs sehingga hanya no-op; perlu colData non-null + RemoveCollisionVolumes |
| 0x6A5858 | `CVehicle::operator new(unsigned long)` | L | veh_w14_39 `Z` f1 | pool 16 slot, freeIndex=3, slot bebas flag 0x80; return dinormalisasi ke slot |
| 0x6A58DC | `CVehicle::operator new(unsigned long, int)` | P | veh_w14_39 `ZI` f1 | arg kecil 0..2 = poolRef index0 saja; perlu ref (slot<<8|flag) + pool penuh/scan |
| 0x6A5934 | `CVehicle::operator delete(void*, int)` | L | veh_w14_39 `oI` f17 | sama operator delete(void*), arg kedua diabaikan |
| 0x6A59A4 | `CVehicle::RemoveAllUpgrades()` | P | veh_w14_50 `-` f16 | clump list kosong + m_upgrades=-1; callback atomic upgrade belum terpicu |
| 0x6A59F4 | `CVehicle::GetRemapIndex()` | P | veh_w14_32 `-` f0 | entBuf m_remaps semua aux+0x700 dan m_remapTxdName sama; perlu count 0/1/4, nama beda/nullptr |
| 0x6A5A80 | `CVehicle::SetRemap(int)` | P | veh_w14_37 `I` f16 | index 0..2 saja; cabang -1 (clear) dan index di luar remap belum teruji |
| 0x6A5AFC | `CVehicle::CalculateLightingFromCollision()` | P | veh_w14_28 `-` f16 | CCustomBuildingDNPipeline::m_fDNBalanceParam belum di-reset; stored lighting seed nol |
| 0x6A5BEC | `CVehicle::PreRender()` | P | veh_w14_50 `-` f16 | baseType0; pedState driver/passenger 0 (gate 0x32 mati), 2dfxCount entBuf+0x27=0, SetEnvMapCoeff modelInfo fake |
| 0x6A5D54 | `CVehicle::PreRenderDriverAndPassengers()` | P | veh_w14_50 `-` f16 | pedState +0x54C seed 0, PreRenderAfterTest generic-vtable belum terpicu |
| 0x6A5E50 | `CVehicle::SetupRender()` | T | veh_w14_51 `-` f16 | RwRenderStateSet + plate-before + RwTextureRead("test") + editable materials pada clump fake = state render/streaming asli |
| 0x6A5F30 | `CVehicle::ResetAfterRender()` | T | veh_w14_50 `-` f16 | render-state + reset editable materials + plate-after pada clump fake |
| 0x6A5F88 | `CVehicle::Render()` | T | veh_w14_50 `-` f16 | CMirrors/MobileSettings/carLodLerp/g_fx belum di-reset; CEntity::Render butuh clump/GL asli |
| 0x6A60B0 | `CVehicle::SpecialEntityPreCollisionStuff(CPhysical*, bool, bool&, bool&, bool&, bool&)` | P | veh_w14_38 `nByyyy` f16 | arg entBuf type2/model400; cabang ped/object/RC/tow/stuck/immovable perlu sweep type+model+flags+mat/col bbox |
| 0x6A6444 | `CVehicle::SpecialEntityCalcCollisionSteps(bool&, bool&)` | P | veh_w14_38 `yy` f0 | return uint8 dibandingkan (flags=0), tetapi col bbox aux tidak realistis (size bisa <=0) dan speed/type/divisor hanya satu rezim; perlu bbox positif + speed sweep |
| 0x6A6630 | `CVehicle::SetModelIndex(unsigned int)` | P | veh_w14_37 `I` f16 | index 0..2, bukan model kendaraan/weapon; plate-create, ms_compsUsed belum di-reset, max-passengers dari modelInfo fake |
| 0x6A6778 | `CVehicle::CustomCarPlate_TextureCreate(CVehicleModelInfo*)` | T | veh_w14_30 `n` f0 | CreatePlateTexture/refcount texture asli; entBuf plate material+text "TEST" memicu jalur alokasi |
| 0x6A67F8 | `CVehicle::CanBeDeleted() const` | L | veh_w14_28 `-` f0 | driver/passenger ada, ped field +0x548/+0x54C nol, createdBy=1; varian createdBy 2/4 opsional |
| 0x6A69DC | `CVehicle::ProcessWheel(CVector&, CVector&, CVector&, CVector&, int, float, float, float, char, float*, tWheelState*, unsigned short)` | P | veh_w14_35 `xxxxIFFFIzyI` f16 | handling+timer ada, tetapi contactWheels bisa 0 (div-float), static-local bBraking/bDriving/bAlreadySkidding persisten antar-sisi, WS_*/fBurst*/mod_HandlingManager belum di-reset, rand burst |
| 0x6A6FA4 | `CVehicle::ProcessBikeWheel(CVector&, CVector&, CVector&, CVector&, int, float, float, float, float, char, float*, tWheelState*, eBikeWheelSpecial, unsigned short)` | P | veh_w14_34 `xxxxIFFFFIzyII` f16 | sama ProcessWheel + lean/special/wheelNum hanya nilai kecil; static-local persisten |
| 0x6A75B4 | `CVehicle::FindTyreNearestPoint(float, float)` | L | veh_w14_31 `FF` f0 | mat identity + posisi seed; baseType9 belum, tetapi kuadran utama teruji |
| 0x6A7644 | `CVehicle::ReduceVehicleDamage(float&)` | P | veh_w14_35 `z` f16 | entity byte2<=7; CTheScripts::pActiveScripts ("strap3") + CStats::GetPercentageProgress belum di-reset |
| 0x6A7754 | `CVehicle::CanVehicleBeDamaged(CEntity*, eWeaponType, unsigned char*)` | L | veh_w14_29 `nIy` f0 | bCanBeDamaged seed on, Players[0]=ped0, damager entBuf; cabang invulnerable/player-vehicle opsional |
| 0x6A7848 | `CVehicle::InflictDamage(CEntity*, eWeaponType, float, CVector)` | P | veh_w14_33 `nIFV` f16 | intensity kecil, health 700..1000; stats/crime/event-group/damage-manager tail +0x8A0/+0xA68 di luar window 0x758, BlowUpCar base stub, rand |
| 0x6A7ED8 | `CVehicle::ProcessDelayedExplosion()` | P | veh_w14_50 `-` f16 | DelayedExplosion seed 0 = no-op; perlu nilai >0, timestep, inflictor, BlowUpCar virtual |
| 0x6A7F28 | `CVehicle::AddPassenger(CPed*)` | L | veh_w14_27 `p` f0 | seat0 terisi, maxPassengers3, ped0 ditambah; RegisterReference + turn-force occupant dibandingkan |
| 0x6A8020 | `CVehicle::AddPassenger(CPed*, unsigned char)` | L | veh_w14_27 `pI` f0 | seat 0..2 mencakup terisi/kosong; bIsBus belum |
| 0x6A813C | `CVehicle::RemovePassenger(CPed*)` | P | veh_w14_36 `p` f16 | arg ped0 adalah driver, passenger adalah ped1, jadi penghapusan tidak pernah terpicu; perlu arg=passenger slot |
| 0x6A8250 | `CVehicle::SetDriver(CPed*)` | L | veh_w14_37 `p` f16 | freebies on + driver=player ped0 tetapi model400 cabang default; model freebies/streaming/stats belum |
| 0x6A842C | `CVehicle::RemoveDriver(bool)` | L | veh_w14_36 `B` f16 | driver player model400, engine/status/cleanup teruji; model 457/cop + streaming belum |
| 0x6A8578 | `CVehicle::SetUpDriver(int, bool, bool)` | P | veh_w14_51 `IBB` f0 | pDriver sudah ada = return driver; jalur CPopulation::AddPedInCar (generasi ped) belum/tidak isolated |
| 0x6A85D4 | `CVehicle::SetupPassenger(int, int, bool, bool)` | P | veh_w14_51 `IIBB` f0 | seat0 terisi; seat kosong memicu CPopulation::AddPedInCar + RemovePed generasi asli |
| 0x6A87B8 | `CVehicle::IsPassenger(int) const` | L | veh_w14_33 `I` f0 | passenger ped1 model1, arg 0..2 |
| 0x6A88A8 | `CVehicle::KillPedsInVehicle()` | P | veh_w14_49 `-` f16 | CDarkel/CGameLogic global + CEventGroup di ped+0x5C0 seed nol (Add pada this null/generic berisiko) |
| 0x6A8990 | `CVehicle::KillPedsGettingInVehicle()` | P | veh_w14_49 `-` f16 | ped pool 2 slot, task ped+0x5E0 nol = skip semua; perlu task menunjuk self + damage/event calculator |
| 0x6A8C68 | `CVehicle::CanPedOpenLocks(CPed const*) const` | L | veh_w14_29 `p` f0 | doorLock seed1; sweep lock 0..7 opsional |
| 0x6A8CF0 | `CVehicle::CanPedEnterCar() const` | L | veh_w14_29 `-` f0 | mat up-z=1; rezim terbalik/kecepatan opsional |
| 0x6A8D78 | `CVehicle::CanPedStepOutCar(bool) const` | L | veh_w14_29 `B` f0 | mat/speed seed satu rezim; sweep up-z/speed/baseType boat opsional |
| 0x6A8EA4 | `CVehicle::CanPedJumpOutCar(CPed*) const` | P | veh_w14_29 `p` f0 | horSq seed besar = return awal; cabang damping speed + timer belum teruji |
| 0x6A90C0 | `CVehicle::ProcessCarAlarm()` | P | veh_w14_35 `-` f16 | CarAlarmState seed0 = no-op; perlu state >0/0xFFFF + timestep (cek quirk badan rev vs orig) |
| 0x6A911C | `CVehicle::IsSphereTouchingVehicle(float, float, float, float)` | L | veh_w14_34 `FFFF` f0 | col bbox aux + mat identity/invert; bbox realistis akan memperkuat |
| 0x6A93C8 | `CVehicle::IsVehicleNormal() const` | P | veh_w14_34 `-` f0 | numPassengers=1 membuat short-circuit false; cabang modelInfo col-ptr belum |
| 0x6A9410 | `CVehicle::ChangeLawEnforcerState(unsigned char)` | P | veh_w14_29 `I` f16 | CCarCtrl::NumLawEnforcerCars belum di-reset/snapshot |
| 0x6A9468 | `CVehicle::ExtinguishCarFire()` | P | veh_w14_48 `-` f16 | health>300, m_pFire nullptr; damage-manager tail +0x8A0 di luar window, fire object belum |
| 0x6A94F8 | `CVehicle::ActivateBomb()` | P | veh_w14_26 `-` f16 | BombOnBoard seed0 = return; perlu 1/3, CGarages::TriggerMessage, FindPlayerPed |
| 0x6A9598 | `CVehicle::ActivateBombWhenEntered()` | P | veh_w14_26 `-` f16 | BombOnBoard0, hanya bDriverLastFrame toggle; perlu bomb=4 + owner reference |
| 0x6A96C4 | `CVehicle::FlyingControl(eFlightModel, float, float, float, float)` | P | veh_w14_32 `IFFFF` f16 | flightModel kecil 0..2 saja, pFlyingHandling float seragam 0.5; sweep model + handling realistis + pow/ceiling |
| 0x6AB5DC | `CVehicle::DoBladeCollision(CVector, CMatrix&, short, float, float)` | P | veh_w14_30 `VmIFF` f0 | badan rev disederhanakan (jarak+mat) vs orig blade vs entity; hanya gate geometri |
| 0x6AB998 | `CVehicle::BladeColSectorList(CPtrList&, CColModel&, CMatrix&, short, float)` | T | veh_w14_28 `lamIF` f0 | scan sector-list dunia; rev stub return false, list aux kosong |
| 0x6AC2A0 | `CVehicle::SetComponentVisibility(RwFrame*, unsigned int)` | P | veh_w14_37 `fI` f16 | frame aux+0x800 list object/child fake (parent/clump lane) berisiko; perlu hierarki frame/atomic valid |
| 0x6AC308 | `CVehicle::SetComponentRotation(RwFrame*, int, float, bool)` | L | veh_w14_37 `fIFB` f16 | frame matrix identity aux, axis 0..2, UpdateRW pada aux dibandingkan |
| 0x6AC42C | `CVehicle::SetTransmissionRotation(RwFrame*, float, float, CVector, bool)` | L | veh_w14_38 `fFFVB` f16 | frame matrix identity + CVector arg; atan2 utama teruji |
| 0x6AC53C | `CVehicle::ProcessBoatControl(tBoatHandlingData*, float&, bool, bool)` | P | veh_w14_34 `hzBB` f16 | flag in-water +0x65 seed0 = lastImmersion0 return; perlu in-water + boat handling realistis |
| 0x6AD450 | `CVehicle::ApplyBoatWaterResistance(tBoatHandlingData*, float)` | P | veh_w14_28 `hF` f16 | arg handling view aux+0x1400 (bukan tBoatHandlingData murni), pow/invert mat; perlu boat data + immersion sweep |
| 0x6AD608 | `CVehicle::DoBoatSplashes(float)` | T | veh_w14_30 `F` f16 | emisi splash FX; seed tidak in-water hanya gate, rev disederhanakan |
| 0x6ADB28 | `CVehicle::SetComponentAtomicAlpha(RpAtomic*, int)` | P | veh_w14_37 `kI` f16 | atomic=clumpBuf, geometry/material list fake; perlu geometry+material valid |
| 0x6ADB48 | `CVehicle::UpdateClumpAlpha()` | P | veh_w14_39 `-` f16 | CVisibilityPlugins alpha pada clump fake; bFadeOut seed off |
| 0x6ADBA4 | `CVehicle::DoSunGlare()` | T | veh_w14_31 `-` f16 | corona/glare FX + CWeather::SunGlare belum di-reset; rev gate saja |
| 0x6AE0FC | `CVehicle::PickRandomPassenger()` | L | veh_w14_34 `-` f0 | rand di-reseed per sisi, passenger seat0; return dinormalisasi slot |
| 0x6AE24C | `CVehicle::AddDamagedVehicleParticles()` | T | veh_w14_26 `-` f16 | health seed >=650 dan fxSys aux non-null memicu Kill pada fake; jalur CreateFxSystem/Play/SetConstTime FX asli |
| 0x6AE39C | `CVehicle::MakeDirty(CColPoint&)` | P | veh_w14_34 `c` f16 | g_surfaceInfos + CWeather::Rain belum di-reset; surface byte colpoint seed0 |
| 0x6AE4E4 | `CVehicle::AddWheelDirtAndWater(CColPoint&, unsigned int, unsigned char, unsigned char)` | P | veh_w14_28 `cIII` f0 | return logic bisa, tetapi Fx wheel emitter + surface/weather/rand global belum di-reset; emisi tidak dibandingkan |
| 0x6AE78C | `CVehicle::AddWaterSplashParticles()` | T | veh_w14_27 `-` f16 | splash FX; rain/water gate + rev disederhanakan |
| 0x6AEA5C | `CVehicle::AddExhaustParticles()` | T | veh_w14_26 `-` f16 | exhaust FX; engine/frame gate saja, rev disederhanakan |
| 0x6AEF8C | `CVehicle::AddSingleWheelParticles(tWheelState, unsigned int, float, float, CColPoint*, CVector*, float, int, unsigned int, bool*, unsigned int)` | P | veh_w14_27 `IIFFcxFIIyI` f0 | delegasi AddWheelDirtAndWater; banyak arg diabaikan rev, FX/surface global |
| 0x6AF9A4 | `CVehicle::GetSpecialColModel()` | P | veh_w14_33 `-` f0 | m_aSpecialColVehicle kGlobs semua menunjuk veh slot1 = return false; perlu slot bebas, AllocateData/copy colmodel, reference |
| 0x6AFACC | `CVehicle::ProcessDrivingAnims(CPed*, unsigned char)` | P | veh_w14_35 `pI` f16 | anim association clump driver fake, CStats skill, handling AnimGroup0; BlendAnimation asli belum terisolasi |
| 0x6AFEE4 | `CVehicle::SetWindowOpenFlag(unsigned char)` | P | veh_w14_38 `I` f16 | GetFrameFromId pada clump fake + callback object; perlu frame id valid |
| 0x6AFF18 | `CVehicle::ClearWindowOpenFlag(unsigned char)` | P | veh_w14_30 `I` f16 | sama SetWindowOpenFlag |
| 0x6AFF4C | `CVehicle::AddVehicleUpgrade(int)` | T | veh_w14_27 `I` f0 | upgrade kecil = modelInfo entBuf, ms_linkedUpgrades/MI_* belum di-reset, mutasi clump/atomic creation |
| 0x6B01E8 | `CVehicle::SetVehicleUpgradeFlags(int, int, int&)` | P | veh_w14_38 `IIy` f0 | modId kecil 0..2 = default false; perlu modId 9/10/11, MI_NITRO_*, AudioEngine, NitrousControl |
| 0x6B0338 | `CVehicle::GetReplacementUpgrade(int)` | P | veh_w14_32 `I` f0 | frame-from-id clump fake, search object kosong; perlu atomic upgrade valid |
| 0x6B0390 | `CVehicle::AddReplacementUpgrade(int, int)` | T | veh_w14_27 `II` f16 | CreateInstance/atomic/clump mutation + plate setup asli |
| 0x6B04F4 | `CVehicle::GetUpgrade(int)` | P | veh_w14_33 `I` f0 | clump search kosong, upgrade kecil default -1; perlu 9/10/11 + handling flags + MI_* |
| 0x6B05A4 | `CVehicle::AddUpgrade(int, int)` | T | veh_w14_27 `II` f16 | CreateUpgradeAtomic + clump/frame mutation asli |
| 0x6B0718 | `CVehicle::RemoveVehicleUpgrade(int)` | P | veh_w14_36 `I` f16 | upgrade kecil modId0, linked-upgrades global; cabang replacement/nitro/hydraulics belum |
| 0x6B0B08 | `CVehicle::ClearVehicleUpgradeFlags(int, int)` | P | veh_w14_29 `II` f0 | modId kecil default; perlu 9/10/11 + audio/nitrous/special-col |
| 0x6B0C20 | `CVehicle::RemoveReplacementUpgrade(int)` | T | veh_w14_36 `I` f16 | remove/copy object antar clump fake; mutasi hierarki RW asli |
| 0x6B0CB4 | `CVehicle::RemoveUpgrade(int)` | P | veh_w14_36 `I` f16 | clump list kosong, callback removal belum terpicu |
| 0x6B0F7C | `CVehicle::CreateUpgradeAtomic(CBaseModelInfo*, UpgradePosnDesc const*, RwFrame*, bool)` | T | veh_w14_30 `nafB` f0 | CreateInstance/AddRef/clump-add/frame-child/render-callback asli; return atomic alokasi |
| 0x6B10D8 | `CVehicle::CreateReplacementAtomic(CBaseModelInfo*, RwFrame*, int, bool, bool)` | T | veh_w14_30 `nfIBB` f0 | sama CreateUpgradeAtomic + RwFrameDestroy |
| 0x6B1250 | `CVehicle::SetupUpgradesAfterLoad()` | P | veh_w14_38 `-` f16 | m_upgrades semua -1 = no-op; isi upgrade memicu AddVehicleUpgrade (T) |
| 0x6B132C | `CVehicle::UpdateWinch()` | P | veh_w14_39 `-` f16 | WinchType seed0 = return; perlu winch type + CRopes registry/aRopes |
| 0x6B1404 | `CVehicle::RemoveWinch()` | P | veh_w14_36 `-` f16 | FindRope atas aRopes global belum di-seed; cabang rope remove belum |
| 0x6B1454 | `CVehicle::ReleasePickedUpEntityWithWinch()` | P | veh_w14_36 `-` f16 | RopeOf: FindRope(this+1) tanpa rope terdaftar berisiko idx-1 -> aRopes-0x340; wajib seed rope |
| 0x6B147C | `CVehicle::PickUpEntityWithWinch(CEntity*)` | P | veh_w14_34 `n` f16 | sama RopeOf; wajib rope terdaftar + entity |
| 0x6B14B4 | `CVehicle::QueryPickedUpEntityWithWinch()` | P | veh_w14_35 `-` f0 | sama RopeOf; wajib rope terdaftar, picked entity lane +0x2F0 |
| 0x6B14E0 | `CVehicle::GetRopeHeightForHeli()` | P | veh_w14_33 `-` f4 | sama RopeOf; wajib rope terdaftar, height +0x2E8 |
| 0x6B150C | `CVehicle::SetRopeHeightForHeli(float)` | P | veh_w14_37 `F` f16 | sama RopeOf; wajib rope terdaftar |
| 0x6B1544 | `CVehicle::GetTowHitchPos(CVector&, bool, CVehicle*)` | L | veh_w14_33 `xBe` f0 | checkModel bergantian, col bbox + mat; out CVector dibandingkan |
| 0x6B15B0 | `CVehicle::GetTowBarPos(CVector&, bool, CVehicle*)` | L | veh_w14_33 `xBe` f0 | checkModel bergantian, col bbox + mat |
| 0x6B161C | `CVehicle::UpdateTrailerLink(bool, bool)` | L | veh_w14_39 `BB` f16 | towed veh slot1 seed penuh, tow pos + force pada slot1 dibandingkan |
| 0x6B1978 | `CVehicle::UpdateTractorLink(bool, bool)` | L | veh_w14_39 `BB` f16 | towing veh slot1 seed penuh |
| 0x6B1C80 | `CVehicle::RenderDriverAndPassengers()` | T | veh_w14_50 `-` f16 | render ped asli; pedState seed0 membuat gate mati, CMirrors belum di-reset |
| 0x6B1DD8 | `CVehicle::ProcessWeapons()` | P | veh_w14_50 `-` f16 | model400 + Pads nol = default; perlu model senjata + pad firing + projectile |
| 0x6B2148 | `CVehicle::GetPlaneWeaponFiringStatus(bool&, eOrdnanceType&)` | P | veh_w14_32 `yy` f0 | model400 default, Pads nol; sweep model 425/447/476/520 + pad lanes |
| 0x6B2550 | `CVehicle::FirePlaneGuns()` | T | veh_w14_49 `-` f16 | model400 gate mati; jalur asli CWeapon::FireInstantHit/audio/shake/projectile |
| 0x6B292C | `CVehicle::PossiblyDropFreeFallBombForPlayer(eOrdnanceType, bool)` | P | veh_w14_34 `IB` f16 | timer+rate default teruji sebagian; spawn bomb tidak ada di rev/tidak dibandingkan |
| 0x6B2BF8 | `CVehicle::FireHeatSeakingMissile(CEntity*, eOrdnanceType, bool)` | P | veh_w14_49 `nIB` f16 | rate-limit timestamp saja; spawn missile tidak dibandingkan |
| 0x6B2F28 | `CVehicle::FireUnguidedMissile(eOrdnanceType, bool)` | P | veh_w14_49 `IB` f16 | rate-limit timestamp saja; spawn missile tidak dibandingkan |
| 0x6B34E4 | `CVehicle::SetFiringRateMultiplier(float)` | P | veh_w14_37 `F` f16 | vehicleType0 = no-op; perlu type3/4, byte tail +0x9A0 di luar window 0x758 |
| 0x6B3574 | `CVehicle::GetPlaneGunsRateOfFire()` | P | veh_w14_49 `-` f0 | model400 default + multiplier1; sweep model senjata |
| 0x6B3634 | `CVehicle::GetPlaneGunsPosition(int)` | P | veh_w14_32 `I` f8 | dummy modelInfo +0x6D8 nol + model400 default nol; sweep model/gunId/dummy |
| 0x6B3774 | `CVehicle::GetPlaneOrdnanceRateOfFire(eOrdnanceType)` | P | veh_w14_49 `I` f0 | model400 default; sweep model/type |
| 0x6B3820 | `CVehicle::GetPlaneOrdnancePosition(eOrdnanceType)` | P | veh_w14_32 `I` f8 | dummy nol + model400 default; sweep model/type/dummy |
| 0x6B3928 | `CVehicle::ScanAndMarkTargetForHeatSeekingMissile(CEntity*)` | T | veh_w14_36 `n` f0 | scan/mark target dunia/sector; rev return current |
| 0x6B3B10 | `CVehicle::DoPlaneGunFireFX(CWeapon*, CVector&, CVector&, int)` | T | veh_w14_48 `axxI` f16 | s_bPlaneGunsEjectShellCasings seed1 memicu AddGunshell pada weapon aux fake; FX asli |
| 0x6B3EF8 | `CVehicle::CanBeDriven() const` | P | veh_w14_28 `-` f0 | seat dummy modelInfo nol = false; perlu dummy seat/baseType5/vehicleType sweep |
| 0x6B3F7C | `CVehicle::ReactToVehicleDamage(CPed*)` | P | veh_w14_35 `p` f16 | g_ikChainMan global belum di-reset, rand reseeded; driver/passenger ada |
| 0x6B4104 | `CVehicle::ProcessSirenAndHorn(bool)` | P | veh_w14_35 `B` f16 | model400 bukan siren, Pads nol; perlu model siren + pad horn lanes |
| 0x6B4234 | `CVehicle::GetVehicleLightsStatus()` | P | veh_w14_33 `-` f0 | CClock/CWeather/CCullZones/gang-area global belum di-reset; driver ped type lanes seed nol |
| 0x6B4368 | `CVehicle::DoHeadLightEffect(int, CMatrix&, unsigned char, unsigned char)` | P | veh_w14_31 `ImII` f0 | return bool TIDAK dibandingkan (flags=16 void); corona/shadow orig tidak dibandingkan, ms_forceVehicleLightsOff sudah di-reset |
| 0x6B4744 | `CVehicle::DoHeadLightBeam(int, CMatrix&, unsigned char)` | T | veh_w14_31 `ImI` f16 | rev kosong vs orig beam/corona render |
| 0x6B4B28 | `CVehicle::DoHeadLightReflectionSingle(CMatrix&, unsigned char)` | T | veh_w14_31 `mI` f16 | rev kosong vs orig shadow render (versi Twin sudah verified terpisah) |
| 0x6B4D68 | `CVehicle::DoHeadLightReflection(CMatrix&, unsigned int, unsigned char, unsigned char)` | P | veh_w14_31 `mIII` f16 | flags kecil memilih Twin/Single; gpShadowHeadLightsTex + CShadows store belum di-seed |
| 0x6B4DB8 | `CVehicle::DoTailLightEffect(int, CMatrix&, unsigned char, unsigned char, unsigned int, unsigned char)` | P | veh_w14_31 `ImIIII` f0 | return bool TIDAK dibandingkan (flags=16); corona orig tidak dibandingkan |
| 0x6B50A4 | `CVehicle::DoVehicleLights(CMatrix&, unsigned int)` | P | veh_w14_31 `mI` f16 | GetVehicleLightsStatus global clock/weather + head/tail/reflection FX |
| 0x6B57C4 | `CVehicle::FillVehicleWithPeds(bool)` | T | veh_w14_49 `B` f16 | CPopulation::AddPed generasi + clothes/stats/player + SetPedInCar; seat kosong seed memicu generasi |
| 0x6B5940 | `CVehicle::ProcessOpenDoor(CPed*, unsigned int, unsigned int, unsigned int, float)` | P | veh_w14_35 `pIIIF` f16 | component kecil 0..2 = default return; perlu component 10..13 + door virtual subclass |
| 0x6B5D58 | `CVehicle::CanPedLeanOut(CPed*) const` | L | veh_w14_29 `p` f0 | handling AnimGroup0, vehicleType0, ped driver; sweep AnimGroup opsional |
| 0x6B5DD4 | `CVehicle::SetVehicleCreatedBy(int, bool)` | P | veh_w14_38 `IB` f16 | CCarCtrl::UpdateCarCount global belum di-reset/snapshot |
| 0x6B5E38 | `CVehicle::GetGasTankPosition()` | P | veh_w14_32 `-` f8 | dummy modelInfo +0x6C0 nol; perlu dummy non-nol + mat |
| 0x6B5EC8 | `CVehicle::SetTappedGasTankVehicle(CEntity*)` | L | veh_w14_38 `n` f16 | static m_pTappedGasTankVehicle di-seed veh slot1 di kGlobs, arg entBuf, reference nodes dibandingkan |

## Rekomendasi urutan integrator

1. Run wave14 apa adanya dulu (fork-per-case sudah mengisolasi crash); jangan tambah adapter CVehicle baru.

2. Perbaiki flags return DoHeadLightEffect/DoTailLightEffect, tambah global reset/snapshot daftar di atas, seed rope, lalu pecah case crash/fail per entry.

3. Tambah varian kaya `_v` untuk kelompok P dengan sweep model/type/state di `01-cvehicle.cpp`; hanya simbol yang pass varian bermakna yang layak naik `verified` dengan catatan rezimnya.

4. Kelompok T tetap `reversed` dengan alasan tercatat, kecuali integrator menyediakan fixture render/FX/population/projectile asli yang efeknya bisa dibandingkan — gate pass saja tidak cukup.

5. D0 tetap dikecualikan seperti wave11-14.

