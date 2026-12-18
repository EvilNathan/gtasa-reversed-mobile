# Proposal adapter A/B — CORE/MATH grup 06 (CCamera dkk.)

## Hitungan (di awal, sesuai permintaan)

Ekstraksi `ledger/functions-arm64.csv`, `subsystem='Core/Math'`,
`status!='verified'`, class ∈ {CCamera, CQuadTreeNode, CRope,
CHandShaker, CCrime, CCutsceneObject, CIniFile, CHud}:
**73 baris, semuanya status `reversed`** — cocok persis rincian tugas
(CCamera 38, CQuadTreeNode 18, CRope 8, CHandShaker 3, CCrime 2,
CCutsceneObject 2, CIniFile 1, CHud 1). Konteks: Core/Math total
1.364 (634 verified, 730 reversed). Catatan: CQuadTreeNode ctor
C1/C2 berbagi alamat `0x4F2C68` dan dtor D1/D2 berbagi `0x4F2C88`,
jadi 73 baris = **71 alamat unik**; CCamera `~CCamera` di grup ini
adalah **D0** (`_ZN7CCameraD0Ev`, deleting destructor), D1/D2 sudah
verified lewat `test_models_misc.cpp`.

| Klasifikasi | Jumlah | Isi ringkas |
|---|---:|---|
| **L — bisa A/B langsung** | **39** | CCamera 14, CQuadTreeNode 18, CRope 3, CHandShaker 3, CCrime 1 |
| **P — parsial** | **30** | CCamera 22, CRope 4, CCrime 1, CCutsceneObject 2, CIniFile 1 |
| **T — tidak bisa (harness sekarang)** | **4** | `CCamera::~CCamera` D0, `CCamera::LoadPathSplines`, `CRope::CreateHookObjectForRope`, `CHud::Initialise` |
| Total | 73 | |

Definisi yang dipakai:

- **Langsung**: adapter baru cukup pola terbukti
  `test_maths.cpp`/`test_core_util.cpp`/`test_models_misc.cpp`
  (buffer ABI lokal sentinel identik, seed state kedua sisi lewat
  simbol data, `srand` ulang per sisi, fake entity/ped/pool,
  normalisasi pointer) dan cabang utama fungsi benar-benar
  dieksekusi. Boleh masuk daftar `DT_TEST` (kredit verified).
- **Parsial**: bisa di-A/B bermakna sebagian, tapi cabang utama
  butuh dunia/sektor terisi, RW frame asli, audio, file, input
  pad/HID/touch, atau render queue; atau hanya subset cabang yang
  aman. **Rekomendasi: jangan masukkan ke daftar `DT_TEST`** sampai
  integrator memutuskan subset itu cukup — preseden harness sendiri
  (RESULTS.md: deleting dtor "honestly excluded"; `test_models_misc`
  mengecualikan rand/ProcessShake/D0) menunjukkan kredit dari cabang
  trivial tidak jujur. Resep seeding subset + batasnya per fungsi
  di tabel bawah agar bisa dinaikkan kelasnya nanti.
- **Tidak bisa**: tidak ada panggilan bermakna yang aman di harness
  fork-per-case sekarang (file TXD/spline, alokasi object+RW+world,
  deleting dtor). Jalur trivial memang ada untuk sebagian, tapi
  mengkreditkannya tidak jujur — tetap T.

Draft adapter untuk **34 dari 39 L** ada di `g06-ccamera-draft.cpp`
di direktori ini (8 case: `quadtree_all`, `handshaker_all`,
`crime_detection_range`, `rope_controls_release_weight`,
`camera_ducking`, `camera_find3rd_renderblur_setrw`,
`camera_takecontrol`, `camera_process_shake`). 5 L sisanya
(`Restore`, `RestoreWithJumpCut`, `UpdateTargetEntity`,
`SetCameraDirectlyBehind/InFrontForFollowPed_ForAPed_CamOnAString`)
resep seeding-nya di §4, belum ditulis karena seeding
Players/TheCamera/reference-node panjang. Draft belum di-build
arm64/dijalankan; hanya syntax-check host `g++ -fsyntax-only`
lolos. Tidak ada akses perangkat/ADB dalam penyusunan proposal ini.

## 1. Temuan linkage yang menentukan seeding (TERAMATI dari source)

1. `build_apk.sh` me-rename simbol terdefinisi **dan referensi
   undefined bernama sama** ke `rev_`. Jadi panggilan internal rev
   ke fungsi yang sudah reversed (CCollision cone-cast, CWorld
   line-of-sight, CHandShaker::Process, CCam DW, CPlaceable::SetMatrix,
   CWanted, CPtrNodeSingleLink new/delete/Flush, CMBlur, …) masuk
   versi rev dengan global rev sendiri. Yang **tetap original**
   untuk kedua sisi: fungsi tanpa definisi rev — `FindPlayerPed/
   Vehicle/Entity/Coors/Speed`, `RwCameraSetNear/ FarClipPlane`,
   `RwFrameUpdateObjects/OrthoNormalize`, `RwIm3D*`, `OS_Mutex*`,
   `RenderQueue_Process/Flush`, `CHID_*`, `CTouchInterface_*`,
   `CAudioEngine` (definisi rev ada, tapi `this`-nya `AudioEngine`
   asm bersama), dan data asm tanpa definisi rev (`Scene`,
   `RsGlobal`, `TheText`, `gString`, `gHandShaker`,
   `StoreMatrixForMirror`, `renderQueue`, `TempVertexBuffer`,
   `AudioEngine`, `AEAudioHardware`, `currentPad`, …).
   **Integrator wajib verifikasi per simbol di `defined.txt` hasil
   build** — daftar di atas INFERENSI dari ada/tidaknya definisi di
   `source/`, bukan dari nm binary hasil build. Draft menangani
   keduanya lewat `dataBoth()` (rev tidak ada → pointer orig dipakai
   bersama + reseed antar sisi, tanpa failure palsu).
2. Konsekuensi terpenting: `FindPlayer*` original membaca
   `CWorld::Players` **original** untuk kedua sisi, sedangkan kode
   rev yang membaca `CWorld::Players` langsung (Restore,
   RestoreWithJumpCut, CamControl) membaca salinan **rev**. Adapter
   harus men-seed kedua array Players (stride `0x1D8`, `pPed` +0x00)
   + `PlayerInFocus` kedua sisi, dengan fake ped yang isinya identik
   (pointer beda → normalisasi relasi, bukan alamat).
3. `TheCamera` terdefinisi di `Camera.cpp` → salinan rev sendiri.
   Fungsi yang menyentuh `TheCamera` (bukan `this`):
   `SetCameraDirectlyBehind/InFront…_ForAPed…` (pTargetEntity +
   CamTargetEntity di TheCamera), `Process` (ProcessScriptedCommands
   di TheCamera), `TryToStartNewCamMode`/`StartFixed` (Source
   TheCamera), `CRope::Update/Render` (posisi + IsSphereVisible
   TheCamera; rev Rope memanggil rev IsSphereVisible atas rev
   TheCamera). Seed kedua TheCamera identik dan ikut dibandingkan.
4. Statik fungsi-lokal terpisah per sisi dan **tidak bisa di-reseed
   dari luar**: `CalculateGroundHeight` (lastPos/groundHeight*),
   `CameraColDetAndReact` (lowestZ/lowestZModel/camPosCached),
   `CopyCameraMatrixToRWCam` (lastTrans/At/Up/Right),
   `ProcessObbeCinemaCamera*` (oldMode/timeForNext per fungsi),
   `CamControl` (reqMode/lastPedState/pedClicks/carClicks),
   `InitShakeCams` done-flag. Satu-satunya cara sinkron: urutan
   panggilan identik per sisi sejak case mulai (fork per case =
   statik segar dari parent), termasuk warm-up. Jangan menyisipkan
   panggilan ekstra satu sisi saja (mis. probe) di tengah urutan.
5. `rand()` libc bersama: `srand(seed)` tepat sebelum tiap sisi
   (pola `test_audio_util.cpp`/`test_events.cpp`). Pemakai di grup
   ini: CHandShaker 3 fungsi, `CCamera::Process` (shake),
   `CRope::Update` (jitter node). Tanpa reseed semua float sesudah
   draw pertama bergeser — kegagalan palsu massal.
6. Trik fake entity building: `m_info` type 1 + `u16@0x2A & 0x440
   == 0` + `m_iplIndex == 0` membuat `CEntity::RegisterReference`
   no-op kedua sisi (TERAMATI `Entity.cpp`), dan
   `CleanUpOldReference` atas `pReferences == nullptr` aman. Ini
   yang membuat TakeControl/Attach/Restore bisa L tanpa pool
   reference. Untuk ped asli (type 3) trik ini tidak berlaku:
   seed `CReferences::pEmptyList` fake node per sisi (pola
   `test_models_misc.cpp:4219`).

## 2. Risiko utama

### Float / NaN / inf (kamera)

- Framework `expectMem` mentoleransi lane float32 rel 2e-5 dan
  `NearF` menganggap NaN==NaN, tapi **lane integer di dalam buffer
  yang sama ikut tertoleransi** — preseden `test_core_util.cpp`
  (435 near-miss menyembunyikan divergensi Normalise). Untuk buffer
  CCamera 0xDB0 yang campur float/int/pointer, bandingkan field
  integer/enum/flag secara eksak terpisah, atau terima risiko
  divergensi mode/flag kecil lolos sebagai near-miss. Draft memakai
  `expectMem` utuh untuk buffer kamera — integrator pertimbangkan
  membelah perbandingan field diskrit (Mode, WhoIsInControl,
  m_iModeToGoTo, flag byte) sebagai `expectEq`.
- NaN yang deterministik dan layak diuji: HandShaker clamp
  (NaN → −limit, limit negatif/NaN), ducking speedSqr NaN,
  Find3rdPerson FOV/dist/mult NaN, QuadTree rect/point NaN (quirk
  beda antara `InSector` out-of-line vs salinan inline, dan
  `FindSector(point)` NaN-x ke kiri vs inline PointSector ke kanan),
  UpdateWeightInRope pos NaN / FixedAtNode 31 (0/0), TakeControlAttach
  offset NaN (equality false → offset dipakai apa adanya).
- NaN/inf yang **berbahaya**: sudut wrap loop (`LimitAngle`-style di
  CamControl/Process beta wrap — diff inf = loop tak berujung),
  `AvoidTheGeometry` fov NaN → radius sphere NaN masuk
  TestSphereAgainstWorld (perilaku sektor tak teruji), ProcessShake
  degree NaN aman tapi Front NaN meracuni cam untuk panggilan
  berikutnya dalam urutan yang sama. Taruh kasus NaN perusak state
  paling akhir atau buffer segar per kasus (draft: buffer segar).
- `CVector::Normalise` vektor nol: x=1, y/z tak diubah (quirk
  tercatat); komponen ~1e30: magSq inf, invMag 0, inf*0=NaN.
  Muncul di Find3rdPerson, ProcessShake, AvoidTheGeometry,
  UpdateWeightInRope (delta.Normalise di jalur taut).

### State global

- Selain §1: `gpCamColVars/gCamColVars/gCurCamColVars/gCurDistForCam`
  (terdefinisi `Cam.cpp` → per sisi; seed `gpCamColVars` menunjuk
  array sisi sendiri), `gLastRadiusUsedInCollisionPreventionOfCamera`,
  `AvoidTheWallsFraction/Speed`, `bDidWeProcessAnyCinemaCam`,
  `gbCineyCamMessageDisplayed`, `gCinematicModeSwitchDir`,
  `SequenceOf*` (data .data original; rev mungkin salinan —
  verifikasi defined.txt), `CDraw::ms_fAspectRatio/ms_fFOV/
  ms_fNearClipZ/ms_fFarClipZ`, `CTimer::*`, `CWorld::pIgnoreEntity`
  (AvoidTheGeometry menulis lalu mengosongkan — pastikan tidak
  bocor antar sisi), `CRopes::PlayerControlsCrane`,
  `CIniFile::Ped/CarNumberMultiplier`, `CPopulation/CCarCtrl::Max*`.
- `Scene.camera` bersama original: fungsi near-clip menulis lewat
  `RwCameraSetNearClipPlane(Scene.camera, …)` original. Seed
  `Scene.camera` ke fake RwCamera buffer, snapshot sesudah tiap
  sisi, **pulihkan pointer asli sesudah case** (fork memang
  membuang, tapi dalam satu case fungsi lain bisa membaca Scene).
  Fake RwCamera nol mungkin cukup (setter near clip terutama
  menyimpan +0xA8), tapi BELUM TERBUKTI tidak menyentuh frustum/
  view-window — itu alasan fungsi-fungsi ini P, bukan L.

### Crash / hang (jangan dipanggil di adapter)

- `CCamera::ConsiderPedAsDucking(nullptr)`, `SetRwCamera(nullptr)`,
  `CRope::ReleasePickedUpObject` hook nullptr,
  `CRope::PickUpObject` carried/hook tanpa matrix,
  `CQuadTreeNode::operator delete(nullptr/luar pool)`,
  `DeleteItem(item,rect)` sektor overlap tanpa child,
  `AddItem` depth negatif, `UpdateWeightInRope` FixedAtNode >31,
  `ProcessShake` m_CurShakeCam di luar 0..5,
  `LoadPathSplines` handle file sembarang, `CHud::Initialise`
  (TXD), `CRope::Update` mode pickup 2/3 (loop rotasi asli tidak
  pernah decrement — hang 25 detik per case, timeout tercatat),
  pool CPtrNode habis (tulis lewat null), pool QuadTree habis di
  tengah AddItem rekursif.
- Timeout loader 25 detik/case; hang satu sisi = case timeout,
  bukan bukti divergensi. Batasi sweep random agar case L selesai
  jauh di bawah itu (draft: ribuan panggilan kecil, aman).

### Quirk yang harus dipertahankan di ekspektasi

- GetFadingDirection idle=2, SetWideScreenOff menyalin state,
  AddShake mengabaikan argumen (sudah verified, konteks notes
  ledger), ProcessShake(float) argumen diabaikan,
  UpdateWeightInRope weight diabaikan + aCoors[31]=pos sebelum
  cabang, ReleasePickedUpObject `m_WinchDisabled=60` walau tak ada
  yang dibawa, DoControlsApply type 1..3 selalu true,
  FindImmediateDetectionRange default 14 di luar tabel,
  LoadIniFile file gagal = multiplier tak disentuh tapi Max*
  tetap ditulis, RemoveLighting argumen diabaikan,
  QuadTree item disimpan hanya di leaf depth-0 dan diduplikasi ke
  sektor overlap, DeleteItem menghapus maks. satu salinan per node
  tapi mengunjungi semua node, operator new slot bebas tidak
  langsung dipakai ulang, InitPool `m_bDealWithNoMemory` tak ditulis.

## 3. Tabel per fungsi

Alamat dari ledger; L/P/T sesuai definisi di atas. "Seed" =
prasyarat adapter; semua buffer CCamera 0xDB0 sentinel identik,
ActiveCam valid (0..2; di luar itu Cams[ActiveCam] OOB).

### CCamera (38)

| Fungsi | Alamat | Kelas | Alasan / seed / batas |
|---|---|---|---|
| CameraColDetAndReact | 0x4B09B4 | P | Cone-cast dunia kosong saja yang aman; cabang hit + bike/lowestZ butuh geometri/model. Seed gpCamColVars per sisi, gCurCamColVars, gCurDistForCam, Scene fake, CTimer, pIgnoreEntity; statik lowestZ/camPosCached sinkron via urutan identik. |
| ImproveNearClip | 0x4B0E78 | P | Cabang vehicle type≠3/4, ped swim/parachute/jetpack dengan fake intel bisa; cabang col-sphere ped + CheckPeds terisi butuh model/dunia. Scene fake wajib. |
| HandleCameraMotionForDucking | 0x4B1298 | L | Draft. Fake ped+intel+task duck (secondary[1], vtable type 0x19F, byte +0x29), CTimer seed, source/target null diizinkan. |
| HandleCameraMotionForDuckingDuringAim | 0x4B15A8 | L | Draft, sama seperti di atas. |
| ConeCastCollisionResolve | 0x4B2F50 | P | source==target early-false trivial; unequal = cone-cast dunia kosong (hit=false, pos=source, outDist=1). Cabang hit butuh cache kolisi terisi. Jangan kredit dari early-out saja. |
| AvoidTheGeometry | 0x4B391C | P | Dunia kosong: LOS + sphere test kosong, FindPlayerPed seed, Scene fake, CDraw aspect, Avoid globals, CTimer. Cabang hit/penetration tak tercover. fov NaN hindari. |
| ~CCamera (D0) | 0x4B4BDC | T | Deleting dtor; D1/D2 sudah verified. Konvensi harness mengecualikan D0 (RESULTS wave 13). |
| CamControl | 0x4B4C48 | P | Subset paused (m_bIdleOn, cull off, lookingAtPlayer false) + ped-target zoom smoothing bisa; cabang penuh butuh pad/HID/touch/garage/cull/player asli. Statik reqMode/pedClicks sinkron urutan. Subset paused terlalu trivial untuk kredit. |
| Restore | 0x4B7F40 | L | Resep §4. Seed Players kedua sisi + fake ped state sweep (53/57/59/61), vehicle null/ada via ped original, pAttached building/null. |
| ProcessObbeCinemaCameraPlane | 0x4B8274 | P | Subset "belum waktunya" (bDidWe=true, timer belum lewat) hanya menulis m_iModeObbe+flag. Cabang start memanggil TryToStartNewCamMode berurutan + statik oldMode. |
| ProcessObbeCinemaCameraHeli | 0x4B84C0 | P | Sama, sequence 7. |
| ProcessObbeCinemaCameraBoat | 0x4B8720 | P | Sama, sequence 3. |
| ProcessObbeCinemaCameraTrain | 0x4B891C | P | Sama, sequence 6. |
| ProcessObbeCinemaCameraCar | 0x4B8B0C | P | Sama, sequence 11. |
| StartTransition | 0x4B8D0C | P | Sweep mode lama/baru dengan target building/ped, lookingAtPlayer false, vehicle null: matematika interpolasi tercover; cabang garage/train/LOS-clear/player-coors tidak. |
| StartTransitionWhenNotFinishedInter | 0x4B94A8 | P | Delegasi StartTransition + flag; kelas mengikuti StartTransition. |
| RestoreWithJumpCut | 0x4B94B4 | L | Resep §4. Seperti Restore + cabang cooperative dua pemain (Players[0/1] kedua sisi, vehicle sama/beda/null). |
| Find3rdPersonCamTargetVector | 0x4B9AD8 | L | Draft. Mode 49 two-player aim ikut; mult X/Y + aspect seed per sisi. |
| CalculateGroundHeight | 0x4BA958 | P | Dunia kosong + lompat posisi >20 untuk memaksa query; cache statik sinkron urutan; cabang hit butuh entity+modelInfo box. Type 0/1/2/lain. |
| Process | 0x4BAB78 | P | Seed penuh (target, cam mode sederhana, Scene fake, TheCamera kedua sisi, CTimer, srand, CDraw, water kosong) mungkin untuk satu mode; cabang transisi/avoid/shake/underwater tak tercover semua. Jangan kredit dari satu mode. |
| UpdateTargetEntity | 0x4BBEC0 | L | Resep §4. Cabang early-return, retarget ped, bike flag, vehicle+task 1022 dengan fake task vtable; tanpa dunia. |
| ProcessMusicFade | 0x4BC6C0 | P | Cabang fade dengan CTimer seed bisa; ekor audio (IsLoadingTuneActive/SetMusicFader atas AudioEngine bersama + AEAudioHardware+0x1FC) snapshot/reseed antar sisi. m_bMusicFading=false trivial saja tidak cukup. |
| CopyCameraMatrixToRWCam | 0x4BCA24 | P | Fake RwCamera+frame (frame +0x20 matrix) + statik last* sinkron urutan + snap-back panggilan kedua; RwFrameUpdateObjects/OrthoNormalize original atas frame fake BELUM TERBUKTI aman untuk semua field frame. |
| UpdateSoundDistances | 0x4BCDC8 | P | frame%12≠0 murni interpolasi; frame%12==0 query vertikal dunia kosong. pTargetEntity wajib valid bila mode mask cocok. |
| SetCameraUpForMirror | 0x4BCFD4 | P | Butuh CopyCameraMatrix fake frame + PushMirrorCommand renderQueue fake (seed queue: cursor, +0x3E8≠0 lewati Process, +0x3E9=0 lewati mutex, kapasitas +0x400 besar lewati Flush) + StoreMatrixForMirror bersama snapshot/reseed. |
| RestoreCameraAfterMirror | 0x4BD168 | P | Sama seperti di atas. |
| TryToStartNewCamMode | 0x4BD64C | P | Mode 6 (TakeControl 1st person), mode invalid, mode 0 tanpa vehicle bisa; FindPlayerCoors di pintu masuk wajib fake ped original berposisi. Mode DW/water/ground/roof tidak tercover. |
| RenderMotionBlur | 0x4BF08C | L | Draft. CMBlur render bare-ret mobile; sweep BlurType, buffer utuh dibandingkan (tanpa mask). |
| SetCameraDirectlyBehindForFollowPed_ForAPed_CamOnAString | 0x4BF104 | L | Resep §4. TheCamera kedua sisi + ped fake bermatrix; null ped aman. |
| SetCameraDirectlyInFrontForFollowPed_ForAPed_CamOnAString | 0x4BF194 | L | Resep §4, sama. |
| SetRwCamera | 0x4BF318 | L | Draft. Fake RwCamera; MotionBlurOpen bare return. |
| TakeControl | 0x4BF474 | L | Draft (entity non-null). Entity null butuh seed Players (§4) untuk cabang PlayerEntityOrVehicle. |
| TakeControlAttachToEntity | 0x4BF5E8 | L | Draft (attach non-null). Attach null butuh seed Players. |
| SetNearClipBasedOnPedCollision | 0x4BF860 | P | Matematika murni tapi menulis Scene.camera bersama via RW setter; fake Scene + gpCamColVars + gPedClipDist seed. NaN/inf distSqr deterministik. Naik L bila fake RwCamera terbukti aman di perangkat. |
| ConsiderPedAsDucking | 0x4BF8F4 | L | Draft. Null ped dilarang. |
| ProcessShake(float) | 0x4BFDFC | L | Draft. gHandShaker reseed + srand + warm-up InitShakeCams; CurShakeCam 0..5 saja. |
| GetRoughDistanceToGround | 0x4C01DC | P | Mengikuti CalculateGroundHeight (cache statik + dunia kosong); Source.z − ground. |
| LoadPathSplines | 0x54DC14 | T | Handle file LoadLine + alokasi spline ownership + DeleteCutSceneCamDataMemory. Fixture file masa depan: buka file sintetis via CFileMgr kedua sisi dari external-files, seed m_arrPathArray null, bandingkan isi spline + bebaskan. Handle 0/sembarang dilarang. |

### CQuadTreeNode (18 baris, 16 unik) — semua L, draft `quadtree_all`

Prasyarat bersama: `InitPool` kedua sisi + fake pool
`CPools::ms_pPtrNodeSingleLinkPool` per sisi (storage/flags/
freeIndex −1) sebelum AddItem/GetAll/dtor; item sentinel pointer;
pohon penuh untuk DeleteItem-rect; depth negatif dilarang.

| Fungsi | Alamat | Kelas | Catatan |
|---|---|---|---|
| InitPool | 0x4F2AF8 | L | Bandingkan size/freeIndex/owns/flags; storage + m_bDealWithNoMemory mask; idempotent. |
| operator new | 0x4F2BAC | L | Indeks slot + freeIndex + flags; isi sampai penuh (nullptr, freeIndex 0); argumen ukuran diabaikan. |
| operator delete | 0x4F2C2C | L | Rewind freeIndex; null/luar pool dilarang. |
| C1 / C2 ctor | 0x4F2C68 | L | Mask m_pad +0x3C. |
| D1 / D2 dtor | 0x4F2C88 | L | Anak ke pool masing-masing, pointer anak tidak di-null; bandingkan flags/freeIndex delta. |
| GetAll | 0x4F2DC8 | L | Urutan item (prepend = terbalik per node); Flush out sesudahnya. |
| GetAllMatching(CRect) | 0x4F2E68 | L | Termasuk rect NaN/inverted/outside. |
| InSector | 0x4F2FB0 | L | Sektor −2..100, depth 0/negatif, NaN (beda quirk vs inline). |
| GetAllMatching(CVector2D) | 0x4F30A0 | L | Titik NaN/midline. |
| FindSector(CVector2D) | 0x4F3160 | L | NaN x → kiri. |
| ForAllMatching(CRect) | 0x4F31B8 | L | Callback menerima query rect + item; rekam urutan. |
| ForAllMatching(CVector2D) | 0x4F32F0 | L | Callback menerima query point + item. |
| FindSector(CRect) | 0x4F3398 | L | Rect menyentuh/straddle midline → −1. |
| AddItem | 0x4F3430 | L | Duplikasi sektor overlap, drop di luar (depth≠0), NaN overlap semua. |
| DeleteItem(void*) | 0x4F36B0 | L | Satu salinan per node, semua node dikunjungi. |
| DeleteItem(void*,CRect) | 0x4F3790 | L | Hanya pohon penuh (child null = crash asli). |

### CRope (8)

| Fungsi | Alamat | Kelas | Alasan / seed / batas |
|---|---|---|---|
| Update | 0x4F7D1C | P | Subset RopeType 0/invalid (fisika node + tail) dengan TheCamera seed dekat, srand, CTimer; cabang crane/pad/touch/audio/pool pickup + mode 2/3 hang tidak tercover. FixedAtNode 31 lewati fisika; timeStep 0 → inf speeds. |
| Render | 0x4F93B8 | P | Hanya early-out tak terlihat/jauh ≥120 yang aman; jalur gambar RwIm3D + TempVertexBuffer bersama = T untuk kredit. |
| Remove | 0x4F9644 | P | Tanpa carried/hook trivial; hook branch CWorld::Remove + delete entity (vtable deleting dtor) butuh entity pool/sektor asli. |
| CreateHookObjectForRope | 0x4F9BA8 | T | Alokasi CObject pool + ctor RW object + CWorld::Add. Early-return hook ada/type invalid trivial, tidak dikreditkan. |
| UpdateWeightInRope | 0x4F9C9C | L | Draft. Weight diabaikan; FixedAtNode 0..31; segLen 0/negatif; pos NaN/inf. |
| DoControlsApply | 0x4FA35C | L | Draft. Sweep type 0..255 × crane. |
| ReleasePickedUpObject | 0x4FA3CC | L | Draft. Hook wajib non-null. |
| PickUpObject | 0x4FA508 | P | Fake entity bermatrix + modelInfo col-box seed per sisi + hook fake; cabang object/vehicle SetIsStatic/AddToMovingList/SetStatus dan RegisterReference ped/object belum aman penuh. Type lain (mis. ped) subset teraman. |

### CHandShaker (3) — semua L, draft `handshaker_all`

| Fungsi | Alamat | Kelas | Catatan |
|---|---|---|---|
| Process | 0x4B283C | L | srand + CTimer nonclipped per sisi; limit 0/negatif/NaN, interval 0/negatif, timeStep NaN/negatif/raksasa, arg NaN/inf; rangkaian 10 langkah. |
| SetDefaults | 0x4C057C | L | srand per sisi; field3C + matrix tak disentuh (sentinel ikut dibandingkan). |
| Reset | 0x4C0660 | L | srand per sisi; hanya angle nol + velocity redraw. |

### CCrime (2)

| Fungsi | Alamat | Kelas | Alasan / seed / batas |
|---|---|---|---|
| ReportCrime | 0x4C9E00 | P | Early-out committedBy null/pedType>1/CRIME_NONE trivial. Jalur penuh: fake player ped di Players original + wanted fake (multiplier negatif/NaN, level), victim ped fake (PoliceDontCare, IsPedPointerValid, GOODBOY TheText/AddBigMessage/Score Players), WorkOutPolicePresence dunia kosong, GermanGame seed. Kredit hanya bila jalur registrasi + bump benar-benar jalan. |
| FindImmediateDetectionRange | 0x4CA068 | L | Draft. Sweep −100..100 + INT_MIN/MAX. |

### CCutsceneObject (2)

| Fungsi | Alamat | Kelas | Alasan / seed / batas |
|---|---|---|---|
| SetupLighting | 0x4F5D04 | P | Cabang scorched (flag bit29) memanggil ActivateDirectional/CarFX/ReplaceNormalLights original atas Scene.world; cabang normal GenerateLightsAffectingObject dunia + GetLightingFromCol. Snapshot state lampu global belum teridentifikasi → belum bisa dibandingkan jujur. |
| RemoveLighting | 0x4F5DDC | P | Argumen diabaikan; scorched melewati RemoveLights, lalu SetAmbientColours/DeActivateDirectional original. Sama seperti di atas. |

### CIniFile (1)

| Fungsi | Alamat | Kelas | Alasan / seed / batas |
|---|---|---|---|
| LoadIniFile | 0x4D70FC | P | Jalur file-absen aman (multiplier tak disentuh, Max* 25/12 ditulis, SetDir kedua sisi) tapi itu bukan bukti parser. Naik L dengan fixture `gta3.ini` sintetis: seed StorageRoot/BasePath CFileMgr kedua sisi ke direktori fixture (pola grup 04), gString bersama snapshot/reseed, sweep isi file (valid, clamp 0.5/3.0, tak terparse, satu baris, NaN/inf teks). |

### CHud (1)

| Fungsi | Alamat | Kelas | Alasan |
|---|---|---|---|
| Initialise | 0x55C1C8 | T | TxdAddSlot/Load `MODELS\HUD.TXD` + SetTexture 6 sprite + ReInitialise. Butuh file TXD + registry tekstur; ReInitialise sendiri sudah verified terpisah. |

## 4. Resep seeding 5 L yang belum di draft

Pola bersama: seed `CWorld::Players` orig+rev (2×0x1D8, pPed +0x00)
dan `PlayerInFocus` orig+rev; fake ped 0x800 identik isi per sisi
(state +0x54C, vehicle +0x708, flag +0x585, matrix +0x18 menunjuk
fake matrix per sisi, transform +0x08); `CReferences::pEmptyList`
fake node per sisi (≥8 node, ppReferenceAddress nullptr) agar
RegisterReference ped tidak scavenging pool null; bandingkan buffer
kamera dengan mask slot pointer + relasi target (ped sisi sendiri /
vehicle / lama), dan isi fake ped/vehicle.

- **Restore**: pAttachedEntity null dan building; pedState sweep
  {0,53,57,59,61}; vehicle ada = ped original +0x708 menunjuk fake
  vehicle (FindPlayerVehicle original membacanya untuk kedua sisi —
  relasi target rev menunjuk vehicle bersama itu, orig juga;
  normalisasi sebagai "vehicle bersama"), vehicle null = mode
  FOLLOWPED target ped sisi masing-masing. Flag hasil:
  m_bCameraJustRestored, m_bStartInterScript, WhoIsInControl=0,
  m_iModeToGoTo.
- **RestoreWithJumpCut**: seperti Restore + m_bCooperativeCamMode
  on/off, Players[1].pPed ada/null, vehicle1/2 sama/beda/null,
  flag +0x585 bit0, m_ModeForTwoPlayers* seed beda-beda agar cabang
  terbaca dari m_iModeToGoTo, m_bAllowShootingWith2PlayersInCar.
- **UpdateTargetEntity**: pTargetEntity building/ped/vehicle fake
  (velocity +0x68 untuk bike flag), WhoIsInControl 2 + modeObbe
  7/8 + pedState 63, m_bLookingAtPlayer, transitionState 0/non0,
  vehicle ada + intel task manager fake (simplest task vtable
  type 1022 vs lain vs null), coop flag global seed. Tanpa dunia.
- **SetCameraDirectlyBehind/InFront…_ForAPed…**: seed TheCamera
  orig+rev identik (ActiveCam, pTargetEntity +0x938,
  Cams[ActiveCam].CamTargetEntity +0x1F8 building/null), `this`
  buffer terpisah, ped fake bermatrix (xy/yy sweep termasuk 0,0 →
  GetATanOfXY(0,0)) dan ped null. Bandingkan `this` + TheCamera
  kedua sisi (mask pointer, relasi slot = ped bersama).
  Quirk: target ditulis ke TheCamera, flag/orientasi ke `this`.

## 5. Urutan integrasi yang disarankan

1. `quadtree_all` + `handshaker_all` + `crime_detection_range`
   (paling murni; validasi fake pool + srand di perangkat).
2. `rope_controls_release_weight`, `camera_ducking`,
   `camera_find3rd_renderblur_setrw`, `camera_takecontrol`.
3. `camera_process_shake` (validasi gHandShaker shared vs per-sisi
   dari defined.txt dulu).
4. Tulis 5 L resep §4 sebagai case terpisah per fungsi agar crash
   seeding Players tidak menjatuhkan kredit yang sudah lolos.
5. Parsial hanya dinaikkan satu-satu dengan bukti cabang utama
   jalan (mis. SetNearClipBasedOnPedCollision bila fake Scene
   terbukti aman; LoadIniFile dengan fixture; ConeCast/
   CameraColDetAndReact bila cache kolisi sintetis tersedia).
