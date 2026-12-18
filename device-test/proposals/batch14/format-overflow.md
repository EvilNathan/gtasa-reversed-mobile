# Format-overflow terkait CGenericGameStorage — HEAD `16b9313`

Tanggal: 2026-12-19 ±04:16 WIB. Kerja HOST saja: tidak ada source
yang diedit, tidak ada commit/ADB/perangkat, verified tidak berubah.
Menindaklanjuti vonis awal `batch12/warn-small.md` §2b dengan audit
penuh pemakai save/load yang disebut tugas (Streaming, Stats,
PathFind, GangWars, Shopping, GameLogic, PlayerInfo, Zones) dan
ambang overflow eksak per lokasi.

## Metode (TERAMATI)

Sembilan TU dikompilasi ulang, flag persis
`build-host/CMakeFiles/gtarev.dir/flags.make`:

```sh
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall -Wno-invalid-offsetof \
    -c source/game/Core/<TU>.cpp -o /tmp/fo14/<TU>.o
# GenericGameStorage Streaming Stats PathFind GangWars Shopping
# GameLogic PlayerInfo Zones — semua exit 0, c++ 13.3.0
```

Hasil: **5 baris `-Wformat-overflow=`, semuanya di
`GenericGameStorage.cpp`** (`:379, :383, :387, :729, :732`).
Delapan TU pemakai bersih dari kelas ini — termasuk `sprintf` mereka
ke `gString`/`gString2` (Streaming/Stats/PathFind), yang tidak
ter-warning karena deklarasinya `extern char gString[]` tanpa ukuran
di TU itu; diamnya compiler di sana **bukan** bukti aman, hanya di
luar kelas warning ini.

## Vonis ringkas

| Lokasi | Tujuan | Vonis |
|---|---|---|
| `GenericGameStorage.cpp:379` marketing `"%s%i%s"` | `ms_LoadFileNameWithPath[260]` | **False positive** untuk semua jalur in-tree |
| `:383` cloud `"%s%i_%s%s"` (+`GetRockstarID()`) | idem | Laten nyata, hanya ID sangat panjang |
| `:387` default `"%s%i%s"` | idem | Laten nyata, hanya prefix path panjang |
| `:729` cloud `"%s%i_%s"` | `tmp[260]` stack | Laten nyata, hanya ID/prefix sangat panjang |
| `:732` default `"%s%i"` | `tmp[260]` stack | Laten nyata, hanya prefix path panjang |

Tidak ada overflow pada input valid (slot 0–9, prefix bawaan
`"GTASAsf"`/`"GTASAmf"` 7 char, Rockstar ID wajar): hasil terpanjang
±10–30 char dari 260. Tetapi empat dari lima **bukan** false positive
murni: string sumbernya tidak ter-bound oleh kode, jadi overflow
nyata tercapai pada input ekstrem — persis perilaku asli (sprintf
tanpa batas di binary terkunci; fungsi-fungsinya ledger `verified`:
`OpenFileForReading` 0x574EFC, `MakeValidSaveName` 0x575A20).

## Ambang eksak per lokasi

Tujuan 260 byte ⇒ string hasil harus ≤259 char. Slot sah satu digit
(0–8, plus slot resume 9 ⇒ `slot+1` dua digit "10"); `%i` sendiri
bukan masalah.

- **:379 marketing** — overflow iff
  `strlen(MarketingPCSaveFileName) + digit + 2 > 259`, yaitu prefix
  ≥257. Prefix itu **tidak pernah ditulis** di tree: init
  `"GTASAmf"` (`PcSave.cpp:87`) dan quirk `SetSaveDirectory`
  (0x5D42D8, TERAMATI) menulis kedua sprintf-nya ke
  `DefaultPCSaveFileName`, marketing tidak disentuh. Tanpa penulis
  lain, prefix tetap 7 char ⇒ hasil ≤11 char. **False positive**
  selama invarian itu pegang; compiler tidak bisa membuktikannya
  karena array-nya `extern [260]` di TU ini.
- **:387 / :732 default** — prefix `DefaultPCSaveFileName` **bisa**
  panjang: `SetSaveDirectory(dir)` (`PcSave.cpp:92-95`) menulis
  `"<dir>\GTASAsf"` ke buffer 260 yang sama, jadi prefix =
  `strlen(dir)+8`. :387 overflow iff prefix ≥257 (slot satu digit),
  yaitu `strlen(dir) ≥ 249` — padahal `SetSaveDirectory` sendiri
  baru overflow pada `strlen(dir) ≥ 252`, jadi ada jendela dir
  249–251 char yang lolos di sana lalu meluap di sini. :732
  overflow iff prefix+digit >259, yaitu `strlen(dir) ≥ 251`.
  Tidak ada pemanggil `SetSaveDirectory` di tree (pemanggil asli
  platform layer, panjang dir BELUM TERBUKTI); path dokumen Android
  wajar jauh di bawah 249. Laten nyata, tidak tercapai input valid.
- **:383 / :729 cloud** — `GetRockstarID()` import libSCAnd.so
  (UND di libGTASA), panjang return tidak ter-bound di mana pun di
  tree; proposal `saveloadetc/01` mencatat return-nya di test app
  belum terbukti. Dengan prefix bawaan 7 char: :383 overflow iff
  ID >248 char, :729 iff ID >250 char (slot 6/7, satu digit;
  `IsCloudSlot` = `(slot|1)==7`, TERAMATI SaveScreen/MobileMenuFree).
  ID akun wajar jauh lebih pendek. Laten nyata secara kontrak,
  tidak tercapai praktis.
- **Cap sesudah sprintf di `MakeValidSaveName` tidak menyelamatkan**:
  `if (strlen(tmp) >= 0x101) tmp[0x101] = '\0'` lalu append `".b"`
  (257+2+NUL = 260 persis) menunjukkan maksud asli membatasi nama
  di 259, tetapi sprintf-nya sudah meluap sebelum cap itu jalan
  bila hasil ≥260. Di bawah ambang itu logika cap aman persis.

Catatan: `ms_LoadFileNameWithPath` yang ditulis :379/:383/:387
**tidak dipakai membuka file** — yang dibuka `ms_LoadFileName`
(hasil `strcpy` dari parameter `name`, :377). Jadi overflow di
sana murni korupsi memori tetangga, bukan nama file salah; dan
trunkasi buffer itu tidak mengubah file yang dibuka.

## Buffer save/load pemakai — bukan sumber warning, diaudit sekalian

Semua pemakai menulis/membaca lewat `_SaveDataToWorkBuffer` /
`_LoadDataFromWorkBuffer` (0x575490/0x575588, ledger `verified`,
case `saveload/workbuffer_fence`). Ukuran per panggilan vs kapasitas
tujuan (TERAMATI dari header/definisi):

| Pemakai | Save/Load | Ukuran vs kapasitas | Vonis |
|---|---|---|---|
| Streaming 0x579470/0x5794D8 `verified` | 26316×1 byte | `kTotalModels=26316`, dest 1 byte | Aman persis |
| Stats 0x580720/0x580890 `verified` | 0x148/0x37C/0x80/8/0x38/0x190 + 128×1 | 82×4/223×4/32×4/8/14×4/100×4, `StatMessage[128].processed` 1 byte | Aman persis |
| PathFind 0x57F1F8/0x57F2A0 `reversed` | count + N×0x1C | `NodeSwitches[64]`; N dari file (int32) tanpa validasi | **Overflow dest bila N>64** (save: baca OOB); N<0 loop kosong. Proposal `saveloadetc/10` sudah memperingatkan persis ini |
| GangWars 0x580FB4/0x581298 `verified` | size word + 0x60 | `GangWarsSaveBlock` VALIDATE 0x60; Load mengabaikan size word, baca tetap 0x60 | Aman; size korup hanya desync stream |
| Shopping 0x580E54/0x580F28 `verified` | N×8 + M byte | `ms_priceModifiers[20]`, `ms_bHasBought[560]`; N int32, M uint32→int32 dari file, tanpa validasi | **Overflow dest bila N>20 / M>560**; M≥2³¹ ter-cast negatif ⇒ load no-op (count tetap raksasa) |
| GameLogic 0x57EFFC/0x57F130 `verified` | N×(12+4) | `AfterDeathStartPoints[16]` + orientations[16]; N int32 dari file | **Overflow dest bila N>16**; N<0 loop kosong |
| PlayerInfo 0x580504 `reversed`/0x580650 `verified` | size word + 0x28 | `PlayerInfoSave` static_assert 0x28; Load mengabaikan size | Aman persis |
| Zones 0x57C930/0x57CB58 `verified` | N×0x20 + N×0x11 + N×0x20 + 100 | array 380/380/39, total uint16 dari file tanpa validasi; `ZonesVisited[10][10]`=100 | **Overflow dest bila total >380/380/39** |

Pola count-dari-file tanpa validasi (PathFind/Shopping/GameLogic/
Zones) adalah **perilaku asli**, bukan bug transkripsi: kode
reversed-nya ledger `verified`/`reversed` dari disassembly, dan
`GenericLoad` tidak memverifikasi checksum sebelum menjalankan
block (checksum hanya dicek `CheckDataNotCorrupt`). Save korup
dengan count besar memang meluap di game asli juga. Memperbaikinya
(clamp count) mengubah semantik dan akan men-desync stream block
berikutnya kecuali byte sisanya di-skip — **jangan** di-patch
sebagai "fix warning"; kalau hardening diinginkan itu keputusan
penyimpangan tersendiri di luar cakupan ini.

### Work buffer inti

- Alokasi 65001, flush 65000, checksum append di ≥64997 menulis
  uint32 di pos ≤64996 ⇒ ≤65000, aman oleh 1 byte (quirk TERAMATI,
  lihat header komentar `GenericGameStorage.cpp:10-35`).
- Panggilan tunggal `size > 65000`: `_SaveDataToWorkBuffer` sesudah
  chunk+flush me-`memcpy` sisa tanpa cek ulang ⇒ overflow alokasi;
  `_LoadDataFromWorkBuffer` serupa overflow baca. Tidak ada pemakai
  di atas yang mendekati itu pada input valid (terbesar Stats
  0x37C=892 byte); satu-satunya jalur mencapainya Shopping M>65000,
  yang sudah overflow dest di M>560 lebih dulu.
- INFERENSI dari kode reversed (BELUM TERBUKTI lawan binary, case
  verified tidak menjangkau jalur ini): load yang menyeberangi
  chunk terakhir parsial (`ms_WorkBufferSize < 65000`, file
  terpotong) menghitung `chunk = 65000 - pos` > sisa buffer,
  rekursi dengan chunk yang sama ⇒ rekursi tak berujung. Hanya
  file korup/terpotong; jangan "diperbaiki" tanpa bukti disassembly
  bahwa aslinya beda.

## Yang sama kelasnya tapi tidak ter-warning

- `GenericGameStorage.cpp:377` `strcpy(ms_LoadFileName, name)` —
  `name` dari `GenerateGameFilename` ke buffer pemanggil 260/268;
  nama ≥260 meluap di sini juga. Compiler diam (ukuran sumber tak
  diketahui).
- `PcSave.cpp:93-94` `SetSaveDirectory` sprintf ke
  `DefaultPCSaveFileName[260]` (overflow dir ≥252, lihat atas) dan
  `GenerateGameFilename`/`DeleteSlot` sprintf ke `name` tak
  berukuran / `filename[268]` — TU PcSave bersih dari
  format-overflow saat dikompilasi ulang (TERAMATI), tetapi risiko
  latennya sama persis dengan :383/:387. Memperbaiki hanya 5 lokasi
  ter-warning menyisakan rantai yang sama di PcSave.
- Aman dan memang tidak ter-warning: `ReportError` (`buf[100]`,
  fmt terpanjang "Loading sync error: " + nama ≤19 = ≤39 char;
  quirk nama kosong untuk block 25/26 dipertahankan) dan
  `GetSavedVersionNumber`/`GetCurrentVersionNumber` (`buf[40]`,
  `"GTASA%d"` versi 0–4).

## Draft patch (opsional, teruji di salinan /tmp)

Dua bagian dengan status berbeda:

1. **`MakeValidSaveName` (:729/:732) — aman diterapkan.** `snprintf`
   + cap `tmp[0x101]` yang sudah ada menghasilkan persis maksud
   logika asli (potong di 257, tambah ".b") untuk **semua** input,
   termasuk yang semula overflow/UB. Semantik input valid identik
   byte-per-byte; quirk cap 0x101 dan penghentian penggantian '?'
   di '\n' tidak disentuh.
2. **`OpenFileForReading` (:379/:383/:387) — hardening penyimpangan.**
   `snprintf` dengan `return false` saat trunkasi. Input valid
   identik; input yang semula overflow (UB, mungkin tetap membuka
   file lewat `ms_LoadFileName`) kini gagal bersih. Alternatif
   "trunkasi lalu lanjut" diuji dan **meninggalkan 5
   `-Wformat-truncation=`** (branch kosong tidak dianggap penanganan
   oleh GCC 13.3), jadi pilihannya return-false atau biarkan
   sprintf asli sebagai quirk dan terima 5 baris noise. Jangan
   pakai precision `%.7s` pada prefix — mematahkan path hasil
   `SetSaveDirectory` (sudah ditolak di batch12).

```diff
--- a/source/game/Core/GenericGameStorage.cpp
+++ b/source/game/Core/GenericGameStorage.cpp
@@
     if (name) {
         std::strcpy(ms_LoadFileName, name);
         if (FrontEndMenuManager[0xC0]) {
-            std::sprintf(ms_LoadFileNameWithPath, "%s%i%s",
-                         MarketingPCSaveFileName,
-                         static_cast<int32>(slot) + 1, ".b");
+            if (std::snprintf(ms_LoadFileNameWithPath,
+                              sizeof(ms_LoadFileNameWithPath), "%s%i%s",
+                              MarketingPCSaveFileName,
+                              static_cast<int32>(slot) + 1, ".b")
+                >= static_cast<int32>(sizeof(ms_LoadFileNameWithPath))) {
+                return false; // path kepanjangan (penyimpangan aman)
+            }
         } else if (IsCloudSlot(static_cast<int32>(slot))) {
-            std::sprintf(ms_LoadFileNameWithPath, "%s%i_%s%s",
-                         DefaultPCSaveFileName,
-                         static_cast<int32>(slot) + 1, GetRockstarID(), ".b");
+            if (std::snprintf(ms_LoadFileNameWithPath,
+                              sizeof(ms_LoadFileNameWithPath), "%s%i_%s%s",
+                              DefaultPCSaveFileName,
+                              static_cast<int32>(slot) + 1, GetRockstarID(),
+                              ".b")
+                >= static_cast<int32>(sizeof(ms_LoadFileNameWithPath)))
+                return false;
         } else {
-            std::sprintf(ms_LoadFileNameWithPath, "%s%i%s",
-                         DefaultPCSaveFileName,
-                         static_cast<int32>(slot) + 1, ".b");
+            if (std::snprintf(ms_LoadFileNameWithPath,
+                              sizeof(ms_LoadFileNameWithPath), "%s%i%s",
+                              DefaultPCSaveFileName,
+                              static_cast<int32>(slot) + 1, ".b")
+                >= static_cast<int32>(sizeof(ms_LoadFileNameWithPath)))
+                return false;
         }
     }
@@
     if (IsCloudSlot(slot)) {
-        std::sprintf(tmp, "%s%i_%s", DefaultPCSaveFileName, slot + 1,
-                     GetRockstarID());
+        if (std::snprintf(tmp, sizeof(tmp), "%s%i_%s",
+                          DefaultPCSaveFileName, slot + 1, GetRockstarID())
+            >= static_cast<int32>(sizeof(tmp))) {
+            tmp[0x101] = '\0'; // cap asli: 257 + ".b" = 259 + NUL
+        }
     } else {
-        std::sprintf(tmp, "%s%i", DefaultPCSaveFileName, slot + 1);
+        if (std::snprintf(tmp, sizeof(tmp), "%s%i", DefaultPCSaveFileName,
+                          slot + 1)
+            >= static_cast<int32>(sizeof(tmp)))
+            tmp[0x101] = '\0';
     }
     if (std::strlen(tmp) >= 0x101)
         tmp[0x101] = '\0';
```

Bukti uji (salinan `/tmp/fo14/GGS-patched2.cpp`, flag sama, exit 0):
`-Wformat-overflow=` 5→0, `-Wformat-truncation=` 0; tersisa 2
`-Wstringop-truncation` `strncpy(...,259)` lama di :286/:489 yang
sudah ada sebelum patch. Draft ini menyempurnakan draft C batch12
untuk `MakeValidSaveName`: di sana trunkasi menghasilkan `".b"`,
di sini cap asli 257+".b" dipertahankan.

## Rekomendasi

- Terapkan bagian `MakeValidSaveName` saja bila ingin mengurangi
  noise tanpa penyimpangan semantik apa pun (2 dari 5 warning).
- Bagian `OpenFileForReading` adalah keputusan integrator:
  hardening dengan penyimpangan tercatat di notes ledger, atau
  biarkan sebagai quirk asli (3 warning tersisa, satu di antaranya
  false positive murni). Bila diambil, pertimbangkan sekalian
  rantai PcSave/`strcpy` di atas agar tidak setengah-setengah.
- Jangan patch count-dari-file pemakai (PathFind/Shopping/
  GameLogic/Zones) atas nama warning ini — itu quirk asli
  terverifikasi, bukan format-overflow.
