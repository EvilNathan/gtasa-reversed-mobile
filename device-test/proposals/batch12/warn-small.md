# Triase warning kecil (5 kelas, 16 baris / 14 lokasi) — HEAD `330856e`

Tanggal: 2026-12-19 ±03:59 WIB. Menindaklanjuti tabel
`batch10/wall-host.md` (sapuan `-O3 -Wall` target `gtarev`) dan
vonis awal `batch10/warnings-triage.md`. Kerja HOST saja: tidak
ada source yang diedit, tidak ada commit/push/ADB, verified
tidak berubah. Draft patch di bawah untuk integrator; semua
draft sudah diuji di salinan tree `/tmp` (lihat Bukti).

## Metode (TERAMATI)

Hanya 7 TU pemilik lokasi yang dikompilasi ulang, flag persis
`build-host/CMakeFiles/gtarev.dir/flags.make`:

```sh
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall -Wno-invalid-offsetof \
    -c <file> -o /tmp/warn-small/<file>.o
# CarCtrl.cpp Heli.cpp AERadioTrackManager.cpp GenericGameStorage.cpp
# TextureDatabase.cpp RwTexDbTemplate.cpp AudioZones.cpp — semua exit 0
# c++ (Ubuntu 13.3.0) 13.3.0
```

Hasil persis angka wall-host: `-Wmismatched-new-delete` 4 baris /
3 lokasi, `-Wformat-overflow=` 7/6, `-Wnonnull` 2/2,
`-Wstringop-overread` 1/1, `-Wformat-truncation=` 2/2.
Duplikasi baris: `CarCtrl.cpp:860` dan `AERadioTrackManager.cpp:414`
masing-masing 2× (instance inline `-O3`). Satu pergeseran baris
sejak wall-host (`2ad80d5`): `Heli.cpp:335,340` kini
`Heli.cpp:344,349`.

## Ringkasan vonis

| Kelas | Lokasi | Vonis | Rekomendasi |
|---|---|---|---|
| mismatched-new-delete | `CarCtrl.cpp:860`, `Heli.cpp:344`, `Heli.cpp:349` | **Bug nyata laten** (jalur exception saja) | **Terapkan** draft A (2 baris deklarasi) |
| format-overflow | `AERadioTrackManager.cpp:414` | Noise untuk station valid; overflow hanya station ≥101 / ≤−10 ke `key[8]` pemanggil | Opsional draft B, atau biarkan |
| format-overflow | `GenericGameStorage.cpp:379,383,387,729,732` | Laten nyata bila prefix path / Rockstar ID sangat panjang; aman input valid | Opsional draft C (hardening), atau biarkan |
| nonnull | `RwTexDbTemplate.cpp:25,26` | Quirk terdokumentasi, dead code | Jangan ubah logika; pragma opsional draft E |
| stringop-overread | `AudioZones.cpp:135` | Quirk terdokumentasi; laten bila `m_NumSpheres > 3` / nama ≥8 char | Jangan ubah logika; pragma opsional draft F |
| format-truncation | `TextureDatabase.cpp:487,488` | Truncasi mungkin, bukan overflow; path salah hanya bila `dataPath` ≥252 char | Opsional draft D, atau biarkan |

Satu-satunya yang layak diterapkan tanpa mengubah perilaku
input valid adalah draft A. Sisanya penyimpangan sadar dari
perilaku asli (hardening) atau penyenyapan noise — keputusan
integrator, dicatat sebagai penyimpangan bila diambil
(`AGENTS.md`: quirk asli dipertahankan).

## 1. `-Wmismatched-new-delete` 4/3 — bug nyata laten

Lokasi: `Vehicles/CarCtrl.cpp:860`
(`new CTaskComplexCarDriveWander(veh, 0, speed)`),
`Vehicles/Heli.cpp:344` (`new CTaskComplexSequence()`),
`Vehicles/Heli.cpp:345-349` (`new CTaskComplexUseSwatRope(...)`,
warning di baris penutup 349).

Akar masalah (TERAMATI): kedua TU memakai stand-in lokal `CTask`
yang hanya mendeklarasikan pool `operator new`, **tanpa**
`operator delete`:

- `CarCtrl.cpp:761-764`: `class CTask { static void* operator new(std::size_t); };`
- `Heli.h:81-88`: sama, plus placement-new.

Kelas aslinya punya pasangan lengkap (`Task/Task.h:58-59`:
`operator new` 0x5D7414 pool `ms_pTaskPool` stride 0xA8,
`operator delete(void*)` 0x5D7498). Karena stand-in tidak
mendeklarasikan delete, cleanup yang digenerate compiler untuk
new-expression (bila ctor throw) memanggil **global sized
delete** `operator delete(void*, std::size_t)` atas pointer
pool — heap-free atas slot pool. Reproduksi minimal di `/tmp`
mengonfirmasi mekanisme + simbolnya (`U operator delete(void*,
unsigned long)` → sesudah draft: `U Task::operator delete(void*)`,
warning hilang).

Batas dampak (INFERENSI): jalur normal tidak kena — kepemilikan
task berpindah ke `CTaskManager::SetTask` / `AddTask`, dan
penghapusan sesudahnya lewat D0 virtual kelas asli yang
memanggil pool delete yang benar. Bug hanya hidup bila ctor
throw di tengah new-expression; ctor-ctor ini tidak throw pada
praktiknya (pool `operator new` asli noexcept, mengembalikan
nullptr bila penuh — `Task.cpp:322`). Jadi laten, bukan aktif,
tetapi perbaikannya nol-biaya dan menyelaraskan stand-in dengan
header asli. Catatan: stand-in juga tidak `noexcept` seperti
`Task.h:58`; draft sengaja tidak mengubah itu (mengubah
null-check codegen new-expression, di luar cakupan warning ini).

Draft A — terapkan:

```diff
--- a/source/game/Vehicles/CarCtrl.cpp
+++ b/source/game/Vehicles/CarCtrl.cpp
 class CTask {
 public:
     static void* operator new(std::size_t size);
+    static void operator delete(void* ptr); // 0x5D7498
 };
--- a/source/game/Vehicles/Heli.h
+++ b/source/game/Vehicles/Heli.h
 class CTask {
 public:
     static void* operator new(std::size_t size); // 0x5D7414
+    static void operator delete(void* ptr);      // 0x5D7498
     static void* operator new(std::size_t, void* ptr) {
```

Deklarasi saja, tanpa definisi: simbolnya `_ZN5CTaskdlEPv` yang
sama dengan definisi asli di `Task.cpp:354`. Diuji di salinan
`/tmp`: kedua TU bersih dari kelas ini, tidak ada warning baru
di 5 kelas cakupan.

## 2. `-Wformat-overflow=` 7/6

### 2a. `Audio/AERadioTrackManager.cpp:414` (2 baris, 1 lokasi)

```cpp
void CAERadioTrackManager::GetRadioStationNameKey(int8 station, char* key) {
    if (uint8(station) == 12)      strcpy(key, "FEA_MP3");
    else if (uint8(station) == 13) strcpy(key, "FEA_NON");
    else sprintf(key, "FEA_R%d", station - 1);   // :414
}
```

Vonis: noise untuk input valid. `station` int8; pemanggil
ber-buffer kecil `GetRadioStationName` (`:417-424`, `key[8]`,
guard `station <= 0`) hanya aman s.d. station 11 di cabang
sprintf (`FEA_R10`+NUL = 8 persis), 12/13 cabang khusus.
Overflow `key[8]` butuh station ≥101 (`FEA_R100`+NUL = 9) atau
≤−10 — di luar rentang station sah 1–13; pemanggil nyata lain
(`Stats.cpp:1004-1006` lewat `CAudioEngine`) memakai `key[32]`
dan station hasil FindMost/LeastFavoriteRadioStation. Kontrak
implisit API ini: buffer pemanggil ≥8 dan station sah; tidak
ada jalur valid yang meluap (TERAMATI dari pemanggil di tree).

Draft B — opsional, hanya bila hardening diinginkan. Guard di
pemanggil ber-buffer 8 (bukan `snprintf(key, 8, ...)` di callee,
yang akan memotong diam-diam untuk pemanggil ber-buffer 32 dan
mengubah kontrak API):

```diff
 uint16* CAERadioTrackManager::GetRadioStationName(int8 station) {
-    if (station <= 0)
+    if (station <= 0 || station > 13)
         return nullptr;
     char key[8];
```

Penyimpangan: station 14–100 yang semula menghasilkan lookup
teks `FEA_R13`… kini `nullptr` langsung (hasil akhir sama bila
kunci itu tidak ada di GXT — BELUM TERBUKTI untuk semua data).
Diuji di salinan `/tmp`: warning hilang (kedua instance inline
kini ter-bound 1–13).

### 2b. `Core/GenericGameStorage.cpp:379,383,387,729,732`

Lima `sprintf` ke buffer 260 (`ms_LoadFileNameWithPath[260]`,
`tmp[260]` di `MakeValidSaveName`): format `"%s%i%s"`,
`"%s%i_%s%s"` (+ `GetRockstarID()`), `"%s%i_%s"`, `"%s%i"`,
dengan prefix `DefaultPCSaveFileName[260]` /
`MarketingPCSaveFileName[260]`.

Vonis: aman input valid, laten nyata untuk path panjang.
Koreksi atas triase batch10 ("aman untuk slot valid"): prefix
**bukan** string tetap 7 char — `PcSave.cpp:92-95`
`SetSaveDirectory` menulis `sprintf(DefaultPCSaveFileName,
"%s\\%s", dir, "GTASAsf")` ke buffer 260 yang sama, jadi prefix
bisa mendekati 259 char bila `dir` panjang, lalu `+slot+".b"`
meluap tujuan 260. Rantai UB-nya bahkan mulai lebih awal
(sprintf `SetSaveDirectory` sendiri tanpa batas, tidak
ter-warning karena ukuran `dir` tak diketahui compiler).
`GetRockstarID()` (import libSCAnd.so) juga tak ter-bound di
cabang cloud `:383/:729`. Slot sendiri bukan masalah: `%i`
maks 11 char, slot sah satu digit.

Draft C — opsional hardening. `snprintf` saja **tidak cukup**:
diuji, ia menukar 5 warning overflow menjadi 5
`-Wformat-truncation=` (jumlah sama). Warning truncation baru
hilang bila nilai balik snprintf diperiksa (TERAMATI di uji
mini `/tmp`: `(void)snprintf` tetap warning, `if (snprintf(...)
>= sizeof)` bersih):

```diff
-            std::sprintf(ms_LoadFileNameWithPath, "%s%i%s",
-                         MarketingPCSaveFileName,
-                         static_cast<int32>(slot) + 1, ".b");
+            if (std::snprintf(ms_LoadFileNameWithPath,
+                              sizeof(ms_LoadFileNameWithPath),
+                              "%s%i%s", MarketingPCSaveFileName,
+                              static_cast<int32>(slot) + 1, ".b")
+                >= static_cast<int32>(sizeof(ms_LoadFileNameWithPath)))
+                return false; // path kepanjangan (penyimpangan)
```

Pola sama untuk `:383` dan `:387` (`return false`), dan untuk
`MakeValidSaveName:729,732` dengan `tmp[0] = '\0'` sebagai
penanda gagal (logika append `.b` sesudahnya menghasilkan
`".b"`, gagal terlihat, bukan menimpa file salah). Penyimpangan
hanya pada input yang semula overflow. Alternatif jujur:
biarkan apa adanya sebagai quirk asli dan terima 5 baris noise.
Jangan pakai precision `%.7s` pada prefix — itu mematahkan
path hasil `SetSaveDirectory` (diuji/ditolak di triase ini).

## 3. `-Wnonnull` 2/2 — `Renderer/RwTexDbTemplate.cpp:25,26`

```cpp
static TDBArray<uint32>* const staticOffsets = nullptr;
int32 textureCompare(const void* a, const void* b) {
    return (*staticOffsets)[*(const uint32*)a] >=   // :25
                   (*staticOffsets)[*(const uint32*)b]  // :26
               ? 1 : -1;
}
```

Vonis: quirk terdokumentasi, bukan bug yang bisa difix tanpa
mengkhianati aslinya. Header (`RwTexDbTemplate.h:28-42`,
TERAMATI disassembly): `staticOffsets` tidak pernah di-assign
di build asli, ter-fold ke null, tidak ada simbol dan tidak
ada pemanggil `textureCompare` — dead code yang bila dipanggil
fault di load `dataPtr` dari 0x8, persis seperti aslinya.
`tests/test_rw_tex_db_template.cpp` sengaja tidak menjalankan
jalur fault ini di host. Mengubahnya jadi cek null / return 0
adalah penyimpangan perilaku dari simbol ledger 0x286338.

Draft E — opsional, hanya menyenyapkan noise, logika utuh:

```diff
+#pragma GCC diagnostic push
+#pragma GCC diagnostic ignored "-Wnonnull"
 int32 textureCompare(const void* a, const void* b) {
     ...
 }
+#pragma GCC diagnostic pop
```

Diuji di salinan `/tmp`: bersih. Rekomendasi: biarkan warning
sebagai penanda quirk, atau pragma dengan komentar menunjuk
header — jangan ubah badan fungsi.

## 4. `-Wstringop-overread` 1/1 — `Audio/AudioZones.cpp:135`

```cpp
for (int32 i = 0; i < m_NumSpheres; ++i)
    if (strcasecmp(name, m_aSpheres[i].m_Name) == 0)  // :135
```

Vonis: pasangan quirk terdokumentasi. `m_aSpheres[3]`
(0xBB9550, stride 0x1C, total 84 byte) dan loop tak ter-bound
terhadap 3: warning menunjuk offset 84 = `m_aSpheres[3].m_Name`,
satu sesudah akhir array. Di layout asli itu persis
`m_aBoxes[0]` (0xBB95A4), jadi bacaan i=3 di aslinya mengenai
box pertama; di host kedua static tidak dijamin bersebelahan,
jadi UB formal. Pemicunya `m_NumSpheres > 3`, yang sendiri
sudah overflow di `RegisterAudioSphere:97-98` (tanpa cek batas,
`strcpy` ke `m_Name[8]` — quirk TERAMATI, sama di
`RegisterAudioBox:117-118`; nama dari `FileLoader::LoadAudioZone`
`name[0x20]` hasil `%s` tanpa batas). Nama ≥8 char juga membuat
`m_Name` tak ber-NUL dalam 8 byte (NUL di `m_Sound` tertimpa
assignment `m_Sound`), sehingga `strcasecmp` membaca melewati
field. Semua ini perilaku data-file asli; `strncasecmp(...,8)`
atau clamp loop mengubah semantik match dan menyembunyikan
quirk, bukan memperbaikinya.

Draft F — opsional pragma saja, logika utuh:

```diff
+#pragma GCC diagnostic push
+#pragma GCC diagnostic ignored "-Wstringop-overread"
     for (int32 i = 0; i < m_NumSpheres; ++i) {
         if (strcasecmp(name, m_aSpheres[i].m_Name) == 0) {
             m_aSpheres[i].m_bActive = active;
         }
     }
+#pragma GCC diagnostic pop
```

Diuji di salinan `/tmp`: bersih. Rekomendasi sama seperti §3:
biarkan, atau pragma berkomentar quirk.

## 5. `-Wformat-truncation=` 2/2 — `Renderer/TextureDatabase.cpp:487,488`

```cpp
char dataPath[256];  // snprintf "texdb/%s/%s.<ext>", name, name
char datPath[256];
char tocPath[256];
std::snprintf(datPath, sizeof(datPath), "%s.dat", dataPath); // :487
std::snprintf(tocPath, sizeof(tocPath), "%s.toc", dataPath); // :488
```

Vonis: truncasi mungkin, bukan overflow — `snprintf` sudah
berbatas. Hanya bila `dataPath` ≥252 char (nama texdb sangat
panjang; `name` adalah `const char*` hasil `strdup`) suffix
`.dat`/`.toc` terpotong dan path yang dibuka salah/gagal.
Untuk nama sah (jauh di bawah itu) identik. Ini pola asli
(buffer 256 bertumpuk), bukan bug aktif.

Draft D — opsional, menghilangkan truncasi sekalian:

```diff
-    char datPath[256];
-    char tocPath[256];
+    char datPath[260]; // 255 + ".dat" + NUL
+    char tocPath[260];
```

`dataPath` maks 255 char + 4 suffix + NUL = 260 persis.
Penyimpangan: untuk `dataPath` 252–255 char kini path penuh
terbentuk (semula terpotong) — lebih benar, tapi bukan lagi
persis ukuran stack asli. Diuji di salinan `/tmp`: bersih.
Alternatif: biarkan 2 baris noise sebagai penanda quirk.

## Bukti (TERAMATI)

```sh
# reproduksi di tree asli (objek ke /tmp, tree tak disentuh):
# 7 TU di atas, flag flags.make -> 4+7+2+1+2 baris, exit 0 semua

# draft diuji di salinan source/ -> /tmp/warn-small/src,
# flag sama, grep 5 kelas cakupan:
#   CarCtrl.cpp / Heli.cpp            (draft A)  bersih
#   AERadioTrackManager.cpp           (draft B)  bersih
#   GenericGameStorage.cpp snprintf saja         5x format-truncation
#   GenericGameStorage.cpp draft C (cek return)  bersih
#   TextureDatabase.cpp               (draft D)  bersih
#   RwTexDbTemplate.cpp               (draft E)  bersih
#   AudioZones.cpp                    (draft F)  bersih

# uji mini mismatched (/tmp): tanpa delete -> warning +
#   U operator delete(void*, unsigned long)
# dengan deklarasi delete -> bersih +
#   U Task::operator delete(void*)
```

Hijau host bukan verified; tidak ada yang di sini menaikkan
verified. `git status` tree: hanya berkas proposal ini yang
baru; tidak ada source/commit/ADB dari tugas ini.
