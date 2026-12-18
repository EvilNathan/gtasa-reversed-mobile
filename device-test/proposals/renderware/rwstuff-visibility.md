# Proposal A/B device-test — RenderWare `rwstuff-visibility`

Status: **DRAFT proposal saja.** Belum diintegrasikan, belum dijalankan
di perangkat. Draft adapter terlampir (`rwstuff-visibility.cpp`)
hanya lolos syntax-check host
(`g++ -fsyntax-only -std=c++17 -Wall -Wextra -I device-test/native/tests`).
Tidak ada file bersama yang diubah. Klaim INFERENSI dari source
reversed + pola adapter yang sudah ada, kecuali yang ditandai
TERAMATI (ledger / header test / isi source).

## 1. Cakupan persis (dihitung dari ledger)

Kriteria: `subsystem=RenderWare`, `status!=verified`,
`source_file_dwarf` diawali `RwStuff/VisibilityPlugins.cpp` atau
`RwStuff/handy.cpp` (`ledger/functions-arm64.csv`, python `csv`).

- **Total = 133 fungsi, semuanya `reversed`** (VisibilityPlugins 88 +
  handy 45). Tidak satu pun ada di `device-test/native/cases.inc`
  (mangled dicocokkan persis: 0, TERAMATI).
- **8 dari 133 adalah TU-static (`_ZL…`)**: 6 di handy
  (`cbsCalcMeanBSphereCenterCB`, `cbsCalcMeanBSphereRadiusCB`,
  `GetSkinHierarchy`, `GetChildFrameHierarchy`,
  `atomicConvertToTLcb`, `atomicConvertToTScb`) + 2 di
  VisibilityPlugins (`setClumpForAllAtomicsFlagCB`,
  `clearClumpForAllAtomicsFlagCB`). Plafon klaim langsung = 125.
- 12 fungsi berukuran 4 byte (bare `ret`): 4 debug-font/ObrsPrintf +
  4 `RwIm2D*_BUGFIX` di handy (tail-call, bukan kosong — lihat §4.1),
  `AtomicDestructor`/`FrameDestructor`/`ClumpDestructor`/
  `RenderAtomic` di VisibilityPlugins.
- Tetangga TU yang **di luar** slice karena klasifikasi ledger-nya
  beda (TERAMATI): `CVisibilityPlugins::CalculateFadingAtomicAlpha`
  (0x6F9FBC, `Game/Other`, dwarf `renderer.h`) dan
  `Get2DEffectAtomicCallback` (0x6F50A0, `Game/Other`, dwarf
  `2deffect.h`). Keduanya tetap terlatih tidak langsung oleh
  `RenderEntity`/`Get2DEffectAtomic` di slice ini, tapi klaimnya
  milik slice lain.
- **Tumpang tindih yang sudah ada (TERAMATI, git status):**
  `device-test/native/tests/test_wave15_rw.cpp` (untracked, belum di
  `cases.inc`) sudah mendraft case `rw15_handy` berisi tepat 39
  fungsi publik handy. Proposal ini tidak menduplikasi draft itu;
  handy di bawah hanya klasifikasi + catatan penguat. Integrator
  memilih satu jalur klaim per fungsi, jangan dobel.

| source_file_dwarf | n | A | P | X |
|---|---:|---:|---:|---:|
| RwStuff/handy.cpp | 45 | 37 | 2 | 6 |
| RwStuff/VisibilityPlugins.cpp | 88 | 83 | 3 | 2 |
| **Total** | **133** | **120** | **5** | **8** |

## 2. Definisi kategori

- **A — bisa A/B terisolasi**: simbol publik, dipanggil langsung
  adapter dengan struktur sintetis / engine fabrikasi per sisi
  (pola `openEngine` `test_rw2.cpp`) / global di-poke per sisi,
  hasil dinormalisasi (pointer → null/non-null/indeks/kind,
  callback low32, urutan dispatch stub, isi list) lalu
  dibandingkan. Layak masuk daftar mangled `DT_TEST` → kandidat
  `verified` bila lulus di perangkat.
- **P — parsial**: publik, tapi hanya subset degenerat/dispatch
  yang terjangkau terisolasi, atau state one-shot membuat bukti
  tidak cukup untuk klaim penuh. **Tidak diklaim `verified`**
  dengan harness sekarang (5 fungsi, §4.6).
- **X — tidak bisa diklaim langsung**: 8 TU-static `_ZL`. Aturan
  header `test_rw2.cpp` (TERAMATI): static tidak pernah diklaim,
  karena `libdtrev` link `--allow-multiple-definition` sehingga
  `rev__ZL…` bisa resolve ke body TU lain yang namanya sama.
  Kedelapannya terlatih tidak langsung lewat caller publiknya
  (§4.1/§4.3) — bukti perilaku ada, klaim per-fungsi tidak.

Catatan kejujuran angka A: 120 itu optimistis **dengan syarat**
fixture pipeline sintetis §3 terbukti jalan di perangkat. 29 dari
120 adalah render callback / render-list yang mencapai
`AtomicDefaultRenderCallBack`; bila fixture itu gagal, ke-29-nya
turun ke P (A menjadi 91, P menjadi 34) dan sisanya tidak berubah.
6 A lain adalah dispatch murni (`DefinedState`, `DefinedState2d`,
4 `RwIm2D*_BUGFIX`): badan fungsinya memang hanya urutan/terusan
dispatch, jadi log stub render-state/Im2D adalah bukti lengkap
atas badannya (preseden `rw2_raster` yang mengklaim
`RwRenderStateSet/Get` lewat stub yang sama).

## 3. Infra yang dipakai ulang + satu fixture baru

Sudah terbukti di repo (TERAMATI dari `test_rw2.cpp` /
`test_rwcore.cpp` / `test_wave15_rw.cpp`):

- Engine fabrikasi per sisi (`openEngine`): memory/string/file →
  libc/stub pencatat, `stdFunc` + `fpSystem` → stub pencatat,
  render-state set/get di `eng+0x30/+0x38` → stub 30/31, Im2D di
  `eng+0x40..0x58` → stub 32–35. `DefinedState*` dan
  `RwIm2D*_BUGFIX` terbaca penuh dari log stub itu.
- Modul dibuka per sisi di offset tetap sesudah registrasi plugin
  (frame/clump/geometry/atomic di `rw2_frame`/`rw2_clump`):
  objek nyata `RwFrame/RpClump/RpAtomic/RpGeometry/RpMaterial/
  RwTexture/RwTexDictionary` per sisi untuk handy + visibility.
- Satu case = satu fork; orig dan rev berbagi proses, jadi global
  per sisi di-set/restore eksplisit di kedua library. Pointer
  dinormalisasi, float toleransi `expectMem`/`expectF32`, pad
  sentinel magnitudo besar (pelajaran `test_rwcore.cpp`).

Fixture baru yang diusulkan (INFERENSI dari source, **belum
terbukti di perangkat** — ini risiko utama proposal):

- **Pipeline sintetis satu node** agar
  `AtomicDefaultRenderCallBack` (0x2B9B08) bisa diamati tanpa GL.
  Badannya (TERAMATI `source/game/Renderer/RwClump.cpp`): pipeline
  dari `atomic+0xA0`, atau `engine + _rxPipelineGlobalsOffset +
  0x50` bila null; lalu `RxPipelineExecute(pipeline, atomic, 1)`.
  `RxPipelineExecute` (TERAMATI `P2Core.cpp`) hanya: reset heap
  bila `_rxHeapGlobal->dirty`, tulis `_rxExecCtxGlobal`, panggil
  `pipeline->nodes[0].nodeDef->nodeMethods.nodeBody(node, param)`,
  hancurkan embedded packet bila `embeddedPacketState >= 2`.
  Jadi adapter memasang `RxPipeline{numNodes=1, nodes=&node,
  embeddedPacketState=0}` + `RxPipelineNode{nodeDef=&def}` +
  `RxNodeDefinition{nodeMethods.nodeBody=recordingStub}` di
  `atomic+0xA0` (layout TERAMATI `P2Core.h`: pipeline 0x48,
  node 0x50, nodeDef 0x78, `nodeBody` di def+0x08), poke
  `_rxHeapGlobal` per sisi ke heap adapter `dirty=0`, dan stub
  mencatat `dataParam` (= atomic) lalu return 1. Yang teramati:
  render/tidak-render, jumlah, urutan, atomic mana — persis
  logika keputusan callback-nya; yang tidak terbukti: isi draw
  pipeline asli (bukan badan fungsi slice ini).
- **`emu_Enable/DisableAlphaModulate`** tidak menyentuh GL
  (TERAMATI `EmuLighting.cpp`): hanya `curAlphaModulate = alpha`,
  `alphaStack++/--`, bit `0x4` di `curShaderStateFlags`. Ketiganya
  simbol data unmangled, bisa di-poke/dibaca per sisi
  (`GetAlphaModulate()` juga ada). Reset ketiganya sebelum tiap
  run sisi; `alphaStack` boleh negatif (quirk) — bandingkan apa
  adanya.

## 4. Rencana per kelompok

### 4.1 handy.cpp (37A / 2P / 6X) — sudah didraft wave15

Case `rw15_handy` yang ada sudah mencakup 39 publiknya dengan
fixture fabrikasi + objek nyata. Klasifikasi di sini menyetujui
37 di antaranya sebagai A dan menurunkan 2 ke P (§4.6), jadi
integrator sebaiknya mengeluarkan 2 P itu dari daftar klaim
`DT_TEST` wave15 atau menerima bukti parsialnya secara sadar.
Penguat per subkelompok:

- Kosong/dispatch (8A): 4 debug-font/ObrsPrintf bare-ret (panggil,
  tidak ada efek teramati — klaim sebatas "tidak crash, tidak
  menulis apa pun" dengan buffer sentinel di sekitar argumen);
  `DefinedState/2d` urutan 17/14 `RwRenderStateSet` dari log stub
  30, fog colour dari `CTimeCycle::m_CurrentColours` yang di-poke
  (field sky-bottom uint16 divariasikan termasuk 0/0xFFFF);
  `RwIm2D*_BUGFIX` terusan argumen persis ke stub Im2D 32–35 +
  return stub diteruskan (variasikan `g_stubRet`).
- Pencarian first/second (11A): callback langsung (slot data,
  return null/objek, quirk second-object) + caller-nya di
  clump/frame/dict nyata berisi 0/1/N objek; hasil dinormalisasi
  ke indeks objek. `Get2DEffectAtomic` butuh
  `g2dEffectPluginOffset` di-poke + slot plugin geometry berisi
  null / count 0 / count >0.
- `RpClumpGetBoundingSphere` (1A, melatih 2 X): clump 0/1/N
  atomic, `useLTM` dua-duanya, flag interpolator bit1 on/off
  (resync), sphere center/radius acak, frame modelling vs LTM
  beda; null clump/sphere dan 0 atomic → nullptr (catatan:
  `b_cbsUseLTM` static ditulis sebelum cek null — tidak
  teramati, jangan diklaim). Butuh modul matrix+vector dibuka
  (invert/transform).
- Hierarchy (3A, melatih 2 X): `GetAnimHierarchyFromSkinClump`
  (offset plugin skin di-poke; atomic pertama saja yang dibaca —
  quirk), `FromFrame/FromClump` pohon frame dengan hierarchy di
  root/anak/cucu/tidak ada; pencarian anak jalan dua kali bila
  kosong (quirk, teramati hanya dari hasil akhir yang sama —
  jangan klaim jumlah traversal).
- Skin bone (1A + 2P): `SkinGetBonePositionsToTable` A penuh —
  clump skin sintetis (skin/hierarchy lewat slot plugin),
  numBones 0/1/2/N, node flags push/pop 0/1/2/3, skinToBone acak
  ortonormal; tabel dibandingkan. `SkinGet/SetBonePositions` P
  (§4.6).
- `AtomicRemoveAnimFromSkinCB` (1A): skin null / hierarchy null /
  `pAnim` null / ada (animasi dibuat via `RtAnimAnimationCreate`
  per sisi agar destroy-nya sah); sesudahnya `pAnim == nullptr`.
- Konversi TL/TS (4A, melatih 2 X): geometry flags
  `& 0x01000001` keempat kombinasi, lock/unlock modul geometry;
  clump campuran atomic lolos/gagal → return AND-nya.
- Filter tekstur (4A): material dengan/tanpa tekstur, mode
  termasuk nilai >255 (hanya low byte tersimpan di
  `texture+0x60`), selalu return true.
- `RpGeometryReplaceOldMaterialWithNewMaterial` (1A): mesh
  header sintetis (`geometry+0x90`, numMeshes u16 +0x04, mesh
  stride 0x20 material +0x00), material lama di 0/1/beberapa
  mesh, refcount material baru naik per mesh, material lama
  di-destroy (refcount turun / hilang di refcount 1 — pakai
  material nyata per sisi agar destroy sah).
- `RwTexDictionaryFindHashNamedTexture` (1A): dict nyata/sintetis
  berisi tekstur bernama beda case, hash dari `CKeyGen` sisi yang
  sama, hash tak ditemukan, dict kosong.

### 4.2 Plugin VisibilityPlugins + accessor (draft terlampir)

Semua callback plugin di sini **publik** (bukan `_ZL`), jadi bisa
dipanggil langsung — beda dengan callback plugin skin/hanim.
Draft `rwstuff-visibility.cpp` case `plugin_accessors` mencakup
28 A: ctor/copy/dtor atomic/frame/clump pada buffer sintetis
(offset plugin di-poke per sisi ke offset buffer yang sama),
`DefaultVisibilityCB`, accessor index/id/flag/userValue (satu
field uint16 bersama — urutan set/flag/clear/userValue
dibandingkan), `GetModelInfo` (index -1 → null; entri
`CModelInfo::ms_modelInfoPtrs` di-poke sentinel), hierarchy-id
frame, alpha clump, `GetClumpModelInfo`,
`SetAtomicRenderCallback` (null → `AtomicDefaultRenderCallBack`
sisi itu), `SetAlphaCB`, `GetDotProductWithCameraVector` (sweep
flag `0x30/0x0C/0x24/0x8000/0x300` + acak, `ms_pCameraPosn`
di-poke), `GetDistanceSquaredFromCamera(RwV3d*)`.

Sisa kelompok ini di luar draft, pola sama:

- `PluginAttach` (1A, case tersendiri): registrasi sebelum
  module-open frame/clump/atomic; bandingkan ketiga
  `ms_*PluginOffset` hasil (harus sama kedua sisi karena urutan
  registrasi sama), return, dan bahwa objek yang dibuat sesudah
  module-open membawa slot terinisialisasi ctor (index -1, id 0,
  frame id 0, alpha 0xFF). Quirk: return hanya mengecek offset
  atomic+clump, frame tidak. Satu kali per fork — jangan gabung
  case yang sudah membuka modul itu.
- `SetClumpForAllAtomicsFlag`/`ClearClumpForAllAtomicsFlag`
  (2A, melatih 2 X): clump nyata N atomic, flag termasuk bit
  tinggi yang terpotong uint16.
- `SetClumpModelInfo` (1A): model-info sintetis dengan vtable
  adapter (slot 5 `GetModelType` recording stub — pola vtable
  sintetis yang sama seperti §4.6), type != 6 (slot frame saja),
  type 6 + vehicleType di +0x6C ∈ {6, 8, lain} → visibilityCB
  low32 dibandingkan terhadap `VehicleVisibilityCB[_BigVehicle]`
  sisi itu (alpha menimpa high half — jangan panggil).
- `SetupVehicleVariables` (1A): clump type byte != 2 → tidak
  menulis apa pun; type 2 → `gVehicleDistanceFromCamera` terbaca
  langsung, `gAngleWithHorizontal` static hanya teramati tidak
  langsung lewat culling hi-detail (§4.4) — atur geometri
  kamera/frame untuk sudut di kedua sisi ambang 0.2.
- `GetDistanceSquaredFromCamera(RwFrame*)` (1A): frame nyata,
  LTM vs modelling dibedakan (parent bertransformasi).
- `SetRenderWareCamera` (1A): kamera sintetis (frame di +0x08),
  `TheCamera` +0xF4 (LODDistMultiplier) / +0xF8
  (GenerationDistMultiplier) dan `MobileSettings::settings+0x10`
  di-poke (0 vs bukan 0); baca balik `ms_pCamera`,
  `ms_pCameraPosn` (harus `&frame->modelling.pos`), dan kedelapan
  `ms_*Dist` float.
- `SetTextureCB` (1A): material+tekstur nyata, refcount tekstur
  lama/baru, data null.

### 4.3 Alpha list (draft terlampir sebagian)

Draft case `alpha_lists` mencakup 12 A: `Initialise` (kapasitas
20/20/200/100/50 + weaponPeds 100; sentinel dist head 0 / tail
1e8), keenam insert + `InsertEntityIntoSortedList` (routing
plain/underwater bit20/grasshouse-gasstation via
`MI_GRASSHOUSE`/`MI_GASSTATION` di-poke; entity sintetis
modelIndex +0x32, flags +0x28), urutan terurut termasuk dist
sama/negatif/1e8, list penuh (insert ke-21 alpha gagal),
`InitAlphaAtomicList`/`InitAlphaEntityList` (clear + daur ulang
free link), `RenderOrderedList` pada list adapter (urutan
tail-to-head, list kosong), `Shutdown` (store null, shutdown
kedua no-op). Walk list menormalisasi `pObj` ke indeks objek
adapter dan `RenderFn` ke kind (`RenderAtomic`/`RenderEntity`
sisi itu / adapter).

Catatan: `Initialise` mengalokasi via `new[]` di tiap library
(orig: operator new libGTASA) — INFERENSI aman di harness karena
fork; `Shutdown` wajib dipanggil sebelum `Initialise` kedua
kalau tidak leak (bukan kegagalan A/B, tapi jangan diulang
tanpa shutdown). Insert entity grasshouse saat draw-last penuh
jatuh ke list normal (quirk) — uji eksplisit dengan mengisi
draw-last sampai 50.

### 4.4 Visibility / frustum (5A)

`IsAtomicVisible`, `FrustumSphereCB`, `VehicleVisibilityCB`,
`VehicleVisibilityCB_BigVehicle` + `GetClumpAlpha` (sudah di
draft). Fixture: kamera sintetis dengan frustum planes yang
diketahui (pola `rw2_camera`; `RwCameraFrustumTestSphere` sudah
verified di luar slice), `ms_pCamera`/`ms_pCameraPosn` di-poke,
model-info sintetis dengan `m_pColModel` → sphere di +0x18,
frame LTM/modelling dibedakan. `IsAtomicVisible` memakai
modelling, bukan LTM (quirk) + resync bila byte +0x78 bit1.
`VehicleVisibilityCB` ambang `ms_vehicleLod1Dist` di kedua sisi
nilai persis. Sphere di dalam/di luar/menyentuh frustum, radius
0/negatif/besar.

### 4.5 Render callback + render list (29A bersyarat §3)

Semua dengan pipeline sintetis §3 + reset global emu alpha +
render-state stub. Input bersama: atomic/clump/frame nyata atau
sintetis dengan slot plugin terisi (id/flags, alpha clump),
`gVehicleDistanceFromCamera`, `ms_vehicleLod0/1Dist`,
`ms_bigVehicleLod0Dist`, `ms_cullCompsDist`,
`ms_cullBigCompsDist`, `ms_pedLodDist` di-poke per sisi ke nilai
yang sama, `ms_pCameraPosn` di-poke, sudut horizontal diatur
lewat `SetupVehicleVariables` (§4.2). Teramati per panggilan:
return atomic, mutasi flag 0x2000 (multi-pass LOD + really-low),
isi alpha/boat list sesudahnya (insert dist persis, termasuk
`dist+dot`, `dist-0.0001`, heli `dist+20*dotAt`,
`dist+(rightDot-upDot)` dengan quirk tanda z), log nodeBody
(render/tidak + atomic mana), `curAlphaModulate`/`alphaStack`/
`curShaderStateFlags`, log render-state.

- Fading (6A): `Setup/ResetRenderFadingAtomic` (flag model-info
  bit2 → state 11 = 2/6), `RenderAtomicWithAlpha`,
  `RenderAtomicWithAlphaCB` (type byte bit2 gate),
  `RenderFadingAtomic`, `RenderFadingClump` (semua atomic clump).
- Kendaraan/kereta/heli/boat (13A): really-low, hi-detail,
  hi-detail-alpha, big-vehicle (3), boat (3), train (2), heli
  rotor + tail rotor. Sweep dist di bawah/di atas lod0/lod1,
  flag 0x40/0x80/0x400/0x30/0x0C, dot positif/negatif, alpha
  list penuh (render langsung sebagai fallback).
- Ped/player/weapon/obj/wheel (6A): `RenderWheelAtomicCB`,
  `RenderObjNormalAtomic` (len > 8 dan dot < -0.3*len → cull;
  `RwV3dLength` butuh modul vector), `RenderPedCB` (alpha clump
  255 vs bukan), `RenderFadingClumpCB`, `RenderWeaponCB`
  (lodDistance model-info × `TheCamera`+0xF4), `RenderPlayerCB`
  (tekstur di `CWorld::Players+0x1C8` di-poke null/tekstur
  nyata; material geometry berganti tekstur + refcount).
- Render list (6A): `RenderAtomic` (dist diabaikan),
  `RenderAlphaAtomics`, `RenderBoatAlphaAtomics` (state 20 = 1
  lalu 2), `RenderFadingUnderwaterEntities`,
  `RenderFadingEntities` (`MobileSettings`+0x10 == 3 → entity
  list dirender dua kali + boat; selain itu sekali + boat;
  `_rpSkipBlend/NonblendRender` write-only global — efeknya
  hanya terbaca dari jumlah render, jangan klaim nilai skip),
  `RenderReallyDrawLastObjects` (urutan 8 render-state +
  `SetAmbientColours`/`DeActivateDirectional` dengan
  `pAmbient`/`pDirect` di-poke ke light sintetis + state 14
  ditutup null).

### 4.6 Parsial (5P) — alasan persis

1. `SkinGetBonePositions` + `SkinSetBonePositions` (handy):
   tabel tulang + flag done adalah static tanpa simbol; Get
   hanya jalan pada panggilan pertama seumur proses dan hasilnya
   hanya teramati tidak langsung lewat Set berikutnya. Satu fork
   = satu input Get per sisi, urutan Get→Set terkunci, panggilan
   kedua tidak teramati bedanya. Bukti perilaku ada (dan
   `SkinGetBonePositionsToTable` A membuktikan badan hitung yang
   sama), klaim penuh tidak. Wave15 saat ini mengklaim keduanya —
   turunkan dari daftar klaim atau terima sadar.
2. `IsClumpVisible`: tail-call pointer di slot clump yang high
   half-nya ditimpa alpha (0xFF dari ctor). Pada state realistis
   hasil ctor/`SetClumpAlpha`, panggilan ini crash kedua sisi —
   crash bersama bukan bukti kesetaraan. Hanya bisa diuji dengan
   menulis pointer callback adapter utuh menimpa slot (alpha
   menjadi high bytes pointer), yang membuktikan dispatch saja,
   bukan jalur visibility asli.
3. `RenderEntity`: jalur non-fade memanggil
   `CRenderer::RenderOneNonRoad` asli (renderer game, tidak bisa
   di-stub dari adapter) dan jalur fade memanggil
   `SetupLighting/RemoveLighting` asli + `CalculateFadingAtomicAlpha`
   (di luar slice). Yang terisolasi hanya subset: `m_pRwObject`
   null → return; urutan render-state 8/30/20 di sekitar
   panggilan yang tidak teramati itu. Tidak cukup klaim.
4. `RenderWeaponPedsForPC`: daftar kosong / ped null / weapon
   clump null hanya membuktikan urutan 6 render-state awal.
   Jalur penuh butuh CPed sintetis 0x8E0+ dengan vtable slot 20,
   hierarchy skin, `CWeaponInfo::GetWeaponInfo` asli (tabel
   global game), `CPed::SetGunFlashAlpha/GetWeaponSkill` asli,
   dan `RpClumpRender` — terlalu banyak badan asli tak
   ter-stub untuk disebut terisolasi. Anggap jalur penuh X
   sampai ada fixture ped/weapon yang terbukti.

### 4.7 Tidak bisa (8X)

8 static `_ZL` §1. Masing-masing terlatih lewat caller publik:
`cbsCalcMeanBSphere*CB` ← `RpClumpGetBoundingSphere`,
`GetSkinHierarchy` ← `GetAnimHierarchyFromSkinClump`,
`GetChildFrameHierarchy` ← `GetAnimHierarchyFromFrame/Clump`,
`atomicConvertToTL/TScb` ← `RpClumpConvertGeometryToTL/TS`,
`set/clearClumpForAllAtomicsFlagCB` ←
`Set/ClearClumpForAllAtomicsFlag`. Pastikan input caller di §4.1/
§4.2 benar-benar mengenai kedua cabang callback-nya (mis.
resync on/off, atomic gagal konversi di tengah clump), tapi
nama `_ZL` tidak masuk daftar `DT_TEST` mana pun.

## 5. State global / render context yang harus dikendalikan

| Global | Dipakai | Perlakuan adapter |
|---|---|---|
| `RwEngineInstance` + blok RwGlobals fabrikasi | render-state/Im2D dispatch, modul matrix/vector/frame/clump/geometry | pola `openEngine` rw2, swap per sisi |
| `ms_atomic/frame/clumpPluginOffset` (awal -1) | semua accessor/plugin | poke offset buffer (draft) atau `PluginAttach` asli di case tersendiri; restore |
| `ms_pCamera`, `ms_pCameraPosn` | frustum, jarak, dot, setup kendaraan | poke kamera/pos adapter; restore |
| `ms_vehicleLod0/1Dist`, `ms_bigVehicleLod0Dist`, `ms_cull*Dist`, `ms_pedLod/FadeDist`, `ms_vehicleLod0RenderMultiPassDist` | render CB, visibility | poke nilai sama kedua sisi (atau via `SetRenderWareCamera`) |
| 5 alpha list + `ms_weaponPedsForPC` | insert/render list | `Initialise` sekali per case, `Shutdown` di akhir; jangan `Initialise` dua kali tanpa shutdown |
| `gVehicleDistanceFromCamera`, `gAngleWithHorizontal` (static) | render CB kendaraan | jarak di-poke; sudut hanya via `SetupVehicleVariables` |
| `TheCamera` +0xF4/+0xF8, `MobileSettings::settings+0x10` | `SetRenderWareCamera`, weapon CB, fading entities | poke + restore |
| `CModelInfo::ms_modelInfoPtrs[]`, `MI_GRASSHOUSE`, `MI_GASSTATION`, `CWorld::Players+0x1C8`, `CGame::currArea`, `FadeDistMult`, `CRenderer::ms_fFarClipPlane/ms_lowLodDistScale` | GetModelInfo, insert entity, player CB, RenderEntity (P) | poke entri/nilai, restore |
| `CTimeCycle::m_CurrentColours` | `DefinedState` fog | poke field sky-bottom, restore |
| `g2dEffectPluginOffset`, offset plugin skin/hanim | handy hierarchy/2d-effect | poke sesuai slot sintetis |
| `curAlphaModulate`, `alphaStack`, `curShaderStateFlags` | alpha modulate | reset sebelum tiap run sisi, baca sesudah |
| `_rxHeapGlobal`, `_rxExecCtxGlobal`, `_rxPipelineGlobalsOffset` | pipeline sintetis §3 | heap adapter `dirty=0`; pipeline di `atomic+0xA0` (hindari jalur globals-offset) |
| `pAmbient`, `pDirect`, `AmbientLightColourForFrame` | `RenderReallyDrawLastObjects` | poke light sintetis, restore |
| registry plugin frame/clump/atomic | `PluginAttach` | registrasi sebelum module-open, satu kali per fork |
| static one-shot: tabel tulang handy, `b_cbsUseLTM` | SkinGet/Set (P), bounding sphere | urutan panggilan dikunci; jangan klaim isinya |

## 6. Risiko / jebakan

1. **Fixture pipeline sintetis belum terbukti** (§3): 29 A
   bergantung padanya. Buktikan dulu dengan satu case kecil
   (`RenderWheelAtomicCB`) sebelum menulis sisanya; bila
   `RxPipelineExecute` orig menyentuh state lain (heap/exec-ctx)
   yang tidak ter-poke, ke-29-nya turun P, bukan dipaksa.
2. **Klaim `_ZL`** — 8 fungsi; melanggar aturan rw2 = verified
   palsu. Daftar `DT_TEST` hanya berisi A.
3. **Pointer callback clump rusak oleh alpha** (quirk layout
   32-bit): jangan pernah memanggil lewat slot sesudah ctor/
   `SetClumpAlpha`/`SetClumpModelInfo`; bandingkan low32 + alpha
   saja. `IsClumpVisible` P karena ini.
4. **Slot frame dipakai dua arti**: hierarchy id (u64) dan
   pointer model-info clump berbagi slot yang sama; fixture yang
   mencampur keduanya dalam satu objek akan membaca sampah.
5. **One-shot / urutan terkunci**: `PluginAttach`, `Initialise`,
   `SkinGetBonePositions` tidak bisa diulang bebas dalam satu
   fork; orig dan rev harus mengalami urutan yang persis sama.
6. **Global bersama antar-run sisi**: alpha list, emu alpha,
   `gVehicleDistanceFromCamera`, render-state stub log harus
   di-reset di antara run orig dan rev, kalau tidak run kedua
   melihat sisa run pertama (list penuh, alphaStack miring).
7. **Float**: dot/dist/insert-dist murni aritmetika float —
   toleransi framework cukup; tanda dan urutan list tetap
   persis. `SetupVehicleVariables` memakai atan2/sqrt libm vs
   orig — sudut hanya teramati lewat ambang culling, jauhkan
   geometri uji dari ambang 0.2 agar tidak flaky.
8. **Destroy yang harus sah**: material/tekstur/animasi yang
   di-destroy fungsi slice (`ReplaceOldMaterial`,
   `AtomicRemoveAnimFromSkinCB`, `SetTextureCB`) harus objek
   nyata per sisi, bukan buffer sintetis, kalau tidak free
   interior crash kedua sisi.
9. **Dobel klaim handy** dengan `rw15_handy` (§1): satu fungsi
   satu daftar klaim; 2 P handy dikeluarkan dari klaim wave15.
10. Objek/model game nyata **tidak diperlukan** untuk A mana
    pun di atas; yang diperlukan struktur sintetis seukuran ABI
    + objek RW nyata dari fixture rw2. Sebaliknya jalur penuh
    `RenderEntity`/`RenderWeaponPedsForPC` memang butuh state
    game (renderer/ped/weapon) — itu di luar harness, tetap P.

## 7. Urutan pengerjaan yang disarankan (integrator)

1. `rwstuff_vis/plugin_accessors` + `alpha_lists` (draft
   terlampir, pola paling jelas, tanpa engine).
2. Handy: selesaikan `rw15_handy` yang sudah ada, keluarkan 2 P
   dari daftar klaimnya.
3. `vis_plugin_attach` + accessor sisa (§4.2) + frustum (§4.4)
   dengan fixture rw2.
4. Bukti fixture pipeline sintetis satu case
   (`RenderWheelAtomicCB`), lalu render CB + render list (§4.5).
5. Sisanya P/X dibiarkan `reversed` dengan alasan §4.6/§4.7.

## Lampiran — klasifikasi 133 fungsi

A = bisa A/B terisolasi (120), P = parsial (5), X = tidak bisa
diklaim langsung (8, semua TU-static `_ZL`).

### `RwStuff/handy.cpp`

| Kat | Addr | Fungsi |
|---|---|---|
| A | 0x6F4EB4 | `CreateDebugFont()` |
| A | 0x6F4EB8 | `DestroyDebugFont()` |
| A | 0x6F4EBC | `ObrsPrintfString(char const*, short, short)` |
| A | 0x6F4EC0 | `FlushObrsPrintfs()` |
| A | 0x6F4EC4 | `DefinedState()` |
| A | 0x6F4FB0 | `DefinedState2d()` |
| A | 0x6F5064 | `GetFirstAtomicCallback(RpAtomic*, void*)` |
| A | 0x6F5070 | `GetFirstAtomic(RpClump*)` |
| A | 0x6F50CC | `Get2DEffectAtomic(RpClump*)` |
| A | 0x6F50FC | `GetFirstObjectCallback(RwObject*, void*)` |
| A | 0x6F5108 | `GetFirstObject(RwFrame*)` |
| A | 0x6F5138 | `GetSecondObjectCallback(RwObject*, void*)` |
| A | 0x6F5150 | `GetSecondObject(RwFrame*)` |
| A | 0x6F5180 | `GetFirstFrameCallback(RwFrame*, void*)` |
| A | 0x6F518C | `GetFirstChild(RwFrame*)` |
| A | 0x6F51BC | `GetFirstTextureCallback(RwTexture*, void*)` |
| A | 0x6F51C8 | `GetFirstTexture(RwTexDictionary*)` |
| A | 0x6F51F8 | `RpClumpGetBoundingSphere(RpClump*, RwSphere*, bool)` |
| X | 0x6F5328 | `cbsCalcMeanBSphereCenterCB(RpAtomic*, void*)` |
| X | 0x6F53EC | `cbsCalcMeanBSphereRadiusCB(RpAtomic*, void*)` |
| A | 0x6F54CC | `GetAnimHierarchyFromSkinClump(RpClump*)` |
| X | 0x6F54FC | `GetSkinHierarchy(RpAtomic*, void*)` |
| A | 0x6F5524 | `GetAnimHierarchyFromFrame(RwFrame*)` |
| X | 0x6F5588 | `GetChildFrameHierarchy(RwFrame*, void*)` |
| A | 0x6F55D4 | `GetAnimHierarchyFromClump(RpClump*)` |
| P | 0x6F563C | `SkinGetBonePositions(RpClump*)` |
| P | 0x6F57E8 | `SkinSetBonePositions(RpClump*)` |
| A | 0x6F58AC | `SkinGetBonePositionsToTable(RpClump*, RwV3d*)` |
| A | 0x6F5A3C | `AtomicRemoveAnimFromSkinCB(RpAtomic*, void*)` |
| A | 0x6F5A90 | `RpAtomicConvertGeometryToTL(RpAtomic*)` |
| A | 0x6F5AE4 | `RpAtomicConvertGeometryToTS(RpAtomic*)` |
| A | 0x6F5B34 | `RpClumpConvertGeometryToTL(RpClump*)` |
| X | 0x6F5B68 | `atomicConvertToTLcb(RpAtomic*, void*)` |
| A | 0x6F5BC0 | `RpClumpConvertGeometryToTS(RpClump*)` |
| X | 0x6F5BF4 | `atomicConvertToTScb(RpAtomic*, void*)` |
| A | 0x6F5C48 | `forceLinearFilteringMatTexturesCB(RpMaterial*, void*)` |
| A | 0x6F5C58 | `SetFilterModeOnAtomicsTextures(RpAtomic*, RwTextureFilterMode)` |
| A | 0x6F5C80 | `forceLinearFilteringAtomicsCB(RpAtomic*, void*)` |
| A | 0x6F5CB8 | `SetFilterModeOnClumpsTextures(RpClump*, RwTextureFilterMode)` |
| A | 0x6F5CDC | `RpGeometryReplaceOldMaterialWithNewMaterial(RpGeometry*, RpMaterial*, RpMaterial*)` |
| A | 0x6F5D78 | `RwTexDictionaryFindHashNamedTexture(RwTexDictionary*, unsigned int)` |
| A | 0x6F5DCC | `RwIm2DRenderPrimitive_BUGFIX(RwPrimitiveType, RwOpenGLVertex*, int)` |
| A | 0x6F5DD0 | `RwIm2DRenderIndexedPrimitive_BUGFIX(RwPrimitiveType, RwOpenGLVertex*, int, unsigned short*, int)` |
| A | 0x6F5DD4 | `RwIm2DRenderTriangle_BUGFIX(RwOpenGLVertex*, int, int, int, int)` |
| A | 0x6F5DD8 | `RwIm2DRenderLine_BUGFIX(RwOpenGLVertex*, int, int, int)` |

### `RwStuff/VisibilityPlugins.cpp`

| Kat | Addr | Fungsi |
|---|---|---|
| A | 0x6F93AC | `CVisibilityPlugins::AtomicConstructor(void*, int, int)` |
| A | 0x6F93D0 | `CVisibilityPlugins::AtomicCopyConstructor(void*, void const*, int, int)` |
| A | 0x6F93FC | `CVisibilityPlugins::AtomicDestructor(void*, int, int)` |
| A | 0x6F9400 | `CVisibilityPlugins::FrameConstructor(void*, int, int)` |
| A | 0x6F9414 | `CVisibilityPlugins::FrameCopyConstructor(void*, void const*, int, int)` |
| A | 0x6F942C | `CVisibilityPlugins::FrameDestructor(void*, int, int)` |
| A | 0x6F9430 | `CVisibilityPlugins::ClumpConstructor(void*, int, int)` |
| A | 0x6F9458 | `CVisibilityPlugins::DefaultVisibilityCB(RpClump*)` |
| A | 0x6F9460 | `CVisibilityPlugins::ClumpCopyConstructor(void*, void const*, int, int)` |
| A | 0x6F9478 | `CVisibilityPlugins::ClumpDestructor(void*, int, int)` |
| A | 0x6F947C | `CVisibilityPlugins::PluginAttach()` |
| A | 0x6F954C | `CVisibilityPlugins::Initialise()` |
| A | 0x6F994C | `CVisibilityPlugins::Shutdown()` |
| P | 0x6F99F4 | `CVisibilityPlugins::RenderWeaponPedsForPC()` |
| A | 0x6F9C58 | `CVisibilityPlugins::SetModelInfoIndex(RpAtomic*, int)` |
| A | 0x6F9C6C | `CVisibilityPlugins::GetModelInfoIndex(RpAtomic*)` |
| A | 0x6F9C80 | `CVisibilityPlugins::GetModelInfo(RpAtomic*)` |
| A | 0x6F9CB0 | `CVisibilityPlugins::SetAtomicId(RpAtomic*, int)` |
| A | 0x6F9CC8 | `CVisibilityPlugins::SetAtomicFlag(RpAtomic*, unsigned short)` |
| A | 0x6F9CE8 | `CVisibilityPlugins::SetClumpForAllAtomicsFlag(RpClump*, int)` |
| X | 0x6F9CF8 | `setClumpForAllAtomicsFlagCB(RpAtomic*, void*)` |
| A | 0x6F9D18 | `CVisibilityPlugins::ClearAtomicFlag(RpAtomic*, unsigned short)` |
| A | 0x6F9D38 | `CVisibilityPlugins::ClearClumpForAllAtomicsFlag(RpClump*, int)` |
| X | 0x6F9D48 | `clearClumpForAllAtomicsFlagCB(RpAtomic*, void*)` |
| A | 0x6F9D68 | `CVisibilityPlugins::GetAtomicId(RpAtomic*)` |
| A | 0x6F9D80 | `CVisibilityPlugins::SetUserValue(RpAtomic*, unsigned short)` |
| A | 0x6F9D98 | `CVisibilityPlugins::GetUserValue(RpAtomic*)` |
| A | 0x6F9DB0 | `CVisibilityPlugins::SetupVehicleVariables(RpClump*)` |
| A | 0x6F9E50 | `CVisibilityPlugins::GetDistanceSquaredFromCamera(RwFrame*)` |
| A | 0x6F9E98 | `SetAlphaCB(RpMaterial*, void*)` |
| A | 0x6F9EA0 | `CVisibilityPlugins::RenderWheelAtomicCB(RpAtomic*)` |
| A | 0x6F9EC4 | `CVisibilityPlugins::RenderObjNormalAtomic(RpAtomic*)` |
| A | 0x6F9F84 | `CVisibilityPlugins::RenderAtomicWithAlpha(RpAtomic*, int)` |
| A | 0x6FA084 | `CVisibilityPlugins::SetupRenderFadingAtomic(CBaseModelInfo*, int)` |
| A | 0x6FA09C | `CVisibilityPlugins::ResetRenderFadingAtomic(CBaseModelInfo*)` |
| A | 0x6FA0B4 | `CVisibilityPlugins::RenderFadingAtomic(CBaseModelInfo*, RpAtomic*, int)` |
| A | 0x6FA134 | `CVisibilityPlugins::RenderAtomicWithAlphaCB(RpAtomic*, void*)` |
| A | 0x6FA180 | `CVisibilityPlugins::RenderFadingClump(CBaseModelInfo*, RpClump*, int)` |
| A | 0x6FA1E8 | `CVisibilityPlugins::RenderVehicleReallyLowDetailCB(RpAtomic*)` |
| A | 0x6FA290 | `CVisibilityPlugins::GetClumpAlpha(RpClump*)` |
| A | 0x6FA2A8 | `CVisibilityPlugins::GetDotProductWithCameraVector(RwMatrixTag*, RwMatrixTag*, unsigned int)` |
| A | 0x6FA3AC | `CVisibilityPlugins::RenderVehicleHiDetailCB(RpAtomic*)` |
| A | 0x6FA4D0 | `CVisibilityPlugins::RenderVehicleHiDetailAlphaCB(RpAtomic*)` |
| A | 0x6FA6CC | `CVisibilityPlugins::InsertAtomicIntoSortedList(RpAtomic*, float)` |
| A | 0x6FA768 | `CVisibilityPlugins::RenderHeliRotorAlphaCB(RpAtomic*)` |
| A | 0x6FA8A8 | `CVisibilityPlugins::RenderHeliTailRotorAlphaCB(RpAtomic*)` |
| A | 0x6FA9FC | `CVisibilityPlugins::RenderTrainHiDetailCB(RpAtomic*)` |
| A | 0x6FAB20 | `CVisibilityPlugins::RenderTrainHiDetailAlphaCB(RpAtomic*)` |
| A | 0x6FAD34 | `CVisibilityPlugins::RenderVehicleReallyLowDetailCB_BigVehicle(RpAtomic*)` |
| A | 0x6FAD7C | `CVisibilityPlugins::RenderVehicleHiDetailCB_BigVehicle(RpAtomic*)` |
| A | 0x6FAE80 | `CVisibilityPlugins::RenderVehicleHiDetailAlphaCB_BigVehicle(RpAtomic*)` |
| A | 0x6FB07C | `CVisibilityPlugins::RenderVehicleLoDetailCB_Boat(RpAtomic*)` |
| A | 0x6FB124 | `CVisibilityPlugins::RenderVehicleHiDetailCB_Boat(RpAtomic*)` |
| A | 0x6FB1A4 | `CVisibilityPlugins::RenderVehicleHiDetailAlphaCB_Boat(RpAtomic*)` |
| A | 0x6FB2C4 | `CVisibilityPlugins::InsertAtomicIntoBoatSortedList(RpAtomic*, float)` |
| A | 0x6FB360 | `SetTextureCB(RpMaterial*, void*)` |
| A | 0x6FB384 | `CVisibilityPlugins::RenderPlayerCB(RpAtomic*)` |
| A | 0x6FB3CC | `CVisibilityPlugins::RenderPedCB(RpAtomic*)` |
| A | 0x6FB488 | `CVisibilityPlugins::RenderFadingClumpCB(RpAtomic*)` |
| A | 0x6FB4F4 | `CVisibilityPlugins::RenderWeaponCB(RpAtomic*)` |
| A | 0x6FB58C | `CVisibilityPlugins::GetClumpModelInfo(RpClump*)` |
| A | 0x6FB5A4 | `CVisibilityPlugins::SetAtomicRenderCallback(RpAtomic*, RpAtomic* (*)(RpAtomic*))` |
| A | 0x6FB5BC | `CVisibilityPlugins::SetRenderWareCamera(RwCamera*)` |
| A | 0x6FB6EC | `CVisibilityPlugins::IsAtomicVisible(RpAtomic*)` |
| A | 0x6FB75C | `CVisibilityPlugins::SetFrameHierarchyId(RwFrame*, unsigned long long)` |
| A | 0x6FB770 | `CVisibilityPlugins::GetFrameHierarchyId(RwFrame*)` |
| A | 0x6FB784 | `CVisibilityPlugins::FrustumSphereCB(RpClump*)` |
| A | 0x6FB7F0 | `CVisibilityPlugins::VehicleVisibilityCB(RpClump*)` |
| A | 0x6FB8C0 | `CVisibilityPlugins::VehicleVisibilityCB_BigVehicle(RpClump*)` |
| A | 0x6FB92C | `CVisibilityPlugins::SetClumpModelInfo(RpClump*, CClumpModelInfo*)` |
| P | 0x6FB9AC | `CVisibilityPlugins::IsClumpVisible(RpClump*)` |
| A | 0x6FB9C0 | `CVisibilityPlugins::SetClumpAlpha(RpClump*, int)` |
| A | 0x6FB9D8 | `CVisibilityPlugins::InitAlphaAtomicList()` |
| A | 0x6FBA24 | `CVisibilityPlugins::InitAlphaEntityList()` |
| A | 0x6FBB48 | `CVisibilityPlugins::RenderAtomic(void*, float)` |
| A | 0x6FBB4C | `CVisibilityPlugins::InsertEntityIntoSortedList(CEntity*, float)` |
| P | 0x6FBCB4 | `CVisibilityPlugins::RenderEntity(void*, float)` |
| A | 0x6FBF40 | `CVisibilityPlugins::InsertEntityIntoReallyDrawLastList(CEntity*, float)` |
| A | 0x6FBFDC | `CVisibilityPlugins::InsertEntityIntoUnderwaterList(CEntity*, float)` |
| A | 0x6FC078 | `CVisibilityPlugins::InsertObjectIntoSortedList(void*, float, void (*)(void*, float))` |
| A | 0x6FC10C | `CVisibilityPlugins::InsertAtomicIntoReallyDrawLastList(RpAtomic*, float)` |
| A | 0x6FC1A8 | `CVisibilityPlugins::RenderAlphaAtomics()` |
| A | 0x6FC1EC | `CVisibilityPlugins::RenderOrderedList(CLinkList<CVisibilityPlugins::AlphaObjectInfo>&)` |
| A | 0x6FC22C | `CVisibilityPlugins::RenderBoatAlphaAtomics()` |
| A | 0x6FC284 | `CVisibilityPlugins::RenderFadingEntities()` |
| A | 0x6FC398 | `CVisibilityPlugins::RenderFadingUnderwaterEntities()` |
| A | 0x6FC3DC | `CVisibilityPlugins::RenderReallyDrawLastObjects()` |
| A | 0x6FC490 | `CVisibilityPlugins::GetDistanceSquaredFromCamera(RwV3d*)` |
