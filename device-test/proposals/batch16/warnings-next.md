# Audit warning host berikutnya — HEAD `30e4cf4`

Tanggal: 2026-12-19 ±04:35–04:45 WIB. Host saja, ADB mati, tidak ada
`source/` diubah, tidak ada commit/push, verified tidak naik.
Integrator yang memutuskan aksi. Lanjutan triase batch10
(`warnings-triage.md`, `wall-host.md`) + batch14 `unused-function.md`
(kelas itu kini **0**, terkonfirmasi sapuan ini) + batch14/15
extern-init (kini **0**) dan format-overflow GGS (sisa 3, di bawah).

## Kesimpulan utama (TERAMATI)

Sapuan penuh target `gtarev` dengan `-Wall -Wextra` di `-O3`
menghasilkan **187 baris warning / 125 lokasi unik / 18 kelas**,
0 error. Kelas terbesar berikutnya adalah **`-Warray-bounds`:
84 baris (45%) / 34 lokasi unik** — kelas yang tidak terlihat di
triase batch10 karena sapuan `-Wall -Wextra`-nya `-O1 -fsyntax-only`
(kelas ini butuh codegen/inlining `-O3`) dan sapuan `-O3`-nya tanpa
`-Wall`. Isinya bukan 84 bug: 48 baris adalah idiom overlay
offset-field di atas tipe stub berukuran 1 (`CCamera [1]` 31,
`cHandlingDataMgr [1]` 7, `Fx_c [1]` 4, `char [1]` 2,
`CInterestingEvents [1]` 1, L38 3), dan 36 baris adalah satu quirk
OOB-read asli yang terdokumentasi (`EmuLighting`, di bawah).

Fakta berguna kedua: build host saat ini (`-Wall
-Wno-invalid-offsetof`) sudah memancarkan 182 dari 187 baris ini.
`-Wextra` hanya menambah **5 baris / 5 lokasi** (`-Wunused-parameter`
2, `-Wcast-function-type` 2, `-Wshift-negative-value` 1; diverifikasi
dengan kompilasi `-Wall`-saja atas 5 file-nya, semua 0 warning).
Menambah `-Wextra` ke build host karena itu murah dan aman.

Tidak ada kandidat bug aktif baru yang belum terdokumentasi.
Kandidat laten nyata semuanya quirk setia-asli yang sudah
berkomentar TERAMATI di kode: OOB-read `EmuLighting` float[1],
`szKeyword[20]` HandlingDataMgr, `version_name` tanpa NUL,
`spawn->name[31]` tak terinisialisasi, format-overflow sisa.
Yang benar-benar bisa dibersihkan tanpa menyentuh semantik hanya
kelas kosmetik kecil (unused-parameter, ignored-qualifiers,
operator-new null-check, sebagian strict-aliasing value-read).

## Metode (TERAMATI)

```sh
# 1.322 TU = daftar objek build-host/CMakeFiles/gtarev.dir (target gtarev)
# flag = flags.make build-host + -Wextra; objek/log ke /tmp, tree utuh
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall -Wextra \
    -Wno-invalid-offsetof -c <file.cpp>   # -P4, 5m14s, 1322/1322 exit 0
# 187 baris 'warning:', 0 'error:'; c++ (Ubuntu 13.3.0) 13.3.0
```

Catatan: `tests/` tidak disapu (di luar cakupan; batch10 mencatat
warning test terpisah). Duplikasi baris terutama dari inlining
satu lokasi ke banyak call site (EmuLighting ×6, HandlingDataMgr
×5, VehicleModelInfo strict-aliasing ×2/lokasi), bukan header
per-TU seperti kelas lama. Lokasi unik dinormalisasi path-nya.

## Angka per kelas (TERAMATI)

| Kelas | Baris | Lokasi unik | Vonis |
|---|---:|---:|---|
| `-Warray-bounds` | 84 | 34 | 48 overlay stub kosmetik + 36 quirk OOB asli |
| `-Wstringop-truncation` | 21 | 17 | Fixed-width setia-asli; 2 laten tanpa NUL |
| `-Wstrict-aliasing` | 19 | 14 | UB formal pola asli; sebagian bisa memcpy |
| `used but never defined` (tanpa flag) | 15 | 15 | Rope.cpp saja; asm-label, kosmetik |
| `-Wunused-variable` | 12 | 12 | 4 game setia-asli + 7 `ret` OpenAL + 1 jpeg |
| `-Wformat-overflow=` | 5 | 4 | Sudah ditriase batch14; sisa aman input valid |
| `-Wunused-result` | 5 | 5 | `fread` quirk TERAMATI, jangan diubah |
| `-Wclass-memaccess` | 4 | 4 | Memcpy/memset objek non-trivial intensional |
| `-Wignored-qualifiers` | 4 | 4 | Kosmetik murni |
| `operator new` null-check (tanpa flag) | 3 | 3 | Cek mati kosmetik |
| `-Wunused-but-set-variable` | 3 | 2 | `dummy1/2` Automobile + `ret` OpenAL |
| `-Wunused-parameter` | 2 | 2 | Kosmetik, fix nol-codegen |
| `-Wcast-function-type` | 2 | 2 | Cast callback pola asli |
| `-Wformat-truncation=` | 2 | 2 | Trunkasi mungkin, bukan overflow |
| `-Wmaybe-uninitialized` | 2 | 1 | libpng; `png_error` tanpa `[[noreturn]]` |
| `-Wnonnull` | 2 | 2 | Quirk folded-null terdokumentasi |
| `-Wshift-negative-value` | 1 | 1 | Kode jpeg asli |
| `-Wstringop-overread` | 1 | 1 | Quirk `strcpy` AudioZones terdokumentasi |
| **Total** | **187** | **125** | |

Nol di sapuan ini (TERAMATI): `-Wunused-function`,
extern-init, `-Wsign-compare`, `-Wmissing-field-initializers`,
`-Wattribute-alias=`, `-Wstringop-overflow=`, `-Wfree-nonheap-object`
(di `gtarev`; batch10 menemukannya di test). Kelas batch10 yang
sudah tuntas tidak muncul lagi.

## Bukti per kelompok

### 1. `-Warray-bounds` 84/34 — terbesar, dua subkelas beda sifat

**(1a) Overlay offset-field di atas stub ukuran-1: 48 baris.**
Pola: TU lokal mendeklarasikan stub (`class CCamera { bool
IsExtraEntityToIgnore(...); };` di `Collision.h:393-396`, ukuran 1)
lalu mengakses field asli via `At<T>(&TheCamera, 0x9A0)`
(`Collision.cpp:212`, komentar "Camera position at TheCamera+0x9A0
TERAMATI"). GCC melihat objek `CCamera [1]` dan subscript
`0x9A0/sizeof(CVector)=205`. Objek aslinya `CCamera` kanonis
`VALIDATE_SIZE(CCamera, 0xDB0)` (`Camera.h:879`), didefinisikan di
`Camera.cpp:24`; semua offset yang ter-warning (0x2B8, 0x2C0, 0x35,
0x5F·0x228+0x186, 0x9A0, 0xB80) di dalam 0xDB0. Sama untuk
`mod_HandlingManager + 0x14 + handlingId*sizeof(tHandlingData)`
(Automobile ×5, Bike, Boat; komentar TERAMATI), `At<FxSystem_c*>
(&g_fx, 0x10)` (Automobile ×4), `&ext_AttackVtable + 0x10`
(PedGroup ×2, vtable dinyatakan `char`), `At<uint8>
(&g_InterestingEvents, 0x14C)` (Heli). Bukan bug; ini harga idiom
stub-per-TU yang dipakai di seluruh repo (340 salinan template
`At` di `source/**/*.cpp`).

Satu pengecualian bentuk: `L38AlEffects2.cpp:837` ×3 —
`malloc(0x58)` modulator (TERAMATI 0x2edfa8) ditulis lewat tipe
`L38EffectState` berukuran 0x90 (ukuran echo, `static_assert` di
header). Field yang benar-benar ditulis (`destroy/deviceUpdate/
update/process` + `mod.index/step/lp` di +0x24..0x58) semua di
dalam 0x58; tidak ada `memset(sizeof(L38EffectState))` di file itu
(grep TERAMATI). Kosmetik, tapi rapuh: menulis field `echo.*` ke
state modulator akan jadi overflow heap nyata tanpa warning baru.

**(1b) Quirk OOB-read asli: 36 baris / 6 lokasi, semua
`EmuLighting.cpp:47-53` (`SetVec4`).** `emu_glLightf`/
`emu_glMaterialf` meneruskan `&param` (satu `float`) ke versi
`fv`, yang membaca `params[1..3]` — komentar eksplisit di
`EmuLighting.cpp:305-307`: "emu_glMaterialfv reads past the single
float, as in the original". Inlining ×6 call site menghasilkan 36
baris. Ini OOB-read nyata (stack tetangga), setia-asli, dan akan
gagal di host ASan bila jalur `*f` diuji. Bukan untuk "difix"
diam-diam: mem-padding `param` jadi `float[4]` mengubah nilai yang
dibaca (garbage asli → nilai pilihan kita). Keputusan integrator:
biarkan + dokumentasikan (sudah), atau pad dengan nilai tak
terinisialisasi yang sama-sama UB. Rekomendasi: biarkan.

Cara membungkam (1a) yang teruji di salinan `/tmp` (bukan source):
mengubah `At` di `Collision.cpp` dari `static_cast<char*>(base) +
offset` ke `reinterpret_cast<uintptr_t>(base) + offset`
(meniru `Streaming.cpp:60-62`/`Renderer.cpp:36-38` yang memang
tidak ter-warning) menghilangkan warning-nya, exit 0. Tetapi
codegen **tidak** byte-identik (objdump beda addressing mode di
beberapa fungsi, ukuran .o +56 byte) — semantik sama, bukti
byte-identik tidak ada. Jadi ini silencing kosmetik per-file yang
butuh ctest subset, bukan sapuan blanket ke 340 salinan `At`.
Alternatif jujur: `-Wno-array-bounds` khusus host membuang juga
deteksi OOB masa depan (termasuk kelas 1b) — tidak direkomendasikan.
Pragma per-fungsi sama masalahnya dalam skala kecil.

### 2. `-Wstringop-truncation` 21/17 — fixed-width, 2 laten

- **9× `strncpy(dst, label, 8)`** Script*Free (label[16] dari
  `ReadTextLabelFromScript(label, 8)`): tujuan field 8 byte
  (`CStats::LastMissionPassedName[8]`, `Stats.h:103`) atau
  `m_gameName`/attr+0x20 (FileLoader ×2). Tanpa NUL bila tepat 8
  char — format fixed-width asli; pembaca in-tree memakai panjang
  tetap (`SaveToWorkBuffer(...,8)`) kecuali
  `SimpleVariablesSaveStructure.cpp:102-103` yang meneruskannya
  sebagai C-string bila `[0] != 0` — laten bila nama misi tepat
  8 char tanpa NUL. Setia-asli; jangan ubah tanpa bukti disasm.
- **HandlingDataMgr.cpp:96 ×5 baris** (1 lokasi, 4 call site +
  definisi): `strncpy(szKeyword[20], ptrArray, len)` tanpa cek
  batas/NUL, komentar quirk TERAMATI di `:81-87`. Semua pemanggil
  in-tree memakai `VehicleNames[210][14]` (`:294,325,362,452`),
  jadi `len ≤ 13 < 20` untuk data well-formed. Overflow hanya bila
  entri tak ber-NUL dalam 14 byte. Laten, terdokumentasi.
- **GGS ×2** (`GenericGameStorage.cpp:286,478`):
  `strncpy(ms_SaveFileNameJustSaved[260], ms_ValidSaveName, 259)`.
  Byte [259] tidak pernah ditulis penulis mana pun (grep: hanya
  dua strncpy ini) dan statis nol-init ⇒ NUL terjamin. Kosmetik
  terbukti.
- **`InitOverlay.cpp:127`**: `strncpy(version_name[64], text+15,
  0x40)` dari `text[128]` yang mungkin tanpa NUL. Bacaan bounded
  (≤ text+78), tapi `version_name` bisa tanpa NUL; tidak ada
  pembaca in-tree (grep). Laten asli, tak teramati dampaknya.
- **`L39AndFileThread.cpp:644`**: `strncpy(spawn->name[0x20],
  handle->name, 0x1f)` ke blok `malloc` — byte [31] tak
  terinisialisasi; `spawn->name` tidak dibaca di tree
  (`NVThreadSpawnProc` eksternal). Laten.
- **`L46WarMedia.cpp:86`**: `strncpy(buf, src, len)` diikuti
  `buf[len]='\0'` eksplisit. Kosmetik terbukti.

### 3. `-Wstrict-aliasing` 19/14 — UB formal, risiko optimizer rendah

Dua pola: (a) `CVector`↔`RwV3d` layout identik `float[3]`
(Entity:443, VehicleModelInfo ×5 lokasi, PlayerPed, PCPlantsMgr,
TaskSimpleSwim ×2, Bike) — kebanyakan value-read
`posn = *reinterpret_cast<CVector*>(&frame->modelling.pos)`;
(b) `uint64& flags = *reinterpret_cast<uint64*>(&m_nFlags)`
(Entity:1643,2040; AttractorScanner:348) di atas struct bitfield.
Tidak ada bukti miscompile di host; ini pola asli yang sama di
seluruh repo. Value-read (a) dan flags-read bisa diganti
`memcpy`/`bit_cast`-style dengan semantik identik dan tanpa
warning — aman host-side, tapi menyentuh banyak file demi kosmetik;
reference-cast (`reinterpret_cast<RwV3d&>(out)` sebagai argumen)
tidak bisa tanpa mengubah signature callee. Prioritas rendah.

### 4. `used but never defined` 15/15 — sisa Rope saja

Batch10: 67 (Automobile 43 + Rope 15 + AEVehicleAudioEntity 9).
Kini hanya `Rope.cpp:61-107` 15 deklarasi anonymous-namespace
ber-asm-label (`_ZN7CCamera15IsSphereVisible...` dll), sudah
diapit `#pragma GCC diagnostic ignored "-Wunused-function"`
(batch15) yang tidak membungkam warning tanpa-flag ini. Semua
punya call site dan label match simbol asli; link host hijau.
Kosmetik. Membungkamnya butuh memindah tipe lokal
(`RwRenderState`/`RxObjSpace3DVertex`) ke namespace scope —
komentar di `Rope.cpp:52-57` menjelaskan kenapa tidak dilakukan.
Biarkan; daftar ini bukan antrean reverse (definisinya fungsi
asli/TU lain, bukan helper belum direverse).

### 5. Kelas kecil — mayoritas sudah divonis batch10, tidak berubah

- `-Wunused-variable` 12: 4 game (`Ped.cpp:1518 colMaxX`,
  `Automobile.cpp:2140 newNode`, `:2686 hitGround`,
  `Bike.cpp:1852 a`) setia-asli per batch10; 7 `ret` OpenAL
  (`L32Alc` ×4, `L35AlHelpers` ×3) + `L10Jpeg compptr` kosmetik
  library. Menghapus yang game mengaburkan korespondensi disasm.
- `-Wformat-overflow=` 5/4: `AERadioTrackManager.cpp:414` ×2 baris
  + GGS `:379,383,387` — persis sisa vonis batch14
  `format-overflow.md` (aman input valid; `MakeValidSaveName`
  sudah snprintf batch14/15). Tidak ada yang baru.
- `-Wunused-result` 5: `fread` diabaikan, quirk TERAMATI
  (`L39AndFileThread` ×4, `L30NvMisc` ×1). Jangan diubah.
- `-Wclass-memaccess` 4: `ImplArrays` memcpy whole-object
  (komentar quirk leak), `MiscFree5` memset raw storage tanpa
  ctor (komentar eksplisit), `NativePipe` memset builder.
  Intensional semua.
- `-Wignored-qualifiers` 4 (`const int32 GetCurrentSelection()`,
  `const uint32 GetPipelineID(...)` + deklarasi/definisi):
  kosmetik murni; menghapus `const` return tidak mengubah ABI/
  codegen. Tapi `GetPipelineID` return type dari DWARF — komentar
  di header; mengubahnya mengaburkan bukti DWARF demi kosmetik.
- `operator new` null-check 3 (`EntryInfoNode:72`, `Ped:1296`,
  `PedIntelligence:1446`): cek `== nullptr` mati sesudah `new`.
  Kosmetik; pola asli.
- `-Wunused-but-set-variable` 3: `dummy1/dummy2`
  (`Automobile:4438`) + `ret` OpenAL. Setia-asli/kosmetik.
- `-Wunused-parameter` 2 (**baru dari -Wextra**):
  `CarCtrl.cpp:3309 OldNode`, `L36AlConfigListener.cpp:544 param`
  (pasangannya `value` sudah dikomentari `/*value*/`). Fix
  nol-codegen: komentari nama parameter. Satu-satunya fix
  benar-benar gratis di seluruh daftar.
- `-Wcast-function-type` 2 (**baru**): `RpUvAnim:123` callback
  RenderWare, `L37AlBackends:299` thread proc. Pola asli.
- `-Wformat-truncation=` 2: `TextureDatabase:487-488` snprintf
  256 byte. Trunkasi, bukan overflow (batch10).
- `-Wmaybe-uninitialized` 2/1: `L12Png.cpp:1097 red/green` —
  `MuldivInlined` gagal ⇒ `png_error(...)` lalu lanjut memakai
  `red`. Deklarasi `png_error` (`L12Png.h:487`) tanpa
  `[[noreturn]]`; libpng asli longjmp dari png_error, jadi jalur
  uninit tidak tercapai bila definisi setia. Menambah
  `[[noreturn]]` ke deklarasi membungkam dan jujur terhadap
  semantik asli, **dengan syarat** tidak ada stub test yang
  membuat png_error return (perlu cek integrator; definisi
  png_error tidak ada di `source/library/libpng/*.cpp` sebagai
  definisi biasa — asm-label/eksternal). Kandidat fix kecil
  bersyarat, bukan kosmetik buta.
- `-Wnonnull` 2, `-Wshift-negative-value` 1 (jpeg asli),
  `-Wstringop-overread` 1 (AudioZones): quirk terdokumentasi
  batch10, tidak berubah.

## Rekomendasi aksi konkret (urutan prioritas, host-side aman)

1. **Tambah `-Wextra` ke build host** di blok yang sama dengan
   `-Wall` (`CMakeLists.txt:1353-1354`, cabang non-Android saja):
   hanya +5 baris warning, semuanya kosmetik/setia-asli di atas,
   dan menangkap regresi `unused-parameter`/`cast-function-type`/
   `missing-field-initializers` berikutnya. Tanpa `-Werror`.
   Verifikasi: configure + build `gtarev` + ctest penuh.
2. **Fix gratis 2× unused-parameter** (komentari nama `OldNode`,
   `param`) sekalian dengan (1) agar tambahan -Wextra bersih
   dari kelas yang memang bisa bersih. Nol codegen.
3. **Jangan** `-Wno-array-bounds` global dan jangan sapu blanket
   `At`→uintptr_t. Bila noise 48 baris overlay mengganggu,
   konversi per-file yang ter-warning saja (Collision, Entity,
   Automobile, Vehicle, Bike, Boat, Heli, PedGroup — 8 file),
   masing-masing dengan compile-check + ctest subset file itu,
   dan catat sebagai silencing kosmetik (codegen berubah bentuk,
   semantik sama; bukti /tmp di §1a). Kelas 1b EmuLighting (36
   baris) akan tetap muncul — itu benar, dia OOB nyata.
4. **`[[noreturn]]` png_error** sesudah integrator memastikan
   tidak ada stub test yang return dari png_error; membungkam
   satu-satunya maybe-uninitialized. Bila ragu, biarkan.
5. **Biarkan sisanya.** Stringop-truncation, strict-aliasing,
   Rope never-defined, unused-variable game, format-overflow
   sisa, unused-result, class-memaccess: semua setia-asli/
   terdokumentasi; "memperbaiki" mengubah semantik atau
   mengaburkan bukti disasm/DWARF. Daftar laten (EmuLighting
   OOB-read, szKeyword, version_name, spawn name, L38 modulator)
   dicatat di sini sebagai antrean kesadaran, bukan antrean fix —
   hanya relevan bila host ASan/UBSan run direncanakan, dan saat
   itu kelimanya adalah suppression/known-quirk pertama yang
   akan muncul.

Sesudah (1)+(2): warning host gtarev 187 baris, dengan 84
array-bounds sebagai kelas dominan yang sudah terpetakan penuh
(48 kosmetik overlay + 36 quirk asli) — tidak ada kelas tak
tertriase tersisa di `-Wall -Wextra -O3`.
