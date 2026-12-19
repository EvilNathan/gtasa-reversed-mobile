# Batch31 host — fix 4 duplikat divergen (audit batch30)

Duplikat strong libgtarev.a 56 -> 52 (sisa jinak). ctest 1313/1313.
Keputusan dari disasm lib ab39a4ce (alamat/ukuran cocok ledger).

- IsVecIn2dAngledArea 0x409DD8: kedua salinan salah; badan benar
  hibrida t1=fmaf(vx,dx,vy*dy), t2=fmaf(vy,ey,vx*ex). Dipertahankan
  Script12Free.cpp (atribusi ledger benar), t1 diperbaiki, badan
  ScriptFree.cpp dihapus. BADAN TER-VERIFIED BERUBAH (yang ter-A/B
  2026-12-18 salinan ScriptFree, t2 rounding salah) — case
  platform15/plat15_34_freeosw_4 WAJIB rerun A/B saat ADB pulih
  sebelum badan terkoreksi diklaim verified. Status ledger tidak
  diubah sepihak; rerun menentukan.
- StorageRootBuffer: 512 benar (symtab 0x8B46A8), definisi 1024
  L39 dihapus, perilaku APK tak berubah.
- GetTextureCorners 0x5284CC: MiscFree4 benar (wrap 32-bit),
  salinan Radar signed-UB dihapus, badan verified tak berubah.
- MI_ESCALATORSTEP 0x886290: definisi Escalator dipertahankan,
  revstor_62 InitOverlay dihapus, nilai sama.
