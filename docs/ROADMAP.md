# Roadmap

## Fase 0 — Fondasi + ledger ✅ (2026-12-13)

- [x] Target terkunci lewat hash (arm64 dulu)
- [x] Ledger 18.265 fungsi dari symtab + DWARF, cross-reference samptest
      (404 wrapper-known, 139 hooked-in-samptest)
- [x] HookRegistry dengan toggle per fungsi + tes host
- [x] Class reversed pertama: `CVector::Normalise` +
      `NormaliseAndMag` (host-tested, A/B perangkat menyusul)

## Fase 1 — Backend hook Android + selftest A/B

- [x] `TargetAndroid.cpp`: cari base `libGTASA.so` (dl_iterate_phdr),
      verifikasi SHA-256 file termuat = build terkunci sebelum hook
- [x] Backend inline-hook arm64 trampoline sendiri (ponytail: tanpa
      dependensi baru; menolak kepala fungsi PC-relative — upgrade ke
      ShadowHook, MIT, bila fungsi yang dibutuhkan tertolak)
- [x] `tools/selftest`: executable Android yang dlopen lib terkunci,
      membandingkan asli vs reversed bitwise (edge + 100k acak),
      install/remove hook, PASS/FAIL. Build NDK arm64 bersih,
      tes host hijau
- [ ] Jalankan selftest di perangkat → status `verified` pertama.
      Cloudphone tidak tersedia (2026-12-13); tes real dilakukan
      Farhan sendiri, harness jalan terus tanpa cloudphone
      (lihat `docs/HARNESS.md`)

## Fase 2 — Subsistem daun

Urutan usulan, per class utuh (bukan fungsi acak):

1. Core/Math (`Maths/`, `Core/`) — kecil, murni, gampang dibuktikan
2. Animation (modal samptest paling besar di sini: 64 wrapper-known)
3. Collision
4. Models/ModelInfo
5. Entity/Physics, Objects

## Fase 3 — Gameplay

Ped, Vehicle, Weapons, Events, Tasks (subsistem terbesar: 3.852
fungsi), AI/Population, Scripting. Di fase ini samptest mulai bisa
memakai hasil repo ini menggantikan wrapper-nya sendiri.

## Fase 4 — Render + platform

RenderWare GLES (2.341 fungsi), HUD/UI, Platform/Input, Audio.
Paling beda dari PC, paling akhir.

## Fase 5 — x32 + standalone

- Ledger armeabi-v7a + offset dual seperti samptest
- Standalone: hanya masuk akal sesudah mayoritas subsistem verified;
  bukan janji, bukan target tanggal

## Bukan tujuan

- Membagikan aset game atau `libGTASA.so`
- Mengejar persentase dengan menandai fungsi tanpa bukti
- Porting kode gta-reversed PC apa adanya
