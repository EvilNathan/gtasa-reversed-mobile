# Proposal A/B grup 03 — CORE/MATH CCam/CPad/CPCKeyboard/CMatrixLink/CAnimManager/CZone

**Ringkasan klasifikasi (73 fungsi): bisa-A/B-langsung 23 · parsial 31 · tidak-bisa 19.**
Per class: CCam 56 = langsung 15, parsial 28, tidak-bisa 13 · CPad 8 = 2/2/4 · CPCKeyboard 4 = 4/0/0 · CMatrixLink 2 = 2/0/0 · CZone 1 = 0/1/0 · CAnimManager 2 = 0/0/2.

Draft adapter untuk 20 dari 23 fungsi langsung: `g03-ccam-draft.cpp` di folder ini (8 case `coremath_g03/*`; lolos `g++ -std=c++17 -Wall -Wextra -fsyntax-only` di host dengan include diarahkan ke `device-test/native/framework.h`). Tiga langsung sisanya (`CCam::Init`, `CCam::Process_Cam_TwoPlayer_CalcSource`, `CCam::Process_Cam_TwoPlayer_Separate_Cars_TopDown`) resep seeding-nya di bawah, belum ditulis jadi kode. **BELUM di-build arm64 / dijalankan di perangkat** — semua klaim perilaku di file ini INFERENSI dari `source/` + pola adapter yang sudah ada, bukan bukti A/B, dan tidak ada fungsi di grup ini yang boleh naik `verified` dari proposal ini saja.

## Ekstraksi daftar (verifikasi jumlah)

Aturan: `ledger/functions-arm64.csv`, `subsystem=Core/Math`, `status!=verified`, `class` ∈ {CCam, CPad, CPCKeyboard, CMatrixLink, CAnimManager, CZone}. Hasil TERAMATI: **73** = CCam 56 + CPad 8 + CPCKeyboard 4 + CMatrixLink 2 + CAnimManager 2 + CZone 1, cocok persis angka tugas; semua 73 berstatus `reversed`. Implementasi: `source/game/Core/Cam.cpp` (CCam, layout di `Camera.h`, `sizeof(CCam)=0x228`), `Pad.cpp` (`sizeof(CPad)=0x158`), `Placeable.cpp` (`CMatrixLink` 0x68, prev 0x58/next 0x60), `source/game/HUD/PCKeyboard.cpp` (4 stub), `Zone.cpp` (1 tail-call), `source/game/Animation/AnimManager.cpp` (2 fungsi file/global).

## Definisi klasifikasi

- **langsung**: A/B deterministik dengan buffer ABI lokal + seeding global per sisi (pola `test_maths.cpp`/`test_core_util.cpp`); cakupan jalur utama fungsi penuh, bukan cuma early-return.
- **parsial**: sebagian jalur bermakna bisa di-A/B (early-return, fake entity, dunia kosong, `srand` per sisi), tapi jalur utama/sukses butuh state yang tidak reproducible terisolasi. Case parsial **tidak** boleh memasukkan mangled-nya ke daftar `DT_TEST` untuk kenaikan `verified` kecuali koordinator memutuskan cakupannya cukup — default: jangan.
- **tidak-bisa**: entry sendiri menyentuh input/OS/file/save/render/task pemain, atau deref state gameplay tanpa cek, sehingga A/B terisolasi tidak aman/tidak deterministik. Tetap `reversed`, alasan di tabel.

## Pola adapter + jebakan integrasi (TERAMATI dari build/framework/source)

- ABI lokal tanpa include header source; buffer `this` sentinel identik kedua sisi (CCam 0x228) supaya byte tak-disentuh ikut dibandingkan; `expectMem`/`expectF32` framework: beda ~1 ULP = near-miss tercatat, NaN==NaN lolos, flip tanda/integer tetap gagal.
- Simbol terdefinisi di reversed lib di-prefix `rev_` (termasuk referensi internal), jadi global terdefinisi punya salinan per sisi dan wajib di-seed identik: `TheCamera`, `CTimer::*`, `CWorld::Players`, `DWCineyCamLast*`, `gIdleCam`, `currentPad`, `Pads`, `TheText`. Eksternal yang **tidak** terdefinisi di source reversed resolve ke original bersama untuk kedua sisi — ini pedang bermata dua: `Scene` (CacheLastSettings membaca Scene original; `c.pair("Scene")` akan gagal di `rev_Scene`, resolve orig saja + restore `Scene.camera`), `FindPlayerPed` (rev `WeaponUsesTargetingButton` membaca `CWorld::Players` original — bisa di-seed, jadi langsung), `CHID::GetInputType` (tak bisa di-seed -> `Using3rdPersonMouseCam` parsial), `mod_HandlingManager`/`cHandlingDataMgr::GetBoatPointer` (data boat original tak ter-seed -> `GetBoatLook...` parsial).
- `rand()` libc bersama: `srand(seed)` sebelum tiap sisi (preseden `test_audio_util.cpp`) membuat konsumen rand deterministik (`ProcessDWBustedCam1` early-path, DW cam, `IsTimeToExit...`). `OS_TimeAccurate`/`OS_GamepadAccelerometer` tidak bisa di-reseed.
- LOS/ground dunia kosong ada presedennya (`test_platform_world.cpp` "empty sectors"), tapi itu bukti untuk fungsi CWorld itu sendiri; pemakaian lewat CCam tetap BELUM TERBUKTI sampai case-nya jalan.
- Tiap case forked child: crash/hang tercatat per case, tapi crash/hang yang sama di kedua sisi **bukan** pass. Domain crash/hang quirk asli dikeluarkan dari input (daftar di bagian risiko), bukan dirayakan sebagai kesetaraan.

## Resep tiga fungsi langsung yang belum di-draft

- `CCam::Init` (0x4B06A4): seed `currentPad` kedua sisi ke buffer pad fake terpisah (menghindari `CPad::GetPad(0)`/`Pads`), `CTimer::m_snTimeInMilliseconds` identik, `TheCamera` kedua sisi; bandingkan buffer CCam sentinel penuh — `Alpha` (+0x84) sengaja tak disentuh orig (quirk) jadi sentinel harus sama, `Front=(0,0,-1)` quirk, `m_fCamBumpedHorz=1` quirk — plus snapshot `gIdleCam` (0xA8), `pad+0x134`, `gPlayerPedVisible`, `gbCineyCamMessageDisplayed`, dan file-local `DirectionIsLooking`/`gLastCamMode`/`gLastTime2PlayerCameraWasOK`/`...Collided` (resolve `rev__ZL...` hasil globalize; nama duplikat antar-TU = risiko resolve, verifikasi dulu sebelum mengandalkan).
- `CCam::Process_Cam_TwoPlayer_CalcSource` (0x4B4040): seed `CWorld::Players` kedua sisi (stride `CPlayerInfo` 0x1D8, `pPed` +0x00) dengan fake ped placeable (transform +0x08, `m_pMat` +0x18 null/matriks fake), `Alpha` di buffer cam; sweep beta/alpha termasuk pos0==pos1 (diff nol -> quirk Normalise x=1) dan NaN beta. Restore `pPed` sesudahnya.
- `CCam::Process_Cam_TwoPlayer_Separate_Cars_TopDown` (0x4AA27C): seed Players fake + vehicle ptr ped+0x708 (null/ada, 4 kombinasi inCar) + `CTimer::ms_fTimeStep` kedua sisi; bandingkan buffer cam penuh. `ms_fTimeStep` NaN/inf: perbandingan step false -> multiplier langsung target, deterministik; tetap sertakan sebagai edge terpisah labelnya.

## Tabel 73 fungsi

| Alamat | Fungsi | Class | Klasifikasi | Alasan / desain singkat |
|---|---|---|---|---|
| 0x49EEBC | `CCam::Process()` | CCam | tidak-bisa | dispatcher mode: FindPlayerPed/Vehicle, task ped, CHID, CWorld, crosshair; state gameplay penuh |
| 0x49FC78 | `CCam::Using3rdPersonMouseCam()` | CCam | parsial | CHID::GetInputType bersama original, tak bisa di-seed per sisi; hanya Mode dibedakan bila input type==2 di APK tes |
| 0x49FD38 | `CCam::Process_FollowCar_SA(CVector const&, float, float, float, bool)` | CCam | tidak-bisa | target kendaraan + CWorld LOS + MobileSettings + appearance/colmodel kendaraan |
| 0x4A1894 | `CCam::Process_FollowPedWithMouse(CVector const&, float, float, float)` | CCam | tidak-bisa | input pad/mouse + LOS + matriks RW entity |
| 0x4A22B8 | `CCam::Process_FollowPed_SA(CVector const&, float, float, float, bool)` | CCam | tidak-bisa | input pad + task duck/jetpack/swim/parachute + LOS |
| 0x4A3EA8 | `CCam::Process_M16_1stPerson(CVector const&, float, float, float)` | CCam | tidak-bisa | input pad/CHID/controller-config + bone ped RW + script heading |
| 0x4A5484 | `CCam::Process_Rocket(CVector const&, float, float, float, bool)` | CCam | tidak-bisa | bone ped, heat-seeking target pick, weapon effects, LOS |
| 0x4A5B04 | `CCam::Process_AimWeapon(CVector const&, float, float, float)` | CCam | tidak-bisa | task gun/duck/jetpack, LOS, free-aim statics, aspect ratio |
| 0x4A73E0 | `CCam::Process_WheelCam(CVector const&, float, float, float)` | CCam | tidak-bisa | bone ped + colmodel + water level + LOS kendaraan |
| 0x4A7C58 | `CCam::Process_Fixed(CVector const&, float, float, float)` | CCam | parsial | matematika fixed-mode bisa dgn seed TheCamera train-FOV, gAllowScriptedFixedCameraCollision=0; jalur underwater-blur + cone-cast collision di luar cakupan |
| 0x4A7EDC | `CCam::Process_SpecialFixedForSyphon(CVector const&, float, float, float)` | CCam | parsial | seed fixed-mode source; AvoidTheGeometry dunia kosong BELUM TERBUKTI aman; jalur weapon-skill/heading ped di luar cakupan |
| 0x4A8118 | `CCam::Process_1stPerson(CVector const&, float, float, float)` | CCam | tidak-bisa | touch widget + CHID + MobileSettings + bone + water + LOS |
| 0x4A86E0 | `CCam::ProcessPedsDeadBaby()` | CCam | tidak-bisa | EntityType deref target tanpa cek null; bone + colmodel + sphere-vs-world + water |
| 0x4A8B18 | `CCam::Process_Cam_TwoPlayer()` | CCam | parsial | jalur dua-ped di darat: seed Players fake + LOS sektor kosong + pad aim nol; cabang satu-di-mobil masuk FollowCar_SA (tidak-bisa) |
| 0x4A9330 | `CCam::Process_Cam_TwoPlayer_InCarAndShooting()` | CCam | parsial | early-return tanpa kendaraan + FOV/aim-stick bisa di-seed; ekornya FollowCar_SA tidak ter-cover |
| 0x4A9DE0 | `CCam::Process_Cam_TwoPlayer_Separate_Cars()` | CCam | parsial | fake dua kendaraan + seed ms_modelInfoPtrs/colmodel kedua sisi + timer; fake modelinfo rapuh |
| 0x4AA27C | `CCam::Process_Cam_TwoPlayer_Separate_Cars_TopDown()` | CCam | langsung | seed Players fake (pPed+vehicle ptr) + CTimer::ms_fTimeStep kedua sisi; murni matematika |
| 0x4AA410 | `CCam::Process_Editor(CVector const&, float, float, float)` | CCam | tidak-bisa | input pad editor + FindPlayer + shadow rendering |
| 0x4AA960 | `CCam::Process_1rstPersonPedOnPC(CVector const&, float, float, float)` | CCam | tidak-bisa | input pad + bone ped + sphere-vs-world + matriks RW |
| 0x4AB160 | `CCam::ProcessArrestCamOne()` | CCam | tidak-bisa | cop ped dari task player, rand, teks/HUD big message, ground+sphere world |
| 0x4ABD34 | `CCam::Process_AttachedCam()` | CCam | parsial | fake attached/target entity di TheCamera kedua sisi + matriks fake; jalur underwater di luar cakupan |
| 0x4AC06C | `CCam::Process_DW_HeliChaseCam(bool)` | CCam | parsial | wrapper ProcessDWCam: early-false (null/bukan kendaraan/speed<min) aman; jalur penuh butuh GetCoreData fake + LOS + Finalise/RW + srand |
| 0x4ACC74 | `CCam::Process_DW_CamManCam(bool)` | CCam | parsial | sama ProcessDWCam slot 1 |
| 0x4AD3CC | `CCam::Process_DW_BirdyCam(bool)` | CCam | parsial | sama ProcessDWCam slot 2 |
| 0x4ADD24 | `CCam::Process_DW_PlaneSpotterCam(bool)` | CCam | parsial | sama ProcessDWCam slot 3 |
| 0x4AE2A8 | `CCam::Process_DW_DogFightCam(bool)` | CCam | langsung | stub: TheCamera.m_bUseNearClipScript=false + return false; seed byte kedua sisi |
| 0x4AE2BC | `CCam::Process_DW_FishCam(bool)` | CCam | langsung | stub sama DogFightCam |
| 0x4AE2D0 | `CCam::Process_DW_PlaneCam1(bool)` | CCam | parsial | ProcessDWCam slot 6, minSpeed 80; static dirMove tak dipakai di rev (BELUM TERBUKTI di orig) |
| 0x4AE7CC | `CCam::Process_DW_PlaneCam2(bool)` | CCam | parsial | ProcessDWCam slot 7, minSpeed 80 |
| 0x4AECB4 | `CCam::Process_DW_PlaneCam3(bool)` | CCam | parsial | ProcessDWCam slot 8; static fwd1 tak dipakai di rev |
| 0x4AF034 | `CCam::KeepTrackOfTheSpeed(CVector const&, CVector const&, CVector const&, float const&, float const&, float const&)` | CCam | langsung | static Previous* per sisi sinkron lewat urutan langkah sama; seed TheCamera.m_bJust_Switched; batasi diff beta/alpha (hang inf) |
| 0x4AF3EC | `CCam::LookBehind()` | CCam | parsial | jalur ped/early bisa fake entity; jalur kendaraan: collision react + near-clip RW + task duck/hold/swim |
| 0x4AFBF0 | `CCam::LookRight(bool)` | CCam | parsial | target ped = hanya flag LookingRight/Left (quirk) + early-false; kendaraan/1st-person: collision, boat handling, bone/RW |
| 0x4B02B4 | `CCam::GetVectorsReadyForRW()` | CCam | langsung | murni this (Front/Up); quirk Normalise nol + 0.0001 vertikal ikut diuji |
| 0x4B0608 | `CCam::GetBoatLook_L_R_HeightOffset(float&)` | CCam | parsial | null-target false langsung; sukses butuh ms_modelInfoPtrs + mod_HandlingManager/GetBoatPointer bersama original yang tak ter-seed |
| 0x4B0664 | `CCam::GetWeaponFirstPersonOn()` | CCam | langsung | fake entity padded: type bits +0x5A, indeks int8 +0x8DC, flag idx*0x20+0x744 |
| 0x4B06A4 | `CCam::Init()` | CCam | langsung | seed currentPad fake + CTimer + TheCamera kedua sisi; banding buffer CCam sentinel (Alpha tak disentuh), gIdleCam, pad+0x134, global file-local |
| 0x4B13C0 | `CCam::LookLeft()` | CCam | parsial | tail-call LookRight(false); cakupan sama LookRight parsial |
| 0x4B3074 | `CCam::ProcessDWBustedCam1(CPed*, bool)` | CCam | parsial | early-false via srand (firstFrame rand>0.65) + target bukan ped; penuh butuh clump/hierarchy animasi + LOS |
| 0x4B33BC | `CCam::GetLookOverShoulderPos(CEntity*, CPed*, CVector&, CVector&)` | CCam | langsung | fake ped placeable (transform/matriks); entity hanya cek null; urutan ref target,source |
| 0x4B3594 | `CCam::GetLookAlongGroundPos(CEntity*, CPed*, CVector&, CVector&)` | CCam | parsial | matematika + FindGroundZFor3DCoord sektor kosong (preseden test_platform_world); jalur ground-found tak ter-cover |
| 0x4B36B4 | `CCam::GetLookFromLampPostPos(CEntity*, CPed*, CVector&, CVector&)` | CCam | parsial | FindObjectsInRange dunia kosong -> false; jalur lamp-post butuh objek dunia + colmodel + LOS |
| 0x4B4040 | `CCam::Process_Cam_TwoPlayer_CalcSource(float, CVector*, CVector*, CVector*)` | CCam | langsung | seed Players fake kedua sisi; murni matematika Alpha/beta; degenerate pos sama = quirk Normalise |
| 0x4B4210 | `CCam::Process_Cam_TwoPlayer_TestLOSs(CVector)` | CCam | parsial | seed Players fake + ProcessLineOfSight sektor kosong; hit-path tak ter-cover; menulis gCurCamColVars=5 |
| 0x4B42F8 | `CCam::RotCamIfInFrontCar(CVector const&, float)` | CCam | parsial | fake kendaraan + TheCamera transition flags + timer; GetPad look-input + PlayerInCarOrRC membatasi jalur |
| 0x4B4864 | `CCam::Get_TwoPlayer_AimVector(CVector&)` | CCam | parsial | fake ped senjata + aspect; weapon skill/info + FindNearestTargetEntity bersama original di dunia kosong BELUM TERBUKTI |
| 0x4BF800 | `CCam::DoCamBump(float, float)` | CCam | langsung | seed CTimer::m_snTimeInMilliseconds kedua sisi; tiga field this |
| 0x4C02E4 | `CCam::GetCoreDataForDWCineyCamMode(CEntity**, CVehicle**, CVector*, CVector*, CVector*, CVector*, CVector*, CVector*, float*, CVector*, float*, CColSphere*)` | CCam | parsial | fake entity + ms_modelInfoPtrs/colmodel + bound centre + CColSphere::Set; CamTargetEntity null = crash, tak diuji |
| 0x4C04CC | `CCam::CacheLastSettingsDWCineyCam()` | CCam | langsung | global DW per sisi; Scene bersama original di-seed fake RwCamera (+0xA8) lalu restore |
| 0x4C06EC | `CCam::Finalise_DW_CineyCams(CVector*, CVector*, float, float, float, float)` | CCam | parsial | RwCameraSetNearClipPlane original atas fake camera + CHandShaker::Process + gHandShaker seed; near-clip null crash |
| 0x4C0B74 | `CCam::IsTimeToExitThisDWCineyCamMode(int, CVector*, CVector*, float, bool)` | CCam | parsial | seed DW globals/timer + srand + LOS kosong; mode->slot remap BELUM TERBUKTI (slot di luar 0..8 = OOB) |
| 0x4C0CEC | `CCam::IsTargetInWater(CVector const&)` | CCam | langsung | stub return false, this/arg tak disentuh |
| 0x4C0CF4 | `CCam::DoAverageOnVector(CVector const&)` | CCam | langsung | stub return (0,0,0) |
| 0x4C0D04 | `CCam::Process_BehindCar(CVector const&, float, float, float)` | CCam | langsung | stub kosong 4 byte |
| 0x4C0D10 | `CCam::ProcessArrestCamTwo()` | CCam | langsung | stub return true |
| 0x54E18C | `CCam::Process_FlyBy(CVector const&, float, float, float)` | CCam | parsial | early-return m_bcutsceneFinished + fake spline path arrays TheCamera; FindSplinePathPosition* eksternal + static marker per sisi |
| 0x4DB464 | `CPad::UpdatePads()` | CPad | tidak-bisa | OS_PointerLock, widget, CapturePad, controls manager, Update dua pad: efek input/OS nyata |
| 0x4DB63C | `CPad::Update(short)` | CPad | parsial | padId=1 + setting accel mode 0 (nol deterministik) + widget102 null: reconcile/buffer/LastTimeTouched; padId=0: save/spawn/wanted/pause/script |
| 0x4DC21C | `CPad::CheckPointSave()` | CPad | tidak-bisa | SaveGameForPause dgn pActiveScripts deref tanpa cek: efek save nyata |
| 0x4DC3B8 | `CPad::FixPadsAfterSave()` | CPad | tidak-bisa | tail-call UpdatePads |
| 0x4DDCFC | `CPad::WeaponUsesAttackButton(CPed*)` | CPad | langsung | fake ped padded / null; sweep tipe -2..70 (negatif = shift UB di rev, label terpisah) |
| 0x4DDD54 | `CPad::WeaponUsesTargetingButton()` | CPad | langsung | FindPlayerPed bersama original: seed Players original slot 0 fake ped, sweep tipe, restore; pPed null crash tak diuji |
| 0x4DE4E0 | `CPad::WillBulletHitSomething(CPed*)` | CPad | tidak-bisa | bone transform + weapon info + camera target vector + LOS dunia |
| 0x4DE59C | `CPad::GetEnterTargeting()` | CPad | parsial | DisablePlayerControls!=0 -> 0 saja yang aman; penuh: task, HID/touch, OS_TimeAccurate tak deterministik |
| 0x4F27D0 | `CPCKeyboard::GetKeyJustDown(unsigned short, unsigned char, char*)` | CPCKeyboard | langsung | stub mov w0,wzr: return 0, char* tak disentuh, this/arg bebas |
| 0x4F27D8 | `CPCKeyboard::GetKeyDown(unsigned short, unsigned char, char*)` | CPCKeyboard | langsung | stub sama |
| 0x4F27E0 | `CPCKeyboard::GetCurrentKeyPressed(unsigned char)` | CPCKeyboard | langsung | stub sama |
| 0x4F27E8 | `CPCKeyboard::KeyToAscii(unsigned char, int, int)` | CPCKeyboard | langsung | stub sama |
| 0x4EB370 | `CMatrixLink::Insert(CMatrixLink*)` | CMatrixLink | langsung | node fake 0x68, banding relasi prev/next sebagai indeks; self-insert siklus |
| 0x4EB38C | `CMatrixLink::Remove()` | CMatrixLink | langsung | unlink; prev/next sendiri stale (quirk) ikut dibandingkan |
| 0x512058 | `CZone::GetTranslatedName()` | CZone | parsial | tail-call TheText.Get(label+0x08): TheText per sisi belum termuat GXT; unknown-key path BELUM TERBUKTI aman; label 8 char tanpa NUL membaca koordinat |
| 0x55E5F4 | `CAnimManager::Initialise()` | CAnimManager | tidak-bisa | ReadAnimAssociationDefinitions (file) + RegisterAnimBlock + cache alloc: IO + mutasi global |
| 0x560CC4 | `CAnimManager::ReadAnimAssociationDefinitions()` | CAnimManager | tidak-bisa | buka DATA\ANIMGRP.DAT via CFileMgr; sscanf buffer 32B tanpa cek (overflow bila file ada); file absen = handle gagal |

## Risiko utama

### Float / NaN / inf / hang
- **Hang nyata**: `KeepTrackOfTheSpeed` loop wrap `betaDiff/alphaDiff` subtract/add 2π berulang — diff inf tidak pernah < π, diff 1e30 praktis tak selesai. Adapter wajib membatasi |diff| (draft: langkah tetap + random ±6π); jangan pernah kirim inf/huge ke fungsi ini, dan pola wrap yang sama dicurigai di `WrapPi` internal fungsi parsial lain (BELUM TERBUKTI per fungsi).
- `CVector::Normalise` quirk (TERAMATI `Vector.cpp`): magSq ≤ 0 (vektor nol, komponen ~1e-30 underflow, NaN? — NaN magSq perbandingan false jadi jalur bagi: NaN menyebar) -> `x=1`, y/z tak diubah; magSq inf (komponen ≳1e19) -> invMag 0, `inf*0=NaN`. Semua fungsi kamera yang menormalisasi mewarisi ini; input degenerate (target==source, Front vertikal) wajib ada di sweep, bukan dihindari.
- `GetVectorsReadyForRW`/`Finalise_DW_CineyCams`: Front.x==Front.y==0 sesudah Normalise -> dipaksa 0.0001/0.0001 (bit pattern 0x38D1B717); Front NaN lolos cek ==0 dan menyebar ke Up.
- Perbandingan framework menoleransi ~1 ULP (near-miss), tapi fungsi kamera berantai (Follow*/DW) mengamplifikasi beda kecil lewat state antar-frame; A/B satu panggilan dari state seed identik adalah satu-satunya bentuk yang bermakna — jangan rantai panggilan orig->rev bergantian pada buffer yang sama.
- `CPad::Update` clamp accelerometer: NaN -> 1 (quirk TERAMATI di source); hanya relevan jalur padId=1 parsial dengan mode accel != 0, yang draft proposal ini sengaja hindari (mode 0).

### Quirk asli yang harus dipertahankan/dibuktikan, bukan diperbaiki
- Stub memang stub: CPCKeyboard 4× `mov w0,wzr;ret`, `IsTargetInWater=false`, `DoAverageOnVector=(0,0,0)`, `Process_BehindCar` kosong, `ProcessArrestCamTwo=true`, DW DogFight/Fish hanya clear near-clip flag + false. A/B stub membuktikan kesetaraan stub, bukan perilaku fitur.
- `CCam::Init`: `m_fCamBumpedHorz=1` (bukan 0), `Front=(0,0,-1)`, `Alpha` tak disentuh.
- `LookRight` target ped: hanya set flag LookingLeft/Right lalu return true (tanpa gerak kamera); `LookLeft` tail-call `LookRight(false)`.
- `KeepTrackOfTheSpeed`: `m_bJust_Switched` me-reset PreviousSource/Target/Up tapi **tidak** PreviousAlpha/Beta/Fov.
- `CMatrixLink::Remove`: prev/next node sendiri dibiarkan stale; `Insert` tak mengecek null.
- `CZone::GetTranslatedName`: kunci GXT adalah alamat mentah field TextLabel 8 byte (bergantung NUL padding; label penuh 8 char membaca byte koordinat berikutnya sebagai kunci), InfoLabel tak dibaca, this null -> kunci 0x8.
- `CAnimManager::ReadAnimAssociationDefinitions`: `sscanf` ke buffer stack 32 byte tanpa cek panjang.
- `CPad::WeaponUsesAttackButton`: tipe senjata negatif masuk shift mask — UB di source rev, asm asli menghasilkan 0; sweep negatif di draft berlabel terpisah supaya kegagalan A/B di situ terbaca sebagai temuan rev. Hal sama dicurigai di mask targeting (terjaga `t>=0` di rev, aman) dan indeks senjata: CCam memakai int8×0x20, CPad int×0x1C — dua layout slot berbeda, jangan tertukar saat bikin fake ped.
- DW PlaneCam1/3: static `dirMove`/`fwd1` di rev tak dipakai; BELUM TERBUKTI orig juga tak memakainya di jalur penuh.

### State global kamera/input
- `TheCamera` (0xDB0) adalah state bersama semua mode: case yang menulis flag-nya (DW stub, Init, KeepTrack) wajib seed+snapshot field yang disentuh per sisi; jangan bandingkan seluruh TheCamera (pointer Cams/RW beda alamat).
- Function-local static (`KeepTrackOfTheSpeed` Previous*, FlyBy marker, Busted offset, DW state `gDWCamStates` yang di rev bahkan bukan simbol asli) tidak bisa di-reset dari adapter: satu urutan langkah per fork child, urutan identik kedua sisi, NaN perusak static taruh paling akhir.
- Input nyata (pad/touch/HID/mouse) tidak deterministik antar panggilan orig/rev berurutan; semua fungsi yang membaca `CPad::GetPad(...)->GetLook*/Aim*`, widget, atau `CHID` karena itu maksimal parsial dengan pad ter-seed nol, dan jalur input-aktifnya tetap belum terverifikasi.
- `CWorld::Players` original yang di-seed untuk fungsi bersama-eksternal (`WeaponUsesTargetingButton`) wajib di-restore; case lain di child yang sama bisa ikut terpengaruh kalau tidak.

### Crash / hang yang sengaja tidak diuji
- Deref tanpa cek: `EntityType(CamTargetEntity=nullptr)` di LookRight/LookBehind/RotCam/PedsDeadBaby/GetCoreData; `Scene.camera=nullptr` di Cache/Finalise/LookRight-1stPerson; `Players[0].pPed=nullptr` di WeaponUsesTargetingButton/GetEnterTargeting; `pActiveScripts` di CheckPointSave; node ujung prev/next null di CMatrixLink; indeks senjata/model di luar rentang fake buffer (model index int16 negatif ke `ms_modelInfoPtrs`).
- Efek samping nyata: save (`CheckPointSave`, jalur train `Update` padId=0), spawn mobil misi, wanted level, pause user, pointer lock, buka file animasi, alokasi cache animasi. Ini alasan utama kelompok tidak-bisa, bukan sekadar "susah di-seed".
- `IsTimeToExitThisDWCineyCamMode`: slot = mode-20 dengan array DW 9 elemen; mode DW asli 56..64 akan OOB — pemetaan argumen BELUM TERBUKTI, jangan sweep mode bebas.

## Urutan integrasi yang disarankan

1. Salin draft ke `native/tests/`, build, jalankan 8 case `coremath_g03/*` — 20 fungsi langsung dapat bukti A/B bila hijau (termasuk cek near-miss count, bukan cuma pass).
2. Tulis 3 case langsung sisanya dari resep di atas (Init paling rapuh soal resolve file-local; CalcSource/TopDown pola Players sudah ada presedennya).
3. Case parsial hanya bila koordinator menerima cakupan terbatasnya secara eksplisit per fungsi; default-nya fungsi parsial/tidak-bisa tetap `reversed` dengan alasan tabel ini.
