# Batch66 ANIMATION — CdStream lane, script-command seed, cop toggle pin

Basis: HEAD `cbe3621`, hasil batch65
`animation_wave15.jsonl`: 639 case, 629 pass / 4 crash /
6 fail. Sisa: cutscene_23 Build + cutscene_31 Load crash
(x2), cutscene_33 overlay + cutscene_35 preload fail
self @4448 orig=00 rev=03 (x2), cutscene_36
LoadEverything fail globals @33050 orig=1c rev=18 (x2).
Edit hanya `test_wave15_anim.cpp` dan file ini; source
animation tidak diubah. Tanpa perangkat/commit.
Semua di bawah BELUM TERBUKTI sampai rerun A/B integrator;
syntax-check host `g++ -std=c++17 -fsyntax-only` lolos.

## Fix yang sudah diterapkan

1. **Build/Load crash: RequestModelStream ->
   CdStreamRead gpReadInfo null** — TERAMATI source walk:
   `ConstructGeometryArray` memanggil
   `LoadRequestedModels` (bukan LoadAll) sesudah
   pre-request part berikutnya; fungsi itu tetap
   memanggil `RequestModelStream(other)` meski
   `ms_bLoadingBigModel=1`, dan model clothes 384/385
   yang ter-request dari direktori kosong berakhir di
   `CdStreamRead` yang deref `gpReadInfo` (null sampai
   CdStreamInit). Fix fixture, tiga bagian:
   - PLAYER.IMG fabrikasi kini berisi 5 entri
     `test0..test4.dff` (posn 16+i, size 1), bukan
     direktori kosong.
   - Desc clothes entity menamai part 0..4 `test0..4`
     (key via CKeyGen sisi masing-masing), jadi
     default-fill CreateSkinnedClump tidak menggantinya
     dan FindItem(AppendStringToKey(key, ".DFF")) hit.
   - Streaming info 384..388 di-seed persis seperti
     laporan direktori (cdPosn 16+i, cdSize 1, image 0,
     next/prev/nextCd -1) dengan status 5: RequestFile
     mengambil jalur already-registered, RequestModel
     status>=5 hanya re-mark REQUESTED tanpa masuk
     requested list (TERAMATI fallthrough
     Streaming.cpp), jadi LoadAll/LoadRequestedModels
     menemukan list kosong dan tidak pernah mencapai
     channel CD. BlendGeometry/StoreBoneArray membaca
     clump fixture batch65; RemoveModel hanya reset
     status.
   - `CStreaming::ms_files` (8x0x30) +
     `CClothes::ms_clothesImageId` kini terdaftar dan
     di-nol-kan per run (image 0, lsn 0); sebelumnya
     unregistered (orig .data vs rev BSS) padahal
     RequestFile membacanya.
2. **Preload/overlay fail self @4448** — offset itu
   task-pool slot 2 +0x10 (pool objects di self+0x1000,
   stride 0xA8): rev menulis 03, orig 00. Rantai alokasi
   ClearTasks (StandStill slot 0, clone task event
   slot 1, satu tulisan task rev-only di slot 2;
   allocator persisnya BELUM TERBUKTI) divergen antar
   sisi. Fix: seed live-state yang memang dicek
   ClearTasks — event script-command (type 32,
   command 3) pemilik task StandStill (type 203) sudah
   antre di event group, dibangun dengan ctor sisi
   masing-masing di slot 0 kedua pool (byteMap ditandai
   used). ClearTasks tidak mengalokasi apa pun;
   HandleEvents/ManageTasks menjalankan jalur
   StandStill ProcessPed yang sama seperti batch65;
   delete event/task kembali ke slot 0. Ini lane
   "script command sudah antre", dicatat jujur:
   alokasi ClearTasks sendiri tidak lagi ter-cover
   oleh case ini.
3. **LoadEverything fail globals @33050** — offset itu
   `ms_aInfoForModel[7].m_prevIndex`: orig 0x11C=284,
   rev 0x118=280, yaitu model cop yang di-request
   StreamCopModels tepat sesudah model 7 (list
   head-insert, prev 7 = request berikutnya). Orig
   mengambil level 4 (gGenerateCopsOnBikes false saat
   cek), rev level 1: dengan gTime seeded 0 dan timer
   1000 flip rev menyala (false->true + rand()),
   flip orig tampaknya tidak (akar BELUM TERBUKTI:
   storage/timer orig bisa beda). Fix: pin toggle di
   masa depan hanya untuk entry ini
   (gTimeBeforeChangeVehicles=2000000000,
   gGenerateCopsOnBikes=0) sehingga tidak ada sisi
   yang flip atau memanggil rand; rev lalu mengambil
   level 4, cocok dengan orig teramati.

Breadcrumb `cut65 ...` tetap; tidak ada breadcrumb baru.

## Ekspektasi rerun (BELUM TERBUKTI)

- Case tetap 639, tanpa case baru/pensiun.
- Target **639 pass / 0 crash / 0 fail** bila ketiga
  akar benar: Build/Load sembuh dari poin 1,
  overlay/preload dari poin 2, LoadEverything dari
  poin 3.
- Plafon klaim baru **+5 simbol**:
  CCutsceneMgr::BuildCutscenePlayer,
  LoadCutsceneData, LoadCutsceneData_overlay,
  LoadCutsceneData_preload,
  LoadEverythingBecauseCutsceneDeletedAllOfIt.
  (RemoveEverythingBecause... sudah pass batch65.)
- Risiko sisa di jalur Build yang belum pernah
  tercapai: ConstructGeometryAndSkinArrays,
  RpHAnimHierarchyCreateFromHierarchy atas hierarki
  fixture, RequestMotionGroupAnims (stat fat/muscle
  orig vs rev bisa beda cabang), Add/RemoveTexDictionaryRef
  slot txd 0, BlendGeometry 5x atas geometri bersama
  yang sama (float near-miss mungkin). Crash bisa
  pindah lebih dalam; fail bisa muncul di
  entity/globals sesudah crash hilang.

## Risiko regresi / catatan integrator

- Rerun `animation_wave15` penuh (639 case); tangkap
  stderr (`cut65 ...`, `loadevery ...`).
- Global baru ms_files/ms_clothesImageId mengubah
  ukuran snapshot globals semua case (di-nol-kan
  identik per sisi; seharusnya netral).
- PLAYER.IMG sandbox kini 5 entri; hanya Build/Load
  yang membacanya di slice ini. ensureSandbox menulis
  ulang file tiap proses, jadi isi lama di perangkat
  tertimpa.
- Seeding event/task slot 0 hanya untuk entry
  preload/overlay/Load (cutPreload); desc/info
  clothes hanya Build/Load (cutBuild); pin cop
  toggle hanya LoadEverything.
- Bila preload/overlay masih fail di self, diff
  berikutnya menunjukkan apakah alokasi ekstra rev
  berasal dari ProcessPed/BlendAnimation (slot 1)
  bukan ClearTasks. Bila LoadEverything masih fail
  @33050 dengan nilai tertukar (orig 18 rev 1c),
  semantik toggle orig terbalik dari rev dan pin
  harus dibalik (generate=1, gTime masa depan).
