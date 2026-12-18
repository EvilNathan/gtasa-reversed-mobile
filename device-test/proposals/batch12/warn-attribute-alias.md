# Triase `-Wattribute-alias` 21/21 — HEAD `330856e`

Tanggal: 2026-12-19 ±03:59–04:05 WIB. Host saja; tidak ada edit
source, commit/push, atau ADB. Hijau host bukan verified; triase
ini tidak menaikkan verified. Bahan: `wall-host.md` (batch10)
mencatat 21 baris/21 lokasi unik pada sapuan `-O3 -Wall` target
`gtarev`; `warnings-triage.md` (batch10) memvonisnya sekilas
"intensional" (mpg123 13, OpenAL 6, crc/adler 2). Tugas ini
memvonis per lokasi.

## Reproduksi (TERAMATI)

Hanya 4 TU di `source/` yang memuat `__attribute__((alias(...)))`
(24 deklarasi): `Vehicles/WaterCreature.cpp` (2),
`library/zlib/L48ZlibInf.cpp` (2), `library/mpg123/L21Mpg123.cpp`
(14), `library/openal/L35AlHelpers.cpp` (6). Kompilasi codegen
penuh keempatnya:

```sh
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall \
    -Wno-invalid-offsetof -c <TU> -o /tmp/alias/<TU>.o
# L48ZlibInf:    2x -Wattribute-alias (1330, 1331)
# L21Mpg123:    13x -Wattribute-alias (1259, 1261-1272)
# L35AlHelpers:  6x -Wattribute-alias (1059-1064)
# WaterCreature: 0
# total 21/21, sama persis dengan wall-host.md
```

3 alias senyap membuktikan polanya sendiri sah: `mpg123_exit`
(L21:1260, target memang `void()`) dan C1/D1 `WaterCreature_c`
(WaterCreature.cpp:183-195, deklarasi bertipe penuh
`void(WaterCreature_c*)` + asm label) tidak memicu warning.
21 yang berbunyi semuanya satu bentuk: deklarasi alias ditulis
`extern "C" void nama()` padahal target namespace-nya bertipe
lain — singkatan penulis blok alias (komentar identik di ketiga
file: "Alias nama polos asli (audit undefined-only arsip rev)"),
bukan kebutuhan teknis.

## Vonis ringkas

| Kelompok | Lokasi | Vonis |
|---|---:|---|
| A. Alias sah, deklarasi `void()` saja yang salah tipe | 20 | Pola sah repo; risiko nol saat ini, fix mekanis di Patch A (nm identik) |
| B. Alias sah, tapi ada pemanggil nama polos yang salah fungsi | 1 (`InitializeEffect`) | **Risiko perilaku nyata di pemanggil** (`L32Alc.cpp:1265`), bukan di aliasnya; Patch B terpisah, butuh cek disasm |

Fakta bersama 21/21 (TERAMATI):

- **Tidak ada alias ke simbol belum terdefinisi.** Semua target
  terdefinisi di TU yang sama; `nm` objek hasil kompilasi
  menunjukkan alamat alias = alamat target persis di 21/21
  (mis. `adler32` = `gtasa::lib::zlib113::adler32` @0x50,
  `InitializeEffect` = versi namespace @0xf10). GCC memang
  menolak alias ke target yang tidak terdefinisi di TU itu.
- **Tidak ada definisi ganda nama polos.** Di
  `build-host/libgtarev.a` tiap nama polos terdefinisi tepat
  1x `T`; referensi `U` nama polos dari TU lain (al_print 6x,
  adler32 2x, sisanya 1x) terpenuhi alias ini — memang tujuan
  bloknya (tanpa alias, referensi itu mengikat `libGTASA.so`
  asli dan `rev_<nama>` adapter tidak ada, per komentar blok).
- **Tidak ada pemanggil yang memakai prototipe `void()`.**
  Deklarasi `void nama()` hanya ada di baris alias itu sendiri;
  semua TU pemanggil mendeklarasikan nama polos dengan tipe
  ABI-compatibel (tabel per lokasi). Jadi mismatch tipe tidak
  pernah mencapai call site: register argumen/return yang
  dipakai pemanggil sama dengan yang dibaca/ditulis target.
  UB-nya formal (deklarasi tak kompatibel antar-TU), bukan
  fungsional — vonis lama batch10 benar untuk 20/21.
- Nama polos = nama dynsym asli di ledger (semua 21 ada di
  `ledger/functions-arm64.csv`, mayoritas verified), jadi
  aliasnya meniru simbol asli, bukan mengarang nama baru.
- Risiko link yang sudah ada dan **tidak berubah oleh patch**:
  `adler32`/`crc32` bertabrakan nama dengan libz sistem.
  Target host `test_lib_l47_zlib`/`test_lib_l48_zlib` link
  `-lz` + `--allow-multiple-definition` (link.txt TERAMATI),
  dan objek rev mendahului `-lz`, sehingga `::adler32` dari
  `<zlib.h>` (dipakai `L47Zlib.cpp:577` dan perbandingan
  `test_lib_l48_zlib.cpp:154,157`) mengikat badan rev, bukan
  platform — algoritmanya identik jadi perilaku sama, tapi
  perbandingan test itu sebagian tautologis. `mpg123_*`/
  `alDistanceModel` serupa bila suatu hari link libmpg123/
  OpenAL sistem (saat ini tidak). Ini konsekuensi desain
  nama-polos, di luar cakupan fix warning.

## Per lokasi

Pemanggil = deklarasi nama polos di TU lain (TERAMATI grep
`source/`+`tests/`); "ABI sama" = lebar register argumen/return
identik di LP64 host+arm64.

### zlib — `source/library/zlib/L48ZlibInf.cpp`

| Lokasi | Target (ledger) | Pemanggil nama polos | Vonis |
|---|---|---|---|
| 1330 `adler32` | `uLong(uLong,const Byte*,uInt)` 0x2ADD7C verified | `L12Png.h:515` `uint64(uint64,const uint8*,uint32)`; `L47Zlib.cpp:577` via `<zlib.h>` | A — `uLong`=`uint64_t` (L48ZlibInf.h:43), ABI sama |
| 1331 `crc32` | `uLong(uLong,const Byte*,uInt)` 0x2AE0B4 verified | `L12Png.h:514`, panggilan L12Png.cpp:92,108,1032-1034 | A — sama di atas |

### mpg123 — `source/library/mpg123/L21Mpg123.cpp`

Pemanggil utama `game/Audio/AEMP3Decoder.cpp:16-33` (extern "C",
tipe publik mpg123) kecuali dicatat lain.

| Lokasi | Target (ledger) | Pemanggil | Vonis |
|---|---|---|---|
| 1259 `mpg123_delete` | `void(Mpg123Handle*)` 0x2E144C verified | AEMP3Decoder:33 sama persis | A |
| 1261 `mpg123_feed` | `int(Mpg123Handle*,const uchar*,size_t)` 0x2DE12C verified | AEMP3Decoder:21 `unsigned long` = size_t LP64 | A |
| 1262 `mpg123_feedseek` | `long(Mpg123Handle*,long,int,long*)` 0x2DEF08 verified | AEMP3Decoder:31 sama persis | A |
| 1263 `mpg123_getformat` | `int(Mpg123Handle*,long*,int*,int*)` 0x2DE25C verified | AEMP3Decoder:23 sama persis | A |
| 1264 `mpg123_length` | `long(Mpg123Handle*)` 0x2DF53C verified | AEMP3Decoder:29 sama persis | A |
| 1265 `mpg123_plain_strerror` | `const char*(int)` 0x2E1570 verified | tidak ada pemanggil nama polos di source (test L21 memakai versi namespace) | A — alias hanya untuk adapter `rev_` |
| 1266 `mpg123_init` | `int()` 0x2DB4A4 verified | `Core/Osw.cpp:250` `int mpg123_init()` sama persis | A |
| 1267 `mpg123_new` | `Mpg123Handle*(const char*,int*)` 0x2DB668 verified | AEMP3Decoder:16 sama persis (handle opak) | A |
| 1268 `mpg123_open_feed` | `int(Mpg123Handle*)` 0x2DC7D4 verified | AEMP3Decoder:20 sama persis | A |
| 1269 `mpg123_outblock` | `size_t(Mpg123Handle*)` 0x2DD634 verified | AEMP3Decoder:30 `long(...)` — beda tanda saja, nilai 0x24000 | A — ABI sama |
| 1270 `mpg123_param` | `int(Mpg123Handle*,int,long,double)` 0x2DBBEC verified | AEMP3Decoder:17 sama persis | A |
| 1271 `mpg123_read` | `int(Mpg123Handle*,uchar*,size_t,size_t*)` 0x2DDED8 verified | AEMP3Decoder:25 `unsigned long` = size_t LP64 | A |
| 1272 `mpg123_set_filesize` | `int(Mpg123Handle*,long)` 0x2DF51C verified | AEMP3Decoder:28 sama persis | A |

(`mpg123_exit` 1260 senyap: target `void()` 0x2DB664, deklarasi
sudah benar, pemanggil `Osw.cpp:251` sama.)

### OpenAL — `source/library/openal/L35AlHelpers.cpp`

| Lokasi | Target (ledger) | Pemanggil nama polos | Vonis |
|---|---|---|---|
| 1059 `InitializeCriticalSection` | `void(pthread_mutex_t*)` 0x2F951C verified | `L38AlEffects2.h:372` `void(void*)`, panggilan L38:619 | A — pointer sama |
| 1060 `InitializeEffect` | `ALenum(ALCdevice*,ALeffectslot*,const ALeffect*)` 0x2ED3F8 verified (alAuxEffectSlot.c) | `L32Alc.h:289` `ALboolean(void*,ALenum)` + panggilan `L32Alc.cpp:1265` — **fungsi lain** | **B — lihat bawah** |
| 1061 `ReleaseALAuxiliaryEffectSlots` | `void(ALCcontext*)` 0x2EE07C reversed | `L32Alc.h:285` sama (tipe chunk sendiri, pointer) | A |
| 1062 `alDistanceModel` | `void(ALenum)` 0x3113F0 verified | `AEAudioHardware.cpp:35` `void(int)`, ALenum=int32 | A |
| 1063 `al_print` | `void(const char*,const char*,const char*,...)` 0x2F9044 reversed | L32Alc.h:282, L36:203, L37:50, L38:373 — semua variadic sama | A |
| 1064 `timeGetTime` | `ALuint()` 0x3155BC verified | `L37AlBackends.h:52` `uint32_t()` = ALuint | A |

## Kelompok B — `InitializeEffect`: pemanggil salah fungsi (nyata)

Alias 1060 benar: ledger hanya punya **satu** `InitializeEffect`
(0x2ED3F8, alAuxEffectSlot.c, verified lewat nama polos ini).
Yang salah adalah satu-satunya pemanggil nama polos di source,
`alcOpenDevice` rev (`L32Alc.cpp:1265`, sudah dicatat mencurigakan
di `proposals/library1/openal-effect-filter.md` risiko 1):

```cpp
void *effect = calloc(1, 0x200c);
if (!effect || !InitializeEffect(effect, 0)) { /* OOM */ }
```

dengan deklarasi `ALboolean InitializeEffect(void*, ALenum)`
(L32Alc.h:289) — tanda tangan fungsi alEffect.c upstream lama.
Di binary asli fungsi itu bernama **`InitEffect`** (0x305678,
alEffect.c, verified; definisi rev plain `InitEffect` ada di
L31AlEffect.cpp:341, `ALenum InitEffect(ALeffect*)`, mengeset
`type=0`, selalu return 0). Karena hanya alias L35 yang
mendefinisikan nama polos `InitializeEffect` di arsip
(`nm`: L32.o `U InitializeEffect`, definisi tunggal dari L35),
panggilan L32 mengikat badan 3-argumen: `device`=pointer effect
calloc 0x200c, `slot`=nullptr, `effect`=register sampah.
Badan itu (L35AlHelpers.cpp:415) memanggil `DeviceLock(device)`
lalu membaca `slot->effect.type` — deref nullptr/garbage —
dan kalaupun lolos, return suksesnya `AL_NO_ERROR`=0 dibaca
pemanggil sebagai gagal (`!ret`) → `alcOpenDevice` rev gagal
OOM. Jadi jalur buka-device rev rusak oleh mismatch ini,
bukan oleh warning aliasnya; Patch A tidak menyentuhnya
(deklarasi bertipe penuh di L35 tidak mengubah binding L32,
karena L32 punya deklarasinya sendiri).

Patch B di bawah adalah draf arah perbaikan, **belum
terverifikasi disasm**: apakah `alcOpenDevice` asli
(0x2FCFF0) benar memanggil `InitEffect` 0x305678 dan bagaimana
return-nya diperlakukan harus dicek dari disassembly sebelum
diterapkan (komentar L32 "InitializeEffect TERAMATI" terbukti
salah nama, jadi klaim TERAMATI di sekitarnya ikut meragukan).
Jangan terapkan Patch B hanya berdasarkan dokumen ini.

## Patch A — deklarasi alias bertipe penuh (21 baris, mekanis)

Menulis ulang 21 deklarasi `void nama()` menjadi tipe target
persis (tipe namespace yang sudah terlihat di TU itu; preseden
`InsertUIntMapEntry` extern "C" bertipe namespace di
L35AlHelpers.cpp:1039). Tidak mengubah simbol, badan, atau
binding apa pun.

Bukti (TERAMATI, salinan TU di /tmp, source tidak disentuh):
ketiga TU terpatch terkompilasi `-O3 -Wall` dengan
**0 `-Wattribute-alias`** (sisa warning L35 hanya 4
unused-variable lama di 670-687), ukuran objek identik, dan
`nm` ketiga objek **identik persis** sebelum/sesudah (alamat,
binding, nama). `git apply --check` lolos di HEAD `330856e`.
Sesudah patch ini kelas `-Wattribute-alias` di sapuan
`wall-host.md` menjadi 0/21.

```diff
--- a/source/library/zlib/L48ZlibInf.cpp
+++ b/source/library/zlib/L48ZlibInf.cpp
@@ -1327,5 +1327,5 @@
 // itu undefined di arsip rev dan mengikat libGTASA.so asli,
 // rev_<nama> adapter tidak ada. Badan = impl namespace persis
 // (alias, bukan salinan).
-extern "C" void adler32() __attribute__((alias("_ZN5gtasa3lib7zlib1137adler32EmPKhj")));
-extern "C" void crc32() __attribute__((alias("_ZN5gtasa3lib7zlib1135crc32EmPKhj")));
+extern "C" gtasa::lib::zlib113::uLong adler32(gtasa::lib::zlib113::uLong, const gtasa::lib::zlib113::Byte*, gtasa::lib::zlib113::uInt) __attribute__((alias("_ZN5gtasa3lib7zlib1137adler32EmPKhj")));
+extern "C" gtasa::lib::zlib113::uLong crc32(gtasa::lib::zlib113::uLong, const gtasa::lib::zlib113::Byte*, gtasa::lib::zlib113::uInt) __attribute__((alias("_ZN5gtasa3lib7zlib1135crc32EmPKhj")));
--- a/source/library/mpg123/L21Mpg123.cpp
+++ b/source/library/mpg123/L21Mpg123.cpp
@@ -1256,17 +1256,17 @@
 // itu undefined di arsip rev dan mengikat libGTASA.so asli,
 // rev_<nama> adapter tidak ada. Badan = impl namespace persis
 // (alias, bukan salinan).
-extern "C" void mpg123_delete() __attribute__((alias("_ZN9l21mpg12313mpg123_deleteEPNS_12Mpg123HandleE")));
+extern "C" void mpg123_delete(l21mpg123::Mpg123Handle*) __attribute__((alias("_ZN9l21mpg12313mpg123_deleteEPNS_12Mpg123HandleE")));
 extern "C" void mpg123_exit() __attribute__((alias("_ZN9l21mpg12311mpg123_exitEv")));
-extern "C" void mpg123_feed() __attribute__((alias("_ZN9l21mpg12311mpg123_feedEPNS_12Mpg123HandleEPKhm")));
-extern "C" void mpg123_feedseek() __attribute__((alias("_ZN9l21mpg12315mpg123_feedseekEPNS_12Mpg123HandleEliPl")));
-extern "C" void mpg123_getformat() __attribute__((alias("_ZN9l21mpg12316mpg123_getformatEPNS_12Mpg123HandleEPlPiS3_")));
-extern "C" void mpg123_length() __attribute__((alias("_ZN9l21mpg12313mpg123_lengthEPNS_12Mpg123HandleE")));
-extern "C" void mpg123_plain_strerror() __attribute__((alias("_ZN9l21mpg12321mpg123_plain_strerrorEi")));
-extern "C" void mpg123_init() __attribute__((alias("_ZN9l21mpg12311mpg123_initEv")));
-extern "C" void mpg123_new() __attribute__((alias("_ZN9l21mpg12310mpg123_newEPKcPi")));
-extern "C" void mpg123_open_feed() __attribute__((alias("_ZN9l21mpg12316mpg123_open_feedEPNS_12Mpg123HandleE")));
-extern "C" void mpg123_outblock() __attribute__((alias("_ZN9l21mpg12315mpg123_outblockEPNS_12Mpg123HandleE")));
-extern "C" void mpg123_param() __attribute__((alias("_ZN9l21mpg12312mpg123_paramEPNS_12Mpg123HandleEild")));
-extern "C" void mpg123_read() __attribute__((alias("_ZN9l21mpg12311mpg123_readEPNS_12Mpg123HandleEPhmPm")));
-extern "C" void mpg123_set_filesize() __attribute__((alias("_ZN9l21mpg12319mpg123_set_filesizeEPNS_12Mpg123HandleEl")));
+extern "C" int mpg123_feed(l21mpg123::Mpg123Handle*, const unsigned char*, std::size_t) __attribute__((alias("_ZN9l21mpg12311mpg123_feedEPNS_12Mpg123HandleEPKhm")));
+extern "C" long mpg123_feedseek(l21mpg123::Mpg123Handle*, long, int, long*) __attribute__((alias("_ZN9l21mpg12315mpg123_feedseekEPNS_12Mpg123HandleEliPl")));
+extern "C" int mpg123_getformat(l21mpg123::Mpg123Handle*, long*, int*, int*) __attribute__((alias("_ZN9l21mpg12316mpg123_getformatEPNS_12Mpg123HandleEPlPiS3_")));
+extern "C" long mpg123_length(l21mpg123::Mpg123Handle*) __attribute__((alias("_ZN9l21mpg12313mpg123_lengthEPNS_12Mpg123HandleE")));
+extern "C" const char* mpg123_plain_strerror(int) __attribute__((alias("_ZN9l21mpg12321mpg123_plain_strerrorEi")));
+extern "C" int mpg123_init() __attribute__((alias("_ZN9l21mpg12311mpg123_initEv")));
+extern "C" l21mpg123::Mpg123Handle* mpg123_new(const char*, int*) __attribute__((alias("_ZN9l21mpg12310mpg123_newEPKcPi")));
+extern "C" int mpg123_open_feed(l21mpg123::Mpg123Handle*) __attribute__((alias("_ZN9l21mpg12316mpg123_open_feedEPNS_12Mpg123HandleE")));
+extern "C" std::size_t mpg123_outblock(l21mpg123::Mpg123Handle*) __attribute__((alias("_ZN9l21mpg12315mpg123_outblockEPNS_12Mpg123HandleE")));
+extern "C" int mpg123_param(l21mpg123::Mpg123Handle*, int, long, double) __attribute__((alias("_ZN9l21mpg12312mpg123_paramEPNS_12Mpg123HandleEild")));
+extern "C" int mpg123_read(l21mpg123::Mpg123Handle*, unsigned char*, std::size_t, std::size_t*) __attribute__((alias("_ZN9l21mpg12311mpg123_readEPNS_12Mpg123HandleEPhmPm")));
+extern "C" int mpg123_set_filesize(l21mpg123::Mpg123Handle*, long) __attribute__((alias("_ZN9l21mpg12319mpg123_set_filesizeEPNS_12Mpg123HandleEl")));
--- a/source/library/openal/L35AlHelpers.cpp
+++ b/source/library/openal/L35AlHelpers.cpp
@@ -1056,9 +1056,9 @@
 // itu undefined di arsip rev dan mengikat libGTASA.so asli,
 // rev_<nama> adapter tidak ada. Badan = impl namespace persis
 // (alias, bukan salinan).
-extern "C" void InitializeCriticalSection() __attribute__((alias("_ZN5gtasa3lib6openal25InitializeCriticalSectionEP15pthread_mutex_t")));
-extern "C" void InitializeEffect() __attribute__((alias("_ZN5gtasa3lib6openal16InitializeEffectEPNS1_9ALCdeviceEPNS1_12ALeffectslotEPKNS1_8ALeffectE")));
-extern "C" void ReleaseALAuxiliaryEffectSlots() __attribute__((alias("_ZN5gtasa3lib6openal29ReleaseALAuxiliaryEffectSlotsEPNS1_10ALCcontextE")));
-extern "C" void alDistanceModel() __attribute__((alias("_ZN5gtasa3lib6openal15alDistanceModelEi")));
-extern "C" void al_print() __attribute__((alias("_ZN5gtasa3lib6openal8al_printEPKcS3_S3_z")));
-extern "C" void timeGetTime() __attribute__((alias("_ZN5gtasa3lib6openal11timeGetTimeEv")));
+extern "C" void InitializeCriticalSection(gtasa::lib::openal::CRITICAL_SECTION*) __attribute__((alias("_ZN5gtasa3lib6openal25InitializeCriticalSectionEP15pthread_mutex_t")));
+extern "C" gtasa::lib::openal::ALenum InitializeEffect(gtasa::lib::openal::ALCdevice*, gtasa::lib::openal::ALeffectslot*, const gtasa::lib::openal::ALeffect*) __attribute__((alias("_ZN5gtasa3lib6openal16InitializeEffectEPNS1_9ALCdeviceEPNS1_12ALeffectslotEPKNS1_8ALeffectE")));
+extern "C" void ReleaseALAuxiliaryEffectSlots(gtasa::lib::openal::ALCcontext*) __attribute__((alias("_ZN5gtasa3lib6openal29ReleaseALAuxiliaryEffectSlotsEPNS1_10ALCcontextE")));
+extern "C" void alDistanceModel(gtasa::lib::openal::ALenum) __attribute__((alias("_ZN5gtasa3lib6openal15alDistanceModelEi")));
+extern "C" void al_print(const char*, const char*, const char*, ...) __attribute__((alias("_ZN5gtasa3lib6openal8al_printEPKcS3_S3_z")));
+extern "C" gtasa::lib::openal::ALuint timeGetTime() __attribute__((alias("_ZN5gtasa3lib6openal11timeGetTimeEv")));
```

## Patch B — draf terpisah L32 (JANGAN terapkan tanpa cek disasm)

```diff
--- a/source/library/openal/L32Alc.h
+++ b/source/library/openal/L32Alc.h
@@
-ALboolean InitializeEffect(void *effect, ALenum type);
+ALenum InitEffect(void *effect);  // 0x305678 alEffect.c, bukan InitializeEffect 0x2ED3F8
--- a/source/library/openal/L32Alc.cpp
+++ b/source/library/openal/L32Alc.cpp
@@
     void *effect = calloc(1, 0x200c);
-    if (!effect || !InitializeEffect(effect, 0)) {
+    if (!effect) {
+        /* cabang OOM yang sama */
+    }
+    InitEffect(effect);  // return selalu 0 (type=0), bukan boolean sukses
```

Catatan draf: struktur cabang OOM asli harus dipertahankan
persis saat menerapkan; yang berubah hanya target panggilan
dan hilangnya cek `!ret`. Verifikasi yang dibutuhkan:
(1) disasm `alcOpenDevice` 0x2FCFF0 — target `bl` untuk
inisialisasi effect default dan perlakuan return-nya;
(2) host test L32 (`tests/test_lib_l32_openal.cpp:52` men-stub
`InitializeEffect(void*,ALenum)` — stub itu harus diganti
`InitEffect`); (3) A/B perangkat jalur alcOpenDevice bila
integrator mau menaikkan bukti — di luar tugas ini.

## Status tree

Hanya berkas ini yang ditambah
(`device-test/proposals/batch12/warn-attribute-alias.md`).
Source tidak diedit, tidak ada commit/push/ADB.
