# Batch61 LIBRARY — dsp echo 3 rumus, tabel HRTF builtin, seed jsbound/azCount, diagnostik caller png

HEAD `cef0446`, library verified 1672/2108 sisa 436.
Input batch60 library: batch2 10/29 (dsp FAIL 39c/5f
ReverbUpdate eax echo orig sum 4,23312092 head
0,7062668 tail 0,95,0 rev sum 7,67736557);
batch3 11/53 (png FAIL 45c/6f colormapped1 @13
orig free(asing) rev malloc(n=8); mpg123 FAIL
66c/2f do_layer2 mh-pre jsbound orig 32 rev 0;
alc FAIL 53c/4f GetHrtf1 azCount orig 570233644
rev 392560832, coeffs/delays hash beda; jpeg FAIL
20c/3f raster0 scanbytes beda 1-2); batch4 22/34
(zlib/alc/nv PASS; globalctor FAIL 34c/4f di luar
scope library). Host saja: tanpa
perangkat/commit/push, tanpa klaim verified.
Tanpa case/check baru.

## Fix source library (TERAMATI disasm orig)

1. dsp ReverbUpdate echo (`L37AlBackends.cpp`),
   tiga rumus salah skala/faktor:
   - 0x240 = sqrt(1-echoGain^2), bukan
     sqrt(4-echoGain^2): 0x304850
     `fmsub s0,s10,s10,s8` (s10=echoGain, s8=1),
     fsqrt -> [s,#0x240]. Orig head 0,7062668 =
     sqrt(1-0,7079458^2) persis.
   - 0x284 = gain*lateGain*echoDepth, bukan
     diffusion*lateGain*echoDepth: 0x304810-20
     [sp,#0x10]=props+0xc (gain), [sp]=props+0x24
     (lateGain); 0x30490c-20 s0=s1*s2 lalu *s14
     (echoDepth props+0x5c). Dari sum/sq echo
     batch60 field ini orig 0,09=0,6*0,3*0,5,
     rev lama 0,12.
   - 0x288 = 1-(1-diffusion)*echoDepth*0,5, bukan
     4-(4-diffusion)*echoDepth*0,5: 0x304914
     s2=1-diffusion, 0x30491c s1=echoDepth*-0,5,
     0x304924 `fmadd s0,s2,s1,s8`. Orig tail
     0,95; rev lama 3,2.
   Dengan tiga fix ini sum/sq/head/tail echo
   batch60 cocok hitungan orig persis (coeff
   0x27c kedua sisi sama 0,5038059).
2. alc tabel HRTF builtin 44100 Hz
   (`L37AlBackends.cpp`): `L37DefaultAzCount/
   EvOffset/Coeffs/Delays` sebelumnya hanya
   deklarasi extern tanpa definisi di source,
   sehingga di libdtrev menjadi stub .bss dan
   GetHrtf builtin mengembalikan tabel
   nol/sampah. Kini didefinisikan dari .rodata
   orig TERAMATI: defaultAzCount@0x72632c
   (19 B, jumlah 828), defaultEvOffset@0x726340
   (19 u16 kumulatif azCount),
   defaultCoeffs@0x726366 (0xcf00 B = 828*32
   int16), defaultDelays@0x733266 (828 B).
   Verifikasi host: keempat array hasil parse
   ulang dari source byte-identik dengan rentang
   .rodata orig tersebut.

## Fixture (slice library saja)

3. alc azCount pointer (`test_batch3_library.cpp`):
   azCount@0x10 adalah pointer array uint8 per
   elevasi, bukan int. Seed lama menulis int 24
   di slot pointer (kind0 cocok semu) dan dump
   membaca bit bawah pointer tabel builtin
   (batch60 azCount sampah kedua sisi). Kini
   seed array 19 byte dan dump hash azCount(19)
   + evOffset(38) lewat pointer, coeffs/delays
   tetap hash seperti sebelumnya.
4. mpg123 jsbound seed (`test_batch3_library.cpp`):
   do_layer2 mh-pre jsbound orig 32 rev 0 bukan
   bug source: di disasm orig field 0x9414 hanya
   ditulis do_layer1 (0x2d47a4) dan do_layer2
   (0x2d5528); get_next_frame/decode_header tak
   menyentuhnya. Nilai 32 orig adalah warisan
   blok heap handle do_layer1 sebelumnya yang
   ter-free (batch60 do_layer1 kini menyimpan
   32), rev menolkan di mpg123_new (batch47).
   doScript kini seed jsbound=0 kedua sisi
   sesudah get_next_frame; do_layer menimpanya
   dan mh sesudahnya tetap dibandingkan.
5. png caller-chain diagnostik
   (`test_batch3_library.cpp`): colormapped1
   tetap orig free(asing) vs rev malloc(n=8)
   @13, png-pre/pre2 cocok. Hanya untuk kind1
   (yang sudah gagal) dan hanya event
   free(asing)/malloc(n=8), log ditambah rantai
   caller frame-pointer (simbol+offset via
   dladdr, 4 frame) agar call-site kedua event
   terbaca di firstFail rerun. Kind lain dan
   event lain tak berubah. Belum ada fix source
   png; akar BELUM TERBUKTI.

## Belum terfix (jujur)

- png colormapped: menunggu caller-chain rerun.
- jpeg raster0: akar beda 1-2 tetap BELUM
  TERBUKTI (batch60: IdctPass/tabel AAN/YCC/
  fancy/rounding/range-limit cocok rev; varian
  host semua lebih jauh dari orig). Tak diubah
  batch ini.
- globalctor TheCamera floats@608: di luar
  scope library (source/game), tak diubah.

## Potensi klaim (tanpa klaim verified)

- dsp: echo eax berpotensi identik; failure di
  belakang baris lateGains/echo (kind lain)
  belum terlihat.
- alc: GetHrtf kind1/4 berpotensi lolos
  (azCount/evOffset/coeffs/delays kini tabel
  asli); 4 failure batch60 diduga kind1+4.
- mpg123: do_layer2 mh-pre berpotensi cocok;
  1 failure lain di case itu belum terlihat.
- png/jpeg/globalctor: belum diharapkan lolos;
  caller-chain png yang dicari.

## Compile-check

- NDK aarch64-linux-android26-clang++ -std=c++17
  -fPIC -O2 -Isource -fsyntax-only -Wall -Wextra:
  L37AlBackends bersih.
- Fixture test_batch3_library syntax-only NDK
  aarch64 (-Idevice-test/native -Isource) bersih.
- Parse ulang tabel HRTF dari source: 19/19/
  26496/828 elemen, byte-identik .rodata orig.

## Rerun diminta

batch2, batch3, batch4 apa adanya.
