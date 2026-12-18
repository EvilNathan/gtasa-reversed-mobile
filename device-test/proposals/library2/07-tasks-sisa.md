# 07 — Tasks sisa belum verified (114 fungsi): draft adapter A/B + risiko

Kelompok 7/10 slice library2. DRAFT proposal saja: tidak ada file bersama,
ledger, source reversed, atau perangkat yang disentuh. Semua klaim di bawah
dari ledger + source + adapter yang ada di disk; belum ada run perangkat
untuk proposal ini (BELUM TERBUKTI).

## Ringkasan terukur (TERAMATI dari disk)

- Ledger `subsystem=Tasks`: 3852 baris = 3738 `verified` + **114 `reversed`**
  (114 mangled unik, 112 alamat unik: D1/D2 PlayHandSignalAnim dan
  ProstituteSolicit berbagi alamat).
- **100/114 sudah disebut di adapter yang ada** (test_tasks/wave8/9/10/11)
  tapi tetap `reversed`: artinya belum pernah lolos A/B di run mana pun yang
  tercatat, bukan belum dicoba. 14 tanpa adapter = 13 dtor yang
  dikecualikan wave11 (9 D0 4-byte abstrak/konkret + PlayHandSignal D0/D1/D2
  + Prostitute D0/D1/D2, dihitung per mangled) dikurangi CTaskSimple D0 yang
  sempat masuk test_tasks; __cxx_global_array_dtor.16 disebut wave11 sebagai
  tidak diklaim.
- Driver generik wave10/11 (self pola small-int + lane pointer entity,
  fixture pool/Players[0]/timer/save-buffer, varian _s/_p/_v/z/w) sudah
  menaikkan Tasks dari 342 sisa (awal wave11) ke 114 ini. Sisa ini adalah
  ekor yang gagal/crash/timeout di semua varian itu, jadi adapter generik
  tambahan dengan pola sama tidak menjanjikan; yang dibutuhkan fixture
  kurasi per keluarga atau pengakuan tidak-terisolasi.
- Catatan pohon kerja saat analisis: test_wave10/11 (varian z/w) termodifikasi
  belum commit dan berlabel BELUM TERBUKTI di header-nya; sebagian dari 100
  itu mungkin lolos di run berikutnya tanpa adapter baru. Cek hasil run
  terbaru sebelum mengintegrasikan draft ini (risiko R6).

## Klasifikasi

| Kelas | Arti | Jumlah |
|---|---|---:|
| A langsung | fixture kurasi kecil menguji cabang nyata badan, tanpa ped/vehicle/world hidup | 15 |
| B parsial | hanya gerbang/cabang ter-seed yang jujur terisolasi (assoc/clump fake, pool fake, global kosong, save-buffer); cakupan sempit wajib dicatat | 61 |
| C tidak | butuh ped/vehicle/world/anim/audio/input/script hidup, atau deleting-dtor/TU-static; fake akan mengukur fixture | 38 |
| Total | | 114 |

Kelas B bukan janji verified: preseden wave10/11 menaikkan simbol dari
gerbang keadaan-kosong, tapi untuk sisa ini gerbangnya sudah dicoba generik
dan gagal, jadi B di sini berarti "mungkin dengan seeding persis layout",
dengan cakupan yang harus ditulis di header adapter seperti wave10/11.

## Draft adapter (file pendamping)

`07-tasks-sisa-draft.cpp` — 10 DT_TEST, 11 simbol kelas A:
CTaskManager x8 (SetTask, AddSubTasks, SetTaskSecondary, SetNextSubTask,
ManageTasks, ParentsControlChildren, Flush, FlushImmediately),
CCover::DoLineCheckWithinObject, CTaskComplexAvoidEntity::ComputeSphere.
Sisa 5 kelas A (CalculateSearchPositionAndRanges, CalcBlendRatio,
ReleaseEntity, EntitySeekPosCalculatorVehicleId,
CPedList::RemovePedsAttackingPedType) mengikuti pola sama tapi butuh
seeding field/global tambahan; belum didraf agar tidak mengarang offset
yang belum dibaca ulang dari header masing-masing.

Pola draft, mengikuti test_tasks.cpp (fake recording vtable) bukan driver
generik wave11:

- Fake task recording: vtable slot 1/3/4/5/7/9/10/11/12 mencatat
  (slot, indeks task, argumen skalar); D0 fake tidak membebaskan memori.
- Manager buffer 0x60 persis layout TaskManager.h (m_tasks +0x00 x5,
  m_tasksSecondary +0x28 x6, m_pPed +0x58 sentinel tak-dideref); rantai
  selalu terminating (daun simple atau CreateFirst/Next null + parent null).
- Bandingkan urutan panggilan + isi 11 slot dinormalisasi ke indeks task,
  bukan pointer mentah (beda library, heap, tag MTE). Pointer asing = -2,
  kegagalan nyata, tidak dinormalisasi diam-diam.
- Skenario per fungsi: cabang quirk yang TERAMATI di source (daun
  non-simple di-delete+null, bool SetTask diabaikan, ManageTasks daun
  non-simple tidak menyentuh secondary, ParentsControlChildren subtask
  null+berubah = deref tanpa cek jadi TIDAK diuji, FlushImmediately
  gerbang MakeAbortable prioritas 2).
- DoLineCheck: segitiga bidang + kasus tepi + 64 acak; CVector by-value
  sebagai HFA 3 s-lane. ComputeSphere: entity translate +0x08, matrix
  null +0x18, model index +0x32, ms_modelInfoPtrs di-seed dua sisi dan
  dipulihkan; kasus count=0 menguji quirk NaN centre.
- Satu simbol per DT_TEST (preseden triase wave5/11: crash memblokir
  dirinya saja). Draft lolos `g++ -fsyntax-only` di host; itu bukan bukti
  perilaku dan bukan bukti kompilasi arm64/NDK.

Integrasi (di luar proposal ini, butuh keputusan koordinator): salin ke
device-test/native/tests/ sebagai file wave berikutnya, daftarkan di
cases.inc lewat generator yang berlaku, build APK, run fork-per-case di
perangkat, baru naikkan yang lolos di status-overrides. Jangan gabung
dengan varian z/w yang belum teruji dalam satu run tanpa filter per grup,
agar kegagalan bisa diatribusikan.

## Risiko

- **R1 pass palsu sisi-sama**: adapter yang memanggil orig dua kali (atau rev dua kali) selalu hijau. Draft memisahkan fn per sisi eksplisit; review integrasi wajib mengecek ini, ini kelas bug adapter yang sudah pernah terjadi di wave-wave awal.
- **R2 global bersama antar sisi**: global yang definisinya hanya di original (cover points, task sequences, melee/anim tables, ms_modelInfoPtrs bila rev tidak punya salinan) dibagi dua sisi: mutasi sisi pertama mengubah masukan sisi kedua. Seed ulang sebelum tiap sisi + pulihkan sesudahnya; untuk Load/CreateTask save-buffer, posisi work-buffer juga di-reset per sisi.
- **R3 rantai tak terminating = timeout**: AddSubTasks/SetNextSubTask/ManageTasks/ParentsControlChildren berputar selama CreateFirst/Next/Control mengembalikan task non-simple baru. Fixture wajib membuktikan terminasi secara konstruksi (graf hingga, daun simple/null), bukan mengandalkan timeout fork.
- **R4 delete atas fixture**: D0/deleting-dtor dan Flush atas task pool nyata membebaskan slot yang kemudian dibandingkan. Fake D0 mencatat tanpa membebaskan; konsekuensinya perilaku operator delete/pool tidak teruji oleh draft ini dan tidak boleh diklaim.
- **R5 lane pointer & MTE**: hasil alokasi pool/heap dan pointer ber-tag MTE berbeda antar sisi walau perilaku sama (penyebab gagal StartAnim wave10 r12/r13). Normalisasi ke indeks slot/pointee-head hanya untuk lane yang diketahui; normalisasi berlebihan menyembunyikan bug reversed nyata.
- **R6 duplikasi run z/w**: 100/114 sudah punya entri adapter; varian z/w wave10/11 belum commit/teruji saat analisis. Mengintegrasikan draft sebelum run itu berisiko kerja ganda dan atribusi hasil kabur.
- **R7 cakupan gerbang kelas B**: lolos gerbang kosong (assoc null, group kosong, scanner kosong) tidak membuktikan badan penuh. Header adapter wajib menyebut cabang yang tidak terjangkau, seperti honest-scope wave10/11; kalau tidak, verified jadi klaim berlebih.
- **R8 sret/HFA & bool masking**: fungsi return CVector by-value (GetPositionToOpenCarDoor, ComputeTarget via out-ref) dan bool8 yang di-mask 0xFF salah ditangkap driver generik x-lane. Adapter kurasi harus memakai prototipe ABI persis (HFA s-lane / sret x8) dan membandingkan byte bool apa adanya.
- **R9 rand/timer/streaming**: StartRandomLoopAnim, allocator random-group, ProcessGroup timer, RequestModel/AddAnimBlockRef bergantung rand(), CTimer, dan refcount streaming global. Reseed rand + timer per sisi, simpan/pulihkan refcount; kalau tidak, sisi kedua melihat state sisi pertama.
- **R10 crash quirk asli**: beberapa badan menderef tanpa cek null (ParentsControlChildren subtask null, ComputeSphere col model, TriggerEvent intelligence). Menguji input itu meng-crash dua sisi dan tidak membuktikan apa-apa selain quirk; fork-per-case menampungnya, tapi jangan jadikan kasus lulus/gagal.

## Urutan pengerjaan yang disarankan

1. Run varian z/w wave10/11 yang sudah ada; coret yang lolos dari daftar ini.
2. Integrasikan draft kelas A (11 simbol), run terfilter grup tasks_sisa.
3. Lima kelas A sisa dengan seeding field dari header masing-masing.
4. Kelas B per keluarga fixture: allocator timer/group-kosong (11),
   CarEnterExit geometri door (9 dari 12; 3 sisanya C), anim callback/
   StartAnim gerbang (9), save-buffer CreateTask/Load (3), interior/formation/
   cover global-kosong (6), D1/D2 PlayHandSignal+Prostitute (4 mangled).
5. Kelas C (38) tinggal reversed dengan alasan per fungsi di tabel; jangan
   dipaksa fake. Jalur satu-satunya adalah harness in-game/state hidup,
   di luar pola device-test terisolasi saat ini.

## Tabel per fungsi (114)

| Kelas | Alamat | Ukuran | Fungsi | Adapter ada? | Alasan / fixture |
|---|---|---:|---|---|---|
| C | 0x2375C0 | 4 | __cxx_global_array_dtor.16 | ya | TU-static dtor, bukan fungsi ledger yang bisa dipanggil; wave11 mengecualikan eksplisit |
| B | 0x5848FC | 156 | CTaskComplexTreatAccident::CreateTask() | ya | save work-buffer ter-seed dua sisi + CPools::GetPed pool fake; isi buffer menentukan cabang |
| B | 0x584998 | 156 | CTaskSimpleGiveCPR::CreateTask() | ya | save work-buffer + GetPed pool fake |
| B | 0x5D5DF4 | 136 | CCover::ShouldThisBuildingHaveItsCoverPointsCreated(CBuilding*) | ya | FindPlayerCoors (Players[0]) + bound centre/radius modelInfo ter-seed |
| A | 0x5D61C4 | 688 | CCover::DoLineCheckWithinObject(CColTriangle*, int, CVector*, CVector*, CVector, CVector) | ya | geometri murni segitiga/vertex/normal; CrossProduct saja |
| C | 0x5D734C | 4 | CTask::~CTask() | tidak | D0 deleting-dtor 4B (D1+operator delete / trap abstrak): menghapus fixture sendiri, preseden wave6/11/14 mengecualikan |
| C | 0x5D74FC | 4 | CTaskSimple::~CTaskSimple() | ya | D0 deleting-dtor 4B (D1+operator delete / trap abstrak): menghapus fixture sendiri, preseden wave6/11/14 mengecualikan |
| C | 0x5D755C | 4 | CTaskComplex::~CTaskComplex() | tidak | D0 deleting-dtor 4B (D1+operator delete / trap abstrak): menghapus fixture sendiri, preseden wave6/11/14 mengecualikan |
| C | 0x5D75F0 | 4 | CTaskSimpleAnim::~CTaskSimpleAnim() | tidak | D0 deleting-dtor 4B (D1+operator delete / trap abstrak): menghapus fixture sendiri, preseden wave6/11/14 mengecualikan |
| B | 0x5D7DB0 | 136 | CTaskSimpleRunNamedAnim::FinishRunAnimMovePedCB(CAnimBlendAssociation*, void*) | ya | assoc/node fake (GetNode/GetCurrentTranslation/SetDeleteCallback) + ped pos |
| B | 0x5D860C | 568 | CTaskSimplePlayHandSignalAnim::StartAnim(CPed*) | ya | BlendAnimation/AddAnimation butuh clump+anim block; hanya gerbang bail/assoc-null yang jujur terisolasi |
| B | 0x5D889C | 308 | CTaskComplexPlayHandSignalAnim::~CTaskComplexPlayHandSignalAnim() | tidak | D1/D2: seed ms_modelInfoPtrs+anim block/streaming refcount; D0 (36B) deleting-dtor = C, lihat catatan |
| B | 0x5D889C | 308 | CTaskComplexPlayHandSignalAnim::~CTaskComplexPlayHandSignalAnim() | tidak | D1/D2: seed ms_modelInfoPtrs+anim block/streaming refcount; D0 (36B) deleting-dtor = C, lihat catatan |
| C | 0x5D89D0 | 36 | CTaskComplexPlayHandSignalAnim::~CTaskComplexPlayHandSignalAnim() | tidak | D0 deleting-dtor (D1+operator delete): menghapus fixture sendiri, preseden wave6/11/14 |
| B | 0x5D9CEC | 464 | CTaskSimpleFight::SetPlayerMoveAnim(CPlayerPed*) | ya | AddAnimation/GetAssociation atas clump fake; anim nyata tak terisolasi |
| B | 0x5DA664 | 548 | CTaskSimpleFight::GetAvailableComboSet(CPed*, signed char) | ya | tabel CWeaponInfo + RequestModel/AddAnimBlockRef streaming; combo dari field ped |
| C | 0x5DBC40 | 1704 | CTaskSimpleFight::FightHitPed(CPed*, CPed*, CVector&, CVector&, short) | ya | damage event+audio ped/weapon+Fx blood+Say+task fighting: butuh dua ped hidup |
| C | 0x5DC648 | 612 | CTaskSimpleFight::FightHitObj(CPed*, CObject*, CVector&, CVector&, short, unsigned char) | ya | ObjectDamage+ApplyForce+audio+Fx: butuh object/physical hidup |
| B | 0x5DDBD0 | 604 | CTaskSimpleUseGun::RemoveStanceAnims(CPed*, float) | ya | assoc stance fake + pad player ter-seed; BlendAnimation gerbang saja |
| C | 0x5DEEF4 | 1936 | CTaskSimpleUseGun::AimGun(CPed*) | ya | kamera 3rd-person+IK PointArm/LookAt+bone ped+gas tank vehicle |
| B | 0x5E24A8 | 304 | CTaskSimpleChoking::UpdateChoke(CPed*, CPed*, unsigned char) | ya | dua ped fake + assoc; Register/CleanUp reference + BlendAnimation gerbang |
| C | 0x5E9174 | 1280 | CTaskSimpleGangDriveBy::FireGun(CPed*) | ya | kamera+weapon Fire+skin hierarchy matrix+gun flash: ped/vehicle/senjata hidup |
| C | 0x5E9674 | 992 | CTaskSimpleGangDriveBy::AimGun(CPed*) | ya | kamera+weapon Fire+skin hierarchy matrix+gun flash: ped/vehicle/senjata hidup |
| B | 0x5EA460 | 356 | CTaskComplexDestroyCarMelee::CreateFirstSubTask(CPed*) | ya | weapon info + heading ped/target; alokasi subtask dari pool fake |
| A | 0x5EA5C4 | 160 | CTaskComplexDestroyCarMelee::CalculateSearchPositionAndRanges(CPed*) | ya | posisi ped/target vehicle dari field; aritmetika jarak/range |
| B | 0x5EAC1C | 872 | CTaskComplexDestroyCarMelee::ControlSubTask(CPed*) | ya | switch tipe subtask fake + jarak target; konstruksi subtask pool fake |
| B | 0x5F5268 | 184 | CTaskSequences::Load() | ya | save work-buffer + ScriptSequenceTaskArray global bersama: reseed wajib, mutasi global bersama risiko |
| B | 0x5F6A9C | 40 | CTaskSimpleTriggerEvent::ProcessPed(CPed*) | ya | ped+0x538 intelligence -> CEventGroup::Add nyata atas event fake/pool event |
| C | 0x5FD8E8 | 4 | CTaskComplexEnterCar::~CTaskComplexEnterCar() | tidak | D0 deleting-dtor 4B (D1+operator delete / trap abstrak): menghapus fixture sendiri, preseden wave6/11/14 mengecualikan |
| B | 0x602288 | 144 | CTaskComplexLeaveCarAsPassengerWait::SetPedInZerothPassengerSeat(CPed*) const | ya | konstruksi+ProcessPed subtask car-set-ped nyata: vehicle fake menentukan gerbang |
| B | 0x605C90 | 160 | CTaskSimpleCarDrive::FinishAnimCloseDoorRollingCB(CAnimBlendAssociation*, void*) | ya | assoc callback + vehicle ClearGettingOutFlags atas buffer vehicle |
| C | 0x60621C | 944 | CTaskSimpleCarDrive::ProcessArmBopping(CPed*, unsigned char, float) | ya | anim arm+door/window/damage vehicle+quat frame: ped di mobil hidup |
| C | 0x607954 | 264 | CTaskComplexDriveToPoint::IsTargetBlocked(CPed*, CEntity**, int) const | ya | line-of-sight/world entity scan di sekitar target vehicle |
| C | 0x60D590 | 576 | CTaskComplexGoToCarDoorAndStandStill::ComputeRouteToDoor(CPed const&) | ya | PedGeometryAnalyser bbox/hit-side/route round entity vehicle nyata |
| B | 0x60E098 | 220 | CTaskSimpleCarAlign::StartAnim(CPed const*) | ya | vehicle anim group + GetPositionToOpenCarDoor + BlendAnimation gerbang |
| B | 0x60E7CC | 152 | CTaskSimpleCarOpenDoorFromOutside::FinishAnimCarOpenDoorFromOutsideCB(CAnimBlendAssociation*, void*) | ya | assoc callback + field ped/vehicle ter-seed |
| B | 0x60EDCC | 168 | CTaskSimplePickUpBike::StartAnim(CPed const*) | ya | vehicle anim group + BlendAnimation gerbang, bike fake |
| B | 0x60F344 | 176 | CTaskSimpleCarCloseDoorFromInside::FinishAnimCarCloseDoorFromInsideCB(CAnimBlendAssociation*, void*) | ya | assoc callback + field ped/vehicle ter-seed |
| B | 0x610860 | 124 | CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse::ComputeTarget(CVector&) const | ya | wait-task -> target vehicle+door; ReflectedTarget butuh modelInfo/door offset |
| C | 0x6109E0 | 996 | CTaskSimpleCarSetPedInAsPassenger::ProcessPed(CPed*) | ya | occupancy vehicle+crime+event+weapon+task manager ped hidup |
| C | 0x610DC4 | 728 | CTaskSimpleCarSetPedOut::ProcessPed(CPed*) | ya | remove driver/passenger+garage+weapon+task baru: ped/vehicle hidup |
| C | 0x611198 | 1180 | CTaskSimpleCarSetPedInAsDriver::ProcessPed(CPed*) | ya | event cop-car/group+crime+occupancy+task drive: state dunia penuh |
| B | 0x6121EC | 136 | CTaskSimpleCarJumpOut::StartAnim(CPed const*) | ya | BlendAnimation gerbang + finish callback; vehicle/ped field ter-seed |
| B | 0x613190 | 268 | CTaskSimpleCarSlowDragPedOut::FinishAnimCarSlowDragPedOutCB(CAnimBlendAssociation*, void*) | ya | damage manager door status atas vehicle buffer + assoc callback |
| B | 0x617490 | 1348 | CCarEnterExit::GetNearestCarPassengerDoor(CPed const&, CVehicle const&, CVector&, int&, bool, bool, bool) | ya | geometri door vehicle (modelInfo/nodes/flags) ter-seed; tanpa world scan bila flag gerbang |
| B | 0x617E20 | 972 | CCarEnterExit::GetPositionToOpenCarDoor(CVehicle const&, int) | ya | door offset anim group/modelInfo + matrix vehicle ter-seed |
| B | 0x6181EC | 1304 | CCarEnterExit::GetNearestCarDoor(CPed const&, CVehicle const&, CVector&, int&) | ya | geometri door + ped/vehicle pos; cabang bike/locked ter-seed |
| B | 0x618704 | 376 | CCarEnterExit::IsPathToDoorBlockedByVehicleCollisionModel(CPed const&, CVehicle&, CVector const&) | ya | col model vehicle ter-seed + TestLineSphere; bukan world collision |
| B | 0x618FE0 | 212 | CCarEnterExit::IsClearToDriveAway(CVehicle const&) | ya | field vehicle/fire/towed ter-seed; gerbang murni atas buffer |
| C | 0x6191F8 | 716 | CCarEnterExit::IsPlayerToQuitCarEnter(CPed const&, CVehicle const&, int, CTask*) | ya | pad input player + task aktif + vehicle/ped hidup |
| B | 0x619650 | 96 | CCarEnterExit::RemoveCarSitAnim(CPed const&) | ya | assoc clump ped fake; StopNonPartialAnims gerbang |
| B | 0x6196B0 | 72 | CCarEnterExit::RemoveGetInAnims(CPed const&) | ya | assoc clump ped fake, badan kecil |
| B | 0x6196F8 | 252 | CCarEnterExit::AddInCarAnim(CVehicle const&, CPed*, bool) | ya | anim group vehicle + BlendAnimation gerbang atas clump fake |
| B | 0x6197F4 | 820 | CCarEnterExit::SetAnimOffsetForEnterOrExitVehicle() | ya | field self/anim association ter-seed; offset aritmetika |
| C | 0x619B64 | 3820 | CTaskUtilityLineUpPedWithCar::ProcessPed(CPed*, CVehicle*, CAnimBlendAssociation*) | ya | 3820B: line-up ped-vehicle-anim penuh, door/heading/IK state hidup |
| B | 0x61AA50 | 184 | CTaskUtilityLineUpPedWithCar::GetPositionToOpenCarDoor(CVehicle*, float, CAnimBlendAssociation*) | ya | wrapper posisi door dari vehicle+assoc ter-seed |
| B | 0x61AB08 | 952 | CTaskUtilityLineUpPedWithCar::GetLocalPositionToOpenCarDoor(CVehicle*, float, CAnimBlendAssociation*) | ya | geometri lokal door vehicle/modelInfo ter-seed |
| C | 0x61AEC0 | 388 | CCarEnterExit::QuitEnteringCar(CPed*, CVehicle*, int, bool) | ya | task manager ped + getting-in flags + event vehicle hidup |
| C | 0x61B044 | 564 | CCarEnterExit::SetPedInCarDirect(CPed*, CVehicle*, int, bool) | ya | occupancy/task/event ped-vehicle hidup |
| B | 0x61C4C8 | 140 | CTaskComplexHitPedWithCar::ComputeEvasiveStepMoveDir(CPed const&, CVehicle*) | ya | ComputeEntityHitSide atas ped/vehicle pos ter-seed |
| C | 0x61C724 | 1276 | CTaskSimpleKillPedWithCar::ProcessPed(CPed*) | ya | damage response+event group+audio vehicle+localisation: tabrakan hidup |
| C | 0x61E604 | 1364 | CTaskComplexWalkRoundBuildingAttempt::ComputeRoute(CPed const&) | ya | route mengelilingi building: collision/world geometry nyata |
| B | 0x62DFAC | 236 | CTaskSimpleDoHandSignal::ProcessPed(CPed*) | ya | task secondary IK/say fake + alokasi PlayHandSignal dari pool; on-screen flag ter-seed |
| B | 0x62FAF0 | 104 | CTaskComplexProstituteSolicit::~CTaskComplexProstituteSolicit() | tidak | D1/D2: FindPlayerPed(-1) butuh Players[] ter-seed + CleanUpOldReference; D0 deleting = C |
| B | 0x62FAF0 | 104 | CTaskComplexProstituteSolicit::~CTaskComplexProstituteSolicit() | tidak | D1/D2: FindPlayerPed(-1) butuh Players[] ter-seed + CleanUpOldReference; D0 deleting = C |
| C | 0x62FB58 | 112 | CTaskComplexProstituteSolicit::~CTaskComplexProstituteSolicit() | tidak | D0 deleting-dtor (D1+operator delete): menghapus fixture sendiri, preseden wave6/11/14 |
| C | 0x6316D8 | 4 | CTaskSimpleGoTo::~CTaskSimpleGoTo() | tidak | D0 deleting-dtor 4B (D1+operator delete / trap abstrak): menghapus fixture sendiri, preseden wave6/11/14 mengecualikan |
| C | 0x631794 | 472 | CTaskSimpleGoTo::SetUpIK(CPed*) | ya | g_ikChainMan LookAt + pad + player ped hidup |
| A | 0x634938 | 444 | CTaskComplexFollowPointRoute::CalcBlendRatio(CPed*, bool) | ya | ped pos + route points + BaseRatio; field self ter-seed, tanpa world |
| B | 0x6357A0 | 272 | CTaskComplexFollowNodeRoute::ComputeRoute() | ya | node route/path global ter-seed kosong/terbatas; node nyata = world |
| C | 0x636C64 | 4 | CTaskComplexWander::~CTaskComplexWander() | tidak | D0 deleting-dtor 4B (D1+operator delete / trap abstrak): menghapus fixture sendiri, preseden wave6/11/14 mengecualikan |
| B | 0x6379FC | 108 | CTaskComplexWander::ScanForBlockedNode(CVector const&, CEntity const*) const | ya | ped/vehicle scanner global kosong ter-seed; isi scanner = world |
| A | 0x639458 | 308 | CTaskComplexAvoidEntity::ComputeSphere(CColSphere&, CEntity**) | ya | 16 entity pos buffer (matrix/translate), aritmetika murni; quirk count=0 NaN bisa diuji |
| B | 0x640B6C | 436 | CTaskInteriorBeInHouse::GetInfoForPedToUse(CPed*, int*) | ya | InteriorGroup FindInteriorInfo global ter-seed; info interior nyata tak ada terisolasi |
| B | 0x640EC4 | 388 | CTaskInteriorBeInOffice::GetInfoForPedToUse(int*) | ya | InteriorGroup global ter-seed kosong/terbatas |
| B | 0x6435E4 | 284 | CTaskInteriorSitAtDesk::StartRandomLoopAnim(CPed*, float) | ya | assoc fake + rand reseed dua sisi; BlendAnimation gerbang |
| C | 0x646E74 | 516 | CTaskSimpleJump::HasPedHitHead(CPed*) | ya | CWorld::TestSphereAgainstWorld + event handler ped hidup |
| C | 0x64AF7C | 1904 | CTaskSimpleJetPack::ProcessControlInput(CPlayerPed*) | ya | pad/HID/kamera/weapon player hidup, 1904B |
| B | 0x64BD1C | 244 | CTaskSimpleJetPack::ApplyRollAndPitch(CPed*) | ya | quat/matrix ped ter-seed + RtQuatRotate; field jetpack ter-seed |
| A | 0x64E084 | 276 | CTaskManager::SetTask(CTask*, int, bool) | ya | hanya panggilan vtable CTask (slot 1/3/4/7/9/10/11/12); fake recording task + rantai terminating cukup, tanpa ped/world nyata |
| A | 0x64E198 | 160 | CTaskManager::AddSubTasks(CTask*) | ya | hanya panggilan vtable CTask (slot 1/3/4/7/9/10/11/12); fake recording task + rantai terminating cukup, tanpa ped/world nyata |
| A | 0x64E5C8 | 268 | CTaskManager::SetTaskSecondary(CTask*, int) | ya | hanya panggilan vtable CTask (slot 1/3/4/7/9/10/11/12); fake recording task + rantai terminating cukup, tanpa ped/world nyata |
| A | 0x64E788 | 232 | CTaskManager::SetNextSubTask(CTask*) | ya | hanya panggilan vtable CTask (slot 1/3/4/7/9/10/11/12); fake recording task + rantai terminating cukup, tanpa ped/world nyata |
| A | 0x64E870 | 640 | CTaskManager::ManageTasks() | ya | hanya panggilan vtable CTask (slot 1/3/4/7/9/10/11/12); fake recording task + rantai terminating cukup, tanpa ped/world nyata |
| A | 0x64EAF0 | 312 | CTaskManager::ParentsControlChildren(CTask*) | ya | hanya panggilan vtable CTask (slot 1/3/4/7/9/10/11/12); fake recording task + rantai terminating cukup, tanpa ped/world nyata |
| A | 0x64EC28 | 292 | CTaskManager::Flush() | ya | hanya panggilan vtable CTask (slot 1/3/4/7/9/10/11/12); fake recording task + rantai terminating cukup, tanpa ped/world nyata |
| A | 0x64ED4C | 688 | CTaskManager::FlushImmediately() | ya | hanya panggilan vtable CTask (slot 1/3/4/7/9/10/11/12); fake recording task + rantai terminating cukup, tanpa ped/world nyata |
| C | 0x64F1B0 | 4 | CTaskComplexPartner::~CTaskComplexPartner() | tidak | D0 deleting-dtor 4B (D1+operator delete / trap abstrak): menghapus fixture sendiri, preseden wave6/11/14 mengecualikan |
| C | 0x65329C | 6128 | CTaskSimplePlayerOnFoot::ProcessPlayerWeapon(CPlayerPed*) | ya | 6128B: pad/kamera/target/weapon/anim/audio player penuh |
| C | 0x654A8C | 684 | CTaskSimplePlayerOnFoot::PlayIdleAnimations(CPlayerPed*) | ya | pad+stats+streaming+Say+assoc clump player hidup |
| C | 0x65596C | 1212 | CTaskSimplePlayerOnFoot::PlayerControlZelda(CPlayerPed*, bool) | ya | pad/sprint/duck/surface/weapon player hidup |
| B | 0x655E28 | 308 | CTaskSimplePlayerOnFoot::ProcessPed(CPed*) | ya | pad player + task fighting/use-gun fake + move state; gerbang saja |
| B | 0x6587BC | 240 | CTaskSimpleSwim::ApplyRollAndPitch(CPed*) | ya | matrix ped + PedIK RotateTorso frame fake; UpdateRwFrame gerbang |
| C | 0x6588AC | 100 | CTaskSimpleSwim::CreateFxSystem(CPed*, RwMatrixTag*) | ya | FxManager CreateFxSystem/Play: sistem FX hidup |
| C | 0x65EA94 | 952 | CTaskSimpleHoldEntity::DropEntity(CPed*, bool) | ya | physical moving list+event group+col model entity hidup |
| A | 0x65F484 | 48 | CTaskSimpleHoldEntity::ReleaseEntity() | ya | CleanUpOldReference atas ref ter-seed/null; tanpa entity hidup |
| C | 0x65F618 | 808 | CTaskSimpleHoldEntity::SetPedPosition(CPed*) | ya | skin hierarchy matrix array + bone ped hidup |
| A | 0x6627D0 | 332 | CEntitySeekPosCalculatorVehicleId::ComputeEntitySeekPos(CPed const&, CEntity const&, CVector&) const | ya | entity matrix/heading + ms_modelInfoPtrs[model]->colModel box ter-seed; ped tak dibaca |
| B | 0x66291C | 16 | CEntitySeekPosCalculatorEntitySurface::ComputeEntitySeekPos(CPed const&, CEntity const&, CVector&) const | ya | tail-call ComputeClosestSurfacePoint: entity col model ter-seed/gerbang kosong |
| A | 0x66773C | 216 | CPedList::RemovePedsAttackingPedType(int) | ya | daftar fake ped + intelligence/task-manager fake (FindTaskByType rantai terminating) |
| B | 0x667B64 | 556 | CFormation::GenerateGatherDestinations_AroundCar(CPedList*, CVehicle*) | ya | ped list + vehicle pos/matrix ter-seed; destinasi aritmetika |
| B | 0x668698 | 736 | CFormation::FindCoverPoints(CVector, float) | ya | cover point global/object CanBeUsedToTakeCoverBehind ter-seed kosong |
| B | 0x668DEC | 1164 | CTaskAllocatorKillOnFoot::AllocateTasks(CPedGroupIntelligence*) | ya | group intelligence kosong/leader fake + timer; alokasi task pool fake |
| B | 0x669378 | 492 | CTaskAllocatorAttack::TargetIsArmed() | ya | group member fake + weapon melee flag ter-seed |
| B | 0x669564 | 240 | CTaskAllocatorAttack::ProcessGroup(CPedGroupIntelligence*) | ya | timer allocator ter-seed (gerbang expiry) + group kosong |
| B | 0x669654 | 156 | CTaskAllocatorAttack::AllocateTasks(CPedGroupIntelligence*) | ya | delegasi KillOnFoot atas group kosong/leader fake |
| B | 0x6697E0 | 596 | CTaskAllocatorPlayerCommandAttack::AllocateTasks(CPedGroupIntelligence*) | ya | leader/player flag group fake; alokasi pool fake |
| B | 0x669A34 | 64 | CTaskAllocatorPlayerCommandAttack::ProcessGroup(CPedGroupIntelligence*) | ya | timer/field allocator ter-seed, badan 64B |
| B | 0x669B2C | 172 | CTaskAllocatorKillThreatsBasic::ProcessGroup(CPedGroupIntelligence*) | ya | timer + group/threat kosong ter-seed |
| B | 0x669BD8 | 700 | CTaskAllocatorKillThreatsBasic::AllocateTasks(CPedGroupIntelligence*) | ya | threat list kosong + InterestingEvents gerbang; pool fake |
| B | 0x66A38C | 948 | CTaskAllocatorKillThreatsBasicRandomGroup::AllocateTasks(CPedGroupIntelligence*) | ya | group acak: rand reseed + threat kosong; RunTimedAnim pool fake |
| B | 0x66A81C | 172 | CTaskAllocatorKillThreatsDriveby::ProcessGroup(CPedGroupIntelligence*) | ya | timer + group kosong ter-seed |
| B | 0x66A8C8 | 984 | CTaskAllocatorKillThreatsDriveby::AllocateTasks(CPedGroupIntelligence*) | ya | ComputeClosestPeds atas group kosong + InterestingEvents gerbang |
| C | 0x66AD1C | 4 | CTaskAllocator::~CTaskAllocator() | tidak | D0 deleting-dtor 4B (D1+operator delete / trap abstrak): menghapus fixture sendiri, preseden wave6/11/14 mengecualikan |

Mangled persis tiap baris ada di ledger/functions-arm64.csv
(subsystem=Tasks, status=reversed); tidak disalin ke tabel agar tidak
ada transkripsi tangan yang bisa menyimpang. Draft .cpp memakai mangled
verbatim dari ledger untuk 11 simbolnya.
