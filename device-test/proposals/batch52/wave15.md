# Batch52 WAVE15 — 2 sisa batch51: matfx_42 crash, txd_40 fail

HEAD `ded8bd3`, verified 15.395/18.265 pada penugasan.
Host saja: tanpa perangkat, tanpa commit/push, tanpa
klaim kenaikan verified. Label: TERAMATI / INFERENSI /
BELUM TERBUKTI.

Input batch51 `wave15` (TERAMATI jsonl): 503 kasus,
501 pass / 1 fail / 1 crash, checks=27169 failures=20.
Sisa: `rw15_matfx_42`
(`_rpMatFXOpenGLAllInOneRenderCB`, crash signal 11) dan
`rw15_txd_40` (`ConvertingTexturesScreen`, fail
checks=534 failures=20, firstFail
`log[0].a orig=535638132340 rev=535638132252`).
Kedua fix di bawah ter-scope per-entry; jalur eksekusi
501 pass tidak berubah (INFERENSI dari scoping;
bukti = rerun integrator).

## 1. txd_40: log norm tidak kenal pointer 4-mod-8

firstFail TERAMATI: `log[0].a` orig=`0x7cb6854674`
rev=`0x7cb685461c`, selisih 88. Itu alamat stack
4-mod-8, bukan nilai semantik: panggilan stub pertama
frame converting adalah fpSystem dari `CameraSize`
(request 10/6, out-param lokal stack `RwVideoMode`/
mode-index — TERAMATI source RwCamFree2.cpp +
txdSysStub batch50), disusul buffer stack
DrawRect/font. Norm log di snapshot hanya memakai
`ptrLike` (guard alignment 8), jadi alamat stack
mentah per sisi dibandingkan apa adanya.
`normBytes` sudah menormalisasi bentuk persis ini
sejak batch44/45 (`knownTag`/`heapLike`); norm log
tidak pernah dapat perlakuan yang sama — akar
fixture, bukan entry (INFERENSI kuat dari nilai +
source; 20 failures = 10/iter konsisten dengan
argumen pointer stack/heap tak-aligned di log).

Fix khusus entry ini (`contains(sym,
"ConvertingTexturesScreen")` di norm log): argumen
yang `heapLike` atau masuk buffer fixture dikenal
(`knownTag`) dinormalisasi lewat `ptrClass` yang
sama seperti normBytes — lane fixture tetap eksak
buffer+offset, lane stack/heap lain runtuh ke kelas
heap, int kecil/nilai render-state tetap eksak.
Entry lain mempertahankan perbandingan log persis
sebelumnya. Batas jujur: jsonl hanya memberi
firstFail; apakah ke-20 failures semuanya log
BELUM TERBUKTI tanpa rerun — bila ada sisa di luar
log, firstFail berikutnya akan menunjukkannya.

## 2. matfx_42: raster masked bump texture tanpa ekstensi

Crash bertahan sesudah fix batch51 (PipelinesCreate
ulang + pin lights), jadi pointer dispatch null
bukan (satu-satunya) akar — hipotesis itu gugur oleh
hasil batch51 (TERAMATI). Audit jalur bump
(enrich flags=3 BUMPENVMAP -> dispatch
`_rpMatFXOpenGLBumpMapRender`, TERAMATI source
EffectPipesMBR.cpp): bump render memanggil
`SetTextureRaster(bumpMapData->texture)`, dan field
itu BUKAN fx.tex. Enrich `SetBumpMapTexture`
menciptakan masked base texture baru
(`_rpMatFXSetupBumpMapTexture` ->
`_rpMatFXTextureMaskCreate` -> `RwRasterCreate` +
`RwTextureCreate`, TERAMATI RpMatFx.cpp), raster heap
yang dialokasi SEBELUM `seedRenderState` memaksa
`RasterExtOffset=0x80`. `SetTextureRaster` lalu
membaca `RasterExt(raster)->tex` di raster+0x80 —
melewati entri freelist raster 0x48 byte — dan
memanggil `Select`/`SetWrap` lewat kata heap apa pun
di sana (INFERENSI titik fault; tanpa logcat titik
persis BELUM TERBUKTI). Ini menjelaskan pola
batch50/51: matfx_43 DefaultRender pass karena hanya
pernah memasang fx.tex, yang raster-nya sudah
diarahkan seedRenderState ke raster aux berekstensi
hidup; AllInOne satu-satunya entry yang memasang
masked texture itu.

Fix khusus entry ini, sesudah seedRenderState +
PipelinesCreate ulang batch51 (dipertahankan):
ambil masked texture lewat getter tak-terklaim
`RpMatFXMaterialGetBumpMapBumpedTexture(fx.mat)` dan
arahkan lane raster-nya (`RwTexture+0x00`) ke raster
aux yang sama (`fx.aux+0x3000`, ekstensi RQTexture
hasMips=0). Objek masked texture, filterAddressing,
dan seluruh sekuens state bump (get/set render
state, glIsEnabled/Disable alpha-test, CalcBumpUVs,
DrawStored ter-gate) tetap jalan dan dibandingkan
seperti sebelumnya; yang diganti hanya raster yang
di fixture ini memang tidak punya ekstensi valid.
Risiko sisa BELUM TERBUKTI: sesudah crash tertutup,
sekuens bump bisa saja fail A/B murni (tabel blend,
urutan queue) — itu hasil jujur berikutnya, bukan
regresi pass.

## 3. File diubah + compile-check

- `device-test/native/tests/test_wave15_rw.cpp`
  (redirect raster bumped texture khusus AllInOne;
  norm log heapLike/knownTag khusus
  ConvertingTexturesScreen)
- File ini.
- Source RenderWare tidak diubah: kedua akar di
  fixture/normalisasi snapshot, bukan body rev
  (TERAMATI dari audit source di atas). File bersama
  tidak disentuh.

Compile-check TERAMATI bersih: host
`g++ -std=c++17 -fsyntax-only` dan NDK
`aarch64-linux-android26-clang++ -std=c++17 -fPIC
-O2 -fsyntax-only` untuk TU wave15_rw.

## 4. Rerun yang diminta integrator

Grup `wave15` penuh (503 kasus). Harapan: 503 pass
bila kedua akar di atas lengkap; risiko sisa BELUM
TERBUKTI: titik fault matfx_42 persis, fail A/B
sekuens bump sesudah crash tertutup, dan failures
txd_40 di luar log. Verified hanya naik dari pass
A/B perangkat; tidak ada angka kenaikan diklaim
dari host.
