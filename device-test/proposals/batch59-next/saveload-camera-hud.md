# Batch59-next — SAVELOAD 14 + CAMERA 2 + SCRIPTING 1 + HUD 36

Basis: HEAD `6a89b52`, verified 15.566/18.265 (ledger).
Sisa `reversed` persis: SaveLoad 14, Camera 2, Scripting 1,
HUD/UI 36. Read-only mapping; satu-satunya file ditulis
file ini. Tanpa edit source/adapter/commit/perangkat.
Label: TERAMATI = ledger/jsonl/source/proposal dibaca;
INFERENSI = deduksi pola; BELUM TERBUKTI = butuh rerun/
disasm. Verified hanya dari rerun A/B perangkat integrator.

## Fakta pengikat urutan

- HUD adalah satu-satunya slice ini yang rerun tiap batch
  (batch57 `hud_wave15` 2.147 case). Batch58 (mode-20
  `_ao` 16 case + pensiun veto 336 varian, plafon +21)
  belum rerun/apply saat mapping ini ditulis.
- `save_wave15` terakhir rerun **batch42** (495 case di
  source sekarang); grup tidak ada di rerun batch43-57.
- Camera: case khusus `wave55/w55_process_shake` +
  `w55_draw_borders` terakhir jalan 2026-12-19
  (`gtasa-results/2026-12-19-58cd5be/wave55.jsonl`),
  keduanya fail; grup wave55 tidak di daftar rerun
  batch43-57. DrawBorders juga terklaim generik
  batch4_coremath/wave110, ProcessShake hanya wave55.
- Scripting 1 (`AddToListOfConnectedLodObjects`) hidup di
  grup save_wave15 (e192), bukan grup scripting terpisah.
- Jadi langkah termurah batch59 bukan adapter baru, tapi
  **menghidupkan lagi 3 grup dorman** di rerun integrator:
  save_wave15 (495) + wave55 (8) + wave30 (8, gdtor HUD).

## HUD 36 = 12 + 21 + 3 (sesudah batch58)

TERAMATI batch57 jsonl x ledger:

- **12 belum pernah pass**, semua dapat `_ao` mode-20 di
  batch58: Menu_RateGame e19, OS_ApplicationPreinit e25,
  CHIDJoystick::InternalIsPressed e80, Menu_MapUpdate
  e298, OnSocialClub e401 (satu-satunya crash `_an`),
  Menu_MapInitPause e431, RadioSelection::Render e453,
  CTouchInterface::LoadFromFile e553, FlowScreen::Render
  e596, KeyboardMappingSelection::Render e597,
  MobileMenu::InitForPause e626, MenuSelection::Render
  e649. Cluster batch58: library-OS fake (e19/e25/e80),
  radar/map_limit_top (e298/e431/e626), inline badan asli
  DrawQuad/DrawTextDirect (e453/e596/e597), fix source
  LoadFromFile (e553), patchDataGot SigningOutfromApp
  (e401), vtable MenuSelection (e649).
- **21 sudah pernah pass tapi ter-veto** varian non-pass;
  batch58 memensiunkan 336 varian itu, plafon **+21**
  dengan syarat klaim pass tetap pass dan `_ao`
  e497/e498/e499/e503 (DrawControllerBound/
  DrawControllerSetupScreen/DrawFrontEnd/
  DrawWindowedText) pass — `_an` fail keempatnya artefak
  fake/inline menurut batch58, varian `_an` masih ada.
- **3 `__cxx_global_array_dtor` bare-ret 4B** (0x2329C4
  TouchInterface, 0x232C34 WidgetListShop, 0x235F34
  Radar): tidak di hud_wave15 sama sekali. TERAMATI
  `wave30/w30_array_dtor_bare_ret` **pass** 2026-12-19
  mengklaim ketiganya qualified `mangled@0xADDR`
  (19 klaim, 77 checks), tapi ledger tetap `reversed`
  dan tidak ada klaim lain atas 3 alamat itu di
  native/tests. Kenapa apply tidak menaikkan BELUM
  TERBUKTI (veto apply? qualified-claim handling? run
  set tidak lengkap?) — pertanyaan integrator, bukan
  pekerjaan adapter. Rerun wave30 di batch59 + cek log
  apply_verified atas 3 alamat ini = plafon +3 HUD
  tanpa kode baru.

Rumus sisa HUD sesudah rerun batch58: 3 gdtor + `_ao`
gagal dari 12 + (4 simbol e497-e503 bila `_ao`-nya
gagal, karena `_an` fail masih memveto). Best case
36 -> 3, dan 3 itu wave30. Mode-21 `_ap` batch59 hanya
untuk `_ao` yang masih fail/crash, per cluster di atas;
jangan buat mode baru sebelum hasil `_ao` dibaca.
Catatan: e19/e25/e80 pass via fake OS_* mode-20 hanya
menyamakan kontrak HUD; triase impl library
(OS_GetDeviceInfo/OS_ServiceRateApp tidak mencapai JNI)
tetap milik slice library.

## SAVELOAD 14 + SCRIPTING 1 (grup save_wave15, batch42)

TERAMATI batch42 jsonl, tiap simbol 3 varian
base/`_v`/`_w` masih ada di source:

### S1. Pensiun veto — plafon +3, tanpa fix/adapter

Pass `_w`, crash base+`_v` (pola persis pensiun HUD
batch57/58): `CPed::Load` (12_6), `DoGameSpecificStuff
BeforeSave` (10_3), `C_PcSave::SaveSlot` (37_7).
Batch42 memensiunkan pola ini untuk simbol pass batch40;
ketiganya baru pass di rerun batch42 sehingga belum
dipensiunkan. Hapus 6 case base/`_v`, pertahankan `_w`,
regen cases.inc, rerun save_wave15. Syarat: `_w` tetap
pass. Risiko dinyatakan: cakupan menyempit ke fixture
`_w` (seed terkaya) — sama seperti preseden HUD.

### S2. Fail deterministik — fix source/adapter terarah (3+1)

- **Scripting: `CTheScripts::AddToListOfConnectedLod
  Objects`** fail `_w` glob @91568 handleA orig=ff
  rev=00; diagw survive dua sisi. TERAMATI source rev
  loop interleaved (cek duplikat + slot -1 dalam satu
  loop); batch42 mencatat disasm orig dua fase
  (duplicate-scan penuh, lalu first-`-1`). Dengan seed
  `_w` slot0=-1, entri lain 0 dan handle (0,0): orig
  menemukan duplikat di entri 1 dan tidak menulis,
  rev menulis slot0. Fix kandidat: pisahkan dua loop
  di TheScripts.cpp — verifikasi disasm 0x3FFB84 dulu
  sebelum edit. Ini satu-satunya sisa Scripting.
- **`CPedIntelligence::Save`** fail base+`_w` work@0
  orig=00 rev=02, crash `_v`. TERAMATI source rev:
  count slot task terisi +2 bila slot0 kosong, lalu
  saveInt32(count) pertama. Orig menulis 0 pada
  fixture yang sama. INFERENSI syarat +2 terbalik/
  beda (mis. hanya bila slot0 terisi, atau count
  dihitung lain). Fix kandidat satu kondisi di
  PedIntelligence.cpp sesudah disasm 0x577574;
  jangan tebak arahnya dari log saja.
- **`CPostEffects::Save`** fail 3/3: base/`_v` work@12
  orig=a4 rev=7f, `_w` @185 orig=82 rev=00. Badan
  hanya CopyValues(global PostEffects -> buf 0x15C) +
  SaveData; global itu tidak ada di kGlobs adapter,
  jadi orig membaca .data hidup vs rev neutered/nol
  (proposal saveloadetc/03 sudah memprediksi persis).
  Adapter: seed global PostEffects identik dua sisi
  (kGlobs baru, ukuran dynsym kedua DSO) atau Load
  pola 4+0x15C dulu lalu Save. Bukan fix source
  kecuali rerun sesudah seed masih beda.
- **`CPlayerPed::Save`** crash base/`_v`, fail `_w`
  work@420 orig=4c rev=90. Offset 420 = byte terakhir
  blok CPedSaveStructure 0x1A4 sesudah size 4B
  (4+0x1A0..0x1A3). INFERENSI field ekor/padding
  struct yang tidak ditulis Construct satu sisi
  (poison stack/heap `_w` belum menyamakan karena
  buffer stack internal). Urutan: disasm ekor
  Construct 0x576758 + layout 0x1A0; bila padding
  murni, mask byte itu di compare adapter mode baru
  dengan alasan tertulis; bila field nyata, fix
  Construct. Jangan mask sebelum disasm.

### S3. Crash semua mode — adapter mode baru `_x` (8)

Crash base+`_v`+`_w` semua; diag split (di mana ada)
crash dua sisi = fixture/state, bukan bukti badan rev
salah. Urutan dalam cluster dari termurah:

1. `CScriptResourceManager::Load` (18_6): badan baca
   count uint16 dari work buffer lalu entri; fixture
   generik memberi count pola -> slot/scriptIndex
   unchecked -> crash. Adapter `_x`: stream terkontrol
   count=0, lalu count=1 type 0/3 (tanpa RequestModel/
   RequestSpecialChar), fake GOT
   CStreaming::LoadAllRequestedModels dua sisi,
   normalisasi scriptPtr ke indeks ScriptsArray
   (proposal saveloadetc/03). Jalur type 1/2 =
   fake RequestModel/RequestSpecialChar, tahap kedua.
2. `CPedSaveStructure::Extract` (13_5): senjata pola
   terisi -> GetWeaponInfo/RequestModel/GiveWeapon.
   Adapter `_x`: seed semua 13 senjata UNARMED +
   m_pMat valid + fake pool entry-exit (jalur penuh
   posisi/heading/health/flags), tahap kedua 1 senjata
   terisi dengan fake GOT GetWeaponInfo (info buffer
   modelId -1) + RequestModel/LoadAllRequestedModels/
   GiveWeapon perekam.
3. File cluster `CheckDataNotCorrupt` (31_0, diag
   e248 crash dua sisi), `C_PcSave::DeleteSlot`
   (37_5), `GenericLoad` (31_2, diag e250 crash dua
   sisi): semua masuk OpenFileForReading/OS_File*
   area dokumen dengan nama slot generik; signal-6
   tercatat sejak batch37. Adapter `_x`: fake GOT
   lapisan file dua sisi (CFileMgr OpenFile/
   GetTotalSize/CloseFile, OS_FileDelete, SetDir*)
   dengan stream dummy terkontrol — CheckData:
   checksum benar/salah/ukuran bukan kelipatan 4;
   DeleteSlot: file absen vs ada; GenericLoad:
   hanya early-exit file-absen + versi <=1 (out=true,
   ms_bLoading tertinggal) + tag-sync gagal. Jangan
   pernah nama slot asli; jangan file nyata.
   GenericLoad 29-block penuh TIDAK terisolasi jujur
   (proposal saveloadetc/01: kelas tidak-bisa) —
   klaim parsial butuh keputusan scope koordinator.
4. `CTheScripts::Save` (27_1, diag e217: orig crash,
   rev survive) + `CTheScripts::Load` (25_3, diag
   e203 crash dua sisi): tabel script generik
   (ScriptsArray count/PC/stack, ScriptSpace) belum
   ter-seed sebagai state konsisten; batch42 sudah
   menambah 11 global Save/Load ke kGlobs tapi crash
   tetap. Adapter `_x`: seed count=0 semua tabel
   (varSpaceSize, running-script index -1 terminator,
   brains/swap/invisibility/connect-lod nol) + work
   buffer stream pola untuk Load; naikkan count=1
   script idle sesudah count=0 hijau. Orig crash di
   Save = fixture belum sah, bukan target fix source.
5. `DoGameSpecificStuffAfterSucessLoad` (10_2):
   TextLoad file + CollisionSortOutAfterLoad +
   streaming scene + rebuild clothes + World/Scripts
   Process. Kelas tidak-bisa terisolasi penuh
   (saveloadetc/01). Adapter `_x` hanya dengan fake
   GOT semua sink itu + seed TheCamera/Players —
   yang teruji urutan panggilan + flag, bukan badan
   sink. Taruh terakhir; keputusan scope sama seperti
   GenericLoad.

## CAMERA 2 (grup wave55, fail 2026-12-19)

- **`CCamera::DrawBordersForWideScreen`** fail log
  DrawRect pertama: orig rect=(0,525,800),600 vs rev
  (0,600,800),525 pada 800x600 (bar=75); ekspektasi
  test (0,75,800),0 lalu (0,600,800),525. TERAMATI
  source rev: top CRect(0,bar,width,0), bottom
  CRect(0,height,width,height-bar). Orig rect pertama
  memuat nilai bottom-bar (525..600) — INFERENSI orig
  menggambar bottom dulu dan/atau urutan field CRect
  (left,top,right,bottom) beda dari asumsi rev.
  Fix kandidat di Camera.cpp sesudah disasm 0x4B9850
  memastikan urutan DrawRect + konstruksi field;
  sesuaikan ekspektasi wave55 hanya bila disasm
  membuktikan test yang salah. Satu simbol, rerun
  wave55 saja.
- **`CCamera::ProcessShake()`** fail bukan badan:
  `w55 slot GOT orig _ZN7CCamera12ProcessShakeEf` —
  adapter menuntut slot GOT ProcessShake(float) di
  orig, tidak ditemukan (INFERENSI panggilan internal
  langsung/inline di badan 36B, tanpa PLT). Rev
  memanggil ProcessShake(float) out-of-line satu TU.
  Adapter: jangan require GOT orig; seed state shake
  identik (m_shakeEndTime, timer, shaker/cam Front-Up)
  dan biarkan badan float asli jalan dua sisi, fake
  GOT sink hilirnya (InitShakeCams/
  CHandShaker_Process bila slot ada di dua DSO),
  bandingkan Front/Up + log sink. Alternatif
  noinline rev tidak menyelesaikan sisi orig.
  Cabang end<now (tanpa panggilan) tetap teruji.

## Urutan batch59 yang disarankan

0. **Integrator dulu**: rerun+apply batch58 (HUD plafon
   +33 bernama) sebelum worker HUD menyentuh apa pun;
   hasil `_ao` menentukan sisa HUD nyata.
1. **Tanpa kode baru**: tambah save_wave15 + wave55 +
   wave30 ke daftar rerun batch59. Wave30 menjawab
   gdtor +3 / kenapa apply diam; save/wave55
   mengkonfirmasi status batch42/Dec19 masih sama di
   tree sekarang (source Camera/Ped berubah sejak itu
   oleh slice lain — hasil lama tidak boleh dianggap
   vonis tree kini).
2. **Pensiun veto save S1** (+3 plafon) + **fix
   AddToList** (Scripting 1, disasm dulu) dalam satu
   worker save; rerun save_wave15.
3. **Camera**: fix DrawBorders (disasm) + adapter
   ProcessShake dalam satu worker wave55; rerun wave55
   (8 case, murah). Plafon Camera 2/2.
4. **Save S2 sisa**: disasm CPedIntelligence count +
   ekor PlayerPed struct; adapter seed PostEffects.
   Rerun save_wave15.
5. **Save S3 mode `_x`** berurutan 1->5 di atas, satu
   sub-cluster per checkpoint rerun; GenericLoad/
   AfterLoad parsial hanya sesudah keputusan scope.
6. **HUD mode-21 `_ap`** hanya untuk `_ao` batch58 yang
   fail/crash, per cluster; library-OS tetap slice
   library.

Plafon jujur slice ini: HUD +36 (33 batch58 + 3 wave30),
SaveLoad +11 terisolasi (3 pensiun + 3 S2 + 5 S3 nomor
1-4; GenericLoad/AfterLoad/CheckData/DeleteSlot
parsial-scope), Scripting +1, Camera +2. Sisanya
keputusan scope verified-parsial, bukan pekerjaan
adapter tambahan yang bisa dijanjikan.
