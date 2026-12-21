# Batch60 ANIMATION — triase crash wave15

Basis: HEAD `f99ea01`, hasil batch59
`animation_wave15.jsonl`: 636 case, 549 pass / 79 crash /
8 fail. Edit hanya `test_wave15_anim.cpp` (seed/varian) +
file ini. Tanpa perangkat/commit/source. Semua fix di
bawah BELUM TERBUKTI sampai rerun A/B integrator;
syntax-check host `g++ -fsyntax-only` lolos.

Peta crash/fail per keluarga (TERAMATI dari jsonl):
manager crash 13, cutscene crash 35 + fail 4, heap
crash 12, ikchain crash 5, ikmanager crash 14 + fail 2,
bonenode fail 2.

## Fix seed yang sudah diterapkan (target 19 crash + 4 fail)

1. **Heap bins `_v` (heap_1_v/7_v/8_v crash, base pass)** —
   akar TERAMATI dari kode: `enrich` seed-9 hanya me-wire
   1 dari 64 bin CommonSize; `GetSizeOfHoles`/
   `IntegrityCheck`/`Malloc` me-walk 64 bin dan deref
   `m_startBlock.m_pNextFreeBlock` null di 63 bin kosong.
   Sekarang 64 bin di-wire (`m_size=(i+1)*0x10`).
   Ini juga akar `Move*_v`: `AppendFreeBlocks` memfile
   blok bebas ke bin `CommonIndex(size)` yang kosong.
2. **Heap move (heap_2/9/10/11, kedua lane)** — layout lama
   satu blok bebas raksasa: arg bebas base `MoveHeapBlock`
   node chain aux yang `NextBlock`-nya jatuh ke view
   identity-matrix (`AppendFreeBlocks` lalu
   `RemoveHeapFreeBlock` byte matriks). Lane fragmentasi
   baru di `runOne`: A alloc 0x40 @0, B hole bebas 0x80
   @0x58, C alloc 0x40 @0xF0, D bebas @0x148, end
   @0x1FE8; arg bebas selalu B. `MoveMemory(ptr,ptr2,align)`:
   `*ptr2` kini di dalam blok (dulu `fx.str` → offset
   liar → memcpy ukuran liar) dan alignment kind `Y`
   (0x40, dulu iter 0/1).
3. **ParseHeap base (heap_12; `_v` empty-range pass)** —
   probe BELUM TERBUKTI: `ms_dirName` zeroed membuat
   `OpenFile("heap.txt")` gagal lalu `Write(null)` crash
   (INFERENSI dari `FileMgr.cpp`). Seed
   `/data/local/tmp/` khusus ParseHeap. Kalau rerun masih
   crash: pensiunkan base ke empty-range lane seperti
   `_v` (simbol sudah pass via `_v`, lane non-empty
   butuh dir writable perangkat yang terkonfirmasi).
4. **Ctor `_v` fail @96 (ikmanager_5_v/6_v,
   bonenode_4_v/5_v; base pass)** — `enrich` mengisi pool
   self sebelum ctor jalan, diff membandingkan sisa byte
   pool. Enrich seed-14/16 kini dilewati untuk C1/C2.
5. **delete[] interior fixture (sig6)** — pola sama 4x:
   `IKChain_c::Exit` base (ikchain_20; heap bone-array
   dulu enrich-only, kini kedua lane),
   `IKChainManager_c::Exit/Reset _v` (ikmanager_9_v/11_v;
   chain aktif enrich kini heap bone-array),
   `RemoveIKChain` base (ikmanager_10; arg chain heap
   bone-array), `CAnimManager::Shutdown _v`
   (manager_61_v; store anim-cache enrich kini malloc,
   dulu interior aux).
6. **Cutscene asimetris** — `SetupLighting` base
   (cutscene_46): fake `pAmbient/pDirect` dipindah dari
   enrich ke `seedGlobals` (kedua lane).
   `SetupCutsceneToStart _v` (cutscene_39_v; base pass):
   masuk daftar empty-state enrich seperti
   Finish/Skip/Load*.

## Sisa crash 60 + fail 4 (proposal, belum disentuh)

- **Manager file/stream 12** (29 CreateAssociations
  4-arg, 56 Initialise, 57/58 LoadAnimFile, 59
  LoadAnimFiles, 60 ReadAnimAssociationDefinitions;
  x2 lane): butuh model file/stream nyata (RwStream isi
  nol, `ms_dirName` kosong, daftar definisi fabrikasi).
  Urutan: 60/56 dulu (baca definisi dari file teks —
  seed file fixture di dir writable + `ms_dirName`),
  lalu 58/59, 57 (stream 4.004B) terakhir. Bergantung
  hasil probe ParseHeap soal dir writable.
- **Cutscene 33 crash**: cluster live-state
  (LoadCutsceneData*/preload/overlay/postload/loading,
  Finish/Skip, Load/RemoveEverything, CreateCutsceneObject,
  AttachObjectToBone, BuildCutscenePlayer, PreRender,
  dtor CCutsceneObject x2 lane, SetModelIndex/
  DeleteCutsceneData/RemoveCutscenePlayer base-only).
  Badan memanggil streaming/clothes/player
  (`FindPlayerPed`, `CStreaming_*` — global streaming
  tidak ter-seed sama sekali; asimetris base-only
  INFERENSI order-dependent dari mutasi global tak
  ter-restore antar-case). Fix berikutnya: daftarkan +
  seed global streaming (`ms_aInfoForModel` dkk) dan
  player ped di `g_globals`, mulai dari yang kecil
  (BuildCutscenePlayer 68B, AttachObjectToBone 72B,
  LoadCutsceneData 112B) sesuai batch59-next.
- **Cutscene ctor fail 4** (cutscene_5/6 x2 lane, diff
  self @445=0x1BD orig=40 rev=00): dugaan source, bukan
  seed — byte flag `m_nFlags` di
  `source/game/Buildings/Building.cpp`
  `CCutsceneObject::CCutsceneObject` (bStreamingDontDelete/
  bLightObject bit mapping). Proposal source (di luar
  izin slice ini): cek bitfield vs disasm ctor, perbaiki
  urutan/bit flag; jangan sesuaikan fixture.
- **IKChain 4** (SetupBones 16, Update 23; x2 lane):
  butuh bone-node pool + interp frame hidup dari
  `g_boneNodeMan` dan ped ber-clump skinned; seed
  sekarang node fabrikasi tanpa parent/child nyata.
- **IKManager 11** (AbortLookAt 14, AbortPointArm 15
  base-only; CanAccept 16, CanAcceptLookAt 17, LookAt
  18, PointArm 19 x2 lane; Update 20 `_v`): Abort*
  tanpa null-check manager (quirk orig) — poke
  secondary[5] enrich tampaknya tidak terbaca
  `GetTaskSecondary` (offset slot BELUM TERBUKTI) atau
  `GetTaskAtSlot` crash di mgr fabrikasi zeroed.
  CanAccept* crash di `CPed::IsAlive`/
  `CEntity::GetIsOnScreen` ped fabrikasi meski health
  ter-seed `_v`. Fix berikutnya: verifikasi offset
  task-manager/secondary dari disasm, seed state ped
  hidup (state/health/rendered) di `seedEntity`, dan
  untuk Update `_v` chain aktif slot-0 memanggil
  `UpdateRpHAnim` ped fabrikasi — seed scan-code
  `CWorld::ms_nCurrentScanCode` (belum di g_globals)
  atau pensiunkan `_v` Update ke slot tak-match
  (simbol sudah pass base; jangan veto).

## Catatan integrator

- Rerun `animation_wave15` penuh untuk mengukur 19+4
  target di atas; jangan klaim verified dari dokumen ini.
- Kalau probe ParseHeap gagal, pensiunkan base-nya
  (poin 3) — jangan biarkan crash veto berulang.
- Simbol Animation sisa reversed menurut batch59-next
  (22) sebagian besar di cluster manager-file + cutscene
  di atas; heap 4 (MoveHeapBlock/WhereShouldMemoryMove/
  MoveMemory x2) adalah target pass terdekat slice ini.
