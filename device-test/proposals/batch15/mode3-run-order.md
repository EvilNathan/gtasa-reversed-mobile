# Mode-3 `_x` run order — 236 varian (47 Ped + 189 Vehicle), siap tempel saat ADB pulih

Worker host batch15, HEAD `6715210`, verified 12.636/18.265. ADB mati: dokumen ini persiapan saja, tidak ada run, tidak ada source/file bersama diubah, tidak commit. Basis: `proposals/batch14/a2-vehicle-ped.md` §3 langkah 0 + `RUN-PLAN-BATCH.md` §2–§6 (B15–B20), daftar case dihitung ulang dari `DT_TEST` di `test_wave13.cpp`/`test_wave14.cpp` pada HEAD ini (TERAMATI): Ped `ped_w13_x<N>` = 47, Vehicle `veh_w14_e<N>_x` = 189, total 236. Semua BELUM TERBUKTI di perangkat.

## Posisi terhadap RUN-PLAN-BATCH B15–B20

- Ini **pre-pass B17x/B19x**, bukan pengganti urutan B0→B20: jalankan sesudah B0 smoke/oracle dan persiapan §3–§4 RUN-PLAN (tunnel, foreground, build+install, cocokkan `cases=`+sha256), idealnya sebelum grup raksasa B17 `ped_wave13(674/132)` dan B19 `vehicle_wave14(992/189)` — hasil `_x` menentukan triase fixture/source sebelum menghabiskan run grup utuh. B15 `animation_wave15`, B16 `ped_wave12`, B18 `tasks_wave11`, B20 `hud_wave15` tidak disentuh urutan ini.
- Filter loader hanya cocok **persis nama grup atau nama case**, satu string per run. Karena urutan yang diminta per klaster/kelas, run-nya **per nama case** (236 run), bukan per grup: `ped_wave13`/`vehicle_wave14` utuh akan menjalankan juga varian lama `_v`/`_w`/base dan urutan kelas tidak terkendali. Duplikasi dengan B17/B19 utuh nanti tidak berbahaya (`apply_verified.py` idempoten).
- `results.jsonl` ditimpa tiap run → pull+rename sesudah **setiap case** (bukan hanya tiap grup/kelas). Di bawah, file per case masuk subfolder per klaster/kelas, lalu digabung jadi `<klaster>.jsonl` sesudah klaster/kelas itu tuntas. Run mati di tengah: file per case yang sudah ter-pull sah; lanjutkan dari case pertama yang file-nya belum ada/ summary-nya tidak cocok (script di bawah melewati yang sudah tuntas).
- Batas waktu kasar: timeout loader 25 dtk/case → plafon timeout saja 236×25 dtk ≈ 98 menit + overhead force-stop/start/poll per case (BELUM TERBUKTI, belum ada pengukuran detik-per-case). Karena itu urutan dibuat agar bukti termahal keluar dulu: Ped akar-teramati, lalu CVehicle. Berhenti di batas klaster/kelas mana pun tetap menghasilkan hasil utuh per klaster/kelas yang selesai.
- Aturan foreground/tunnel/cache/APK RUN-PLAN §2–§3 tetap berlaku penuh: cek foreground sebelum tiap klaster/kelas, Farhan memakai HP = tunda, cache `/sdcard/GTASA` hanya dibaca, APK `com.evilnathan.gtasareversed.test` bukan samptest.

## Script siap tempel

```sh
# --- persiapan: RUN-PLAN-BATCH §3 (tunnel/foreground) + §4 (build+install) dulu, lalu B0 smoke ---
cd ~/workspace/gtasa-reversed-mobile
DEV=127.0.0.1:15022
PKG=com.evilnathan.gtasareversed.test
OUT=~/workspace/gtasa-results/$(date +%F)-$(git rev-parse --short HEAD)/mode3-x
mkdir -p "$OUT"
run_case() {  # $1=subfolder klaster/kelas  $2=nama case persis
  d="$OUT/$1"; mkdir -p "$d"; f="$d/$2.jsonl"
  if [ -f "$f" ] && grep -q '"summary"' "$f"; then echo "SKIP $1/$2 (sudah tuntas)"; return 0; fi
  t0=$(date +%s)
  adb -s $DEV shell am force-stop $PKG
  adb -s $DEV shell am start -n $PKG/.MainActivity --es filter "$2" >/dev/null
  for i in $(seq 1 24); do   # poll 5 dtk, batas 2 mnt/case (timeout case 25 dtk)
    sleep 5
    p=$(adb -s $DEV shell cat /sdcard/Android/data/$PKG/files/progress.txt 2>/dev/null)
    case "$p" in DONE*) break;; esac
  done
  # pull + rename SEGERA (results.jsonl ditimpa run berikutnya)
  adb -s $DEV pull /sdcard/Android/data/$PKG/files/results.jsonl "$f"
  echo -e "$1\t$2\t$(( $(date +%s) - t0 ))s\t$(tail -1 "$f")" >> "$OUT/run-log.tsv"
  tail -1 "$f"   # wajib {"summary":"DONE cases=1 ..."}; cases!=1/tanpa summary = belum tuntas, ulang case ini
}
finish_group() {  # $1=subfolder; gabung per-case -> <grup>.jsonl + hitung status
  cat "$OUT/$1"/*.jsonl > "$OUT/$1.jsonl"
  echo "== $1: $(ls "$OUT/$1"/*.jsonl | wc -l) file case"
  grep -hoE '"status":"(pass|fail|crash|timeout)"' "$OUT/$1"/*.jsonl | sort | uniq -c
}
```

Catatan: `grep status` di atas menghitung baris hasil per case (1 case = 1 baris status + loaded + summary); cocokkan jumlah file dengan jumlah case klaster/kelas di judul tiap blok sebelum lanjut. Bila tunnel mati di tengah: RUN-PLAN §7 — connect ulang, pull `progress.txt`+`results.jsonl` case terakhir sebelum run apa pun, jangan mengarang hasil case yang belum jalan.

## Urutan eksplisit

### Fase 1 — Ped 47 (akar fixture teramati, a2 §2.1.1)

### Ped CEntityScanner — 1 case

Smoke klaster: `Clear` membaca buffer C2dEffect sebagai node CReference di fixture lama; mode-3 menolkan lane itu. Crash di sini = mode-3 tidak terpasang/APK bukan build ini — berhenti, periksa build sebelum membakar 46 case berikutnya.

```sh
run_case CEntityScanner ped_w13_x55   # 1/236 CEntityScanner::Clear()
finish_group CEntityScanner
```

### Ped CPedGeometryAnalyser — 20 case

Akar teramati: `ColModelOf` membaca `ms_modelInfoPtrs[idx]+0x30` yang dulu lane liar entBuf; mode-3 memberi model-info/col-model khusus (aux+0x3C80/0x3D40).

```sh
run_case CPedGeometryAnalyser ped_w13_x125   # 2/236 CPedGeometryAnalyser::ComputeClosestSurfacePoint(CPed const&, CEntity&, CVector&)
run_case CPedGeometryAnalyser ped_w13_x126   # 3/236 CPedGeometryAnalyser::ComputeClosestSurfacePoint(CVector const&, CEntity&, CVector&)
run_case CPedGeometryAnalyser ped_w13_x128   # 4/236 CPedGeometryAnalyser::ComputeEntityBoundingBoxCentre(float, CEntity&, CVector&)
run_case CPedGeometryAnalyser ped_w13_x130   # 5/236 CPedGeometryAnalyser::ComputeEntityBoundingBoxCentreUncachedAll(float, CEntity&, CVector&)
run_case CPedGeometryAnalyser ped_w13_x131   # 6/236 CPedGeometryAnalyser::ComputeEntityBoundingBoxCorners(float, CEntity&, CVector*)
run_case CPedGeometryAnalyser ped_w13_x132   # 7/236 CPedGeometryAnalyser::ComputeEntityBoundingBoxCornersUncached(float, CEntity&, CVector*)
run_case CPedGeometryAnalyser ped_w13_x133   # 8/236 CPedGeometryAnalyser::ComputeEntityBoundingBoxPlanes(float, CEntity&, CVector*, float*)
run_case CPedGeometryAnalyser ped_w13_x135   # 9/236 CPedGeometryAnalyser::ComputeEntityBoundingBoxPlanesUncachedAll(float, CEntity&, CVector*, float*)
run_case CPedGeometryAnalyser ped_w13_x136   # 10/236 CPedGeometryAnalyser::ComputeEntityBoundingBoxSegmentPlanes(float, CEntity&, CVector*, float*)
run_case CPedGeometryAnalyser ped_w13_x138   # 11/236 CPedGeometryAnalyser::ComputeEntityBoundingBoxSegmentPlanesUncachedAll(float, CEntity&, CVector*, float*)
run_case CPedGeometryAnalyser ped_w13_x139   # 12/236 CPedGeometryAnalyser::ComputeEntityBoundingSphere(CPed const&, CEntity&, CColSphere&)
run_case CPedGeometryAnalyser ped_w13_x141   # 13/236 CPedGeometryAnalyser::ComputeEntityHitSide(CPed const&, CEntity&)
run_case CPedGeometryAnalyser ped_w13_x142   # 14/236 CPedGeometryAnalyser::ComputeEntityHitSide(CVector const&, CEntity&)
run_case CPedGeometryAnalyser ped_w13_x144   # 15/236 CPedGeometryAnalyser::ComputeMoveDirToAvoidEntity(CPed const&, CEntity&, CVector&)
run_case CPedGeometryAnalyser ped_w13_x148   # 16/236 CPedGeometryAnalyser::ComputeRouteRoundEntityBoundingBox(CPed const&, CEntity&, CVector const&, CPointRoute&, int)
run_case CPedGeometryAnalyser ped_w13_x149   # 17/236 CPedGeometryAnalyser::ComputeRouteRoundEntityBoundingBox(CPed const&, CVector const&, CEntity&, CVector const&, CPointRoute&, int)
run_case CPedGeometryAnalyser ped_w13_x151   # 18/236 CPedGeometryAnalyser::GetIsLineOfSightClear(CPed const&, CVector const&, CEntity&, float&)
run_case CPedGeometryAnalyser ped_w13_x152   # 19/236 CPedGeometryAnalyser::GetIsLineOfSightClear(CVector const&, CVector const&, CEntity&)
run_case CPedGeometryAnalyser ped_w13_x154   # 20/236 CPedGeometryAnalyser::IsEntityBlockingTarget(CEntity*, CVector const&, float)
run_case CPedGeometryAnalyser ped_w13_x157   # 21/236 CPedGeometryAnalyser::LiesInsideBoundingBox(CPed const&, CVector const&, CEntity&)
finish_group CPedGeometryAnalyser
```

### Ped CPedAttractor — 8 case

Satu seeding selfKind-4 dulu melayani dua layout dan saling menimpa SArray dataPtr; mode-3 memisah layout attractor (win 0xd0).

```sh
run_case CPedAttractor ped_w13_x93   # 22/236 CPedAttractor::AbortPedTasks()
run_case CPedAttractor ped_w13_x95   # 23/236 CPedAttractor::GetTaskForPed(CPed*) const
run_case CPedAttractor ped_w13_x96   # 24/236 CPedAttractor::SetTaskForPed(CPed*, CTask*)
run_case CPedAttractor ped_w13_x99   # 25/236 CPedAttractor::~CPedAttractor()
run_case CPedAttractor ped_w13_x246   # 26/236 CPedAttractor::BroadcastArrival(CPed*)
run_case CPedAttractor ped_w13_x247   # 27/236 CPedAttractor::BroadcastDeparture(CPed*)
run_case CPedAttractor ped_w13_x248   # 28/236 CPedAttractor::DeRegisterPed(CPed*)
run_case CPedAttractor ped_w13_x249   # 29/236 CPedAttractor::RegisterPed(CPed*)
finish_group CPedAttractor
```

### Ped CPedAttractorManager — 13 case

Layout manager (win 0xa0): 10 SArray bersih di mode-3.

```sh
run_case CPedAttractorManager ped_w13_x105   # 30/236 CPedAttractorManager::GetPedUsingEffect(C2dEffect const*, CEntity const*)
run_case CPedAttractorManager ped_w13_x107   # 31/236 CPedAttractorManager::GetRelevantAttractor(CPed const*, C2dEffect const*, CEntity const*) const
run_case CPedAttractorManager ped_w13_x109   # 32/236 CPedAttractorManager::HasEmptySlot(C2dEffect const*, CEntity const*) const
run_case CPedAttractorManager ped_w13_x110   # 33/236 CPedAttractorManager::HasQueueTailArrivedAtSlot(C2dEffect const*, CEntity const*)
run_case CPedAttractorManager ped_w13_x113   # 34/236 CPedAttractorManager::IsPedRegisteredWithEffect(CPed*) const
run_case CPedAttractorManager ped_w13_x114   # 35/236 CPedAttractorManager::IsPedRegisteredWithEffect(CPed*, C2dEffect const*, CEntity const*) const
run_case CPedAttractorManager ped_w13_x116   # 36/236 CPedAttractorManager::RemoveEffect(C2dEffect const*) const
run_case CPedAttractorManager ped_w13_x250   # 37/236 CPedAttractorManager::BroadcastArrival(CPed*, CPedAttractor*)
run_case CPedAttractorManager ped_w13_x251   # 38/236 CPedAttractorManager::BroadcastArrival(CPed*, CPedAttractor*, SArray<CPedAttractor*>&)
run_case CPedAttractorManager ped_w13_x252   # 39/236 CPedAttractorManager::BroadcastDeparture(CPed*, CPedAttractor*)
run_case CPedAttractorManager ped_w13_x254   # 40/236 CPedAttractorManager::DeRegisterPed(CPed*, CPedAttractor*)
run_case CPedAttractorManager ped_w13_x256   # 41/236 CPedAttractorManager::RegisterPed(CPed*, C2dEffect*, CEntity*, int, SArray<CPedAttractor*>&)
run_case CPedAttractorManager ped_w13_x257   # 42/236 CPedAttractorManager::RegisterPedWithAttractor(CPed*, C2dEffect*, CEntity*, int)
finish_group CPedAttractorManager
```

### Ped CPedGroupMembership — 5 case

Member grup kosong dulu mencapai `IsPlayer(nullptr)`/`RegisterReference(nullptr)`; mode-3 mengisi slot member.

```sh
run_case CPedGroupMembership ped_w13_x183   # 43/236 CPedGroupMembership::CPedGroupMembership(CPedGroupMembership const&)
run_case CPedGroupMembership ped_w13_x184   # 44/236 CPedGroupMembership::CPedGroupMembership(CPedGroupMembership const&)
run_case CPedGroupMembership ped_w13_x186   # 45/236 CPedGroupMembership::From(CPedGroupMembership const&)
run_case CPedGroupMembership ped_w13_x189   # 46/236 CPedGroupMembership::RemoveMember(int)
run_case CPedGroupMembership ped_w13_x191   # 47/236 CPedGroupMembership::SetLeader(CPed*)
finish_group CPedGroupMembership
```

### Fase 2 — Vehicle 189 per kelas (a2: CVehicle 57 dulu)

### Vehicle CVehicle — 57 case

Kelas terbesar + memuat semua kandidat deviasi §2.3 yang punya varian `_x` (lihat tabel triase). Hasil kelas ini menentukan apakah kandidat source naik jadi bug terbukti atau gugur.

```sh
run_case CVehicle veh_w14_e212_x   # 48/236 CVehicle::ActivateBomb()
run_case CVehicle veh_w14_e213_x   # 49/236 CVehicle::ActivateBombWhenEntered()
run_case CVehicle veh_w14_e219_x   # 50/236 CVehicle::AddReplacementUpgrade(int, int)
run_case CVehicle veh_w14_e220_x   # 51/236 CVehicle::AddSingleWheelParticles(tWheelState, unsigned int, float, float, CColPoint*, CVector*, float, int, unsigned int, bool*, unsigned int)
run_case CVehicle veh_w14_e221_x   # 52/236 CVehicle::AddUpgrade(int, int)
run_case CVehicle veh_w14_e222_x   # 53/236 CVehicle::AddVehicleUpgrade(int)
run_case CVehicle veh_w14_e224_x   # 54/236 CVehicle::AddWheelDirtAndWater(CColPoint&, unsigned int, unsigned char, unsigned char)
run_case CVehicle veh_w14_e225_x   # 55/236 CVehicle::ApplyBoatWaterResistance(tBoatHandlingData*, float)
run_case CVehicle veh_w14_e227_x   # 56/236 CVehicle::CVehicle(unsigned char)
run_case CVehicle veh_w14_e228_x   # 57/236 CVehicle::CVehicle(unsigned char)
run_case CVehicle veh_w14_e232_x   # 58/236 CVehicle::CanPedEnterCar() const
run_case CVehicle veh_w14_e233_x   # 59/236 CVehicle::CanPedJumpOutCar(CPed*) const
run_case CVehicle veh_w14_e241_x   # 60/236 CVehicle::CreateReplacementAtomic(CBaseModelInfo*, RwFrame*, int, bool, bool)
run_case CVehicle veh_w14_e242_x   # 61/236 CVehicle::CreateUpgradeAtomic(CBaseModelInfo*, UpgradePosnDesc const*, RwFrame*, bool)
run_case CVehicle veh_w14_e243_x   # 62/236 CVehicle::CustomCarPlate_TextureCreate(CVehicleModelInfo*)
run_case CVehicle veh_w14_e245_x   # 63/236 CVehicle::DeleteRwObject()
run_case CVehicle veh_w14_e248_x   # 64/236 CVehicle::DoHeadLightBeam(int, CMatrix&, unsigned char)
run_case CVehicle veh_w14_e249_x   # 65/236 CVehicle::DoHeadLightEffect(int, CMatrix&, unsigned char, unsigned char)
run_case CVehicle veh_w14_e253_x   # 66/236 CVehicle::DoTailLightEffect(int, CMatrix&, unsigned char, unsigned char, unsigned int, unsigned char)
run_case CVehicle veh_w14_e256_x   # 67/236 CVehicle::FlyingControl(eFlightModel, float, float, float, float)
run_case CVehicle veh_w14_e258_x   # 68/236 CVehicle::GetHeightAboveRoad() const
run_case CVehicle veh_w14_e259_x   # 69/236 CVehicle::GetPlaneGunsPosition(int)
run_case CVehicle veh_w14_e260_x   # 70/236 CVehicle::GetPlaneOrdnancePosition(eOrdnanceType)
run_case CVehicle veh_w14_e263_x   # 71/236 CVehicle::GetReplacementUpgrade(int)
run_case CVehicle veh_w14_e264_x   # 72/236 CVehicle::GetRopeHeightForHeli()
run_case CVehicle veh_w14_e266_x   # 73/236 CVehicle::GetTowBarPos(CVector&, bool, CVehicle*)
run_case CVehicle veh_w14_e267_x   # 74/236 CVehicle::GetTowHitchPos(CVector&, bool, CVehicle*)
run_case CVehicle veh_w14_e270_x   # 75/236 CVehicle::InflictDamage(CEntity*, eWeaponType, float, CVector)
run_case CVehicle veh_w14_e272_x   # 76/236 CVehicle::IsSphereTouchingVehicle(float, float, float, float)
run_case CVehicle veh_w14_e276_x   # 77/236 CVehicle::PickUpEntityWithWinch(CEntity*)
run_case CVehicle veh_w14_e277_x   # 78/236 CVehicle::PossiblyDropFreeFallBombForPlayer(eOrdnanceType, bool)
run_case CVehicle veh_w14_e278_x   # 79/236 CVehicle::ProcessBikeWheel(CVector&, CVector&, CVector&, CVector&, int, float, float, float, float, char, float*, tWheelState*, eBikeWheelSpecial, unsigned short)
run_case CVehicle veh_w14_e279_x   # 80/236 CVehicle::ProcessBoatControl(tBoatHandlingData*, float&, bool, bool)
run_case CVehicle veh_w14_e281_x   # 81/236 CVehicle::ProcessDrivingAnims(CPed*, unsigned char)
run_case CVehicle veh_w14_e285_x   # 82/236 CVehicle::QueryPickedUpEntityWithWinch()
run_case CVehicle veh_w14_e286_x   # 83/236 CVehicle::ReactToVehicleDamage(CPed*)
run_case CVehicle veh_w14_e288_x   # 84/236 CVehicle::ReleasePickedUpEntityWithWinch()
run_case CVehicle veh_w14_e291_x   # 85/236 CVehicle::RemoveReplacementUpgrade(int)
run_case CVehicle veh_w14_e293_x   # 86/236 CVehicle::RemoveVehicleUpgrade(int)
run_case CVehicle veh_w14_e294_x   # 87/236 CVehicle::RemoveWinch()
run_case CVehicle veh_w14_e295_x   # 88/236 CVehicle::ScanAndMarkTargetForHeatSeekingMissile(CEntity*)
run_case CVehicle veh_w14_e296_x   # 89/236 CVehicle::SetComponentAtomicAlpha(RpAtomic*, int)
run_case CVehicle veh_w14_e297_x   # 90/236 CVehicle::SetComponentRotation(RwFrame*, int, float, bool)
run_case CVehicle veh_w14_e303_x   # 91/236 CVehicle::SetRopeHeightForHeli(float)
run_case CVehicle veh_w14_e304_x   # 92/236 CVehicle::SetTappedGasTankVehicle(CEntity*)
run_case CVehicle veh_w14_e305_x   # 93/236 CVehicle::SetTransmissionRotation(RwFrame*, float, float, CVector, bool)
run_case CVehicle veh_w14_e310_x   # 94/236 CVehicle::SpecialEntityCalcCollisionSteps(bool&, bool&)
run_case CVehicle veh_w14_e313_x   # 95/236 CVehicle::UpdateTractorLink(bool, bool)
run_case CVehicle veh_w14_e315_x   # 96/236 CVehicle::UpdateWinch()
run_case CVehicle veh_w14_e320_x   # 97/236 CVehicle::~CVehicle()
run_case CVehicle veh_w14_e321_x   # 98/236 CVehicle::~CVehicle()
run_case CVehicle veh_w14_e390_x   # 99/236 CVehicle::DoPlaneGunFireFX(CWeapon*, CVector&, CVector&, int)
run_case CVehicle veh_w14_e392_x   # 100/236 CVehicle::FillVehicleWithPeds(bool)
run_case CVehicle veh_w14_e393_x   # 101/236 CVehicle::FireHeatSeakingMissile(CEntity*, eOrdnanceType, bool)
run_case CVehicle veh_w14_e407_x   # 102/236 CVehicle::ResetAfterRender()
run_case CVehicle veh_w14_e409_x   # 103/236 CVehicle::SetupPassenger(int, int, bool, bool)
run_case CVehicle veh_w14_e410_x   # 104/236 CVehicle::SetupRender()
finish_group CVehicle
```

### Vehicle CAutomobile — 30 case

```sh
run_case CAutomobile veh_w14_e3_x   # 105/236 CAutomobile::BurstTyre(unsigned char, bool)
run_case CAutomobile veh_w14_e4_x   # 106/236 CAutomobile::CAutomobile(int, unsigned char, unsigned char)
run_case CAutomobile veh_w14_e5_x   # 107/236 CAutomobile::CAutomobile(int, unsigned char, unsigned char)
run_case CAutomobile veh_w14_e6_x   # 108/236 CAutomobile::CloseAllDoors()
run_case CAutomobile veh_w14_e11_x   # 109/236 CAutomobile::DoHoverSuspensionRatios()
run_case CAutomobile veh_w14_e21_x   # 110/236 CAutomobile::GetTowBarPos(CVector&, bool, CVehicle*)
run_case CAutomobile veh_w14_e22_x   # 111/236 CAutomobile::GetTowHitchPos(CVector&, bool, CVehicle*)
run_case CAutomobile veh_w14_e27_x   # 112/236 CAutomobile::PlaceOnRoadProperly()
run_case CAutomobile veh_w14_e32_x   # 113/236 CAutomobile::PopDoor(int, eDoors, bool)
run_case CAutomobile veh_w14_e36_x   # 114/236 CAutomobile::ProcessCarWheelPair(int, int, float, CVector*, CVector*, float, float, float, bool)
run_case CAutomobile veh_w14_e37_x   # 115/236 CAutomobile::ProcessEntityCollision(CEntity*, CColPoint*)
run_case CAutomobile veh_w14_e49_x   # 116/236 CAutomobile::SetDoorDamage(eDoors, bool)
run_case CAutomobile veh_w14_e55_x   # 117/236 CAutomobile::SetUpWheelColModel(CColModel*)
run_case CAutomobile veh_w14_e56_x   # 118/236 CAutomobile::SetupDamageAfterLoad()
run_case CAutomobile veh_w14_e58_x   # 119/236 CAutomobile::SetupSuspensionLines()
run_case CAutomobile veh_w14_e66_x   # 120/236 CAutomobile::UpdateWheelMatrix(int, int)
run_case CAutomobile veh_w14_e68_x   # 121/236 CAutomobile::dmgDrawCarCollidingParticles(CVector const&, float, eWeaponType)
run_case CAutomobile veh_w14_e69_x   # 122/236 CAutomobile::~CAutomobile()
run_case CAutomobile veh_w14_e70_x   # 123/236 CAutomobile::~CAutomobile()
run_case CAutomobile veh_w14_e322_x   # 124/236 CAutomobile::BlowUpCar(CEntity*, unsigned char)
run_case CAutomobile veh_w14_e323_x   # 125/236 CAutomobile::BlowUpCarCutSceneNoExtras(bool, bool, bool, bool)
run_case CAutomobile veh_w14_e325_x   # 126/236 CAutomobile::CustomCarPlate_AfterRenderingStop(CVehicleModelInfo*)
run_case CAutomobile veh_w14_e326_x   # 127/236 CAutomobile::CustomCarPlate_BeforeRenderingStart(CVehicleModelInfo*)
run_case CAutomobile veh_w14_e327_x   # 128/236 CAutomobile::PreRender()
run_case CAutomobile veh_w14_e328_x   # 129/236 CAutomobile::ProcessAI(unsigned int&)
run_case CAutomobile veh_w14_e330_x   # 130/236 CAutomobile::ProcessControl()
run_case CAutomobile veh_w14_e331_x   # 131/236 CAutomobile::ProcessControlCollisionCheck(bool)
run_case CAutomobile veh_w14_e332_x   # 132/236 CAutomobile::ProcessControlInputs(unsigned char)
run_case CAutomobile veh_w14_e333_x   # 133/236 CAutomobile::Render()
run_case CAutomobile veh_w14_e334_x   # 134/236 CAutomobile::Teleport(CVector, unsigned char)
finish_group CAutomobile
```

### Vehicle CBike — 21 case

```sh
run_case CBike veh_w14_e71_x   # 135/236 CBike::BurstTyre(unsigned char, bool)
run_case CBike veh_w14_e72_x   # 136/236 CBike::CBike(int, unsigned char)
run_case CBike veh_w14_e73_x   # 137/236 CBike::CBike(int, unsigned char)
run_case CBike veh_w14_e74_x   # 138/236 CBike::CalculateLeanMatrix()
run_case CBike veh_w14_e80_x   # 139/236 CBike::GetCorrectedWorldDoorPosition(CVector&, CVector, CVector)
run_case CBike veh_w14_e81_x   # 140/236 CBike::PlaceOnRoadProperly()
run_case CBike veh_w14_e85_x   # 141/236 CBike::ProcessDrivingAnims(CPed*, unsigned char)
run_case CBike veh_w14_e86_x   # 142/236 CBike::ProcessEntityCollision(CEntity*, CColPoint*)
run_case CBike veh_w14_e87_x   # 143/236 CBike::ProcessRiderAnims(CPed*, CVehicle*, CRideAnimData*, tBikeHandlingData*, short)
run_case CBike veh_w14_e89_x   # 144/236 CBike::SetRemoveAnimFlags(CPed*)
run_case CBike veh_w14_e90_x   # 145/236 CBike::SetUpWheelColModel(CColModel*)
run_case CBike veh_w14_e92_x   # 146/236 CBike::SetupSuspensionLines()
run_case CBike veh_w14_e94_x   # 147/236 CBike::~CBike()
run_case CBike veh_w14_e95_x   # 148/236 CBike::~CBike()
run_case CBike veh_w14_e335_x   # 149/236 CBike::BlowUpCar(CEntity*, unsigned char)
run_case CBike veh_w14_e336_x   # 150/236 CBike::PreRender()
run_case CBike veh_w14_e338_x   # 151/236 CBike::ProcessControl()
run_case CBike veh_w14_e339_x   # 152/236 CBike::ProcessControlCollisionCheck(bool)
run_case CBike veh_w14_e340_x   # 153/236 CBike::ProcessControlInputs(unsigned char)
run_case CBike veh_w14_e341_x   # 154/236 CBike::Render()
run_case CBike veh_w14_e342_x   # 155/236 CBike::Teleport(CVector, unsigned char)
finish_group CBike
```

### Vehicle CHeli — 13 case

`InitHelis` tidak punya varian `_x` (hanya base/`_v`): kandidat extent memset 0x6C (a2 §2.3) TIDAK teruji run ini, jangan simpulkan dari kelas ini.

```sh
run_case CHeli veh_w14_e120_x   # 156/236 CHeli::CHeli(int, unsigned char)
run_case CHeli veh_w14_e121_x   # 157/236 CHeli::CHeli(int, unsigned char)
run_case CHeli veh_w14_e124_x   # 158/236 CHeli::Post_SearchLightCone()
run_case CHeli veh_w14_e125_x   # 159/236 CHeli::Pre_SearchLightCone()
run_case CHeli veh_w14_e127_x   # 160/236 CHeli::SearchLightCone(int, CVector, CVector, float, float, unsigned char, unsigned char, CVector*, CVector*, CVector*, bool, float, float, float, float)
run_case CHeli veh_w14_e128_x   # 161/236 CHeli::SendDownSwat()
run_case CHeli veh_w14_e131_x   # 162/236 CHeli::~CHeli()
run_case CHeli veh_w14_e132_x   # 163/236 CHeli::~CHeli()
run_case CHeli veh_w14_e354_x   # 164/236 CHeli::GenerateHeli(CPed*, bool)
run_case CHeli veh_w14_e356_x   # 165/236 CHeli::PreRender()
run_case CHeli veh_w14_e357_x   # 166/236 CHeli::ProcessControl()
run_case CHeli veh_w14_e360_x   # 167/236 CHeli::RenderAllHeliSearchLights()
run_case CHeli veh_w14_e361_x   # 168/236 CHeli::UpdateHelis()
finish_group CHeli
```

### Vehicle CTrain — 12 case

Timeout historis: mode-3 menambah lane `gbModelViewer`+TrainType=1, tapi `pTrackNodes`/`NumTrackNodes` tetap belum di-seed (a2 §2.2.5) — timeout bertahan di sini bukan bukti bug source.

```sh
run_case CTrain veh_w14_e182_x   # 169/236 CTrain::CTrain(int, unsigned char)
run_case CTrain veh_w14_e183_x   # 170/236 CTrain::CTrain(int, unsigned char)
run_case CTrain veh_w14_e190_x   # 171/236 CTrain::FindMaximumSpeedToStopAtStations(float*)
run_case CTrain veh_w14_e203_x   # 172/236 CTrain::RemoveOneMissionTrain(CTrain*)
run_case CTrain veh_w14_e209_x   # 173/236 CTrain::SkipToNextAllowedStation(CTrain*)
run_case CTrain veh_w14_e210_x   # 174/236 CTrain::~CTrain()
run_case CTrain veh_w14_e211_x   # 175/236 CTrain::~CTrain()
run_case CTrain veh_w14_e380_x   # 176/236 CTrain::CreateMissionTrain(CVector, bool, unsigned int, CTrain**, CTrain**, int, int, bool)
run_case CTrain veh_w14_e381_x   # 177/236 CTrain::DoTrainGenerationAndRemoval()
run_case CTrain veh_w14_e382_x   # 178/236 CTrain::InitTrains()
run_case CTrain veh_w14_e384_x   # 179/236 CTrain::ProcessControl()
run_case CTrain veh_w14_e389_x   # 180/236 CTrain::Teleport(CVector, unsigned char)
finish_group CTrain
```

### Vehicle CTrailer — 11 case

```sh
run_case CTrailer veh_w14_e168_x   # 181/236 CTrailer::BreakTowLink()
run_case CTrailer veh_w14_e169_x   # 182/236 CTrailer::CTrailer(int, unsigned char)
run_case CTrailer veh_w14_e170_x   # 183/236 CTrailer::CTrailer(int, unsigned char)
run_case CTrailer veh_w14_e171_x   # 184/236 CTrailer::GetTowBarPos(CVector&, bool, CVehicle*)
run_case CTrailer veh_w14_e173_x   # 185/236 CTrailer::ProcessEntityCollision(CEntity*, CColPoint*)
run_case CTrailer veh_w14_e178_x   # 186/236 CTrailer::SetupSuspensionLines()
run_case CTrailer veh_w14_e179_x   # 187/236 CTrailer::~CTrailer()
run_case CTrailer veh_w14_e180_x   # 188/236 CTrailer::~CTrailer()
run_case CTrailer veh_w14_e377_x   # 189/236 CTrailer::PreRender()
run_case CTrailer veh_w14_e378_x   # 190/236 CTrailer::ProcessAI(unsigned int&)
run_case CTrailer veh_w14_e379_x   # 191/236 CTrailer::ProcessControl()
finish_group CTrailer
```

### Vehicle CBoat — 10 case

Fail-only historis sebagian retained-seed lane (`ProcessBoatControl` lastImmersion); mode-3 menolkan immersion — diff yang tersisa sesudah itu baru diskriminatif.

```sh
run_case CBoat veh_w14_e105_x   # 192/236 CBoat::CBoat(int, unsigned char)
run_case CBoat veh_w14_e106_x   # 193/236 CBoat::CBoat(int, unsigned char)
run_case CBoat veh_w14_e117_x   # 194/236 CBoat::~CBoat()
run_case CBoat veh_w14_e118_x   # 195/236 CBoat::~CBoat()
run_case CBoat veh_w14_e346_x   # 196/236 CBoat::BlowUpCar(CEntity*, unsigned char)
run_case CBoat veh_w14_e348_x   # 197/236 CBoat::PreRender()
run_case CBoat veh_w14_e349_x   # 198/236 CBoat::ProcessControl()
run_case CBoat veh_w14_e350_x   # 199/236 CBoat::ProcessControlInputs(unsigned char)
run_case CBoat veh_w14_e351_x   # 200/236 CBoat::Render()
run_case CBoat veh_w14_e352_x   # 201/236 CBoat::Teleport(CVector, unsigned char)
finish_group CBoat
```

### Vehicle CBmx — 9 case

```sh
run_case CBmx veh_w14_e96_x   # 202/236 CBmx::CBmx(int, unsigned char)
run_case CBmx veh_w14_e97_x   # 203/236 CBmx::CBmx(int, unsigned char)
run_case CBmx veh_w14_e100_x   # 204/236 CBmx::ProcessBunnyHop()
run_case CBmx veh_w14_e101_x   # 205/236 CBmx::ProcessDrivingAnims(CPed*, unsigned char)
run_case CBmx veh_w14_e102_x   # 206/236 CBmx::~CBmx()
run_case CBmx veh_w14_e103_x   # 207/236 CBmx::~CBmx()
run_case CBmx veh_w14_e343_x   # 208/236 CBmx::PreRender()
run_case CBmx veh_w14_e344_x   # 209/236 CBmx::ProcessAI(unsigned int&)
run_case CBmx veh_w14_e345_x   # 210/236 CBmx::ProcessControl()
finish_group CBmx
```

### Vehicle CMonsterTruck — 9 case

```sh
run_case CMonsterTruck veh_w14_e133_x   # 211/236 CMonsterTruck::CMonsterTruck(int, unsigned char)
run_case CMonsterTruck veh_w14_e134_x   # 212/236 CMonsterTruck::CMonsterTruck(int, unsigned char)
run_case CMonsterTruck veh_w14_e136_x   # 213/236 CMonsterTruck::ProcessEntityCollision(CEntity*, CColPoint*)
run_case CMonsterTruck veh_w14_e139_x   # 214/236 CMonsterTruck::SetupSuspensionLines()
run_case CMonsterTruck veh_w14_e140_x   # 215/236 CMonsterTruck::~CMonsterTruck()
run_case CMonsterTruck veh_w14_e141_x   # 216/236 CMonsterTruck::~CMonsterTruck()
run_case CMonsterTruck veh_w14_e362_x   # 217/236 CMonsterTruck::PreRender()
run_case CMonsterTruck veh_w14_e363_x   # 218/236 CMonsterTruck::ProcessControl()
run_case CMonsterTruck veh_w14_e364_x   # 219/236 CMonsterTruck::ProcessControlCollisionCheck(bool)
finish_group CMonsterTruck
```

### Vehicle CQuadBike — 9 case

```sh
run_case CQuadBike veh_w14_e158_x   # 220/236 CQuadBike::CQuadBike(int, unsigned char)
run_case CQuadBike veh_w14_e159_x   # 221/236 CQuadBike::CQuadBike(int, unsigned char)
run_case CQuadBike veh_w14_e161_x   # 222/236 CQuadBike::ProcessDrivingAnims(CPed*, unsigned char)
run_case CQuadBike veh_w14_e165_x   # 223/236 CQuadBike::SetupSuspensionLines()
run_case CQuadBike veh_w14_e166_x   # 224/236 CQuadBike::~CQuadBike()
run_case CQuadBike veh_w14_e167_x   # 225/236 CQuadBike::~CQuadBike()
run_case CQuadBike veh_w14_e373_x   # 226/236 CQuadBike::PreRender()
run_case CQuadBike veh_w14_e375_x   # 227/236 CQuadBike::ProcessControl()
run_case CQuadBike veh_w14_e376_x   # 228/236 CQuadBike::ProcessControlInputs(unsigned char)
finish_group CQuadBike
```

### Vehicle CPlane — 8 case

```sh
run_case CPlane veh_w14_e144_x   # 229/236 CPlane::CPlane(int, unsigned char)
run_case CPlane veh_w14_e145_x   # 230/236 CPlane::CPlane(int, unsigned char)
run_case CPlane veh_w14_e150_x   # 231/236 CPlane::ProcessFlyingCarStuff()
run_case CPlane veh_w14_e154_x   # 232/236 CPlane::SwitchAmbientPlanes(bool)
run_case CPlane veh_w14_e156_x   # 233/236 CPlane::~CPlane()
run_case CPlane veh_w14_e157_x   # 234/236 CPlane::~CPlane()
run_case CPlane veh_w14_e369_x   # 235/236 CPlane::PreRender()
run_case CPlane veh_w14_e370_x   # 236/236 CPlane::ProcessControl()
finish_group CPlane
```

## Kriteria triase hasil `_x`

| Hasil | Arti | Tindak lanjut |
|---|---|---|
| pass | Varian mode-3 lulus A/B untuk simbol itu | Naik verified lewat apply per tahap (RUN-PLAN §8) dari file per-case yang selamat ter-pull. Untuk klaster gate/empty-state (Render/PreRender/SetupRender, ProcessControl/ProcessAI orkestrasi, BlowUpCar/Teleport/generation, clothes file, water render — a2 §2.4) pass hanya membuktikan lane kosong/gate: catat label parsial eksplisit di RESULTS.md, jangan klaim perilaku fungsi penuh. |
| fail, diff = byte seed dipertahankan orig vs ditulis rev | Retained-seed lane fixture (a2 §2.1.5), bukan bug source | Nolkan lane itu di varian berikutnya atau kecualikan per-lane dengan catatan; jangan mask membabi buta (lane sama bisa menyembunyikan deviasi nyata). Contoh teramati: pitch roda `@0xA44`, `ProcessBoatControl` lastImmersion, ctor CVehicle `@0x522` TargetCoors.y. |
| fail, diff diskriminatif kandidat §2.3 | Deviasi reversed nyata mulai terbukti | Baru sesudah ini fix source boleh ditulis, per kandidat di tabel bawah, dengan diff `_x` sebagai bukti. Sebelum hasil `_x`: **jangan fix** — semua kandidat INFERENSI satu lane. |
| fail lain | Divergensi nyata atau ekspektasi adapter salah | Antrean triase host (disasm dulu); jangan ubah ekspektasi hanya agar hijau (RUN-PLAN §9). |
| crash | Dominan historis Vehicle (169/189 crash-only): fixture/state, bukan beda nilai | Kelompokkan per klaster: crash massal `checks=0` satu klaster = fixture rusak, bukan puluhan bug source. Sisa yang memang diperkirakan crash di `_x`: clone/destroy clump hidup di ctor/dtor subkelas, atomic heap upgrade/component, anim-blend, state world/streaming/audio di ProcessControl/BlowUpCar/Teleport/generation (header test_wave14). Itu antrean fixture clump koheren (a2 §3 langkah 7), bukan fix source. |
| timeout | Ped: keluarga loader/population/process; Vehicle train: track belum di-seed | Jangan simpulkan bug source. Train: seed `pTrackNodes`/`NumTrackNodes` dulu (a2 §3 langkah 5). Ped timeout di luar 47 ini memang tidak punya varian `_x`. |
| summary `cases!=1`/hilang | Run tidak tuntas/tertimpa | Ulang case itu sebelum lanjut klaster/kelas berikut; file parsial sah hanya untuk case yang barisnya sudah tertulis. |

### Kandidat §2.3 — jangan di-fix sebelum hasil `_x` case ini

| Kandidat | Case `_x` | Diskriminasi yang dibangun mode-3 | Baca hasil |
|---|---|---|---|
| `CVehicle::CanPedEnterCar` kondisi `|upZ|<=0.1` dugaan terbalik | `veh_w14_e232_x` | upZ {0.2,-0.2,0.1,-0.1} | orig=0/rev=1 bertahan di lane batas = kondisi rev salah; cocok semua lane = dugaan gugur, fail lama lane fixture. |
| `GetPlaneGunsPosition`/`GetPlaneOrdnancePosition` rev membaca dummy model-info+0x6D8 | `veh_w14_e259_x`, `veh_w14_e260_x` | seed posisi structure (100+j,200+j,300+j) agar x menyebut indeksnya | x orig menyebut indeks structure yang dibaca orig; bandingkan indeks rev, bukan hanya beda nilai. |
| `ScanAndMarkTargetForHeatSeekingMissile` stub dugaan (orig nullptr vs rev argumen) | `veh_w14_e295_x` | argumen nullptr | Tetap beda dengan nullptr = stub/gate rev nyata; cocok = beda lama dari argumen fixture. |
| `AddSingleWheelParticles` return orig=-1 rev=1 (uint32 tak dimask) | `veh_w14_e220_x` | col-point nullptr | Beda bertahan = jalur return rev; cocok = lane col-point fixture. |
| `DoHeadLightEffect`/`DoTailLightEffect` gate byte lights-on 0x720=0x0F dugaan | `veh_w14_e249_x`, `veh_w14_e253_x` | mode-3 menolkan byte 0x720 | Cek dulu flags Entry saat ini: a2 mencatat return bool tapi flags=16 void di proposal lama — bila masih void, return tidak dibandingkan dan pass/fail tidak menilai kandidat ini. Beda bertahan sesudah byte nol = gate lain/source. |
| `CHeli::InitHelis` extent memset 0x6C | — (tidak ada `_x`) | `_v` mengisi 0xA5 diagnostik saja | Tidak teruji run ini; tetap BELUM TERBUKTI, jangan fix dari hasil kelas CHeli. |

Sesudah 236 tuntas: apply dari file per-case (bukan file gabungan klaster — gabungan memuat baris loaded/summary berulang; `apply_verified.py` per file per-case, atau saring baris status saja bila integrator memilih), catat pass/fail/crash/timeout per klaster/kelas + detik nyata dari `run-log.tsv` di RESULTS.md, dan putuskan langkah a2 §3 berikutnya dari pola crash/fail yang tersisa (split water 35, global bersama, seed rope/track/weapon/hierarchy) — bukan dari angka total saja.
