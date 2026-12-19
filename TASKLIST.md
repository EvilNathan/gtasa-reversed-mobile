# TASKLIST — A/B testing never-stop (sesi Windows, ADB wireless)

Mandat: Farhan 2026-12-19 — auth ADB, lanjutkan progress testing A/B
sampai selesai, harness never stop; checkpoint = commit + push,
sesudah itu lanjut lagi tanpa berhenti. Aturan main tetap
`docs/HARNESS.md` fase verified + `device-test/RUN-PLAN.md` §2–§3
(foreground check sebelum tiap batch; cache `/sdcard/GTASA` read-only).

Status awal sesi: HEAD `032e613` (batch36), verified
**14.098/18.265 (77,19%)**, tree bersih. Perangkat SM-A5560
Android 15, ADB wireless langsung `100.103.107.67:42321`
(pairing `100.103.107.67:36723` kode 771358 sesi ini) — bukan tunnel
`127.0.0.1:15022` sesi Linux sebelumnya. Di mesin Windows ini `adb`
tidak di PATH: pakai `C:\Android\android-sdk\platform-tools\adb.exe`.

## Keputusan hash target: `ab39a4ce…` → `12527bfd…` (TERAMATI)

- `docs/TARGET.md` + `AGENTS.md` mengunci **`12527bfd…`** sejak awal;
  ledger sejak Wave AY ter-generate dari `ab39a4ce…` (drift tercatat
  di `docs/PROGRESS.md` header + `docs/HARNESS.md`). Ganti ke
  `12527bfd…` = kembali ke target terkunci resmi; `TARGET.md` tidak
  diubah.
- TERAMATI (sesi ini, `llvm-nm -S` binary lokal
  `Downloads/samptest/.../arm64-v8a/libGTASA.so` vs
  `ledger/functions-arm64.csv`): **18.265 baris identik 100%** —
  set mangled sama, dan multiset `(alamat, ukuran)` per nama sama
  (0 nama beda, 0 alamat beda). Artinya semua alamat/GOT/layout
  hardcode adapter A/B dari `ab39` tetap berlaku di `12527`.
- BELUM TERBUKTI: kesamaan byte opcode per fungsi (symtab identik
  ≠ bukti byte identik). Penutupnya: rerun regresi inti B22
  (18 grup, 775 case) pakai APK build `12527` dan bandingkan
  pass/fail/crash dengan hasil `ab39` di `device-test/RESULTS.md`.
  Verified lama (14.098) dipertahankan sebagai bukti lawan `ab39`
  dengan catatan transisi ini; kenaikan baru hanya dari A/B pass
  lawan `12527`.
- Manfaat praktis: lib `12527` ada di mesin ini; lib `ab39` hanya
  ada di VM Linux lama (`~/workspace/samptest/...`), tidak di mesin
  ini. Tanpa ganti hash, build APK di mesin ini tidak mungkin.

## Checklist

- [x] Auth ADB wireless: pair `100.103.107.67:36723` (kode 771358)
      → connect `100.103.107.67:42321` → device `SM-A5560` online
- [x] Bukti kesetaraan layout `ab39` vs `12527` via symtab (butir atas)
- [x] Tasklist ini + `device-test/taskfile-ab.txt` (grup yang dijalankan)
- [x] Portabilitas build Windows: override `TC`/`DT_TC` di
      `build_apk.sh` + `gen_stubs.py`/`gen_aliases.py`/`neuter_init.py`,
      shim `zip`/`d8`/`apksigner`, keystore lokal baru — APK 58M
      sukses, `cases=16296`, lib `12527bfd…` (commit `286ba95`;
      HEAD juga memuat batch37 `a61c600` dari harness paralel)
- [ ] Tes host hijau di mesin ini (`build-host/test_foundation`)
- [x] Install APK; smoke `structural` failures=**79** (identik
      `ab39`) + `ai_small` 1/1 pass
- [x] Regresi inti B22 (18 grup/777 case): pass=755 fail=16
      crash=6 timeout=0; apply veto dry-run raised=0 refused=0,
      veto-candidates=96 already-verified — transisi hash
      tervalidasi structural+regresi (detail di RESULTS.md)
- [x] Diskriminator hash: APK tree `58cd5be` + lib `12527` →
      batch2_gameplatform 68/68 fail gerbang GOT (host: 66/66
      `st_value` cocok, BIND_NOW cocok). Di `ab39` grup yang sama
      juga fail/crash di gerbang itu (proposals/batch35/
      crash-lapis2.md akar A/B/C) — crash batch-group HEAD bukan
      efek hash; transisi `12527` aman, triase lanjut dari akar itu
- [x] Rerun prioritas batch36 (dari RESULTS.md sesi sebelumnya):
      batch2–5 library/world/gameplatform, batch4/batch_audio,
      emuimm (kasus `append_w19_*`), libalc, wave47, w22*/wave24/
      wave28, batch_platform/batch_coremath (diag), vehicle_wave14
      — chunk TUNTAS 41 grup (hasil RESULTS.md sub2+sub3; libalc
      partial hang dikenal 0 pass, sisanya DONE per grup)
- [x] Apply per grup (`apply_verified.py`, veto multi-file),
      regen ledger + PROGRESS + SVG, update RESULTS.md + README
      — raised=247, verified **14.345 (78,54%)**, vetoed=55,
      refused=0; ledger kini target `12527bfd…`
- [x] COMMIT + PUSH checkpoint (EvilNathan) — lalu LANJUT, tidak berhenti
- [ ] Triase cluster fail/crash tersisa per kelompok: fix
      adapter/fixture/rev dari disassembly, rerun, apply ulang
      — antrean: coremath/platform crash lapis-3 di patch sink/
      script (diag batch_coremath/batch_platform ikut crash),
      batch2 audioweap timeout 22 (sink strcmp?), batch3 timeout
      47, vehicle_wave14 crash 643 (setup varian per-simbol),
      batch4world/batch3world crash setup, hud2 fail checks
      besar, scripting fail 733 checks
- [ ] Lanjutan katalog penuh mengikuti `device-test/RUN-PLAN-BATCH.md`
      §6 (B1–B20, B21) + B22 raksasa opsional; grup dijalankan dari
      `device-test/taskfile-ab.txt`, hasil per grup di luar repo
      (`dt-results-<tanggal>/`), pull tiap grup (jangan timpa)
- [ ] Selesai = semua grup di taskfile + RUN-PLAN-BATCH tuntas DONE,
      sisa unverified terinventaris per fungsi dengan alasan
      (79 structural, 37 belum terklaim, crash-blocked, dst.)
