# Batch64 HUD — fix cek mode23/24, mode26 e401

Basis: HEAD `acce3f9`, verified 15.890/18.265.
Batch63: `hud_wave15` 1.635 case = 1.194 pass /
12 fail / 429 crash, 656 simbol. e596
FlowScreen::Render `_ar`/`_as` pass tetap sesudah
23 varian veto dipensiunkan batch63 (klaim veto
+1 ter-apply). e401 SelectScreen::OnSocialClub
`_at` (mode-25) **FAIL, bukan crash**: checks 29,
failures 2, firstFail `mode23 sinks GOT`. Tidak
ada klaim verified di sini; verified hanya dari
rerun A/B di perangkat oleh integrator sesudah
regen `cases.inc`. Tanpa commit/push/perangkat/
file bersama/samptest; source HUD tidak diubah
(akar di adapter).

## Triase batch63 (TERAMATI dari jsonl)

- e401 `_at` fail failures=2. Kedua failure itu
  persis cek install lama, terbukti deduksi:
  `installMode23` dan `installMode24` masih
  mem-patch `EnterSocialCLub` sisi rev sebagai
  `rev__Z15EnterSocialCLubv` lalu `c.check` bits
  penuh (`0x3FF`/`0xFF`). Nama itu mustahil ada
  di DSO rev (akar batch63: simbol UND import
  libSCAnd, `build_apk.sh` hanya mem-prefix
  simbol terdefinisi), jadi `patchGot` pasti
  return false dan kedua cek pasti gagal — itu
  sudah 2 failure = total failures `_at`.
  Kesimpulan: semua cek lain pass, termasuk cek
  mode-25 `mode25 plain-name GOT` dan seluruh
  perbandingan badan (log sink + memori, 4 iter).
  Badan OnSocialClub kedua sisi kini jalan sampai
  selesai dan cocok; crash 25 varian sebelumnya
  memang tail-call rev ke EnterSocialCLub asli.
  Di `_ar`/`_as` kedua cek mustahil itu tertutup
  crash badan, jadi tidak pernah terlihat sebagai
  failure.
- Tidak ada simbol yang baru pass di batch63
  (banding pass-set jsonl batch62 vs batch63:
  kosong; satu-satunya perubahan case adalah
  pensiun 23 e596 + `_at` baru). Jadi tidak ada
  pensiun veto batch ini.
- e401 satu-satunya simbol reversed HUD
  (silang ledger `functions-arm64.csv` × 656
  simbol jsonl: 655 verified, 1 reversed =
  e401). Fail/crash lain semua simbol verified
  lama / hudui curated, bukan veto klaim baru,
  tidak disentuh.

## Akar + fix (adapter saja)

- TERAMATI (akar): cek bits mode-23/24 menuntut
  patch yang mustahil mendarat. Fix:
  `patchBoth` di `installMode23`/`installMode24`
  dapat parameter `plainFallback`; khusus
  `EnterSocialCLub`, patch sisi rev jatuh ke nama
  polos `_Z15EnterSocialCLubv` bila nama `rev_`
  gagal (pola fallback SigningOutfromApp yang
  sudah ada). Tiga sink lain tetap nama `rev_`
  (terdefinisi di source rev). Sesudah fix, cek
  bits kedua mode jujur dan `_ar`/`_as`/`_at`
  diharapkan pass — fixture-nya yang diperbaiki,
  perbandingan badan tidak dilonggarkan.
- Mode-26 (`_au`): `installMode26` mem-patch
  ulang keempat sink + data-GOT
  SigningOutfromApp kedua sisi dengan nama yang
  benar (EnterSocialCLub polos kedua sisi, tiga
  sink lain `rev_` di sisi rev) ke fake marker
  mode-24 (log sama persis), satu
  `c.check(bits == 0x3FF, "mode26 sinks GOT")` +
  marker sandbox `mode26_patch<bits>` +
  `seedVariant26` marker `mode26_pre<o|r><iter>`
  sebelum tiap sisi/iter. Klaim pass bertumpu
  mode terbaru yang membuktikan semua patch
  mendarat, bukan hanya warisan installer lama.
- BELUM TERBUKTI: pass `_au` di perangkat
  (ekspektasi kuat dari deduksi di atas: badan
  sudah cocok di `_at`, yang berubah hanya cek
  install + patch ulang identik). Bila `_au`
  masih fail: firstFail + marker
  `mode26_patch*`/`mode24_sink*` menunjukkan
  patch/sink mana; bila crash, `mode26_pre*`
  terakhir menunjukkan sisi/iter.

## Perubahan

- `device-test/native/tests/test_wave15_hud.cpp`:
  header batch64, fallback nama polos
  EnterSocialCLub di installMode23/24,
  installMode26 + seedVariant26 + dispatch
  mode 26, 1 case `_au` baru (e401 mode 26).
  Case 1.635 → **1.636** (+1, tanpa pensiun).
  Source HUD tidak diubah.
- `device-test/proposals/batch64/hud.md` — file ini.

## Verifikasi lokal

- Script jsonl × DT_TEST: 1.636 case hud_wave15
  unik, yang baru persis `hud_w15_e401_au`, tidak
  ada case batch63 yang hilang.
- Silang ledger × jsonl batch63: 656 simbol =
  655 verified + 1 reversed (e401); pass-set
  batch62→63 tanpa simbol baru.
- Syntax-check host `g++ -O2 -std=c++17 -fPIC
  -Wall -Wextra -Idevice-test/native
  -fsyntax-only test_wave15_hud.cpp`: exit 0,
  tanpa warning. (Compile arm64 oleh integrator.)
- `git diff --check` bersih; hanya file slice
  hud yang berubah.

## Ekspektasi + risiko veto/regresi

- Plafon klaim batch64: **+0** — e401 masih
  ter-veto 23 varian crash lama (`50_1`/
  `50_1_v`/`50_0_v_w` + `e401_x`..`e401_aq`).
  Bila `_ar`/`_as`/`_at`/`_au` pass di rerun,
  batch65 pensiun 23 varian itu → **+1** dan
  HUD tuntas (656/656 verified). Pensiun tidak
  dilakukan sekarang karena e401 belum pernah
  pass (pola batch sebelumnya: pensiun sesudah
  pass mode terbaru terbukti).
- Risiko regresi rendah: fallback hanya aktif
  untuk EnterSocialCLub di mode ≥23 (case e401
  saja; FlowScreen mode-23 tidak kena), mode-26
  hanya case `_au`. Perubahan perilaku `_ar`/
  `_as`: kini patch benar-benar mendarat sehingga
  badan dibandingkan utuh — pass-nya jujur, bukan
  pelonggaran. Rerun grup penuh tetap wajib.

## Permintaan integrator

1. Regen `cases.inc` (1.636 case hud_wave15).
2. Rerun grup HUD di perangkat; klaim hanya dari
   A/B pass (plafon batch64 +0; pass e401
   membuka pensiun veto batch65).
3. Bila e401 `_au` fail/crash: laporkan firstFail
   + daftar file `mode26_*`/`mode24_*` di sandbox.
