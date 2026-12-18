# 05 — ENTITY-COBJECT-B: draft adapter A/B + kebutuhan state

Worker 5/10, slice SAVELOAD+ENTITY/COLLISION/WEAPONS/AI.
Status: **proposal saja** — tidak ada file bersama disentuh, tidak
commit/push, tidak perangkat/ADB, kode reversed tidak diubah.
Klaim label: TERAMATI = dibaca dari source/ledger di repo;
INFERENSI/BELUM TERBUKTI ditandai eksplisit.

Draft kode pendamping: `05-entity-cobject-b.cpp` (kasus-kasus kelas A
yang polanya jelas; belum dikompilasi/diintegrasikan).

## 1. Kelompok & batas potong

Dari `ledger/functions-arm64.csv`, `status != verified`,
`subsystem = Entity/Physics`:

| Kelas | Baris belum-verified | Diambil |
|---|---|---|
| CObject | 53 | separuh kedua alfabetis demangled |
| CCutsceneObject | 8 | semua |
| CBuilding | 6 | semua |
| CHandObject | 5 | semua |

Batas separuh CObject ambigu untuk 53 baris (26/27). Supaya tidak ada
celah maupun tumpang tindih yang hilang: **inti kelompok ini = 26 baris
CObject mulai `CObject::ProcessControl()`** (indeks 27..52 urut
demangled) + 8 + 6 + 5 = **45 baris**. Baris batas
`CObject::PreRender()` (indeks 26, 0x53DE48) ikut diklasifikasikan di
tabel sebagai baris ke-46 bertanda *(boundary)* — integrator/worker
sebelah tinggal mencoret salah satu salinannya.

Catatan alias: C1/C2 dan D1/D2 adalah baris ledger terpisah dengan
alamat sama (mis. `~CObject` D1/D2 sama-sama 0x53BDA0). Satu adapter
bisa mencantumkan kedua mangled di `DT_TEST`, tapi panggilannya harus
di buffer terpisah per simbol (dtor dua kali di buffer sama mengubah
state). D0 selalu baris sendiri.

## 2. Pola adapter yang dipakai (acuan)

- `device-test/native/tests/test_entity.cpp`: buffer ABI mentah
  (`Buf<N>`, `put/get` per offset), header source **tidak** di-include,
  `PAIR(mangled, o, r)`, banding `expectMem` seluruh buffer,
  fake vtable per sisi bila ada dispatch virtual (contoh
  CAutomobile door overloads), cabang yang membaca global/rand
  di-preset menjauh atau dikeluarkan, quirk dicatat di komentar.
- `test_wave10..14.cpp` (pola fixture yang lebih baru, dipakai di
  sini untuk kebutuhan state): fake pool stride asli yang dipasang ke
  slot global `CPools::ms_p*Pool` per sisi (orig/rev) lalu di-restore,
  global di-reset per sisi + snapshot-compare, `srand` di-reseed per
  sisi, pointer dinormalisasi jadi offset fixture, fork-per-case
  menahan crash. Klasifikasi di bawah mengasumsikan pola wave ini
  tersedia; tanpa itu beberapa kelas A turun jadi parsial.
- Framework (`framework.h`): hanya simbol yang dipanggil di **kedua**
  sisi yang boleh masuk daftar `DT_TEST`; lolos = baris itu naik
  `verified`. Karena itu fungsi parsial di bawah **tidak boleh**
  diklaim verified hanya dari cabang guard-nya — keputusan itu milik
  integrator (lihat §6).

Definisi kelas:

- **A (bisa-A/B)** — deterministik dengan buffer + fixture state yang
  terdaftar di §3; semua cabang utama terjangkau; efek samping
  terbatas di fixture dan bisa di-snapshot/normalisasi.
- **P (parsial)** — hanya subset cabang (guard/empty-state/matematika
  inti) yang bisa dibuat identik; jalur utama menyentuh
  world/render/audio/streaming/RW/player yang state-nya tidak bisa
  disamakan secara jujur di harness ini.
- **X (tidak-bisa)** — tidak diuji di harness ini (alasan per baris).

## 3. Katalog kebutuhan state (fixture)

Offset TERAMATI dari header source (`Object.h`, `Building.h`,
`HandObject.h`, `Core/Entity.h`, `Core/Placeable.h`,
`ModelInfo/BaseModelInfo.h`, `Collision/ColPrimitives.h`,
`Core/Ropes.h`, `Renderer/TxdStore.h`).

Ukuran: `CEntity 0x60`, `CPhysical 0x198`, `CObject 0x1F8` (pool
stride **0x220**, quirk), `CCutsceneObject 0x220`, `CBuilding 0x60`
(stride 0x60), `CHandObject 0x218`, `CMatrix 0x50`,
`CPtrNodeDoubleLink 0x18`, `CRope 0x340` (aRopes[8]).

Offset kunci self: vptr 0x00; transform translate 0x08, heading 0x14;
`m_pMat` 0x18; `m_pRwObject` 0x20; entity flags u32 0x28 (+bdummy
0x2C ikut terbawa); RandomSeed 0x30; `m_nModelIndex` i16 0x32;
`pReferences` 0x38; `m_iplIndex` 0x4A; `m_areaCode` 0x4B; `m_pLod`
0x50; `m_info` 0x5A (type bit0..2, status bit3..7);
`m_nPhysicalFlags` u32 0x64; moveSpeed 0x68; turnSpeed 0x74;
move/turnFriction 0x80/0x8C; avgMove/avgTurn 0x98/0xA4; mass 0xB0;
turnMass 0xB4; COM 0xC8; movingListNode 0xE0; staticFrames 0xE8;
collisionRecords 0xE9; recordPtrs 0xF0[6]; damageImpulse 0x124;
damageEntity 0x128; damageNormal/Pos 0x130/0x13C; attachEntity 0x150;
noCollisionVehicle 0x180; lightingFromCollision 0x188;
lightingFromPointLights 0x18C; realTimeShadow 0x190.
CObject: controlListNode 0x198; ObjectCreatedBy 0x1A0;
objectFlags u32 0x1A4; collisionDamageEffect 0x1A8; garage i8 0x1AB;
parentModelIndex i16 0x1AE; colours 0x1B0..0x1B3; health 0x1B8;
originalAngle 0x1BC; scale 0x1C0; `m_pObjectInfo` ptr **packed**
0x1C4; `m_pFire` packed 0x1CC; scriptBrainToLoad i16 0x1D4;
remapTxdName 0x1D8; remapTexture 0x1E0; relatedDummy 0x1E8;
burnTimer 0x1F0; burnMult 0x1F4.
CCutsceneObject: boneIndex/frame union 0x1F8; m_pObj 0x200;
initialPos 0x208; addPos 0x214.
CHandObject: owner 0x1F8; boneIndex 0x200; texture 0x208;
firstFrame 0x210.

Bit penting — entity flags: bUsesCollision 0, bCollisionProcessed 1,
bIsStatic 2, bIsStuck 4, bIsInSafePosition 5, bWasPostponed 6,
bIsVisible 7, bIsBIGBuilding 8, bRenderDamaged 9,
bStreamingDontDelete 10, bDontUpdateHierarchy 23, bBackfaceCulled 27,
bLightObject 28. Physical flags: bInfiniteMass 2, bInfiniteMassFixed
3, bPedPhysics 4, bDoorPhysics 5, bHangingPhysics 6,
bPoolBallPhysics 7, bIsInWater 8, bNeverGoStatic 25,
bDoorHitEndStop 30, bCarriedByRope 31. Object flags: bIsPickUp 0,
bHasExploded 6, bParentIsACar 7, bLampPostCollision 8,
bCanBeTargettedByPlayer 9, bHasBeenShattered 10, bTrainNearby 11,
bWasDoorLocked 14, bDoorOpenedEnough 15, bReferencedCollision 16,
bScaled 17, bWinchCanPickMeUp 18, bLandedOnMovingCol 19,
ScriptBrainStatus bit20..21, bFadeOut 22, bCalculateLighting 23,
bDoPreRenderButDontRender 25.

Fixture bernama (dirujuk kolom "State" di tabel):

- **F-BUF** buffer self ukuran kelas + fake `CMatrix` 0x50 bersama
  (read-only) atau per sisi bila ditulis; `m_pRwObject = nullptr`
  kecuali disebut. Banding buffer lewati lane vptr (0x00..0x07) dan
  lane pointer yang memang beda alamat per sisi.
- **F-VT** fake vtable per sisi; slot yang relevan: 5 `SetIsStatic`,
  6 `SetModelIndex`, 11 `ProcessControl`, 15 `Teleport`,
  18 `PreRender`, 19 `Render` (slot TERAMATI dari header). Isi slot
  dengan fungsi sisi itu sendiri, sisanya penanda return-0.
- **F-POOL-OBJ / F-POOL-BLD / F-POOL-PTR** fake pool pola wave14
  (`{objects, byteMap, size, freeIndex}` + pad; byteMap bit7 = free,
  bit0..6 generation) dipasang ke `_ZN6CPools14ms_pObjectPoolE`
  (stride 0x220), `_ZN6CPools16ms_pBuildingPoolE` (0x60),
  `_ZN6CPools25ms_pPtrNodeDoubleLinkPoolE` (0x18), per sisi,
  save/restore. Return pointer dibandingkan sebagai offset slot.
- **F-MODEL** entri palsu di array global
  `_ZN10CModelInfo16ms_modelInfoPtrsE` (array, bukan pointer: tulis
  entri `[idx]` di kedua sisi, save/restore): model-info buffer
  (hashKey 0x08, modelName 0x0C[21], numRefs i16 0x22, txdIndex i16
  0x24, alpha 0x26, flags u16 0x2C, pColModel 0x30) + fake vtable
  model-info (slot 2 `AsAtomicModelInfoPtr`, slot 5 `GetModelType`)
  + col-model buffer (boxMin 0x00, boxMax 0x0C, sphereCentre 0x18,
  sphereRadius 0x24, level 0x28, hasCollisionVolumes 0x29 bit0,
  pColData 0x30).
- **F-OBJINFO** buffer `CObjectInfo` ≥0x4C ditunjuk `m_pObjectInfo`
  packed 0x1C4: field14 0x14, damageMultiplier 0x18, field1D 0x1D
  (kelas collision-steps 1/2/4/5), bExplodes 0x1F, nFxType 0x20,
  vecFxOffset 0x24, pFxSystemBP 0x30, breakThreshold 0x38,
  vecBreak 0x3C, breakArg 0x48.
- **F-TIMER** reset per sisi: `_ZN6CTimer12ms_fTimeStepE` (float),
  `_ZN6CTimer22m_snTimeInMillisecondsE`,
  `_ZN6CTimer34m_snPreviousTimeInMillisecondsE` (nama mangled
  verifikasi saat integrasi), `_ZN6CTimer14m_FrameCounterE`;
  `srand(seed)` ulang sebelum tiap sisi (ctor entity + beberapa
  cabang memakai `rand()`).
- **F-MI** nilai global `MI_*` (uint16, mis. `MI_SAMSITE`,
  `MI_TRAINCROSSING1`, `MI_MAGNOCRANE`, `MI_RCBOMB`, `MI_BUOY`):
  baca dari sisi orig, tulis nilai sama ke sisi rev (atau pilih
  modelIndex yang bukan nilai MI mana pun untuk cabang netral).
  Jangan mengarang nomor model.
- **F-ROPE** tulis entri di array global `_ZN6CRopes6aRopesE` kedua
  sisi (array 8 × 0x340, tidak bisa di-swap, hanya overwrite +
  restore di child fork): RopeType 0x339 ≠ 0, ID 0x300 = **alamat
  self sisi itu sendiri** (beda per sisi, memang begitu
  `FindRope((uint64)this)` bekerja), hook 0x320, carried 0x328,
  winchHeight 0x330, winchDisabled 0x33A. Jalur tidak-ketemu
  (`FindRope = -1` → indeks sebelum array, quirk TERAMATI) **tidak**
  diuji.
- **F-REF** `_ZN11CReferences10pEmptyListE` dipasang per sisi ke
  rantai node palsu `{pNext, ppReferenceAddress}`; banding node
  dengan normalisasi `ppReferenceAddress - selfBase`.
- **F-TXD** fake txd pool ke `_ZN9CTxdStore11ms_pTxdPoolE`
  (TxdDef stride 0x40, refCount i16 +0x08) untuk jalur
  `AddRef/RemoveRef` model-info.
- **F-GLOB** reset+snapshot global kelas: `CObject::nNoTempObjects`,
  `bArea51SamSiteDisabled`, `bAircraftCarrierSamSiteDisabled`,
  `CWorld::ms_listObjectsWithControlCode`
  (`_ZN6CWorld29ms_listObjectsWithControlCodeE`),
  `CMirrors::TypeOfMirror`, `ClumpOffset`, tabel CTimeCycle shadow,
  `CCustomBuildingDNPipeline::m_fDNBalanceParam`, `TheCamera`,
  `AudioEngine`, `ThePaths`, `Scene`, `g_fx/g_fxMan/g_breakMan`,
  `mod_Buoyancy`, `g_realTimeShadowMan` — pola GlobDef wave14;
  global yang hanya ada di orig = shared, mutasinya tercatat sebagai
  failure triase, bukan disembunyikan.
- **F-RW** clump/atomic palsu multi-view pola wave13/14: type byte
  +0x00 (1 atomic, 2 clump), frame +0x08, frame matrix frame+0x20,
  geometry atomic+0x30, materials geometry+0x28, link list kosong.
  Cukup untuk guard; bukan pengganti pipeline render asli.

## 4. Klasifikasi per fungsi

### 4.1 CObject (26 inti + 1 boundary)

| # | Fungsi (alamat) | Kelas | Alasan / cakupan cabang | State |
|---|---|---|---|---|
| B | `PreRender()` 0x53DE48 *(boundary)* | P | Cabang aman: calculateLighting=0, burnTimer lewat, model ∉ {1265,1230}, attach=null (lighting dari stored byte + DNBalance), rw=null, scale=1 & bScaled=0 → sisa `CEntity::PreRender`. Jalur lighting-below (world vertical line), burn FX (rand+FX), shadow store, clump alpha, RwMatrixScale tidak disamakan. | F-BUF, F-GLOB (DNBalance, timer) |
| 1 | `ProcessControl()` 0x53C790 | P | Empty-state + cabang static-frames/door-angle bisa: damageImpulse=0, model netral, explodes=0, doorPhysics on/off. Buoyancy (`mod_Buoyancy` + water level), attach/damage-entity, RCBOMB, audio door, DeleteRwObject di luar cakupan jujur. | F-BUF, F-VT(5), F-MODEL, F-OBJINFO, F-TIMER, F-MI, F-GLOB |
| 2 | `ProcessControlLogic()` 0x53D434 | P | Model netral → hanya `IsModelIndexADoor` (global garages). Cabang sam/train/crane/garage mendelegasikan ke perilaku P lain + RegisterRope menulis aRopes. | F-BUF, F-MI, F-ROPE |
| 3 | `ProcessSamSiteBehaviour()` 0x53D640 | P | Guard (shattered, disabled statics) + idle (player vehicle/ped kosong → putar matriks) bisa. Target/jarak/tembak projectile butuh player+vehicle/ped+jetpack task asli. | F-BUF, F-TIMER, F-GLOB (disabled flags, Players kosong) |
| 4 | `ProcessTrainCrossingBehaviour()` 0x53D998 | P | Inti matematika sudut A: gate frame tertutup `((frameCounter+RandomSeed)&16)!=0` atau train kosong, model ≠ TRAINCROSSING1 → clamp acos + SetMatrix. Cabang bridge-lights (dummy + ThePaths) dan pencarian train asli parsial. | F-BUF, F-TIMER, F-MI |
| 5 | `RefModelInfo(int)` 0x53EEB0 | A | Tulis parentModelIndex + `AddRef` (numRefs++ lalu CTxdStore::AddRef). Semua di fixture. Indeks di luar array tidak diuji (OOB asli). | F-BUF, F-MODEL, F-TXD |
| 6 | `ReleaseObjectCarriedWithRope()` 0x53F228 | A | Dengan rope ter-seed: bersihkan flag carried, hook bUsesCollision=1, winchDisabled=60. Jalur rope-tidak-ketemu = OOB quirk, dikeluarkan. | F-BUF, F-ROPE (+buffer hook/carried) |
| 7 | `RemoveFromControlCodeList()` 0x53BF98 | A | Node null, head/tengah/ekor list; `delete node` masuk pool ptr-node palsu. Banding head list + tetangga ternormalisasi + byteMap pool. | F-BUF, F-POOL-PTR, F-GLOB (list head) |
| 8 | `Render()` 0x53E0F0 | P | Guard bDoPreRenderButDontRender=1 trivial; parent bukan car + rw=null → `CEntity::Render` empty-state. Cabang remap/vehicle-colour/editable-materials + render RW/GL tidak. | F-BUF, F-MODEL, F-RW |
| 9 | `ResetDoorAngle()` 0x53F3F0 | A | Buffer-lokal: guard doorPhysics/angle, SetRotateZOnly atau heading, dispatch virtual SetIsStatic, nol-kan speed, updateRw guard rw=null. | F-BUF, F-VT(5) |
| 10 | `SetIsStatic(bool)` 0x53E8A8 | A | Murni buffer (+matriks/heading untuk originalAngle). | F-BUF |
| 11 | `SetMatrixForTrainCrossing(CMatrix*,float)` 0x53E91C | A | Matematika matriks murni, `this` tidak dipakai (boleh sentinel). Sudut termasuk 0/±π/besar; NaN hati-hati (banding float framework menoleransi NaN=NaN). | F-BUF (matriks argumen) |
| 12 | `SetObjectTargettable(uint8)` 0x53EE90 | A | Satu bit flag; uji nilai 0,1,2,255 (hanya bit0 diambil). | F-BUF |
| 13 | `SetRelatedDummy(CDummyObject*)` 0x53C77C | A | Simpan pointer + `RegisterReference(&m_pRelatedDummy)`: cabang ambil-node, duplikat (early return), dan guard building (type=1, ipl=0, bit 0x440 di +0x2A). Dummy null = crash asli, dikeluarkan. | F-BUF, F-REF (+buffer dummy 0x60) |
| 14 | `SetRemapTexture(RwTexture*,const char*)` 0x53EEC4 | A | Simpan dua pointer; refcount tekstur +0x64 naik hanya bila txdName non-null. Kombinasi txdName non-null + texture null = deref null asli, dikeluarkan. | F-BUF (+buffer tekstur ≥0x68) |
| 15 | `SetRopeHeight(float)` 0x53F1CC | A | Tulis winchHeight rope ter-seed. Tidak-ketemu dikeluarkan (OOB). | F-BUF, F-ROPE |
| 16 | `SpecialEntityCalcCollisionSteps(bool&,bool&)` 0x53E4DC | A | Semua cabang (pool-ball/field1D=5, door, hanging, temp-object, field1D 1/2/4, default) fixture-lokal; kedua ref bool tidak dipakai asli. Jaga radius/extent 0 (div-by-zero → langkah tak hingga/truncation u8) dan timeStep 0. | F-BUF, F-MODEL, F-OBJINFO, F-TIMER |
| 17 | `SpecialEntityPreCollisionStuff(...)` 0x53E18C | A | Dua buffer physical + matriks + col/object-info; matriks flag/type/model untuk semua cabang awal. Cabang vehicle butuh col box + Invert matriks lawan (fixture). | F-BUF ×2, F-MODEL, F-OBJINFO |
| 18 | `Teleport(CVector,uint8)` 0x53EEDC | P | Bagian buffer (matriks/transform + updateRw) bisa, tapi `CWorld::Remove/Add` menulis sector list dunia; empty-state saja yang jujur, bukan bukti teleport di dunia terisi. | F-BUF, F-GLOB (world sectors kosong) |
| 19 | `TryToExplode()` 0x53E9DC | P | Guard (tidak explodes / sudah exploded) A; sukses memanggil `Explode()` → AddExplosion, rand, ObjectDamage, FX. Jangan klaim penuh dari guard. | F-BUF, F-OBJINFO |
| 20 | `TryToFreeUpTempObjects(int)` 0x53C3F8 | P | count<1 dan scan-tanpa-korban A dengan pool palsu; jalur benar-benar membebaskan = WorldRemove + delete virtual D0 atas slot fixture (dtor membaca script-brain/model/blip/fire — preset jinak) — parsial, dan return value asli BELUM TERBUKTI (disasm tidak meninggalkan nilai bermakna). | F-POOL-OBJ, F-MODEL, F-GLOB |
| 21 | `operator delete(void*)` 0x53C078 | A | Slot khusus di pool palsu (bukan self), banding byteMap + freeIndex. Preseden wave14. | F-POOL-OBJ |
| 22 | `operator new(unsigned long)` 0x53C0C0 | A | Scan dari freeIndex+1, wrap sekali, generation naik, pool penuh → nullptr. Ukuran argumen diabaikan asli. | F-POOL-OBJ |
| 23 | `operator new(unsigned long,int)` 0x53C144 | A | Handle → indeks+generation; rescan freeIndex **tanpa bounds check** (quirk): selalu sisakan satu slot free, handle dalam rentang. | F-POOL-OBJ |
| 24 | `~CObject()` D1 0x53BDA0 | P | Preset jinak (scriptBrain=0, referencedCollision=0, parent=-1, remap null, createdBy≠3, controlNode null, model≠TRAINCROSSING1, fire null, self = slot pool) → sisa poolIndex + ClearBlipForEntity. Cabang script-brain/col-store/parent-ref/texture-destroy/bridge-lights/fire parsial. | F-POOL-OBJ, F-MODEL, F-GLOB (radar, nNoTempObjects) |
| 25 | `~CObject()` D2 0x53BDA0 | P | Sama persis D1 (alamat sama); buffer terpisah. | idem |
| 26 | `~CObject()` D0 0x53C014 | X | D1 + operator delete atas self: membebaskan slot fixture yang sedang dibandingkan — mengukur fixture, bukan kelas. Pengecualian jujur yang sama dengan wave11–14. operator delete-nya sendiri sudah A terpisah. | — |

### 4.2 CCutsceneObject (8)

| # | Fungsi (alamat) | Kelas | Alasan / cakupan cabang | State |
|---|---|---|---|---|
| 27 | `CCutsceneObject()` C1 0x550B34 | A | Rantai ctor CObject→CPhysical→CEntity + Init modelIndex=-1 (tanpa model-info; hanya `IsModelIndexADoor(-1)`), lalu field cutscene. Syarat: `srand` reseed (RandomSeed), gMatrixList di-reset per sisi (AllocateStaticMatrix), banding lewati vptr + normalisasi lane m_pMat lalu banding isi matriksnya, MI netral agar tidak masuk control list. | F-BUF 0x220, F-TIMER (rand), F-GLOB (gMatrixList, list head), F-MI |
| 28 | `CCutsceneObject()` C2 0x550B34 | A | Sama C1; buffer terpisah. | idem |
| 29 | `PreRender()` 0x550F44 | P | Guard: frame null, rw atomic non-clump (rw null = deref IsClump asli!), realTimeShadow sentinel non-null, model≠1, vertical-line dunia kosong. Attach-matrix, skin, shadow manager/store, shoulder rotation, lighting-blend dari world tidak penuh. | F-BUF, F-RW, F-GLOB (shadow/timecycle/DNBalance), F-TIMER |
| 30 | `ProcessControl()` 0x550DB0 | P | Cabang postponed (frame+obj, belum postponed) dan free-path (CPhysical::ProcessControl empty-state + skala moveSpeed + door/frozen + initial/add pos) bisa; attached-path (UpdateRpHAnim + AttachMatrix hierarchy/frame LTM) parsial. m_pMat null di free-path = deref asli. | F-BUF, F-TIMER |
| 31 | `SetModelIndex(uint32)` 0x550C18 | P | `CEntity::SetModelIndex` membuat RwObject dari model-info/streaming; cabang clump (RpAnimBlendClumpInit, ClumpOffset, hash vehicle-pipe, ForAllAtomics) butuh clump asli. Alpha=0xFF dan non-clump empty-state saja. | F-BUF, F-MODEL, F-RW, F-GLOB (ClumpOffset) |
| 32 | `~CCutsceneObject()` D1 0x550BD0 | P | Default → rantai `~CObject`; sama seperti baris 24. | idem 24 |
| 33 | `~CCutsceneObject()` D2 0x550BD0 | P | Sama D1. | idem |
| 34 | `~CCutsceneObject()` D0 0x550BE4 | X | Alasan D0 yang sama. | — |

### 4.3 CBuilding (6)

| # | Fungsi (alamat) | Kelas | Alasan / cakupan cabang | State |
|---|---|---|---|---|
| 35 | `CBuilding()` C1 0x33AAB4 | A | Ctor CEntity + type=1 + bUsesCollision. `srand` reseed; banding lewati vptr. | F-BUF 0x60 |
| 36 | `CBuilding()` C2 0x33AAB4 | A | Sama C1. | idem |
| 37 | `ReplaceWithNewModel(int)` 0x33ABCC | P | Cabang numRefs≠0 A (DeleteRwObject rw=null guard + simpan indeks); numRefs=0 memanggil `CStreaming::RemoveModel` (state streaming), rw non-null menghancurkan RW asli. | F-BUF, F-MODEL |
| 38 | `operator delete(void*)` 0x33AB84 | A | Pool palsu stride 0x60, slot khusus. Tanpa bounds/null check asli — argumen selalu slot valid. | F-POOL-BLD |
| 39 | `operator new(unsigned long)` 0x33AB00 | A | Scan/wrap/generation; perhatikan quirk generation ditulis ke slot `m_next`, bukan selalu slot yang dikembalikan — pola byteMap/freeIndex harus bervariasi agar quirk teramati. | F-POOL-BLD |
| 40 | `~CBuilding()` D0 0x33AD5C | X | D0; D1/D2-nya (= ~CEntity) sudah tidak ada di daftar belum-verified. | — |

### 4.4 CHandObject (5)

| # | Fungsi (alamat) | Kelas | Alasan / cakupan cabang | State |
|---|---|---|---|---|
| 41 | `CHandObject(int,CPed*,bool)` C1 0x53B414 | P | Butuh owner ped ber-clump skin (hierarchy, RpHAnimIDGetIndex), virtual SetModelIndex membuat clump, RpAnimBlendClumpInit, SetCurrentTxd + RwTextureRead (TXD/file), retry lewat tabel fungsi RwEngineInstance. Empty-state (texture tidak ketemu) pun menyentuh engine table orig vs rev. Bukan A yang jujur. | F-BUF 0x218, F-VT(5,6), F-MODEL, F-RW, buffer owner |
| 42 | `CHandObject(int,CPed*,bool)` C2 0x53B414 | P | Sama C1. | idem |
| 43 | `PreRender()` 0x53B614 | P | Cabang firstFrame + salin matriks tulang + lighting owner bisa dengan hierarchy palsu; walk subtree node-info (stride 0x18, flag bit0/1) butuh hierarchy yang diterima GetAnimHierarchyFromSkinClump, plus UpdateRwFrame/UpdateRpHAnim RW. Depth walk tanpa terminator = loop asli — fixture node harus selalu mengakhiri. | F-BUF, F-RW, buffer owner+hierarchy |
| 44 | `ProcessControl()` 0x53B5A4 | P | Salin matriks tulang + flag bit5 bisa; `CPhysical::RemoveAndAdd` menyentuh world sector list. | F-BUF, F-RW, buffer owner |
| 45 | `Render()` 0x53B7A8 | P | Guard TypeOfMirror=3 trivial; jalur utama GetFirstAtomic→geometry→materials[0]→RpMaterialSetTexture→CObject::Render (RW). Rantai pointer tanpa null check asli. | F-BUF, F-RW, F-GLOB (TypeOfMirror) |

### 4.5 Ringkasan jumlah

Inti 45 baris: **A = 21, P = 21, X = 3** (ketiga X adalah D0).
Per kelas — CObject 26: A15/P10/X1; CCutsceneObject 8: A2/P5/X1;
CBuilding 6: A4/P1/X1; CHandObject 5: A0/P5/X0.
Boundary `CObject::PreRender`: P (tidak masuk hitungan inti).

## 5. Draft adapter

`05-entity-cobject-b.cpp` berisi kasus kelas A yang polanya jelas
mengikuti `test_entity.cpp` (buffer mentah + PAIR + fake vtable +
install global per sisi pola wave14), dikelompokkan:

1. `object_small_setters` — SetIsStatic, SetObjectTargettable,
   SetRemapTexture, SetMatrixForTrainCrossing, ResetDoorAngle.
2. `object_special_collision` — SpecialEntityCalcCollisionSteps,
   SpecialEntityPreCollisionStuff (F-MODEL + F-OBJINFO + F-TIMER).
3. `object_list_and_refs` — RemoveFromControlCodeList,
   SetRelatedDummy, RefModelInfo (F-POOL-PTR, F-REF, F-TXD).
4. `object_rope_seeded` — SetRopeHeight,
   ReleaseObjectCarriedWithRope (F-ROPE).
5. `object_building_pools` — operator new/delete CObject (termasuk
   overload handle), operator new/delete + ctor CBuilding.

Belum dimasukkan ke draft (perlu keputusan/fixture integrator):
ctor CCutsceneObject (reset gMatrixList belum ada presedennya di
test_entity; pola GlobDef wave14 bisa dipakai), dan semua baris P
(cabang guard-nya bisa ditambah sebagai kasus terpisah, tapi lihat
§6 soal klaim verified).

Draft lolos `g++ -std=c++17 -fsyntax-only -Wall -Wextra` di host
(scratch, include framework diasumsikan `../framework.h` seperti
file di `native/tests/`), tapi **belum** masuk build device dan
belum pernah dijalankan di perangkat — belum ada bukti A/B. Offset/mangled
disalin dari header/ledger; dua nama global ditandai TODO-verify di
kode (`m_snPreviousTimeInMilliseconds` tidak dipakai draft;
yang dipakai: ms_fTimeStep, ms_modelInfoPtrs, ms_pObjectPool,
ms_pBuildingPool, ms_pPtrNodeDoubleLinkPool, ms_pTxdPool,
pEmptyList, ms_listObjectsWithControlCode, aRopes).

## 6. Catatan integrasi & risiko

- **Klaim verified untuk baris P**: framework menaikkan persis
  simbol yang tercantum di `DT_TEST` yang lolos. Menguji guard saja
  lalu mencantumkan simbolnya akan mengklaim lebih dari yang
  dibuktikan (preseden test_entity: fungsi global-dependent hanya
  cabang guard-nya yang diuji dan itu dicatat eksplisit; wave14
  mencantumkan fungsi render/process dengan empty-state dan scope
  jujur di header). Integrator harus memilih sadar per baris P:
  (a) uji empty-state + catat scope, atau (b) biarkan `reversed`.
  Rekomendasi: baris P dengan inti matematika nyata
  (ProcessTrainCrossing, CCutscene ProcessControl free-path,
  ReplaceWithNewModel numRefs≠0, dtor preset jinak) layak (a);
  guard trivial murni (TryToExplode guard, Render guard,
  CHandObject Render mirror-guard) sebaiknya (b) kecuali digabung
  cabang empty-state yang lebih dalam.
- **Dispatch virtual di dalam badan**: ResetDoorAngle→SetIsStatic
  (slot 5), ctor CHandObject→SetModelIndex/SetIsStatic (slot 6/5),
  TryToFreeUpTempObjects→delete (slot 1). Buffer tanpa vtable yang
  benar akan crash/mengukur sampah — F-VT wajib, bukan opsional.
- **Pointer packed** `m_pObjectInfo`/`m_pFire` di 0x1C4/0x1CC:
  tulis/baca lewat memcpy, jangan ambil alamat member.
- **Quirk yang harus dipertahankan/dihindari di fixture**: pool
  object stride 0x220 ≠ sizeof; operator new(handle) rescan tanpa
  bounds; FindRope -1 OOB; SetRemapTexture deref texture bila
  txdName non-null; ProcessControlLogic/ProcessSamSite deref m_pMat
  tanpa cek; CCutscene PreRender deref m_pRwObject; CHandObject
  Render rantai tanpa null check; walk PreRender CHandObject bisa
  tidak terminasi; SpecialCalcSteps radius/extent 0 dan truncasi
  u8; CBuilding operator new generation ke slot m_next.
- **Global shared orig-only**: MI_*, aRopes, ms_modelInfoPtrs adalah
  array (overwrite+restore), bukan pointer swap. Di child fork ini
  aman; urutan orig-lalu-rev harus me-restore sebelum sisi berikutnya
  membaca, atau seed ulang per sisi (F-ROPE ID beda per sisi memang
  mengharuskan seed ulang).
- **rand()**: ctor CEntity mengambil RandomSeed dari rand();
  ProcessControl/Explode/DoBurnEffect juga. Reseed sebelum tiap sisi,
  bukan sekali per kasus.
- Urutan integrasi yang disarankan: kasus draft 1→5 (A murni),
  lalu ctor CCutsceneObject, lalu baris P kelompok matematika,
  terakhir P render/world. D0 tetap di luar.
