# Batch67 ANIMATION — HAnim free list, script command 0, clothes globals

Basis: HEAD `a91f7cb`, hasil batch66
`animation_wave15.jsonl`: 639 case, 631 pass / 4 crash /
4 fail. LoadEverything sembuh (pin cop toggle batch66
terbukti). Sisa: cutscene_23 Build + cutscene_31 Load
crash signal 11 (x2), cutscene_33 overlay + cutscene_35
preload fail self @4112 orig=00 rev=03 (x2). Edit hanya
`test_wave15_anim.cpp` dan file ini; source animation
tidak diubah. Tanpa perangkat/commit. Semua di bawah
BELUM TERBUKTI sampai rerun A/B integrator; syntax-check
host `g++ -std=c++17 -fsyntax-only` lolos.

## Fix yang sudah diterapkan

1. **Build/Load crash: hierarchy free list null** —
   INFERENSI kuat dari source walk: jalur Build kini
   melewati RequestFile/LoadRequestedModels (list kosong
   aman, TERAMATI Streaming.cpp: GetNextFileOnCd atas
   list kosong = -1, CdStreamGetLastPosn hanya membaca
   lastPosnRead) dan masuk CreateSkinnedClump penuh.
   Di sana `RpHAnimHierarchyCreateFromHierarchy` ->
   AllocHierarchy -> FreeListAlloc membaca
   `RpHAnimAtomicGlobals.hierarchyFreeList`, yang hanya
   dibuat HAnimOpen (callback plugin engine, TERAMATI
   RpHAnim.cpp). Adapter ini tidak pernah
   RpHAnimPluginAttach/HAnimOpen, jadi free list null
   di kedua sisi dan _rwFreeListAllocReal men-deref-nya;
   offset plugin frame untuk RpHAnimFrameSetHierarchy
   juga belum ter-set. Fix fixture di seeding cutBuild,
   sebelum pembuatan frame/geometri: RpHAnimPluginAttach
   + `_ZL9HAnimOpenPvii(engine,0,0)` + `_ZL8SkinOpenPvii`
   (pola attachPrereqs wave15_rw), plus breadcrumb
   stderr `cut67 hanim-opened` sesudahnya untuk
   melokalisasi crash seeding vs entry.
2. **Preload/overlay fail self @4112** — offset itu
   task-pool slot 0 +0x10 (m_iDuration StandStill
   ter-seed): orig 00 rev 03, failures=2 = buffer self
   saja (entity/globals identik, jadi bukan alokasi
   ekstra yang terlihat di taskManager/eventGroup).
   Nilai 03 rev-only sama dengan script command yang
   di-seed batch66 (juga CEventScriptCommand +0x10),
   dan di batch65 tulisan rev-only yang sama muncul di
   slot 2 +0x10. Fix/diagnostik: seed command 0, bukan
   3. ComputeScriptCommandResponse memasang task ke
   primary slot 0 (bukan 3; aturan idx TERAMATI
   EventHandler.cpp) — lane script-command yang sah.
   Bila diff mengikuti nilai command, ia hilang; bila
   tetap 03, penulisnya anim id 3 / indeks slot /
   status record 3 dan diff berikutnya melokalisasinya.
   Akar persis BELUM TERBUKTI; lane ini tetap tidak
   meng-cover alokasi ClearTasks sendiri (catatan
   batch66 berlaku).
3. **Global clothes/record tak terdaftar** —
   PreprocessClothesDesc berjalan atas
   `ms_clothesRules[0..ms_numRuleTags)` dan ekor
   ClearTasks CPedScriptedTaskRecord::Process atas
   `ms_scriptedTasks`; ketiganya plus `gBoneIndices`
   (ditulis StoreBoneArray, dibaca
   BuildBoneIndexConversionTable) sebelumnya
   unregistered (orig .data/sisa vs rev BSS). Kini
   terdaftar dan di-nol-kan per run identik per sisi
   (tanpa rules, semua record vacant).

## Ekspektasi rerun (BELUM TERBUKTI)

- Case tetap 639, tanpa case baru/pensiun.
- Target **639 pass / 0 crash / 0 fail** bila akar 1+2
  benar. Plafon klaim baru **+4 simbol**:
  CCutsceneMgr::BuildCutscenePlayer, LoadCutsceneData,
  LoadCutsceneData_overlay, LoadCutsceneData_preload.
  (LoadEverything sudah pass batch66.)
- Risiko sisa jalur Build sesudah hierarki: geometri
  bersama yang sama di-Blend 5x dan di-Destroy 5x
  (refCount), RpSkinCreate, RequestMotionGroupAnims
  (stat fat/muscle orig vs rev bisa beda cabang;
  block "fat"/"muscular" tak ditemukan -> model 25574,
  di luar snapshot 512 info), Add/RemoveTexDictionaryRef
  slot txd 0, mi vtable stub slot 9/17. Crash bisa
  pindah lebih dalam; fail bisa muncul di
  entity/globals/aux sesudah crash hilang.
- Attach/open HAnim+Skin diulang tiap runOne
  (orig/rev x2 iter): registrasi plugin frame bertambah
  tiap kali di kedua sisi; offset slot seharusnya
  simetris antar sisi per iter, tapi ini risiko diff
  frame/self baru bila registri orig/rev tidak simetris.

## Risiko regresi / catatan integrator

- Rerun `animation_wave15` penuh (639 case); tangkap
  stderr (`cut65 ...`, `cut67 hanim-opened`,
  `loadevery ...`). Bila Build/Load masih crash dan
  breadcrumb cut67 muncul, crash di dalam entry sesudah
  seeding; bila tidak muncul, crash di seeding sebelum
  attach (geometry/skin/frame create).
- Global baru (rules 2400B + numRuleTags + records
  5120B + gBoneIndices 1280B) mengubah ukuran snapshot
  globals semua case; di-nol-kan identik per sisi,
  seharusnya netral.
- Seeding command 0 hanya entry preload/overlay/Load
  (cutPreload); attach/open hanya Build/Load (cutBuild).
- Bila preload/overlay masih fail @4112 orig=00 rev=03,
  nilai 03 bukan command: kandidat berikutnya anim id
  BlendAnimation(...,3,...) atau status Flush record;
  jangan seed duration=3 untuk menutupinya tanpa bukti
  penulisnya (itu menutupi kemungkinan bug rev).
