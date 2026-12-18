# Proposal adapter A/B — CAnimManager + CAnimBlendAssocGroup + CAnimatedBuilding

Worker 1/10, slice GAME/OTHER + ANIMATION. Draft pendamping:
`01-anim-manager.cpp` (belum masuk build; integrasi = pindah ke
`device-test/native/tests/` + regenerasi `cases.inc` oleh integrator).

## Ringkasan

50 fungsi ledger (subsystem Animation, status `reversed`, belum
`verified`): **35 bisa A/B langsung** dengan fixture global kembar,
**13 parsial** (sebagian cabang / butuh state tambahan), **2 tidak
bisa** terisolasi (butuh file IFP + RW engine / model clump nyata).

Kunci yang membuat mayoritas bisa: hampir semua fungsi kelompok ini
hanya membaca/menulis **static state CAnimManager** dan struct kecil
ber-layout DWARF yang sudah terdokumentasi di header source. Static
original ada di `libGTASA.so`, static reversed ada sebagai `rev_*` di
`libdtrev.so`; adapter me-resolve keduanya per sisi
(`c.origFn`/`c.revFn`, pola wave7 yang sudah men-seed
`ms_aAnimBlocks`/`ms_numAnimBlocks`/`ms_aAnimAssocGroups` dengan cara
yang sama), men-seed isi identik, memanggil fungsi tiap sisi, lalu
membandingkan hasil + snapshot global dengan pointer dinormalisasi
ke indeks. Fork-per-case dari framework mengisolasi mutasi global
dan crash. Tidak perlu data `/sdcard/GTASA` untuk 35+13 fungsi;
cache hanya relevan untuk 2 fungsi file (lihat bawah).

Catatan cakupan: ledger juga punya `CAnimManager::Initialise` +
`ReadAnimAssociationDefinitions` (subsystem Core/Math) dan 4
`SwapEndianness<CIFF*>` (class kosong) — di luar 50 fungsi tugas ini,
tidak diklasifikasi di sini. `strcmpIgnoringDigits`
(AnimBlendAssocGroup.cpp, bukan baris ledger kelompok ini) juga di
luar cakupan, tapi trivially bisa A/B murni bila integrator mau.

## Daftar fungsi (ledger, status != verified)

### CAnimBlendAssocGroup (15) — source/game/Animation/AnimBlendAssocGroup.{h,cpp}

| Addr | Fungsi | Kelas |
|---|---|---|
| 0x460C28 | `CAnimBlendAssocGroup()` C1 | bisa |
| 0x460C28 | `CAnimBlendAssocGroup()` C2 | bisa |
| 0x460C3C | `~CAnimBlendAssocGroup()` D1 | bisa |
| 0x460C3C | `~CAnimBlendAssocGroup()` D2 | bisa |
| 0x460C9C | `DestroyAssociations()` | bisa |
| 0x460DE0 | `CreateAssociations(const char*)` | parsial |
| 0x460FAC | `CreateAssociations(const char*,const char*,const char*,int)` | parsial |
| 0x46120C | `CreateAssociations(const char*,RpClump*)` | bisa |
| 0x461380 | `CreateAssociations(const char*,RpClump*,const char**,int)` | bisa |
| 0x461508 | `InitEmptyAssociations(RpClump*)` | bisa |
| 0x461574 | `GetAnimation(const char*)` | bisa |
| 0x4615D4 | `GetAnimation(unsigned int)` | bisa |
| 0x4615E8 | `CopyAnimation(const char*)` | bisa |
| 0x461670 | `CopyAnimation(unsigned int)` | bisa |
| 0x4616C4 | `GetAnimationId(const char*)` | bisa |

### CAnimManager (31) — source/game/Animation/AnimManager.{h,cpp}

| Addr | Fungsi | Kelas |
|---|---|---|
| 0x466668 | `Shutdown()` | parsial |
| 0x466740 | `UncompressAnimation(CAnimBlendHierarchy*)` | parsial |
| 0x4668AC | `RemoveFromUncompressedCache(CAnimBlendHierarchy*)` | bisa |
| 0x4668F0 | `GetAnimationBlock(const char*)` | bisa |
| 0x46695C | `GetAnimationBlockIndex(const char*)` | bisa |
| 0x4669DC | `GetFirstAssocGroup(const char*)` | bisa |
| 0x466A3C | `GetAnimation(const char*,const CAnimBlock*)` | bisa |
| 0x466AA4 | `GetAnimation(unsigned int,const CAnimBlock*)` | bisa |
| 0x466AF0 | `GetAnimGroupName(AssocGroupId)` | bisa |
| 0x466B04 | `GetAnimBlockName(AssocGroupId)` | bisa |
| 0x466B1C | `CreateAnimAssociation(AssocGroupId,AnimationId)` | bisa |
| 0x466B34 | `GetAnimAssociation(AssocGroupId,AnimationId)` | bisa |
| 0x466B4C | `GetAnimAssociation(AssocGroupId,const char*)` | bisa |
| 0x466B64 | `AddAnimation(RpClump*,AssocGroupId,AnimationId)` | parsial |
| 0x466C14 | `AddAnimation(RpClump*,CAnimBlendHierarchy*,int)` | parsial |
| 0x466CE0 | `AddAnimationAndSync(RpClump*,CAnimBlendAssociation*,AssocGroupId,AnimationId)` | parsial |
| 0x466D8C | `BlendAnimation(RpClump*,CAnimBlendHierarchy*,int,float)` | parsial |
| 0x466F3C | `BlendAnimation(RpClump*,AssocGroupId,AnimationId,float)` | parsial |
| 0x46719C | `LoadAnimFiles()` | tidak |
| 0x46729C | `LoadAnimFile(const char*)` | tidak |
| 0x467328 | `CreateAnimAssocGroups()` | parsial |
| 0x467500 | `AddAnimAssocDefinition(const char*,const char*,uint,uint,AnimDescriptor*)` | bisa |
| 0x46763C | `AddAnimToAssocDefinition(AnimAssocDefinition*,const char*)` | bisa |
| 0x467650 | `RegisterAnimBlock(const char*)` | bisa |
| 0x46776C | `LoadAnimFile(RwStream*,bool,const char(*)[32])` | parsial |
| 0x468710 | `RemoveLastAnimFile()` | bisa |
| 0x4687D4 | `RemoveAnimBlock(int)` | bisa |
| 0x4688B4 | `AddAnimBlockRef(int)` | bisa |
| 0x4688D4 | `RemoveAnimBlockRef(int)` | bisa |
| 0x4688F4 | `RemoveAnimBlockRefWithoutDelete(int)` | bisa |
| 0x468914 | `GetNumRefsToAnimBlock(int)` | bisa |

### CAnimatedBuilding (4) — source/game/Buildings/Building.{h,cpp}

| Addr | Fungsi | Kelas |
|---|---|---|
| 0x33AC6C | `PreRender()` | parsial |
| 0x33ACB0 | `~CAnimatedBuilding()` D0 | parsial |
| 0x33AD28 | `ProcessControl()` | bisa |
| 0x33AD2C | `ProcessCollision()` | bisa |

## Layout & global yang dipakai fixture (TERAMATI dari header source)

- `CAnimBlock` 0x20: name[16]@0, loaded@0x10, numRefs i16@0x12,
  animIndex@0x14, numAnims@0x18, firstAssocGroup@0x1C.
- `CAnimBlendHierarchy` 0x28: hashKey@0, sequences*@8,
  numSequences i16@0x10, isCompressed@0x12, runCompressed@0x13,
  animBlock@0x14, totalTime f32@0x18, link*@0x20.
- `CAnimBlendAssocGroup` 0x20: pAnimBlock@0, aAssociationArray@8,
  numAssociations@0x10, idOffset@0x14, grpId@0x18, pad@0x1C
  (ctor tidak menulis pad — sentinel harus tetap).
- `CAnimBlendStaticAssociation` 0x20: vptr@0, numNodes i16@8
  (ctor default tidak menginisialisasi — quirk), animId@0xA,
  animGrp@0xC, bitsFlag@0xE, sequences**@0x10, hierarchy*@0x18.
- `CAnimBlendAssociation` 0x60: vptr@0, list@8, numNodes@0x18,
  animGrp@0x1A, nodes*@0x20, hierarchy*@0x28, blendAmount@0x30,
  blendDelta@0x34, currentTime@0x38, speed@0x3C, timeStep@0x40,
  animId@0x44, bitsFlag@0x46, cbType@0x48, cb@0x50 + cbData@0x58
  (copy ctor membiarkan cb/cbData tak terinisialisasi — mask).
- `CAnimBlendSequence` 0x10: hash/boneTag@0, bitsFlag u16@4,
  numKeyFrames i16@6, keyFrames*@8. Flag 0x10 = match by boneTag,
  0x2 = translation, 0x8 = shared keyframe block.
- `AnimAssocDefinition` 0x38: pName[16]@0, pBlockName[16]@0x10,
  associatedClumpId@0x20, numReqAnims@0x24, aReqAnims@0x28,
  aAnimDesc@0x30.
- Static CAnimManager (mangled untuk resolve dua sisi):
  `ms_aAnimBlocks[180]`, `ms_aAnimations[2500]`,
  `ms_numAnimations`, `ms_numAnimBlocks`, `ms_aAnimAssocGroups`
  (pointer), `ms_aAnimAssocDefinitions[145]`,
  `ms_numAnimAssocDefinitions`, `ms_animCache` (CLinkList 0x68:
  4 sentinel link 0x18 + store*@0x60), plus global `ClumpOffset`
  (int32, offset CAnimBlendClumpData* di dalam RpClump).
- `CAnimBlendClumpData` 0x28: list sentinel@0, numBones@0x10,
  velocity*@0x18, frameData*@0x20; `AnimBlendFrameData` 0x20:
  Flags@0, posn@4, pFrame@0x10, boneTag@0x18.
- `CAnimatedBuilding` = CEntity 0x60: m_pRwObject@0x20,
  m_nFlags@0x28 (bIsInSafePosition = bit 5).

Alokasi: `CMemoryMgr::Malloc/MallocAlign/Free/FreeAlign` di kedua
sisi bermuara ke libc malloc/free (MemoryMgr.cpp TERAMATI), jadi
node array hasil Copy/Add/Blend aman dibandingkan isinya dan
di-leak di child fork. `new CAnimBlendStaticAssociation[n]` /
`delete[]` selalu berpasangan di sisi yang sama bila array dibuat
oleh `CreateAssociations` sisi itu — jangan `delete[]` array
fabrikasi adapter (malloc) lewat DestroyAssociations/D1/D2.

## Rancangan fixture konkret

Satu struct `Side` per sisi (orig/rev), di-seed ulang sebelum tiap
panggilan (pola resetSide wave7):

1. Resolve global: 8 static CAnimManager + `ClumpOffset`.
   TODO integrator: pastikan simbol data reversed memang ter-prefix
   `rev_` di libdtrev (wave7/9/10/11 sudah me-resolve
   ms_aAnimBlocks/ms_aAnimAssocGroups dua sisi, jadi ya untuk yang
   itu; ms_aAnimations/ms_animCache/ms_aAnimAssocDefinitions/
   ClumpOffset belum pernah di-resolve adapter — verifikasi saat
   integrasi, `pair()` gagal = case tercatat gagal, bukan crash).
2. Seed blok: [0]="ped" loaded=1 numRefs=2 animIndex=0 numAnims=3
   firstAssocGroup=0; [1]="beach" loaded=1 numRefs=0 animIndex=3
   numAnims=2; [2]="empty" loaded=0 numAnims=0. ms_numAnimBlocks=3.
   Sisa array di-nol-kan (180*0x20) supaya RegisterAnimBlock
   deterministik (quirk: loaded/numRefs/animIndex blok baru tidak
   ditulis — nilai seed harus sama dua sisi).
3. Seed hierarchy ms_aAnimations[0..4]: hashKey =
   CKeyGen::GetUppercaseKey("WALK"/"RUN"/"IDLE"/"LIE"/"SIT")
   (hitung sekali via salah satu sisi), numSequences=2,
   isCompressed=0, runCompressed=0, animBlock=0/1, totalTime=1.0,
   link=nullptr, sequences -> array sequence fabrikasi per sisi
   (2 sequence: flag 0x13 = rot|trans|boneTag, boneTag 0/1,
   numKeyFrames=2, keyFrames -> buffer uncompressed stride 0x20:
   quat identitas, deltaTime 0.5/0.5, trans 0). Sisa 2500
   hierarchy di-nol-kan secukupnya (yang disentuh saja; jangan
   memset 2500*0x28 tiap iterasi bila tidak perlu — tapi aman).
4. Seed definisi: [0] group "default" block "ped" clumpId=-1
   numReqAnims=3 aReqAnims -> {"WALK","RUN",""} aAnimDesc ->
   descriptor fabrikasi {id 0/1/2, flags 0x2/0x0/0x10};
   [1] "beachgrp"/"beach"/-1/2; [2..117] nama kosong kecuali
   beberapa pBlockName "ped" untuk GetFirstAssocGroup (first match
   menang; hanya 118 pertama yang dicari — quirk);
   ms_numAnimAssocDefinitions=2 untuk AddAnimAssocDefinition
   (scan mulai dari indeks itu mencari pName kosong), atau 118
   untuk CreateAnimAssocGroups. JANGAN mengandalkan isi .data
   bawaan (118 definisi) — seed eksplisit dua sisi.
5. Seed assoc groups: ms_aAnimAssocGroups -> array fabrikasi
   4 group per sisi. Group 0: pAnimBlock=&blocks[0],
   aAssociationArray -> 3 static association fabrikasi
   (numNodes=2, animId=0..2, animGrp=0, bitsFlag bervariasi,
   sequences -> array pointer ke sequence hierarchy terkait,
   hierarchy=&anims[i]), numAssociations=3, idOffset=0, grpId=0.
   Group 1 serupa idOffset=100 (uji GetAnimation(uint) offset).
6. Fake clump (untuk Create/Add/Blend/InitEmpty): buffer 0x200,
   set `ClumpOffset`=0x80 dua sisi, di clump+0x80 taruh pointer ke
   CAnimBlendClumpData fabrikasi (list kosong pNext=pPrev=nullptr,
   numBones=2, frameData -> 2 AnimBlendFrameData boneTag 0/1).
   Sequence flag 0x10 membuat Init match via
   RpAnimBlendClumpFindBone (hanya baca boneTag frameData) —
   tidak perlu atomic/skin/frame name. Alternatif clump=nullptr:
   StaticAssociation::Init hanya menyimpan hierarchy (tapi
   numNodes tetap tak terinisialisasi; dan nama tak dikenal di
   Create 4-arg menghasilkan hierarchy=nullptr yang aman hanya
   dengan clump null — dengan clump non-null Init men-deref
   hierarchy null = crash dua sisi).
7. Fake cache: ms_animCache sentinel di-seed sebagai list kosong
   (firstLink.next=&lastLink dst) + store -> array CLink fabrikasi
   50; untuk RemoveFromUncompressedCache/Uncompress cabang
   move-to-front, bangun 3 link terpakai + hier.link menunjuk
   link tengah.
8. Perbandingan: return pointer dinormalisasi (indeks blok/
   hierarchy/group/static-assoc, atau offset dari base array),
   struct dibandingkan per field dengan mask vptr, pad tak
   terinisialisasi (group pad@0x1C, assoc pad@0x1C/0x4C,
   cb/cbData@0x50), dan pointer antar-sisi (nodes/sequences/
   hierarchy/list link -> indeks/offset; list link hasil
   Add/Blend: pNext/pPrev sebagai offset dari sentinel clumpData
   atau dari assoc fabrikasi yang sudah ada).

## Klasifikasi + alasan teknis per kelompok

### Bisa langsung (35)

- **AssocGroup ctor/Destroy/Get/Copy (13)**: murni struct + array
  fabrikasi. CopyAnimation: UncompressAnimation jadi no-op bila
  hierarchy isCompressed=0 & link=nullptr (atau runCompressed=1 &
  totalTime!=0); copy ctor mengalokasi node via MallocAlign (libc)
  dan ReferenceAnimBlock menaikkan numRefs blok ter-seed — semua
  teramati dua sisi. GetAnimation(uint)/CopyAnimation(uint) hanya
  indeks dalam rentang: animId < idOffset wrap unsigned = baca
  jauh di luar array (crash; jangan diuji). GetAnimation(name)/
  Copy(name)/GetAnimationId: hash lookup atas hierarchy fabrikasi,
  termasuk nama tak ada -> nullptr/0xFFFFFFFF.
- **CreateAssociations(block,clump) & (block,clump,names,num) &
  InitEmptyAssociations**: blok ter-seed + clump null/fake di atas.
  Nama kosong -> animId=-1; nama dikenal -> hierarchy dari
  GetAnimation; nama tak dikenal hanya dengan clump null.
- **Manager lookup/ref/definisi (18)**: GetAnimationBlock(Index)
  (case-insensitive, tak ada -> nullptr/-1), GetFirstAssocGroup
  (118 pertama saja), GetAnimation name/hash (blok fabrikasi;
  blok dengan numAnims=0 -> nullptr), GetAnimGroup/BlockName
  (indeks 0..144 saja; di luar = baca OOB, jangan uji),
  CreateAnimAssociation/GetAnimAssociation x2 (group ter-seed;
  Create = CopyAnimation), AddAnimAssocDefinition (nama <=15 char;
  lebih = strcpy overflow 16-byte field, jangan uji; alokasi
  aReqAnims dibandingkan isinya), AddAnimToAssocDefinition (slot
  kosong tersedia; penuh = jalan terus keluar array, jangan uji),
  RegisterAnimBlock (sudah ada + baru), Add/RemoveAnimBlockRef/
  WithoutDelete/GetNumRefs (indeks blok valid; wrap int16 bisa
  diuji di 32767), RemoveFromUncompressedCache (link null + link
  di tengah list fabrikasi).
- **RemoveLastAnimFile/RemoveAnimBlock**: hierarchy ter-seed
  numSequences=0/sequences=nullptr (Shutdown hierarchy =
  RemoveFromCache + delete[] nullptr + nol-kan), group ter-seed
  untuk RemoveAnimBlock. RemoveLastAnimFile wajib
  ms_numAnimBlocks>=1 (0 -> indeks -1 crash). Perhatikan quirk
  ms_numAnimations mundur ke animIndex blok terakhir.
- **CAnimatedBuilding::ProcessControl** (kosong) +
  **ProcessCollision** (set bit 5 @0x28): buffer 0x60 sentinel.

### Parsial (13)

- **CreateAssociations(blockName)** dan
  **CreateAssociations(block,animNames,modelNames,nameSize)**:
  cabang model-tidak-ditemukan bisa (seed CModelInfo kosong —
  TODO: verifikasi GetModelInfoFromHashKey/GetModelInfo aman
  dengan ms_modelInfoPtrs/ms_lastPositionSearched ter-seed nol
  dua sisi; belum terbukti di adapter mana pun), termasuk quirk
  last-match-wins + kompaksi array overload 4-arg dan delegasi
  modelNameData=nullptr. Cabang model ditemukan =
  InitFromModelInfo: vtable slot 11 CreateInstance clump nyata +
  RpAnimBlendClumpInit + strip skin + RpClumpDestroy — tidak bisa
  tanpa model/RW nyata. blockName tak terdaftar = deref
  m_pAnimBlock null, crash dua sisi (jangan uji).
- **UncompressAnimation**: cabang runCompressed (totalTime=0 ->
  CalcTotalTimeCompressed atas sequence compressed fabrikasi
  stride 0x10/0xA, delta int16) dan uncompressed move-to-front
  bisa langsung. Cabang compressed penuh (cache Insert +
  Hierarchy::Uncompress konversi keyframe + eviksi LRU saat 50
  link penuh -> RemoveUncompressedData hierarchy lain) fabrikasi
  mungkin tapi fixture berat dan rawan beda alokasi; mulai dari
  dua cabang pertama, tandai cabang compressed TODO.
- **AddAnimation x2 / AddAnimationAndSync / BlendAnimation x2**:
  fake clump + group/hierarchy ter-seed; Start/SyncAnimation ->
  SetCurrentTime -> Uncompress (no-op seperti Copy) +
  FindKeyFrame atas node ber-sequence fabrikasi (pola
  test_animation NodeFix). Cabang yang perlu fixture ekstra:
  sync flag 0x20 (asosiasi sync fabrikasi di list clump,
  totalTime>0 supaya pembagian SyncAnimation aman), blend-out
  asosiasi lama (list clump berisi assoc fabrikasi dengan
  bitsFlag/animId/animGrp/blendAmount bervariasi; matriks flag
  0x10/0x8000 overload group), found-existing (currentTime ==
  totalTime -> restart). Semua fabrikasi, tapi permukaan
  perbandingan besar (list, node, blend fields) — parsial sampai
  fixture list terbukti stabil di perangkat.
- **CreateAnimAssocGroups**: cabang associatedClumpId=-1 bisa
  penuh (blok loaded ter-seed, definisi dengan aReqAnims/
  aAnimDesc fabrikasi; group yang sudah punya array dilewati;
  blok tak loaded/tak ada dilewati). Cabang clumpId!=-1 butuh
  modelInfo vtable + clump nyata — tidak.
- **Shutdown**: loop CStreaming::RemoveModel(i+25575) 180x atas
  state streaming/model-info yang belum ter-seed (risiko crash
  original; TODO verifikasi perilaku dengan ms_modelInfoPtrs
  nol), lalu Shutdown hierarchy ter-seed, cache Shutdown
  (delete[] store — store harus dialokasi operator new[] sisi
  itu, bukan malloc adapter), delete[] ms_aAnimAssocGroups
  (idem; quirk pointer tidak di-nol-kan). Parsial bersyarat
  RemoveModel aman.
- **LoadAnimFile(RwStream*,bool,names)**: parser ANP2/ANP3/IFF
  murni atas stream, tapi RwStreamRead/ReadInt32 butuh RwStream
  valid: engine RW belum dibuka di proses test (test_animation
  hanya memfabrikasi engine untuk tabel sqrt). Jalur mungkin:
  (a) fabrikasi struct RwStream memory-stream — TODO cek layout
  RwStream + tipe stream di source RW sebelum mengarang;
  (b) salin IFP kecil dari cache (mis. ANIM/PED.IFP di
  /sdcard/GTASA, read-only; salin subset ke external files dir
  app sesuai README device-test) + RwStreamOpen filename —
  tetap butuh RwEngineOpen/plugin stream terdaftar. Dengan
  stream sintetis ANP2 kecil (1 blok, 2 anim, sequence type
  1..4) hasil parse (blok, hierarchy, sequence, keyframe,
  totalTime) sepenuhnya bisa dibandingkan. Parsial bersyarat
  stream.
- **CAnimatedBuilding::PreRender**: m_pRwObject=nullptr = no-op
  bisa. Non-null = CEntity::PreRender + UpdateRwFrame
  (RwFrameUpdateObjects) + UpdateRpHAnim (GetFirstAtomic/skin) —
  butuh RwObject/clump/atomic/geometry fabrikasi multi-view ala
  wave13/14 dan state model-info CEntity::PreRender; parsial.
- **CAnimatedBuilding::~D0**: D1 (~CEntity) + operator delete
  pool building. Preceden wave11-14 mengecualikan D0 karena
  delete membebaskan fixture; bisa hanya dengan pool fixture
  building (slot khusus untuk delete, bukan self). Parsial.

### Tidak bisa terisolasi (2)

- **LoadAnimFiles()**: RwStreamOpen("ANIM\\PED.IFP") + parse +
  alokasi assoc groups + CreateAnimAssocGroups cabang clump
  model nyata (associatedClumpId=7 untuk hampir semua definisi
  bawaan). Butuh file cache + RW engine + model ped terdaftar.
- **LoadAnimFile(const char*)**: sama, file + RW stream; quirk
  memcpy nama ke buffer stack 256 tanpa cek panjang juga jangan
  diuji dengan nama panjang.

Data cache `/sdcard/GTASA` yang relevan bila jalur file ditempuh
nanti: `ANIM/PED.IFP` (LoadAnimFiles), IFP per blok lain
(bikes.ifp, colt45.ifp, dst sesuai pBlockName definisi), dan
`DATA/ANIMGRP.DAT` (ReadAnimAssociationDefinitions, di luar 50).
Semuanya read-only: salin subset ke external files dir app test,
jangan ubah cache (README device-test).

## Risiko crash/hang original (jangan masukkan input ini)

- Indeks tak tercek: GetAnimation(uint)/CopyAnimation(uint)
  animId<idOffset; GetAnimGroup/BlockName group di luar 0..144;
  Add/RemoveAnimBlockRef/GetNumRefs/RemoveAnimBlock indeks blok
  di luar 0..179; GetAnimAssociation/CreateAnimAssociation group
  di luar array group ter-seed; animId di luar numAssociations
  group (baca static assoc sampah -> hierarchy sampah).
- Null deref: CreateAssociations* blockName tak terdaftar;
  GetAnimation(name, block=nullptr); CopyAnimation pada static
  dengan hierarchy=nullptr (Uncompress deref); Add/Blend clump
  tanpa ClumpData (clump+ClumpOffset null) atau hierarchy null;
  InitEmptyAssociations dengan array null tapi numAssociations>0.
- Overflow tulis: AddAnimAssocDefinition nama >15 char;
  AddAnimToAssocDefinition semua slot penuh; LoadAnimFile(name)
  nama >=256; AddAnimAssocDefinition saat definisi penuh
  (scan pName kosong jalan keluar 145 entri — seed
  ms_numAnimAssocDefinitions jauh dari 144 dan entri sesudahnya
  kosong).
- Hang: SetCurrentTime/SyncAnimation dengan totalTime=0 dan flag
  repeat 0x2 (while currentTime>=0 kurang 0 selamanya) — selalu
  totalTime>0 untuk Add/Blend/Sync; FindKeyFrame dengan delta
  keyframe 0 beruntun juga hindari (delta fabrikasi >0).
- delete[]/free mismatch: DestroyAssociations/D1/D2/Shutdown
  hanya atas array/store yang dialokasi sisi yang sama;
  FreeAlign(nullptr) fault (dtor ClumpData) — jangan panggil
  dtor atas fabrikasi setengah jadi.
- Mutasi global bocor antar-case tidak masalah (fork per case),
  tapi di dalam satu case urutan panggilan orig vs rev harus
  masing-masing di-seed ulang: fungsi yang mengalokasi
  (Create/Copy/AddDef) mengubah global sisinya sendiri.

## Usulan pembagian case (<=8 simbol per DT_TEST, pola existing)

1. `animassocgroup_ctor_destroy` — C1,C2,D1,D2,DestroyAssociations
2. `animassocgroup_create_clump` — Create(block,clump),
   Create(block,clump,names,num), InitEmptyAssociations
3. `animassocgroup_lookup_copy` — GetAnimation name/uint,
   CopyAnimation name/uint, GetAnimationId
4. `animmanager_lookup` — GetAnimationBlock, GetAnimationBlockIndex,
   GetFirstAssocGroup, GetAnimation name/hash, GetAnimGroupName,
   GetAnimBlockName
5. `animmanager_assoc_refs` — CreateAnimAssociation,
   GetAnimAssociation x2, Add/RemoveAnimBlockRef,
   RemoveAnimBlockRefWithoutDelete, GetNumRefsToAnimBlock,
   RemoveFromUncompressedCache
6. `animmanager_definitions` — AddAnimAssocDefinition,
   AddAnimToAssocDefinition, RegisterAnimBlock, RemoveLastAnimFile,
   RemoveAnimBlock
7. `animatedbuilding_trivial` — ProcessControl, ProcessCollision,
   PreRender (cabang null saja; simbol tetap terdaftar — integrator
   putuskan apakah cabang null cukup untuk verified, saran: tidak,
   gabung setelah fixture RwObject ada)
8. Parsial menyusul: `animassocgroup_create_model` (2 Create
   parsial, cabang model-null), `animmanager_uncompress`,
   `animmanager_add_blend` (5 Add/Blend), `animmanager_groups_
   shutdown` (CreateAnimAssocGroups cabang -1, Shutdown),
   `animmanager_load_stream` (LoadAnimFile stream sintetis).

Draft .cpp mengimplementasikan case 1,3,4,5(sebagian),6(sebagian),
7 dengan fixture di atas; sisanya TODO bertanda di file.
