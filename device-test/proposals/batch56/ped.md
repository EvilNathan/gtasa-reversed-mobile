# Batch56 ped proposal

## Frontier batch55
- TERAMATI: `ped_wave13` 493 case, 473 pass, 0 fail, 20 crash, 0 timeout
  (`~/workspace/gtasa-results/2026-12-21-batch55/ped_wave13.jsonl`, semua
  crash signal 11). Seed mode 12 tidak menggerakkan satu pun crash.
- 20 crash `_a` mode 12 dipindah ke varian `_b` mode 13: 9, 10, 16, 17,
  18, 19, 21, 22, 26, 27, 52, 53, 244, 271, 272, 297, 301, 312, 313, 325.
- `_w344` tetap mode 11; 8 case `_u` pass tetap mode 10. Total tetap 493.
- `cases.inc` tidak disentuh; regen oleh integrator.

## Triase dan seed mode 13
Semua akar di bawah INFERENSI kuat dari source rev + fixture, BELUM
TERBUKTI di perangkat. Tidak ada `libGTASA.so` lokal untuk disasm baru;
tidak ada bug reversed nyata yang terbukti, jadi source ped tidak diubah.

1. Ctor/dtor civilian/cop/emergency (16-19, 21, 22, 26, 27, 52, 53):
   `gMatrixList` tidak pernah di-seed dan `InitMatrixArray` tidak jalan
   di harness, jadi list masih BSS kosong.
   - Ctor: `CPlaceable` mengosongkan `m_pMat`, lalu
     `CPhysical::AllocateStaticMatrix -> AddOrSteal` deref sentinel
     free/list1 yang nol — crash sebelum SetModelIndex/audio/intelligence
     yang dihipotesiskan batch55.
   - Dtor: `CPlaceable::~CPlaceable` unlink fixture `matBuf` yang lane
     `m_pPrev/m_pNext` (+0x58/+0x60) nol.
   - Mode 13: glob `gMatrixList` seed 86, size 0x278, bentuk Init
     (sentinel list1/list2/free, 8 free store link 0x68 di
     `objBuf+0x10800`, `m_pStore` ke sana), dan `matBuf` dilink ke list2
     (`pPlaceable=objBuf`) agar unlink dtor valid.
2. Cop ctor iterasi 0 (21, 22): argumen cop type 0 = COPTYPE_NORMAL,
   `GetDefaultCopModel` return -1 bila model cop belum loaded, lalu
   `SetModelIndex((uint32)-1)` membaca `ms_modelInfoPtrs[4294967295]`.
   Mode 13 (`seedMode13Side`): streaming entry 283 di-Init dan status
   +0x10 = 1 (STREAMING_STATUS_LOADED).
3. CloneAtomic (297), dtor, PreInstanceClump (301), cutscene (312):
   lane frame fixture bergeser dari layout DWARF `RwFrameLayout`
   (objectList +0xA0, child +0xB0, next +0xB8, root +0xC0, struct 0xC8);
   fixture lama seed object list +0x90, root +0xB0, nama +0xB0.
   `RpAtomicSetFrame` deref head +0xA8 yang nol, dan
   `RwFrameDestroyHierarchy` rekursi ke byte "test" sebagai child.
   Mode 13: lane frame asli, nama pindah ke slot plugin +0xC8 (offset
   plugin node-name 0xC8 khusus mode 13), frame fat/ripped cutscene
   sama, dan list light/camera clump kosong khusus dtor/PreInstance
   (lane +0x20/+0x30 adalah view texture untuk case lain).
4. ProcessControl cop/emergency (271, 272):
   - `ms_clumpPluginOffset` belum di-seed (rev -1), alpha clump dibaca/
     ditulis di clump+3. Mode 13: glob seed 87, offset 0x58 (info
     visibility sesudah struct clump, alpha +0x5C).
   - Lane `m_pPed` event handler (intel+0x68) nol; intelligence/task
     manager menunjuk pedBuf, bukan self objBuf. Mode 13: intel+0,
     +0x60, +0x68 = objBuf.
   - Fixture dibuat idle standing cop (type 6) / medic (type 18):
     standing+looking (buoyancy early-return), move/extracted velocity
     nol, move state still, ground physical dan player data null
     (jalur SkipPhysics), event scanner belum due (startTime besar),
     recording task simple + subtask self agar ManageTasks tidak
     menghapus subBuf yang bukan slot task pool, flag dont-accept-IK.
5. Rebuild/clothes (9, 10, 244, 312, 313) dan ConstructTextures (325):
   seed bersama di atas (matrix list, frame, plugin offset) dapat
   membuka jalur; downstream stream write/destroy/read, plugin
   registry, texture DB/raster lane masih discriminator BELUM TERBUKTI.

Catatan implementasi: branch seed 85 dipersempit dari `seed >= 85`
menjadi `seed == 85` agar glob baru 86/87 tidak ikut ter-seed sebagai
AEAudioHardware; seed/snapshot 86/87 diskip untuk mode <13.

## File diubah
- `device-test/native/tests/test_wave13.cpp`
- `device-test/proposals/batch56/ped.md`
- Tidak ada perubahan source ped: belum ada bug source nyata yang
  terbukti (catatan `PlayFootSteps` deref sebelum null-check belum
  cukup bukti, bisa quirk orig).

## Verifikasi lokal
- Syntax-check NDK lolos:
  `~/Android/Sdk/ndk/26.2.11394342/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android26-clang++ -O2 -std=c++17 -fPIC -fsyntax-only device-test/native/tests/test_wave13.cpp`
- Mekanis: 493 case unik, tepat 20 case `_b` mode 13, `_w344` tetap
  mode 11, 8 case `_u` tetap mode 10, tidak ada duplikasi nama.
- Glob: 163 entri, snapshot aligned 0x13C70 dari budget 0x14000;
  array glob diperbesar 176 -> 192.
- Tidak run perangkat, tidak commit/push, tidak file bersama/lib/aset/
  TARGET.md/samptest.

## Risiko / rerun integrator
- Rerun A/B perangkat wajib untuk 20 case `_b`; jangan klaim verified
  dari slice ini.
- Regresi minimum: `_w344` mode 11 dan 8 case `_u` mode 10 yang pass.
- Risiko utama: ctor downstream sesudah matrix list (audio bank loader
  lain, intelligence/task alloc, GiveWeapon), dtor audio/intelligence/
  clump-destroy sesudah unlink matrix, ProcessControl intelligence
  scan/task sesudah lane m_pPed benar, serta RW stream/plugin/texture
  downstream untuk clone/preinstance/cutscene/construct.
- Offset plugin node-name 0xC8 dan visibility clump 0x58 adalah
  INFERENSI dari ukuran struct (0xC8/0x58) + urutan registrasi;
  konsistensi fixture kedua sisi yang penting, nilai persis di binary
  BELUM TERBUKTI.
