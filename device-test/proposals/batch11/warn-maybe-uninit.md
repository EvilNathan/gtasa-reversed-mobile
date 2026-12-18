# Triase `-Wmaybe-uninitialized` 9 warning / 7 lokasi — HEAD `ca90ee9`

Tanggal: 2026-12-19 ±03:32–03:50 WIB. Menindaklanjuti
`batch10/wall-host.md` (9 baris / 7 lokasi unik) dan
`batch10/warnings-triage.md`. Kerja HOST saja: tidak ada source
yang diedit, tidak ada commit/push/ADB, verified tidak berubah.
Draft patch di bawah untuk integrator; semua draft sudah diuji
di salinan tree `/tmp` (lihat Bukti).

## Metode (TERAMATI)

Daftar lokasi lengkap tidak ada di dokumen batch10 (hanya 3
contoh), jadi direproduksi penuh di luar tree:

```sh
find source -name '*.cpp' | sort   # 1.323 file
c++ -O3 -DNDEBUG -std=gnu++17 -Isource -Wall -Wno-invalid-offsetof \
    -c <file> -o /tmp/...          # -P4, ±14 menit, objek ke /tmp
grep -c 'warning:.*maybe-uninitialized'   # = 9, persis wall-host
```

Disassembly asli dibaca dari
`~/workspace/samptest/app/src/main/jniLibs/arm64-v8a/libGTASA.so`
(SHA-256 `ab39a4ce…`, bukan target terkunci `12527bfd…` —
penyimpangan hash yang sudah dikenal; alamat fungsi cocok
dengan ledger) memakai `llvm-objdump` NDK 26.2.

## Ringkasan vonis

| # | Lokasi | Var | Vonis |
|---|---|---|---|
| 1 | `library/libpng/L12Png.cpp:1097` (2×) | `red`, `green` | **False positive** — `png_error` tak pernah kembali, tapi deklarasi L12 kehilangan `[[noreturn]]` |
| 2 | `game/Renderer/TextureDatabaseRuntime.cpp:404,415` (2×, via header `:181`/`:130`) | `index` | Sungguhan di jalur `db == nullptr`, tapi jalur itu sudah null-deref; tak terjangkau untuk entry valid. Setia-asli |
| 3 | `game/Task/TaskGangHassleVehicle.cpp:554` + `Core/Vector.h:21` (3×) | `dirX/Y/Z` | Sungguhan untuk `posId ∉ 0..5`, tak terjangkau lewat aliran valid. Setia-asli (quirk sudah dikomentari) |
| 4 | `game/Task/Formation.cpp:118` (1×) | `pedPositions` | Sungguhan untuk `nPeds ≥ 26` (baca melewati objek), tak terjangkau dari pemanggil yang dikenal (≤7). Setia-asli |
| 5 | `game/Core/Script9Free.cpp:1829` (1×) | `a` (juga `r/g/b`, tak diperingatkan) | **Sungguhan dan terjangkau** lewat parameter script `type ∉ 0..9`. Setia-asli (quirk sudah dikomentari) |

Tidak ada lokasi yang merupakan bug *baru* hasil reverse yang
menyimpang dari asli: 1 false positive deklarasi, 4 sisanya
perilaku asli (register/stack basi) yang direproduksi apa
adanya. Yang membedakan hanya keterjangkauannya.

## Per lokasi

### 1. L12Png `red`/`green` — false positive, fix deklarasi

`png_colorspace_set_rgb_coefficients` (`L12Png.cpp:1072`):
`red`/`green` hanya terisi bila `MuldivInlined` sukses; bila
gagal (atau `yg`/`yb` negatif, atau hasil > `0x8000`) jalurnya
`png_error(...)` lalu kode lanjut memakai `red + green + blue`
di `:1097`. Compiler menganggap `png_error` bisa kembali
karena deklarasi di `L12Png.h:487` polos:

```cpp
void png_error(png_struct_def* png_ptr, const char* msg);  // 0x290434
```

Padahal definisinya (`L18PngRead.cpp:121`) `[[noreturn]]` dan
selalu berakhir `png_longjmp` (yang `abort()` bila tak ada
jmp_buf, `L18PngRead.cpp:444`). Header chunk lain sudah benar:
`L15PngSet.h:337`, `L16PngWrite.h:293`, `L18PngRead.h:352`,
`L20PngMisc.h:236` semuanya `[[noreturn]]`; L12 (juga L14/L17/
L19, tapi tak memancarkan warning ini) tertinggal.

Disasm asli `0x28E0E0` (472 byte) mengonfirmasi: semua jalur
error bercabang ke ekor `0x28E2A0`/`0x28E2AC` yang memanggil
`png_error` sebagai instruksi terakhir fungsi — compiler asli
juga mengasumsikannya noreturn. Jadi ini bukan quirk yang
dipertahankan, melainkan deklarasi yang kurang.

Fix (tanpa perubahan perilaku, mendekatkan codegen ke asli):

```diff
--- a/source/library/libpng/L12Png.h
+++ b/source/library/libpng/L12Png.h
@@ -484,7 +484,7 @@
 extern "C" {
-void png_error(png_struct_def* png_ptr, const char* msg);        // 0x290434
+[[noreturn]] void png_error(png_struct_def* png_ptr, const char* msg); // 0x290434
```

Catatan: `L14PngRutil.h:345`, `L17PngWutil.cpp:20`,
`L19PngRtran.h:171` punya deklarasi polos yang sama; menyelaraskan
ketiganya konsisten tapi di luar 9 warning ini — keputusan
integrator.

### 2. TextureDatabaseRuntime `index` — uninit hanya di jalur yang sudah crash

`RenderingTextureEntry` (`:404`) dan `CanUnloadTextureEntry`
(`:415`) mendeklarasikan `uint32 index;` lalu
`db = GetDatabaseFor(entry, &index)`. `GetDatabaseFor`
(`:386`) hanya menulis `*outIndex` saat menemukan db (dan
`index != 0xFFFFFFFF`, yang untuk entry sejajar-31 byte di
dalam rentang tak pernah terjadi); bila tak ketemu ia
mengembalikan `nullptr` tanpa menulis. Pemanggil lalu
`db->SetAsRendered(index)` / `db->StopStreaming(index)` /
`db->QueueForDeletion(index)` tanpa cek null (quirk sudah
dikomentari) — jadi satu-satunya jalur `index` tak terinisialisasi
adalah jalur yang sekaligus null-deref `this`. Untuk entry yang
benar-benar milik db ter-load, `index` selalu terisi.

Disasm asli sama persis: `GetDatabaseFor` `0x28699C` hanya
`str w14, [x1]` di `0x286A10` pada jalur ketemu;
`RenderingTextureEntry` `0x286A24` meng-inline pencarian itu,
`w1` (index) hanya diisi di `0x286A80`, jalur tak-ketemu
`x8 = 0` lalu tail-call `SetAsRendered(nullptr, w1-basi)` di
`0x286ABC`. `CanUnloadTextureEntry` `0x286AC4` analog (`w22`).

Draft patch (nol perubahan perilaku di jalur yang tidak crash):

```diff
-    uint32 index;
+    uint32 index = 0; // unset only when db == nullptr (already a null deref)
```

di kedua pemanggil (`:404`, `:415`).

### 3. TaskGangHassleVehicle `dirX/Y/Z` — uninit untuk posId di luar 0..5, tak terjangkau

`ControlSubTask` state 2 (`:554`): `switch (m_posId)` mengisi
`dirX/Y/Z` untuk case 0–5, `default:` kosong, lalu
`CVector(dirX, dirY, dirZ)` diteruskan ke `ExtApplyTurnForce`
(`:581`). Komentar kode sudah mencatat "unset for posId > 5
(quirk)".

Keterjangkauan: `m_posId` hanya diisi `-1` di ctor (`:197`,
parameter posId diabaikan) dan hasil `ExtGetSpareHasslePosId`
di `CreateFirstSubTask` (`:315`), yang mengembalikan `-1`
(task batal, `return nullptr`) atau `0..5`
(`Vehicles/Vehicle.cpp:2517`: 6 posisi tipe 0, 2 posisi tipe
2/9/10, selain itu `-1`). `Clone()` pun melewati ctor yang
me-reset ke `-1`. Jadi state 2 dengan `posId ∉ 0..5` hanya
mungkin lewat korupsi memori / pemanggilan di luar kerangka
task.

Disasm asli `ControlSubTask` `0x62C67C`: di `0x62CF24` muat
`m_posId` (`[x19, #0x28]`), `cmp w8, #5; b.hi 0x62D000` →
`b 0x62D02C`, di sana `s0 = s1 = 0` disetel tapi `s3/s4/s5`
(argumen arah) tidak disentuh sebelum `bl ApplyTurnForce` —
register basi, persis reproduksinya.

Draft patch (penyimpangan hanya di jalur tak-terjangkau;
alternatif setia-asli: biarkan + pragma, lihat Rekomendasi):

```diff
-        float dirX, dirY, dirZ; // unset for posId > 5 (quirk)
+        float dirX = 0.0f, dirY = 0.0f, dirZ = 0.0f; // original leaves unset for posId > 5 (unreachable quirk)
```

### 4. Formation `pedPositions` — baca melewati objek untuk nPeds ≥ 26, tak terjangkau dari pemanggil dikenal

`DistributeDestinations` (`:257`): `CPointList pedPositions{};`
(value-init, jadi poin nol — sudah penyimpangan terdokumentasi
di `Formation.h` dari asli yang tak menolkan poin).
`AddPoint` berhenti menyimpan sesudah 24 poin, tapi loop
`i < nPeds` tetap membaca `RawPoint(pedPositions, i)` (`:283`
dan tiga loop berikutnya) dengan offset mentah `4 + i*12`.
`CPointList` berukuran `0x13C` (316): `i = 24, 25` membaca byte
`m_aPointHasBeenClaimed` (nol) sebagai float, `i ≥ 26` membaca
melewati akhir objek — itulah yang diperingatkan compiler di
`RawPoint` (`:118`). `SetRawPoint` juga menulis di sana.

Keterjangkauan: satu-satunya pemanggil di tree,
`CPedGroup::PlayerGaveCommand_Gather`
(`Peds/PedGroup.cpp:278`), membangun list dari grup
(`BuildListFromGroup_NoLeader`, maks 7 follower,
`Task/PedList.cpp:62`), jadi `nPeds ≤ 7`. List 30 memang
mungkin dari `BuildListOfPedsOfPedType`, tapi tak ada pemanggil
yang menghubungkannya ke sini di kode hasil reverse; pemanggil
lain di binary asli BELUM TERBUKTI.

Disasm asli `DistributeDestinations` `0x667E2C`: list lokal di
`sp+0x18`, hanya count (`str wzr, [sp, #0x18]`) dan 24 byte
claimed (tiga `str xzr` di `+0x124/+0x12C/+0x134`) yang
dinolkan di `0x667E70–0x667E7C`; poin tidak. Jadi asli bahkan
lebih basi dari reproduksi kita untuk `i ≥ 24`.

Draft patch (mempertahankan layout & nilai untuk `i < 24`,
deterministik nol sesudahnya, menghilangkan UB untuk
`i ≤ 31` ⊇ cap list 30):

```diff
-    CPointList pedPositions{};
+    // RawPoint/SetRawPoint index past the 24-point cap by ped
+    // index (quirk); pad so i <= 31 stays inside the allocation
+    // instead of reading/writing past the object.
+    struct PaddedPointList { CPointList list; float pad[18]; };
+    PaddedPointList pedPositionsBuf{};
+    CPointList& pedPositions = pedPositionsBuf.list;
     EmptyPointList(pedPositions);
```

### 5. Script9Free `a` (dan `r/g/b`) — sungguhan, terjangkau lewat script

Opcode 1749 create-checkpoint (`:1799`): `type = P(0)` dari
parameter script. Warna hanya diisi untuk `type` 3–9
(`a = 0x60`) dan `type` 0–2 (`a = 100`); `type ≥ 10` atau
negatif meneruskan `r, g, b, a` tak terinisialisasi ke
`CCheckpoints::PlaceMarker` (`:1829`). Compiler hanya
memperingatkan `a`, tapi keempatnya sama-sama basi. Komentar
kode sudah mencatat quirk ini ("type > 9 leaves the colour
registers unset in the original").

Disasm asli `ProcessCommands1700To1799` `0x42878C`, jalur
1749: `0x4294A0` hitung `type - 3`, `cmp #6; b.hs 0x42A7BC`
→ di sana `cmp w1, #2; b.hi 0x42AA18` langsung ke panggilan
`PlaceMarker` (`bl` di `0x42AA3C`) tanpa memuat `w4–w7`
(r/g/b/a); dua jalur sah memuatnya dari CRGBA global di
`0x4294B8` (type 3–9, `w7 = 0x60`) dan `0x42A7C4` (type 0–2).
Persis reproduksinya.

Ini satu-satunya lokasi yang benar-benar bisa dipicu data
(script mod dengan type di luar 0..9), dan satu-satunya di
mana inisialisasi mengubah perilaku teramati (warna
deterministik vs register basi). Dua opsi draft:

Opsi A — inisialisasi (aman, penyimpangan tercatat):

```diff
-        uint8 r, g, b, a;
+        uint8 r = 0, g = 0, b = 0, a = 0; // original leaves colour regs unset for type outside 0..9 (quirk)
```

Opsi B — setia-asli, senyapkan warning lokal saja (UB formal
tetap, sama seperti asli):

```cpp
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"
        void* marker = CCheckpoints::PlaceMarker(...);
#pragma GCC diagnostic pop
```

(Opsi B belum diuji di salinan; Opsi A sudah.)

## Bukti draft patch (TERAMATI, salinan `/tmp`, tree asli tak disentuh)

Seluruh `source/` disalin ke `/tmp/mu/src2`, kelima draft
di atas diterapkan di sana (L12 noreturn; TexDB `index = 0`
×2; Gang init 0; Formation padded buffer; Script9 Opsi A),
lalu kelima file dikompilasi ulang flag yang sama:

```sh
c++ -O3 -DNDEBUG -std=gnu++17 -I/tmp/mu/src2 -Wall \
    -Wno-invalid-offsetof -c <file>   # 5 file
# hasil: 0 maybe-uninitialized, 0 error di kelimanya
```

## Rekomendasi untuk integrator (tidak diterapkan)

1. **Terapkan fix L12 `[[noreturn]]`** — satu-satunya false
   positive murni; pertimbangkan menyelaraskan L14/L17/L19
   sekalian.
2. **TexDB `index = 0` ×2 dan Gang init 0** — nol/nyaris-nol
   perubahan perilaku, menghilangkan UB formal di jalur yang
   tak terjangkau/sudah crash.
3. **Formation padded buffer** — menghilangkan baca/tulis
   melewati objek tanpa mengubah nilai `i < 24`; atau biarkan
   bila kesetiaan stack-layout lebih penting (tak terjangkau
   dari pemanggil dikenal).
4. **Script9 opcode 1749** — keputusan sadar: Opsi A
   (deterministik, menyimpang dari quirk terjangkau) vs Opsi B
   (setia-asli + pragma). Bila Opsi A dipilih, catat di notes
   ledger sebagai penyimpangan disengaja.
5. Sesudah 1–4, kelas `-Wmaybe-uninitialized` di build host
   `-Wall` bersih (9 → 0), sehingga warning baru kelas ini
   langsung terlihat.

Status tree saat laporan: HEAD `ca90ee9`, hanya
`device-test/proposals/batch11/` untracked (berkas ini +
milik worker lain). Tidak ada source diubah, tidak ada
commit/push/ADB.
