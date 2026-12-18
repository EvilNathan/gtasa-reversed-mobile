# Batch22 — `CWaterLevel::HandleBeachToysStuff` 0x6BB94C (72B)

Worker host, HEAD `0853d64`, ADB mati: tidak ada perangkat, tidak
ada commit, tidak ada klaim didaftarkan. Verified tetap
12.636/18.265. Draft adapter: `beachtoys_draft.cpp` di folder ini
(bukan `native/tests/`, `gen_includes.py` hanya memindai
`native/tests/*.cpp`, jadi `DT_TEST` di draft tidak terdaftar).

**Kesimpulan:** audit lama benar untuk source sekarang — case
yang hanya merekam `FindPlayerPed(-1)` parsial. Tetapi alasannya
bisa ditutup: disasm membuktikan badan orig seluruhnya adalah
sink itu **ditambah transisi guard statik**, dan guard itu
teramati per sisi pola wave113/136 **sesudah** perbaikan source
2 baris di §3. Tanpa perbaikan itu adapter jujur harus gagal
setup (guard rev tidak ada), bukan lulus. Sesudah perbaikan,
badan rev hasil kompilasi identik struktur dengan orig (72B,
guard sama nama/ukuran, storage sama-sama tidak ada), dan draft
adapter di §4 menguji seluruh badan yang teramati. Tetap
**BELUM TERBUKTI** sampai lulus di perangkat.

## 1. Bukti disasm orig (TERAMATI)

`libGTASA.so` samptest, sha256 `ab39a4ce…073355` (build ledger
berjalan; hash terkunci `12527bfd…` di `docs/TARGET.md` BELUM
TERBUKTI untuk rincian slot/alamat ini — setup draft gagal
eksplisit bila alamat beda). Ledger: `0x6BB94C,72,
_ZN11CWaterLevel20HandleBeachToysStuffEv`, Vehicle, `reversed`.

```asm
6bb94c: stp  x29, x30, [sp, #-0x10]!
6bb950: mov  x29, sp
6bb954: mov  w0, #-0x1
6bb958: bl   0x227fc0            ; PLT -> GOT 0x845090
                                   ; JUMP_SLOT _Z13FindPlayerPedi
6bb95c: adrp x8, 0xcbe000
6bb960: add  x8, x8, #0x8c8      ; guard 0xCBE8C8
6bb964: ldarb w8, [x8]
6bb968: tbnz w8, #0x0, 0x6bb98c  ; sudah init -> ret
6bb96c: adrp x0, 0xcbe000
6bb970: add  x0, x0, #0x8c8
6bb974: bl   0x227660            ; PLT -> GOT 0x844BE0
                                   ; JUMP_SLOT __cxa_guard_acquire
6bb978: cbz  w0, 0x6bb98c        ; acquire==0 -> ret
6bb97c: adrp x0, 0xcbe000
6bb980: add  x0, x0, #0x8c8
6bb984: ldp  x29, x30, [sp], #0x10
6bb988: b    0x22b5b0            ; PLT -> GOT 0x846B88
                                   ; JUMP_SLOT __cxa_guard_release
6bb98c: ldp  x29, x30, [sp], #0x10
6bb990: ret
```

Fakta yang mengikat:

- **Urutan: `FindPlayerPed(-1)` dulu, guard sesudahnya.**
  Hasil sink dibuang (`x0` tidak pernah dites/dibaca; langsung
  ditimpa alamat guard di jalur init).
- **Tidak ada instruksi init di antara acquire dan release**,
  dan **tidak ada akses storage sama sekali**: tidak ada load/
  store selain `ldarb` guard. Tidak ada panggilan
  `CreateBeachToy` atau sink lain — badan beach-toy memang
  teroptimasi hilang, yang tersisa hanya sink + guard.
- Simbol guard ada di symtab: `0xCBE8C8`, 8 byte, `b
  _ZGVZN11CWaterLevel20HandleBeachToysStuffEvE23prevBeachBallCreatedPos`.
  Simbol storage `_ZZN…E23prevBeachBallCreatedPos` **tidak ada**
  di `nm` (satu-satunya `prevBeach…` adalah guard itu).
  DWARF mengenal variabelnya (`prevBeachBallCreatedPos`, tipe
  `CVector`, decl `Vehicles/WaterLevel.cpp:6023`) tanpa lokasi.
  Jadi storage bukan "tidak bisa dibandingkan" — storage memang
  tidak eksis di binary; satu-satunya state persisten badan ini
  adalah byte0 guard.
- Guard diapit `_ZL33fWaterFogVolumeLeaveFadeWaitTimer`
  (0xCBE8C0) dan `_ZN17CPlantSurfPropMgr16m_SurfPropPtrTabE`
  (0xCBE8D0): tidak ada ruang 12-byte CVector di sekitarnya.

## 2. Badan rev sekarang (TERAMATI) — kenapa belum bisa diklaim

`source/game/Core/WaterLevel.cpp:1170`:

```cpp
void CWaterLevel::HandleBeachToysStuff() {
    static CVector prevBeachBallCreatedPos;
    (void)prevBeachBallCreatedPos;
    FindPlayerPed(-1);
}
```

Kompilasi NDK clang `aarch64-linux-android26-clang++ -O2
-std=c++17 -fPIC -Isource` TU ini (juga -O1/-O3/-Os, dan
`build-android/libgtarev.a` yang ada): fungsi **8 byte**,
`mov w0,#-1; b FindPlayerPed` — tail-call murni. **Tidak ada
guard, tidak ada storage** di `llvm-nm` objek. Sebabnya:
`CVector` rev (`source/game/Core/Vector.h:14`) memakai NSDMI
`x=y=z=0.0f` + ctor defaulted, jadi inisialisasi statiknya
konstan dan statik tak-terpakai ter-elide utuh. (-O0 menyimpan
storage 12B tapi tetap tanpa guard; build perangkat Release.)

Artinya ada deviasi nyata, bukan sekadar kekurangan adapter:
panggilan pertama orig mengubah byte0 guard 0→1 (sesudah sink),
rev tidak mengubah state apa pun, dan tidak ada simbol
`rev__ZGVZ…prevBeachBallCreatedPos` untuk di-seed/dibandingkan.
Case FPP-saja akan lulus menyembunyikan deviasi itu — persis
penilaian parsial `hostaudit-unclaimed38.md` §3 /
`batch10/unclaimed37.md` §3.3, yang tetap berlaku untuk source
sekarang. **Jangan daftarkan klaim dalam keadaan ini.**

## 3. Perbaikan source yang membuat guard teramati (draft integrator)

Dua perubahan, keduanya dibaca dari disasm §1: sink sebelum
statik, dan inisialisasi statik dinamis (ctor 3-arg `CVector`
yang sudah ada, `Vector.h:21`) agar guard diterbitkan seperti
orig:

```diff
-// 0x6BB94C — in the mobile build the body beyond the player lookup
-// and the static guard was optimised away (TERAMATI).
+// 0x6BB94C — mobile body is only FindPlayerPed(-1) (result
+// discarded) followed by the dynamic-init guard of the
+// optimised-away static prevBeachBallCreatedPos: no storage
+// symbol, no init stores between guard acquire/release
+// (TERAMATI disasm). The 3-arg ctor keeps the guard emitted;
+// NSDMI/defaulted ctor would elide it entirely.
 void CWaterLevel::HandleBeachToysStuff() {
-    static CVector prevBeachBallCreatedPos;
-    (void)prevBeachBallCreatedPos;
     FindPlayerPed(-1);
+    static CVector prevBeachBallCreatedPos(0.0f, 0.0f, 0.0f);
+    (void)prevBeachBallCreatedPos;
 }
```

Bukti host (TERAMATI, cuplikan persis badan di atas dengan
`Vector.h` asli, NDK clang -O2): fungsi **0x48 = 72 byte**,
urutan instruksi sama dengan orig (frame, `mov w0,#-1`, `bl
FindPlayerPed`, `ldarb` guard, `bl __cxa_guard_acquire`, `cbz`,
tail `b __cxa_guard_release`; satu-satunya beda bentuk cabang
`tbz` ke jalur init vs `tbnz` ke ret — semantik sama), simbol
`_ZGVZN11CWaterLevel20HandleBeachToysStuffEvE23prevBeachBallCreatedPos`
8 byte `b`, dan **tidak ada simbol storage** — cermin persis
orig. INFERENSI yang dinyatakan: nilai inisialisasi `(0,0,0)`
tidak teramati (storage tidak eksis; orig mungkin ctor default
non-trivial di header aslinya) — yang direproduksi adalah
perilaku teramati: guard dinamis + tanpa storage + urutan sink.
Nilai nol dipilih konsisten NSDMI rev sekarang.

Syarat integrator sesudah menerapkan: kompilasi ulang TU /
`libgtarev.a` dan buktikan dengan `llvm-nm -S` bahwa (a) fungsi
72B, (b) guard `_ZGVZ…` 8B ada tepat satu definisi (agar
`build_apk.sh` mem-prefiks `rev_` + meng-globalize lokal unik
sehingga `revNamedFn("rev__ZGVZ…")` resolve), (c) tidak ada
storage `_ZZ…prevBeachBallCreatedPos`. Bila salah satu gagal,
jangan pindah draft ke `native/tests/`.

## 4. Draft adapter (sesudah §3; BELUM TERBUKTI)

`beachtoys_draft.cpp` di folder ini, pola wave113/136,
syntax-check arm64 -O2 `-Wall -Wextra` lolos di host. Isi:

- Setup fail-closed: fn orig wajib `base+0x6BB94C`; guard orig
  `base+0xCBE8C8`; guard rev via
  `revNamedFn("rev__ZGVZN11CWaterLevel20HandleBeachToysStuffEvE23prevBeachBallCreatedPos")`
  — hilang (source sekarang) = check gagal eksplisit, case
  tidak jalan vakum/parsial. Guard kedua sisi disimpan dan
  dipulihkan utuh 8 byte.
- Satu-satunya sink dipatch GOT-recorder kedua DSO:
  `_Z13FindPlayerPedi` (orig JUMP_SLOT 0x845090; rev dicoba
  `rev_`-prefiks lalu polos, semua slot bernama itu dipatch +
  dipulihkan). Perekam mencatat argumen **dan byte0 guard saat
  sink dipanggil** — inilah yang membuktikan urutan
  sink-sebelum-guard, bukan hanya keberadaan sink.
- `__cxa_guard_acquire/release` **tidak dipatch**, jalan asli
  libc kedua sisi; hanya byte0 dibandingkan (byte lain internal
  libc++abi, pola wave113/136). Seed jujur hanya keadaan
  terjangkau: guard=0 (bss awal; tanpa storage, tidak ada pola
  penyerta yang perlu dijaga) dan guard=1 (sudah init).
- Skrip + model-check hadir:
  1. guard=0, return sink sentinel bukan-null, dua panggilan:
     log `FPP(-1,guard=0)`, `state guard=1`,
     `FPP(-1,guard=1)`, `state guard=1` — transisi 0→1 sesudah
     sink pertama, tidak ada transisi kedua, hasil dibuang.
  2. guard=1, return sink null: `FPP(-1,guard=1)`,
     `state guard=1`.
  3. Reentransi sekali di sink saat guard=0: panggilan
     bersarang meng-init (guard 0→1), panggilan luar kemudian
     melihat guard=1. Dua log sink keduanya `guard=0`. Ini
     membedakan urutan secara kausal: badan guard-dulu akan
     mencatat `guard=1` di sink luar.
- Unchecked, dinyatakan: cabang `__cxa_guard_acquire==0`
  (kontensi thread lain sedang init; tidak terjangkau
  single-thread tanpa memalsukan guard — preseden wave113/136
  membiarkan guard asli), byte guard selain byte0, isi seberang
  sink `FindPlayerPed`, alamat/slot di build terkunci
  `12527bfd…`. Tidak ada storage/return/argumen lain untuk
  dibandingkan — itu isi badannya, bukan kelalaian fixture.

## 5. Keputusan yang diminta

1. Terapkan §3 (source) + verifikasi nm tiga syarat di §3.
2. Pindahkan draft ke `device-test/native/tests/` (sesuaikan
   include ke `../framework.h`), regen `gen_includes.py`.
3. Klaim `DT_TEST` 1 simbol ini hanya naik `verified` sesudah
   case lulus di perangkat; sampai itu status tetap `reversed`,
   verified tidak berubah, dan 30 tak-terklaim tidak berkurang
   karena dokumen/draft ini.
