# Batch61 ANIMATION — manager file/stream, cutscene live-state, IK

Basis: HEAD `cef0446`, hasil batch60
`animation_wave15.jsonl`: 636 case, 565 pass / 67 crash /
4 fail (batch60 fix terukur: crash 79→67, fail 8→4).
Edit hanya `test_wave15_anim.cpp` + file ini. Tanpa
perangkat/commit/source. Semua fix di bawah BELUM
TERBUKTI sampai rerun A/B integrator; syntax-check host
`g++ -fsyntax-only` lolos.

Sisa batch60: manager 12, cutscene 33 crash + 4 fail,
heap 7, ikchain 4, ikmanager 11.

## Fix seed yang sudah diterapkan

1. **Manager file/stream (29, 56–60; target 12)** —
   akar TERAMATI dari source: file hilang →
   `LoadLine(0)` / `RwStreamRead(null)`;
   `ReadAnimAssociationDefinitions` memanggil
   `SetDir("")` yang menimpa `ms_dirName` dari
   `ms_rootDirName` (belum terdaftar: root orig vs BSS
   rev divergen). Sekarang: sandbox file fabrikasi
   (pola wave13/hud45, kandidat writable pertama,
   varian backslash+slash) berisi `DATA\ANIMGRP.DAT`
   (1 grup), ANP2 minimal (`ANIM\PED.IFP`, `test`),
   `ANIM\CUTS.IMG` kosong; entry file di-`chdir` ke
   sandbox (cwd dipulihkan sesudah call), engine
   `fexist` dipoke stub-yes khusus entry itu,
   `ms_rootDirName`+`ms_dirName` = sandbox + "/".
   Stream 57: payload ANP2 nyata (dulu 512 nol → jalur
   IFF chunk nol). Manager_29: hash `ms_aAnimations`
   di-seed `key("test")` khusus overload 4-arg
   (`GetAnimation` dulu null → `Init(clump,null)` crash;
   hash aux saja tidak cukup).
2. **Heap (2, 10, 11, 12; target 7)** — ParseHeap base:
   probe `/data/local/tmp/` batch60 gagal (app tak bisa
   menulis di sana, `Write(null)`; `_v` empty-range
   lolos karena tak emit) → `ms_dirName` kini sandbox.
   WhereShould/MoveMemory: layout batch60 (hole B
   bersebelahan A) tetap crash kedua lane sedangkan
   `MoveHeapBlock(B,A)` lolos — akar di walk kandidat
   orig BELUM TERBUKTI. Lane baru: C alloc bersebelahan
   A, hole B sesudahnya → tak ada tetangga bebas →
   WhereShould nullptr, MoveMemory return ptr
   (early-out; move-nya sendiri tetap ter-cover
   MoveHeapBlock heap_9). Ini pelemahan jujur, dicatat.
3. **Cutscene live-state (target ~20 dari 33)** —
   global baru terdaftar+ter-seed nol: `ms_aInfoForModel`
   512 model pertama (cukup 1/7/300–346; snapshot penuh
   526KB ditolak), `ms_nCurrentScanCode`,
   `ms_pObjectPool`, `CHud::m_BigMessage`;
   `ms_modelInfoPtrs` diperluas 400 slot, slot
   0/1/300–319 → mi view (+`m_animFileIndex=-1`);
   `Players` diperluas ke ukuran CPlayerInfo 0x1D8,
   pPed+wanted chain di-seed untuk entry cutscene
   (FindPlayerPed/MakePlayerSafe/ClearPlayerCrimes
   deref unchecked; base dulu player null).
   `ms_pCutsceneDir` = CDirectory kosong fabrikasi
   khusus LoadCutsceneData* (FindItem miss → lane
   no-file; tidak untuk Shutdown yang men-delete dir).
   Dtor CCutsceneObject + CreateCutsceneObject: pool
   fabrikasi (m_pObjects=self) — dtor dulu crash
   `poolIndex(this)` liar, Create operator-new dari
   pool. SetModelIndex base (iter1 model 1 null) dan
   Delete/RemovePlayer asimetris diharapkan ikut sembuh
   dari ptrs/infoForModel seed.
4. **IK (target 11 ikmanager; ikchain tetap)** — akar
   CanAccept/LookAt/PointArm TERAMATI: `TheCamera+0x18`
   adalah pointer matrix, seed lama memoke float
   10/20/3 ke lane itu → `PositionOf(camera)` deref
   bit float. Kini matrix kamera khusus di aux
   (pos dekat entity). AbortLookAt/AbortPointArm base:
   secondary[5] manager + health/rendered ped dipindah
   dari enrich ke `seedEntity` (kedua lane; offset
   secondary[5]=taskMgr+0x50 TERAMATI TaskManager.h).
   Update `_v`: chain slot 7 (tak match slot 0..3) —
   pensiun lane, base empty-list sudah lolos.

## Sisa / belum disentuh

- **Cutscene ctor fail 4** (5/6 x2, diff self @445 =
  0x1BD, orig=40 rev=00): BUKAN flags (0x28). 0x1BD =
  byte-1 `m_fOriginalAngle` float @0x1BC (Object.h).
  Rev `CObject::Init` menulis -1000.0f
  (bytes 00 00 7A C4, byte-1=00); orig byte-1=0x40
  cocok -10000.0f (00 40 1C C6) — INFERENSI kuat
  sentinel-nya -10000, bukan -1000. Fix source di
  `source/game/Objects/Object.cpp` Init (di luar izin
  slice ini; jangan sesuaikan fixture/ctor cutscene).
- **IKChain SetupBones/Update (4) + AttachObjectToBone
  (2) + PreRender (2)**: butuh skin clump nyata
  (atomic+geometry skin plugin+frame hierarchy) agar
  `GetAnimHierarchyFromSkinClump` non-null; PreRender
  juga shadow manager + world vertical line. Seed
  berikutnya: attach plugin skin/hanim di engine +
  atomic fabrikasi, atau pensiunkan lane.
- **Cutscene LoadEverything/RemoveEverything (4)**:
  player/info seed membantu, tapi LoadInitialPeds/
  Weapons, ClearExcitingStuffFromArea (sektor world),
  DrasticTidyUpMemory belum ter-seed — mungkin tetap
  crash, ukur dulu rerun ini.
- **BuildCutscenePlayer/LoadCutsceneData/preload/
  postload/overlay/loading**: seed di atas menyasar
  akar null-nya, tapi RebuildPlayerIfNeeded/
  RebuildCutscenePlayer (clothes), LoadAllRequestedModels
  (list streaming), MakePlayerSafe(safe=true: fire/
  explosion/projectile manager) bisa crash lebih dalam.
  Kalau rerun masih crash, breadcrumb stderr per entry
  melokalisasi; jangan klaim dari dokumen ini.

## Catatan integrator

- Rerun `animation_wave15` penuh; target kasar
  12+7+~20+11 case, jangan klaim verified dari sini.
- Sandbox menulis file fabrikasi di dir app/TMPDIR
  (`anim61/`) dan `chdir` sementara per entry file;
  cwd dipulihkan sesudah tiap call.
- Global baru menambah snapshot compare (infoForModel
  10KB + ptrs 3,2KB per run) — awasi elapsed.
- Fix `m_fOriginalAngle` -10000 perlu slice object/
  integrator; sesudah itu cutscene_5/6 diharapkan lolos
  tanpa perubahan fixture.
