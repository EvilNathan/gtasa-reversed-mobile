# FX sisa — draft adapter A/B (library2 10/10)

Status: **DRAFT proposal**, belum dijalankan di perangkat, belum
terdaftar di `cases.inc`, tidak ada klaim `verified` dari dokumen ini.
Draft kode: `10-fx-sisa.cpp` di direktori yang sama (lolos
`g++ -fsyntax-only` host; belum dikompilasi NDK/device).

## Hitungan (TERAMATI dari ledger)

`ledger/functions-arm64.csv`, `subsystem=FX`: 437 baris =
380 `verified` + **57 `reversed`** (57 alamat+mangled unik).
Komposisi 57:

| Kelompok | n | Isi |
|---|---:|---|
| `FxInfo*_c::Load` | 32 | 31 tail-call 8 byte ke interp Load + `FxInfoSelfLit_c::Load` bare `ret` 4 byte (`FxInfoSize_c` 24 byte: cabang version) |
| Load komposit | 7 | `FxInterpInfo{Float,U255,32,255}_c::Load`, `FxPrimBP_c::Load`, `FxEmitterBP_c::Load`, `FxInfoManager_c::Load` |
| Load project/system | 4 | `FxManager_c::LoadFxProject`, `LoadFxSystemBP`, `FxSystemBP_c::Load`, `FxEmitterBP_c::LoadTextures` |
| File bebas | 2 | `ReadLine` (24 B), `CloseFile` (4 B tail-call) |
| Render | 5 | `RenderBegin/RenderAddTri/RenderEnd`, `FxEmitterBP_c::Render` (3700 B), `RenderHeatHaze` (2284 B) |
| Lain | 3 | `Fx_c::Init`, `FxEmitterBP_c::CreateInstance`, `FxManager_c::FreeUpParticle` |
| Dtor D0 abstrak | 4 | `FxInfo/FxInterpInfo/FxPrim/FxPrimBP` — `brk #1` |

Konteks: `test_wave5.cpp` sudah mengklaim 331 simbol FX dan secara
eksplisit menyisakan keluarga ini (header file itu: file-Load, GL
render, `FreeUpParticle` div-by-zero, D0 trap). `CreateInstance`
sebenarnya sudah punya kasus `fx_w5_meth_4_5` tapi masih `reversed`;
akar crash rev-only (placement-new `FxPrim_c` C1 yang tidak ada,
bound ke stub `.comm` nol) sudah diperbaiki di working tree
`source/game/Fx/FxEmitter.cpp` (panggil C2 langsung, belum
ter-commit saat proposal ini ditulis) — tinggal rerun kasus itu,
bukan adapter baru.

## Klasifikasi

### Bisa (3) — tanpa prasyarat baru

| Fungsi | Alasan |
|---|---|
| `FxEmitterBP_c::CreateInstance` | Adapter sudah ada (`fx_w5_meth_4_5`); fix C2 tinggal rerun. Risiko sisa: normalisasi pointer heap/vtable di `runMeth`. |
| `FxInfoSelfLit_c::Load` | Bare `ret`; sentinel object + file/version sweep, objek harus tak berubah. Bukti lemah tapi memang seluruh badannya. Di draft ikut `fx10_info_load_4`. |
| `FxManager_c::FreeUpParticle` | Seed 2 sistem (satu `m_mustCreatePrts`, satu BP 1 prim 1 partikel), `srand` identik sebelum tiap sisi. RNG libc bersama, urutan pilihan sama. `num=0` (div-by-zero quirk) sengaja tidak diuji. Draft: `fx10_free_up_particle`. |

### Bisa bersyarat probe file (42) — satu prasyarat bersama

`ReadLine`, `CloseFile`, 4× `FxInterpInfo*_c::Load`, 31×
`FxInfo*_c::Load` (selain SelfLit), `FxPrimBP_c::Load`,
`FxEmitterBP_c::Load`, `FxInfoManager_c::Load`,
`FxSystemBP_c::Load`, `FxManager_c::LoadFxSystemBP`.

Alasan bisa: semua membaca teks lewat
`ReadLine → CFileMgr::ReadLine → OS_File*`. `OS_File*` adalah
eksternal tak-ter-reverse, ter-bind ke orig untuk **kedua** sisi;
alokasi pool dari `g_fxMan` per sisi bisa di-seed arena identik
(pola `test_wave5.cpp` `seed()`). Satu file `.fxp` sintetis identik
→ objek hasil + isi arena pool harus identik byte-per-byte
(pointer dinormalisasi ke offset arena). Format baris TERAMATI dari
badan Load: interp = per attrib 4 baris header + 3 baris/key;
attribs per kelas TERAMATI dari `FX_INFO_CLASS` di
`FxInfoManager.h` (0–9, Flat 9, Smoke 8); `FxInfoSize_c`
version ≤104 memaksa attribs 2.

**Prasyarat BELUM TERBUKTI (risiko utama seluruh kelompok):**
apakah `OpenFile/OS_FileOpen` orig mau membuka file sintetis di
harness device-test. Wave5 dan test lain menghindari jalur ini
("OS_FileOpen yang belum terinisialisasi di harness",
`test_platform_world.cpp`). Kemungkinan gagal: prefix root storage
sendiri, tolak path absolut, butuh `CFileMgr::Initialise` (ZIP
storage), `ms_dirName`/`fileDataArea` per sisi harus di-seed.
Draft memisahkan ini sebagai kasus probe tanpa klaim
`fx10_probe_file` yang mencoba dua varian nama (absolut dengan
`ms_dirName=""`, lalu relatif dengan `ms_dirName`=dir eksternal
app) dan gagal eksplisit — bukan pass diam-diam.

Kalau probe gagal: **jangan** turunkan klaim ke jalur
`numAttribs=0` (loop Load kosong). Itu membuktikan hampir tidak
ada perilaku parsing; 42 fungsi ini turun ke parsial/tidak sampai
ada jalur file (mis. salin subset `effects.fxp` asli ke dir
eksternal app sesuai README device-test, atau inisialisasi OS
file layer di loader — keduanya keputusan koordinator, file
bersama).

Catatan cakupan di dalam kelompok ini:

- `FxSystemBP_c::Load` varian 1-prim memanggil `LoadTextures` →
  `RwTextureRead("NULL", …)` eksternal. Kalau itu crash, pakai
  varian 0-prim saja dan turunkan fungsi ini ke parsial.
- Nama info tak dikenal di `FxInfoManager_c::Load` sengaja tidak
  diuji: slot tak tersentuh lalu di-deref (quirk crash kedua sisi,
  bukan bukti).
- Handle null untuk `ReadLine/CloseFile` sengaja tidak diuji
  (`OS_File*` deref unchecked).
- `FxInfo*_c::Load` dan interp Load diklaim dari panggilan
  langsung masing-masing (aturan framework: hanya simbol yang
  benar-benar dipanggil kedua sisi), bukan dari tail-call transitif.

### Parsial (8) — gerbang/jalur aman bisa, badan utama tidak

| Fungsi | Yang bisa diuji | Yang tidak |
|---|---|---|
| `RenderBegin` | Global per sisi (`g_pRaster/g_pMatrix/g_pVertex3d/g_rwFlags/g_numTris/g_numVertices`, orig `0xA06358..`, rev `rev_g_*`), counter nol, ptr = `TempVertexBuffer` eksternal sama untuk kedua sisi | `RwRenderStateGet/Set(1)` eksternal: butuh fake engine wave5 (`curCamera` null → error return); BELUM TERBUKTI `Get` aman |
| `RenderAddTri` | Jalur non-flush penuh: vertex 0x24 B ditulis ke scratch per sisi, UV hanya bila `g_pRaster`, truncasi warna uint8, counter | Flush saat `oldTris>4093 \|\| oldVertices≥2042` → `RwIm3DTransform/RenderPrimitive/End` GL |
| `RenderEnd` | `numTris=0` early return | Flush GL yang sama |
| `FxEmitterBP_c::Render` | Gerbang: `heatHaze` tanpa info, latch `g_fxMan+0x110` bila ada info 0x4008, list kosong return | Particle path: kamera, raster tekstur, `ProcessRenderInfo`, smoke `std::rand()` jitter (bisa di-`srand` identik), flush GL |
| `FxEmitterBP_c::RenderHeatHaze` | List kosong return sebelum deref tekstur | Sama seperti Render |
| `FxEmitterBP_c::LoadTextures` | Tekstur tak ditemukan → slot null kedua sisi, `NULL` dilewati version ≥102, ret 1 | Tekstur ketemu butuh TXD/RW dictionary hidup; `RwTextureRead` bisa crash tanpa RW init |
| `FxManager_c::LoadFxProject` | Jalur file-absen: slot TXD + `OpenFile` gagal → ret 0, quirk TXD tetap current (butuh fake TXD pool wave5) | Parsing project asli + `LoadTxd` RW |
| `Fx_c::Init` | Jalur file-absen yang sama + `m_randomizer=0`, 17 sistem statis null, ret true | `models\effects.fxp` + TXD asli, `CreateFxSystem` ketemu |

Keputusan klaim untuk parsial ada di koordinator. Preseden wave5
mengklaim banyak fungsi dari empty-state, tapi di sini badan utama
`Render` (3700 B) dan `LoadFxProject` justru yang tidak teruji;
draft menandai kasusnya `fx10_render_gate` /
`fx10_load_textures_missing` dan **tidak** mengimplementasikan
`LoadFxProject/Init` (butuh salin `setupTxd+setupEngine` wave5).

Probe lanjutan yang bisa menaikkan parsial: panggil
`RwIm3DTransform` sekali tanpa kamera/GL — kalau return null
dengan anggun (bukan crash), flush path `RenderEnd/RenderAddTri`
dan particle path `Render` dengan 1 partikel seed bisa dibandingkan
lewat isi `TempVertexBuffer`. BELUM TERBUKTI, jangan diasumsikan.

### Tidak bisa (4) — D0 abstrak

`FxInfo_c::~FxInfo_c` D0, `FxInterpInfo_c::~FxInterpInfo_c` D0,
`FxPrim_c::~FxPrim_c` D0, `FxPrimBP_c::~FxPrimBP_c` D0: bare
`brk #1` di orig dan rev (TERAMATI header + wave5 r5 sig5),
tak terjangkau lewat vtable abstrak. Framework mencatat crash
child sebagai fail, jadi tidak ada A/B yang lolos; bukti yang ada
hanya struktural + kesetaraan disassembly. Satu-satunya jalan
naik kelas adalah ekstensi framework expect-signal (file bersama,
di luar wewenang proposal ini) — dan itu pun keputusan kebijakan
`verified`, bukan teknis.

## RNG / render state — ringkasan risiko

- **RNG bukan penghalang** di mana pun di kelompok ini: `rand()`
  libc bersama, `srand` identik sebelum tiap sisi (preseden
  wave5). Titik RNG: `FreeUpParticle` (`rand()%num`), smoke jitter
  di `Render`. Risiko hanya desinkronisasi bila satu sisi
  mengonsumsi `rand()` ekstra — itu justru yang A/B deteksi.
- **Render state** adalah penghalang nyata: `RwRenderStateGet/Set`,
  `RwIm3DTransform` flush, raster dari tekstur. Semua eksternal
  orig untuk kedua sisi, jadi kalau aman dipanggil, hasilnya
  deterministik; pertanyaan terbukanya hanya crash/tidak tanpa
  engine/kamera/GL context.
- **Pool global** `g_fxMan`: semua Load mengalokasi di sana;
  seed arena identik wajib, dan kasus harus jalan per sisi dengan
  arena bersih agar offset alokasi sebanding. Draft membandingkan
  `m_currByte` + isi arena terpakai.
- **File bersama**: kedua sisi membuka file sintetis yang sama
  secara bergantian; tidak ada penulisan oleh fungsi yang diuji,
  jadi tidak ada kontaminasi antar sisi. File ditulis adapter ke
  dir eksternal app sendiri (bukan `/sdcard/GTASA`).
- **Kasus dipecah ≤8 simbol** (pelajaran wave5): satu crash tidak
  menghanguskan lebih dari 8 klaim.

## Akuntansi draft

Simbol `reversed` yang dikutip draft `.cpp`: 50 diklaim di
`DT_TEST` (42 bersyarat-file + SelfLit + FreeUpParticle +
RenderBegin/AddTri/End + Render/HeatHaze gerbang + LoadTextures)
+ 4 helper bukan-klaim (`OpenFile`, anchor `FxManager_c` C1,
`ms_dirName`, `fileDataArea`). Sisa 7: `CreateInstance` (kasus
wave5 ada), `LoadFxProject` + `Fx_c::Init` (parsial, belum
diimplementasikan), 4× D0 (tidak bisa). 50 + 1 + 2 + 4 = 57.

Urutan eksekusi yang disarankan koordinator:
1. Rerun `fx_w5_meth_4_5` sesudah fix C2 ter-commit (1 fungsi).
2. `fx10_probe_file` — menentukan nasib 42 fungsi.
3. Bila probe lolos: interp → info → komposit → system.
4. `fx10_free_up_particle`, render gerbang/non-flush.
5. Keputusan klaim parsial + D0 tetap `reversed`.
