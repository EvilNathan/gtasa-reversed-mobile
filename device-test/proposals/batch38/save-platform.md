# Batch38 slice C — save/platform/coremath/gameplatform: nama seeding salah-panjang (akar cluster) + fix siap integrasi

HEAD `a61c600` (= batch37 terintegrasi), verified 14.098/18.265.
Tidak ada hasil rerun device sesudah batch35–37 di
`~/workspace/gtasa-results/` (direktori `2026-12-21-a61c600/` kosong
saat audit), jadi angka crash/fail di bawah dari run terakhir yang
ada: `2026-12-19-58cd5be/` + rerun `2026-12-19-batch34/`
(save_wave15/wave34–36). Kerja HOST saja: audit statis ELF
`device-test/build/lib/arm64-v8a/` (libGTASA.so + libdtrev.so build
20 Des) — dynsym OBJECT/ukuran, reloc GOT, disasm llvm-objdump
NDK 26 — vs source adapter/rev. Label: TERAMATI = jsonl/source/
dynsym/disasm yang dibaca; INFERENSI = deduksi pola; BELUM
TERBUKTI = butuh rerun device. Worker ini hanya menulis file ini;
tidak commit/push/ADB, tidak sentuh file bersama/source.
Verified tidak naik dari kerja host.

## 0. Cluster sisa unverified slice ini (TERAMATI jsonl + ledger)

Simbol belum-verified yang muncul di case buruk grup tsb
(ledger/status-overrides.csv, verified=14.098):

| Grup | Case pass/fail/crash (run terakhir) | Unv di case buruk | Status batch35–37 |
|---|---|---:|---|
| save_wave15 | 217/9/234 (batch34) | 90 | workBuf heap + 68 diag split (b37); rerun menunggu |
| platform15 | 269/8/174 (58cd5be) | 83 | **belum tersentuh b35–37** |
| batch_platform | 0/0/31 | 31 | diag setup b36 |
| batch_coremath | 0/0/6 | 39 | alias+filter+diag b36 |
| batch2_coremath | 0/0/8 | 36 | exclude sink+diag b36; **§3 temuan baru** |
| batch3_coremath | 0/0/7 | 60 | exclude sink+diag b37; **§3 temuan baru** |
| batch4_coremath | 0/0/8 | 77 | skip sink+diag b37; **§3 temuan baru** |
| batch5_coremath | 0/0/6 | 17 | 5 diag b37; **§3 temuan baru** |
| batch2_gameplatform | 0/68/0 | 68 | RO-keep b36 + sink simetris b37 |
| batch3_gameplatform | 0/17/0 | 17 | idem |
| batch4_gameplatform | 0/2/0 | 8 | nama+offset garage b36 |
| coremath + g02/g03/g06/g09/10 | campuran | 35 | belum tersentuh; §5 |
| wave34 / wave35 / wave36 | 1/10/0, 4/0/5, 0/7/0 (batch34) | 52/19/32 | seeding per-sisi/plain + diag b35–37 |
| wave47 (partial) | 5/4/0 + macet app_tick | 9 | cap IsRunning b36 + cap DoGameState/diag b37 |

Pola veto platform15 per simbol (308 simbol, TERAMATI):
base-pass saja 207; crash base+`_v` 31; crash base+`_v`+`_w` 20;
crash base+`_v` → pass `_w` 17; crash base → pass `_v` 16
(10 belum-verified = HandleSlot*, 6 sudah verified lewat jalur
lain); crash base → pass `_v`+`_w` 2 (AND_OnSignIn*);
fail semua mode 2 (PathFind, §4); fail→pass `_w` 1
(InterpolateInfoForCar). Jadi 51 simbol crash di semua mode yang
ada + 29 simbol pass di varian tapi ter-veto crash base/`_v`.
Save pola sama (batch37): 74 simbol crash semua mode.

## 1. AKAR BARU (TERAMATI dynsym): nama global seeding salah-panjang → seeding diam-diam no-op

Audit semua literal mangled di `test_wave15_platform.cpp`
(394) + `test_wave15_save.cpp` (405) vs dynsym kedua DSO.
Yang tidak ter-resolve di kedua DSO, di luar plain-fallback
loader yang sah (`_Z8ThePaths`→`ThePaths`, `_Z11gMobileMenu`,
`_Z12ScriptParams` — loader.cpp PlainOfMangled, TERAMATI):
platform 22 nama, save 13 nama. Semuanya salah hitung panjang
komponen mangling (atau kelas salah), dan kedua adapter
**melewati nama tak ter-resolve diam-diam** (platform:
`if (!g.p[side]) continue` + komentar "Missing names are skipped
silently"; save: `po=pr=nullptr` lalu `if (!p) continue`).
Akibatnya zeroing/seeding live-state yang dimaksud r19 tidak
pernah terjadi untuk global-global ini: badan orig membaca
state live/residu, badan rev membaca BSS nol (atau sebaliknya),
dan seedMode2 `globPtr()` dengan string salah yang sama ikut
no-op. Ini menjelaskan sebagian cluster crash-semua-mode
keluarga GangWars/EntryExit/Conversations/Shopping (platform)
dan pool Save/Load (save) — INFERENSI kuat, titik per simbol
BELUM TERBUKTI sampai rerun.

Nama koreksi di bawah **terverifikasi ada di dynsym kedua DSO**
(orig apa adanya, rev `rev_<nama>`) dengan ukuran OBJECT persis
ukuran adapter, kecuali ditandai. Fix = ganti string di tabel
**dan** di semua lookup `globPtr()`/`strcmp` yang memakai
string lama (platform L1001/1031/1034/1047/1060/1108).

### 1a. test_wave15_platform.cpp — kZeroGlobs/kMode2Globs (22 nama)

| Lama (tak ter-resolve) | Koreksi (dynsym kedua DSO) | Ukuran |
|---|---|---:|
| `_ZN14CConversations15m_aConversationsE` | `_ZN14CConversations16m_aConversationsE` | 448 |
| `_ZN14CConversations23m_bSettingUpConversationE` | `_ZN14CConversations24m_bSettingUpConversationE` | 1 |
| `_ZN14CConversations26m_pSettingUpConversationPedE` | `_ZN14CConversations27m_pSettingUpConversationPedE` | 8 |
| `_ZN9CShopping12ms_bHasBoughtE` | `_ZN9CShopping13ms_bHasBoughtE` | 560 |
| `_ZN9CShopping18ms_priceModifiersE` | `_ZN9CShopping17ms_priceModifiersE` | 160 |
| `_ZN11CWeaponInfo11aWeaponInfoE` | `_Z11aWeaponInfo` (plain `aWeaponInfo`/`rev_aWeaponInfo`, fallback loader) | 8960 |
| `_ZN8CGangWars16bGangWarsActiveE` | `_ZN9CGangWars15bGangWarsActiveE` | 1 |
| `_ZN8CGangWars5StateE` | `_ZN9CGangWars5StateE` | 4 |
| `_ZN8CGangWars11ProvocationE` | `_ZN9CGangWars11ProvocationE` | 4 |
| `_ZN8CGangWars17pZoneInfoToFightOverE` | `_ZN9CGangWars20pZoneInfoToFightOverE` | 8 |
| `_ZN8CGangWars13pZoneToFightOverE` | `_ZN9CGangWars16pZoneToFightOverE` | 8 |
| `_ZN8CGangWars5Gang1E` / `5Gang2E` | `_ZN9CGangWars5Gang1E` / `5Gang2E` | 4 |
| `_ZN17CEntryExitManager15mp_poolEntryExitsE` | `_ZN17CEntryExitManager17mp_poolEntryExitsE` | 8 |
| `_ZN17CEntryExitManager20ms_numVisibleEntitiesE` | `_ZN17CEntryExitManager21ms_numVisibleEntitiesE` | 4 |
| `_ZN17CEntryExitManager20ms_entryExitStackPosnE` | `_ZN17CEntryExitManager21ms_entryExitStackPosnE` | 4 |
| `_ZN10CEntryExit11ms_spawnPointE` | `_ZN10CEntryExit13ms_spawnPointE` | 8 |
| `_ZN10CEntryExit10ms_bWarpingE` | `_ZN10CEntryExit11ms_bWarpingE` | 1 |
| `_ZN17CVehicleRecording21PlayBackStreamingIndexE` | `_ZN17CVehicleRecording22PlayBackStreamingIndexE` | 64 |
| `_ZN17CVehicleRecording15NumPlayBackFilesE` | `_ZN17CVehicleRecording16NumPlayBackFilesE` | 4 |
| `_ZN10CStreaming14ms_pArrayBaseE` | `_ZN14CStreamingInfo13ms_pArrayBaseE` (kelas CStreamingInfo, bukan CStreaming) | 8 |
| `_ZN7CDarkel28InterruptedWeaponTypeSelectedE` | `_ZN7CDarkel29InterruptedWeaponTypeSelectedE` | **4, adapter n=1 → ubah n jadi 4** |

Catatan: kelas `CGangWars` = 9 huruf, tabel menulis 8 di semua
7 entri (entri fungsi kEntries sudah benar `_ZN9CGangWars...`).
Ukuran semua entri kZeroGlobs/kMode2Globs lain diaudit ulang:
persis OBJECT kedua DSO (TERAMATI), tidak ada oversize/RO baru.
Dampak seeding yang selama ini mati (TERAMATI source):
seedMode2 GangWars zone-pointer, EntryExit spawn-point +
pool GotoEntryExitVC, Conversations slot-ped, GameLogic
RestorePedsWeapons streaming-array-base; zeroing Shopping
bHasBought/priceModifiers, aWeaponInfo, VehicleRecording
streaming-index/num-files, EntryExitManager stack/visible.
Keluarga unv terkait: CGangWars 4, CEntryExitManager 4,
CEntryExit 4, CConversations 3, CShopping 5, CVehicleRecording
6 (sebagian), CGameLogic 6 (sebagian).

### 1b. test_wave15_save.cpp — kGlobs pool (13 nama)

Batch37 §4 mencatat 11 pool + mp_poolEntryExits +
ms_scriptedTasks tak ter-resolve; akar sebenarnya salah-panjang
yang sama, bukan absen dynsym. Koreksi terverifikasi dynsym
kedua DSO, ukuran 8 (pointer) kecuali ms_scriptedTasks 5120:

| Lama | Koreksi |
|---|---|
| `_ZN6CPools20ms_pEntryInfoNodePoolE` (seed 102) | `_ZN6CPools21ms_pEntryInfoNodePoolE` |
| `_ZN6CPools12ms_pObjectPoolE` (106) | `_ZN6CPools14ms_pObjectPoolE` |
| `_ZN6CPools11ms_pDummyPoolE` (107) | `_ZN6CPools13ms_pDummyPoolE` |
| `_ZN6CPools14ms_pColModelPoolE` (108) | `_ZN6CPools16ms_pColModelPoolE` |
| `_ZN6CPools10ms_pTaskPoolE` (109) | `_ZN6CPools12ms_pTaskPoolE` |
| `_ZN6CPools11ms_pEventPoolE` (110) | `_ZN6CPools13ms_pEventPoolE` |
| `_ZN6CPools16ms_pPointRoutePoolE` (111) | `_ZN6CPools18ms_pPointRoutePoolE` |
| `_ZN6CPools17ms_pPatrolRoutePoolE` (112) | `_ZN6CPools19ms_pPatrolRoutePoolE` |
| `_ZN6CPools15ms_pNodeRoutePoolE` (113) | `_ZN6CPools17ms_pNodeRoutePoolE` |
| `_ZN6CPools19ms_pTaskAllocatorPoolE` (114) | `_ZN6CPools21ms_pTaskAllocatorPoolE` |
| `_ZN6CPools21ms_pPedIntelligencePoolE` (115) | `_ZN6CPools23ms_pPedIntelligencePoolE` |
| `_ZN17CEntryExitManager15mp_poolEntryExitsE` (116) | `_ZN17CEntryExitManager17mp_poolEntryExitsE` |
| `_ZN22CPedScriptedTaskRecord15ms_scriptedTasksE` (200) | `_ZN22CPedScriptedTaskRecord16ms_scriptedTasksE` |

12 dari 18 pool seed 100–117 selama ini tidak ter-seed sama
sekali (yang benar hanya PtrNodeSingle/Double, Ped, Vehicle,
Building, CIplStore) — termasuk object pool yang komentar
seedMode2 _w andalkan untuk handle 0 (poolIdx 6). Diag
`save_w15_diag_kglobs_resolve` batch35 akan membuktikan fix ini
di device: prediksi daftar missing kosong sesudah koreksi.
Risiko dinyatakan: pool yang kini benar-benar ter-seed ke aux
kosong mengubah domain `_v`/`_w` untuk semua entri save;
case yang pass `_v` karena pool null-check bisa berubah
fail/crash jujur lapis berikutnya — itu hasil yang dicari,
bukan regresi oracle (tidak ada masking).

### 1c. Pencegahan kambuh (fixture, siap integrasi)

1. platform15: tambah diag 0-klaim `plat15_diag_globs_resolve`
   pola save batch35 — resolve langsung (tanpa alias) semua
   kZeroGlobs+kMode2Globs+Block/Slot/PtrSlot Globals +
   svcMutex/pEmpty/modelPtrs/widgets, `c.check` per nama,
   ringkasan missing di firstFail. Tanpa ini nama salah
   berikutnya kembali diam-diam no-op.
2. save: diag kglobs-resolve sudah ada; perluas cakupannya dari
   seed>=100 ke **semua** kGlobs (seed<100 yang salah nama juga
   diam-diam tidak ter-seed/ter-snapshot saat ini).
3. Audit statis yang sama atas literal mangled file slice lain
   bersih kecuali §3: batch_platform/batch_coremath/
   gameplatform/wave34/wave36/wave25 tidak punya nama
   seeding tak ter-resolve (sisa literal tak ter-resolve =
   prefix-match sink/label, bukan nama resolve — TERAMATI).

## 2. Platform15 — fix fixture lain siap integrasi

### 2a. Promosikan seeding widget+mutex ke base (12 simbol ter-veto)

TERAMATI: 10 HandleSlot* crash base → pass `_v`; 2
AND_OnSignIn* crash base → pass `_v`+`_w`. Komentar adapter
sendiri (r19) menyatakan akar crash base: widget 151 null
(HandleSlot baca GetSelectedEntry tanpa null-check) dan
gameServiceMutex null sampai JNI init (SignIn lock mutex).
Seeding penyembuhnya (`fakeWidget` m_nSelectedItem=-1,
`svcMutexStorage` alignas(16)) hanya jalan di mode variant
karena blok resolve+seedVariantGlobals digerbangi
`if (variant)`. Fix terarah, tanpa mengubah domain base lain:

- Resolve `svcMutex`/`widgets`/`pEmpty`/`modelPtrs` di semua
  mode (keluarkan dari `if (variant)`), simpan saved kedua sisi.
- Di seedVariantGlobals: seed keempatnya di semua mode;
  zeroing kZeroGlobs/kMode2Globs tetap variant/_w saja.
- Restore keempatnya di semua mode (lihat 2b).

Prediksi base HandleSlot/SignIn mengikuti jalur early-return
yang sama dengan `_v` (INFERENSI kuat dari komentar r19 +
pola pass; BELUM TERBUKTI — zero-glob `_v` tidak ikut base,
jadi fail/crash sisa di base adalah hasil jujur berikutnya).
Jangan promosikan seluruh seeding variant ke base: 207 simbol
pass base-saja bisa ikut berubah domain dan ter-veto terbalik.

### 2b. Asimetri restore modelPtrs/pEmpty (platform + save)

TERAMATI source: platform restore hanya `modelPtrs[0]`
(orig) dan `pEmpty[0]`; entri rev `ms_modelInfoPtrs[0..15,400]`
dan rev `pEmptyList` tertinggal menunjuk scratch sesudah case
variant. Save sama: restoreGlobals seed-120 hanya menulis
balik array orig (`globs[i].po`), array rev tertinggal
menunjuk aux+0x8C00. Dalam satu grup case berikutnya me-seed
ulang, jadi dampak utama kontaminasi antar-grup dalam proses
yang sama / case base sesudah variant. Fix: simpan saved
per sisi (`savedModel[2][17]`, `savedEmpty[2]`) dan restore
kedua sisi; di save, simpan savedModelPtrs per sisi dari
po dan pr di installGlobals. Oracle tidak dilemahkan
(snapshot seed-120 tetap dilewati seperti sekarang).

### 2c. Label buffer pada compare (lokalisasi fail §4)

TERAMATI: expectNorm platform memakai label `e.sym` yang sama
untuk this/arg/scratch, jadi firstFail `@4` tidak menunjukkan
buffer mana. Fix: label per buffer (`sym:this`, `sym:argN`,
`sym:scratch`) di runEntry. Murni diagnostik, nol perubahan
oracle; rerun berikutnya langsung melokalisasi 2 fail PathFind
+ InterpolateInfoForCar.

## 3. Coremath batch2–5 — seed-name no-op yang sama (TERAMATI)

Audit semua argumen `gw/gptr/poolSeed/pInt/pFloat/pFab/pNull/
preset` vs tabel global/sink file masing-masing. `gw()` dan
preset lookup **diam-diam return** bila nama tak ada di tabel
(TERAMATI source batch2 L1756-1763, batch4 pInt/pFloat).
Temuan, semua siap integrasi sebagai ganti string/entri tabel:

| File | Baris | Temuan | Fix |
|---|---|---|---|
| test_batch2_coremath.cpp | 3014, 3048 | `poolSeed("_ZN6CPools9ms_pPedPoolE")` / `13ms_pVehiclePoolE` — nama tak ada di tabel global (tabel benar 11/15), jadi pointer pool global tidak pernah menunjuk fab pool di script fallen peds/cars; badan RemoveFallenPeds/Cars/Add membaca pool live/null | `11ms_pPedPoolE` / `15ms_pVehiclePoolE` (pola poolSeed lain di file sama sudah benar) |
| test_batch3_coremath.cpp | 2860 | `gw("_ZN9CRenderer23ms_nNoOfInVisibleEntitiesE",0,0)` — tabel/dynsym `25ms_nNoOfInVisibleEntitiesE` (0xBCF8EC, 4 B) | ganti 23→25 |
| test_batch3_coremath.cpp | 2519 | `gw("TimeToStayFadedBeforeFadeOut",0,5000)` — tidak ada entri tabel di batch3 (batch4 punya: 0x88CAF8, 4 B, RW sesudah RELRO 0x852000) | tambah entri glob `{"TimeToStayFadedBeforeFadeOut", 0x88CAF8, 4, false}` |
| test_batch4_coremath.cpp + test_batch5_coremath.cpp | commonSeed (b4 L3966-3968, L4286-4287; b5 idem) | `gw ms_lowLodDistScale`, `gw FadeDistMult`, `gptr m_alphaEntityList`, `gptr m_alphaUnderwaterEntityList` — keempatnya tidak ada di tabel glob batch4/5 (ada di batch3), seeding commonSeed no-op di semua case yang memakainya | tambah 4 entri dari batch3 persis: `{"_ZN9CRenderer18ms_lowLodDistScaleE",0x886368,4,false}`, `{"FadeDistMult",0x88636C,4,false}`, `{"_ZN18CVisibilityPlugins17m_alphaEntityListE",0xD28778,168,false}`, `{"_ZN18CVisibilityPlugins27m_alphaUnderwaterEntityListE",0xD28820,168,false}` (ukuran/alamat TERAMATI dynsym orig; rev OBJECT sama ukuran; semua RW, bukan RELRO) |
| test_batch4_coremath.cpp + test_batch5_coremath.cpp | commonSeed (b4 L4308-4309; b5 L4307-4308) | `pFloat("_ZN6CStats12GetStatValueEi",{100})` dan `pInt("_ZN10CGameLogic20IsCoopGameGoingOnEv",{0})` — sink tabel mangled-nya `12GetStatValueEt` dan `17IsCoopGameGoingOnEv`, preset tidak pernah terpasang (dummy 0; GetStatValue dimaksudkan 100) | pakai label sink: `pFloat("CStats::GetStatValue",{100.0f})`, `pInt("CGameLogic::IsCoopGameGoingOn",{0})` (pola batch3 L3409) |

Pencegahan: diag setup coremath yang sudah ada (b36/b37)
diperluas memeriksa setiap nama seed/preset yang dipakai
script terdaftar di tabel — atau minimal audit statis di atas
dijalankan integrator sebelum build (daftar panggilan seed
per file kecil: batch2 118, batch3 99, batch4 34, batch5 85).

## 4. Fail tersisa save/platform — analisis + diag

### 4a. C_PcSave::PopulateSlotInfo (save, fail 2 case @95424)

TERAMATI disasm orig 0x5D44E8 + CheckDataNotCorrupt 0x575874 +
OpenFileForReading 0x574EFC vs rev PcSave.cpp/
GenericGameStorage.cpp: struktur sama; orig **juga**
strcpy ms_LoadFileName di awal OpenFileForReading (GOT slot
0x84DB68 → reloc GLOB_DAT ms_LoadFileName 0xC9A6F4, sama
dengan storage yang adapter snapshot; offset globSnap 95424
terverifikasi hitung ulang dari kGlobs). Jadi orig
ms_LoadFileName[0]=00 berarti orig tidak mencapai
CheckDataNotCorrupt untuk slot mana pun (ms_Slots[i]==0
sesudah baca header), sedangkan rev mencapainya dan menulis
"GTASAsf…". Kandidat fixture (INFERENSI): `CFileMgr::
ms_dirName/ms_rootDirName/fileDataArea` tidak ada di kGlobs
save, jadi tidak ter-seed/ter-restore — orig membaca residu
live DSO, rev BSS kosong; jalur OpenFile(filename,"rb")
kedua sisi bisa membuka file berbeda (ada vs tidak ada).
Fix fixture siap integrasi: tambah kGlobs seed 0
`{"_ZN8CFileMgr10ms_dirNameE",128,0,true}`,
`{"_ZN8CFileMgr14ms_rootDirNameE",128,0,true}`,
`{"_ZN8CFileMgr12fileDataAreaE",4,0,true}` (ukuran TERAMATI
dynsym kedua DSO persis). Ini menyamakan state direktori
kedua sisi ke kosong; hasil file-system sesudahnya jujur.
Diag pendamping 0-klaim bila masih fail: PopulateSlotInfo
per sisi dengan check ms_Slots[0..8] + ms_LoadFileName +
hasil OpenFile per slot (checkpoint, tanpa klaim simbol).
Jangan fix source rev dari fail ini — disasm menunjukkan rev
setia; divergensinya di state fixture/lingkungan file.

### 4b. Save fail padding Save @16384+ (7 case) + signal 6 sisa

Tidak berubah dari batch37: byte work-buffer/padding
(CPedIntelligence/CPostEffects/CRadar/CAutomobile/CObject/
CVehicle::Save) dan RemoveStreamedScriptFromMemory signal 6
belum terlokalisasi; 68 diag split b37 + workBuf heap adalah
alat rerun-nya. Koreksi nama pool §1b mengubah state `_v`
case-case ini juga — baca hasil rerun sebagai lapis baru,
jangan bandingkan langsung dengan angka batch34.

### 4c. PathFind fail semua mode (platform, 2 simbol)

FindNthNodeClosestToCoors + GeneratePedCreationCoors fail
base/`_v`/`_w` (firstFail @2..@7, orig nonzero rev 00, buffer
tak teridentifikasi karena label sama — fix §2c). TERAMATI
disasm orig FindNth 0x3DDF14 vs rev PathFind.cpp: loop nth,
tulis *pResult per iterasi, arg final bSkipInterior=false,
ClearAlreadyFound inline (type0: [0,NumNodesCarNodes),
type1: [NumNodesCarNodes,NumNodes)) — semua cocok dengan rev.
Jadi kandidat bukan struktur fungsi itu; titiknya di
FindNodeClosestToCoors/ThePaths-vs-this atau buffer arg.
Sesudah §1a (ThePaths sudah ter-resolve via plain fallback;
seedPathFind region 36 offsets cocok header: pNodes 0x1008,
pAdjacentNodes 0x1488, Dist 0x16C8, Flags 0x1908, NumNodes
0x1FC8/Car 0x20E8/Ped 0x2208/NumAdj 0x2448 — TERAMATI) dan
§2c, rerun melokalisasi buffer+offset persis. Belum ada fix
source yang terbukti; jangan ubah rev PathFind dari data ini.
InterpolateInfoForCar fail base/`_v` → pass `_w` masuk pola
veto §0, bukan fail struktural.

## 5. Coremath kecil + gameplatform/wave34–36/47 — status jujur

- coremath/g02/g03/g06/g09/10 (test_wave20.cpp, 35 unv):
  belum tersentuh b35–37, isinya bug per-case (spline
  bezier @2, LoadingFile path+1 @8, CCam::Init gIdleCam @18,
  LOS/globe/chase, transform_matrix crash, ccam timeout,
  quadtree InSector, ProcessShake @738, ropes @12,
  EntryInfoList::Flush prev stale selisih 4, BBProjection
  @6, ApplyFriction @132, g05_pools/world_add_remove,
  ShouldModelBeStreamed crash). File ini BELUM diaudit
  nama-seeding seperti §1/§3 — itu langkah pertama integrator
  sebelum triase per case, karena pola yang sama terbukti di
  tiga file wave15/coremath. Tidak ada fix
  konkret yang terbukti dari audit slice ini; jangan klaim.
- gameplatform batch2/3 (85 fail lama "rev global tidak
  resolve"/setup): fix b35 SRA + b36 RO-keep + b37 sink
  simetris sudah terintegrasi, audit nama/glob/sink b36–37
  bersih, audit ulang slice ini tidak menemukan nama seeding
  baru yang salah. Prediksi setup lolos; badan asli sink
  simetris (FindX/Y/Link, FewerCars, FindPoliceBike, isprint
  dsb) adalah lapis berikutnya yang jujur (BELUM TERBUKTI).
- wave34 (52 unv, fail log JNI), wave35 (billing crash),
  wave36 (s_initEGL), wave47 (app_tick macet): fix+diag
  b35–37 terintegrasi, audit nama slice ini bersih
  (wave35 hanya 2 literal prefix). Tidak ada temuan statis
  baru; rerun diag dulu sesuai urutan batch37.
- batch_platform/batch_coremath: audit b36/b37 bersih +
  diag setup; audit nama slice ini bersih. Crash 31/6
  menunggu diag rerun, bukan fix baru.

## 6. Urutan integrasi + rerun yang diusulkan

Integrasi (satu commit host, tanpa klaim verified):
1. §1a+§1b ganti nama (+lookup globPtr, +n=4 Darkel) —
   dampak terbesar, murni string tabel.
2. §3 fix seed-name coremath batch2–5.
3. §2a promosi widget/mutex base + §2b restore per sisi +
   §2c label buffer; §4a kGlobs FileMgr; §1c diag resolve
   platform + perluasan diag save.
4. Syntax-check NDK file berubah + ctest host; regen
   cases.inc hanya untuk diag baru §1c.

Rerun sesudah ADB pulih, baca berurutan:
1. Diag resolve dulu: save_w15_diag_kglobs_resolve +
   plat15_diag_globs_resolve — prediksi missing kosong;
   bila tidak, berhenti dan perbaiki nama dulu.
2. Diag b36/b37 per grup (save split 68, platform/coremath
   setup, w35 billing, w47 tick, batch3/4/5 coremath).
3. Case normal: platform15 (HandleSlot/SignIn base +
   keluarga §1a), save_wave15 (pool ter-seed + PopulateSlotInfo),
   batch2_coremath fallen, batch3 renderer, batch4/5
   commonSeed, gameplatform batch2/3/4, wave34/35/36/47,
   coremath kecil.
Angka verified hanya naik dari pass A/B device sesudah veto;
semua prediksi di file ini BELUM TERBUKTI sampai rerun itu.
