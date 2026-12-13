# Roadmap

## Fase 0 — Fondasi + ledger ✅ (2026-12-13)

- [x] Target terkunci lewat hash (arm64 dulu)
- [x] Ledger 18.265 fungsi dari symtab + DWARF, cross-reference samptest
      (404 wrapper-known, 139 hooked-in-samptest)
- [x] HookRegistry dengan toggle per fungsi + tes host
- [x] Class reversed pertama: `CVector::Normalise` +
      `NormaliseAndMag` (host-tested, A/B perangkat menyusul)

## Fase 1 — Backend hook Android + A/B pertama

- [ ] `TargetAndroid.cpp`: cari base `libGTASA.so`, verifikasi hash
      sebelum hook apa pun dipasang
- [ ] Backend inline-hook arm64 (pilih: ShadowHook vs trampoline
      sendiri; catat lisensi + alasan)
- [ ] Library pendamping dimuat lewat samptest/DjavaLauncher sebagai
      host uji, tanpa mengubah perilaku SAMP
- [ ] A/B `CVector::Normalise` di cloud phone → status `verified`
      pertama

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
