# Batch45 — frontier ped clothes/RW: mode-4 `_y` (18 simbol)

HEAD `3d981ae`, verified 14.952/18.265. Sumber: jsonl
batch43 `ped_wave13` (386 pass/19 fail/192 crash/5 timeout
dari 602; ped tidak di-rerun batch44) + batch44
`animation_wave15` 549/636, ledger, source reversed,
disasm lib asli `device-test/build/lib/arm64-v8a/
libGTASA.so` (hanya baca). Label: TERAMATI = jsonl/
source/disasm/nm dibaca; INFERENSI = deduksi;
BELUM TERBUKTI = butuh rerun perangkat. File diubah:
`device-test/native/tests/test_wave13.cpp` + file ini.
Tidak commit/push/run perangkat; file bersama/ledger/
samptest/TARGET.md tidak disentuh. **cases.inc wajib
regen integrator** (18 case `_y` baru) sebelum rerun.
Tidak ada klaim verified; tidak ada badan source yang
terbukti salah ronde ini — semua akar di fixture.

## 1. Angka frontier (TERAMATI)

ped_wave13 reversed never-pass 95 simbol (batch44
vehicle-ped-tasks §2): clothes/RW = CClothesBuilder 25 +
CClothes 6 + callback RW 6 + TryClothes 1 = 38, plus
COctTree::operator new, WriteRaster, SetFat/MuscleStat.
animation_wave15 never-pass 32 (anim/cutscene file
loader, heap, IK, CCutsceneObject ctor/dtor) — di luar
klaster clothes/RW, tidak dikerjakan; catatan §4.

## 2. Akar terbukti + fix (mode-4 `_y`, 18 simbol)

### (a) Statik TU palette tidak ter-seed di sisi orig (6+1)

TERAMATI: `_ZL8gOctTree` (0xC3EC18), `_ZL13gOctTreePool`
(0xC43638), `_ZL9octNumber` (0xC43658),
`_ZL12octReducible` (0xC43660) adalah simbol lokal
(symtab) di lib asli — tidak ada di dynsym dan bukan
baris ledger, jadi loader `OrigSym` mengembalikan null
dan `installGlobals` meng-alias seed/snapshot ke storage
reversed. Badan orig jalan di state internal tak
ter-seed: gOctTree hasil global-ctor (leaf=false, cc=0,
anak -1, noOfColsLeft/includeAlpha BSS 0), pool storage
null. Akibat per badan (source OctTree.cpp/
OctTreeBase.cpp/ClothesBuilder.cpp): AddColour turun
InsertTree -> operator new deref `m_aFlags[1]` di pool
null; FindNearestColour PoolGet(-1); ReducePaletteOctTree
ReduceOnce dengan octReducible null; FillPalette no-op
orig vs leaf-write rev; InitPaletteOctTree fail-diff
glob @36870 (gOctTree+0xE anak[0] orig=00 rev=ff —
snapshot orig membaca storage rev, bukan statik orig).
Seed27 juga menamai vtable yang tidak ada
(`_ZTV11COctTreeBase`, yang benar `_ZTV12COctTreeBase`),
jadi pohon rev membawa vtable generik.

Fix mode 4: seed statik orig asli di dladdr-base +
offset symtab di atas (pola batch23/25/26) dan storage
rev dengan vtable COctTreeBase asli; snapshot orig
membaca statik asli; pool di-seed lewat panggilan
`COctTree::InitPool(aux+0x3800, 0x310)` tiap sisi
sebagai setup tak terklaim (simbol pool rev terpecah
`.0`–`.3`, tak ter-resolve; snapshot pool dikecualikan
mode 4 — efeknya mendarat di aux flags/return/gOctTree).
Lane pohon: leaf, cc=1, anak -1, rgb 128/64/32,
noOfColsLeft=256. Membuka: AddColour, FillPalette,
FindNearestColour, InitPaletteOctTree,
ReducePaletteOctTree, COctTree::operator new (6).

### (b) RwEngineInstance null (texture/callback RW, 9)

TERAMATI: RwRasterLock/Unlock/LockPalette/
UnlockPalette dispatch lewat tabel fungsi
RwEngineInstance+0xF8/0x100/0x138/0x140 (RwRaster.cpp),
RwRasterCreate +0xA0, RwRasterDestroy +0xA8, freelist
alloc/free +0x268/0x270; engine null di proses test,
jadi BlendTextures x3, PlaceTextureOnTopOfTexture,
PutOnClothes, CopyTexture, RemoveTexturesCB crash
sebelum menyentuh raster fixture (yang sudah koheren
sejak mode 2). InstanceAtomicCB crash di render
callback atomic+0x70 yang null; RecurseFrameChildren
VisibilityCB di object-list frame+0xA0 yang null
(head->next null); RecurseFrameChildrenToCloneCB di
RwFrameCreate/MarkDirty (dirty list engine+0x168).

Fix mode 4: blok engine palsu per sisi (lock =
cpPixels raster+0x08, lock-palette = palette+0x10,
create mengisi stride/cpPixels, alloc = satu blok
statik di-nol-kan ulang agar lane hasil sama alamatnya
di kedua sisi, free no-op, dirty list self-link),
lane frame object-list self-link + anak null + render
callback stub, root frame induk = dirinya +
privateFlags dirty. Membuka: BlendTextures x3,
PlaceTextureOnTopOfTexture, PutOnClothes, CopyTexture,
RemoveTexturesCB, InstanceAtomicCB,
RecurseFrameChildrenVisibilityCB,
RecurseFrameChildrenToCloneCB (10).

### (c) Argumen/lane generik salah bentuk (2)

- DestroySkinArrays: kind generik `ky` menyerahkan
  buffer fixture ke `delete[]` — crash free kedua sisi.
  Mode 4 menyerahkan argumen heap calloc.
- BuildBoneIndexConversionTable: gBoneIndices tak
  ter-seed (nol: boneId 0 terus, RpHAnimIDGetIndex atas
  hierarchy=clumpBuf liar). Mode 4: glob gBoneIndices
  baru di akhir kGlobs (baris 5,7,-1 / 6,-1 / 9,-1;
  seed hanya mode >=4) + view hierarchy di clumpBuf
  (numNodes=4, pNodeInfo aux+0x3F00, nodeID 5..8).

## 3. Perkiraan terbuka + risiko

- Terbuka bila `_y` pass: sampai **18 simbol**
  (daftar §2). BELUM TERBUKTI — ekor yang baru terlihat
  di rerun bisa menggagalkan sebagian: plugin-registry
  init/deinit atas registry statik kosong
  (CopyTexture/RemoveTexturesCB/RecurseToClone,
  INFERENSI aman: daftar plugin null), MarkDirty/
  RwFrameTransform atas matriks fixture
  (RecurseToClone), diff heap-pointee lane hasil
  (dimatikan lewat blok alloc statik yang sama).
- Risiko: offset statik orig dari symtab lib terkunci
  (target hash tetap; pola sama dengan fixture lain);
  glob baru gBoneIndices di akhir kGlobs menggeser
  globBytes tapi bukan offset glob lama, seed-nya
  ter-gate mode >=4 sehingga case lama tak berubah;
  engine palsu hanya terpasang mode >=4 dan di-restore
  di destruktor Guards; base/_v/_x tidak disentuh.
- Rerun diminta: regen cases.inc, run ped_wave13 penuh
  (602 + 18 `_y`), perhatikan khusus 18 case `_y` dan
  apakah case lama berubah status.

## 4. Sisa frontier clothes/RW (tidak dikerjakan)

- Geometri/skin (BlendGeometry x2, CopyGeometry,
  StoreBoneArray, ConstructGeometryArray,
  ConstructGeometryAndSkinArrays, CreateSkinnedClump):
  butuh atomic hidup di clump + nama frame plugin
  (gPluginOffset TU-statik 0xC885C0 orig; salinan rev
  lokal tak ter-ekspor dan offsetnya berubah tiap
  build, jadi lane FindAtomicFromNameCB/CloneAtomic
  ToFrameCB juga tertahan di sini) + skin plugin.
- Tekstur database/file (GetClothesTexture,
  ConstructTextures, CClothes Init/LoadClothesFile/
  Rebuild*/ConstructPedModel, TryClothes,
  SetFat/MuscleStat, LoadCdDirectory, RequestGeometry,
  PreInstanceClump, WriteRaster): TextureDatabase
  Runtime/stream/file hidup; WriteRaster menulis PNG
  ke file, lane-nya bukan fixture murni.
- ReducePaletteSize: argumen colors kecil (0..2) membuat
  target ReduceBranches 254..256 tak tercapai dari
  noOfColsLeft sesudah insert — ReduceOnce deref
  kandidat null di kedua sisi (quirk asli, TERAMATI
  source); butuh lane argumen colors besar, bukan
  sekadar seed.
- animation_wave15: CCutsceneObject ctor fail-diff
  self @445 orig=40 rev=00 (C1/C2) kandidat bug
  badan/fixture di luar klaster clothes/RW — belum
  dibuktikan disasm ronde ini, dicatat untuk slice
  anim/cutscene.

## 5. Cek (TERAMATI)

- NDK `aarch64-linux-android26-clang++ -O2 -std=c++17
  -fPIC -fsyntax-only` bersih untuk test_wave13.cpp.
- Diff slice ini hanya test_wave13.cpp (+~350 baris,
  aditif; 2 baris lama berubah: signature enrichSide
  dan panggilan-nya) + file ini; perubahan worker lain
  di tree tidak disentuh.
