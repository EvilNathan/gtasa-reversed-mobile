# Batch11 integrasi (2026-12-19, ADB offline)

6 worker host: kelas-e-vtable, kelas-e-extern, warn-arraybounds
(entity+sisa), warn-maybe-uninit, warn-strict-aliasing.
ctest host 1313/1313 sesudah integrasi. Verified tidak naik
(butuh A/B perangkat; ADB SM-A5560 offline, CONNECT ditutup).

Diterapkan:
- Kelas E extern: 3 global Camera berlabel _ZL… persis,
  6 konstanta TaskComplexGangFollower, komentar import
  libSCAnd (EnterSocialCLub = nama asli), stub test mati dibersihkan.
- Kelas E vtable anchor: SaveScreen + CAEPedWeaponAudioEntity
  (weak stub test-nya dihapus).
- Bug nyata: CarCtrl::DragCarToPoint layout CColLine/CColSphere/
  CColPoint asli; Ped groundPoint 2 titik (overflow stack);
  Automobile MI_HARVESTERBODYPART3/4 langsung.
- Maybe-uninit quirk: index/dir/rgba init 0, Formation padded.

Dicabut sesudah bukti ctest:
- Anchor DeleteScreen: konflik D0 asm kuat vs implisit se-TU;
  stub weak dipulihkan.
- Anchor CPedScanner/CVehicleScanner/CObjectScanner: vtable
  asli menarik CEntityScanner::ScanForEntitiesInRange nyata,
  segfault test scanner host (fake ped); stub weak dipulihkan.
  Perlu perbaikan test (seed nyata) sebelum anchor masuk lagi.
- [[noreturn]] png_error: stub test host sengaja return;
  segfault test_lib_l12. Warning-nya false positive tercatat.

Noise terkonfirmasi (tidak diubah): array-bounds TheCamera
stand-in parsial + EmuLighting quirk asli; strict-aliasing
CVector/RwV3d + CFlags pola asli.
