# Installer GOT GL 148 slot + hash tertunda vertex-attrib + case diagnostik (batch25 S6a)

HEAD awal `828ef6c`, host saja (ADB mati). **0 klaim baru,
verified tidak berubah, ledger/TARGET/samptest tidak
disentuh, tidak commit.** Ini S6(a) `batch24/remaining-queue.md`
= §BELUM 1–3 `batch19/gl-recorder-integrate.md`: installer GOT
fail-closed, hash tertunda vertex-attrib (risiko 4 prep
batch18), case diagnostik tanpa klaim. Payoff klaim tetap
**gerbang perangkat** — lihat §BELUM; tidak ada angka verified
yang bergerak oleh slice ini.

## Yang berubah (TERAMATI di tree)

- **`device-test/native/gl_installer.h`** (baru, header-only,
  namespace `glrec::GotInstaller`): installer GOT pola
  GotPatch wave26/wave37 + GotSet batch17/`time_rand.h`,
  digeneralisasi ke tabel `kEntryPoints` perekam.
  `InstallBoth(anchorOrig, anchorRev, &why)` +
  `Restore()` + `PatchedCount()/present[]/Slot()/OldValue()`
  untuk verifikasi adapter.
- **`device-test/tools/gl_recorder_gen.py` +
  `native/gl_recorder.h`** (regenerasi generator, 1.026 →
  1.262 baris; `--check-header` OK): hash tertunda
  vertex-attrib di perekam (detail §Hash), API seed
  `SeedVertexAttribCpu/Buffer` + `SeedBoundBuffers`, token
  `cpu-ptr` → `cpu-deferred`, baris draw kini ber-sufiks
  `|va[...]`. Tabel 77 entry point (74 GOT + 3 dinamis)
  tidak berubah.
- **`device-test/native/tests/test_batch25_gldiag.cpp`**
  (baru): satu case diagnostik `DT_TEST(batch25,
  gl_installer_diag)` **tanpa daftar simbol = 0 klaim**
  (pola diag lib2/wave15). Registrasi pola repo:
  `gen_includes.py` memasukkannya ke `cases.inc` generatif
  (`{"batch25", "gl_installer_diag", ..., 0}`; file itu
  gitignored, diregenerasi `build_apk.sh`).
- **`device-test/build_apk.sh`**: `native/gl_installer.h`
  masuk stale-check objek adapter (sebaris `gl_recorder.h`);
  komentar penjaga diperbarui. `bash -n` OK.
- **`device-test/proposals/batch25/gl-installer-smoke.cpp`**
  (baru, bukan case, di luar glob build): smoke host
  perekam + installer atas DSO sintetis.

## Installer: fail-closed persisnya

Preflight **kedua DSO sebelum satu byte GOT ditulis**:
ELF64 LSB, program header masuk akal, rentang PT_LOAD,
PT_DYNAMIC, `DT_JMPREL/DT_PLTRELSZ/DT_SYMTAB/DT_STRTAB`
ada dan hasil normalisasinya di dalam rentang PT_LOAD,
`DT_PLTREL=DT_RELA` bila ada, PLTRELSZ kelipatan Rela.
Per entri JMPREL: indeks simbol + `st_name` (`DT_STRSZ`)
+ `r_offset` dicek rentang sebelum deref. Ke-74 nama GOT
wajib **tepat satu slot** masing-masing; yang menolak
install (0 patch): slot absen (disebut namanya), slot
duplikat, satu alamat slot untuk dua nama, entry dinamis
(`glAlphaFuncQCOM`, `eglGetSystemTimeNV`,
`eglGetSystemTimeFrequencyNV`) ternyata punya slot
(tabel stale), import `gl[A-Z]*`/`egl[A-Z]*` lain di luar
tabel (jalur tak terekam), slot sudah berisi `rec_*`
(install ganda/sisa patch — `old[]` tidak boleh merekam
perekam sebagai "asli"), anchor `dladdr` gagal.

Patch sesudah preflight lolos dua sisi: `mprotect` RW
halaman slot (+1 pointer untuk slot menyeberang halaman),
tulis `rec_*`, total wajib tepat **148**. `mprotect`
gagal di tengah → patch parsial kedua DSO dipulihkan,
`InstallBoth` false. `Restore()` mengembalikan nilai lama
persis, idempoten, halaman dibiarkan RW (fork child per
case, pola wave26); destruktor memanggil `Restore()`
sebagai jaring pengaman. Tolak install-ganda **tidak**
ikut memulihkan patch yang sudah terpasang (bug yang
ditangkap smoke host sebelum diperbaiki).

Normalisasi `d_ptr` dua konvensi loader: vaddr mentah
(`bias+vaddr`, pola wave26/time_rand) **atau** sudah
direlokasi in-place oleh loader (glibc host — versi awal
installer segfault di smoke karena `base+d_ptr` ganda;
ASan menunjuk baris parse JMPREL). Keduanya diterima
hanya bila hasil akhirnya di dalam rentang PT_LOAD.
Konvensi bionic di perangkat nyata tetap BELUM TERBUKTI,
tapi sekarang kegagalannya berupa preflight-gagal
tercatat, bukan deref membabi buta — sejauh header ELF
di base `dladdr` sendiri bisa dibaca.

Batas cakupan (tidak berubah dari batch18/19): hanya
jalur PLT `DT_JMPREL`. GLOB_DAT/copy-reloc/pointer hasil
`dlsym`/pointer GL yang sudah diambil kode sebelum
install tidak tercakup; `eglGetProcAddress` perekam
menutup 3 nama dinamis dikenal dan men-flag sisanya.
Jendela patch sesempit mungkin: GOT libdtrev ikut
terpatch, kode adapter tidak boleh memanggil `gl*`/`egl*`
asli di dalam jendela.

## Hash tertunda vertex-attrib

`rec_glVertexAttribPointer` mencatat state per index
(`AttribState`: set/enabled/cpu/size/type/normalized/
stride/ptr atau boundBuffer+offset); pointer CPU =
token `cpu-deferred`, isinya **di-hash saat draw
berikutnya**, token `va[...]` di baris draw:

- `glDrawArrays`: attrib CPU enabled di-hash per vertex
  `first..first+count-1`, segmen `size×typeSize` byte di
  `ptr+v×strideEfektif` (stride 0 = packed), FNV-1a
  berurutan. Vertex di luar rentang tidak ikut (beda di
  sana tidak menggagalkan — teruji smoke).
- `glDrawElements` indeks CPU (UBYTE/USHORT/UINT): indeks
  di-hash seperti sebelumnya + attrib di-hash per indeks
  urutan+multiplisitas indeks. Type indeks lain =
  `kFlagNoHash`, bukan tebakan 4B lama.
- `glDrawElements` indeks offset/ELEMENT_ARRAY_BUFFER
  terikat: rentang vertex tak diketahui → attrib CPU
  token `cpu-unhashed` + `kFlagNoHash`. **Jalur ini tetap
  tidak bisa diklaim dari perekam** sampai ada cara
  membaca isi element buffer (di luar slice ini).
- Attrib GPU/offset: token `va[i:gpu(buffer@seed,off:N)]`
  (handle ternormalisasi; buffer seed wajib
  `RegisterSeed`). Attrib enabled tapi belum pernah
  di-set saat draw: `i:unset` + flag.
- Fail-closed lain: size di luar 1..4 (termasuk GL_BGRA),
  type di luar BYTE/UBYTE/SHORT/USHORT/FLOAT/FIXED,
  stride negatif → flag sejak `VertexAttribPointer`;
  argumen draw negatif → flag; span/byte ter-hash >
  cap 64 MiB → `kFlagOversize` **sebelum** deref (cek
  overflow faktor dulu); draw count 0 meng-hash kosong
  dan tidak menandai ter-hash.
- Attrib CPU enabled yang belum ter-hash saat
  `EndWindow` → `kFlagNoHash`; `Compare()` menolak
  snapshot begitu walau tanpa `EndWindow`. `BeginWindow`
  + transisi Enable me-reset tanda ter-hash, jadi mutasi
  array di jendela berikutnya tanpa draw tetap tertangkap
  sebagai flag. Mutasi **sesudah** draw terakhir dalam
  jendela yang sama hanya teramati bila ada draw lagi di
  jendela itu — batas klaim adapter: jendela harus
  mencakup draw yang mengonsumsi array.
- Seed state warisan sebelum jendela tanpa log/stray:
  `SeedVertexAttribCpu/Buffer`, `SeedBoundBuffers`
  (sebelumnya seeding attrib mustahil bersih karena
  panggilan `rec_*` pra-jendela kena `kFlagStray`).

Yang terbukti nanti tetap hanya "urutan panggilan GL +
argumen ternormalisasi (kini termasuk isi array vertex
CPU yang ter-draw) + efek CPU setara, di bawah skrip
query yang dinyatakan", ≥2 skenario, flags 0 kedua sisi.
Urutan sama ≠ render sama; isi buffer GPU di balik
handle/offset tidak dibandingkan.

## Case diagnostik `gl_installer_diag` (0 klaim)

Anchor `dladdr` = alamat `HandleBeachToysStuff` kedua
sisi (tidak dipanggil, tidak diklaim di sini; klaimnya
batch23). Dua siklus install→verifikasi→panggil→restore:
`InstallBoth` wajib sukses 148 (`present` 74+74),
identitas tiap slot = `rec_*` tabel dan nilai lama bukan
perekam, panggilan lewat slot orig (`glClearColor`) +
slot rev (`glViewport`) tercatat, urutan
VertexAttribPointer CPU→Enable→DrawArrays menghasilkan
`va[0:buf[24]#...]` flags 0, `Restore` mengembalikan
148 nilai lama persis, siklus kedua membuktikan restore
bersih (bukan sisa `rec_*`). Gagal install tercatat
sebagai check gagal + `why` installer dan wajib 0 patch
tersisa. Case ini **tidak** membuktikan panggilan PLT
dari badan fungsi game/rev nyata (slot dipanggil
langsung adapter), urutan GL target mana pun, atau
render — itu pekerjaan case klaim pertama sesudah
gerbang ini lulus.

## Verifikasi host (TERAMATI, 2026-12-19)

- Generator: `--emit-header` + `--check-header` OK
  (74 GOT + 3 dinamis); `--check-orig`/`--check-rev` OK
  74/74 terhadap `build/lib/arm64-v8a/libGTASA.so` +
  `libdtrev.so` yang sudah ada (build 18 Des;
  `build_apk.sh` tidak dijalankan penuh).
- Parse JMPREL offline DSO asli yang sama (mirror
  preflight, baca file ELF): libGTASA.so 6.335 entri
  JMPREL, tepat 74 gl-like = 74 tabel, tanpa
  missing/ekstra/duplikat/dinamis-berslot; libdtrev.so
  8.811 entri, hasil sama persis. Ini bukti nama slot
  kedua DSO cocok tabel, **bukan** bukti patch di
  perangkat.
- Smoke batch25 **49/49 lulus** (host g++ -O2
  -Wall -Wextra -Werror): 26 cek perekam (identik/beda
  satu byte/rentang persis/mutasi pra-draw tertangkap/
  elements urutan indeks/offset flag/tanpa-draw flag/
  draw-0/disabled bersih/GPU seed/seed CPU/invalid/
  unset/oversize tanpa deref/jendela kedua) + 23 cek
  installer atas 5 DSO sintetis x86_64 (74 import GL
  undefined, `RTLD_LAZY`): install 148, identitas slot,
  panggilan lewat slot tercatat, tolak ganda tanpa
  merusak patch, restore persis, slot absen `glClear`
  gagal total + install ulang sukses, ekstra
  `glZzExtra` gagal, dinamis berslot `glAlphaFuncQCOM`
  gagal, anchor null gagal — semua gagal = 0 patch.
  Generator DSO sintetis: nama GOT dari `kEntryPoints`
  header, satu file C per varian berisi deklarasi +
  panggilan tiap nama dari `anchor_fn`, `gcc -O0 -fPIC
  -shared` (skrip persisnya di riwayat slice; varian
  missing membuang `glClear`, extra menambah
  `glZzExtra`, dynamic menambah `glAlphaFuncQCOM`).
- Smoke batch19 lama tetap **104/104** atas header baru.
- Syntax/compile arm64 subset: TU header perekam,
  `test_batch25_gldiag.cpp` (`-c`, NDK 26.2.11394342
  `aarch64-linux-android26-clang++ -O2 -fPIC -Wall
  -Wextra -Werror`) bersih; objek adapter mengekspor
  `dtcase_gl_installer_diag`, `rec_*` weak (jadi local
  oleh exports.map `local: *`), tanpa undefined
  `gl*`/`egl*` polos. Smoke juga syntax-check arm64.
- Registrasi: `gen_includes.py` jalan, case masuk
  `cases.inc` dengan `nsyms=0`. (Hitungan total cases/
  symbols saat itu ikut memuat slice paralel batch25
  lain, jadi tidak dikutip sebagai angka slice ini.)

## BELUM / gerbang payoff (jujur)

1. **Belum pernah jalan di perangkat**: mprotect halaman
   GOT RELRO 148 slot di fork child Android, parse ELF
   in-memory kedua DSO asli (konvensi `d_ptr` bionic),
   panggilan PLT nyata, mutex di render thread asli —
   semuanya BELUM TERBUKTI. Gerbangnya satu run
   `gl_installer_diag` (filter grup `batch25`) sesudah
   build APK penuh; build penuh itu juga yang membuktikan
   `--check-rev` atas libdtrev baru (termasuk adapter
   diagnostik ini) dan stale-check `gl_installer.h`.
2. **0 klaim dari slice ini** dan tidak ada case klaim
   GL yang ditulis. Estimasi terbuka 150–350 (batch18)
   tetap INFERENSI. Case klaim pertama sesudah gerbang:
   fungsi cabang murni urutan panggilan, ≥2 skenario
   (sukses + gagal relevan), efek non-GL dibandingkan,
   notes ledger menulis batas klaim di atas.
3. Sisa lubang perekam yang diketahui: DrawElements
   ber-element-buffer + attrib CPU (flag, di atas), isi
   buffer GPU/tekstur seed, mutasi pasca-draw tanpa draw
   ulang, span attrib >64 MiB, size GL_BGRA/type di luar
   tabel (flag), pointer GL pra-install, validasi enum
   umum (risiko 5 prep), kombinasi skenario gagal
   (risiko 1 prep). Semuanya fail-closed atau batas
   klaim tertulis, bukan lolos diam-diam.
