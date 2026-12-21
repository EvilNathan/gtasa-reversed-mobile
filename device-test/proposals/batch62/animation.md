# Batch62 ANIMATION — sentinel -1001, pool byteMap, pola UpdateEf, skin clump

Basis: HEAD `67acde9`, hasil batch61
`animation_wave15.jsonl`: 636 case, 588 pass / 44 crash /
4 fail. Edit hanya `test_wave15_anim.cpp`,
`source/game/Objects/Object.cpp`, file ini. Tanpa
perangkat/commit. Semua di bawah BELUM TERBUKTI sampai
rerun A/B integrator; syntax-check host
`g++ -fsyntax-only` lolos.

Sisa batch61: manager 7 crash, cutscene 24 crash + 4 fail,
heap 6, ikchain 4, ikmanager 3.

## Fix yang sudah diterapkan

1. **Cutscene ctor fail 4 → source fix** — akar TERAMATI
   dari dua diff: batch60 first-diff @445 orig=40 rev=00
   (rev -1000.0f = `00 00 7A C4`), batch61 @446 orig=7a
   rev=1c (rev -10000.0f = `00 40 1C C6`, byte 444–445
   cocok). Jadi float orig = `00 40 7A C4` = **-1001.0f**
   (sentinel tepat di bawah ambang `>-1000` di Object.cpp;
   fix batch61 -10000 salah arah). `CObject::Init`
   sekarang -1001.0f. Target cutscene_5/6 x2.
2. **Pensiun veto manager_56 base** — base crash, `_v`
   pass. Akar BELUM TERBUKTI: callee Initialise
   (ReadAnimAssociationDefinitions manager_60,
   RegisterAnimBlock manager_41) pass kedua lane, cache
   Init menimpa state-nya sendiri. Lane base di-`#if 0`,
   klaim ditanggung `_v`. Case aktif 636→635.
3. **ikmanager_20_v: bug pola fixture** — enrich mencari
   `"16IKChainManager_c6UpdateEv"` padahal simbolnya
   `...6UpdateEf` (arg float), jadi slot-7 tak pernah
   terpasang dan chain slot-0 tetap Update → crash.
   TERAMATI. Pola diperbaiki; simbol sudah `verified`
   (base), ini membersihkan veto rerun.
4. **CreateCutsceneObject (2)** — akar TERAMATI source:
   pool fabrikasi byteMap=0 = semua slot terpakai,
   `CObject::operator new` scan 16 slot → nullptr →
   ctor di nullptr. Khusus entry ini byteMap=0x80
   (free = byteMap<0). Lane dtor tak disentuh.
5. **LookAt (2)** — tanpa task existing ia membuat task
   (ctor + AddIKChainTask di manager palsu) dan crash.
   Seed task slot-0 existing, priority byte +0x6D=100
   mengalahkan arg priority → lane early-return
   existing-task (offset array task manager+0x10
   TERAMATI TaskSimpleIKManager.h). Pelemahan jujur:
   jalur buat-task tak ter-cover.
6. **Skin clump (SetupBones 2 + IKChain Update 2 +
   AttachObjectToBone 2)** — ketiganya deref hierarki
   HAnim dari skin clump unchecked; clump fixture tak
   punya atomic → null (TERAMATI source). Sekarang:
   `RpSkinPluginAttach` + `RpAtomicCreate` +
   `RpClumpAddAtomic` + `RpSkinAtomicSetHAnimHierarchy`
   ke hierarki view aux (nodeID 1/2, matrix array
   identitas), pool bone-node di-seed kedua lane (base
   kosong: GetBoneNode nullptr). SetupBones effector
   diganti 2 (Spine)→pivot 1 (Pelvis), satu node berhenti
   di parent; was effector=iter, iter0 tag-0 jalan
   melewati root (parent -1 ≠ pivot) ke frameData[-1].
   IKChain Update `m_updateTarget=0` (lane retarget
   masuk CPed_GetBonePosition di ped palsu).

## Ekspektasi rerun (BELUM TERBUKTI)

- Case: 635 aktif, target 603 pass / 32 crash / 0 fail
  (dari 588/44/4 di 636).
- Plafon klaim baru **+8 simbol**: CCutsceneObject C1+C2,
  CAnimManager::Initialise, CreateCutsceneObject, LookAt,
  SetupBones, IKChain_c::Update, AttachObjectToBone.
  IKChainManager_c::Update sudah verified, bukan klaim
  baru. Risiko terbesar: fabrikasi atomic/skin (plugin
  attach berulang, AddAtomic ke clump fixture) — kalau
  crash tetap, 6 case skin-clump yang gugur, sisanya
  independen.

## Sisa frontier (32 crash, tak disentuh)

- **Manager LoadAnimFile stream/nama/LoadAnimFiles (6)**:
  ketiganya crash di jalur ANP2 yang sama padahal
  payload fabrikasi sesuai parser source (ANP2, blok
  "test", 1 anim/1 sequence type-2/1 keyframe) dan
  ReadAnimAssociationDefinitions sandbox pass. Akar
  BELUM TERBUKTI (kandidat: RwStreamReadInt32/stream
  module, hierarki seed ms_aAnimations[0] ditimpa).
  Butuh breadcrumb per-side dari rerun.
- **Cutscene live-state (20)**: BuildCutscenePlayer,
  Finish/Skip, LoadCutsceneData+preload/loading/
  overlay/postload, LoadEverything/RemoveEverything —
  tanpa jalur kosong; semua masuk streaming/clothes/
  world/MakePlayerSafe di ped palsu (TERAMATI source).
  Butuh live state nyata atau pensiun lane; jangan
  seed membabi buta.
- **Heap WhereShould/MoveMemory x2 (6)**: layout
  batch61 (tetangga alloc, tanpa tetangga bebas →
  early-out nullptr menurut source) tetap crash kedua
  lane, sedangkan MoveHeapBlock layout sama pass.
  Akar BELUM TERBUKTI; lane dipertahankan sebagai
  sinyal, bukan dipensiunkan (tak ada lane pass, pensiun
  tak membuka klaim).

## Catatan integrator

- Rerun `animation_wave15` penuh (635 case).
- Object.cpp -1001 juga menyentuh ctor CObject lain di
  wave lain — awasi regresi diff @0x1BC di sana
  (seharusnya justru sembuh bila ada).
- Atomic fabrikasi bocor per run (tak di-destroy,
  pola sama dengan store cache enrich); clump snapshot
  membandingkan pointer atomic sebagai foreign marker.
