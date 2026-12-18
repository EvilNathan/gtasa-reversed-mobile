# Batch18 — penerapan warning kosmetik (stringop/strict-aliasing/unused-variable)

Tanggal: 2026-12-19 ±05:17–05:25 WIB. Host saja, ADB mati, tidak ada
commit/push, verified tidak naik. Basis: HEAD `39de363` +
`device-test/proposals/batch16/warnings-next.md` (kelas
`-Wstringop-truncation` 21 baris/17 lokasi, `-Wstrict-aliasing`
19/14, `-Wunused-variable` 12/12). Nomor baris di bawah = HEAD
`39de363`; tree kerja bersamaan digeser worker batch18 lain
(stub array-bounds +5 baris di `Entity.cpp`/`Script*Free.cpp`,
L38 modulator) — file-file itu tidak disentuh worker ini.

## Kesimpulan (TERAMATI)

- **`-Wunused-variable` 12/12 DITERAPKAN** dengan dummy
  `(void)var;` — satu-satunya kelas di cakupan ini yang fix-nya
  kosmetik murni dan **terbukti nol-codegen**: 6 file yang diubah
  menghasilkan objek **byte-identical** (`cmp` + SHA-256 sama
  sebelum/sesudah, tabel di bawah), warning kelas ini 12 → 0.
  Variabelnya sendiri dipertahankan (bukan dihapus), jadi
  korespondensi disasm tidak kabur.
- **`-Wstringop-truncation` 21/17 dan `-Wstrict-aliasing` 19/14
  TIDAK diubah** — tidak ada fix nol-codegen yang jujur untuk
  keduanya: membungkamnya butuh mengubah semantik (tambah NUL,
  ganti `strncpy`→`memcpy`, ganti reference-cast→`memcpy` yang
  mengubah bentuk akses/signature callee) atau pragma silencing
  yang menyembunyikan quirk setia-asli dari pembaca berikutnya.
  Vonis per lokasi di bawah; semua setia-asli/terdokumentasi.
- Kompilasi target semua file ketiga kelas: exit 0, hitungan
  terkonfirmasi ulang di tree kerja (stringop 14+5+1+1=21,
  strict 3+10+1+1+2+1+1=19, unused sesudah fix 0).

## Metode (TERAMATI)

```sh
# flag persis build-host (flags.make gtarev)
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall -Wextra \
    -Wno-invalid-offsetof -c <file.cpp> -o /tmp/.../before|after/<file>.o
cmp before/<file>.o after/<file>.o   # + sha256sum
```

Sapuan penuh 1.322 TU tidak diulang: tree sedang diubah worker
batch18 lain secara bersamaan, jadi sapuan penuh akan mencampur
keadaan; kompilasi target per file kelas ini cukup untuk
mengkonfirmasi hitungan batch16 (semua cocok persis).

## 1. Diterapkan: `-Wunused-variable` 12/12

| Lokasi (HEAD) | Variabel | Sifat | Fix |
|---|---|---|---|
| `Ped.cpp:1518` | `colMaxX` | Dibaca dari colModel +0xC bersama min/max lain, tak dipakai hitungan side (setia-asli) | `(void)colMaxX;` sesudah `colMaxZ` |
| `Automobile.cpp:2140` | `newNode` | Dibaca AutoPilot+0x04, jalur asli memakai baca ulang `At<uint16>` | `(void)newNode;` |
| `Automobile.cpp:2686` | `hitGround` | Hasil `ProcessVerticalLine` asli tak dipakai; yang dipakai `groundPoint` | `(void)hitGround;` |
| `Bike.cpp:1852` | `a = wheel*2` | Indeks asli tak dipakai; `index` dipilih dari ratio history | `(void)a;` |
| `L32Alc.cpp:33,34` | `ret` ×2 | `pthread_mutex_lock/unlock`, hanya dipakai `assert` (mati di NDEBUG) | `(void)ret;` dalam one-liner |
| `L32Alc.cpp:212,350` | `ret` ×2 | `pthread_mutex_destroy`, idem assert | `(void)ret;` sesudah assert |
| `L35AlHelpers.cpp:679,683,687` | `ret` ×3 | Enter/Leave/DeleteCriticalSection, idem assert | `(void)ret;` sesudah assert |
| `L10Jpeg.cpp:454` | `compptr` | Loop expand-bottom-edge asli mengambil compptr tapi memakai `image_width` (komentar TERAMATI di bawahnya) | `(void)compptr;` |

Catatan: `ret` di `InitializeCriticalSection` (`L35AlHelpers.cpp:670`)
bukan kelas ini (unused-but-set, di luar cakupan) — tidak disentuh.

### Bukti byte-identical (TERAMATI)

| File | SHA-256 objek sebelum = sesudah | unused sebelum→sesudah |
|---|---|---|
| `source/game/Peds/Ped.cpp` | `324d56ee…bbf2` | 1→0 |
| `source/game/Vehicles/Automobile.cpp` | `a85e871a…24e8` | 2→0 |
| `source/game/Vehicles/Bike.cpp` | `689274ee…a91` | 1→0 |
| `source/library/openal/L32Alc.cpp` | `fb33c9f3…2d3` | 4→0 |
| `source/library/openal/L35AlHelpers.cpp` | `cca88e47…5887` | 3→0 |
| `source/library/jpeg/L10Jpeg.cpp` | `bc6054a0…427` | 1→0 |

Keenamnya `cmp` identik, exit 0. Warning lain di file-file itu
(strict-aliasing Bike, dll) tidak berubah jumlahnya.

## 2. Tidak diubah: `-Wstringop-truncation` 21 baris / 17 lokasi

Alasan umum: `strncpy` fixed-width adalah perilaku asli; menambah
NUL eksplisit / mengganti `memcpy` mengubah byte yang ditulis
(padding nol `strncpy`, byte terakhir field) dan mengaburkan
quirk. Pragma per-baris memang nol-codegen, tapi menyembunyikan
laten yang justru perlu terlihat — ditolak.

### 2a. Fixed-width 8 byte, label script (11 lokasi)

Sumber `label[16]` dari `ReadTextLabelFromScript(label, 8)` atau
nama 8-char; tujuan field 8 byte. Tanpa NUL bila tepat 8 char —
format asli, pembaca in-tree memakai panjang tetap.

| Lokasi | Tujuan | Kenapa setia-asli |
|---|---|---|
| `Script3Free.cpp:1519` | `CStats::LastMissionPassedName[8]` | Laten terdokumentasi batch16: `SimpleVariablesSaveStructure` meneruskannya sebagai C-string bila `[0]!=0`; nama misi tepat 8 char tanpa NUL adalah quirk asli, jangan "difix" tanpa bukti disasm |
| `Script4Free.cpp:895` | intro line +0x34 | Field 8 byte di record 0x44, diikuti `Field<int64>(line,0x3C)=-1` |
| `Script4Free.cpp:1427` | `path[32]+11` lalu `strcpy(path+strlen(path),".txd")` | Laten bentuk lain: label 8 char tanpa NUL membuat `strlen` membaca melewati 8 byte ke sisa `path` tak terinisialisasi — perilaku asli persis; mengubahnya mengubah path TXD yang dicari |
| `Script4Free.cpp:1572` | `ScriptName[8]` | Sesudah lowercase in-place 8 char; perbandingan odd-jobs fixed-width |
| `Script6Free.cpp:424` | intro line +0x34 | Sama pola 895 |
| `Script10Free.cpp:1942` | variabel script (ptr) dari `name[16]` | `name` sendiri hasil `strncpy(name, ext_shopLoaded, 8)` di :1940 (tidak ter-warning); salinan 8-ke-8 fixed-width |
| `Script13Free.cpp:1723` | slot mission label (stride 0x10) | Field 8 byte dalam slot 16 byte |
| `Script13Free.cpp:1945` | intro line +0x34 | Sama pola 895 |
| `Script13Free.cpp:1971` | intro line +0x34 | Sama pola 895 |
| `FileLoader.cpp:1822` | `modelInfo->m_gameName[8]` | Nama game fixed-width dari file data |
| `FileLoader.cpp:2267` | `attr+0x20` (8 byte) | Field attr fixed-width |

### 2b. Sisanya (6 lokasi, 10 baris)

| Lokasi | Baris | Vonis |
|---|---:|---|
| `HandlingDataMgr.cpp:96` `strncpy(szKeyword[20], ptrArray, len)` | 5 (inlining 4 call site + definisi) | Quirk TERAMATI berkomentar di :81-87 (tanpa cek batas/NUL). Pemanggil in-tree `VehicleNames[210][14]` ⇒ `len ≤ 13 < 20` untuk data well-formed; overflow hanya entri tak ber-NUL dalam 14 byte. Laten asli |
| `GenericGameStorage.cpp:286,478` `strncpy(ms_SaveFileNameJustSaved[260], ms_ValidSaveName, 259)` | 2 | Kosmetik terbukti aman (byte [259] tak pernah ditulis penulis mana pun + statis nol-init ⇒ NUL terjamin), tapi satu-satunya "fix" adalah pragma/`memcpy` yang mengubah padding — biarkan terlihat |
| `InitOverlay.cpp:127` `strncpy(version_name[64], text+15, 0x40)` | 1 | Bacaan bounded (≤ text+78 dari `text[128]`), `version_name` bisa tanpa NUL, tak ada pembaca in-tree. Laten asli |
| `L39AndFileThread.cpp:644` `strncpy(spawn->name[0x20], handle->name, 0x1f)` | 1 | Byte [31] blok `malloc` tak terinisialisasi; `spawn->name` tak dibaca di tree (`NVThreadSpawnProc` eksternal). Laten asli |
| `L46WarMedia.cpp:86` `strncpy(buf, src, len)` + `buf[len]='\0'` | 1 | Kosmetik terbukti (NUL eksplisit baris berikutnya); `len=strlen(src)` jadi trunkasi mustahil. Biarkan |

## 3. Tidak diubah: `-Wstrict-aliasing` 19 baris / 14 lokasi

Alasan umum: UB formal pola asli (layout identik `float[3]`
CVector↔RwV3d/RawVec, atau baca bitfield struct sebagai `uint64`),
tanpa bukti miscompile host. Value-read secara teori bisa
`memcpy`, tapi itu bukan kosmetik nol-codegen yang terbukti tanpa
uji byte-identical per file — dan file-file ini (`Entity.cpp`,
`Script*`) sedang disentuh worker batch18 lain, jadi baseline
byte-identical tidak stabil saat ini. Reference-cast tidak bisa
`memcpy` tanpa mengubah signature callee / membuat temporer yang
mengubah alamat yang diteruskan. Prioritas rendah (batch16 §3);
bila integrator mau, kandidat `memcpy` value-read ditandai †.

### 3a. Reference-cast sebagai argumen (7 lokasi) — tidak bisa tanpa ubah signature

| Lokasi | Pola |
|---|---|
| `Entity.cpp:443` | `TransformPoint(reinterpret_cast<RwV3d&>(out), …, reinterpret_cast<const RwV3d&>(point))` — out/point CVector |
| `PlayerPed.cpp:1259` | `GetTransformedBonePosition(reinterpret_cast<RwV3d&>(vec), …)` — callee menulis lewat referensi |
| `PCPlantsMgrFree.cpp:49` | `TransformPoint(out, …, reinterpret_cast<const RwV3d&>(colModel.m_sphereBound.m_vecCentre))` — komentar TERAMATI: pointer asli CColModel+0x18 diteruskan in-place |
| `TaskSimpleSwim.cpp:570` | `ExtTestForClimb(ped, reinterpret_cast<CVector&>(m_vecEdge), …)` — `m_vecEdge` RawVec di +0x50, ctor tak menulisnya (quirk) |
| `TaskSimpleSwim.cpp:1042` | idem 570 |
| `VehicleModelInfo.cpp:773` † | `pos = *reinterpret_cast<CVector*>(&frame->modelling.pos)` value-read (×2 baris inlining) |
| `VehicleModelInfo.cpp:786` † | `upgrade.posn = *reinterpret_cast<CVector*>(&frame->modelling.pos)` value-read (×2) |

### 3b. Value-read CVector dari RwV3d (4 lokasi) †

| Lokasi | Pola |
|---|---|
| `VehicleModelInfo.cpp:1448` | `posn = *reinterpret_cast<CVector*>(&matrix->pos)` (×2) |
| `VehicleModelInfo.cpp:1451` | `posn = *reinterpret_cast<CVector*>(&frame->modelling.pos)` (×2) |
| `VehicleModelInfo.cpp:1461` | `posn = *reinterpret_cast<CVector*>(&frame->modelling.pos)` (×2) |
| `Bike.cpp:2450` | `return *reinterpret_cast<CVector*>(&bone->pos)` |

### 3c. Baca/tulis bitfield `m_nFlags` sebagai `uint64` (3 lokasi)

| Lokasi | Pola | Catatan |
|---|---|---|
| `Entity.cpp:1643` | `uint64& flags = *reinterpret_cast<uint64*>(&m_nFlags); flags &= ~0x102; flags \|= 0x10100;` | Tulis lewat referensi — `memcpy` butuh read-modify-write temporer + tulis balik, mengubah bentuk akses dari mask TERAMATI |
| `Entity.cpp:2040` † | `const uint64 flags = *reinterpret_cast<uint64*>(&m_nFlags);` | Value-read |
| `AttractorScanner.cpp:348` † | `const uint64 entityFlags = *reinterpret_cast<uint64*>(&entity->m_nFlags);` | Value-read |

## Sisa & rekomendasi integrator

- Sesudah penerapan ini: unused-variable **0**; stringop 21 dan
  strict-aliasing 19 tetap, terpetakan penuh per lokasi di atas.
- Kandidat lanjutan hanya † value-read (7 lokasi: VehicleModelInfo
  ×5, Bike, Entity:2040, AttractorScanner) via `memcpy` **bila**
  dibuktikan byte-identical per file pada tree yang tenang —
  bukan dikerjakan sekarang karena baseline bergerak (worker
  paralel) dan manfaatnya kosmetik/UB-formal saja.
- File diubah worker ini (6): `Ped.cpp`, `Automobile.cpp`,
  `Bike.cpp`, `L32Alc.cpp`, `L35AlHelpers.cpp`, `L10Jpeg.cpp`
  — total +12 baris dummy `(void)`, 2 baris one-liner L32
  diperpanjang. Tidak ada file lain disentuh; perubahan lain di
  tree adalah worker batch18 paralel.
