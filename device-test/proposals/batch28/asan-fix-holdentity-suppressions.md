# Batch28: fix artefak test_task_simple_hold_entity + audit suppression batch27

HEAD `87966e1`, host saja, verified tidak naik. Basis:
`proposals/batch27/asan-rest.md` §10 (artefak) + vonis 10 kandidat,
`device-test/tools/sanitizer-known-issues.tsv`,
`device-test/tools/sanitizer-ignorelist.txt` (keduanya dibaca saja,
tidak diedit di slice ini — perubahan persis untuk koordinator
integrator di §3–§4 bawah).

## 1. Fix harness (dikerjakan)

`tests/test_task_simple_hold_entity.cpp:54`:

```diff
-char g_eventCopy[0x40];
+char g_eventCopy[0x38]; // sizeof(CEventSoundQuiet), batch27 §10
```

TERAMATI: `StubEventGroupAdd` menyalin `sizeof(g_eventCopy)` dari
event `CEventSoundQuiet` yang ukurannya `0x38`
(`VALIDATE_SIZE(CEventSoundQuiet, 0x38)`,
`source/game/Events/EventSoundQuiet.h:139`; batch27 §10). Buffer
`0x40` membuat stub membaca 8 byte sesudah event di stack
`DropEntity`. Mengecilkan buffer menyamakan ukuran salin stub
dengan ukuran event asli; tidak ada perubahan `source/` (batch27:
0 bug reversed terbukti). CHECK yang membaca salinan dipertahankan
apa adanya (`Get<void*>(g_eventCopy, 0x18) == ped.b`,
`Get<float>(g_eventCopy, 0x24) == 60.0f` — keduanya di dalam
`0x38`).

Bukti run (host, tanpa ctest penuh):

```sh
cmake --build build-host -j4 --target test_task_simple_hold_entity
./build-host/test_task_simple_hold_entity
# test_task_simple_hold_entity OK, exit 0
```

Catatan: build-host ini NDEBUG (warning lama `Near` unused karena
`assert` terkompilasi keluar) — perilaku pra-ada, bukan dari diff
ini; jalur `DropEntity` + stub tetap tereksekusi. Run ASan ulang
untuk test ini BELUM dilakukan di slice ini.

## 2. Audit suppression: temuan

TERAMATI (grep kedua file tools):

- **7 artefak harness batch27** (rp_uv_anim, lib_l35, lib_l41,
  xbox_tex, script10_free, rq_index_buffer,
  task_simple_hold_entity): TIDAK ada entri suppression per-test
  di `sanitizer-ignorelist.txt` sama sekali, dan tidak ada baris
  per-test di TSV. Satu-satunya penyebutan adalah baris grup basi
  TSV:12 (`belum-diaudit`, batch25 §3b) yang memuat 5 dari 7
  artefak (rp_uv_anim, lib_l35_openal, lib_l41_os_android,
  xbox_tex, script10_free) tercampur 2 quirk (handy,
  vehicle_recording); rq_index_buffer dan task_simple_hold_entity
  tidak disebut di mana pun. Komentar header ignorelist:23-25
  juga masih menyebut daftar yang sama sebagai "belum diaudit".
  Jadi sesudah fix §1 tidak ada entri hold_entity yang perlu
  dihapus — yang basi adalah baris grup TSV:12 + komentar header
  itu, karena audit batch27 sudah selesai. Artefak harness TIDAK
  boleh diberi suppression instrumen (kebijakan yang sudah ada:
  TSV:11 + `batch27/sanitizer-suppressions.md` §3 — known-issue
  untuk triase boleh, membungkam tidak); jalur benarnya perbaikan
  fixture/stub seperti §1.
- **3 quirk asli batch27** (handy §4, vehicle_recording §5,
  text_free §8): BELUM terwakili benar. handy + vehicle_recording
  masih terkubur di baris grup `belum-diaudit` TSV:12, text_free
  tidak ada di kedua file, dan ignorelist tidak punya pola `fun:`
  untuk ketiganya — padahal vonisnya quirk-asli terbukti
  (disassembly), kelas yang sama dengan entri aktif
  anim_manager/dxt/ik_chain. Ketiganya layak baris known-issue
  sendiri + pola ignorelist.

## 3. Perubahan persis `sanitizer-known-issues.tsv` (koordinator)

Hapus baris 12 utuh:

```
test	test_rp_uv_anim|test_lib_l35_openal|test_lib_l41_os_android|test_handy|test_vehicle_recording|test_xbox_tex|test_script10_free	ASAN	kandidat audit sisa batch25 §3b	batch25 asan-full.md §3b	belum-diaudit	batch26 asan-candidates.md kesimpulan (sisa belum diaudit)	JANGAN suppress sebelum audit bukti asli
```

Tambah 3 baris quirk berikut (tab-separated, 8 kolom sama seperti
baris lain). Baris artefak ke-4 hanya bila ada fix fixture batch28
yang gugur saat integrasi — TERAMATI saat slice ini selesai, tree
sudah memuat diff belum-commit worker paralel untuk 6 artefak lain
(rp_uv_anim AddRef, lib_l35 Release di akhir, lib_l41 payload per
tipe, xbox_tex wide[16], script10_free ukuran stub asli,
rq_index_buffer cpuData[31]) plus §1 di sini, jadi bila ketujuh
fix mendarat baris artefak TIDAK perlu ditambah sama sekali
(slice ini hanya memverifikasi fix hold_entity sendiri):

```
test	test_handy	ASAN	stack-buffer-overflow WRITE 8B (materials[-1])	source/game/Renderer/Handy.cpp:640	quirk-asli-terbukti	batch27 asan-rest.md §4 (disasm RpGeometryReplaceOldMaterialWithNewMaterial 0x6F5CDC: find per mesh 0x6F5D28, str index apa adanya 0x6F5D44, tanpa cek -1)	known-issue; clang fun:*RpGeometryReplaceOldMaterialWithNewMaterial*
test	test_vehicle_recording	ASAN	heap-buffer-overflow READ 4B (waktu frame-berikut sebelum cek bounds)	source/game/Control/Record.cpp:384	quirk-asli-terbukti	batch27 asan-rest.md §5 (disasm 0x3EBDD8 ldr s1,[x20,#0x20]! + fcmp sebelum bounds check mana pun)	known-issue; clang fun:*CVehicleRecording*SaveOrRetrieveDataForThisFrame* (verifikasi FrameAt ter-inline; jangan tambah pola FrameAt tanpa log clang)
test	test_text_free	ASAN	global-buffer-overflow WRITE 1B (NUL indeks 256 buffer 256)	source/game/HUD/TextFree.cpp:106	quirk-asli-terbukti	batch27 asan-rest.md §8 (disasm 0x66D528 cmp #0xff + strb, keluar i=256, strb wzr indeks 256 di 0x66D590)	known-issue; clang fun:*GxtCharToAsciiForSaveLoad*
```

Baris artefak kondisional (hanya untuk artefak yang fix-nya gugur;
daftar dipangkas koordinator sesuai yang tersisa):

```
test	test_rp_uv_anim|test_lib_l35_openal|test_lib_l41_os_android|test_xbox_tex|test_script10_free|test_rq_index_buffer	ASAN	artefak harness batch27 (double-destroy refcount / ctx sesudah Release / callback baca v[2] / buffer pitch kekecilan / stub global kekecilan / curCPUSize>buffer)	batch27 asan-rest.md §1,§2,§3,§6,§7,§9	artefak-harness	batch27 asan-rest.md (0 bug reversed; lib_l41 hanya terlihat link GNU ld, lld buta)	JANGAN suppress; perbaiki fixture/stub. test_task_simple_hold_entity selesai batch28 (g_eventCopy 0x40->0x38), tidak masuk daftar
```

## 4. Perubahan persis `sanitizer-ignorelist.txt` (koordinator)

Tidak ada entri artefak yang dihapus (memang tidak pernah ada).
Dua perubahan:

(a) Ganti komentar header baris 23-25:

```
# Kandidat belum diaudit (batch25 asan-full.md §3b sisa: rp_uv_anim,
# lib_l35_openal, lib_l41, handy, vehicle_recording, xbox_tex,
# script10_free) dan artefak harness/shadow SENGAJA tidak ada di sini.
```

menjadi:

```
# 7 artefak harness batch27 (rp_uv_anim, lib_l35_openal, lib_l41,
# xbox_tex, script10_free, rq_index_buffer, task_simple_hold_entity
# — fixture/stub ketujuhnya diperbaiki batch28) dan artefak
# harness/shadow lain SENGAJA tidak ada di sini: perbaiki fixture,
# jangan bungkam.
# 3 quirk asli batch27 (handy, vehicle_recording, text_free) ada
# di bawah, bukti batch27 asan-rest.md §4/§5/§8.
```

(b) Tambah sesudah blok `fun:*IKChain_c*ClampLimits*` (sebelum
blok LATEN EmuLighting):

```
# --- test_handy: stack-buffer-overflow WRITE 8B Handy.cpp:640
# (materials[-1]). Quirk asli: RpGeometryReplaceOldMaterialWithNew
# Material asli (0x6F5CDC) memakai index hasil find apa adanya
# tanpa cek -1, find diulang per mesh. Bukti batch27 asan-rest.md
# §4.
fun:*RpGeometryReplaceOldMaterialWithNewMaterial*

# --- test_vehicle_recording: heap-buffer-overflow READ 4B
# Record.cpp:384. Quirk asli: waktu frame-berikut dibaca dan
# dibandingkan sebelum bounds check mana pun (0x3EBDD8). Bukti
# batch27 asan-rest.md §5. FrameAt helper anonim diharapkan
# ter-inline ke fungsi ini; bila log clang pertama menunjukkan
# FrameAt tidak ter-inline, nilai ulang — pola *FrameAt* saja
# terlalu lebar (dipakai semua jalur recording).
fun:*CVehicleRecording*SaveOrRetrieveDataForThisFrame*

# --- test_text_free: global-buffer-overflow WRITE 1B
# TextFree.cpp:106. Quirk asli: GxtCharToAsciiForSaveLoad menulis
# NUL di indeks 256 buffer char[256] untuk input >=256 char
# (0x66D528/0x66D590). Bukti batch27 asan-rest.md §8.
fun:*GxtCharToAsciiForSaveLoad*
```

Pola `fun:` baru ini sama statusnya dengan pola lama: sintaks
compile-only teruji, runtime clang BELUM TERBUKTI di repo ini
(catatan header ignorelist yang sudah ada) — verifikasi pada
build clang pertama, terutama inline FrameAt di atas.
