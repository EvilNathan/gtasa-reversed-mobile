# Batch12 integrasi (2026-12-19, ADB offline)

6 worker host. ctest 1313/1313. Verified tetap 12.636
(ADB SM-A5560 offline, CONNECT ditutup; B0-B20 belum jalan).

Diterapkan:
- Vtable DeleteScreen manual slot-per-slot (23/23 cocok asli),
  D0 asm kuat utuh, weak stub dihapus.
- Anchor vtable CPedScanner/CVehicleScanner/CObjectScanner +
  stub ScanForEntitiesInRange kuat di 3 test scanner + hapus
  weak stub vtable nol (collision_stubs/test_bike).
- Attribute-alias Patch A: 21 deklarasi bertipe target persis,
  warning kelas ini 0.
- Mismatched-new-delete: deklarasi operator delete pool di
  stand-in CTask CarCtrl/Heli.

Tidak diterapkan (vonis noise/quirk, tercatat di proposal):
stringop-truncation 21 (nol bug), never-defined 65 artefak
asm-label + 17 extern-init kosmetik, warning kecil lain.
Risiko nyata belum diperbaiki: InitializeEffect vs InitEffect
di alcOpenDevice rev (butuh cek disasm, Patch B attribute-alias).
