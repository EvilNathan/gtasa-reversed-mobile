# 05 — Ped geometry / clothes / IK / placement: draft adapter A/B

Kelompok PED+VEHICLE `05-ped-geometry-clothes`. Kelas: `CPedGeometryAnalyser`,
`CClothesBuilder`, `CClothes`, `CPedIK`, `CPedStats`, `CInterestingEvents`,
`CPedPlacement`.

Sumber daftar: `ledger/functions-arm64.csv`, filter `subsystem=Ped`,
`class` ∈ daftar di atas, `status != verified` → **91 baris, semua
`reversed`** (90 alamat unik: ctor `CInterestingEvents` C1/C2 berbagi
`0x5BE93C` dan dihitung 2 baris). Di luar filter: 15 baris kelas yang sama
sudah `verified` (mis. `CPedIK::MoveLimb`, `CInterestingEvents::GetInterestingEvent`,
`CPedStats::GetPedStatInfo`) dan 2 baris `CPedStats::Initialise/LoadPedStats`
di subsystem `Core/Math` — keduanya tidak dibahas di sini.

Analisis dari `source/game/Peds/{PedGeometryAnalyser,Clothes,ClothesBuilder,
PedIK,PedStats,InterestingEvents,PedPlacement}.{cpp,h}` dan pola adapter
`device-test/native/tests/` (framework `dt::Ctx::pair`, fork-per-case,
`expectMem/expectF32/expectEq`; contoh terkurasi `test_entity.cpp`
`ped_ik_bone_math`, `test_hud_weapons.cpp` ped-stats, fixture generik
`test_wave13.cpp`). Draft kode pendamping:
[`05-ped-geometry-clothes.cpp`](05-ped-geometry-clothes.cpp) — **draft,
belum terdaftar di `cases.inc`, belum di-build untuk device/
dijalankan; hanya lolos cek sintaks host `g++ -fsyntax-only`**.

## Definisi kategori

- **bisa-A/B** — adapter terkurasi dengan fixture buffer + seeding global
  per sisi dapat menjalankan jalur utama fungsi secara terisolasi dan
  membandingkan return + out-param + side-effect yang relevan. Cabang
  menyimpang yang disebut eksplisit (mis. interior building) boleh
  dikecualikan asal dicatat.
- **parsial** — hanya sebagian cabang yang terjangkau terisolasi
  (dunia kosong, early-exit, no-op, file ter-stage, atau fixture RW/skin
  yang belum terbukti), atau side-effect-nya hanya teramati lemah.
  Lulus di cabang itu tetap bukti A/B untuk cabang tersebut, bukan
  seluruh fungsi.
- **tidak-bisa** — butuh state game/render/streaming/file yang tidak
  dapat direproduksi terisolasi secara masuk akal (clump pemain utuh,
  texture database termuat, `PLAYER.IMG`/`CLOTHES.DAT` + registrasi
  streaming). Tetap `reversed`, alasan dicatat (sesuai level bukti di
  `device-test/README.md`).

Catatan helper bersama: banyak body memanggil helper lewat asm-label nama
asli (`CWorld::*`, `CCollision::*`, `CStreaming::*`, RenderWare). Di
`libdtrev.so` referensi yang tidak terdefinisi di sisi reversed akan
mengikat ke implementasi original, jadi A/B membandingkan logika body
dengan helper yang sama di kedua sisi — pola yang sama seperti wave
sebelumnya. Ini valid untuk body-nya, tapi bukan bukti helper-nya.

## Ringkasan jumlah

| Kelas | bisa-A/B | parsial | tidak-bisa | total |
|---|---:|---:|---:|---:|
| CPedGeometryAnalyser | 29 | 10 | 0 | 39 |
| CClothesBuilder | 8 | 18 | 2 | 28 |
| CClothes | 2 | 4 | 3 | 9 |
| CPedIK | 3 | 3 | 0 | 6 |
| CInterestingEvents | 2 | 2 | 0 | 4 |
| CPedPlacement | 0 | 4 | 0 | 4 |
| CPedStats | 1 | 0 | 0 | 1 |
| **Total** | **45** | **41** | **5** | **91** |

## Kenapa adapter generik wave13 belum memverifikasi kelompok ini

`test_wave13.cpp` sudah punya entri generik untuk semua simbol ini, tapi
seeding-nya tidak cocok untuk kelas-kelas ini (INFERENSI dari membaca
fixture-nya, bukan dari log device):

1. `CModelInfo::ms_modelInfoPtrs[i]` semuanya diarahkan ke `entBuf`,
   sehingga lane col-model di `modelInfo+0x30` berisi gabungan
   `RandomSeed`/`m_nModelIndex` (`entBuf+0x30..0x37`) — pointer liar
   untuk `ColModelOf()` yang dipakai hampir semua fungsi bounding-box.
   Ini saja cukup membuat klaster geometri-entity crash.
2. Clump multi-view wave13 bukan clump/atomic/frame yang terhubung
   (daftar atomic kosong/self-linked, frame tanpa `modelling` koheren,
   tanpa skin/hierarchy), jadi `BlendGeometry/CopyGeometry/StoreBoneArray/
   PointGunInDirection/PitchForSlope` tidak punya state yang mereka baca.
3. `CPedClothesDesc` generik kuncinya nol dan `ms_clothesRules` nol,
   jadi `PreprocessClothesDesc` berjalan tanpa rule dan jalur clothes
   masuk ke default/`GetClothesTexture` yang butuh texture DB.
4. Frame ped semuanya menunjuk buffer yang sama (`aux+0x800`) tanpa
   `pStdKeyFrame`/quat per frame, jadi IK yang merotasi quat frame
   1/5 atau bone hierarchy tidak terwakili.
5. Sektor dunia (`CWorld::ms_aRepeatSectors`) tidak di-seed kosong secara
   eksplisit di wave13, jadi fungsi LOS/placement/scan membaca state
   dunia sisa apa adanya.

Draft di sini mengganti kelimanya dengan fixture terkurasi per keluarga.

## Kebutuhan entity state (katalog fixture)

Offset di bawah TERAMATI dari header `source/` yang dikutip; seeding
dilakukan per sisi (orig/rev) sebelum tiap panggilan dan global yang
diubah di-restore sesudahnya (pola `Guards` wave13).

### F1. Ped + entity + col-model (klaster geometri, 29 bisa)

- `CPed` buffer ≥ `0x9C8`: `m_pMat` +0x18 (atau null + transform
  translate +0x08/heading +0x14), `m_nModelIndex` int16 +0x32,
  `m_vecMoveSpeed` +0x68, `m_pPedIntelligence` +0x538,
  `m_fCurrentHeading` +0x6C4, `m_LastMaterialToHaveBeenStandingOn`
  +0xEA, flags ped +0x584.
- `CEntity` buffer ≥ 0x60 (+0x738 bila dipakai sebagai vehicle):
  `m_pMat` +0x18, `m_pRwObject` +0x20, `m_nFlags` +0x28
  (`bIsTempBuilding` bit 22), `m_nModelIndex` +0x32, `m_info` +0x5A
  (type: 1 building, 3 ped, 4 object).
- `CMatrix`/`RwMatrixTag` 0x40: right +0x00, up +0x10, at +0x20,
  pos +0x30. Varian: identity, rotasi heading, miring (axis terpanjang
  berganti), tanpa matrix (heading saja).
- **Model-info + col-model (kunci yang hilang di wave13)**:
  `ms_modelInfoPtrs[modelIndex]` → buffer model-info per sisi dengan
  `m_pColModel` di +0x30 → `CColModel` (`m_boxBound` min +0x00/max
  +0x0C, `m_sphereBound` centre +0x18/radius +0x24, `m_pColData`
  +0x30) → `CCollisionData` (counts int16 +0x00 spheres/+0x02 boxes,
  `m_pSphereArray` +0x08 stride 0x14, `m_pBoxArray` +0x10 stride
  0x1C). Varian: box pendek, box tinggi >6 type-4 dengan boxes/spheres
  (jalur union volume), colData null, sphere radius kecil/besar.
  Slot `ms_modelInfoPtrs` yang dipakai disimpan & di-restore.
- Global: `CPedGeometryAnalyser::ms_fPedNominalRadius` di-seed 0,35
  (dan varian lain) per sisi; fungsi route mengubahnya sementara.
- `CPointRoute` 0x64 (count +0x00, points[8] +0x04), `CColSphere`
  0x14, array corners[4]/dirs[4]/planes[4] sebagai out-buffer berpola
  sentinel agar lane yang tidak ditulis terdeteksi.

### F2. Dunia kosong / sektor (LOS, placement, scan, wander)

- `CWorld::ms_aRepeatSectors[256]` (stride 0x18, 3 `CPtrList` head
  +0x00/+0x08/+0x10) di-nol-kan per sisi untuk varian dunia kosong;
  `ms_nCurrentScanCode`, `ms_iProcessLineNumCrossings` di-reset.
  Pola seeding sektor kosong sudah terbukti di `test_platform_world.cpp`.
- Varian terisi (parsial lanjutan): satu entity building/vehicle di
  daftar sektor yang tepat dengan col-model F1 + `m_nScanCode`, node
  `CPtrNode` (next +0x00, entity +0x08). Ini yang membuka cabang
  hit/blocked/grounded; belum termasuk draft .cpp.
- `TheCamera` (ActiveCam + `Cams[ActiveCam].Source`), `CWorld::Players`
  + `PlayerInFocus` (untuk `FindPlayerPed(-1)`), `CTimer::
  m_snTimeInMilliseconds/m_FrameCounter` di-seed sama per sisi.
- `g_surfaceInfos` untuk `IsShallowWater(materialId)`; intelligence
  task-manager (task aktif/sekunder sebagai recording fake vtable
  slot 5 `GetTaskType`, pola wave11–13) untuk `IsInAir/CanPedTargetPed`;
  scanner arrays intelligence +0x190/+0x228 (16 entity*) untuk
  `ComputeClearTarget`; pool ped (`ms_pPedPool`: objects +0x00,
  byteMap +0x08, size +0x10, stride slot 0x9C8, flag negatif = bebas)
  untuk `GetNearestPed`.

### F3. Stats / anim / streaming (clothes motion, builder request)

- `CStats::StatTypesFloat[82]`: seed [21]=fat, [23]=muscle melintasi
  ambang 500 (termasuk tepat 500 dan NaN untuk jalur rebuild-check).
- `CAnimManager::ms_aAnimAssocGroups` → array per sisi stride 0x20,
  `m_pAnimBlock` +0x00 → block buffer dengan byte loaded +0x10;
  grup 54/55/56.
- `CAnimManager::ms_aAnimBlocks` + nama "fat"/"muscular" untuk
  `GetAnimationBlockIndex`; state streaming (`CStreaming` info model
  untuk index block+25575 / 0x180..) di-snapshot untuk
  `RequestMotionGroupAnims/ReleaseGeometry/RequestGeometry`.
- `CPedClothesDesc` 0x78 (modelsKeyArray[10] +0x00,
  texturesKeyArray[18] +0x28, fat +0x70, strength +0x74) +
  `CClothes::ms_clothesRules[600]`/`ms_numRuleTags`/`ms_clothesImageId`
  + `CClothesBuilder::ms_pOldClothesState`/tiga bool changed.
- Player ped untuk clothes: `m_pRwObject` +0x20, `m_nModelIndex`
  +0x32, intelligence +0x538, playerData +0x540 → `m_pClothes` +0x08;
  model-info clothes (`m_txdIndex` +0x24, `m_pRwObject` +0x40) +
  `CTxdStore::ms_pTxdPool` (TxdDef stride 0x40, pTxd +0x00).

### F4. RenderWare raster/texture/geometry/skin (builder)

- `RwTexture` 0x68 (raster +0x00, dict +0x08, name +0x20, mask +0x40,
  filterAddressing +0x60, refCount +0x64), `RwRaster` 0x48
  (cpPixels +0x08, palette +0x10, width +0x18, height +0x1C,
  depth +0x20, stride +0x24, cType +0x2C, cFormat +0x2E),
  `RwTexDictionary` 0x30 dengan daftar tekstur terhubung benar.
- **Probe wajib sebelum mengklaim bisa**: apakah `RwRasterLock` pada
  raster CPU hasil `RwRasterCreate`+`RwRasterSetKeepCPU(true)`
  mengembalikan `cpPixels` di kedua sisi tanpa engine/GL. Di
  `test_rw2.cpp` lock adalah dispatch stub engine; jalur CPU-raster
  belum terbukti di harness ini. Karena itu semua fungsi piksel
  diklasifikasikan parsial sampai probe itu lulus.
- `RpGeometry` 0xA8 (flags +0x10, numTriangles +0x18, numVertices
  +0x1C, materials +0x28, triangles +0x38, texCoords[0] +0x48,
  morphTarget +0xA0 → verts +0x18/normals +0x20), dibuat lewat
  `RpGeometryCreate` per sisi (sudah `verified`) lalu diisi;
  `RpMaterial` 0x28. Skin: `RpSkinGeometryGetSkin/
  RpSkinAtomicGetHAnimHierarchy/RpSkinGetVertexBoneIndices/Weights`
  masih `reversed` dan membaca lane plugin geometry/atomic — offset
  plugin harus dipastikan dulu sebelum `BlendGeometry/CopyGeometry/
  ConstructGeometryAndSkinArrays` naik kelas.
- Oct-tree palette: `gOctTree` (`_ZL8gOctTree`, 0x38, vtable asli per
  sisi), `PC_Scratch`, pool oct-tree. `COctTreeBase::Init/Insert/
  ReduceBranches` masih `reversed` (dependensi, bukan target di sini).

### F5. Clump / hierarchy / frame IK

- `RwFrame` 0xC8 (parent +0x08, modelling +0x20), rantai parent 2–3
  tingkat untuk `GetWorldMatrix`.
- `AnimBlendFrameData` 0x20 (`pStdKeyFrame` +0x10 → quat RtQuat 0x10
  di awal keyframe, `boneTag` +0x18); array frame ped di ped +0x598
  (19 pointer, masing-masing buffer sendiri — bukan satu buffer
  bersama seperti wave13).
- `RpHAnimHierarchy` 0x40 (numNodes +0x04, pMatrixArray +0x08,
  pNodeInfo +0x18 stride 0x18 nodeID +0x00, currentAnim +0x38),
  `gBoneIndices[10][64]` (nama simbol original BELUM TERBUKTI —
  di source reversed non-static; adapter mencoba `gBoneIndices` lalu
  `_ZL12gBoneIndices`, kegagalan resolve dicatat bukan disembunyikan).
- Clump skin: `m_pRwObject` ped → clump; `ClumpOffset` global
  di-plant (pola wave9–11: 0x40) → clump-data dengan frames +0x20;
  `GetAnimHierarchyFromSkinClump` masih helper bersama.
- Weapon IK: slot senjata ped +0x730 stride 0x20, current weapon
  int8 +0x8DC, `CWeaponInfo::GetWeaponInfo` + `ms_aWeaponAimOffsets`
  (stride 0x18), `ms_torsoInfo`/axis IK globals di-seed nilai .data.

### F6. File / database (yang membuat tidak-bisa)

- `DATA\CLOTHES.DAT`, `TEXDB\PLAYER.IMG`, texture database
  "player"/"playerhi" (`TextureDatabaseRuntime`), `clothesIDs`.
  README device-test mengizinkan menyalin subset cache game ke files
  dir aplikasi (cache read-only); parser murni (`LoadClothesFile`,
  `LoadCdDirectory`) karena itu parsial-terstage, sedangkan jalur yang
  juga meregistrasi image/streaming atau membangun clump pemain tetap
  tidak-bisa.

## Klasifikasi per fungsi

### CPedGeometryAnalyser (39)

| Addr | Fungsi | Kategori | Alasan / state |
|---|---|---|---|
| 0x5A6F1C | ComputePedShotSide | bisa | F1: pos ped + heading |
| 0x5A6F9C | ComputePedHitSide(ped, physical) | bisa | F1: moveSpeed + dirs |
| 0x5A6FA4 | ComputePedHitSide(ped, vec) | bisa | F1; vec nol → Normalise quirk ikut teruji |
| 0x5A70A8 | ComputeEntityDirs | bisa | F1: matrix & tanpa-matrix |
| 0x5A7148 | ComputeEntityHitSide(ped, entity) | bisa | F1 lengkap (col-model) |
| 0x5A7160 | ComputeEntityHitSide(vec, entity) | bisa | F1 lengkap |
| 0x5A72E8 | ComputeEntityBoundingBoxSegmentPlanes | bisa | tail-call UncachedAll, F1 |
| 0x5A72EC | ComputeEntityHitSide(vec, dirs, planes) | bisa | murni array |
| 0x5A73D4 | ComputeEntityBoundingBoxCentre | bisa | F1 |
| 0x5A7454 | ComputeEntityBoundingBoxCentreUncachedAll | bisa | F1 |
| 0x5A74D4 | ComputeEntityBoundingBoxCorners | bisa | tail-call, F1 |
| 0x5A74D8 | ComputeEntityBoundingBoxCentreUncached | bisa | murni corners[4] |
| 0x5A7554 | ComputeEntityBoundingBoxCornersUncached | bisa | F1 + varian tall type-4; cabang interior (type1+tempBuilding → `InteriorManager_c`) dikecualikan, itu sub-cabang parsial |
| 0x5A7B38 | ComputeEntityBoundingBoxPlanes | bisa | F1 |
| 0x5A7B78 | ComputeEntityBoundingBoxPlanesUncachedAll | bisa | F1 |
| 0x5A7BB8 | ComputeEntityBoundingBoxPlanesUncached | bisa | murni corners |
| 0x5A7D54 | ComputeEntityBoundingBoxSegmentPlanesUncachedAll | bisa | F1 |
| 0x5A7E64 | ComputeEntityBoundingBoxSegmentPlanesUncached | bisa | murni corners+centre |
| 0x5A7F3C | ComputeEntityBoundingSphere | bisa | F1; sphere out 0x14 |
| 0x5A80A0 | ComputeRouteRoundEntityBoundingBox(ped, entity, target, route, mode) | parsial | mode 1/2 murni F1; mode 0 memvalidasi via `CWorld::ProcessLineOfSight` — dunia kosong F2 saja, cabang blocked butuh sektor terisi |
| 0x5A80DC | ComputeRouteRoundEntityBoundingBox(ped, start, entity, target, route, mode) | parsial | sama; route out + radius global di-restore |
| 0x5A92D0 | ComputeRouteRoundSphere | bisa | pos ped + CColSphere murni |
| 0x5A9554 | ComputeClosestSurfacePoint(ped, entity, point) | bisa | F1 |
| 0x5A95B4 | ComputeClosestSurfacePoint(vec, entity, point) | bisa | F1 |
| 0x5A9604 | ComputeClosestSurfacePoint(vec, corners, point) | bisa | murni corners |
| 0x5A9868 | GetIsLineOfSightClear(ped, target, entity, dist) | bisa | F1 box-plane murni (bukan CWorld) |
| 0x5A9AE0 | GetIsLineOfSightClear(start, end, entity) | bisa | F1 + colData sphere/box untuk `CCollision::TestLineOfSight` bersama |
| 0x5A9B68 | IsWanderPathClear | parsial | F2 dunia kosong + water level; cabang ground/water butuh sektor terisi |
| 0x5A9DFC | ComputeMoveDirToAvoidEntity | bisa | F1 |
| 0x5A9EF8 | CanPedJumpObstacle(ped, entity, vec, vec2) | parsial | tempBuilding/shallow-water/LOS-kosong terjangkau (F1+F2+surfaceInfos); cabang groundZ-found butuh dunia terisi; ped matrix wajib non-null |
| 0x5AA128 | CanPedJumpObstacle(ped, entity) | parsial | early-false + LOS dunia kosong |
| 0x5AA1C0 | CanPedTargetPoint | parsial | arah/range murni; LOS hanya dunia kosong |
| 0x5AA2A0 | CanPedTargetPed | parsial | + task sekunder intelligence; LOS dunia kosong |
| 0x5AA3E0 | IsInAir | parsial | flag/task/swim/jetpack + vertical/sphere dunia kosong; cabang grounded butuh sektor terisi |
| 0x5AA544 | GetNearestPed | bisa | F2 pool ped stride 0x9C8; return dibandingkan sebagai offset slot |
| 0x5AA608 | ComputeClearTarget | parsial | scanner arrays F2 + box F1; walk odd-crossings butuh geometri dunia |
| 0x5AA9E0 | LiesInsideBoundingBox | bisa | F1 (nama terbalik: true = di luar plane) |
| 0x5AAB3C | ComputeBuildingHitPoints | parsial | dunia kosong → crossings 0; nonzero butuh building di sektor |
| 0x5AAB90 | IsEntityBlockingTarget | bisa | F1 |

### CClothesBuilder (28)

| Addr | Fungsi | Kategori | Alasan / state |
|---|---|---|---|
| 0x541B10 | LoadCdDirectory | parsial | `PLAYER.IMG` ter-stage (F6) + `directoryBuffer`/`gPlayerImageDir` snapshot; tanpa file hanya jalur gagal |
| 0x541B50 | RequestGeometry | parsial | F3: model-info flags + directory ter-seed + snapshot streaming `RequestFile` |
| 0x541D20 | PreprocessClothesDesc | bisa | F3: rule stream semua tag 0–7 + unknown + quirk slot kondisi penuh; desc dibandingkan |
| 0x5424F0 | CreateSkinnedClump | parsial | hanya early-exit desc tak berubah → nullptr (tetap memanggil LoadCdDirectory + SetModel default); jalur bangun clump tidak-bisa |
| 0x542C98 | ConstructTextures | tidak-bisa | `GetClothesTexture` texture DB untuk semua slot |
| 0x543128 | ConstructGeometryArray | parsial | models semua 0 → nullptr semua; nonzero butuh streaming DFF + BlendGeometry |
| 0x543344 | ConstructGeometryAndSkinArrays | parsial | count 0 / geometry F4 tanpa skin; jalur skin butuh lane plugin terbukti |
| 0x543704 | DestroySkinArrays | parsial | nullptr + array hasil `new[]` adapter; efek hanya bebas memori, teramati lemah |
| 0x54373C | ReleaseGeometry | parsial | count ≤0 no-op; count >0 snapshot streaming deletable |
| 0x543774 | PutOnClothes | parsial | cabang null bisa; cabang piksel menunggu probe raster-lock F4 |
| 0x5437B8 | GetClothesTexture | tidak-bisa | texture DB player/playerhi + clothesIDs; key 0 saja tidak bermakna |
| 0x543950 | CopyTexture | parsial | `RwRasterCreate/Lock` + `RwTextureCreate` F4, probe lock dulu |
| 0x5439FC | BlendTextures(tex, fat, ripped, …, tattoo) | parsial | loop piksel F4, probe lock dulu |
| 0x543BF0 | BlendTextures(tex, fat, ripped, …) | parsial | idem, termasuk fat==ripped |
| 0x543D70 | BlendTextures(tex, fat, …) | parsial | idem, quirk alpha piksel pertama |
| 0x543EFC | StoreBoneArray | parsial | clump/atomic-by-name "normal" + hierarchy F5; `gBoneIndices` snapshot; nama frame/skin hierarchy helper bersama |
| 0x543FB4 | BlendGeometry(clump, normal, fat, ripped, …) | parsial | F4 geometry + skin bone arrays; lane plugin belum terbukti |
| 0x545254 | BlendGeometry(clump, normal, fat, …) | parsial | idem |
| 0x545E64 | CopyGeometry | parsial | idem |
| 0x546120 | BuildBoneIndexConversionTable | bisa | F5: `gBoneIndices` ter-seed + hierarchy nodeInfo; tabel out dibandingkan |
| 0x546198 | PlaceTextureOnTopOfTexture | parsial | loop piksel F4, probe lock dulu |
| 0x5462E8 | ReducePaletteSize | parsial | raster palettised + palette lock + PC_Scratch + oct-tree F4 |
| 0x5464D0 | InitPaletteOctTree | bisa | sekuens palette F4 (init→add→reduce→fill→find→shutdown per sisi) |
| 0x54650C | AddColour | bisa | dalam sekuens yang sama; return Insert dibandingkan |
| 0x54653C | ReducePaletteOctTree | bisa | dalam sekuens yang sama |
| 0x546554 | FillPalette | bisa | palette 0x400 dibandingkan dalam sekuens |
| 0x54656C | FindNearestColour | bisa | dalam sekuens; alpha 0 → 0 |
| 0x546594 | ShutdownPaletteOctTree | bisa | penutup sekuens; pool di-reset antar iterasi |

### CClothes (9)

| Addr | Fungsi | Kategori | Alasan / state |
|---|---|---|---|
| 0x540CDC | RebuildPlayer | tidak-bisa | extract/give associations, IK task abort, DeleteRwObject, world remove, ConstructPedModel, Dress — clump pemain utuh |
| 0x5412E4 | Init | tidak-bisa | registrasi `PLAYER.IMG` ke streaming + LoadClothesFile; reset gOldClothesState saja tidak cukup |
| 0x5413A8 | LoadClothesFile | parsial | `CLOTHES.DAT` ter-stage (F6); `ms_clothesRules/ms_numRuleTags` dibandingkan; termasuk quirk tag tak dikenal |
| 0x541700 | RebuildCutscenePlayer | tidak-bisa | ConstructPedModel force=true jalur bangun penuh |
| 0x541764 | ConstructPedModel | parsial | desc == oldDesc → CreateSkinnedClump nullptr: hanya timer + buat dict txd bila kosong (F3); jalur clump jadi tidak-bisa |
| 0x541848 | RebuildPlayerIfNeeded | parsial | stats sama dengan desc → no-op (F3); beda/NaN masuk RebuildPlayer tidak-bisa, jangan diuji |
| 0x5418BC | RequestMotionGroupAnims | parsial | F3 stats + anim blocks + snapshot streaming request/deletable |
| 0x54199C | GetPlayerMotionGroupToLoad | bisa | F3 stats saja, sapu ambang 500 |
| 0x541A28 | GetDefaultPlayerMotionGroup | bisa | F3 stats + assoc groups/block loaded |

### CPedIK (6)

| Addr | Fungsi | Kategori | Alasan / state |
|---|---|---|---|
| 0x5B4334 | GetWorldMatrix | bisa | F5 rantai frame + modelling; out matrix dibandingkan (return = out) |
| 0x5B45A0 | PointGunAtPosition | parsial | F5 weapon slot/skill/aim offsets + seluruh fixture PointGunInDirection |
| 0x5B46D4 | PointGunInDirection | parsial | F5 clump hierarchy + frame 1/4 + ms_torsoInfo; helper hierarchy bersama, matrix bone quirk |
| 0x5B4A0C | RotateTorso | bisa | F5 frame quat + axis globals; flag ped dibandingkan |
| 0x5B4AC0 | RotateTorsoForArm | bisa | F5 matrix/heading + frame 1/5; dead-zone dan cabang rotasi |
| 0x5B4C1C | PitchForSlope | parsial | F5 penuh + state/flags/task; cabang dead/fallen & pitch-inside lebih mudah, cabang leg-bone butuh hierarchy bone id 0x29..0x35 lengkap |

### CInterestingEvents (4 baris)

| Addr | Fungsi | Kategori | Alasan / state |
|---|---|---|---|
| 0x5BE93C | CInterestingEvents() C1 | bisa | F2 timer; buffer prefill pola, bandingkan 0x178 (vektor scan/view sengaja tak disentuh ctor) |
| 0x5BE93C | CInterestingEvents() C2 | bisa | body sama, satu case mendaftarkan kedua mangled |
| 0x5B8EF4 | Add | parsial | F2 camera/player/timer + LOS dunia kosong + reference list entity (`pReferences`/`pEmptyList`); cabang LOS-blocked butuh sektor terisi; type wajib 0..28 (unchecked quirk) |
| 0x5BEB34 | ScanForNearbyEntities | parsial | F2 sektor kosong + sektor terisi ped/vehicle ter-seed; menulis ke global `g_InterestingEvents`, bukan `this` (quirk) — snapshot keduanya |

### CPedPlacement (4)

| Addr | Fungsi | Kategori | Alasan / state |
|---|---|---|---|
| 0x5BFAD4 | IsPositionClearForPed | parsial | F2 dunia kosong → true, sentinel radius −1/maxEntities −1; cabang hit butuh sektor terisi |
| 0x5BFB50 | IsPositionClearOfCars(pos) | parsial | dunia kosong → nullptr; hit butuh vehicle di sektor |
| 0x5BFB7C | IsPositionClearOfCars(ped) | parsial | dunia kosong → nullptr; cabang type/big + ProcessColModels butuh vehicle hit + col F1 |
| 0x5BFC3C | FindZCoorForPed | parsial | dunia kosong → false, pos utuh; cabang hit butuh building/vehicle di sektor |

### CPedStats (1)

| Addr | Fungsi | Kategori | Alasan / state |
|---|---|---|---|
| 0x5C0830 | Shutdown | bisa | `ms_apPedStats` diarahkan ke array `new[]` adapter per sisi; cek pointer tidak di-nol-kan (quirk), jangan panggil dua kali (double-free) |

## Draft .cpp: cakupan dan langkah integrator

`05-ped-geometry-clothes.cpp` mengimplementasikan sebagai draft
(terkurasi, mengikuti pola `test_entity.cpp`):

- `pedgeo_pure_box` — 27 dari 29 bisa geometri (semua kecuali
  `GetNearestPed` dan `GetIsLineOfSightClear(start,end,entity)` yang
  butuh colData terisi; keduanya dispesifikasikan di tabel di atas
  dan fixture-nya sudah ada di draft, tinggal case tambahan).
- `pedgeo_nearest_ped` — pool ped F2.
- `clothes_motion_groups` — dua bisa CClothes.
- `clothes_preprocess_desc` — rule stream semua tag.
- `clothes_bone_table` — BuildBoneIndexConversionTable.
- `clothes_palette_octree` — sekuens 6 fungsi palette.
- `pedik_world_torso` — GetWorldMatrix, RotateTorso, RotateTorsoForArm.
- `interesting_events_ctor` — C1+C2.
- `pedstats_shutdown` — Shutdown.

Total draft: 27+1+2+1+1+6+3+2+1 = **44 dari 45 bisa** (kurang
`GetIsLineOfSightClear(start,end,entity)`).

Langkah integrator (di luar kelompok ini, file bersama tidak disentuh
di sini): pindahkan draft ke `device-test/native/tests/test_<nama>.cpp`
(sesuaikan include framework), daftarkan case lewat generator
`tools/gen_includes.py` (`cases.inc` generated, jangan edit tangan),
build APK, jalankan filter grup, lalu triase. Urutan prioritas:
(1) geometri F1 — hasil terbesar, fixture murni buffer;
(2) motion groups + preprocess + palette + IK bisa + ctor + shutdown;
(3) parsial dunia-kosong F2 (placement, target, IsInAir, wander,
building hit, route mode 0/1/2, Add/Scan kosong);
(4) probe raster-lock F4, baru fungsi piksel;
(5) sektor terisi untuk cabang hit/blocked/grounded;
(6) skin-plugin geometry dan clump hierarchy penuh.

Risiko/catatan jujur:

- Draft hanya lolos cek sintaks host, belum build device/jalan;
  offset dan ABI mengikuti header source,
  tapi nama simbol global `gBoneIndices` dan perilaku
  `RwRasterLock` CPU-raster BELUM TERBUKTI di harness.
- Pointer return (`GetNearestPed`, texture/geometry hasil buat)
  dibandingkan sebagai kelas/offset fixture, bukan alamat mentah
  (pola normalisasi wave13).
- Global yang di-seed wajib di-restore dalam case yang sama; fork
  per case membatasi kerusakan, tapi global bersama orig/rev
  (mis. `PC_Scratch`, sektor dunia) harus di-reset sebelum sisi kedua.
- Float: pakai `expectMem` (toleransi near-miss framework) untuk
  out-buffer dan `expectF32` untuk skalar; return int/bool eksak.
- Jangan uji cabang yang diketahui destruktif di luar fixture:
  `RebuildPlayerIfNeeded` dengan stats beda, `Shutdown` dua kali,
  `Add` dengan type di luar 0..28, `PreprocessClothesDesc` dengan
  part di luar 0..9.
