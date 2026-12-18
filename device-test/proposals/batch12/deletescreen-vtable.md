# DeleteScreen vtable: solusi manual slot-per-slot (batch12)

HEAD `330856e`, 2026-12-19. Host saja, tidak ada edit
`source/`/tests, tidak ada commit/push/ADB. Draft patch:
`deletescreen-vtable.patch` di folder ini (lolos
`git apply --check`, belum diterapkan). Hijau host BUKAN
verified; verified tidak naik. Klaim TERAMATI / INFERENSI /
BELUM TERBUKTI. Lanjutan `batch11/INTEGRATION.md` (anchor
DeleteScreen dicabut) + `batch11/kelas-e-vtable.md`.

Lib bukti: `~/workspace/samptest/.../libGTASA.so`
SHA-256 `ab39a4ce…355`, bukan target terkunci `12527bfd…`
(peringatan sama seperti batch11; alamat/slot cocok catatan
header/ledger build terkunci, kesamaan penuh BELUM
TERBUKTI).

## Rekomendasi: definisi vtable manual di DeleteScreen.cpp

Tambahkan di akhir `source/game/HUD/DeleteScreen.cpp`
(sesudah D0 asm yang sudah ada, tidak diubah): array
`void* const[23]` berlabel asm `_ZTV12DeleteScreen`,
`weak, used`, isi persis relokasi asli — [0]=0
offset-to-top, [1]=0 RTTI, [2]=`SelectScreen` D2,
[3]=`DeleteScreen` D0 (asm kuat di TU yang sama),
[4..22]=override warisan Char/Save/Menu/Select sesuai
urutan asli. Plus hapus weak stub nol
`tests/collision_stubs.cpp:7682-7683` (+komentarnya).
Strong fake `tests/test_start_game_screen.cpp:122`
dipertahankan (menang atas weak, pola sama seperti
SaveScreen anchor batch11).

Kenapa ini yang paling bersih dari opsi yang ada
(TERAMATI probe `/tmp/delscreen-probe`, host g++ `-O2`
+ arm64 clang NDK 26.2.11394342 `-O2 -fno-rtti`, TU asli
`DeleteScreen.cpp` + ekor draft persis):

- Emisi `V _ZTV12DeleteScreen`, 184 B, WEAK DEFAULT —
  persis asli (0x8266B8, 184 B, OBJECT WEAK), kedua
  compiler, tanpa warning `-Wall -Wextra`.
- Relokasi dibandingkan slot-per-slot dengan `.rela.dyn`
  asli: **23/23 cocok**, termasuk D1=`SelectScreen` D2
  langsung (bypass SaveSelectScreen) dan RTTI [1]=0 di
  host juga (anchor SaveScreen mengisi `_ZTI` di host).
- Semua 21 simbol slot sudah terdefinisi tepat 1× di
  `build-host/libgtarev.a` (TERAMATI `nm`), jadi tabel
  tidak menambah undefined baru; satu-satunya `U
  _ZTV12DeleteScreen` arsip (StartGameScreen.cpp.o)
  ter-resolve.
- D0 asm kuat, header, dan CMake tidak disentuh; tidak
  ada simbol ctor/dtor tambahan (asli hanya D0 weak,
  tanpa D1/D2 — TERAMATI dynsym).
- Link probe: manual+definisi slot jalan (slot terisi);
  manual+strong fake → fake menang (slot nol, sesuai
  maksud test itu); manual+weak vtable instansiasi
  masa depan → link tanpa duplicate (yang menang tak
  ditentukan — bila kelak ada TU menginstansiasi
  DeleteScreen asli, tabel manual ini harus dihapus).
- Weak stub collision wajib dihapus bukan sekadar
  dirapikan: bila objek stub sudah ter-pull untuk simbol
  lain, `U` vtable terpuaskan stub nol dan linker tidak
  menarik DeleteScreen.o dari arsip untuk vtable-nya
  (semantik arsip; pola segfault audit2/batch11).

Kekurangan jujur: urutan slot dirawat tangan. Komentar
di draft memperingatkan: bila urutan virtual
MenuScreen/SelectScreen berubah, tabel ikut berubah.
Tidak ada `static_assert` yang bisa menangkap itu dari
dalam TU ini (INFERENSI).

## Opsi lain yang dibuktikan lalu ditolak

### Anchor instansiasi (batch11) — konflik hanya GCC host

`new DeleteScreen` di TU yang sama: clang arm64
**berhasil** (tidak meng-emit D0 implisit; slot D0
menunjuk asm kuat; satu-satunya selisih dari asli
D1=`SaveSelectScreen` D2). GCC host **gagal assembler**:
`symbol '_ZN12DeleteScreenD0Ev' is already defined`
(GCC meng-emit D0/D1/D2 weak implisit se-TU). Jadi
konflik batch11 itu nyata tapi khusus GCC/host
(TERAMATI reproduksi persis).

### Pindahkan D0 asm ke TU terpisah + anchor (pola SaveScreen)

Bekerja: anchor tanpa D0 asm di TU-nya compile host,
meng-emit `V _ZTV…` + weak D0/D1/D2, D0 kuat di TU baru
menang di link (persis SaveScreen/SaveScreenDtor.cpp
yang sudah terintegrasi). Ditolak karena kalah persis:
D1 slot = `DeleteScreen` D1 implisit (host) /
`SaveSelectScreen` D2 (clang), bukan `SelectScreen` D2
asli; [1]=`_ZTI` di host; butuh file baru + entri
CMakeLists; anchor menarik referensi ctor inline
(GameToSKip/AddItem/dll) ke TU. Manual menang di semua
titik itu tanpa file baru.

### Hapus asm D0 + dtor eksplisit — perilaku sama TIDAK bisa

Deklarasi `~DeleteScreen()` + definisi out-of-line
menjadikannya key function, vtable ter-emit — tapi
(TERAMATI probe mock hierarki sama bentuk, g++/clang):

- Badan kosong: compiler merantai
  SaveSelectScreen→CharSelectScreen→SelectScreen D2.
  Hasil akhir setara hanya karena dtor perantara kita
  kosong (`SaveSelectScreen.cpp:85`,
  `CharSelectScreen.cpp:83`), tapi D1 slot =
  `DeleteScreen` D1 (bukan SelectScreen D2), D0/D1/D2
  jadi kuat `T` (asli: hanya D0 weak), vtable kuat `D`
  di arm64 (asli weak), [1]=`_ZTI` di host.
- Badan memanggil SelectScreen D2 langsung (meniru
  bypass asli): compiler **tetap** menambahkan panggilan
  base `SaveSelectScreen` D2 sesudah badan → SelectScreen
  D2 jalan dua kali (relokasi probe: badan + rantai
  base). Itu double-destruction, bukan perilaku sama.
  C++ tidak memberi cara menekan panggilan base dtor.

Jadi "SelectScreen D2 langsung + operator delete,
bypass SaveSelectScreen" hanya bisa dipertahankan oleh
D0 asm yang sudah ada — yang manual vtable jaga utuh.

### Key function via override virtual baru

Menambah override (mis. `Render`) yang di-forward ke
base akan meng-emit vtable, tapi slot-nya berubah dari
`SaveSelectScreen::Render` asli ke simbol
`DeleteScreen::Render` yang tidak ada di asli.
Divergensi simbol+slot tanpa keuntungan (INFERENSI dari
aturan emisi; tidak di-probe karena sudah kalah di
kertas dari manual).

## Yang harus dilakukan integrator

1. Terapkan `deletescreen-vtable.patch` (2 file:
   DeleteScreen.cpp ekor manual, collision_stubs hapus
   weak stub). Opsional: perbarui catatan
   `DeleteScreen.h` "our TU does not emit its vtable"
   agar menyebut definisi manual ini.
2. Build host penuh + ctest (wajib; belum dilakukan di
   sini karena tidak boleh edit source). Perhatian test
   yang menarik collision_stubs + StartGameScreen.
3. `nm --defined-only build-host/libgtarev.a`:
   `V _ZTV12DeleteScreen` tepat 1, `U` tersisa 0.
4. Kompilasi arm64 DeleteScreen.cpp (sudah di-probe
   bersih di sini, ulangi sesudah patch nyata).
5. Perilaku perangkat BELUM TERBUKTI (ADB offline);
   tidak menaikkan verified, ledger tidak berubah.
