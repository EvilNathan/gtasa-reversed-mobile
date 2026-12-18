# Batch23 — apply fix `HandleBeachToysStuff` + daftarkan adapter

Worker host, HEAD `d76ccd1`, ADB mati: tidak ada perangkat,
tidak ada commit. Verified tetap 12.636/18.265; klaim di bawah
**BELUM TERBUKTI** sampai lulus A/B di perangkat. Sumber:
`proposals/batch22/beachtoys.md` §3–§5.

## 1. Source fix diterapkan (TERAMATI)

`source/game/Core/WaterLevel.cpp` `CWaterLevel::HandleBeachToysStuff`
(0x6BB94C), persis diff §3 proposal: sink `FindPlayerPed(-1)`
sebelum statik, dan `static CVector prevBeachBallCreatedPos(0.0f,
0.0f, 0.0f)` (ctor 3-arg) menggantikan NSDMI/defaulted ctor yang
meng-elide guard. Komentar diperbarui sesuai proposal (guard
dinamis + tanpa storage + urutan sink; nilai `(0,0,0)` INFERENSI
tidak teramati, konsisten NSDMI lama).

## 2. Bukti nm arm64 (TERAMATI)

TU dikompilasi NDK 26.2.11394342
`aarch64-linux-android26-clang++ -std=c++17 -fPIC -DANDROID
-ffunction-sections -fdata-sections -Isource`, `-O2` dan `-O3`
(flags build-android), objek di `/tmp` (arsip bersama tidak
disentuh). `llvm-nm -S` kedua level identik untuk simbol ini:

```
0000000000000000 0000000000000008 b _ZGVZN11CWaterLevel20HandleBeachToysStuffEvE23prevBeachBallCreatedPos
0000000000000000 0000000000000048 T _ZN11CWaterLevel20HandleBeachToysStuffEv
```

Tiga syarat §3 proposal terpenuhi:

- (a) fungsi `0x48` = **72 byte**, sama ukuran orig.
- (b) guard `_ZGVZ…prevBeachBallCreatedPos` **8 byte `b`, tepat
  satu definisi** di TU; `llvm-nm build-android/libgtarev.a`
  yang ada tidak memuat `prevBeachBall` sama sekali, jadi
  sesudah rebuild arsip definisinya tetap unik dan aturan
  globalize-lokal-unik `build_apk.sh` mem-prefiks +
  meng-globalize menjadi `rev__ZGVZ…` yang dicari adapter.
- (c) storage `_ZZN…E23prevBeachBallCreatedPos` **tidak ada**
  (`llvm-nm` grep kosong, kedua level) — cermin orig.

Disasm objek `-O2` (`llvm-objdump -d`): frame, `mov w0,#-1`,
`bl FindPlayerPed`, `ldarb` guard, `tbz` ke jalur init,
`bl __cxa_guard_acquire`, `cbz`, tail `b __cxa_guard_release`,
tanpa store init di antara acquire/release — urutan dan bentuk
sama dengan disasm orig §1 proposal (beda hanya polaritas
cabang `tbz` vs `tbnz`, semantik sama).

## 3. Adapter dipindah + klaim terdaftar

Draft `proposals/batch22/beachtoys_draft.cpp` dipindah ke
`device-test/native/tests/test_batch23_beachtoys.cpp` dengan
penyesuaian mekanis saja (diff terverifikasi): header draft →
catatan batch23, include `../../native/framework.h` →
`../framework.h`, namespace `batch22beach` → `batch23beach`,
`DT_TEST(batch22, …)` → `DT_TEST(batch23, beach_toys,
"_ZN11CWaterLevel20HandleBeachToysStuffEv")`, komentar setup
guard diperbarui. Badan adapter tidak diubah: setup fail-closed
(alamat orig `base+0x6BB94C`, guard orig `base+0xCBE8C8`, guard
rev via `revNamedFn("rev__ZGVZ…")`), GOT-recorder
`FindPlayerPed` mencatat arg + byte0 guard saat sink (bukti
urutan sink-sebelum-guard), guard acquire/release asli libc,
3 skrip (guard0 dua panggilan, guard1 return null, reentransi
guard0). Unchecked tetap seperti draft: cabang
`__cxa_guard_acquire==0`, byte guard selain byte0, isi seberang
sink, alamat/slot build terkunci `12527bfd…`.

Syntax-check arm64 `-O2 -Wall -Wextra` lolos tanpa warning;
simbol `dtcase_beach_toys` terbit.

`python3 device-test/tools/gen_includes.py`:

```
cases=16112 symbols=26454 ledger=18265
```

naik dari baseline sebelum adapter `cases=16111
symbols=26453` (+1 case, +1 simbol klaim). `native/cases.inc`
memuat `{"batch23", "beach_toys", kSyms21, 1}` dengan
`kSyms21 = {"_ZN11CWaterLevel20HandleBeachToysStuffEv"}`.
(`cases.inc`/`ledger.inc` hasil generator, tidak ter-track.)

## 4. Status

- Diubah: `source/game/Core/WaterLevel.cpp` (fix §3),
  baru `device-test/native/tests/test_batch23_beachtoys.cpp`,
  dokumen ini. Draft batch22 dibiarkan sebagai arsip proposal.
- Belum: rebuild `libgtarev.a`/APK, jalan di perangkat —
  keduanya di luar worker ini (ADB mati). Klaim baru naik
  `verified` sesudah case `beach_toys` lulus A/B di perangkat;
  sampai itu status ledger tetap `reversed`.
