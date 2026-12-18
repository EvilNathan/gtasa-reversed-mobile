# PLATFORM/INPUT kelompok 10/10 — misc-b + HID variants: proposal adapter A/B

Status: **DRAFT proposal**. Belum terintegrasi, belum di-build sebagai
bagian harness, belum dijalankan di perangkat. Tidak ada simbol yang
boleh naik ke `verified` dari dokumen ini; `verified` tetap wajib
bukti A/B di perangkat (device-test/README.md, AGENTS.md repo).

Draft kode: `10-misc-b-hidvariants.cpp` di folder yang sama — hanya
untuk 11 fungsi klasifikasi *bisa-A/B-langsung* (8 case `DT_TEST`,
grup `platform`, nama case `misc_b_*`, tercek tidak duplikat dengan
adapter existing). Cek yang sudah dilakukan atas draft itu hanya
`g++ -std=c++17 -fsyntax-only` di host dengan include diarahkan ke
`device-test/native/framework.h` (lulus); itu bukan bukti perilaku.

## 1. Cakupan persis (TERAMATI dari ledger)

Filter `ledger/functions-arm64.csv`: `subsystem='Platform/Input'`,
`status!='verified'`, kelas sesuai tugas. Hasilnya **32 fungsi**,
bukan ~33. Semua 32 berstatus `reversed`. Semua 32 mangled name-nya
ada di `device-test/build/defined.txt` (simbol terdefinisi di build
rev terakhir yang tercatat di repo).

Perhatian cakupan: kelas-kelas yang sama punya **92 fungsi
belum-verified lain di subsystem lain** yang *bukan* slice ini —
terutama `CObject` 53 di Entity/Physics (+2 Core/Math, +2 SaveLoad),
ctor/`FindUVsFromMapping`/`DoDefaultMappings` HID di HUD/UI
(3 per varian joystick Amazon/AndroidTV/MogaPro/PS3/Xbox360/
Xbox360Standard/KeyboardPC, 2 per IOSExtended/IOSSimple/MogaPocket,
plus duplikat ctor C1/C2 di Library/CRT untuk IOSExtended/IOSSimple/
MogaPocket/KeyboardPC), `CSetPieces::Save/Load` dan
`CTagManager::Save/Load` di SaveLoad. Konsekuensi penting: dari
seluruh keluarga HID, slice ini **hanya** memuat deleting destructor
D0 tiap varian; ctor (yang memasang mapping), `FindUVsFromMapping`,
dan `DoDefaultMappings` bukan di sini.

## 2. Ringkasan hitungan

| Klasifikasi | Jumlah | Fungsi |
|---|---|---|
| Bisa-A/B-langsung | **11** | CBoundBox::IsPointWithin; CConversationNode::Clear, ClearRecursively; CAutoPilot::RemoveOnePathNode, ModifySpeed; CSetPieces::Init, AddOne; CTagManager::IsTag; CStoredCar::StoreCar; CDarkel::RegisterKillNotByPlayer; CObject::ProcessGarageDoorBehaviour |
| Parsial | **20** | 10× D0 HID; CSetPieces::Update; CSetPiece::Update, TryToGenerateCopCar, TryToGenerateCopPed; CStoredCar::RestoreCar; CDarkel::DealWithWeaponChangeAtEndOfFrenzy; CRemote::TakeRemoteControlledCarFromPlayer, TakeRemoteControlOfCar; CPhoneInfo::Update; CStuckCarCheck::AttemptToWarpVehicle |
| Tidak-bisa (isolated) | **1** | CRemote::GivePlayerRemoteControlledCar |
| Total | **32** | |

Definisi yang dipakai (konsisten dengan level bukti di
device-test/README.md):

- **Bisa-A/B-langsung**: adapter draft jelas dengan pola existing
  (buffer ABI lokal identik, statik di-seed identik di kedua sisi,
  fake read-only/vtable adapter), dan seluruh jalur aman fungsi
  teramati dari return/state yang di-compare.
- **Parsial**: hanya subset jalur yang bisa di-A/B-kan secara
  isolated (early-out, guard, atau destruksi yang hasil internalnya
  tidak teramati penuh). Jalur spawn/live-state di fungsi yang sama
  tetap tidak-bisa; mengkreditkan fungsi ini dari case parsial saja
  adalah keputusan integrator/koordinator, bukan klaim proposal ini.
- **Tidak-bisa**: tidak ada jalur aman yang teramati tanpa live game
  state (spawn entity dari pool + ctor + streaming/model + kamera/
  world) yang tidak bisa direproduksi isolated di harness.

## 3. Tabel 32 fungsi

Alamat = `address_arm64` ledger. Ukuran byte dari ledger.

### 3.1 Bisa-A/B-langsung (11) — ada di draft .cpp

| Fungsi | Alamat | Alasan + state yang di-seed |
|---|---|---|
| CBoundBox::IsPointWithin | 0x43029C (100) | Murni atas buffer 0x18 (min +0x00, max +0x0C), inklusif; quirk NaN x/y lolos, NaN z/max.z false. Tanpa statik. |
| CConversationNode::Clear | 0x3C54F4 (16) | Buffer node 0x18; hanya `m_Name[0]` ditulis, sisa nama basi ikut ter-compare. |
| CConversationNode::ClearRecursively | 0x3C5504 (96) | Seed `CConversations::m_aNodes[50]` identik kedua sisi (`_ZN14CConversations8m_aNodesE`); pohon + anak bersama + indeks negatif. Indeks ≥50 (OOB) dan siklus (rekursi tak terbatas) sengaja tidak diuji. |
| CAutoPilot::RemoveOnePathNode | 0x3A6B68 (64) | Buffer 0xA8, `NumPathNodes` i16 +0x88, list +0x68. Count dijaga ≤8; count >8 menggeser melewati array di original. |
| CAutoPilot::ModifySpeed | 0x3A68F0 (632) | Seed `ThePaths` kedua sisi (pNodes +0x1008, pLinks +0x1248; link fake stride 0xE read-only dipakai bersama) + `CTimer::m_snTimeInMilliseconds` kedua sisi. Jalur guard pNodes null ikut. `TimeToGetToNextLink` dijaga >0 (lihat §6). |
| CSetPieces::Init | 0x42CC80 (28) | Statik NumSetPieces/bDebug/aSetPieces kedua sisi; array sengaja *tidak* dibersihkan original (quirk ter-compare). |
| CSetPieces::AddOne | 0x42CC9C (148) | Fixed-point trunc(v·4) low-16 (wrap, NaN→0), guard count >209, LastActivationTime/pad tidak ditulis. Count negatif = tulis sebelum array, tidak diuji. |
| CTagManager::IsTag | 0x430D58 (116) | `ms_modelInfoPtrs` kedua sisi slot sama → model-info fake: vtable slot 10 GetRwModelType, slot 2 AsAtomicModelInfoPtr (fungsi adapter bersama), `m_flags` +0x2C. |
| CStoredCar::StoreCar | 0x3D9914 (588) | Copy-field murni dari buffer vehicle 0x758 + matrix 0x50 per sisi; satu-satunya callee GetRemapIndex membaca `m_remaps[4]` +0x688 dari model-info fake. Matrix null crash di original, tidak diuji. |
| CDarkel::RegisterKillNotByPlayer | 0x3C94E4 (228) | Seed Players/PlayerInFocus, `CPedGroups::ms_groups` (membership +0x10, members +0x18), array CStats + `bShowUpdateStats=0` kedua sisi; pedType +0x720. Argumen weapon diabaikan original. |
| CObject::ProcessGarageDoorBehaviour | 0x3DA994 (452) | Seed `CGarages::aGarages[50]` (stride 0xF4; ratio +0x38, type +0x50, flags +0x52) + NumGarages + model-info/col-model fake kedua sisi; `m_pRwObject=null` membuat updateRwMatrix/UpdateRwFrame no-op. Termasuk jalur rotated-door (flags 0x8/0x10) dan early-out m_Garage<0 + NumGarages=0. |

### 3.2 Parsial (20)

| Fungsi | Alamat | Subset yang bisa | Yang tidak bisa / alasan |
|---|---|---|---|
| CHIDJoystickAmazon::~ (D0) | 0x3486B4 (72) | Lihat §4.1 | idem |
| CHIDJoystickAndroidTV::~ (D0) | 0x348F50 (72) | idem | idem |
| CHIDJoystickIOSExtended::~ (D0) | 0x34962C (72) | idem | idem |
| CHIDJoystickIOSSimple::~ (D0) | 0x349B44 (72) | idem | idem |
| CHIDJoystickMogaPocket::~ (D0) | 0x34A0B8 (72) | idem | idem |
| CHIDJoystickMogaPro::~ (D0) | 0x34A8D8 (72) | idem | idem |
| CHIDJoystickPS3::~ (D0) | 0x34B0F8 (72) | idem | idem |
| CHIDJoystickXbox360::~ (D0) | 0x34B9B8 (72) | idem | idem |
| CHIDJoystickXbox360Standard::~ (D0) | 0x34C278 (72) | idem | idem |
| CHIDKeyboardPC::~ (D0) | 0x352018 (72) | idem, objek 0x988 | idem |
| CSetPieces::Update | 0x42CD30 (172) | Slice per-frame (frameCounter & 7) atas piece yang semuanya early-out; compare statik sesudahnya | Aritmetika slicing sendiri tidak teramati: satu-satunya write yang mungkin adalah LastActivationTime sesudah spawn sukses di CSetPiece::Update. Tanpa spawn, case ini hanya membuktikan tidak-crash + tidak-ada-write. |
| CSetPiece::Update | 0x42CDDC (3308) | Matriks early-out §4.2 | Semua cabang spawn (cop car/ped + occupants + task) |
| CSetPiece::TryToGenerateCopCar | 0x42DAC8 (488) | Return nullptr saat GetDefaultCopCarModel(1) < 0 (seed status streaming bukan LOADED) | Spawn CAutomobile dari pool + ctor + collision probe + CWorld::Add |
| CSetPiece::TryToGenerateCopPed | 0x42DCB0 (252) | Return nullptr saat titik spawn colliding (seed sektor world seperti adapter FindObjectsKindaColliding yang sudah verified) — *bersyarat*, §4.2 | Spawn CCopPed dari pool + ctor + CWorld::Add |
| CStoredCar::RestoreCar | 0x3D9B60 (1416) | Dua jalur bail nullptr §4.3 | Spawn vehicle per tipe + SetupUpgradesAfterLoad + SetRemap (tekstur) |
| CDarkel::DealWithWeaponChangeAtEndOfFrenzy | 0x3C87C4 (608) | Early-out: weapon (sesudah map 52→28) > 46, InterruptedWeaponType=0 atau weapon>46, dan tidak ada player vehicle → return tanpa write | Jalur weapon live: GetWeaponInfo, RemoveWeaponModel/Anims, GiveWeapon, SetCurrentWeaponSlot, MakeChangesForNewWeapon atas ped/weapon/model asli |
| CRemote::TakeRemoteControlledCarFromPlayer | 0x3ECAB0 (256) | VehicleCreatedBy ≠ 2: clear flag bit 3 + write field player + timer, dengan Players di-seed kedua sisi dan vehicle fake per sisi | VehicleCreatedBy == 2: hitung pool handle (stride 0xC68) + MissionCleanUp::RemoveEntityFromList + SetVehicleCreatedBy→UpdateCarCount; butuh seed vehicle pool + list cleanup kedua sisi (mungkin, belum terbukti aman) |
| CRemote::TakeRemoteControlOfCar | 0x3ECBB0 (336) | Draft bersyarat §4.4 | Bergantung perilaku CCamera::TakeControl atas kamera ter-seed + RegisterReference/CleanUpOldReference |
| CPhoneInfo::Update | 0x3E38B8 (1584) | Subset §4.5 | Pickup branch (BlendAnimation + callback), message-finished branch penuh |
| CStuckCarCheck::AttemptToWarpVehicle | 0x3F0EF4 (256) | Dua jalur false §4.6 | Jalur warp sukses (SetCoordsOfScriptCar: pool handle, vtable Teleport/SetIsStatic, PlaceOnRoadProperly, ClearSpace/JoinCarWithRoad) |

### 3.3 Tidak-bisa isolated (1)

| Fungsi | Alamat | Alasan |
|---|---|---|
| CRemote::GivePlayerRemoteControlledCar | 0x3EC8B4 (508) | Tanpa guard apa pun: alokasi pool CVehicle::operator new + ctor CHeli/CPlane/CAutomobile menurut IsHeliModel/IsPlaneModel, FindGroundZFor3DCoord atas sektor world, JoinCarWithRoadSystem, CWorld::Add, RegisterReference, CCamera::TakeControl/SetZoom. Tidak ada subset early-out; mereproduksinya = mereproduksi spawn vehicle + streaming/model-info + kamera. |

## 4. Catatan jalur parsial

### 4.1 Sepuluh D0 HID — kenapa parsial, bukan langsung

TERAMATI dari header tiap varian: semua varian joystick berukuran
0x28 (= base CHIDJoystick, tanpa member baru), CHIDKeyboardPC 0x988
(= base CHIDKeyboard). D0 adalah satu-satunya simbol destruktor;
isinya: pasang vptr base, jalankan destruktor base
(CSprite2d::~CSprite2d di m_Sprite +0x18, lalu
`free(m_Mappings.dataPtr)` dan nol-kan numEntries/numAlloced/
dataPtr; OSArray di +0x08: numAlloced +0x00, numEntries +0x04,
dataPtr +0x08), lalu `operator delete(this)`.

Masalah bukti: sesudah D0, objek *dan* buffer mappings sudah
di-free, jadi field yang dinol-kan tidak bisa di-compare secara sah
(membaca memori sesudah free adalah UB; allocator bionic/tcache
juga menimpa 16 byte pertama chunk). Yang bisa dibuktikan adapter
sederhana hanya: tidak crash di kedua sisi atas objek heap
ter-seed identik (malloc 0x28/0x988 + malloc mappings terpisah,
mpTexture=null), per varian, terisolasi per case agar satu crash
tidak menenggelamkan sembilan lainnya — pola pemisahan yang sama
dengan case D0 di test_events.cpp, tetapi di sana objek hidup di
pool storage sehingga byte sesudah D0 masih sah dibaca dan
di-compare; di sini tidak.

Opsi menaikkan bukti (keputusan integrator, menyentuh file bersama
sehingga di luar proposal ini): interposisi `operator delete` +
`free` di adapter agar destruksi teramati sebelum free sungguhan,
atau alokasi ulang chunk seukuran sesudah D0 dan compare ekor
chunk di luar 16 byte pertama (dataPtr +0x10, sprite +0x18,
m_bContextButtonActive +0x20 untuk joystick) — cara kedua
bergantung perilaku allocator, labeli BELUM TERBUKTI sampai
terbukti di perangkat. Jalur mpTexture non-null memanggil
RwTextureDestroy (sudah verified) tetapi butuh RwTexture asli;
jangan pakai pointer palsu.

Kebutuhan OS/input device: **tidak ada**. D0 tidak membaca
OS_GamepadAxis/OS_GetDeviceInfo/LIB_KeyboardIsDown dan tidak butuh
gamepad/keyboard fisik maupun emulasi. Kebutuhan device-input baru
muncul di fungsi HID lain (InternalIsPressed dsb. di CHIDJoystick/
CHIDKeyboard, bukan slice ini) dan di ctor CHIDKeyboardPC yang
memuat file mapping dari disk (HUD/UI, bukan slice ini).

### 4.2 CSetPieces::Update / CSetPiece::*

State yang menentukan jalur (seed kedua sisi): `CTimer::
m_snTimeInMilliseconds`, `CTimer::m_FrameCounter` (untuk slicing
CSetPieces), Players/PlayerInFocus (ped fake: posisi via m_pMat
+0x18 atau transform +0x08; m_pPlayerData +0x540 → m_Wanted +0x00
→ m_WantedLevel +0x2C; status in-vehicle untuk
FindPlayerVehicle), kecepatan ped (m_vecMoveSpeed +0x68, dibaca
FindPlayerSpeed *tanpa* cek null — ped fake wajib ada untuk tipe
2/3/6/7).

Matriks early-out CSetPiece::Update yang aman di-A/B-kan (compare:
piece utuh, terutama LastActivationTime tidak berubah):

- cooldown: LastActivationTime ≠ 0 dan timer ≤ LastActivationTime
  + 40000 (termasuk wraparound u32);
- player di luar activation area (fixed-point int16 ×0,25, tepi
  inklusif); tanpa ped, FindPlayerCoors mengembalikan (0,0,0)
  (TERAMATI di PlayerFree.cpp) jadi area yang tidak memuat origin
  juga early-out tanpa ped fake;
- Type 0 / di luar 1..8;
- wanted di bawah ambang (tipe 1/4/5/8 butuh ≥1; tipe 2/3/6/7
  butuh ≥2);
- mismatch kendaraan: tipe 1/4/5/8 saat player di kendaraan;
  tipe 2/3/6/7 saat player tidak di kendaraan;
- tipe 2/3/6/7 dengan speed-dot ≥ 0 (bergerak menjauh); NaN
  *tetap spawn* di original (b.ge), jangan jadikan case aman.

TryToGenerateCopCar parsial: seed `CStreaming::ms_aInfoForModel`
status model cop bukan LOADED dan `CTheZones::m_CurrLevel` valid
kedua sisi sehingga GetDefaultCopCarModel(1) = −1 → return nullptr
sebelum alokasi apa pun. Return value fungsi ini pointer
(CAutomobile*), demangling ledger menghilangkannya.

TryToGenerateCopPed parsial *bersyarat*: jalur nullptr butuh
ProcessVerticalLine + FindObjectsKindaColliding menemukan entitas
colliding di titik spawn. FindObjectsKindaColliding sudah verified
dengan sektor ter-seed, tetapi CWorld::ProcessVerticalLine masih
`reversed`. Integrator harus membuktikan dulu probe atas sektor
kosong/ter-seed aman di harness; bila crash, fungsi ini turun ke
tidak-bisa. Spawn suksesnya (pool CCopPed 0x9C8 + ctor + world add)
tetap tidak-bisa.

### 4.3 CStoredCar::RestoreCar — dua bail yang aman

1. Model belum loaded: seed `ms_aInfoForModel[ModelIndex].m_status`
   (CStreamingInfo stride 0x14, m_status +0x10, m_flags +0x06) =
   REQUESTED (2) kedua sisi dan CarMods semua −1.
   RequestModel(ModelIndex, 8) lalu hanya meng-OR flags (8 =
   STREAMING_PRIORITY_REQUEST; DONT_REMOVE=16 tidak ter-set)
   tanpa menyentuh list/CD, kemudian status ≠ LOADED → return
   nullptr. Compare: return + entri streaming info kedua sisi.
2. Upgrade belum loaded: status model = LOADED (1) dengan entri
   tidak di list (InList false → RequestModel return sesudah OR
   flags), satu CarMod ≠ −1 dengan status upgrade REQUESTED dan
   linked-upgrade list kosong/−1 → HasVehicleUpgradeLoaded false
   → return nullptr sebelum `ms_compsToUse` ditulis.

Jangan seed status NOT_LOADED (0): RequestModel akan AddToList ke
requested list, membaca GetAnimFileIndex dari model-info, dan
menaikkan counter streaming — itu state streaming live, bukan
subset aman. Jalur sukses (ctor per m_vehicleType, matrix rebuild,
SetupUpgradesAfterLoad, SetRemap) tidak-bisa isolated.

### 4.4 CRemote::TakeRemoteControlOfCar — draft bersyarat

Bahan yang dibutuhkan: Players/PlayerInFocus kedua sisi
(pRemoteVehicle +0xE0), vehicle fake per sisi (AutoPilot +0x4C0,
flags +0x568, m_info +0x5A untuk SetStatus), old-remote fake atau
null, `CReferences::pEmptyList` di-seed node fake kedua sisi
(pola RefGuard test_events.cpp) untuk RegisterReference/
CleanUpOldReference, dan kamera: CCamera::TakeControl +
SetZoomValueCamStringScript menulis state TheCamera.
`TheCamera` ada di defined.txt build rev terakhir, tetapi komentar
test_hud_core2.cpp menyebutnya hanya direferensikan rev (bind ke
original). Integrator wajib cek ulang di build yang dipakai:
bila ada di kedua sisi, seed identik kedua sisi; bila hanya
original, snapshot/restore TheCamera di antara panggilan orig dan
rev lalu compare snapshot-nya. Tanpa kepastian itu case ini jangan
dikreditkan. MarkPlayerVehicle aman bila tidak ada player vehicle
(FindPlayerVehicle null → tidak ada SetStatus(9)).

TakeRemoteControlledCarFromPlayer subset VehicleCreatedBy ≠ 2
(+0x610) lebih bersih: compare vehicle fake (flag bit 3 clear),
Players (bCreateRemoteVehicleExplosion +0x11A,
bAfterRemoteVehicleExplosion +0x119, bFade… +0x11B,
TimeOfRemoteVehicleExplosion +0x11C dari timer ter-seed).
Catatan: pRemoteVehicle null deref di original — tidak diuji.

### 4.5 CPhoneInfo::Update — subset aman

Instance lokal 0xFA8 (nNumPhones +0x00, nNumScriptPhones +0x04,
ms_aPhone[50] stride 0x50 dari +0x08; per phone: vecPosition
+0x00, apMessages packed +0x0C, TimeStuffHappened +0x3C, pEntity
packed +0x40, nState +0x48, bNearBy +0x4C). Wajib ped fake
ter-seed di Players: tanpa ped, PositionOf(ped) deref null.
Seed juga timer + frameCounter kedua sisi dan TheCamera (posisi
kamera untuk proximity; soal kepemilikan TheCamera sama seperti
§4.4).

Subset yang teramati dan aman:

- nNumScriptPhones=0 (loop kosong) — bukti lemah, hanya sanity;
- proximity stagger: phone !bNearBy, (frameCounter + entity seed
  u16 +0x30) & 0xF == 0, jarak kamera <80 → bNearBy=true;
  dan kebalikannya bNearBy dibersihkan bila jarak >100;
- SCRIPT_QUIET_MESSAGEREPEATEDLY: timer − TimeStuffHappened
  ≥ 60001 → state jadi SCRIPT_RINGING_MESSAGEREPEATEDLY_ALREADY;
- ringing (state 4..6 dan 9): pulse scale menulis matrix entitas
  +0x28; dengan pEntity fake ber-matrix dan m_pRwObject null,
  UpdateEntityRw hanya UpdateRwFrame no-op. RingScale memakai
  `rand()` libc bersama: panggil `srand(konstan)` sebelum
  panggilan orig dan sebelum rev agar urutan rand identik, dan
  pilih timer yang gate-nya diketahui. Pickup tidak terjadi bila
  player jauh dari booth / di kendaraan / IsPedInControl false.

Yang menghalangi sisanya: statik file-local phones.cpp
(bDisplayingPhoneMessage, pPhoneDisplayingMessages, bPickingUpPhone,
pCallBackPed, PhoneEnableControlsTimer) ada sebagai `_ZL…` di build
rev tetapi di original kemungkinan simbol lokal yang tidak bisa
di-resolve adapter — jadi branch message-finished dan penekanan
pulse oleh bPickingUpPhone tidak bisa di-seed di sisi orig;
keduanya mulai false/null di proses fork segar dan Initialise()
kedua sisi bisa me-reset-nya, itu saja. Pickup branch memanggil
BlendAnimation + SetFinishCallback(PhonePickUpCB) + MakePlayerSafe
+ SetWideScreenOn + pad flags via CPad::GetPad(0): itu live
anim/input state, tidak-bisa isolated. Input device sungguhan
tidak dibutuhkan subset di atas; yang disentuh hanya flag pad
di memori.

### 4.6 CStuckCarCheck::AttemptToWarpVehicle — dua jalur false

- Sphere terlihat: seed TheCamera agar IsSphereVisible(warpPos, 4)
  true (mis. m_sphereMapRadius ≠ 0 dan kamera dekat warpPos;
  kepemilikan TheCamera seperti §4.4) → return false tanpa
  menyentuh vehicle/sektor.
- Ada mission entity intersecting: kamera jauh (sphere tidak
  terlihat), sektor world ter-seed satu entitas mission di kubus
  ±4 seperti adapter FindMissionEntitiesIntersectingCube existing
  → count ≠ 0 → return false. WarpPos tidak berubah di kedua jalur
  (parameter reference, ikut ter-compare).

Jalur sukses memanggil SetCoordsOfScriptCar: pool handle dari
pointer vehicle (vehicle wajib di pool storage kedua sisi), vtable
slot 5/15, GetDistanceFromCentreOfMassToBaseOfModel,
ClearStuckFlagForCar atas CTheScripts::StuckCars,
PlaceOnRoadProperly menurut tipe, ClearSpaceForMissionEntity,
JoinCarWithRoadAccordingToMission. Itu live vehicle/road state;
tidak diusulkan.

## 5. Kebutuhan OS / input device / state — ringkasan

- **OS/input device fisik: tidak ada** untuk seluruh slice ini.
  Tidak ada fungsi yang membaca gamepad, keyboard, touch, atau
  OS_*; keluarga HID di slice ini hanya destruktor. Fungsi yang
  benar-benar butuh input (InternalIsPressed/CacheAnalogValues
  CHIDJoystick, keyboard mapping CHIDKeyboardPC) berada di
  subsystem/kelas lain.
- **State game yang harus di-seed kedua sisi** (pola gpair/gsync
  existing; seeding satu sisi adalah pola crash r8): statik kelas
  sendiri, CTimer (ms + frameCounter), Players/PlayerInFocus,
  ms_modelInfoPtrs, ThePaths, aGarages/NumGarages, ms_groups,
  array CStats, ms_aInfoForModel, aSetPieces, m_aNodes. Semua
  statik yang disentuh wajib save/restore agar case lain di proses
  yang sama tidak tercemar (draft .cpp melakukannya via struct G).
- **State bersama yang tidak bisa di-seed per sisi**: rand() libc
  (reseed srand sebelum tiap sisi), free/operator delete libc
  (D0 HID), dan kemungkinan TheCamera serta statik file-local
  phone (cek kepemilikan simbol di build integrasi, §4.4–4.5).
- **File/disk**: tidak ada di subset yang diusulkan. Jalur yang
  menyentuh file (LoadMappingsFromDisk ctor keyboard, streaming
  CD) sengaja di luar subset.

## 6. Risiko dan hal BELUM TERBUKTI untuk integrator

1. Draft .cpp belum di-build dengan toolchain harness (NDK arm64)
   dan belum dijalankan; ABI Vec2 by-value AddOne, bool return,
   dan fake vtable IsTag mengikuti pola adapter existing tetapi
   tetap harus dibuktikan run pertama di perangkat. Pisahkan case
   per kelas seperti draft (8 case) agar crash terisolasi; bila
   satu case crash, pecah per simbol mengikuti pola slice r5/r8
   test_platform_world.cpp sebelum mengkreditkan simbol lain di
   case yang sama.
2. ModifySpeed dengan TimeToGetToNextLink ≤ 0, speed inf/NaN
   ekstrem, atau fraksi di luar rentang: original saturasi
   fcvtzs, C++ rev cast-nya UB — hasil A/B bisa beda. Draft
   membatasi ke duration >0; case terpisah untuk tepi itu adalah
   temuan tersendiri, jangan dicampur.
3. Kepemilikan TheCamera (rev vs shared) dan resolvability statik
   file-local phone di original: BELUM TERBUKTI dari repo saja,
   wajib cek nm/dlsym pada build integrasi sebelum case parsial
   Remote/Phone/Stuck ditulis.
4. ProcessVerticalLine atas sektor ter-seed (TryToGenerateCopPed):
   BELUM TERBUKTI aman di harness.
5. Bukti D0 HID tanpa interposisi allocator hanya no-crash;
   jangan kreditkan 10 D0 itu sebagai verified hanya dari itu
   tanpa keputusan eksplisit koordinator.
6. Case parsial mana pun yang lulus membuktikan subset jalurnya
   saja. Ledger status hanya berubah lewat
   `ledger/status-overrides.csv` sesudah bukti perangkat nyata,
   sesuai AGENTS.md; proposal ini tidak mengubah ledger, kode
   reversed, atau file bersama apa pun.

## 7. Langkah integrasi yang diusulkan

1. Salin draft .cpp ke `device-test/native/tests/` sebagai file
   baru (mis. `test_platform10.cpp`); include `../framework.h`
   sudah sesuai lokasi itu.
2. Regenerasi `native/cases.inc` + `native/ledger.inc` dengan
   `device-test/tools/gen_includes.py` (jangan edit tangan).
3. Build APK test dan jalankan filter grup `platform` / case
   `misc_b_*` di perangkat; catat hasil per case.
4. Untuk parsial, tulis case terpisah per fungsi mengikuti §4
   (jangan gabung ke case langsung), dengan nama case yang
   menunjukkan subset-nya, dan putuskan pengkreditan per fungsi
   secara eksplisit.
