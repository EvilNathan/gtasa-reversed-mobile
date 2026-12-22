# Batch65 ANIMATION — minus-one 64-bit, pool/renderQueue/clothes live-state

Basis: HEAD `5343bed`, hasil batch64
`animation_wave15.jsonl`: 639 case, 624 pass / 11 crash /
4 fail. Sisa: manager_57_y crash, cutscene Build/Load/
overlay/preload/RemoveEverything 10 crash,
cutscene_36 fail x2, ikchain_23 fail x2.
Edit hanya `test_wave15_anim.cpp` dan file ini; source
animation tidak diubah. Tanpa perangkat/commit.
Semua di bawah BELUM TERBUKTI sampai rerun A/B integrator;
syntax-check host `g++ -std=c++17 -fsyntax-only` lolos.

## Fix yang sudah diterapkan

1. **Akar cutscene_36 + semua RequestModel: stub
   GetAnimFileIndex 32-bit** — TERAMATI:
   `GetAnimFileIndex` return `u_native` (uint64,
   BaseModelInfo.h), stub fixture return `int32_t -1`
   meninggalkan x0=0xFFFFFFFF. Rev `RequestModel`
   membaca animFile != -1 dan rekursi ke model IFP
   25574 (0x63E6) sebelum setiap request; orig
   membandingkan 32-bit/signed sehingga tidak rekursi.
   Itu persis diff batch64 @33048: m7.next orig=0x66CB
   (sentinel requested-end 26315) vs rev byte rendah
   0xE6 (25574). Fix: stub return `int64_t -1`.
   Efek samping baik: entri requested palsu hilang dari
   semua jalur RequestModel slice ini (Build/Load/
   preload/overlay/RemoveEverything ikut bersih).
2. **manager_57_y: payload mode 3 type 0 invalid** —
   TERAMATI AnimManager.cpp: type di luar 1..4 di-skip
   `LoadAnpSequence` (tanpa SetNumFrames, keyframe null)
   tapi hierarchyCompressed tetap false, jadi
   `CalcTotalTime` membaca delta(-1) lewat pointer null.
   Mode 3 sekarang type 3 (compressed/noTrans, lane
   yang memang dimaksudkan): keyframe 10 byte terbaca,
   RemoveQuaternionFlips/CalcTotalTime di-skip.
3. **Pool null di jalur Drastic/RemoveEverything** —
   TERAMATI source walk: `DrasticTidyUpMemory` ->
   `TidyUpPool(ms_pBuildingPool/ms_pDummyPool)` deref
   unchecked; `RemoveAllCollision` -> `GetAt` deref
   `ms_pColPool`; `DeleteAllTempObjectsInArea` memakai
   object pool yang hanya di-seed untuk
   CreateCutsceneObject. Keempat pool kini terdaftar
   dan di-seed kosong/all-free hanya untuk entri
   overlay/RemoveEverything/Load (struct+byteMap di
   fx.self, pola pool batch63).
4. **MakePlayerSafe(true) preload: intelligence +
   task/event pool** — TERAMATI: intelligence fixture
   di entity+0x600 nol, jadi `ClearTasks` deref
   m_pPed null; sesudah itu alokasi StandStill/event
   clone dari `ms_pTaskPool`/`ms_pEventPool` yang null.
   Kini m_pPed chain di-seed (intelligence+0,
   taskManager+0x58, eventHandler+0, eventGroup+8;
   offset TERAMATI header masing-masing) dan kedua
   pool di-seed 16 slot bebas (stride task 0xA8/event
   0x58) hanya untuk preload/overlay/Load.
5. **LoadAllRequestedModels: renderQueue + channel CD**
   — TERAMATI: `FlushChannels` deref `renderQueue`
   unchecked; `RequestModelStream` -> `CdStreamRead`
   deref `gpReadInfo` yang null sampai CdStreamInit.
   renderQueue kini fake queue deterministik
   (multiThread=1/useMutex=0, buffer di fx.self;
   FlushChannels hanya menulis opcode 0x31 + commit
   mainPointer) dan `ms_bLoadingBigModel=1` membuat
   loop LoadAll break sebelum RequestModelStream
   selama kedua channel idle (model requested tetap
   antre; geometri clothes dibaca dari clump yang
   sudah loaded, poin 6). Hanya Build/Load/overlay/
   RemoveEverything.
6. **Build/Load clothes clump** — TERAMATI:
   `ConstructGeometryArray` mengindeks
   modelInfoPtrs[384..393] (null di fixture) dan
   `BlendGeometry`/`GetFirstAtomic` membaca
   mi m_pRwObject (null). Kini slot 384..393 menunjuk
   mi view yang sama, model 1 di-seed loaded/tidak di
   list (RequestModel(1,28) early-return), dan mi
   m_pRwObject = fixture clump berisi 3 atomic bernama
   normal/fat/ripped yang berbagi satu geometri skin
   1-vertex + hierarki 2 node (currentAnim+0x40
   terisi), dibuat lewat fungsi RW sisi masing-masing.
7. **Global populasi/streaming/densitas** —
   `ms_pedsLoaded` (-1), `ms_numPedsLoaded`,
   `ms_currentZoneType` (-1), tabel
   `m_TranslationArray`/`m_PedGroups` (di-nol-kan),
   `m_ExtraColour(On)`, densitas ped/car (=1.0) kini
   terdaftar + di-seed identik per sisi, menutup
   divergensi orig .data vs rev BSS di
   RemoveCurrentZonesModels dan salinan m_Prev* preload.
8. **ikchain_23: speed 0** — batch64 geometri sumbu X
   masih fail @896 (orig=6e rev=0f). Langkah rotasi
   Move adalah speed node saja (TERAMATI IKChain.cpp),
   jadi speed 0 menjaga quat identitas eksak lewat
   Move/Limit/Blend sambil tetap menjalankan
   CalcWldMat + jalur axis/parent-quat penuh (dot <
   0.997, tanpa early-continue). Rotasi nonzero tetap
   ter-cover Move standalone, slerp oleh Blend
   standalone; ini lane integrasi Update, dicatat
   jujur sebagai lane degenerat.

Breadcrumb stderr baru: `cut65 build/preload/drastic/
remove` per sisi untuk entri cutscene di atas, di
samping breadcrumb `loadevery` batch64 yang kini
diperkirakan menunjukkan m7.next sama kedua sisi.

## Ekspektasi rerun (BELUM TERBUKTI)

- Case tetap 639, tanpa case baru/pensiun.
- Target konservatif **629 pass / 8 crash / 2 fail**:
  manager_57_y, cutscene_36 x2, ikchain_23 x2 sembuh
  dari akar yang teridentifikasi persis (poin 1, 2, 8).
- Bonus tak dihitung: Build/Load/preload/overlay/
  RemoveEverything (10 crash) bisa ikut maju/sembuh
  dari seeding poin 3-7, tapi jalur dalamnya
  (ClearTasks->HandleEvents->ManageTasks,
  ConstructGeometryAndSkinArrays, ClearWeapons,
  RemoveLoadedVehicle) belum pernah tercapai di
  fixture ini; crash bisa pindah lebih dalam.
- Plafon klaim baru konservatif **+3 simbol**:
  CAnimManager::LoadAnimFile(stream) sudah ter-claim
  batch64 (mode _y hanya coverage tambahan),
  LoadEverythingBecauseCutsceneDeletedAllOfIt,
  IKChain_c::Update. Bonus bila seeding live-state
  tembus: BuildCutscenePlayer, LoadCutsceneData,
  LoadCutsceneData_preload, LoadCutsceneData_overlay,
  RemoveEverythingBecauseCutsceneDoesntFitInMemory.

## Risiko regresi / catatan integrator

- Rerun `animation_wave15` penuh (639 case); tangkap
  stderr (`cut65 ...`, `loadevery ...`).
- Risiko terbesar: stub minus-one 64-bit mengubah
  perilaku rev di semua RequestModel (seharusnya
  mendekati orig, tapi case yang selama ini pass
  dengan entri IFP palsu bisa berubah snapshot
  globals-nya); global baru mengubah ukuran snapshot
  globals semua case; seeding pool/renderQueue/clothes
  hanya untuk 5 entri cutscene bernama.
- `ms_bLoadingBigModel=1` + fake renderQueue adalah
  lane state, bukan bukti jalur CD channel; jangan
  klaim streaming load dari case ini.
- Bila Build/Load masih crash, breadcrumb berikutnya
  yang dibutuhkan adalah di dalam
  ConstructGeometryArray/CreateSkinnedClump; bila
  preload masih crash, di dalam
  ClearTasks/HandleEvents/ManageTasks.
