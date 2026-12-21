# Batch63 ANIMATION — pensiun manager_56, prev heap, pool/streaming, CreateInstance, sudut IK

Basis: HEAD `88871f5`, hasil batch62
`animation_wave15.jsonl`: 636 case, 599 pass / 34 crash /
3 fail. Edit hanya `test_wave15_anim.cpp` dan file ini;
source animation tidak diubah (akar yang ditemukan semua
di fixture/adapter). Tanpa perangkat/commit. Semua di
bawah BELUM TERBUKTI sampai rerun A/B integrator;
syntax-check host `g++ -fsyntax-only` lolos.

Sisa batch62: manager 6 crash + 1 fail, cutscene 22 crash,
heap 6 crash, ikchain 2 fail.

## Fix yang sudah diterapkan

1. **manager_56 fail → pensiun yang benar** — akar
   TERAMATI: batch62 memagari base lane dengan `#if 0`,
   tapi pemindaian case integrator tetap membaca teksnya,
   jadi case jalan sebagai `case symbol missing`. Teks
   case base sekarang dihapus total (pola pensiun hud);
   klaim Initialise ditanggung `_v` yang pass batch62.
   Case 636→635 sebelum varian baru.
2. **Heap WhereShould/MoveMemory x2 (6 crash)** — layout
   batch61 (A alloc, C alloc bersebelahan, B hole, D free)
   tetap crash kedua lane sedangkan MoveHeapBlock(B,A) di
   layout sama pass. Rev `WhereShouldMemoryMove` menjaga
   `prev && !prev->isAllocated`; A adalah satu-satunya
   blok ber-`m_pPrevBlock` null. INFERENSI: orig deref
   prev tanpa cek null. Khusus entry WhereShould/
   MoveMemory, A diberi prev alloc palsu di aux sehingga
   early-out tanpa tetangga bebas tercapai di kedua lane.
   MoveHeapBlock tidak disentuh (pass; Free(A) tak boleh
   berubah di bawahnya). Pelemahan jujur: jalur pindah
   tetap hanya ter-cover MoveHeapBlock.
3. **ikchain_23 fail x2** — diff aux @896 = interp frame
   q.x hasil BlendKeyframe, orig=98 rev=5b, di luar lane
   near-miss 1e-5. Dengan speed 1 dan limit ±1 derajat,
   sudut quat hasil blend ±0,5 derajat: `acosf`/`sinf`
   cache slerp (polinomial inline orig vs libm rev,
   TERAMATI catatan RtSlerp.h) teramplifikasi skala
   `1/sin(omega)`. INFERENSI akar numerik, bukan logika.
   Khusus Update: speed node 30, limit ±90, jalur
   Update/Move/Blend sama di sudut ±15 derajat yang
   well-conditioned. Varian baru `bonenode_11_w`:
   BlendKeyframe standalone selama ini identity→identity
   (pass trivial); sekarang quat keyframe 30 derajat
   melawan interp identity, slerp benar-benar jalan.
4. **Pool + streaming list kosong ter-seed** — akar
   TERAMATI source: `Finish/SkipCutscene` →
   MakePlayerSafe(false) → SetAllCarsCanBeDamaged
   berjalan di vehicle pool yang tak terdaftar (orig
   .data vs rev null); `LoadEverything` → RequestModel
   model 7/334/345/346 slot mi null + AddToList ke
   requested-list sentinel tak ter-seed;
   `CreateCutsceneObject` → AddRef txd pool +
   AddEntity rwObjectInstances. Sekarang terdaftar dan
   di-seed kosong/deterministik: vehicle/ped/txd pool
   (slot txd 0 nyata), sentinel loaded/requested
   streaming (4 entry terakhir dari 26316, indeks int16
   relatif ms_pArrayBase), counter streaming,
   ms_rwObjectInstances (4 sentinel + 2 free link), slot
   mi 7/280–284/334/345/346/523/596–599 (StreamCopModels
   ikut request cop/cop-car), dan vtable mi khusus slot
   15 GetAnimFileIndex = -1 (stub generik 0 membuat
   RequestModel rekursi ke model IFP).
5. **CreateCutsceneObject (2 crash)** — byteMap batch62
   saja tak cukup. Rantai TERAMATI source: ctor
   meninggalkan m_pRwObject null, SetModelIndex virtual →
   CreateRwObject → CreateInstance mi (slot vtable 11,
   stub generik nullptr) → `IsClump(nullptr)` deref byte
   0 tanpa cek null di kedua lane. Khusus entry ini slot
   11 diarahkan mengembalikan clump fixture sebagai
   rwCLUMP nyata (type byte 2) berisi satu atomic
   bergeometri flags 0x208 (short-circuit uji day/night
   IsCBPCPipelineAttached). State AddRef/AddEntity dari
   poin 4. Risiko terbesar batch ini: RpAnimBlendClumpInit
   nonskin + GetPipelineID di atomic fabrikasi; kalau
   crash tetap, 2 case ini yang gugur, sisanya independen.
6. **Manager load (6 crash) → varian diagnostik** — akar
   BELUM TERBUKTI: ketiga entry crash di jalur ANP2 yang
   sama padahal payload sesuai parser source dan
   ReadAnimAssociationDefinitions sandbox pass. Varian
   baru `manager_57_w/x/y` (mode payload: numAnims 0 /
   0 sequence / sequence type 0 tanpa alokasi keyframe)
   plus breadcrumb stderr sebelum/sesudah RwStreamOpen
   untuk melokalisasi crash di stream-open vs parser.
   Base/_v dipertahankan sebagai sinyal.

## Ekspektasi rerun (BELUM TERBUKTI)

- Case: 639 aktif (636 − 1 pensiun + 4 varian), target
  616 pass / 23 crash / 0 fail (dari 599/34/3 di 636).
  Postload/loading bisa ikut sembuh dari seeding
  pool/streaming — bonus, tidak dihitung target.
- Plafon klaim baru **+9 simbol**: CAnimManager::
  Initialise (veto base hilang), WhereShouldMemoryMove,
  MoveMemory x2, IKChain_c::Update, FinishCutscene,
  SkipCutscene, CreateCutsceneObject,
  LoadEverythingBecauseCutsceneDeletedAllOfIt.
  BlendKeyframe sudah pass sebelumnya, bukan klaim baru.

## Sisa frontier (23 crash target, tak disentuh selain poin 6)

- **Manager LoadAnimFile stream/nama/LoadAnimFiles (6) +
  varian diagnostik (3)**: menunggu hasil varian +
  breadcrumb rerun untuk akar per-side.
- **Cutscene live-state (14)**: BuildCutscenePlayer dan
  LoadCutsceneData masuk clothes/streaming
  (ConstructPedModel/CreateSkinnedClump, txd pool model
  pemain), overlay/preload masuk MakePlayerSafe(true)
  (fire/explosion/projectile/task) + streaming zones,
  RemoveEverything masuk world/colstore/radar/drastic
  tidy, postload/loading dangkal tapi akar crash-nya
  belum terbukti (kandidat RwStreamOpen filename /
  ClearPlayerCrimes). Butuh live state nyata bertahap;
  jangan seed membabi buta.

## Catatan integrator

- Rerun `animation_wave15` penuh (639 case); cases.inc
  wajib regen (pensiun manager_56 + 4 varian baru).
- Global baru mengubah ukuran snapshot globals semua
  case dan sentinel streaming/slot mi >400 ditulis ke
  array asli di luar snapshot (di-reseed tiap run) —
  awasi regresi diff globals di case yang sebelumnya
  pass.
- Tangkap stderr manager_57*: breadcrumb `stream-open
  modeN` / `stream=<ptr>` membedakan crash RwStreamOpen
  vs parser ANP2; pola pass/crash _w/_x/_y menunjuk
  tahap parser yang crash.
- Atomic/clump fabrikasi Create bocor per run (pola sama
  skin-clump batch62); snapshot membandingkan pointer
  atomic sebagai foreign marker.
