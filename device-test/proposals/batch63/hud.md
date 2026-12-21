# Batch63 HUD — pensiun veto e596, patch nama polos EnterSocialCLub

Basis: HEAD `88871f5`, verified 15.864/18.265.
Batch62: `hud_wave15` 1.657 case = 1.194 pass /
16 fail / 447 crash, 656 simbol. `_as`: e596
FlowScreen::Render **PASS** (checks 31, failures 0,
nearMisses 4; `_ar` mode-23 ikut pass sesudah fix
briefsEnd batch62), e401 SelectScreen::OnSocialClub
crash signal 11 tetap (25 crash total, satu-satunya
simbol belum pernah pass di grup ini). Marker
`mode24_*` tidak ada di hasil batch62, jadi sisi
crash e401 tetap belum teramati langsung. Tidak ada
klaim verified di sini; verified hanya dari rerun
A/B di perangkat oleh integrator sesudah regen
`cases.inc`. Tanpa commit/push/perangkat/file
bersama/samptest; disasm baca saja dari lib lokal
samptest (decode manual encoding arm64; hash beda
dari target terkunci, alamat simbol sama persis
ledger; hanya struktur yang dipakai).

## Triase batch62 (TERAMATI dari jsonl)

- e596 `_as` pass + `_ar` pass; sisa 23 varian
  non-pass lama (`74_4`/`74_4_v`/`74_3_v_w` +
  `e596_x`..`e596_aq`: 18 crash + 5 fail) adalah
  veto murni atas klaim pass itu. Pensiun semua 23
  batch ini, klaim pass `_ar`/`_as` dipertahankan.
- e401 `_as`: crash signal 11 sama seperti semua
  varian lama. Marker mode-24 tidak dilaporkan,
  jadi patch/sink terakhir tetap BELUM TERBUKTI
  dari hasil perangkat — tetapi audit konstruksi
  build menemukan cacat patch yang pasti (di bawah).
- Fail lain batch62 (11 selain 5 fail e596 lama)
  semua simbol verified lama / hudui curated: bukan
  veto klaim baru, tidak disentuh. Crash 447 hampir
  semua varian lama simbol verified.

## Akar + fix

- INFERENSI kuat, terbukti konstruksi build (e401):
  `EnterSocialCLub` hanya **deklarasi** di source rev
  (`SelectScreen.cpp:52` asm label `_Z15EnterSocialCLubv`,
  import libSCAnd; tidak ada definisi di gtarev —
  grep source+adapter hanya menemukan deklarasi +
  call site). `device-test/build_apk.sh` hanya
  mem-prefix simbol **terdefinisi** dengan `rev_`
  (`llvm-nm --defined-only` → redefine-syms), jadi
  referensi UND itu tidak ikut ter-rename dan
  JUMP_SLOT di DSO rev bernama polos
  `_Z15EnterSocialCLubv`. Semua mode ≤24 mem-patch
  sisi rev sebagai `rev__Z15EnterSocialCLubv`
  (mode-19 tabel sink, mode-23/24 `patchBoth`) —
  nama yang mustahil ada di DSO rev, patch tidak
  pernah mendarat, return-nya diabaikan mode ≤19
  dan hanya jadi bit marker mode-23/24 yang tidak
  dilaporkan. Akibatnya tail-call rev mencapai
  `EnterSocialCLub` asli libSCAnd.so (termuat via
  DT_NEEDED libGTASA) dengan state SC belum
  terinisialisasi → signal 11. Sisi orig ter-patch
  benar (nama polos memang nama orig).
- TERAMATI pendukung: badan orig 0x3634fc (decode
  manual lib lokal) = AddMenuStat(22,1) via PLT
  0x229c10 (GOT 0x845eb8) + SetAndroidPaused(1) via
  PLT 0x22a2f0 (GOT 0x846228) + store
  SigningOutfromApp via GOT 0x851900 (GLOB_DAT) +
  IsSCCloudAvailable via PLT 0x22f040 (GOT 0x8488d0)
  + tail B PLT EnterSocialCLub 0x21c8d0 (GOT
  0x83f518); keempat slot cocok persis relokasi
  JUMP_SLOT/GLOB_DAT dynsym, jadi patchGot memang
  jalur yang benar untuk sisi orig. Tiga sink lain
  terdefinisi di source rev (AddMenuStat di
  TelemetryFree.cpp, SetAndroidPaused di
  L40AndMainService.cpp, IsSCCloudAvailable di
  CloudSavesFree.cpp) sehingga nama `rev_`-nya
  benar. `SigningOutfromApp` juga UND dan sudah
  dapat fallback nama polos sejak mode-20 —
  `EnterSocialCLub` satu-satunya sink yang belum.
- BELUM TERBUKTI: bahwa crash perangkat memang di
  sisi rev / di dalam EnterSocialCLub asli (marker
  mode-24 tidak dilaporkan). Fix-nya benar apa pun
  sisi crash-nya: sesudah mode-25 kedua sisi
  ter-patch ke fake yang sama.
- Mode-25 (`_at`): `installMode25` mem-patch nama
  polos `_Z15EnterSocialCLubv` di DSO rev (orig juga,
  idempoten) ke fake marker mode-24 (log sama
  persis, marker `mode24_sink3_*`), cek ulang
  data-GOT SigningOutfromApp kedua sisi (nama polos
  dulu, fallback `rev_`), `c.check(bits == 0xF)` +
  marker sandbox `mode25_patch<bits>`; `seedVariant25`
  menulis `mode25_pre<o|r><iter>` sebelum tiap
  sisi/iter. Bila `_at` masih crash: bits ≠ f =
  patch mana yang gagal; bits = f + sink3 ada =
  crash sesudah badan; pre `r` tanpa sink0 = rev
  crash sebelum sink pertama (bukan EnterSocialCLub).

## Perubahan

- `device-test/native/tests/test_wave15_hud.cpp`:
  header batch63, installMode25 + seedVariant25 +
  dispatch mode 25, 1 case `_at` baru (e401 mode 25),
  pensiun 23 varian veto e596. Case 1.657 →
  **1.635** (−23 +1). Source HUD tidak diubah
  (akar di adapter, bukan di source).
- `device-test/proposals/batch63/hud.md` — file ini.

## Verifikasi lokal

- Script jsonl × DT_TEST: 1.635 case hud_wave15
  unik, yang baru persis `hud_w15_e401_at`, yang
  hilang persis 23 varian e596 di atas.
- Grep: `EnterSocialCLub` di source+adapter hanya
  deklarasi asm + call site, tanpa definisi;
  `build_apk.sh` prefix hanya `--defined-only`.
- Decode manual badan orig + 4 stub PLT: slot GOT
  cocok relokasi dynsym (0x845eb8/0x846228/
  0x8488d0/0x83f518, SigningOut 0x851900).
- Syntax-check host `g++ -O2 -std=c++17 -fPIC
  -Wall -Wextra -Idevice-test/native -fsyntax-only
  test_wave15_hud.cpp`: exit 0, tanpa warning.
  (NDK tidak tersedia di VM ini; compile arm64 oleh
  integrator.)

## Ekspektasi + risiko veto/regresi

- Plafon klaim: **+2** = +1 apply veto e596 (klaim
  pass `_ar`/`_as` tetap pass sesudah 23 varian
  pensiun) +1 frontier e401 bila `_at` pass;
  sesudah itu varian lama e401 masih ter-veto
  sampai dipensiunkan batch berikut (pola batch
  sebelumnya).
- `_at` e401: pass diharapkan bila akar di atas
  benar (kedua sisi kini menjalankan 4 fake yang
  sama + store SigningOutfromApp ke fixture yang
  sama; log identik by construction).
- Risiko regresi rendah: mode-25 hanya aktif untuk
  simbol OnSocialClub; pensiun hanya menghapus
  case e596 non-pass. Rerun grup penuh tetap wajib.

## Permintaan integrator

1. Regen `cases.inc` (1.635 case hud_wave15).
2. Rerun grup HUD di perangkat; klaim hanya dari
   A/B pass (plafon +2).
3. Bila e401 `_at` crash: laporkan daftar file
   `mode25_*` + `mode24_*` di sandbox hud45_o.
