# 09 — population-decision (PED+VEHICLE, 91 fungsi belum-verified)

Worker slice PED+VEHICLE kelompok 09. Kelas: `CPopCycle`, `CPopulation`,
`CGangs`, `CPedType`, `CDecisionMakerTypes`, `CDecision`,
`CDecisionMakerTypesFileLoader`, `CDecisionSimple`,
`CPedDebugVisualiser`.

## Koreksi cakupan (TERAMATI dari ledger)

- Filter persis `subsystem=Ped AND class IN daftar AND status!=verified`
  menghasilkan **66** baris, bukan ±92. Kelas yang sama dengan label
  subsystem lain (`AI/Population`, `Core/Math`, `SaveLoad`, `Game/Other`)
  menambah 25 baris → **91 total**, cocok dengan perkiraan ±92 di tugas.
  Proposal ini mengklasifikasikan **91** itu (kolom Subsystem di tabel
  menunjukkan label ledger apa adanya).
- Kelas `'?'`: **tidak ada** di ledger (0 baris class=`?` di semua
  subsystem; class kosong di Ped = 26 fungsi free-function lain, bukan
  kelompok ini). Jadi tidak ada identifikasi `'?'` yang perlu dilakukan.
- Semua 91 berstatus `reversed`. Fungsi sekelas yang sudah `verified`
  (mis. ctor/HasResponse `CDecision`, `CPopCycle::Display`,
  `CPopulation::Shutdown` dkk.) tidak masuk daftar.
- Sumber badan: `source/game/Peds/{PopCycle,Population,Gangs,PedType,
  PedDebugVisualiser,Decision,DecisionSimple,DecisionMakerTypes,
  DecisionMakerTypesFileLoader}.cpp/.h`. Pola adapter:
  `device-test/native/tests/test_hud_weapons.cpp` (seed statics kedua
  sisi via simbol data, `srand` ulang per sisi, komentar eksplisit di
  sana bahwa Initialise/Load/Shutdown CPedType + ChooseGangPedModel
  dulu dilewati — di sini ChooseGangPedModel naik A dengan seeding
  penuh, sisanya B file), `test_ped_vehicle_audio.cpp` (buffer objek +
  arena), wave14 (fake pool).
- Draft kode: `09-population-decision.cpp` di folder ini — 4 DT_TEST,
  **47 simbol kelas A** (semua A di bawah), belum di-wire ke
  CMake/cases.inc, BELUM TERBUKTI di perangkat. Lolos
  `g++ -fsyntax-only` di host; mangled fungsi terverifikasi ada di
  ledger (47/47), mangled simbol data diturunkan dari label asm source
  / pola Itanium dan **BELUM TERBUKTI** ada sebagai ekspor di kedua
  library — `pairData` mencatat kegagalan bila tidak ada.

## Hitungan

| Kelas | Arti | Jumlah |
|---|---|---|
| A bisa-A/B-langsung | objek/statics ter-seed kedua sisi + fake ped/group/zone/model-info/pool + srand ulang; jalur utama terjangkau | **47** |
| B parsial | butuh fixture tambahan yang bisa dibangun (file/work-buffer/singleton/sektor-global/other-factor) atau hanya subset cabang jujur / hasil dibuang | **36** |
| C tidak-bisa (terisolasi) | spawn/delete ped/objek nyata, CWorld::Add/Remove, Rw render state; early-out saja tak cukup klaim verified | **8** |
| Total | | **91** |

Per kelas: CPopulation 25, CPopCycle 22, CDecisionMakerTypes 13,
CDecisionMakerTypesFileLoader 7, CPedDebugVisualiser 7, CDecision 6,
CPedType 5, CGangs 3, CDecisionSimple 3.

Catatan kejujuran klaim: kelas B subset (early-out/kosong/file-hilang/
hasil-dibuang) TIDAK boleh menaikkan ledger ke `verified` sendirian.
Kelas B ber-fixture lengkap (F-file untuk loader, F-workbuffer untuk
Save/Load, F-pool untuk RemoveDecisionMaker cabang ped) bisa naik A
sesudah fixture terbukti di perangkat.

## Kebutuhan state utama (fixture)

### F-seed — statics kedua sisi (kelas A, sudah di draft .cpp)
- Prinsip test_hud_weapons: simbol data orig dan `rev_` adalah storage
  terpisah; seed identik KEDUA sisi sebelum panggilan, bandingkan
  sesudahnya. Pointer statics (mis. `CPopCycle::m_pCurrZoneInfo`,
  `CModelInfo::ms_modelInfoPtrs[]`, `CPools::ms_pPedPool`) menunjuk
  buffer per-sisi / buffer bersama read-only; pointer mentah antar
  sisi tidak pernah di-memcmp.
- `srand(seed)` persis sebelum panggilan orig dan rev untuk semua
  pengonsumsi `rand()`: CDecision/CDecisionSimple::MakeDecision,
  CDecisionMakerTypes::MakeDecision, PickGangToCreateMembersOf,
  PickARandomGroupOfOtherPeds, PickPedMIToStreamInForCurrentZone,
  UpdateDealerStrengths, ChooseGangPedModel (via
  CCarCtrl::InitSequence), ChooseGangOccupation.
- Layout kunci (TERAMATI header): CDecision 0x3C, CDecisionSimple
  0x34, CDecisionMaker 0x99C, CDecisionMakerTypes 0xF1C0
  (eventIndices+0xC034), CPed intelligence+0x538/CharCreatedBy+0x548/
  pedType+0x720/pos+0x08/m_pMat+0x18, CPedIntelligence type+0x160/
  inGroup+0x164, CPedGroup 0x4A0 (decisionMaker+0x490,
  createdBy+0x498), CZoneInfo 0x11 (gang+0x00, dealer+0x0A,
  zoneType+0x0F, race+0x10), model-info type+0x54/stat+0x58/race+0x6A,
  streaming-info stride 20 status+0x10, ped-pool stride 0x9C8.
- Jebakan loop/crash yang wajib dihindari seed: baris
  `m_nPercTypeGroup` aktif berjumlah 0 → PickGroup loop tak berhingga;
  `m_nNumPedsInGroup`=0 → InitSequence `rand()%0` crash;
  indeks decision/event/slot/grup di luar rentang = unchecked quirk
  (batasi ke rentang valid, kecuali buffer padding untuk quirk yang
  memang mau diuji: sourceType CDecision, size>6 CDecisionSimple).

### F-file — file data di direktori app (16 fungsi B)
Loader membaca lewat CFileMgr dengan SetDir/ChangeDir relatif:
`POPCYCLE.DAT`, `data\decision\PedEvent.txt`,
`data\decision\allowed\<name>.ped/.grp`, `PEDGRP.DAT`, `CARGRP.DAT`,
`DATA\PED.DAT`. Fixture: salin subset file asli dari cache game ke
external-files-dir app test (read-only, jangan ubah cache — aturan
device-test/README), seed `CFileMgr::ms_dirName/ms_rootDirName` kedua
sisi ke direktori itu, jalankan orig lalu rev atas file yang sama
(read-only, aman berurutan), bandingkan statics/objek hasil.
Fixture sintetis kecil lebih baik untuk cabang quirk (baris komentar/
kosong, grup kosong, nama tak dikenal), tapi file wajib lengkap untuk
parser yang crash pada baris null/pendek (PopCycle::Initialise 480
baris, LoadDecisionMaker baris sscanf penuh). GetModelInfo(name) pada
LoadPed/CarGroups juga butuh ms_modelInfoPtrs berisi nama model
(F-modelinfo: fake info dengan nama+hash, atau model-info ter-load
asli — BELUM TERBUKTI mana yang cukup).

### F-workbuffer — CGenericGameStorage (8 fungsi B Save/Load)
Seed kedua sisi: `_ms_WorkBuffer` -> buffer adapter (65001 byte),
`ms_WorkBuffer` {ptr,size}, `ms_WorkBufferPos`, `ms_WorkBufferSize`,
checksum/total-size bila disentuh. Save: bandingkan byte tertulis +
pos akhir. Load: isi buffer identik, bandingkan objek/statics hasil.
`CDecisionMakerTypes::Save/Load` juga butuh
`m_pPedDecisionTypes` -> objek palsu 0xF1C0 per sisi (this tak
dipakai). Nama mangled statics GenericGameStorage BELUM TERBUKTI dari
ledger (bukan fungsi kelompok ini) — konfirmasi dari nm library saat
integrasi.

### F-singleton — m_pPedDecisionTypes (FileLoader/ReStart/Unload)
Seed pointer singleton kedua sisi ke objek palsu 0xF1C0 ter-seed
identik + statics slot; restore sesudah case. Tanpa ini fungsi
mengalokasi singleton sendiri (lazy `new`) dan state antar-case
bocor. Cabang aktif RemoveDecisionMaker tetap butuh F-pool/grup.

### F-pool / F-grup — RemoveDecisionMaker cabang aktif
Fake ped-pool (preseden wave14, sudah dipakai FindDistance di draft)
dengan ped palsu: intelligence+0x538, type+0x160/164, stats+0x728
(default int8+0x32); cabang grup: `CPedGroups::ms_groups[8]` +
`ms_activeGroups[8]` di-seed, `SetGroupDecisionMakerType` callee
berjalan atas grup palsu. Restore pointer pool sesudah case.

### F-otherfactor — OtherPedsFactor + riots (UpdatePercentages,
GetCurrentPercOther_Peds, sebagian FindNewPedType)
Global yang dibaca callee: `CWeather::Rain`,
`CTheScripts::OnAMissionFlag`+`ScriptSpace` (seed flag=0 memotong
jalur player-vehicle), `CDarkel::Status` (FrenzyOnGoing),
`CGameLogic::LaRiotsActiveHere` (FindPlayerCoors -> Players seed +
cheat[0x4D] + gbLARiots), `CCustomBuildingDNPipeline::
m_fDNBalanceParam`, `gfLaRiotsLightMult` (dibandingkan sesudahnya).
Semua seedable, tapi jumlahnya banyak dan sebagian nama simbol data
BELUM TERBUKTI — makanya B, bukan A.

### F-sektor-global / F-ptrlist — debug visualiser + Test*Object
`CWorld::ms_aSectors` (120x120x0x10) + `ms_aRepeatSectors`
(16x16x0x18): nol-kan kedua sisi lalu tanam CPtrList palsu
(head->{item,next}) berisi entity palsu (m_info type, flag, model
index, matrix). Hasil visualiser dibuang (compiled-out), jadi bukti
maksimal = traversal tanpa crash + tidak ada tulis tak terduga;
jangan klaim lebih. TestSafeForRealObject/TestRoomForDummyObject
juga butuh col-model (radius+0x24) dan ProcessColModels/
FindObjectsKindaColliding atas sektor itu.

## Temuan yang memengaruhi desain tes

- `CPopulation::ChooseGangOccupation` hanya 4 byte (tail-call
  ChooseGangPedModel): A/B-nya sama persis dengan fungsi itu, jangan
  dihitung bukti terpisah yang kuat.
- `CDecisionMakerTypes` ctor hanya C2 di ledger (0x3F850C); draft
  mendaftarkan C2 saja. eventIndices sengaja tak disentuh ctor —
  pola seed yang bertahan adalah bagian dari bukti.
- Quirk yang jadi target uji eksplisit: CDecision::Add melewati slot
  task=-1 berprob/bool nonzero; MakeDecision preferred=200 jatuh ke
  random; CDecisionSimple bobot nol -> NaN; AddDecisionMaker slot>0
  menimpa slot aktif dan count tetap naik; MakeDecision(group) tipe
  -2 indeks unchecked (hindari); GetGrpDMName array 1 entri;
  PlayerKilledADealer zone null aman; PickPedMI memutasi
  ms_NextPedToLoadFromGroup (snapshot untuk banding).
- `CPedType::Shutdown` tidak menol-kan ms_apPedTypes (double-free
  quirk): case B subset null saja, jangan panggil dua kali.
- Loader file: file hilang bukan selalu error — LoadDecisionMaker
  (name,type,flag,slot) tetap mendaftarkan maker default;
  LoadPedData quirk pedType=32 menulis satu elemen lewat array bila
  baris acquaintance mendahului nama valid.
- CPedDebugVisualiser mayoritas compiled-out: 6 dari 7 fungsi B
  hasilnya dibuang; satu-satunya yang menyentuh state nyata
  (SetRenderStates) justru C karena Rw/font.

## Klasifikasi per fungsi (91)

| Alamat | Fungsi | Subsystem ledger | Kelas | Alasan / kebutuhan |
|---|---|---|---|---|
| 0x3F850C | `CDecisionMakerTypes::CDecisionMakerTypes()` | Game/Other | A | objek 0xF1C0 pola + statics slot di-seed; eventIndices tak disentuh (pola bertahan), makers ter-konstruksi default; banding objek+statics |
| 0x5566E0 | `CPopulation::FindPedRaceFromName(char*)` | Core/Math | A | murni string 2 char; buffer padding untuk quirk nama 1-char |
| 0x55DD5C | `CPopCycle::Initialise()` | Core/Math | B | file POPCYCLE.DAT via CFileMgr/CFileLoader (F-file); tabel hasil + indeks dibandingkan; baris null -> sscanf crash quirk, file fixture wajib lengkap 480 baris data |
| 0x560780 | `CDecisionMakerTypesFileLoader::LoadDefaultDecisionMaker()` | Core/Math | B | singleton + LoadEventIndices + 15 file decision (F-file+F-singleton); subset file-hilang masih menulis slot default |
| 0x560BA4 | `CDecisionMakerTypes::LoadEventIndices(int*, char const*)` | Core/Math | B | file PedEvent.txt (F-file); indices[96] di-seed pola, id tak ter-bounds di file fixture harus 0..95 |
| 0x561674 | `CPopulation::LoadPedGroups()` | Core/Math | B | file PEDGRP.DAT + CModelInfo::GetModelInfo(name) (F-file+F-modelinfo nama); m_PedGroups/m_nNumPedsInGroup dibandingkan |
| 0x56191C | `CPopulation::LoadCarGroups()` | Core/Math | B | file CARGRP.DAT + GetModelInfo (F-file+F-modelinfo); aturan grup-kosong beda dari ped |
| 0x57B45C | `CDecisionMakerTypes::Save()` | SaveLoad | B | work-buffer (F-workbuffer) + m_pPedDecisionTypes -> objek palsu kedua sisi; banding byte buffer+pos; this tak dipakai |
| 0x57C3AC | `CDecisionMakerTypes::Load()` | SaveLoad | B | F-workbuffer+F-singleton; subset jujur slot>=15 nonaktif; slot aktif memicu reload file+CMissionCleanup (F-file) |
| 0x5802DC | `CGangs::Save()` | SaveLoad | B | F-workbuffer; Gang[10] di-seed, banding 160 byte tertulis |
| 0x580468 | `CGangs::Load()` | SaveLoad | B | F-workbuffer; isi buffer -> Gang[10] dibandingkan (padding ikut) |
| 0x5809E0 | `CPedType::Save()` | SaveLoad | B | F-workbuffer + ms_apPedTypes -> array palsu 32x0x14; 160 mask 4-byte dibandingkan |
| 0x580B20 | `CPedType::Load()` | SaveLoad | B | F-workbuffer + ms_apPedTypes palsu; hasil array dibandingkan |
| 0x594BE0 | `CGangs::ChooseGangPedModel(short)` | Ped | A | seed Gang override+TranslationArray+PedGroups+NumPedsInGroup+CurrentWorldZone+status streaming, srand ulang (InitSequence); count>=1 wajib (rand()%0 crash), gang 0..9 |
| 0x5A5878 | `CPedDebugVisualiser::VisualisePedsNearPlayer()` | Ped | B | TheCamera+0x5C seed kedua sisi + FindPlayerPed (Players seed); hasil dibuang, hanya bukti no-crash/jalur |
| 0x5A5894 | `CPedDebugVisualiser::VisualiseNearbyAttractors(CPed const&) const` | Ped | B | sektor global CWorld::ms_aSectors/ms_aRepeatSectors di-nol-kan+daftar palsu (F-sektor-global), ped pos palsu; efek hanya traversal |
| 0x5A59FC | `CPedDebugVisualiser::VisualiseAttractorsInPtrList(CPtrList&, CPed const&) const` | Ped | B | CPtrList palsu (F-ptrlist)+model-info+Get2dEffect+matrix entity; VisualiseOneAttractor kosong, hasil dibuang |
| 0x5A5B98 | `CPedDebugVisualiser::SetRenderStates()` | Ped | C | RwRenderStateSet+CFont setters: butuh Rw device/font state hidup, efek render tak terbandingkan terisolasi |
| 0x5A5CDC | `CPedDebugVisualiser::VisualiseText(CPed const&) const` | Ped | B | subset jauh>30 dari kamera = early-return jujur; jalur dekat butuh CSprite::CalcScreenCoors (screen globals)+CFont scale+task-manager ptr |
| 0x5A5DD8 | `CPedDebugVisualiser::VisualiseBoundingVolumes(CPed&) const` | Ped | B | fake ped+model-info/col untuk ComputeEntityBoundingBox*; hasil dibuang, hanya no-crash |
| 0x5A5E40 | `CPedDebugVisualiser::VisualiseHitSidesToPlayer(CPed&) const` | Ped | B | FindPlayerPed seed + fake ped/vehicle flag in-vehicle; hasil dibuang |
| 0x5B8524 | `CDecisionMakerTypes::HasResponse(CPed const&, int const*, int) const` | Ped | A | objek ter-seed + fake ped (intelligence+0x538, type+0x160, CharCreatedBy+0x548); count<1, tipe -2/-1/0..19 |
| 0x5B9408 | `CDecision::SetDefault()` | Ped | A | objek 0x3C pola; tasks=-1 probs/bools=0 |
| 0x5B9434 | `CDecision::Set(int*, float (*) [4], int (*) [2], float (*) [6])` | Ped | A | argumen tasks/probs/bools acak+ekstrem; arg ke-4 tak dibaca |
| 0x5B9508 | `CDecision::Add(int, float*, int*)` | Ped | A | slot kosong/penuh/-1-berprob (quirk skip); probs trunc byte wrap |
| 0x5B96FC | `CDecision::From(CDecision const&)` | Ped | A | copy memberwise 0x3C dari sumber pola |
| 0x5B9850 | `CDecision::MakeDecision(int, bool, int, int, int, int, short&, short&) const` | Ped | A | objek hasil Set + srand ulang; sourceType 0..3 (luar itu baca tetangga: buffer padding), preferred/exclude sweep |
| 0x5B9BFC | `CDecisionSimple::Set(int*, unsigned char*, int)` | Ped | A | size -1..6, bobot nol -> NaN; size>6 overflow ke padding (quirk, opsional) |
| 0x5B9C7C | `CDecisionSimple::MakeDecision(int, short&, int&) const` | Ped | A | srand ulang; preferred ditemukan/-1/200-low16 quirk |
| 0x5B9DA8 | `CDecisionSimple::SetDefault()` | Ped | A | tasks 200 semua, probs kumulatif 1.0 |
| 0x5B9E74 | `CDecisionMakerTypes::LoadEventIndices()` | Ped | B | delegasi LoadEventIndices(indices,"PedEvent.txt") (F-file) |
| 0x5B9E88 | `CDecisionMakerTypes::MakeDecision(CPed const&, int, int, bool, int, int, int, int, bool, short&, short&) const` | Ped | A | seperti HasResponse + srand; inGroup memilih type+0x164 |
| 0x5B9F54 | `CDecisionMakerTypes::MakeDecision(CPedGroup const&, int, int, bool, int, int, int, int) const` | Ped | A | fake group 0x4A0 (decisionMaker+0x490, createdBy+0x498) + srand; tipe -1/0..19 (-2 indeks unchecked: hindari) |
| 0x5BA00C | `CDecisionMakerTypes::AddDecisionMaker(CDecisionMaker const&, unsigned char, unsigned char, int)` | Ped | A | statics m_bIsActive/m_types di-seed; slot -1/0..19/overwrite aktif; banding objek+statics+count |
| 0x5BA100 | `CDecisionMakerTypes::RemoveDecisionMaker(int)` | Ped | B | subset nonaktif=no-op + cabang grup (CPedGroups ms_groups/ms_activeGroups seed); cabang ped butuh fake ped-pool+intelligence+stats (F-pool) |
| 0x5BA374 | `CDecisionMakerTypes::CopyDecisionMaker(int, int, unsigned char)` | Ped | A | source -1 (default misi) / 0..19, flag range slot; banding objek+statics |
| 0x5BA460 | `CDecisionMakerTypes::FlushDecisionMakerEventResponse(int, int)` | Ped | A | slot/event terkendali, eventIndices ter-seed 0..40 |
| 0x5BA4A8 | `CDecisionMakerTypes::AddEventResponse(int, int, int, float*, int*)` | Ped | A | tail CDecision::Add pada decision terpilih |
| 0x5BA4D8 | `CDecisionMakerTypesFileLoader::GetPedDMName(int, char*)` | Ped | A | indeks 0..4; banding buf penuh sentinel (strcpy) |
| 0x5BA4F0 | `CDecisionMakerTypesFileLoader::GetGrpDMName(int, char*)` | Ped | A | indeks 0 saja (array 1 entri, unchecked quirk) |
| 0x5BA508 | `CDecisionMakerTypesFileLoader::ReStart()` | Ped | B | singleton (F-singleton) + RemoveDecisionMaker slot 10..19; subset semua nonaktif; aktif -> F-pool/grup |
| 0x5BA6B4 | `CDecisionMakerTypesFileLoader::UnloadDecisionMaker(int)` | Ped | B | singleton + RemoveDecisionMaker; sama seperti ReStart |
| 0x5BA704 | `CDecisionMakerTypesFileLoader::LoadDecisionMaker(char const*, unsigned char, unsigned char, int)` | Ped | B | file decision (F-file)+singleton+AddDecisionMaker; file hilang tetap registrasi maker default (quirk) |
| 0x5BA844 | `CDecisionMakerTypesFileLoader::LoadDecisionMaker(char const*, CDecisionMaker&)` | Ped | B | file data\\decision\\allowed\\<name> (F-file)+singleton eventIndices; subset file-hilang=false; baris pendek = buffer tak terinisialisasi quirk, fixture baris lengkap |
| 0x5BF870 | `CDecision::operator=(CDecision const&)` | Ped | A | copy + return this (offset dibandingkan) |
| 0x5C0294 | `CPedType::Initialise()` | Ped | B | alokasi new[32] + LoadPedData file PED.DAT (F-file); banding isi ms_apPedTypes ternormalisasi, jangan Shutdown sesudahnya di case sama |
| 0x5C02CC | `CPedType::LoadPedData()` | Ped | B | file DATA\\PED.DAT (F-file)+ms_apPedTypes palsu; quirk pedType=32 sebelum nama valid menulis lewat array: fixture mulai nama valid / padding 1 elemen |
| 0x5C076C | `CPedType::Shutdown()` | Ped | B | subset ms_apPedTypes=nullptr (delete[] null, pointer tak di-nol-kan); array nyata butuh alokasi cookie operator new[] sisi yang sama |
| 0x5C9C1C | `CPopCycle::Update()` | Ped | B | CClock day/hours+PlayerInFocus+FindPlayerCentreOfWorld (Players seed)+CTheZones::GetZoneInfo (F-zones)+UpdatePercentages dst; subset y>=950 zone basi |
| 0x5C9E60 | `CPopCycle::UpdatePercentages()` | Ped | B | zone palsu+tabel+indeks, tapi OtherPedsFactor+riots: CWeather::Rain, OnAMissionFlag/ScriptSpace, FindPlayerPed+vehicle, CDarkel::Status, LaRiots (player coors+cheat+gbLARiots), DNBalance, gfLaRiotsLightMult (F-otherfactor) |
| 0x5CA2F4 | `CPopCycle::UpdateDealerStrengths()` | Ped | A | bGangWarsActive+CTimer ms/prev+ZoneInfoArray/Total seed+srand; banding array zone |
| 0x5CA40C | `CPopCycle::UpdateAreaDodgyness()` | Ped | A | zone palsu via m_pCurrZoneInfo per-sisi; banding m_fCurrentZoneDodgyness |
| 0x5CA4D8 | `CPopCycle::UpdateIsGangArea()` | Ped | A | zone palsu; banding m_bCurrentZoneIsGangArea |
| 0x5CA528 | `CPopCycle::PickGangToCreateMembersOf()` | Game/Other | A | cheat[0x33]+zone+ms_nNumGang+m_NumGangs_Peds seed+srand |
| 0x5CA75C | `CPopCycle::FindNewPedType(ePedType*, int*, bool, bool)` | Ped | B | banyak state: bInPoliceStation, counter populasi, streaming info, model-info, ChoosePolice/Gang/Civilian callee (loaded peds); subset zone null=false / best<=0 |
| 0x5CAC04 | `CPopCycle::GetCurrentPercDealers()` | Ped | A | tabel+indeks ter-seed |
| 0x5CAC48 | `CPopCycle::GetCurrentPercGangs()` | Ped | A | tabel+indeks ter-seed |
| 0x5CAC8C | `CPopCycle::GetCurrentPercCops()` | Ped | A | tabel+indeks ter-seed |
| 0x5CACD0 | `CPopCycle::GetCurrentPercOther_Cars()` | Ped | A | tabel+indeks ter-seed |
| 0x5CAD14 | `CPopCycle::GetCurrentPercOther_Peds()` | Ped | B | OtherPedsFactor (F-otherfactor: rain/mission/frenzy/player-vehicle) x tabel |
| 0x5CADF0 | `CPopCycle::GetCurrentMaxNumPeds()` | Ped | A | tabel+indeks ter-seed |
| 0x5CAE34 | `CPopCycle::GetCurrentMaxNumCars()` | Ped | A | tabel+indeks ter-seed |
| 0x5CAE78 | `CPopCycle::PickPedMIToStreamInForCurrentZone()` | Ped | A | perc baris aktif jumlah>0 (loop PickGroup), translation/grup/loaded/next/status/race model-info ter-seed+srand; banding return+NextPedToLoad |
| 0x5CB0B4 | `CPopCycle::IsPedAppropriateForCurrentZone(int)` | Game/Other | A | race model-info+perc+translation+grup ter-seed |
| 0x5CB1C8 | `CPopCycle::IsPedInGroup(int, int)` | Game/Other | A | translation+grup ter-seed, groupIdx 0..17 |
| 0x5CB2C0 | `CPopCycle::GetCurrentPercTypeGroup(int)` | Ped | A | tabel type-group+indeks, group 0..17 |
| 0x5CB30C | `CPopCycle::PickARandomGroupOfOtherPeds()` | Ped | A | perc baris aktif jumlah>0 + zone palsu + srand |
| 0x5CB3DC | `CPopCycle::PlayerKilledADealer()` | Ped | A | zone palsu termasuk null; dealerStrength decrement/saturasi 0 |
| 0x5CB400 | `CPopCycle::PedIsAcceptableInCurrentZone(int)` | Ped | A | cheat array+race model-info+zone (termasuk null) |
| 0x5CB4A4 | `CPopulation::Initialise()` | Ped | B | reset statics (subset A) + LoadPedGroups/LoadCarGroups file (F-file) |
| 0x5CD64C | `CPopulation::ConvertToDummyObject(CObject*)` | Ped | C | FindObjectsKindaColliding+CWorld::Remove/Add+delete object+dummy UpdateFromObject; hanya early-return num!=0 yang terisolasi |
| 0x5CD784 | `CPopulation::ManageDummy(CDummy*, CVector const&)` | AI/Population | B | early-out area/flag/jarak jujur dengan dummy palsu+currArea seed; jalur convert = C |
| 0x5CD844 | `CPopulation::ConvertToRealObject(CDummyObject*)` | Ped | C | CreateObject+CWorld::Add/Remove+ResolveReferences+glass/buoy physics |
| 0x5CDCA0 | `CPopulation::ManageAllPopulation()` | Ped | C | pool objek/dummy nyata+ManageObject/Dummy+player hold-task; pool kosong saja tak cukup |
| 0x5CE0F8 | `CPopulation::TestSafeForRealObject(CDummyObject*)` | Ped | B | F-sektor-global repeat-sector + col-model/matrix entity palsu; subset sektor kosong=true; tabrakan butuh ProcessColModels fixture |
| 0x5CE384 | `CPopulation::TestRoomForDummyObject(CObject*)` | Ped | B | dummy palsu (related dummy+0x1E8, col radius model-info) + FindObjectsKindaColliding sektor fixture |
| 0x5CE410 | `CPopulation::ChooseCivilianCoupleOccupations(int&, int&)` | Ped | B | WeatherRegion seed+srand, tapi ChooseCivilianOccupation callee butuh loaded-peds/model-info/popcycle; subset husband<0 (wife basi quirk) |
| 0x5CE534 | `CPopulation::PlaceGangMembers(ePedType, int, CVector const&)` | Ped | C | CPedGroupPlacer::PlaceGroup spawn grup ped nyata |
| 0x5CEA28 | `CPopulation::IsSunbather(int)` | AI/Population | A | model-info palsu pedStatType+0x58 |
| 0x5CEA54 | `CPopulation::FindDistanceToNearestPedOfType(ePedType, CVector)` | AI/Population | A | fake ped-pool (preseden wave14) stride 0x9C8, type+0x720, pos+0x08/m_pMat null; restore ms_pPedPool |
| 0x5CEB40 | `CPopulation::AddPed(ePedType, unsigned int, CVector const&, bool)` | Ped | C | spawn CCopPed/CEmergencyPed/CCivilianPed+CWorld::Add+weapon/task/event; tipe 21 deref null quirk |
| 0x5CF0C0 | `CPopulation::AddDeadPedInFrontOfCar(CVector const&, CVehicle*)` | Ped | C | kamera/ground/model ter-load+AddPed+die-task+collision kendaraan |
| 0x5CF4BC | `CPopulation::PedMICanBeCreatedAtAttractor(int)` | AI/Population | A | model-info defaultPedType+0x54 |
| 0x5CF688 | `CPopulation::PedMICanBeCreatedInInterior(int)` | AI/Population | A | model-info defaultPedType+0x54 |
| 0x5CF8E0 | `CPopulation::IsMale(int)` | AI/Population | A | model-info defaultPedType+0x54 |
| 0x5CF8FC | `CPopulation::IsFemale(int)` | AI/Population | A | model-info defaultPedType+0x54 |
| 0x5D0088 | `CPopulation::ChooseGangOccupation(int)` | Ped | A | tail-call ChooseGangPedModel (seed sama, 4 byte) |
| 0x5D008C | `CPopulation::AddPedInCar(CVehicle*, bool, int, int, bool, bool)` | Ped | C | AddPed spawn+SetPedInCarDirect+streaming/model ter-load+door compute |
| 0x5D0754 | `CPopulation::CanSolicitPlayerInCar(int)` | AI/Population | A | model-info defaultPedType+0x54 ==22 |
| 0x5D0770 | `CPopulation::CanJeerAtStripper(int)` | AI/Population | A | model-info defaultPedType+0x54 ==4 |
| 0x5D11E8 | `CPopulation::PickRiotRoadBlockCar()` | Ped | B | m_LoadedGangCars/m_AppropriateLoadedCars (CLoadedCarGroup PickRandomCar+status streaming)+vehicleClass model-info+GetDefaultCopCarModel globals+srand |
