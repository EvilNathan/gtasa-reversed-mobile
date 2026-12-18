# Grup 08 CORE/MATH — CWanted/CGame/CFire/CStreaming/CPopulation/CPlaceName/CPlaceable/CPopCycle

Status: DRAFT proposal adapter A/B. Belum di-build, belum dijalankan di
perangkat, tidak ada klaim verified. Label: TERAMATI = dibaca dari
ledger/source/adapter yang ada; INFERENSI/BELUM TERBUKTI ditandai.

## Hitungan (awal, TERAMATI dari ledger/functions-arm64.csv)

- `subsystem='Core/Math'`: 1.364 baris = 634 `verified` + 730 `reversed`.
- Kelompok ini (`status!='verified'`, 8 class): **73 baris**, persis
  CWanted 31, CGame 22, CFire 8, CStreaming 5, CPopulation 3,
  CPlaceName 2, CPlaceable 1, CPopCycle 1. Semua status `reversed`.
- CFire 8 baris = 6 fungsi unik + alias C1/C2 dan D1/D2 (alamat sama).
- Catatan subsystem (TERAMATI): `CWanted::SetWantedLevel` dan
  `NumOfHelisRequired` ada di `AI/Population`, bukan grup ini;
  mayoritas CStreaming ada di `World/Streaming` (hanya
  Init/Init2/LoadCdDirectory×2/ReadIniFile yang `Core/Math`);
  CPlaceable D1/D2 sudah verified, yang tersisa hanya D0 (deleting).

## Klasifikasi ringkas

| Class | Langsung | Parsial | Tidak-bisa | Total |
|---|---:|---:|---:|---:|
| CWanted | 26 | 5 | 0 | 31 |
| CGame | 4 | 3 | 15 | 22 |
| CFire | 6 | 2 | 0 | 8 |
| CStreaming | 0 | 5 | 0 | 5 |
| CPopulation | 1 | 2 | 0 | 3 |
| CPlaceName | 0 | 2 | 0 | 2 |
| CPlaceable | 0 | 1 | 0 | 1 |
| CPopCycle | 0 | 1 | 0 | 1 |
| **Total** | **37** | **21** | **15** | **73** |

Definisi:
- **Bisa-A/B-langsung**: pola adapter yang sudah ada (instance buffer
  ABI + seed global kedua sisi + snapshot) cukup untuk jalur utama +
  edge, tanpa state game hidup/file/RW/audio.
- **Parsial**: hanya subset aman yang bisa dipanggil (state kosong,
  gate cheat, file sintetis, zona null, pool kosong); jalur utama
  butuh file game/pool/player/RW hidup atau efeknya tak teramati.
  Adapter parsial yang lulus tetap menaikkan simbol ke `verified`
  menurut framework — risiko false-confidence dicatat per fungsi.
- **Tidak-bisa**: jangan panggil di harness (init/shutdown/process
  keseluruhan game, destruktif/ireversibel, RW/script/audio/file).

Draft kode: `g08-cwanted-draft.cpp` di folder ini (kasus langsung +
parsial ReportCrimeNow/UpdateCrimesQ/RegisterCrime_Immediately).
Belum terdaftar di cases.inc/CMake, belum dikompilasi.

## Pola adapter yang dipakai (TERAMATI dari framework + adapter lama)

1. `dt::Ctx::pair(mangled, o, r)`; simbol rev = `rev_<mangled>`.
   Externals yang di-asm-label di source rev (CTimer, CCheat, CStats,
   CWorld::Players, FindPlayer*, pool, …) terikat ke salinan `rev_`,
   jadi **setiap global yang dibaca/ditulis harus di-seed di kedua
   sisi** (pelajaran r8 di test_platform_world.cpp). Seed ulang
   sebelum tiap operasi agar divergensi tidak menular.
2. Instance class = buffer ABI lokal ukuran VALIDATE_SIZE
   (CWanted 0x3A0, CFire 0x38, CPlaceName 0x10, CPlaceable 0x20),
   pre-fill pola sentinel, bandingkan byte-per-byte sesudahnya —
   menangkap field yang sengaja tidak disentuh (quirk pad/chase-time
   CWanted, pad CFire 0x01/0x2A..0x2F).
3. Pointer di dalam buffer: pakai fake object **bersama** (alamat sama
   di kedua buffer) bila fungsi tidak memutasi object itu (cop di
   pursuit list), supaya perbandingan mentah sah. Bila pointer harus
   menunjuk object per-sisi (player vehicle di pool per-sisi,
   `Players[0].m_Wanted` → buffer wanted per-sisi), bandingkan
   ternormalisasi (indeks/offset), jangan alamat mentah.
4. Konsumen `rand()` libc bersama (scanner, ProcessFire):
   `srand(seed)` sebelum tiap sisi (pola test_hud_core2).
5. Mangled static dibangun dengan helper `statMangled(cls, member)`
   (pola test_platform_world) — jangan hitung panjang manual.
   Contoh jebakan TERAMATI: test_platform_world memakai
   `_ZN8CFileMgr9ms_dirNameE` (salah, harus `10ms_dirName`) di
   `gpairOpt`, sehingga seeding-nya diam-diam absen.

Global bersama yang harus di-seed untuk grup ini (per sisi):
`CTimer::m_snTimeInMilliseconds` (+`ms_fTimeStep` untuk CFire),
`CCheat::m_aCheatsActive` (indeks 0x49 = never-wanted),
`CDarkel::Status`, `CWeather::WeatherRegion` (u16),
`CGame::currArea`, `CGangWars::State/State2`,
`CWorld::Players` (stride 0x1D8, pPed +0x00, m_Wanted +0x08) +
`PlayerInFocus`, `CPools::ms_pPedPool/ms_pVehiclePool`,
array CStats (StatTypesFloat 82×4, StatTypesInt 223×4,
StatReactionValue 59×4, StatMessage, TotalNumStatMessages,
bShowUpdateStats=0 — salin tabel glob test_hud_core2, jangan
mengarang ukuran baru), statik CWanted (MaximumWantedLevel,
nMaximumWantedLevel, bUseNewsHeliInAdditionToPolice).

Fake ped/cop yang cukup (offset TERAMATI): posisi +0x08 (mat ptr
+0x18 = null), m_nPedState +0x54C (IsAlive: `(state & ~1) != 54`),
bInVehicle byte +0x585 bit0, m_pMyVehicle +0x708, ped-type
WorkOutPolicePresence +0x720 (==6), intelligence +0x538 dan
player-data +0x540 (jalur forbidden-territories).

## CWanted (31) — source/game/Core/Wanted.cpp, instance 0x3A0

Layout: level int +0x00, parole +0x04, timer +0x08/+0x0C/+0x10,
multiplier +0x14, cops/max/maxCars/beating +0x18..0x1B, roadblock
+0x1C, bitfield +0x1E (backoff×3, swat/fbi/army), chase +0x20/+0x24,
m_bTimeCounting +0x28, m_WantedLevel +0x2C, beforeParole +0x30,
CrimesBeingQd[16] +0x38 (stride 0x28), m_pCopsInPursuit[10] +0x2B8,
scanner audio entity +0x308..0x398, m_bStoredPoliceBackOff +0x398.

### Langsung (26)

| Fungsi | Alasan / seeding |
|---|---|
| Initialise, Reset | Buffer pola; quirk: backoff bit0/1 awet (`&=0xC0`), chase-time + scanner tidak disentuh. Reset = badan identik. |
| ClearQdCrimes | Hanya CrimeType tiap slot yang nol; sisa slot awet. |
| InitialiseStaticVariables | 3 statik pola → 6/9200/false. Quirk: 9200 vs tabel maks 6900. |
| ResetPolicePursuit | Badan kosong; buffer+global tak berubah. |
| AreMiamiVice/Swat/Fbi/ArmyRequired | Sweep m_WantedLevel −1..7 × bit flag. Quirk: Swat/Fbi/Army kesamaan eksak level (4/5/6), MiamiVice `>2`. |
| UpdateWantedLevel | Sweep m_nWantedLevel ambang 50/180/550/1200/2400/4600, negatif, >nMaximum (clamp), backoff on/off; seed TimeMs+stats (stat 131 delta bertanda, 132 saat 1→clean). |
| CheatWantedLevel | Level −2..8 × cheat 0x49 on/off; menaikkan Maximum dulu bila perlu. Memanggil SetWantedLevel (reversed, grup lain) — efeknya teramati penuh di buffer+stats. |
| SetMaximumWantedLevel | Statik; −1/0..6/7/INT_MAX; di luar 0..6 tidak menulis. |
| SetWantedLevelNoDrop | Kombinasi m_WantedLevel vs beforeParole vs arg, cheat on/off. |
| ClearWantedLevelAndGoOnParole | Seed Players[0].m_Wanted per sisi; uji quirk `this != player wanted` (nilai parole dibaca dari player, bukan this); stat 132 += level lama; UpdateWantedLevel TIDAK dipanggil. |
| RegisterCrime | Wrapper AddCrimeToQ(alreadyReported=false); seed TimeMs. |
| AddCrimeToQ | Antrean: slot kosong, duplikat reported (return true), duplikat belum (alreadyReported arg true/false), penuh 16 (crime dibuang, return false). CrimeID u64. |
| WorkOutPolicePresence | Pool palsu per sisi: ped stride 0x9C8 (flag bebas <0, type +0x720, alive, jarak < radius), vehicle stride 0xC68 (flag +0x568 bit0 / model 497, kecualikan player vehicle, byte +0x5A &0xF0==0x20). `this` tak dipakai. Radius 0/negatif/NaN. |
| CanCopJoinPursuit (const) | Backoff, max=0, daftar penuh/kosong; bekerja di salinan daftar. |
| CanCopJoinPursuit (statik) | maxCops 0..10, numCops konsisten; displace sampai muat / gagal bila tak ada yang bisa digeser. |
| ComputePursuitCopToDisplace | Cop mati pertama menang; else hidup terjauh dari player yang mengalahkan max(1, jarak cop masuk); cop masuk null; semua dekat → null. Seed player ped per sisi (posisi sama). |
| RemovePursuitCop (statik) | Match pertama saja, numCops u8 wrap (uji numCops=0 match → 255), tak ketemu = no-op. |
| RemovePursuitCop (member) | Wrapper statik di daftar instance. |
| IsInPursuit | Quirk: cop null cocok dengan slot null. |
| IsClosestCop | num 0..10 saja; ties, ped null/tak di daftar, daftar kosong. **JANGAN num>10**: overflow array stack asli juga (TERAMATI di source) — crash/hang, bukan domain uji. |
| SetPursuitCop | Count konsisten dengan isi daftar; duplikat tak dicek; return true walau tak ada slot bebas (quirk). Terjaga CanCopJoinPursuit sehingga loop displace berhenti. |
| UpdateEachFrame | Statik; seed player wanted (backoff/level 0..7); hanya menyetel bUseNewsHeli=true, tak pernah membersihkan (quirk). |

### Parsial (5)

| Fungsi | Subset aman | Yang tak ter-cover / risiko |
|---|---|---|
| ReportCrimeNow | Cheat-gate on (return awal); gain tanpa naik level; naik level dengan zona di-seed kosong sehingga scanner AddAudioEvent return di zona null (srand ulang per sisi). Seed Darkel/gangwar/multiplier negatif/parole-floor. | Dialog scanner sungguhan (zona ada → slot/playback audio, statik scanner, task swim/jetpack player) tak ter-cover. Crime type di luar 2..22 tak menambah level tapi tetap UpdateWantedLevel+parole-floor. |
| RegisterCrime_Immediately | Sama seperti ReportCrimeNow + jalur duplikat-reported (tak lapor). | Idem scanner. |
| UpdateCrimesQ | Antrean dengan TimeOfQing lampau/depan terhadap TimeMs seed; >500ms lapor, >10000ms hapus; zona kosong untuk scanner. | Idem scanner; urutan lapor per slot. |
| Update | Frame tanpa penurunan (timer belum lewat), chase-time level ≥5, parole kedaluwarsa, kompaksi daftar pursuit, backoff berubah. Penurunan level hanya dengan player z>950 (forbidden-territories early-return) atau pool kosong. | Jalur penurunan penuh: FindPlayerVehicle law-enforcement/+0x738 3/4, WeatherRegion/currArea, WorkOutPolicePresence, SetPlayerWantedLevelForForbiddenTerritories (intelligence/task swim/stat 181/polygon Las Venturas, bisa SetWantedLevel(4) rekursif). Stat 51/52 saat chase berhenti. |
| RemoveExcessPursuitCops | Cop mati/jauh atau ada slot null sehingga count turun. | **Risiko hang**: count>max, semua cop hidup dekat player (jarak²≤1) dan tak ada slot null → Compute mengembalikan null, Remove(null) tak menemukan slot, loop tak berhenti di kedua sisi (timeout fork). Jangan seed keadaan itu. |

## CGame (22) — source/game/Core/Game.cpp, semua statik

### Langsung (4)
- `CanSeeOutSideFromCurrArea` / `CanSeeWaterFromCurrArea`: seed
  currArea −1..8 kedua sisi (AREA_MAIN_MAP=0, strip club untuk water).
- `ReloadIPLs`, `GenerateTempPedAtStartOfNetworkGame`: badan kosong
  (ret tunggal); panggil + cek global tak berubah.

### Parsial (3)
- `TidyUpMemory(bool,bool)`: arg tak dibaca. Pool building/dummy
  kosong (count 0) + timer di-seed (pola fake timerFunction
  test_core_util; bila timer tak jalan Suspend/Resume early-return).
  Jalur entity hidup → TidyUpModelInfo2 (RW/model-info) tak ter-cover.
- `ProcessTidyUpMemory`: pool semua-bebas (flag −1, count kecil;
  scan 1000 wrap) + hierarchy anim nol (m_pSequences null →
  MoveMemory false). Indeks file-lokal (anim/building/dummy) tak
  ter-resolve di orig → hanya efek pool + tak-crash yang teramati;
  panggil berurutan dalam satu case agar urutan indeks sama.
- `DrasticTidyUpMemory(bool)`: arg tak dibaca; bInside file-lokal.
  Hanya dengan requested-list kosong ter-seed sentinel
  (ms_pStart/EndRequestedList), channel idle, numModelsRequested 0 —
  LoadAllRequestedModels tetap FlushChannels +
  TextureDatabaseRuntime_UpdateStreaming. Risiko: state streaming
  sisa dari case lain dalam child yang sama; isolasi per-case fork
  membantu, tapi urutan dalam case harus seed ulang penuh.

### Tidak-bisa (15)
InitialiseOnceBeforeRW (memory/settings/file/CD-stream thread/pad),
InitialiseRenderWare, ShutdownRenderWare (scene RW, texDb unload),
InitialiseEssentialsAfterRW, InitialiseCoreDataAfterRW (file handling/
pedstats/audio; quirk return terbalik), Init1/Init2/Init3,
Initialise (LoadLevel dat + script + camera), Shutdown (≈60 shutdown
subsistem + hapus player ped via vtable), FinalShutdown,
ReInitGameObjectVariables (≈50 init + test script),
ShutDownForRestart, InitialiseWhenRestarting (GenericLoad savegame,
message screen, audio restart), Process (satu frame game penuh:
pad/touch/streaming/script/population/world/camera/FX).
Alasan bersama: butuh RW/file game/script/audio hidup, destruktif
atau ireversibel, pointer global tak bisa di-seed identik secara
bermakna; memanggilnya di harness = crash atau merusak state child.

## CFire (8 baris) — source/game/Core/Fire.cpp, instance 0x38

Layout: flags +0x00 (active bit0, script bit1, noise bit2,
extinguishing bit3, first-gen bit4, pad bit5-7 awet), pad +0x01,
ScriptReferenceIndex +0x02, lokasi +0x04, entityOnFire +0x10,
entityStarted +0x18, timeToBurn +0x20, strength +0x24,
generations i8 +0x28, removalDist +0x29, pad +0x2A..0x2F, fx +0x30.
Simbol rev dari asm-label free function (Fire.h) — mangled persis.

### Langsung (6 baris)
- C1, C2, Initialise: badan identik; flags=(lama&0xE0)|0x14,
  scriptRef=1, lokasi 0, entity null, strength 1, generations 100,
  removal 60, fx null; pad byte awet (buffer pola membuktikan).
- D1, D2: kosong; buffer tak berubah.
- Extinguish: inactive = no-op total; active tanpa entity;
  entity tipe lain (byte +0x5A &7 ∉{2,3}); vehicle (2) / ped (3)
  dengan back-pointer +0x5F8/+0x900 dibersihkan; CleanUpOldReference
  dengan pReferences entity (+0x38) null, dan varian node referensi
  per sisi (ppReferenceAddress=&fire+0x10; bandingkan ternormalisasi,
  seed CReferences::pEmptyList). Mask flags 0xE6|0x10.
  Syarat: fx null. Fx non-null → FxSystem_c::Kill→Stop→ResetPrims
  di fake fx BELUM TERBUKTI aman; jangan jadikan syarat lulus.

### Parsial (2)
- CreateFxSysForStrength: hanya dengan BP list g_fxMan kosong
  ter-seed (m_fxSystemBPList head null kedua sisi) → FindBP null →
  m_fxSysPtr=null untuk semua strength. Pemilihan nama
  fire/fire_med/fire_large (ambang >1/>2, NaN→fire) tak teramati;
  KillFx awal hanya fx null. Membuat fx sungguhan butuh BP+RW.
- ProcessFire: subset aman — entity null atau script-vehicle/ped
  back-pointer mismatch (extinguish awal), player di kendaraan
  (lewati ignite player), pool vehicle/object kosong ter-seed,
  generations=0 (lewati creeping+merge), srand dipilih agar gerbang
  rand (1/32, 1/4) tak membuka jalur pool, TheCamera jauh +
  removalDist kecil (tanpa point-light), strength growth quirk
  (TimeStep seed; pertumbuhan dibuang kecuali bagian bulat berubah),
  burn-down strength>1 (recreate fx → null di BP kosong) dan
  extinguish strength≤1 saat kedaluwarsa.
  Tak ter-cover: damage vehicle/ped/object, ignite player, spread,
  creeping, merge dua api, point-light, FxSetOffsetPos/SetConstTime.
  Risiko: urutan konsumsi rand() berbeda bila cabang berbeda →
  divergensi semu; FindPlayerPed null di jalur ignite = crash
  (seed player selalu); pool ptr null = crash (seed pool kosong);
  gFireManager kedua sisi harus di-seed (merge/creeping membaca 60 api).

## CStreaming (5) — source/game/Core/Streaming.cpp

Konteks TERAMATI: adapter lama test_platform_world sudah mencoba
Init dalam streaming_statics_7 dengan seeding state-kosong lengkap
(info array, files nol, modelInfoPtrs nol 20000, TXD pool palsu
5000, accelerator m_bHasRun=1, StreamedScripts nol) dan masih
crash — diag r13 belum menemukan akar (BELUM TERBUKTI sisi mana).
Jangan ulangi pola yang sama tanpa diag per-tahap.

- `Init` (4 byte, tail-branch ke Init2) — **parsial**: hanya
  state-kosong seperti di atas, sekali per child (alokasi
  CDirectory/CLink 1498/buffer streaming, timpa pointer global;
  tak idempoten). Bandingkan info array (26316×0x14 — adapter lama
  hanya 1024 entri pertama; perbesar atau akui parsial), channel,
  sentinel ternormalisasi offset, isInitialised, bufferSize,
  memoryAvailable/desiredNumVehicles (cabang IsLowSpecDevice —
  hasil bisa beda antar perangkat, tapi sama untuk orig/rev di
  perangkat yang sama). Accelerator Begin/End dengan m_bHasRun=1
  menghindari file MODELS\MINFO.BIN.
- `Init2` — **parsial**: badan sama; case terpisah (fork sendiri),
  jangan panggil sesudah Init dalam child yang sama.
- `LoadCdDirectory()` — **parsial**: ms_files semua nama kosong →
  imageOffsets[0]=0, [1..5]=0xFFFFFFFF, lastImageRead=0,
  imageSize>>=11; seed flag loading-screen nol. Jalur file
  terdaftar = LoadCdDirectory(name,i) per file (IO).
- `LoadCdDirectory(name, image)` — **parsial bersyarat**: nama
  tak-ada → OpenFile gagal → return (seed ms_dirName kosong dengan
  mangled benar `10ms_dirName`, fileDataArea). Parse direktori .img
  sungguhan butuh file sintetis format CDirectory + store
  model/txd/col/ipl/anim/script ter-seed; count dari file mengendalikan
  malloc+loop (file rusak = OOB). Jangan pakai file game asli.
- `ReadIniFile` — **parsial bersyarat file sintetis**: stream.ini
  harus ada di jalur CFileMgr; bila tak ada, LoadLine(0) →
  ReadLine handle null BELUM TERBUKTI aman (kemungkinan crash).
  Dengan file sintetis: seed ms_memoryAvailable/desiredNumVehicles/
  bDontBuildPaths + global PostEffects; strtok mengubah buffer
  LoadLine (ms_line per sisi). Urutan memory vs devkit_memory quirk.

## CPopulation (3) — source/game/Peds/Population.cpp

- `FindPedRaceFromName(char*)` — **langsung**: murni. Sweep dua
  karakter pertama (B/W/I/O/H, lowercase, digit, simbol): quirk
  karakter pertama di B..W tapi tak cocok → karakter kedua tak
  dicek; nama 1 karakter membaca name[1] (sediakan buffer ≥2 byte,
  jangan string literal 1 char di ujung halaman). Input tak diubah.
- `LoadPedGroups` / `LoadCarGroups` — **parsial bersyarat file
  sintetis**: PEDGRP.DAT/CARGRP.DAT di DATA\ via ChangeDir
  (memutasi ms_dirName kedua sisi — seed + bandingkan), nama model
  di-resolve CModelInfo::GetModelInfo (seed modelInfoPtrs/nama;
  nama tak dikenal dilewati), grup diisi 2000, count i16.
  Perbedaan quirk: ped mengisi grup yang dicoba walau 0 model,
  car melewati grup <1 model. Risiko: jumlah grup tanpa batas
  (file panjang = overflow m_PedGroups/m_CarGroups), scan baris
  tanpa batas mencari \n, token >255 char overflow name[256],
  file tak ada → ReadLine(0) BELUM TERBUKTI aman. Batasi file
  sintetis kecil; jangan file game asli.

## CPlaceName (2) — source/game/Core/PlaceName.cpp, instance 0x10

Sudah pernah dikecualikan di test_hud_core2 (deref ped/zona tanpa
cek) — klasifikasi parsial dengan seeding penuh:
- `GetForMap(x,y)` — **parsial**: seed Players ped palsu (atau null:
  z=0) + zona navigasi ter-seed menutupi titik (FindSmallestZone
  verified) karena zona null → GetTranslatedName(null) →
  CText::Get((char*)0x8) crash. Bandingkan isi string hasil
  (TheText kosong ter-seed kedua sisi), bukan pointer. Quirk z dari
  player (outside-world) dipertahankan, hanya x/y ditimpa.
  Label zona 8 byte tanpa NUL membuat CText::Get membaca lanjut —
  hindari.
- `Process` — **parsial**: ped wajib ada (tanpa cek null — crash
  bila kosong, jangan uji itu). Jalur: zona sama (Timer-- saturasi
  0), zona beda label sama, zona beda currArea≠0 (keep), ganti zona
  (Timer=250), zona null (pNavZone=null, Timer ditimpa 250 — quirk).
  Seed CHud m_ZoneState/m_pZoneName + currArea; SetZoneName gate
  `(m_ZoneState|currArea)!=0` bisa menelan penulisan — seed 0 agar
  teramati, plus satu varian gate tertutup.

## CPlaceable (1) — D0 deleting destructor

**Parsial.** D1/D2 sudah verified (test_models_misc
placeable_matrix_pool: InitMatrixArray kedua sisi, Allocate/Set/
RemoveMatrix, dtor dengan/tanpa matrix). D0 = badan D1 + operator
delete(this): alokasi buffer 0x20 per sisi dengan malloc adapter,
C2 + AllocateMatrix/SetMatrix (setup verified, tak diklaim),
panggil D0, bandingkan efek samping yang masih teramati:
numMatrices/gMatrixList free-list (GetNumFree) dan tak-crash saat
free. Transform hasil fold ke m_transform tak bisa dibaca sesudah
free (UAF — jangan baca). Risiko: operator delete orig/rev harus
sama-sama free() libc yang sama dengan malloc adapter (INFERENSI
dari pola harness; bila allocator game berbeda, crash/korupsi).
Varian m_pMat null (tanpa matrix) juga.

## CPopCycle (1) — Initialise, source/game/Peds/PopCycle.cpp

**Parsial bersyarat file sintetis** POPCYCLE.DAT: tepat
20 zona × 2 minggu × 12 waktu = 480 baris data (baris `/`/kosong
dilewati), 24 int per baris. Bandingkan 7 tabel statik
(6×480 byte + m_nPercTypeGroup 8640 byte) + indeks waktu/zona
(0/0/null/−1; quirk m_pCurrZone tak di-reset). Normalisasi grup
ke 100, sisa ke entri terbesar (seri: terakhir menang), sum=0 →
entri 17 = 100. Risiko: file kurang baris → sscanf(null) crash
(TERAMATI quirk); nilai >255 terpotong u8; SetDir memutasi
ms_dirName. Jangan file game asli; file sintetis di jalur CFileMgr
sama seperti LoadPedGroups.

## Risiko utama (ringkas)

1. **Hang**: RemoveExcessPursuitCops keadaan mustahil-geser;
   IsClosestCop num>10 (overflow stack); ProcessFire/Update bila
   cabang rand/player menyimpang. Fork-per-case + timeout mencatat,
   tapi case yang hang kehilangan semua simbol yang diklaimnya —
   pisahkan simbol berisiko ke case sendiri (pola slice lama).
2. **Crash state kosong**: pool/player/zona/file null yang tak dicek
   asli (ProcessFire, CPlaceName::Process, GetForMap zona null,
   ReadIniFile/Load*Groups file tak ada, CStreaming::Init yang
   sudah terbukti crash di adapter lama).
3. **Divergensi semu**: global tak ter-seed di satu sisi (rev
   externals terikat rev_), urutan rand(), pointer mentah per-sisi,
   file-lokal tak ter-resolve (indeks tidy-up, bInside), mangled
   salah panjang di gpairOpt yang gagal diam-diam.
4. **False-confidence parsial**: 21 fungsi parsial bisa naik
   verified hanya dari jalur kosong/gate/file sintetis — terutama
   CStreaming Init/Init2, LoadCdDirectory, ReadIniFile, grup
   populasi, PopCycle, ProcessFire, ReportCrimeNow (scanner).
   Catat subset-nya di RESULTS/ledger notes saat integrasi.
5. **Efek samping nyata**: file sintetis harus di direktori app
   sendiri (jangan /sdcard/GTASA, jangan file game asli);
   ChangeDir/SetDir memutasi ms_dirName; Init streaming mengalokasi
   dan menimpa pointer global (sekali per child); D0 membebaskan
   memori adapter.
6. **Quirk yang harus dipertahankan, bukan diperbaiki**: kesamaan
   eksak AreSwat/Fbi/Army, IsInPursuit null, SetPursuitCop return
   true tanpa slot, UpdateEachFrame tak pernah clear, parole dibaca
   dari player bukan this, nMaximum 9200 vs tabel 6900, pad byte
   CFire/CWanted awet, growth strength CFire dibuang, Timer=250
   zona null CPlaceName, m_pCurrZone tak di-reset PopCycle,
   grup ped kosong tetap diisi vs car dilewati.

## Urutan integrasi yang disarankan

1. Draft g08 (37 langsung minus WorkOut/SetPursuit yang butuh pool/
   player — sudah termasuk di draft; periksa saat build).
2. Parsial CWanted (ReportCrimeNow dkk + Update + RemoveExcess
   terpisah), CFire ProcessFire/CreateFx, CPlaceName, CPlaceable D0.
3. File sintetis (ReadIniFile, LoadPed/CarGroups, PopCycle,
   LoadCdDirectory name) — butuh keputusan jalur file CFileMgr di
   harness dulu.
4. CStreaming Init/Init2 terakhir, dengan diag per-tahap dari
   kegagalan streaming_statics_7, bukan pengulangan buta.
5. CGame parsial tidy-up; 15 tidak-bisa tetap reversed dengan
   alasan ini.
