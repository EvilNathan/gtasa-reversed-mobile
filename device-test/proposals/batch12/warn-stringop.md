# Triase `-Wstringop-truncation` 21 warning / 17 lokasi — HEAD `330856e`

Tanggal: 2026-12-19 ±04:00 WIB. Menindaklanjuti
`batch10/wall-host.md` (21 baris / 17 lokasi unik, terpusat
`Vehicles/HandlingDataMgr.cpp:96` 5×). Kerja HOST saja: tidak ada
source/file bersama yang diedit, tidak ada commit/push/ADB,
verified tidak berubah. Draft patch di bawah untuk integrator.

## Metode (TERAMATI)

Daftar lokasi lengkap tidak ada di dokumen batch10, jadi
direproduksi dari TU yang memuat `strncpy`/`strncat`/`stpncpy`
(satu-satunya pemicu kelas ini di tree):

```sh
grep -rlnE '\bstrn(cpy|cat)\b|\bstpncpy\b' source --include='*.cpp'
# 50 file
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall -Wno-invalid-offsetof \
    -c <file> -o /tmp/...          # -P4, semua exit 0
grep -h stringop-truncation *.log | wc -l   # = 21, persis wall-host
# lokasi unik = 17, HandlingDataMgr.cpp:96 = 5× (1 definisi +
# 4 inline di LoadHandlingData :294/:325/:362/:452)
```

Disassembly asli dibaca dari
`~/workspace/samptest/app/src/main/jniLibs/arm64-v8a/libGTASA.so`
(SHA-256 `ab39a4ce…`, bukan target terkunci `12527bfd…` —
penyimpangan hash yang sudah dikenal; alamat fungsi cocok
dengan ledger) memakai `llvm-objdump` NDK 26.2. PLT `strncpy`
= `0x22f890`, `strlen` = `0x222d40` (teramati dari pola
argumen di semua lokasi di bawah).

## Ringkasan vonis

**Nol bug nyata** dalam arti beda dari asli: tidak ada lokasi di
mana reversed memotong string yang di asli tidak terpotong, atau
memakai bound yang berbeda. 17 lokasi terbagi:

| Kelas | Lokasi | Baris | Vonis |
|---|---|---:|---|
| A. False positive, aman terbukti | 4 | 8 | Terminasi/batas terjamin di luar `strncpy`-nya |
| B. Idiom label tetap 8-byte | 11 | 11 | Field GXT/script 8-byte; bound 8 = asli |
| C. Quirk asli tak terterminasi | 2 | 2 | Asli identik, sudah/terbukti TERAMATI |

| # | Lokasi | Copy | Kelas |
|---|---|---|---|
| 1 | `game/Vehicles/HandlingDataMgr.cpp:96` (5×) | `strncpy(szKeyword[20], ptrArray, strlen(ptrArray))` | A |
| 2 | `game/Core/GenericGameStorage.cpp:286` | `strncpy(ms_SaveFileNameJustSaved[260], ms_ValidSaveName, 259)` | A |
| 3 | `game/Core/GenericGameStorage.cpp:478` | sama | A |
| 4 | `library/war_media/L46WarMedia.cpp:86` | `strncpy(buf=malloc(len+1), src, len)` | A |
| 5 | `game/Core/FileLoader.cpp:1822` | `strncpy(m_gameName[8], gameName[16], 8)` | B |
| 6 | `game/Core/FileLoader.cpp:2267` | `strncpy(attr+0x20, name[32], 8)` roadsign | B |
| 7 | `game/Core/Script3Free.cpp:1519` | `strncpy(LastMissionPassedName[8], label, 8)` | B |
| 8 | `game/Core/Script4Free.cpp:895` | `strncpy(line+0x34, label, 8)` intro text | B |
| 9 | `game/Core/Script4Free.cpp:1427` | `strncpy(path+11, label, 8)` + `strlen(path)` | B (quirk konsumen) |
| 10 | `game/Core/Script4Free.cpp:1572` | `strncpy(ScriptName[8], label, 8)` + `strcmp` | B (quirk konsumen) |
| 11 | `game/Core/Script6Free.cpp:424` | `strncpy(line+0x34, label, 8)` intro text | B |
| 12 | `game/Core/Script10Free.cpp:1942` | `strncpy(scriptVar, name[16], 8)` shop name | B |
| 13 | `game/Core/Script13Free.cpp:1723` | `strncpy(missionLabel slot, label, 8)` stride `0x10` | B |
| 14 | `game/Core/Script13Free.cpp:1945` | `strncpy(line+0x34, label, 8)` intro text | B |
| 15 | `game/Core/Script13Free.cpp:1971` | `strncpy(line+0x34, label, 8)` intro text | B |
| 16 | `game/Core/InitOverlay.cpp:127` | `strncpy(version_name[64], text+15, 64)` | C |
| 17 | `library/os_android/L39AndFileThread.cpp:644` | `strncpy(spawn->name[32], handle->name, 31)` malloc tak dinolkan | C |

Catatan pembacaan GCC: "copying 8 bytes from a string of length
15" pada kelas B berasal dari `char label[16]`; label script
sebenarnya maksimal 8 byte bermakna (`ReadTextLabelFromScript
(label, 8)`, `RunningScript.cpp:582`: semua jalur menulis ≤8
byte, bisa 8 non-NUL lewat literal type-9 `memcpy(out, pc+1,
8)`; byte 8–15 tak terinisialisasi). Jadi yang terjadi bukan
"truncation tak disengaja dari 15 ke 8", melainkan penyalinan
field tetap 8-byte apa adanya — persis semantik GXT label GTA.

## Kelas A — false positive

### A1. `HandlingDataMgr.cpp:96` (5×) — konsumen `strncmp(len)`

Sudah dikomentari di kode (`:81-87`, quirk TERAMATI). Disasm
asli `FindExactWord` `0x693260`: `szKeyword` di `sp+4`, canary
di `sp+0x18` ⇒ tepat `char[20]`; `len = strlen(ptrArray)`;
`strncpy(szKeyword, ptrArray, len)`; `strncmp(szLine, szKeyword,
len)`. NUL tidak pernah dibutuhkan. Satu-satunya pemanggil
(4×, semua di `LoadHandlingData`) meneruskan `VehicleNames`
210×`char[14]` zero-padded (`HandlingDataMgr.h:204-207`), jadi
`len ≤ 13 < 20`: overflow `szKeyword` tak terjangkau lewat
pemanggil yang ada. Warning murni karena bound == `strlen(src)`.

### A2. `GenericGameStorage.cpp:286,478` — byte 259 tak pernah ditulis

Kedua array `[260]` (`GenericGameStorage.h:82-83`), bound 259 =
idiom `sizeof-1`. `ms_SaveFileNameJustSaved[259]` tidak ditulis
di mana pun di tree (hanya dua `strncpy(...,259)` ini yang
menulis array-nya) dan storage-nya BSS nol
(`GenericGameStorage.cpp:197`), jadi byte terakhir selamanya 0
dan string selalu terterminasi, bahkan bila `ms_ValidSaveName`
≥259 char. Disasm asli: `mov w2,#0x103` sebelum `bl strncpy`
di `GenericSave` `0x57475c` dan `SaveWorkBuffer` `0x5749f8` —
bound 259 persis asli. (Di luar kelas ini: `MakeValidSaveName`
`:736-737` menulis `tmp[0x101]` pada `char tmp[260]` bila nama
≥257 — quirk/bug terpisah, bukan warning ini.)

### A3. `L46WarMedia.cpp:86` — `buf[len] = '\0'` eksplisit

`malloc(len+1)`, `strncpy(buf, src, len)`, lalu `buf[len]='\0'`
di `:90` sesudah `ReleaseStringUTFChars`. Aman penuh; komentar
kode mencatat truncasi `len+1` lewat `int` 32-bit itu sendiri
TERAMATI dari asli. Warning karena bound == `strlen(src)`.

## Kelas B — label tetap 8-byte, setia asli

Semua bound 8 ke field 8-byte (atau slot stride ≥8): 
`m_gameName[8]` (`VehicleModelInfo.h:296`, +0x62),
roadsign `attr+0x20..0x27`, `LastMissionPassedName[8]`
(`Stats.h:103`), intro line `+0x34..0x3B` (field berikutnya
`+0x3C`), `ScriptName[8]` (`RunningScript.h:26`, +0x10),
mission label stride `0x10`, slot variabel script 8-byte.
Spot-check disasm asli, bound dan dest identik:

- `LoadVehicleObject` `0x555018`: `strncpy(this+0x62, sp+0x80, 8)`.
- `Load2dEffect` `0x555fc8`: `strncpy(effect+0x38, sp+0x1b0, 8)`
  (= `attr+0x20` dengan `attr = effect+0x18`).
- Case 932 `0x414a1c`: `strncpy(this+0x10, label, 8)` lalu
  rantai `strcmp(ScriptName, "copcar"/...)` — sama seperti
  reversed `:1572-1578`.

Label tepat 8 char non-NUL memang meninggalkan field tak
terterminasi, dan beberapa konsumen membacanya sebagai
C-string — tetapi itu perilaku asli, bukan penyimpangan
reverse:

- **#9 `Script4Free.cpp:1427`** (paling tajam): sesudah
  `strncpy(path+11, label, 8)` ada
  `strcpy(path + strlen(path), ".txd")`; label 8 char ⇒
  `strlen` membaca `path[19..]` tak terinisialisasi. Disasm
  asli case 912 `0x41446c-0x4144cc` identik persis: prefix
  11 byte di `sp+0x48`, `strncpy(path+11, label, 8)`,
  `bl strlen`, append `.txd\0` inline — tanpa `path[19]=0`
  dan tanpa penolan buffer. Quirk asli TERAMATI.
- **#10 `ScriptName`** di-`strcmp` terhadap nama odd-job ≤7
  char; label 8 char membuat `strcmp` membaca masuk
  `BaseAddressOfThisScript` (+0x18). Asli sama (di atas).
- **#5/#8/#11/#14/#15** `m_gameName`/intro `+0x34` diteruskan
  ke `CText::Get` sebagai kunci GXT (`CurrentVehicle.cpp:78`,
  `Hud.cpp:1196`); **#7** `LastMissionPassedName` di-save/load
  mentah 8 byte (`Stats.cpp:1865,1879`) dan diteruskan ke
  `AsciiToGxtChar` (`SimpleVariablesSaveStructure.cpp:102`).
  Semua konsumen dan layout-nya warisan asli.
- **#12 shop name**: `name[16]` diisi `strncpy(name,
  ext_shopLoaded, 8)` (`:1940`, tak diperingatkan) lalu
  `MakeUpperCase(name)` dan copy 8 ke variabel script.
  `ms_shopLoaded[24]` (`Shopping.h:65`) ≥8 char non-NUL
  meninggalkan `name[8..]` tak terinisialisasi untuk
  `MakeUpperCase` — lagi-lagi jalur asli; warning-nya sendiri
  hanya soal copy kedua.

Mengubah bound/terminasi di kelas ini akan mengubah byte field
yang di-save/dibandingkan/dihash — penyimpangan perilaku,
bukan perbaikan.

## Kelas C — quirk asli tak terterminasi

- **#16 `InitOverlay.cpp:127`**: `version_name` tepat 64 byte
  (`0xBC278A`), `strncpy(...,64)`; sudah dikomentari TERAMATI
  di `InitOverlay.h:60-62`. Disasm asli `ValidateVersion`
  `0x55b938`: `strncpy(version_name, text+15, 0x40)`. Tak ada
  pembaca `version_name` lain di tree.
- **#17 `L39AndFileThread.cpp:644`**: `spawn = malloc(0x30)`
  tak dinolkan, `strncpy(spawn->name, handle->name, 0x1f)`,
  `name[31]` sampah malloc bila nama ≥31 char; konsumen
  `NVThreadSpawnProc` meneruskannya ke `NewStringUTF(args->name)`
  (`L30NvMisc.cpp:56-79`). Disasm asli `OS_ThreadLaunch`
  `0x321cd8`: `strncpy(spawn+0x10, handle, 0x1f)` tanpa penolan
  sesudahnya — identik. Kembarannya `NVThreadSpawnJNIThread`
  (`L30NvMisc.cpp:106-108`) sudah berkomentar TERAMATI yang
  sama (tak diperingatkan karena panjang `name` tak diketahui
  compiler). Nama thread nyata jauh di bawah 31 char, dan
  `handle->name[0x20]` sendiri di-`strcpy` lebih dulu
  (`L39AndFileThread.h:88`), jadi ≥32 char sudah overflow
  sebelum titik ini.

## Draft patch

**Patch bug nyata: tidak ada** — nol lokasi menyimpang dari
asli, jadi tidak ada yang boleh "diperbaiki" atas nama
kesetiaan. Menyenyapkan warning-nya (mis. ganti `strncpy`
field-8 dengan `memcpy`+padding manual, atau
`-Wno-stringop-truncation` per-file) hanya kosmetik dan
menyentuh fungsi verified; tidak direkomendasikan.

Dua titik kelas B/C memang punya konsumen C-string yang bisa
membaca sampah pada input ekstrem (#9 label TXD tepat 8 char,
#17 nama thread ≥31 char). Bila integrator/Farhan suatu saat
memilih hardening yang **sengaja menyimpang dari asli**
(keputusan produk, wajib dicatat di notes ledger), draft
minimalnya:

```diff
--- a/source/game/Core/Script4Free.cpp
+++ b/source/game/Core/Script4Free.cpp
@@ case 912
         std::memcpy(path, "models\\txd\\", 11);
         std::strncpy(path + 11, label, 8);
+        path[19] = '\0'; // hardening: asli membaca path[19..] tak terinisialisasi pada label 8 char
         std::strcpy(path + std::strlen(path), ".txd");
--- a/source/library/os_android/L39AndFileThread.cpp
+++ b/source/library/os_android/L39AndFileThread.cpp
@@ OS_ThreadLaunch
     strncpy(spawn->name, handle->name, 0x1f);
+    spawn->name[0x1f] = '\0'; // hardening: asli membiarkan name[31] sampah malloc
     if (pthread_create(&handle->tid, &handle->attr, &NVThreadSpawnProc,
```

Teruji di salinan `/tmp` (tree tak disentuh): kedua file
compile `-O3 -Wall` exit 0; warning turun `Script4Free.cpp`
3→2 dan `L39AndFileThread.cpp` 1→0 (total kelas 21→19 baris,
17→15 lokasi). Perilaku berubah hanya pada input yang di asli
membaca memori tak terinisialisasi; semua input lain identik
byte-per-byte. Tetap: ini penyimpangan, bukan fix — jangan
terapkan tanpa keputusan eksplisit, dan `verified` fungsi
terkait tetap butuh A/B perangkat sesudahnya.

## Status tree

Hanya berkas ini yang ditambah
(`device-test/proposals/batch12/warn-stringop.md`, belum
di-commit). Objek/log reproduksi dan salinan patch di
`/tmp/strtrunc/`.
