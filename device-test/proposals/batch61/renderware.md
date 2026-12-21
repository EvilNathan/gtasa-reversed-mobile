# Batch61 RENDERWARE — 3 akar source diterapkan + merge buffer BuildSource

HEAD `cef0446`, bukti batch60 (`~/workspace/gtasa-results/
2026-12-22-batch60/`): `renderware` 6/51 pass, 30 fail,
15 crash; `rwstuff_vis` 42/45 (fail: dot individual, duplikat
w19_c, diag b60_dot_basis 8/42); `rqtexdb` 27/39 (10 fail,
2 crash); `rw2` 77/77 bersih, tidak disentuh isinya.

Edit slice ini: source `TextureListing.cpp`, `RQTexture.cpp`,
`ES2Shader.cpp`, `RQShader.cpp` + fixture diag di
`test_wave15_rw.cpp`/`test_rw2.cpp` + file ini. Tidak ada
klaim verified dari dokumen ini; verified hanya dari pass
A/B perangkat. Disasm dari build terkunci 12527bfd
(llvm-objdump); rentang fungsi yang dikutip byte-identik
dengan build ab39a4ce di device-test/build.

Kunci bacaan batch ini: **csinc Rd,Rn,Rm,cond = cond ? Rn :
Rm+1** — bukan Rn+1. Dua dari tiga akar adalah salah-baca
csinc yang sama.

## 1. Tiga akar batch60 §1 diterapkan

### 1a. TextureListing AdjustedDim: clamp, bukan +1 (3 simbol)

`TextureListing.cpp`: `raw > 1 ? raw + 1 : 1` →
`raw > 1 ? raw : 1`, komentar quirk +1 dihapus/diganti.
Bukti disasm: GetMipSize 0x2834C0 `cmp w11,#1` /
0x2834C8 `csinc w8,w11,wzr,gt` = raw>1 ? raw : 1;
GetMipCount 0x283484/0x283488 sama dengan `hi` (dimensi
<=0x7FFF, gt/hi setara). `BlockDim`/cabang PVR tidak
berubah — dengan adjusted=max(raw,1) mereka menyusut jadi
clamp format biasa (DXT min 4, PVR4 min 8, PVR2 min 16x8).
Pool: `GetTotalSize`, `GetMipCount`, `GetMipSize`.
Batch60 mengulang angka batch59 persis (1869/378/5652
failures, firstFail sama), jadi basis fix tidak berubah.

### 1b. RQTexture mip: clamp bertanda, shift ter-mask (2 simbol)

`RQTexture.cpp` `GetMipDimensions` + `GetMipSize`:
`MaxU(width >> mip, 1)` → `MaxS(width >> (mip & 31), 1)`
(begitu juga height). Bukti disasm: 0x269318 `lsr w10,w8,w1`
(shift ter-mask 5 bit oleh encoding), 0x269320 `cmp w10,#1`,
0x269324 `csinc w11,w10,wzr,gt` = clamp **signed**
max((int32)raw,1); GetMipSize 0x2695DC..0x2695F4 pola sama.
Cabang minimum sesudahnya (`csel gt` ke min format) setara
dengan `MaxU(clamped, min)` yang sudah ada karena min>=4
di tabel / min 1 = clamped itu sendiri. `GetMipOffset`
pass, tidak disentuh. Pool: `GetMipDimensions`,
`GetMipSize` (batch60: 2688 + 1658 failures, sama persis).

### 1c. ES2Shader ctor: pixelShader = 0 (1 simbol)

`ES2Shader.cpp`: `pixelShader(0xFFFFFFFFu)` →
`pixelShader(0)`, komentar TERAMATI diperbaiki. Bukti
disasm ekor ctor: 0x2635CC `mov w9,#-1` (zero-extend ke
x9=0x00000000FFFFFFFF), 0x263608 `str x9,[x0,#0x3D8]`
menulis bonesLocation(0x3D8)=-1 dan pixelShader(0x3DC)=0
dalam satu store; vertexShader/fullProgram `str wzr`.
Pool: `_ZN9ES2ShaderC2Ev` (+ alias C1 weak yang sama).

## 2. BuildSource: akar ketemu dari diag, buffer digabung (1 simbol)

Diag batch60: s0 (caps0, flags0) 2/3 fail, s1/s2/s3 tepat
2 fail per flag (32/48) — bool selalu cocok, **kedua string
selalu beda**; s4 dense crash signal 6. Itu bukan isi
builder: `RQShader.cpp` mendefinisikan `static pixelSrc/
vertexSrc` sendiri, sedangkan builder di
`RQES2ShaderBuilderFree.cpp` append ke objek global
`_ZL8pixelSrc/_ZL9vertexSrc`-nya sendiri. BuildSource
me-reset + menyerahkan buffer kosongnya; buffer builder
tidak pernah di-reset, terakumulasi antar-panggilan sampai
strcat meluber dari 8193 byte → abort. Konflik ini sudah
didokumentasikan di `RQES2ShaderBuilderFree.h` ("drop the
copies ... or BuildSource will reset/hand out different
buffers") — merge itu yang diterapkan: `RQShader.cpp`
sekarang include header builder dan memakai objek yang
sama; definisi struct/static lokal dihapus. Kedua TU memang
sama-sama di CMakeLists (baris 65 + 256).

Bukti host (bukan verified): compile kedua TU, `nm`
menunjukkan `_ZL8pixelSrc/_ZL9vertexSrc` undefined di
RQShader.o dan defined (B) di builder.o; link + stub
externals, panggil flags {0, ~0, 0, 0x8B3C}: ret=1,
plen/vlen 89/315, 1318/3647, 89/315 (reset jalan, tidak
akumulasi), 327/1417, tanpa crash. Fixture `test_rw2.cpp`:
label check string kini memuat `olen/rlen/diff@offset`
per pixel/vertex, jadi diff isi builder (kalau masih ada)
terbaca dari firstFail. Pool: `_ZN8RQShader11BuildSource
EjPPKcS2_`; isi string tetap bergantung kebenaran builder
rev vs orig — itu yang diuji rerun rqtexdb.

## 3. Dot camera: BELUM TERBUKTI, diag di-split, source tidak diubah

Batch60 diag `b60_dot_basis` fail 8/42, firstFail v=0
flags=0x8b3c orig=-3.25 rev=-1.25. Tapi disasm
GetDotProductWithCameraVector 0x6FA2A8 terbaca persis
seperti body rev: pilih up (0x30)/right (0x0C), 0x6FA30C
`tst w2,#0x24` + `fcsel eq` (negasi bila bit 0x24 ada),
0x8000 at-term skala 2.5 bila (flags&0x300)==0 else 0.25,
0x300 s4 = up-term (bit8: `fnmadd` z dikurang; bit9 saja:
z ditambah), tambah s4 hanya bila se-tanda (fccmp lt/gt).
Untuk v=0/0x8B3C itu memprediksi -1.25 (= rev), bukan
-3.25. Bacaan alternatif "s4 dinegasi" memprediksi -3.25
di titik itu tapi 10 failure di seluruh diag, bukan 8 —
jadi tidak ada fix source yang beralasan dari data ini,
dan mengubah source dari tebakan dilarang proposal
batch60. Yang dipasang: 14 case diag 0-klaim
`b61_dot_v{0,1}_{8b3c,ffff,8030,030c,0130,0230,8024}` di
`test_wave15_rw.cpp` (run() b60 kini menerima filter
varian+flags; case b60 utuh tidak berubah), satu case per
kombo tersangka supaya tiap pasangan orig/rev terbaca dari
firstFail-nya sendiri. Dari 14 angka itu pola divergensi
(basis s4? syarat tanda? skala?) bisa diputuskan tanpa
tebakan. Pensiun duplikat `plugin_accessors_w19_c`
(test_wave19.cpp, di luar slice) tetap menunggu integrator;
jangan apply agregat w19_c+individual sebelum pensiun.

## 4. renderware 6/51: tidak disentuh batch ini

Komposisi sama seperti triase batch60 §3 (setup gate,
crash agregat, log/model di file batch pemilik case —
di luar izin slice ini). Tidak ada edit untuk grup ini;
prioritas tetap setup #4 descriptor lalu split per-entry
crash di file pemiliknya.

## 5. Urutan rerun batch61

1. **rqtexdb** — menguji 1a+1b+1c+§2 sekaligus (pool 7
   simbol: 3 listing + 2 RQ mip + ctor + BuildSource) plus
   diag b60_buildsrc s0-s4 dengan label diff baru.
2. **rwstuff_vis** — diag b61_dot_* (14 case) + b60_dot;
   dot individual tetap fail sampai pola terbaca; pensiun
   w19_c membuka 3 simbol individual dari veto.
3. renderware/rw2 tidak perlu rerun untuk slice ini
   (rw2 77/77, jangan disentuh).

Yang tidak boleh: klaim simbol di diag 0-klaim; ubah
GetMipOffset/GetRLESegSize/GetRQFormat yang pass; ubah
source dot sebelum 14 angka diag kembali; mengutip pool
sebagai kenaikan pasti.

## Verifikasi slice ini

Host: `g++ -std=c++17 -fsyntax-only` lolos untuk
`test_wave15_rw.cpp`, `test_rw2.cpp`, `TextureListing.cpp`,
`RQTexture.cpp`, `ES2Shader.cpp`, `RQShader.cpp` (warning
offsetof lama di ES2Shader.h saja). Compile+link+run host
BuildSource seperti §2. Simulasi clamp csinc vs formula
fix: 0 beda di sweep dimensi wave18 dan raw 0..0x7FFF.
Tanpa perangkat, tanpa commit/push, tanpa edit file
bersama/samptest.
