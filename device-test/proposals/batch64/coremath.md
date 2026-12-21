# Batch64 — COREMATH/WORLD (triase batch63)

- Basis TERAMATI: HEAD `acce3f9`, verified
  15.890/18.265, hasil
  `~/workspace/gtasa-results/2026-12-22-batch63/`:
  batch2_coremath 9/10 (init kini fail bernama,
  bukan crash: altstack batch63 bekerja),
  batch3_coremath 6/8 (renderer crash kedua sisi
  sesudah VIRT@48, loaders setupcommon fabdiff),
  batch4_coremath 3/9 (cam/camdw/camera/worldphys/
  firerope/loaders fail; loaders maju ke #3
  Load2dEffect), batch5_coremath 12/12,
  batch3world 39/39, world 9/9, wave30 15/15,
  wave55 9/13 (mirror crash; diag setup+orig
  lulus, diag rev crash). world2 124/131 di luar
  izin edit slice ini, tidak disentuh.
- Tanpa commit/push/ADB/build APK. Syntax-check
  host `g++ -fsyntax-only -std=c++17` bersih:
  test_batch2/3/4_coremath.cpp, test_wave55.cpp,
  SurfaceInfos.cpp, FileLoader.cpp (warning
  offsetof lama saja). **Tidak ada klaim verified
  dari batch ini**; verified hanya sesudah rerun
  A/B perangkat.
- Diff file lain di working tree bukan milik
  slice ini.

## Fix batch64 (per firstFail batch63)

1. **batch4 loaders #3 Load2dEffect** (logdiff@5
   orig Add2dEffect(F5,F22+4104) vs rev
   F22+4100): TERAMATI `CStore<T,N>` rev menaruh
   `m_items` di +0x04 untuk T alignment 4
   (C2dEffect), orig selalu +0x08. Pad eksplisit
   `m_pad04` di CStore (ModelInfo.h) +
   VALIDATE_OFFSET/SIZE CStore<C2dEffect,100>
   (items +0x8, size 0x1908). Store model-info
   alignment 8 tidak berubah layout.
2. **batch2 init SurfaceInfos** (fabdiff
   F0+0xa0 canClimb orig 1/rev 0, F0+0xf8 skid
   byte orig 0x2B/rev 0x33, +58 kata): dua akar.
   (a) Fixture: baris surfinfo TARMAC 25 int /
   GRASS 27 int, format sscanf 29 int + bullet:
   sscanf berhenti di token bullet, sisa lokal
   sampah stack beda sisi. Baris dilengkapi
   29 int di kedua script init. (b) Source:
   loader skidmark rev tertukar (SANDY=1/
   MUDDY=2); byte orig 0x2B = adhesion 3 |
   skid 1<<3 | friction 1<<5 membuktikan
   MUDDY=1 sesuai eSkidmarkType. Fix
   SurfaceInfos.cpp/.h, klaim lama "swapped"
   dikoreksi.
3. **batch3 renderer scan+construct+request**
   (crash kedua sisi sig11, last=VIRT@48(F5,
   ret=1), want-missing RequestObjectsInDirection):
   TERAMATI slot6 = GetTimeInfo, preset allVirt(1)
   mengembalikan 1; ShouldModelBeStreamed
   (callback RequestObjectsInFrustum) deref
   time=1. Preset slot6 null hanya script ini;
   lanjut m_pColModel fab6 ter-seed radius 2.
   Construct/Request sesudahnya belum pernah
   teramati tuntas di script ini.
4. **batch3 loaders setupcommon+mutasi**
   (fabdiff F5+0x6a8 ptr heap beda, F22+0x7f98
   pola 0x80 orig vs ptr heap rev, +58 kata;
   objectdata+cddirectory lulus sesudah split
   batch63): TERAMATI disasm SetupCommonData
   0x553C18: pool alloc 0x20, storage
   operator new[] 0xA8C0 tanpa konstruksi,
   flags 50 semua 0x80 — sama rev. AddRemap
   badan asli kedua sisi (tanpa slot GOT rev)
   menulis literal name ke m_remaps[4] di
   F5+0x6a8 (36 remap semua ke fab5 preset),
   alamat literal beda per DSO. AddRemap kini
   di-entry-hook kedua sisi ke perekam sink
   (pola wave55, orig 0x4606D0 / rev rev_…),
   want AddRemap[sink] ditambah. F22/F23
   BELUM TERBUKTI akarnya; rerun sesudah hook
   yang menentukan sisa fabdiff.
5. **batch4 cam #0 Process** (logdiff@1/39,22
   orig AllocateMatrix(F15) vs rev
   GetInputType): TERAMATI statik file
   vecPedPosEst/vecPedPosTrend (nm orig
   0xBBB740/0xBBB74C) tidak ada di tabel global
   batch4, jadi nilai sisa script sebelumnya
   beda orig/rev dan cabang snap Process beda
   (disasm orig: snap -> heading AllocateMatrix
   tanpa GetInputType; rev dist kecil ->
   GetInputType). Kedua statik masuk tabel
   global (revName rev__ZL…), seedGlobalsDefault
   menolkan tiap script.
6. **batch4 cam/camdw GetTaskJetPack**
   (camdw #0 logdiff@1 orig JetPack(F21,ret=F22)
   vs rev Normalise): sink 583 dilepas di
   cam+camdw, pola swim/climb batch63. Intel
   fab21 valid ter-seed, badan asli return null
   kedua sisi, bukan preset fab22 non-null.
7. **batch4 camera #3 CamControl** (logdiff@6
   orig FindPlayerVehicle(-1,0,ret=F16) vs rev
   IsCoop): sink 40 FindPlayerVehicle + 106
   IsCoopGameGoingOn dilepas di camera saja;
   masing-masing inline/absen di satu sisi.
   Badan asli: Players pPed fab15 m_pVehicle
   nol -> null (bukan preset fab16), coop
   global nol -> false. INFERENSI aman di seed
   ini; cabang hidup tetap teramati state/log.
8. **batch4 worldphys #0 ProcessCollision**
   (logdiff@3/484,8 orig GetIsTouching(F2,vec,
   2.0,ret=0) vs rev ApplyTurnSpeed): sink 590
   GetIsTouching dilepas di worldphys, pola
   operator* batch63 (rev inline). Badan asli
   menghitung dari seed sama kedua sisi.
9. **wave55 mirror** (diag setup+orig lulus,
   diag rev crash sig11 restore+setup):
   INFERENSI kuat akses rev ke
   StoreMatrixForMirror/renderQueue (global
   terdefinisi di libdtrev) lewat adrp
   PC-relatif, bukan GOT yang di-patch (slot
   ketemu = reloc definisi); PushMirrorCommand
   deref renderQueue rev asli yang null.
   Global rev di-resolve revNamed dan
   disinkronkan langsung per run
   (syncMirrorIn/Out: store fixture <-> global
   rev, renderQueue rev = queue fixture),
   termasuk diag rev. BELUM TERBUKTI sampai
   rerun; bila masih crash, akar di badan/
   entry-hook rev, bukan lagi global.

## Sisa belum disentuh (akar berlabel)

- **batch4 firerope** (3/21 fail, beda float
  CRope::Update F22+0x808 dst, +66 kata):
  urutan aritmetika per disasm, di luar bukti
  batch63; tidak dinormalisasi (melemahkan
  oracle float).
- **batch4 cam/camera/worldphys/loaders sisa**:
  log total masih jauh beda (cam 39 vs 22,
  worldphys 484 vs 8); satu sink dilepas /
  satu seed tidak diklaim menutup case.
  firstFail rerun yang menentukan.
- **batch3 loaders F22/F23** sesudah hook
  AddRemap: belum teramati.
- **world2** (streaming Init crash, glass
  crash, sprite_gxt IsPointInsideLine 53/275):
  file di luar izin edit slice ini.

## Delta / plafon

- Simbol di case gagal slice ini: 94 (batch2
  init 4, batch3 renderer 14 + loaders 11,
  batch4 cam 14 + camdw 13 + camera 13 +
  worldphys 7 + firerope 6 + loaders 10,
  wave55 mirror 2).
- Kandidat terdekat bila rerun bersih: batch2
  init 4 (dua akar teridentifikasi persis:
  baris fixture + skidmark), batch3 renderer
  14 (null-deref GetTimeInfo), wave55 mirror 2
  (sinkronisasi global rev). Sisanya membuka
  firstFail berikutnya, bukan delta yang
  dijanjikan. Plafon slice ini +94 -> 15984
  bila semua case gagal lulus.
- Rerun diminta integrator: `wave55
  batch2_coremath batch3_coremath
  batch4_coremath`. Baca diag mirror rev
  (crash/lulus), fabdiff loaders batch3
  sesudah hook, dan firstFail baru
  cam/camdw/camera/worldphys/loaders batch4.
