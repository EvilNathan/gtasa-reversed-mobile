# Proposal A/B 07 — ENTITY-MISC + COLLISION-MISC + AI-POPULATION (CPopulation)

Worker 7/10, slice SAVELOAD+ENTITY/COLLISION/WEAPONS/AI. Draft saja:
tidak ada file bersama yang disentuh, tidak commit/push, tidak perangkat.
Draft adapter pendamping: `07-entity-collision-misc-population.cpp`
(kasus yang jelas saja; lolos `g++ -std=c++17 -fsyntax-only` di host,
belum dikompilasi/dijalankan di perangkat, BELUM TERBUKTI).

## Scope (TERAMATI dari ledger/functions-arm64.csv, status != verified)

Definisi yang dipakai (menghasilkan ±41 sesuai tugas):

- ENTITY-MISC: subsystem `Entity/Physics` fungsi bebas (class kosong, 9)
  + `CProjectile` (5 baris) + `CEntitySeekPosCalculator*` (5, termasuk
  VehicleId/EntitySurface yang subsystem-nya `Tasks`)
  + `CObjectScanner` (2, termasuk Scan yang subsystem-nya `Ped`) = 21 baris.
- COLLISION-MISC: subsystem `Collision` fungsi bebas (10)
  + `CCollisionPlugin` (2) + `CTempColModels` (2, termasuk Initialise
  yang subsystem-nya `Core/Math`) = 14 baris.
- AI-POPULATION: subsystem `AI/Population` + class `CPopulation` = 9 baris.
  Catatan: `CPopulation` total 25 baris belum-verified; 16 sisanya
  subsystem `Ped`/`Core/Math` (AddPed, ManageAllPopulation, LoadPedGroups,
  dst.) — dianggap slice Ped/Core worker lain, TIDAK dibahas di sini.
  Kalau koordinator bermaksud semua 25, 16 itu perlu proposal terpisah
  (mayoritas butuh world/pool/streaming, jauh lebih berat).

Total **44 baris ledger / 42 alamat unik** (CProjectile C1/C2 dan D1/D2
alias alamat sama). Klasifikasi:

| Kelas | Baris | Alamat unik |
|---|---|---|
| bisa-A/B-penuh | 27 | 27 |
| bisa-A/B-parsial | 17 | 15 |
| tidak-bisa | 0 | 0 |

"penuh" = semua cabang yang terjangkau dengan state fake wajar tercakup;
"parsial" = jalur utama/guard tercakup, cabang tertentu butuh state game
nyata (texture dictionary, world sectors, pipeline terdaftar, dsb.) dan
tidak boleh diklaim verified penuh tanpa catatan cabang itu.

## Pola umum yang dipakai (dari test_entity.cpp / test_collision.cpp / test_events.cpp / test_models_misc.cpp / test_rw2.cpp)

- Adapter raw-ABI buffer, header source TIDAK di-include; sentinel prefill
  identik kedua sisi, `expectMem`/`expectEq`/`expectF32`.
- Global di-seed di KEDUA library lalu di-restore (pola TimerGuard /
  ModelInfoGuard di test_events.cpp): `c.orig<T>(mangled)` /
  `c.rev<T>(mangled)` untuk data symbol.
- Simbol static `_ZL...`: original ter-resolve lewat fallback alamat
  ledger di loader.cpp (`OrigSym`), reversed lewat globalize local
  `rev_*` di build_apk.sh. TERAMATI sudah dipakai (mis. test_lib2.cpp).
- File-static tanpa simbol ledger (entityAreaCode, gpCollisionModelInfo):
  original TIDAK terjangkau via `Ctx` (dlsym gagal, fallback hanya fungsi
  ledger). Jalur seeding yang sah: lewat fungsi publik yang menulisnya
  (SetCollisionRequired, CCollisionPlugin::SetModelInfo) — lihat per kasus.
  Alternatif base+offset TERAMATI (0x9760BC / 0x976088 dari komentar
  ColStore.cpp) tidak diusulkan sebagai jalur utama.
- `libdtrev.so` init_array di-neuter (neuter_init.py): global reversed
  dengan dynamic initializer TIDAK terkonstruksi, sedangkan original
  menjalankan global ctor saat dlopen. Akibat: statics harus di-seed
  eksplisit identik kedua sisi sebelum dibandingkan (terutama
  CTempColModels::* dan gMatrixList), jangan andalkan default.
- Memory stream RwStream: pola test_rw2.cpp (`RwStreamOpen(3, access, &mem)`,
  close ambil bytes). Stream dibuka per sisi dengan fungsi sisi itu sendiri.
- Fake pool: struct {void* objects; int8* byteMap; int32 size; int32 firstFree;}
  di-install ke global pool kedua sisi, restore sesudahnya (pola
  test_models_misc.cpp TxdFake / test_events.cpp PoolGuard).

---

## ENTITY-MISC

### Fungsi bebas BreakObject (source/game/Objects/BreakObjectFree.cpp)

State bersama: `g_BreakablePlugin` (int32, simbol polos, .bss 0 kedua sisi)
di-seed ke offset uji (mis. 0x40) di kedua library + restore. Slot =
object+offset (BreakInfo_t*). Layout BreakInfo_t dari ProcObjects.h
(0x60; numVerts/numTris/numGroups + array pointer verts/texCoords/
preLitCols/vtxIndices/groupId/texNames/texMaskNames/matCols/pTexture).

| Fungsi | Alamat | Kelas | Rencana A/B + kebutuhan state |
|---|---|---|---|
| BreakableConstructor | 0x539370 | penuh | Offset {0, -1, 1, 0x40} × sentinel object; return == object; slot ter-nol hanya bila offset>=1. Tanpa state lain. |
| BreakableDestructor | 0x53938C | parsial | Offset<1 dan slot null: penuh. Slot non-null: BreakInfo_t hasil malloc per sisi (operator delete kedua sisi = free libc, INFERENSI dari pola ColModel), numGroups=0 dan numGroups>0 dengan pTexture semua null; bandingkan object (slot TIDAK dibersihkan — mask nilai pointer) + return. Cabang pTexture non-null butuh RwTexture nyata (RwTextureDestroy atas fake = crash/refcount) → tidak dicakup. |
| BreakableStreamWrite | 0x539408 | penuh | Memory stream tulis per sisi; object+BreakInfo_t+array BERSAMA (read-only, jadi pointer slot 8 byte pertama yang ditulis identik kedua sisi). Variasikan slot null, counts 0/kecil/acak; bandingkan bytes stream utuh + return == stream. |
| SwapEndianness | 0x539508 | penuh | Sentinel buffer + nullptr; buffer tidak berubah. |
| BreakableStreamRead | 0x53950C | parsial | Memory stream baca bytes identik; slot di-prefill 0 (quirk baca 4 dari 8 byte). Kasus: slot-stream 0 → tidak alokasi; slot nonzero + header 0x34 (version/numVerts/numTris/numGroups) + array, numGroups=0 → bandingkan BreakInfo_t hasil (mask pointer array, verifikasi offset array relatif terhadap blok) + isi array. numGroups>0 memanggil RwTextureRead(texNames, mask) → butuh TXD/RW state nyata kedua sisi → tidak dicakup. Juga uji high-half slot stale (prefill 0xFFFFFFFF00000000 + stream 0) untuk quirk non-null. Alokasi hasil dibebaskan via BreakableDestructor sisi yang sama (numGroups=0). |
| BreakableStreamGetSize | 0x539764 | penuh | Slot null → 4, non-null → 0x60; offset uji 0x40. |
| BreakableTransfer | 0x539788 | penuh | Dua fake RpAtomic (geometry ptr di +0x30) → dua fake geometry dengan slot; bandingkan slot dst == slot src, src tidak berubah, termasuk src slot null. |
| BreakablePluginAttach | 0x5397A8 | parsial | Panggil sekali per sisi dalam child fork (registry RpGeometry per-library, pola test_rw2 geometry plugin). Bandingkan return bool + `g_BreakablePlugin` hasil; offset bisa beda antar sisi bila riwayat registrasi beda (INFERENSI: fresh child → sama) → normalisasi: terima offset>=1 kedua sisi, lalu buktikan fungsional dengan BreakableConstructor memakai offset masing-masing. Jalur gagal (offset -1 / stream register negatif) tidak terjangkau tanpa merusak registry → tidak dicakup. JANGAN panggil dua kali (registrasi ganda plugin id 0x0253F2FD). |

### ForceVehiclePipeOnAtomicCB (0x5511BC, MiscFree4.cpp) — parsial

Tail-call `CCarFXRenderer::CustomCarPipeAtomicSetup` →
`CCustomCarEnvMapPipeline::CustomPipeAtomicSetup`: RpGeometryForAllMaterials
(geometry di atomic+0x30), tulis ObjPipeline ke atomic+0xA0,
SetPipelineID(atomic, 0x53F2009A). Rencana: fake atomic + fake geometry
0 material; seed `CCustomCarEnvMapPipeline::ObjPipeline`
(`_ZN26CCustomCarEnvMapPipeline11ObjPipelineE`) kedua sisi ke sentinel
pointer yang sama; bandingkan return == atomic + atomic+0xA0.
Belum terbukti: slot yang ditulis SetPipelineID bergantung offset plugin
pipeline yang terdaftar (state registrasi RW); material non-null butuh
RpMaterial nyata. Jadi parsial, dan integrator harus memeriksa diff buffer
atomic utuh di run pertama sebelum menaikkan status.

### CProjectile (Objects/Projectile.cpp, size 0x1F8) — 5 baris, semua parsial

Ctor 0x54093C (C1/C2): CObject() → konstanta fisika → SetIsStatic(false)
→ virtual SetModelIndex(model) → ObjectCreatedBy=5. Kebutuhan state:

- `CModelInfo::ms_modelInfoPtrs[model]` di-seed kedua sisi ke fake
  CBaseModelInfo (0x48; m_flags +0x2C, m_pColModel +0x30) dengan vptr
  asli per sisi (`_ZTV14CBaseModelInfo`+0x10, pola pokeVtable
  test_models_misc.cpp) supaya AsAtomicModelInfoPtr()/CreateInstance()
  virtual jalan; m_pRwObject fake info null → CreateInstance nullptr →
  CreateRwObject berhenti (bIsVisible=1 dari CEntity ctor, TERAMATI).
  m_flags variasikan bit 0x2/0x40/0x7800/0x8000 (hindari kombinasi tag
  0x8000+type6 → CTagManager::AddTag, state global).
- `gMatrixList` (simbol polos) harus di-Init kedua sisi
  (`_ZN15CMatrixLinkList4InitEi`, count kecil mis. 8) karena
  CPhysical ctor → AllocateStaticMatrix; tanpa itu free list kosong →
  steal path deref sentinel. Di reversed init_array neutered jadi wajib;
  di original Init ulang menimpa store lama (leak di child fork, dapat
  diterima; catat). m_pMat hasil = pointer per sisi → mask +0x18,
  bandingkan isi matrix (unity) terpisah.
- `RandomSeed` diisi rand() di CEntity ctor: srand(seed sama) sebelum
  ctor tiap sisi, atau mask field-nya.
- Mask juga vptr (+0x0) dan m_pObjectInfo (alamat &ms_aObjectInfo beda
  library). Prefill sentinel identik: field tak terinisialisasi
  (KeepieUppyCounter, m_colour3/4, bdummy +0x2C) ikut terbanding.
- Model index variasikan beberapa nilai sah + negatif? SetModelIndex
  mengindeks ms_modelInfoPtrs unchecked → negatif hanya bila slot
  sebelum array di-seed; cukup nilai >=0 yang di-seed.

D1/D2 0x5409D4 dan D0 0x5409D8: jalankan sebagai sekuens ctor→dtor di
slot fake object pool kedua sisi (`CPools::ms_pObjectPool`
`_ZN6CPools14ms_pObjectPoolE`, stride 0x220, pola installPool
test_wave8.cpp) karena ~CObject menghitung poolIndex/handle dan memanggil
CRadar::ClearBlipForEntity(3, handle) (asumsi tabel blip nol/kosong di
fresh child — BELUM TERBUKTI, verifikasi run pertama). Cabang
ScriptBrain/bReferencedCollision/remap texture/fire/traincrossing tidak
dicakup (field hasil ctor membuatnya tidak aktif). D0 juga
memverifikasi byteMap pool slot bebas lagi. Parsial karena cabang dtor
itu + asumsi radar.

### CEntitySeekPosCalculator* (source/game/Task/EntitySeekPosCalculator*.cpp)

Fake entity cukup: m_transform.m_translate +0x08, m_pMat +0x18
(matrix tx/ty/tz +0x30), m_nModelIndex int16 +0x32. Ped tidak dibaca
kecuali Driving/EntitySurface.

| Fungsi | Alamat | Kelas | Rencana |
|---|---|---|---|
| CEntitySeekPosCalculator::ComputeEntitySeekPos | 0x58DF18 | penuh | Bare ret: out sentinel tidak berubah; this/ped/entity boleh sentinel/null-ish (tidak dibaca — tetap pakai buffer sah). |
| ...Standard | 0x3FECF8 | penuh | Entity dengan m_pMat null (pakai transform) dan non-null (pakai matrix tx); out = posisi persis; acak + NaN/Inf component. |
| ...Driving | 0x6627AC | parsial | Tail-call CPedGeometryAnalyser::ComputeClearTarget(ped, entityPos, out). Fake ped: posisi +0x08/+0x18, m_pPedIntelligence +0x538 → fake intelligence 0x300 dengan array entity +0x190/+0x228 semua null. Ped jauh dari target (>5 unit) → loop scanner kosong + break d2>=25 sebelum ProcessLineOfSight; out == entityPos. Seed/check `CPedGeometryAnalyser::ms_fPedNominalRadius` (0x35f... 0.35f) + ms_fClearTargetSearchDistance kedua sisi sama. Jalur dekat/terhalang butuh CWorld sectors + LOS → tidak dicakup. |
| ...VehicleId | 0x6627D0 | penuh | m_posId di this+0x08: sapu id {-1,0,1,2,3,4,5,6,100}; entity matrix dan heading (sinf/cosf libc kedua sisi); seed ms_modelInfoPtrs[model] → fake info m_pColModel → fake CColModel box m_vecMin +0x00/m_vecMax +0x0C (asimetris untuk quirk along). Bandingkan out expectMem. |
| ...EntitySurface | 0x66291C | parsial | Tail-call ComputeClosestSurfacePoint(ped, entity, out). Fake ped posisi; fake entity m_info type !=1 (hindari interior), m_pMat non-null (hindari AllocateMatrix), model info col box tinggi <=6 (hindari union tall-object); variasikan bentuk box/rotasi matrix/ped di dalam-luar → cabang axis 0/1/2. Seed ms_fPedNominalRadius sama. Cabang interior-building + tall-object union tidak dicakup. |

### CObjectScanner (Peds/ObjectScanner.cpp, size 0x98, m_pClosestEntity +0x90)

| Fungsi | Alamat | Kelas | Rencana |
|---|---|---|---|
| GetClosestObjectInRange 0x5B66A8 | | penuh | Scanner sentinel, +0x90 = sentinel pointer/null; return persis. |
| ScanForObjectsInRange 0x5B6654 | | parsial | Guard: (a) m_pMyVehicle ped+0x708 non-null + byte ped+0x585 bit0 → skip; (b) vehicle null / flag 0 → lanjut; (c) m_nPedState ped+0x54C = 54/55 (IsAlive false) → skip. Jalur lanjut dibuat berhenti di tick: m_timer count +0x08 = 1, period +0x0C = 16 → base scan hanya increment count, tidak menyentuh world. Bandingkan buffer scanner utuh. Scan sungguhan (count 0) butuh CWorld repeat sectors, FindPlayerPed, scan code global → tidak dicakup. |

---

## COLLISION-MISC

### ResetMadeInvisibleObjects (0x3A27E8, Collision.cpp) — penuh

Global polos `gNumEntitiesSetInvisible` (int32) + `gpMadeInvisibleEntities`
(CEntity**) di-seed kedua sisi ke array fake per sisi + restore.
Fake entity: flags byte +0x28, pReferences +0x38. Kasus: count 0;
entri null di tengah; entity tanpa reference node; entity dengan node
CReference {pNext, ppReferenceAddress=&array[i]} (CleanUpOldReference
memindah node ke CReferences::pEmptyList → seed pEmptyList kedua sisi
ke list fake per sisi, pola RefGuard test_events.cpp, bandingkan rantai
hasil secara struktural). Hasil: bit 0x80 flags ter-set, array ter-nol,
count akhir 0.

### Plugin clump (ColStore.cpp)

| Fungsi | Alamat | Kelas | Rencana |
|---|---|---|---|
| ClumpCollisionConstructor 0x3A3C2C | | penuh | Bare ret: return == object, sentinel utuh. |
| ClumpCollisionCopyConstructor 0x3A3C30 | | penuh | Return == dst, dst/src sentinel utuh. |
| ClumpCollisionDestructor 0x3A3C34 | | penuh | Sama seperti ctor. |
| ClumpCollisionStreamWrite 0x3A3DA8 | | penuh | Bare ret: return == stream (pakai sentinel pointer, tidak dideref). |
| ClumpCollisionStreamGetSize 0x3A3DAC | | penuh | Selalu -1, argumen acak/null. |
| CCollisionPlugin::PluginAttach 0x3A3C38 | | parsial | Sekali per sisi di fresh child; return selalu true; verifikasi registrasi via RpClumpGetPluginOffset(0x253F2FA) kedua sisi (offset plugin size 0 — nilai persis bergantung riwayat registry, normalisasi >=0). Efek samping registry tidak bisa di-undo dalam child yang sama. |
| CCollisionPlugin::SetModelInfo 0x3A3DB4 | | parsial | Menulis file-static gpCollisionModelInfo (original tidak terjangkau via Ctx). Verifikasi tidak langsung: SetModelInfo(fakeInfo per sisi) lalu ClumpCollisionStreamRead harus menulis ke fakeInfo itu (m_flags |= 0x800, m_pColModel terisi). Observasi langsung hanya sisi reversed (`rev__ZN12_GLOBAL__N_120gpCollisionModelInfoE`). |
| ClumpCollisionStreamRead 0x3A3C98 | | parsial | Lihat bawah. |

ClumpCollisionStreamRead kebutuhan state:
- SetModelInfo(fake CClumpModelInfo per sisi) dulu; fake info 0x48,
  vptr asli per sisi (SetColModel → GetTimeInfo virtual; base
  GetTimeInfo return nullptr, TERAMATI BaseModelInfo.cpp) →
  jalur otherModel tidak aktif.
- Fake CColModel pool (`CPools::ms_pColModelPool`
  `_ZN6CPools16ms_pColModelPoolE`, stride sizeof CColModel 0x38)
  karena `new CColModel` pool-alloc; bandingkan byteMap + isi model
  hasil (mask pointer m_pColData, bandingkan isi CCollisionData
  ter-normalisasi).
- Memory stream baca payload identik; fungsi membaca `size` byte ke
  PC_Scratch sisi masing-masing (LockScratchPad kosong, TERAMATI).
  Simbol PC_Scratch sisi reversed BELUM TERBUKTI ter-resolve sebagai
  rev_PC_Scratch (tidak ada di defined.txt build saat ini — kemungkinan
  stub); adapter tidak perlu mengaksesnya langsung, cukup efek model info.
- Payload minimal: magic tak dikenal → LoadCollisionModel dari awal:
  bounds (sphere radius/centre, box min/max) + count spheres/lines/
  boxes/vertices/triangles nol (format TERAMATI FileLoader.cpp
  LoadCollisionModel). Varian "COLL" = payload sama digeser 0x20.
  "COL2"/"COL3" parser Ver2/Ver3 lebih dalam (dataSize-0x18) → parsial:
  craft payload minimal Ver2/Ver3 hanya bila formatnya diverifikasi dari
  source FileLoader; kalau tidak, catat sebagai cabang tak tercakup.
- MakeMultipleAlloc + SetColModel(model, true): m_useSingleAlloc hasil
  parse menentukan jalur; bandingkan m_flags fake info (bit 0x800 +
  owns bit dari SetOwnsColModel) dan model.

### SetIf*CollisionIsRequired (ColStore.cpp) — ketiganya penuh

ColDef fake 0x2C: bb CRect {left,top,right,bottom} +0x00, required
+0x29, interior +0x2B. Point CVector2D by value.
`entityAreaCode` file-static di-seed lewat jalur publik:
`CColStore::SetCollisionRequired(posn, area)` dengan area != -1 menulis
entityAreaCode=area lalu ForAllMatching atas `CColStore::ms_pQuadTree`
(`_ZN9CColStore12ms_pQuadTreeE`) — install fake quadtree node kosong
(0x40, m_DataItems head +0x10 null, m_Depth +0x38 = 0) kedua sisi supaya
callback tidak terpanggil — ForAllMatching(CVector2D) node depth-0 tanpa
item langsung return (TERAMATI Core/QuadTree.cpp); restore ms_pQuadTree.
Kasus: titik di dalam/tepi (inklusif)/luar/NaN (quirk negated comparison:
NaN lolos PointInBox), interior true/false × area 0/nonzero,
ReducedBB menyusut 80 (box kecil → shrunk terbalik), required awal
true tidak pernah dibersihkan.

### CTempColModels (ColStore.cpp)

Statics: ms_colModelBBox, ms_colModelCutObj[20], Ped1/2, Door1, Bumper1,
Panel1, Bonnet1, Boot1, Wheel1, BodyPart1/2, Weapon — semua
`_ZN14CTempColModels<len><name>E`, CColModel 0x38 (box +0x00..0x18,
sphere bound +0x18..0x28, m_level +0x28, flags +0x29, m_pColData +0x30).

| Fungsi | Alamat | Kelas | Rencana |
|---|---|---|---|
| Initialise 0x55C464 | | parsial | Seed SEMUA statics identik (sentinel/0) kedua sisi dulu (init neutered vs ctor original). Panggil Initialise; bandingkan tiap model 0x38 mask m_pColData; deref m_pColData: counts + sphere array (0x14/elem) + line array ped (m_nNoOfLines akhir 0 quirk) ter-normalisasi offset. AllocateData menyisakan field CCollisionData tak terinisialisasi (shadow/modelSec) dari malloc → field itu TIDAK dibandingkan, itu alasan parsial. CMemoryMgr::Malloc = libc malloc (TERAMATI), tanpa init. CutObj[5..19] harus tetap sentinel (hanya 0..4 diinisialisasi); Weapon hanya box+radius. |
| Shutdown 0x3A67A4 | | penuh | Sekuens Initialise→Shutdown: semua m_pColData kembali null, field lain tidak berubah; plus Shutdown atas statics ter-nol (no-op). RemoveCollisionVolumes membebaskan via CMemoryMgr::Free/libc sesuai mode alloc hasil Initialise sisi itu sendiri. |

---

## AI-POPULATION — CPopulation (Peds/Population.cpp)

Fake model info bersama: ms_modelInfoPtrs[model] kedua sisi → buffer
0x60 yang sama (read-only): m_nDefaultPedType int32 +0x54, ped stat
type +0x58 (TERAMATI DefaultPedType/PedStatType di Population.cpp).
Restore slot sesudahnya. Sapu nilai type/stat {-1,0,3,4,5,6,16,17,22,23,
37,38,39,40,1000} dan beberapa model index.

| Fungsi | Alamat | Kelas | Rencana |
|---|---|---|---|
| IsSunbather 0x5CEA28 | | penuh | stat == 38/39. |
| IsMale 0x5CF8E0 / IsFemale 0x5CF8FC | | penuh | type == 4 / 5. |
| PedMICanBeCreatedAtAttractor 0x5CF4BC | | penuh | type <17 atau >22 (tepi 16/17/22/23). |
| PedMICanBeCreatedInInterior 0x5CF688 | | penuh | type <6 atau >22 (tepi 5/6/22/23). |
| CanSolicitPlayerInCar 0x5D0754 | | penuh | type == 22. |
| CanJeerAtStripper 0x5D0770 | | penuh | type == 4. |
| FindDistanceToNearestPedOfType 0x5CEA54 | | penuh | Fake ped pool kedua sisi (`CPools::ms_pPedPool` `_ZN6CPools11ms_pPedPoolE`): items stride 0x9C8, byteMap (negatif = bebas), size +0x10. Ped fake: type int32 +0x720, posisi transform +0x08 / matrix +0x18→+0x30. Kasus pool kosong → 1e7f persis; semua bebas; type tak cocok; terdekat di indeks mana pun; jarak 0; posisi NaN (dist NaN tidak < best). Restore ms_pPedPool. |
| ManageDummy 0x5CD784 | | parsial | Fake dummy: area byte +0x4B, flags byte +0x28 bit 0x80, model int16 +0x32, posisi +0x08/+0x18. Seed `CGame::currArea` (`_ZN5CGame8currAreaE`) kedua sisi + restore. Jalur no-op penuh: area != 13 dan != currArea; bit 0x80 mati; jarak >= FindDummyDistForModel (80, atau 750 untuk MI_SAMSITE/MI_SAMSITE2 — nilai MI dari source, verifikasi saat integrasi) termasuk tepat di ambang. Jalur dekat+visible+area cocok → ConvertToRealObject (world, CreateObject, glass) → tidak dicakup. Bandingkan buffer dummy utuh pada jalur no-op. |

## Urutan integrasi yang diusulkan

1. Draft .cpp pendamping (seek base/standard/vehicleid, scanner,
   population kecil + FindDistance + ManageDummy no-op, SetIf trio,
   clump trivial, breakable ctor/swap/getsize/transfer,
   ResetMadeInvisibleObjects) — semua penuh kecuali Scan/ManageDummy
   yang memang parsial; DT_TEST hanya mencantumkan simbol yang benar
   dipanggil kedua sisi.
2. Stream cases (BreakableStreamWrite/Read numGroups=0,
   ClumpCollisionStreamRead payload minimal) memakai pola memory
   stream test_rw2.cpp.
3. CTempColModels Initialise→Shutdown, CProjectile ctor/dtor sekuens,
   plugin attach (sekali per child, urutan case tidak boleh mengulang
   registrasi dalam child yang sama — fork per case menjamin ini).
4. Naikkan status hanya per bukti run; fungsi parsial dicatat cabangnya
   di notes ledger, bukan diklaim penuh.
