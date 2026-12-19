# S7 bentuk aman — draft patch seed A2 langkah 2–3 per klaster (ringkasan)

Worker batch26, HEAD `8ca9e6d`, host saja. Tugas: bentuk aman S7
dari `batch24/remaining-queue.md` §S7 — draft patch terpisah per
klaster, **tidak diterapkan ke adapter**, siap tempel sesudah
hasil run `_z`/`_w`/s19. Basis: `batch21/a2-hud-platform-rw.md`
§4 langkah 2–3 + §5, dibaca ulang terhadap kode adapter di HEAD
ini. Tidak ada adapter/source/ledger/TARGET diubah, tidak commit,
verified tidak bergerak oleh dokumen ini.

## Kenapa draft, bukan integrasi (keputusan yang sudah diambil)

Remaining-queue menurunkan S7 di bawah S4–S6 karena dokumen
asalnya sendiri menyatakan menerapkan fix fixture sebelum hasil
`_z`/`_w`/s19 adalah tebakan, dan 581/761 simbol A2 sudah punya
varian belum-run yang akan mendiskriminasi sebab. Bentuk yang
masih bernilai pra-run: draft per klaster dengan pemicu aktivasi
eksplisit, agar sesudah run integrator menempel yang relevan
saja dan mengarsipkan sisanya. Setiap draft di bawah karena itu
memuat: pemicu, keadaan HEAD teramati, draft patch, yang sengaja
tidak di-draft, verifikasi wajib sebelum tempel, risiko/notes.

## Enam klaster

Langkah 2 — pola global-bersama
seed→orig→snapshot→seed ulang→rev:

| # | Draft | Klaster | Pemicu singkat |
|---|---|---|---|
| 01 | `a2-drafts/01-global-bersama-scriptparams-platform-save.md` | ScriptParams + global orig-only platform/save | `_w` fail berubah menurut urutan / diff lane global |
| 02 | `a2-drafts/02-global-bersama-rx-globals-rw.md` | `_rxPipelineGlobalsOffset`/`_rxExecCtxGlobal` RW | s19 selesai + fail lane offset pipeline |
| 03 | `a2-drafts/03-global-bersama-m-fileentry-hud.md` | `m_FileEntry[16..]` HUD AssignImage | `_z` AssignImage masih fail rectUVs / urutan-sensitif |

Langkah 3 — seed satu lane teridentifikasi:

| # | Draft | Klaster | Pemicu singkat |
|---|---|---|---|
| 04 | `a2-drafts/04-seed-ccarctrl-pool.md` | Pool kendaraan/ped + node path CCarCtrl 29 | `_w` platform terbukti + 29 masih never-pass |
| 05 | `a2-drafts/05-seed-script-bytecode.md` | Bytecode minimal CRunningScript/CTheScripts 28 | save `_w` selesai + dispatch masih empty-state |
| 06 | `a2-drafts/06-seed-txd-dictionary-stream.md` | Dictionary TXD ber-isi + stream chunk valid | s19/wave15 selesai + txd masih kelaparan isi |

## Temuan saat membaca ulang HEAD (TERAMATI, mengubah isi draft)

Draft batch21 §5 ditulis sebelum beberapa hal ini ada; draft
batch26 menyesuaikan agar tidak mengusulkan ulang yang sudah jalan:

1. **ScriptParams sudah masuk `kGlobs` save** (0x200, seed 118,
   snap=true) dan pola seed/snapshot per sisi sudah ada — tetapi
   seed ≥100 hanya jalan di variant (`_v`/`_w`), jadi mode base
   masih berbagi state. Draft 01 karena itu varian baru +
   inventaris orig-only, bukan "tambah ScriptParams".
2. **Platform sudah punya `kZeroGlobs`/`kMode2Globs`** dengan
   pola save/zero/restore per sisi (Shopping/StreamingArray
   sebagian masuk). Sisa draft 01: tabel HID/keyboard, flag
   OSWrapper, sign-in — di luar mutex/TLS yang perlakuan
   khususnya sudah ada.
3. **`m_FileEntry` sudah di-seed 16 entry** (0x580, stride 0x58,
   pola `"test"`, seed-only mode ≥3) dengan komentar ukuran <
   array asli. Draft 03 menjawab entry[16..] + snapshot penuh,
   dan mensyaratkan ukuran DWARF sebelum tempel.
4. **Probe pool CTxdStore batch25 sudah terpasang** (S4:
   refs/special/find per entry txd). Draft 06 hanya menambah
   isi dictionary/stream di atas probe itu, tidak mengulangnya.
5. Jangkar seed langkah 3 sudah ada di adapter lain dan dikutip
   apa adanya: `seedPathFind` region 36/8 node, pool fabrikasi
   save `_w` (slot 0 terisi, entity image, `ms_modelInfoPtrs`
   seed 120), preset script Base/PC +0x18/+0x20 bActive +0x114,
   stream baca 512 byte nol RW. Offset dikutip dari kode HEAD,
   belum diverifikasi ulang ke DWARF oleh worker ini — tiap
   draft mewajibkan verifikasi itu sebelum tempel.

## Aturan tempel bersama (berlaku keenamnya)

- Varian/mode baru saja; case base/`_v`/`_w`/`_x`/`_y`/`_z` yang
  riwayat run-nya tercatat tidak berubah perilakunya.
- Satu lane, satu dimensi sweep per iterasi; fail harus bisa
  diatribusikan ke lane-nya.
- Nama mangled + ukuran global/struct dari `nm`/DWARF saat
  tempel, bukan dari draft ini; selisih dari yang dikutip =
  berhenti dan catat, jangan tempel ukuran tebakan.
- Snapshot dibandingkan, bukan hanya seed: reset tanpa snapshot
  bisa menghapus mutasi yang seharusnya jadi bukti.
- Simbol yang naik lewat varian draft wajib notes ledger
  menyebut seed/fabrikasi/mask-nya; pass fabrikasi tidak
  dikreditkan sebagai state hidup (preseden batch21 §3/§4.6).
- Kandidat bug §3 batch21 (ItemData tail, AssignImage rectUVs,
  WorldOpen early-return, CreateTask static-vs-member, ptrLike
  save) tetap tidak di-fix dari draft ini; draft 02/03 adalah
  alat diskriminasinya.
- Host build + ctest hijau sebelum run perangkat; hasil run
  pertama tiap varian dibaca sebagai triase, bukan vonis.

## Urutan tempel yang disarankan sesudah run pertama

```
diag s19 + wave15  ->  06 (txd isi) bila txd kelaparan isi
                   ->  02 (rx globals) hanya bila lane offset fail
HUD _z             ->  03 hanya bila AssignImage masih fail
platform/save _w   ->  01 bila urutan-sensitif
                   ->  04 (CCarCtrl) lalu 05 (bytecode),
                       urutan menurut klaster mana yang masih
                       never-pass sesudah _w
```

Klaster yang lulus tanpa draft-nya: draft diarsipkan, bukan
ditempel "untuk penguat". Estimasi hasil keenamnya BELUM
TERBUKTI; nilai yang diklaim dokumen ini hanya kesiapan tempel
dan pemicu yang jelas, bukan kenaikan verified.
