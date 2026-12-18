# 10 — CWeapon + AI (CCarCtrl/CPathFind) + CPathFind Save/Load

Worker 10/10 slice SAVELOAD+ENTITY/COLLISION/WEAPONS/AI. Proposal saja —
tidak ada file bersama disentuh, tidak commit/push, tidak perangkat/ADB,
kode reversed tidak diubah. Draft adapter: `10-cweapon-ai.cpp` di folder
ini (belum masuk `device-test/native/tests/`, belum di-build, belum jalan
di perangkat).

## Koreksi hitungan (penting)

Tugas menyebut "±53 fungsi". Ledger saat penulisan (verified
9.510/18.265) memberi, untuk irisan persis yang disebut tugas
(subsystem `Weapons` class `CWeapon`; subsystem `AI/Population` class
`CCarCtrl`/`CPathFind`):

| Kelompok | Baris belum-verified |
|---|---|
| CWeapon (Weapons) | 29 |
| CCarCtrl (AI/Population) | 10 |
| CPathFind (AI/Population) | 5 |
| **Subtotal sesuai tugas** | **44** |
| CPathFind::Save/Load (subsystem SaveLoad, ditambah karena nama slice) | 2 |
| **Total proposal ini** | **46** |

Sisa class yang sama di subsystem `Platform/Input` (CCarCtrl 88,
CPathFind 32) **bukan** kelompok ini — CCarCtrl-nya sudah dikerjakan
worker platform (`device-test/proposals/platform/01-ccarctrl.md`), jadi
tidak diduplikasi di sini. Kalau integrator ternyata maksudnya seluruh
class tanpa filter subsystem (29+98+39=166), proposal ini + 01-ccarctrl
menutup CWeapon semua + CCarCtrl semua; yang belum ada proposalnya
tinggal CPathFind Platform/Input 32 fungsi (LoadPathFindData,
DoPathSearch, GeneratePedCreationCoors, UpdateStreaming, dst.) —
dicatat di §Kebutuhan state karena fixture-nya sama.

## Ringkasan klasifikasi

A = bisa A/B penuh terisolasi (fake object + global ter-seed kedua sisi
+ `srand` ulang; jalur utama terjangkau). B = parsial (hanya guard/
subset cabang, atau butuh fixture tambahan yang bisa dibangun tapi
efek callee tak seluruhnya terbandingkan). C = tidak-bisa terisolasi
secara jujur.

| Kelompok | A | B | C | Total |
|---|---|---|---|---|
| CWeapon | 4 | 24 | 1 | 29 |
| CCarCtrl (AI) | 10 | 0 | 0 | 10 |
| CPathFind (AI) | 5 | 0 | 0 | 5 |
| CPathFind Save/Load | 2 | 0 | 0 | 2 |
| **Total** | **21** | **24** | **1** | **46** |

Catatan kejujuran klaim (sama seperti worker lain): fungsi B yang hanya
menguji guard/early-out **tidak boleh** naik `verified` dari cakupan itu
saja. Draft `.cpp` mengimplementasikan semua A + guard B terkuat;
simbol B tetap dicantumkan di `DT_TEST` draft agar integrator bisa
memisahkannya ke case sendiri, bukan untuk menaikkan ledger.

## Fakta kunci yang menentukan desain

1. **Simbol rev vs asli.** Hanya simbol *terdefinisi* di kode reversed
   yang di-prefix `rev_` (`device-test/build_apk.sh`); referensi
   `ext_*` (asm-label mangled asli) di TU reversed ikut ter-rename bila
   callee-nya terdefinisi di arsip reversed, dan terikat ke definisi
   **asli** libGTASA (DT_NEEDED) bila belum. Akibatnya:
   - `aWeaponInfo[80]` (0x70/slot), `ThePaths` (0x4CA8),
     `CWeapon::ms_PelletTestCol`, statik CCarCtrl/CTimer/CWorld:
     ada salinan orig dan rev terpisah → **wajib seed keduanya**
     (preseden `seedWeaponInfo` di `test_hud_weapons.cpp`, instance
     lokal 0x4CA8 di `test_platform_world.cpp`).
   - Callee yang sudah reversed (mis. `CWeaponInfo::GetWeaponInfo`,
     `CCollision::DistToLine`, `CPed::IsPlayer`,
     `CWorld::FindObjectsInRange`, `CGenericGameStorage::_SaveData…`)
     jalan di sisi rev masing-masing — aman.
   - Callee belum-reversed yang memutasi state global asli (FX manager,
     audio, event group global, pad, corona/light array bila belum
     terdefinisi rev) akan dijalankan **kedua sisi ke state asli yang
     sama** → kontaminasi/asimetri. Ini alasan utama kebanyakan
     Fire* hanya B/C.
2. **Layout TERAMATI** (VALIDATE_* di header): `CWeapon` 0x20
   (type 0x00, state 0x04, clip 0x08, total 0x0C, timer 0x10,
   firstPerson 0x14, fxSys 0x18); `CWeaponInfo` 0x70 (fireType 0x00,
   targetRange 0x04, weaponRange 0x08, modelId 0x0C/0x10, ammo 0x20,
   damage 0x22, fireOffset 0x24, accuracy 0x38, aimOffsetIndex 0x6C);
   `CPathFind` 0x4CA8 (apHashTable 0x08, pNodes[72] 0x1008,
   pLinks 0x1248, pAdjacentNodes 0x1488, pAdjacentNodesDist 0x16C8,
   pAdjacentNodesFlags 0x1908, pAdjacentLinks 0x1B48, NumNodes 0x1FC8,
   NumAdjNodesOnList 0x2448, Old/NewAdjNodeIndex 0x2568/0x3568,
   NumNodeSwitches 0x458C, NodeSwitches[64] 0x4590);
   `CPathNode` 0x28 (coors int16×8 di 0x10, IndexAdjacentNodes 0x18,
   Address 0x1A, Width 0x1E, NumberAdjNodes nibble 0x20);
   `CCarPathLink` 0xE (coors 0x00, Node1 0x04, DirXb/DirYb 0x08/0x09,
   Width 0x0A, lanes 0x0B); `CNodeAddress` 0x4 (Region/Index uint16,
   kosong = 0xFFFF); `CLinkAddress` 0x2 (region<<10|index).
   **Peringatan bitfield:** salinan layout `CPathNode` di
   `Vehicles/CarCtrl.cpp` menukar urutan bit byte 0x21/0x22 terhadap
   `Core/PathFind.h` (dicatat di header PathFind.h). Seed byte mentah
   identik di kedua sisi; A/B justru akan menangkap beda tafsir ini —
   jangan "diperbaiki" di adapter.
3. **Quirk global-vs-this CPathFind:** `These2NodesAreAdjacent` dan
   `FindLinkBetweenNodes` membaca `ThePaths` global, bukan `this`
   (TERAMATI, komentar di PathFind.cpp). Adapter harus seed
   `ThePaths` orig+rev, `this` boleh dummy. `FindLinkBetweenNodes`
   scan-nya tak terbatas bila `b` bukan tetangga `a` — input uji wajib
   menjamin `b` ada di daftar adjacency, atau kedua sisi crash
   (fork-per-case mencatatnya, tapi tidak membuktikan apa-apa).
4. **`rand()` bersama:** libc rand satu proses untuk kedua sisi;
   `srand(seed)` persis sebelum panggilan orig dan rev di mana pun
   callee mengonsumsi rand (SetUpPelletCol, AddGunshell,
   FireInstantHitFromCar, FireAreaEffect flamethrower). Beberapa
   fungsi `srand(ForcedRandomSeed)` sendiri (kelompok platform).
5. **Badan reversed sebagian INFERENSI:** terutama CCarCtrl
   (PickNextNodeForPlayer = delegasi, DealWithBend_Racing mengabaikan
   Link3/4 — kelompok platform) dan potongan Weapon.cpp (operand
   CrossProduct SetUpPelletCol, argumen trailing RegisterCorona
   LaserScopeDot). A/B yang gagal di titik itu adalah temuan, bukan
   alasan melonggarkan adapter.

## Kebutuhan state (weapon.dat, path nodes, ped/vehicle)

### weapon.dat / aWeaponInfo
- Semua fungsi CWeapon membaca `Info(type,skill)` →
  `aWeaponInfo` (80 slot: STD 0..46, POOR/PRO/SPECIAL untuk tipe
  skill 22..32 di offset +25/+36/+47). **Tidak perlu file** untuk
  28/29 fungsi: seed tabel sintetis identik kedua sisi persis pola
  `seedWeaponInfo` yang sudah verified (fireType siklus, modelId −1
  agar tidak AddRef, clip ammo bervariasi termasuk negatif/nol) —
  diperluas di draft dengan targetRange/weaponRange/accuracy/
  fireOffset/damage/aimOffsetIndex deterministik, karena fungsi
  kelompok ini membaca field itu (yang verified sebelumnya tidak).
- Satu-satunya yang benar-benar butuh file: `InitialiseWeapons` →
  `CWeaponInfo::Initialise` → `LoadWeaponData` membuka
  `DATA\WEAPON.DAT` via CFileMgr. Agar A/B jujur: salin subset cache
  game (read-only, aturan README device-test) `DATA/WEAPON.DAT` ke
  external files dir app uji dan pastikan root CFileMgr kedua sisi
  menunjuk ke sana; lalu bandingkan `aWeaponInfo` 80×0x70 sesudahnya.
  Tanpa file, kedua sisi sama-sama gagal baca — itu hanya membuktikan
  jalur gagal, kelas B. `ShutdownWeapons`/`UpdateWeapons` tidak butuh
  file bila array shot/explosion/projectile/bullet di-seed kosong
  (count 0) kedua sisi; membandingkan isi array sesudah update dengan
  entri hidup adalah fixture tambahan (B-kuat).

### Path nodes (graf sintetis, bukan nodes*.dat)
- 5 fungsi AI CPathFind + FindGhostRoadHeight/FindPerc/StopCar cukup
  dengan **graf sintetis 1–2 region**: array `CPathNode[16]`,
  `CCarPathLink[16]`, adjacency `CNodeAddress[]` + dist/flags/links
  sejajar, dengan slack sesudah `NumAdjNodesOnList` untuk
  AddDynamicLink (scan melompat +12 sampai Region==0xFFFF).
  Tulis pointer yang sama ke `ThePaths` orig dan rev untuk fungsi
  read-only; array terpisah per sisi untuk yang memutasi
  (AddDynamicLink_For1Node). Region lain null, `NumNodes` dsb.
  konsisten. Ini fixture F-path yang sama dengan yang dibutuhkan
  worker platform (16 fungsi B di sana) — bangun sekali, pakai bersama.
- File `data/paths/nodes%d.dat` hanya dibutuhkan
  LoadPathFindData/UnLoadPathFindData (kelompok Platform/Input,
  bukan proposal ini): format TERAMATI dari PathFind.cpp — 5×int32
  header (NumNodes, NumCar, NumPed, NumLinks, NumAdj), node 0x1C/file
  → 0x28 memori, link 0xE, adjacency 4B+0x300 slack, links 2B,
  dist/flags 1B+0xC0 slack. Graf sintetis di atas sengaja meniru
  bentuk memori hasil load itu, jadi tidak perlu file asli.

### Ped/vehicle state (fake buffer ABI)
- Kendaraan fake 0xC68 (stride pool; menutup CAutomobile/CHeli/CPlane)
  + matrix 0x48 terpisah; seed: m_pMat+0x18, pos sederhana+0x08,
  modelIndex int16+0x32, m_info+0x5A (type bit0-2: 2 kendaraan,
  3 ped, 1 building, 4 object; status bit3-7), MoveSpeed+0x68,
  AutoPilot+0x4C0 (OldNode+0x4C0, NewNode+0x4C4, link+0x4D4/+0x4D6,
  DrivingMode+0x4EA, Mission+0x4EB, target+0x51C, pTargetEntity+0x550,
  CruiseSpeed/SpeedMultiplier+0x4F8..), flags+0x568, driver+0x5A0,
  passengers+0x5A8..+0x5E0, ForcedRandomSeed uint16+0x59E,
  baseVehicleType int32+0x734 (9=boat), health float+0x634.
  Bandingkan buffer+matrix; lane pointer (m_pMat, driver, target)
  dinormalisasi/dikecualikan, jangan memcmp pointer mentah antar sisi.
- Ped fake 0x9C8 (stride pool ped): m_info+0x5A type 3, matrix+0x18,
  clump+0x20 (null bila jalur anim dihindari), playerData+0x540
  (null = bukan player untuk kebanyakan gerbang), flags+0x584/+0x585,
  health+0x6AC, pedType/gang+0x720, vehicle+0x708, attached+0x150,
  weaponSkill dibaca via `CPed::GetWeaponSkill` (sudah reversed).
- Model-info/col fake: `CModelInfo::ms_modelInfoPtrs` kedua sisi →
  array adapter (≥612 entri untuk model kendaraan 400..611; preseden
  wave14 4096), entri → info dengan m_pColModel+0x30 → col bounds
  (min+0x00, max+0x0C… radius+0x24 — offset yang dibaca kelompok ini:
  col+0x04 rear, +0x0C halfWidth, +0x10 front, +0x24 radius).
- Pool fake: `CPools::ms_pVehiclePool`/`ms_pPedPool` kedua sisi →
  {objects, byteMap, size} stride 0xC68/0x9C8, slot hidup flag≥0,
  kosong <0; restore pointer global sesudah case. Return pointer
  (PickTarget/FindNearest) dibandingkan sebagai **indeks slot**, bukan
  alamat.
- Kamera: `TheCamera` kedua sisi, activeCam byte+0x5F=0, mode
  int16+0x186, front+0x2E0, source+0x2EC (offset absolut TERAMATI
  dari Weapon.cpp). Gerbang cam-mode FireSniper/FireM16/FireProjectile/
  TakePhotograph/TargetWeaponRangeMultiplier semua membaca ini.
- Timer: `CTimer::m_snTimeInMilliseconds`,
  `m_snPreviousTimeInMilliseconds`, `ms_fTimeStep` seed kedua sisi.
- Sektor dunia (hanya B aiming/LOS): `CWorld::ms_aRepeatSectors`
  kedua sisi menunjuk daftar F2 yang sama + `ms_nCurrentScanCode`;
  tanpa fixture ini sektor kosong = jalur "tidak ada target".

## Klasifikasi per fungsi

### CWeapon (29)

| Fungsi | Kelas | Alasan / jalur yang terjangkau |
|---|---|---|
| TargetWeaponRangeMultiplier 0x704A34 | **A** | Murni baca fake entity (type, +0x708, +0x150, +0x734) + IsPlayer + cam-mode ter-seed. Semua cabang 1.0/2.0/3.0 terjangkau. |
| EvaluateTargetForHeatSeekingMissile 0x708AA8 | **A** | Geometri murni + DistToLine (verified). Fake target pos/matrix. |
| PickTargetForHeatSeekingMissile 0x706C08 | **A** | Fake vehicle pool kedua sisi; bandingkan indeks slot pemenang + skor via Evaluate. |
| SetUpPelletCol 0x7058D4 | **A** | Pre-alloc ms_PelletTestCol+colData lines[15] kedua sisi (hindari AllocateData), seed fWeaponSpreadRate + PELLET_COL_SCALE_RATIO_MULT, srand ulang; bandingkan matrix + lines + bounds. Cabang building/ped-owner/non-ped semua terjangkau. |
| InitialiseWeapons 0x700A8C | B | Delegasi 5×Initialise + 2 statik foto. Penuh hanya dengan WEAPON.DAT tersalin + root CFileMgr (lihat state); tanpa file hanya jalur gagal. |
| ShutdownWeapons 0x700AC8 | B | Delegasi 5×Shutdown + RemoveCollisionVolumes(ms_PelletTestCol). Array kosong ter-seed = kuat; entri hidup (FX/projectile) tak terbandingkan. |
| UpdateWeapons 0x700AF4 | B | Delegasi 4×Update. Array kosong = hampir A; entri hidup butuh fixture shot/explosion/projectile/bullet masing-masing. |
| Fire 0x700C64 | B | Guard state>1 / clip<1&total<1 (+offset first-person pada origin) teruji; jalur sukses = FireInstantHit/Projectile/AreaEffect + stat/cheat/pad. |
| FireSniper 0x701494→0x702B20 | B | Guard cam-mode (owner=player) teruji; sukses = AddBullet, pad shake, event gunshot/whizzed, InterestingEvents, MoonSize. |
| FireM16_1stPerson 0x702E54 | B | Guard cam-mode teruji; sukses = LOS dunia + HandleGunShot + pad. |
| FireProjectile 0x703274 | B | Guard cam-mode rocket-player + LOS NPC terhalang teruji; sukses = AddProjectile pool + crosshair/lock-on. |
| FireAreaEffect 0x703A2C | B | Tanpa guard; AddShot+DoWeaponEffect+ReportCrime selalu jalan. Fixture gaShotInfo+wanted membuatnya B-kuat untuk tipe non-FX; flamethrower = fire manager. |
| TakePhotograph 0x703D80 | B | origin=null+cam≠0x2E → false bersih; cam=0x2E+pool kosong → statik foto terbandingkan (IncrementStat/PictureTaken efek samping tak terbandingkan penuh). |
| FireFromCar 0x7042D4 | B | Guard state/clip teruji; sukses = FireInstantHitFromCar + audio driver + ammo/timer (bagian ammo/timer sendiri sebenarnya A bila callee-nya bisa diisolasi — tidak bisa). |
| FireInstantHitFromCar 0x704418 | B | Jalur boat-tanpa-driver murni geometri dummy+rand sampai DriveBy/FromCar2; jalur driver butuh skin-clump hierarchy. |
| ProcessLineOfSight 0x704988 | B | Wrapper HandleGunShot+GunShotSetsOilOnFire+CWorld LOS. Sektor kosong → false teruji; hit nyata butuh fixture sektor+col, dan dua callee pertama memutasi state (birds/shadows). |
| CheckForShootingVehicleOccupant 0x704B18 | B | Non-kendaraan & tanpa-occupant+non-glass teruji penuh; occupant butuh hierarchy bone, glass butuh col triangles+surfaceInfos (fixture bisa dibangun → B-kuat). |
| DoDriveByAutoAiming 0x704EEC | B | Skor murni di atas hasil FindObjectsInRange; butuh fixture sektor global. Tanpa sektor hanya jalur bestScore≥2.5. |
| DoDoomAiming 0x705290 | B | Sama + CanSeeEntity fake ped + LOS kosong. Fixture sektor → B-kuat, end.z terbandingkan. |
| DoTankDoomAiming 0x707284 | B | Sama + colRadius model-info fake. Fixture sektor → B-kuat. |
| AddGunshell 0x70572C | B | owner null / off-screen / kamera jauh (>10) early-return teruji; sukses = FxAddParticle ke g_fx asli bersama. |
| DoBulletImpact 0x705C7C | B | hit=null+owner non-ped = AddTrace saja (array trace ter-seed → B-kuat); hit ped/kendaraan = damage/event/audio/stat/tyre vtable. |
| GenerateDamageEvent 0x706888 | B | Victim mati (health≤0, blood/kicking off) → true via ctor/dtor stack; hidup = ComputeDamageResponse/anim/event-group. |
| DoWeaponEffect 0x706D5C | B | Tipe non-FX (kill-or-not, pola StopWeaponEffect verified) teruji; extinguisher/spraycan/flamethrower = CreateFxSystem g_fxMan bersama. |
| LaserScopeDot 0x706EBC | B | LOS kosong → false teruji; hit butuh sektor+CalcScreenCoors kamera ter-seed+RegisterCorona. |
| FireInstantHitFromCar2 0x707098 | B | Event+light+LOS kosong+DoBulletImpact-miss; fixture berat (event group, lights, wanted) → B-lemah. |
| Update 0x707730 | B | ped=null: FIRING/RELOADING-expiry/MELEE/default + fx-null/teargas teruji kuat; shotgun reload-sample audio + jalur anim butuh ped+assoc+aimOffsets. |
| FindNearestTargetEntityWithScreenCoors 0x7086D0 | B | Pool kosong → null teruji; terisi butuh RsGlobal+CurrentMissionName+CalcScreenCoors kamera+frenzy+player-vehicle serentak. |
| FireInstantHit 0x701494 | **C** | 5772 byte, tanpa guard bersih: spread/wobble kamera, taskUseGun, LOS, pellet col, event, light, audio, gunshell, stat — jalur sukses maupun miss menyentuh terlalu banyak state bersama untuk klaim terisolasi jujur. Bukti lewat Fire/FireFromCar guard + fungsi komponennya (SetUpPelletCol/DoBulletImpact B) saja. |

### CCarCtrl AI/Population (10) — semua A

| Fungsi | Kelas | Alasan |
|---|---|---|
| StopCarIfNodesAreInvalid 0x3B0FE8 | **A** | Baca pNodes ThePaths kedua sisi + 4 field AutoPilot fake; tulis bit 0x100 di +0x50B. |
| TestCollisionBetween2MovingRects_OnlyFrontBumper 0x3B2910 | **A** | Geometri murni + col bounds fake model-info. |
| TestCollisionBetween2MovingRects 0x3B2A8C | **A** | Slab test murni (INFERENSI ekuivalensi — A/B justru mengujinya). |
| SwitchVehicleToRealPhysics 0x3B2D18 | **A** | Tulis Mission/status/staticFrames + 2 timer dari CTimer ter-seed. |
| SlowCarDownForObject 0x3B2D4C | **A** | Geometri + radius col fake; *pSpeed keluar. |
| IsAnyoneParking 0x3B4D14 | **A** | Fake vehicle pool, mode+0x4EA 45..50 mask 0x33. |
| ThisVehicleShouldTryNotToTurn 0x3B4DA0 | **A** | Switch modelIndex murni. |
| FindGhostRoadHeight 0x3B5C80 | **A** | Interpolasi z dua node graf sintetis + pos fake; node kosong → 0. |
| FindMaxSteerAngle 0x3B7840 | **A** | MoveSpeed fake murni. |
| FindPercDependingOnDistToLink 0x3BD0B8 | **A** | Link graf sintetis via ThePaths.pLinks + pos fake. |

### CPathFind AI/Population (5) + Save/Load (2) — semua A

| Fungsi | Kelas | Alasan |
|---|---|---|
| These2NodesAreAdjacent 0x3DE74C | **A** | Graf sintetis di ThePaths global (quirk), read-only. |
| TestForPedTrafficLight 0x3DF61C | **A** | Instance lokal + flags adjacency; bit1. |
| TestCrossesRoad 0x3DF8A0 | **A** | Instance lokal + flags adjacency; bit0. |
| AddDynamicLinkBetween2Nodes_For1Node 0x3E1954 | **A** | Instance lokal, adjacency terpisah per sisi + slack; bandingkan adjacency/dist/flags/Old-NewAdjNodeIndex/node. (Pembungkus 2-arah AddDynamicLinkBetween2Nodes ada di Platform/Input.) |
| FindLinkBetweenNodes 0x3E22C4 | **A** | ThePaths global; wajib b tetangga a (scan tak terbatas). |
| Save 0x57F1F8 | **A** | Work-buffer CGenericGameStorage ter-seed kedua sisi (_ms_WorkBuffer/Pos/Size); bandingkan byte tertulis + pos akhir. NumNodeSwitches 0..64. |
| Load 0x57F2A0 | **A** | Work-buffer terisi pola identik; bandingkan NumNodeSwitches+NodeSwitches hasil + pos. Hati-hati NumNodeSwitches dari buffer >64 = tulis keluar NodeSwitches[64] di kedua sisi — batasi input ≤64 (kasus >64 hanya untuk fork-crash, bukan bukti). |

## Urutan pengerjaan yang disarankan integrator

1. **Fixture F-path + fake vehicle/ped/pool/model-info** (sekali bangun,
   dipakai juga 01-ccarctrl): membuka 17 A AI/SaveLoad sekaligus —
   kelompok termurah dan paling bersih di slice ini.
2. **weapon_pure** (4 A CWeapon) di atas seedWeaponInfo yang sudah ada.
3. **Guard B** dari draft (Fire/FireFromCar/DoWeaponEffect/AddGunshell/
   TakePhotograph/Update/CheckOccupant) sebagai case terpisah berlabel
   parsial — bukti regresi, bukan verified.
4. Fixture sektor global → naikkan aiming trio + LaserScopeDot +
   ProcessLineOfSight ke B-kuat; fixture shot/trace array →
   FireAreaEffect/DoBulletImpact-miss.
5. InitialiseWeapons penuh hanya bila WEAPON.DAT disalin ke files dir
   app uji (jangan sentuh cache /sdcard/GTASA).

## Temuan lain

- `CWeapon::FireSniper` alamat ledger 0x702B20; 0x701494 adalah
  FireInstantHit (C) — jangan tertukar saat wiring.
- `Update` ped=null tetap membaca `Info(type,skill=1)` dan
  `ms_aWeaponAimOffsets` hanya di jalur shotgun/anim; seed
  aimOffsets (21×0x18) kedua sisi bila jalur itu mau disentuh.
- Mangling data-symbol work-buffer (`_ms_WorkBuffer` dsb.) di draft
  diturunkan dari nama DWARF, **BELUM TERBUKTI** — verifikasi dengan
  `nm` libGTASA/libdtrev sebelum wiring; `pair()` yang gagal akan
  tercatat sebagai failure case, bukan crash.
- Tidak ada kebutuhan input sentuh/HID/jaringan untuk 46 fungsi ini;
  satu-satunya file adalah WEAPON.DAT untuk InitialiseWeapons penuh.
