# Batch8 slice B — kelayakan adapter 8 gdtor duplikat + 27 fragmen e843419@

HEAD `54b569f`, host saja (ADB tidak terjangkau; tidak ada build APK,
run perangkat, commit, atau ubahan file bersama). Draft pendamping:
`B-draft.cpp` (1 klaim). Angka sisa dihitung ulang dari file di disk:
ledger 18.265 baris, klaim `DT_TEST` di `device-test/native/tests/*.cpp`
(regex sama dengan `gen_includes.py`, klaim qualified
`mangled@0xADDR` dihitung per baris) → **68 baris belum terklaim**,
semuanya `reversed`. Slice ini = 35 dari 68 itu.

## Jawaban singkat

**Klaim-sah dengan A/B langsung: 1 dari 35.**
**Tidak bisa diklaim jujur di harness sekarang: 34 dari 35**
(6 bare-ret tanpa badan rev callable + 1 badan rev undefined +
27 fragmen bukan fungsi). Infra klaim qualified sendiri sudah sah
dan cukup — yang menghalangi 34 baris itu bukan skema klaim,
melainkan tidak adanya badan rev yang bisa dipanggil (7 gdtor)
atau tidak adanya fungsi yang bisa dipanggil (27 fragmen).
Mengakali salah satunya (mendefinisikan badan kosong di adapter,
memanggil stub `.comm`, atau mengklaim identitas 1 instruksi
fragmen) akan menaikkan `verified` melebihi bukti — pola yang
sudah ditolak wave20/wave30/batch4, dan ditolak lagi di sini.

| Kategori | Baris | Klaim-sah | Alasan ringkas |
|---|---:|---:|---|
| gdtor 128B OSWrapperInt `0x2324E4` | 1 | **1** | badan rev `T` ada, daun `free` saja, array terpetakan |
| gdtor 128B pointers `0x232464` | 1 | 0 | badan rev hanya deklarasi, simbol `U` → stub `.comm` |
| gdtor bare-ret 4B | 6 | 0 | tidak ada badan rev callable bernama unik |
| fragmen `e843419@…` 8B | 27 | 0 | 1 instruksi + `b` ke tengah induk; rev berakhir `ret` |
| **Total** | **35** | **1** | |

## Pola klaim qualified yang sudah ada (TERAMATI)

- `tools/gen_includes.py`: klaim bare atas nama duplikat ledger
  ditolak build; klaim `"mangled@0xADDR"` diterima hanya bila
  `(mangled,address)` tepat 1 baris ledger dan tidak diklaim case
  lain. `tools/apply_verified.py` hanya menaikkan/membuat baris
  override berkunci `"mangled@0xADDR"`, tidak pernah baris bare
  bersama. Jadi satu adapter mengklaim tepat satu baris, tanpa
  menggelembungkan baris TU lain bernama sama.
- `native/loader.cpp`: `OrigSym` fail-closed untuk nama ambigu;
  `OrigSymAt(addr)` = base + alamat ledger (LOAD pertama vaddr 0);
  `RevSymNamed("rev_…")` = `dlsym` nama ekspor penuh libdtrev.
  `Ctx::pairAt(addr, revName, o, r)` di `framework.h` (komentar
  framework soal "claim nothing" sudah kedaluwarsa terhadap
  gen_includes/apply_verified sekarang — wave30/batch_gameother/
  batch4 sudah mengklaim qualified lewat pairAt).
- Preseden badan: wave30 bare-ret (opcode `ret` kedua sisi +
  panggil + snapshot-diff segmen RW nol); batch_gameother
  `bgo_gdtor_a/b` + batch4 `batch4_gdtor_l03/l05` (gdtor daun:
  sink PLT direkam GOT kedua DSO, argumen ternormalisasi
  tag-array+offset, isi array di-seed, mutasi + reentransi).
  38 dari 46 baris `__cxx_global_array_dtor*` sudah terklaim
  dengan pola-pola itu; 8 sisanya di bawah.

## 1 klaim-sah: `__cxx_global_array_dtor.42@0x2324E4` (128B)

- Asli (disasm `libGTASA.so` ab39a4ce di `device-test/build/`,
  TERAMATI): `gamepads[3..0]`, elemen `0x188`, base dari GOT
  (`gamepads` @`0x8B5A70`); per elemen hanya OSArray member
  `+0x58/+0x5C` di-nol-kan, `free(ptr@+0x60)` bila non-null
  (PLT `0x22DD10`, GOT `0x847F38` = `free@LIBC`), ptr di-nol-kan;
  urutan store interleaved `b3,free3,a3,b2,free2,a2,b1,free1,a1,
  b0,free0,a0`. Tidak membaca isi array selain field itu.
- Rev (TERAMATI): `gtasa_lib_l44::GlobalArrayDtor_OSWrapperInt`
  terdefinisi `T` di `build-android/libgtarev.a` (llvm-nm),
  source `L44LibStringUtils.cpp` meniru urutan store yang sama;
  storage `gamepads` terdefinisi (L43, asm-label `gamepads`,
  1568B) sehingga `rev_gamepads` resolvable seperti pola wave26.
- Draft `B-draft.cpp`: `pairAt(0x2324E4, rev_…OSWrapperIntEv)`,
  klaim qualified tunggal; seed pola identik + field nonzero +
  ptr sentinel per elemen; GOT `free` kedua DSO di-patch perekam
  (urutan argumen ternormalisasi indeks elemen + mask field-sudah-
  nol saat free, dibandingkan antar sisi dan terhadap jadwal
  disasm); snapshot-diff RW di luar `gamepads`+slot JMPREL nol;
  skenario ptr hadir/absen (0xF/0x0/0xA/0x5/0x8/0x1/0x6) + mutasi
  perekam. Fail-closed: tanpa patch GOT free badan tidak dipanggil
  (sentinel tidak boleh kena free asli; tanpa perekam urutan free
  tak teramati = parsial). Isi `free` sendiri tidak diklaim.
- Syntax host (`g++ -fsyntax-only`) dan arm64 NDK
  (`aarch64-linux-android26-clang++ -fsyntax-only`) lolos;
  itu bukan bukti perangkat dan tidak menaikkan status apa pun.

## 7 gdtor tidak bisa — tidak ada badan rev yang bisa dipanggil

### `0x232464` pointers[4] (128B) — badan rev undefined

Asli sebentuk `0x2324E4` (elemen `0x78`, OSArray `+0x28/+0x2C/
+0x30`, `pointers` @`0x8B5028`, daun `free` saja; disasm
TERAMATI). Tetapi rev `gtasa_lib_l44::GlobalArrayDtor_pointers`
hanya **dideklarasikan** (`L44LibStringUtils.h:122`, dirujuk
registrasi atexit di `.cpp:165`) dan **tidak terdefinisi di mana
pun**: llvm-nm `libgtarev.a` menunjukkan hanya `U
_ZN13gtasa_lib_l4424GlobalArrayDtor_pointersEv`, tanpa `T`.
Akibatnya di libdtrev simbol itu dipenuhi `gen_stubs.py` sebagai
`.comm` 64B (nama tidak ada di symtab asli → objek nol), bukan
kode: `pairAt` akan "berhasil" resolusi lalu melompat ke BSS nol,
atau — bila stub-nya `ret` — lulus vakum. Keduanya bukan A/B
badan rev. Wave26 hanya memakai nama ini sebagai identitas
registrasi atexit, tidak pernah memanggilnya (TERAMATI).
Syarat naik kelas: definisikan badan di source (cermin
`GlobalArrayDtor_OSWrapperInt` untuk `pointers`, di luar cakupan
adapter ini), sesudah itu pola draft yang sama persis berlaku.
Mendefinisikan badannya di dalam adapter = menguji kode adapter,
bukan kode rev — ditolak (alasan sama wave30).

### 6 bare-ret 4B — hanya DtorId/string, salinan plain tidak unik

| Alamat | TU asal (DWARF) | Representasi rev (TERAMATI) |
|---|---|---|
| `0x2329C4` | FrontEnd/TouchInterface.cpp | L03 `DtorId::TouchInterfaceArray` |
| `0x232C34` | FrontEnd/WidgetListShop.cpp | L03 `DtorId::WidgetListShopArray` |
| `0x2332A0` | Control/gamelogic.cpp | L03 `DtorId::GameLogicArray` |
| `0x236B80` | Peds/Gangs.cpp | L05 `atexitArray("__cxx_global_array_dtor@0x236b80")` |
| `0x237320` | Peds/PedTaskRecord.cpp | L05 string `@0x237320` |
| `0x238280` | Vehicles/VehicleAnimGroupData.cpp | L05 string `@0x238280` |

Asli keenamnya `ret` polos 4B (mis. `0x2329C4: d65f03c0`,
TERAMATI disasm; wave30 mencatat byte yang sama untuk 19
bare-ret). Sisi rev tidak punya fungsi callable untuk baris ini:
L03 hanya enum `DtorId` + registrasi hook, L05 hanya string nama
registrasi — tidak ada badan. Satu-satunya definisi bernama plain
`__cxx_global_array_dtor` di `libgtarev.a` adalah 14 salinan
lokal `t` compiler-generated dari TU game (llvm-nm TERAMATI);
aturan globalize build hanya mengglobalkan nama berdefinisi tepat
1, jadi tidak satu pun tereksport sebagai `rev___cxx_global_array
_dtor`, dan kalaupun satu dipilih paksa, tidak ada bukti salinan
mana milik TU mana (alamat/badan semua `ret` identik — memilih
sembarang salinan lalu mengklaim 6 baris = 1 badan `ret` generik
dihitung 6×, penggelembungan persis yang dilarang). Ini alasan
wave30 mengklaim 13 bare-ret berbadan ekspor unik dan secara
eksplisit tidak mengklaim 6 ini; batch1–4 menolaknya lagi.
Syarat naik kelas: badan asm-label bersufiks TU per baris di
source (pola `__cxx_global_array_dtor.PCPlantsMgrFree` dkk.),
sesudah itu pola wave30 (opcode + panggil + segment-diff) sah
per baris. Fungsi kosong yang didefinisikan adapter lalu
dipanggil = vakum, ditolak.

## 27 fragmen `e843419@…` tidak bisa — bukan fungsi utuh

Semua 27 baris: ukuran 8B, `source_file_dwarf` kosong, badan rev
`NoSourceFree::Frag_*` terdefinisi `T` (27/27, llvm-nm TERAMATI),
tetapi kesetaraan yang bisa diuji hanya identitas 1 instruksi:

- Asli = 1 instruksi load/store + `b` tak-bersyarat kembali ke
  tengah fungsi induk (kata kedua ke-27 fragmen semuanya branch
  `0x14xxxxxx`, dicek dari byte `libGTASA.so`; contoh `0x26A2C4:
  ldrb w8,[x8,#7]; b 0x269004` = `RQTexture::SetAniso+0x28`).
  Register operand adalah state hidup di titik sisip induk
  (termasuk callee-saved `x20/x21/x25/s11`), hasil tidak kembali
  di `x0/s0` (`NoSourceFree.h`, TERAMATI + INFERENSI asal-usul
  binary-rewriting di sana). Memanggil fragmen asli sebagai
  fungsi = melompat ke tengah induk dengan register sampah:
  bukan eksperimen yang sama, dan berbahaya/tidak deterministik.
- Rev = instruksi yang sama + `ret` (bukan branch ke induk;
  "continuation equivalence standalone BELUM TERBUKTI / not
  applicable", `NoSourceFree.h`). Jadi kedua sisi **sengaja
  berbeda** di kata kedua dan di kontrak panggilnya.
- Infra klaim tidak menghalangi secara mekanis — nama fragmen
  unik di ledger, klaim bare lolos `gen_includes.py` (regex
  qualified mensyaratkan akhiran `@0x…` yang tidak dimiliki nama
  fragmen) dan baris override bare-nya ada di
  `status-overrides.csv`, jadi `apply_verified.py` akan
  menaikkannya bila case lulus; bentuk qualified
  `e843419@…@0xADDR` juga lolos. Justru karena itu klaimnya
  harus ditolak di level bukti: case terkuat yang jujur adalah
  cek identitas kata pertama + rev kata kedua `ret`, yang sudah
  ada sebagai diagnostik **tanpa klaim**
  `dropped_w20_e843_insn_identity` di `test_wave20.cpp` dengan
  catatan eksplisit "must not raise anything to verified".
  Mengklaim 27 baris dari cek itu = verified melebihi bukti
  (branch target, konteks register, dan efek in-situ tidak
  teruji dan tidak bisa diuji sebagai fungsi).
- Satu-satunya jalan sah di luar A/B fungsi: keputusan kebijakan
  koordinator/Farhan untuk mereklasifikasi baris fragmen di
  ledger (mis. status khusus non-fungsi) — bukan adapter, dan
  bukan `verified` A/B. Di dalam harness ini: tetap `reversed`.

Daftar 27 (alamat ledger; instruksi dari `NoSourceFree.cpp`/
wave20): `0x26A2C4, 0x33546C, 0x3622E4, 0x3E9884, 0x3E988C,
0x3F7510, 0x3F7518, 0x403848, 0x423750, 0x42AB7C, 0x431374,
0x44F04C, 0x468930, 0x49C064, 0x4C0D1C, 0x4CEF10, 0x4EC508,
0x5297AC, 0x5837F0, 0x5837F8, 0x5C89A0, 0x60886C, 0x608874,
0x689748, 0x696D5C, 0x6B5F28, 0x6CF214` — semuanya pola yang
sama (1 load/store + `b` induk), tidak ada pengecualian per
baris yang mengubah kesimpulan (termasuk satu-satunya store
`0x3F7518 strb wzr,[x8]`: tetap butuh `x8` hidup dari induk dan
berakhir branch, bukan ret).

## Langkah integrator

1. Pindahkan `B-draft.cpp` ke `device-test/native/tests/`
   (mis. `test_batch8_gdtor.cpp`), regen `gen_includes.py`
   (klaim qualified tunggal harus diterima; duplikat case name
   tidak ada), build APK, run terfilter `batch8` di perangkat.
   Lulus = tepat 1 baris (`__cxx_global_array_dtor.42@0x2324E4`)
   naik lewat `apply_verified.py`; gagal patch GOT = case gagal
   eksplisit, bukan klaim parsial.
2. 34 baris lain jangan diklaim dari gelombang adapter mana pun
   sampai syarat source-nya terpenuhi (badan `pointers` +
   6 asm-label bare-ret di source) atau ada keputusan kebijakan
   ledger untuk fragmen. Sesudah source itu ada, pola draft ini
   (pointers) dan pola wave30 (bare-ret) langsung berlaku —
   perkiraan +7 klaim sah, fragmen tetap 0.

## BELUM TERBUKTI

- Draft belum di-build APK/dijalankan di perangkat; resolusi
  `rev_gamepads`, slot GOT `free` libdtrev, dan `mprotect`
  halaman RELRO di perangkat belum terbukti (fail-closed bila
  gagal). Hash target terkunci `12527bfd…` vs build terbundle
  `ab39a4ce…` adalah persoalan lama belum diputuskan Farhan,
  tidak diubah di sini; alamat di atas konsisten dengan ledger
  + build terbundle yang dipakai loader.
