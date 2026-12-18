# Batch22 antrean11: host ASan/UBSan subset + suppression quirk asli

HEAD `0853d64`, host saja: ADB mati, tidak ada perangkat, tidak ada
commit, source tidak diubah. File baru: dokumen ini +
`asan-ubsan-suppressions.txt` di folder yang sama. Basis antrean:
`proposals/batch19/next-queue.md` §11. Label TERAMATI / INFERENSI /
BELUM TERBUKTI. Verified tidak berubah (host bukan bukti perangkat).

## Ringkasan vonis

TERAMATI: subset 106 test (stratified tiap ke-13 dari 1.313 ctest +
7 target quirk/fondasi) di-build ASan+UBSan; 77 ter-link, 29 gagal
link karena cek vptr UBSan (§2); dari 77 yang jalan: **58 lulus,
19 gagal — dan tidak satu pun kegagalan adalah bug memori baru**.
Komposisi 19: 13 kelas vptr fake-object/fake-vtable, 2 ODR alias
disengaja, 1 artefak weak-stub link sanitizer, 3 UB formal
setia-asli/idiom test. Quirk EmuLighting terbukti memicu ASan lewat
probe khusus (§4) tapi tidak terpicu suite yang ada. Rekomendasi
konfigurasi run penuh ada di §5; suppression di file pendamping.

## 1. Build subset (TERAMATI)

```
cmake -S . -B ~/tmp-big/gtarev-asan-batch22 \
  -DCMAKE_CXX_FLAGS="-O1 -g -fsanitize=address,undefined \
    -fno-sanitize-recover=all -fno-omit-frame-pointer" \
  -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined"
make -j4 gtarev gtarev_test_stubs        # 1.322 TU, ±8,5 menit
make -k -j4 <106 target subset>          # ±4 menit
ASAN_OPTIONS=detect_leaks=0 UBSAN_OPTIONS=print_stacktrace=1 ./<test>
```

- GCC 13.3.0 host. `-fno-sanitize-recover=all`: error pertama per
  test menghentikan proses, jadi triase di bawah adalah
  **error-pertama**, bukan inventaris lengkap per test (batas jujur:
  error kedua di test yang sama belum teramati).
- Build dir jangan di `/tmp`: tmpfs 512 MB penuh saat `ar`
  mengarsipkan `libgtarev.a` 232 MB (gagal `unable to copy file`).
  Dipakai `~/tmp-big/` (pola TMPDIR repo ini). Log run subset:
  `~/tmp-big/asan-logs-batch22/` (results.txt + per-test log).
- Subset: tiap test ke-13 dari daftar ctest (101) + `foundation`,
  `test_emu_lighting`, `test_handling_data_mgr`, `test_init_overlay`,
  `test_lib_l39_os_android`, `test_matrix`, `test_rw_vector` (total
  106 unik). Bukan sampel acak murni — stratified menurut urutan
  CMakeLists, jadi bias urutan file mungkin ada (INFERENSI kecil).

## 2. 29/106 gagal link: vtable ConfirmationScreen (TERAMATI)

Semua 29 (termasuk `test_init_overlay`, `test_birds`, `test_physical`,
26 test task-*) gagal dengan satu sebab:
`undefined reference to vtable for ConfirmationScreen`
(+ typeinfo/dtor) dari ctor inline `LoadScreen.h:107`.
`ConfirmationScreen` tidak punya key function terdefinisi (dtor
external saja, `LoadScreen.h:110`), jadi vtable-nya tidak pernah
di-emit TU mana pun (nm lib: 5 referensi `U`, 0 definisi). Build
normal lulus karena referensi itu tidak ter-emit/terbuang; instrumentasi
vptr UBSan di ctor turunan memaksa referensi eksplisit. Ini bukan bug
source baru — ini harga `-fsanitize=vptr` di repo yang penuh
fake-vtable dan class tanpa key function. Perbaikan jalur sanitizer:
`-fno-sanitize=vptr` (§5), bukan menambah definisi vtable palsu ke
source (mengubah semantik link host demi sanitizer).

## 3. Triase 19 kegagalan run (TERAMATI, error pertama)

| Kelas | n | Test | Vonis |
|---|---:|---|---|
| vptr fake-object: `member access/call/downcast ... does not point to an object of type X` | 7 | ped_trigger_script_attractor, display_screen, task_simple_look_about, event_global_group, cop_ped, mobile_menu, anim_blend_update | Idiom test/source repo (objek fabrikasi di buffer mentah). Bukan bug; dibungkam `-fno-sanitize=vptr` |
| vptr SEGV di runtime ubsan (`checkTypeInfoEquality`/`__dynamic_cast` membaca typeinfo null dari fake-vtable) | 6 | task_complex_enter_boat_as_driver, task_simple_throw_projectile, task_complex_car_slow_be_dragged_out, task_complex_follow_patrol_route, task_simple_fight, ae_weapon_audio_entity | Sama: fake-vtable tanpa typeinfo valid. SEGV-nya di `ubsan_type_hash_itanium.cpp`, bukan di kode game |
| ODR alias disengaja | 2 | weapon (`PELLET_COL_SCALE_RATIO_MULTStorage` vs `var_PELLET`, Weapon.cpp:434), handling_data_mgr (`VehicleNames`, HandlingDataMgr.cpp:24) | Alias asm-label/storage + `--allow-multiple-definition`. Rerun `detect_odr_violation=0`: **keduanya lulus penuh** |
| Artefak weak-stub | 1 | fx_info_heat_haze (10 CHECK gagal: shadow ctor/dtor/Load FxInterpInfo255_c tak terpanggil) | Weak stub test kalah strong definition asli karena link sanitizer menarik TU ekstra ke arsip. Build normal Release lulus (terverifikasi ulang). Bukan bug source; kelas kegagalan yang akan muncul lagi di run penuh |
| UB formal setia-asli/idiom | 3 | script9_free, ik_chain, lib_l25_mpg123 | Rincian di bawah; ketiganya lulus build normal |

Tiga UB formal:

1. `Script9Free.cpp:507` `Field<uint64>` offset `0x44` (juga `0x34`
   di :1623, `0x44` di :1951): reference misaligned 4-mod-8.
   Zeroing 64-bit asli di atas dua field 32-bit; jalan di arm64/x86,
   formal UB di C++. Kandidat `memcpy` bila integrator mau bersih
   UBSan tanpa ubah semantik — tapi itu perubahan source di luar
   antrean ini, dan byte-identical-nya perlu bukti sendiri.
2. `IKChain.cpp:322` member call on null `BoneNode_c`:
   `ClampLimits(31,...)` sengaja meneruskan null-this ke shadow yang
   tidak men-deref (`test_ik_chain.cpp:346` komentar eksplisit;
   `FindNode` null = perilaku asli terdokumentasi di komentarnya).
3. `L25MpgParse.cpp:154` `memcpy(dst, nullptr, 0)` saat
   `from==nullptr` di `mpg123_copy_string`: pola upstream mpg123,
   formal UB, benign.

Tidak ditemukan: heap/stack-buffer-overflow, use-after-free,
signed-overflow, shift, atau null-deref sungguhan di 77 test subset
selain quirk §4. Itu bukti subset, bukan bukti 1.313 penuh
(BELUM TERBUKTI untuk sisa 1.236 test).

## 4. Quirk terdokumentasi vs sanitizer (TERAMATI)

- **EmuLighting OOB-read** (batch11 §2, batch16 §1b):
  `test_emu_lighting` lulus ASan — suite hanya memanggil
  `emu_glMaterialf` dengan pname skalar `0x1601`, jalur vektor tidak
  teruji. Probe khusus `/tmp/probe_emu.cpp`
  (`emu_glMaterialf(0x0404, 0x1200, 1.0f)` link lib sanitizer +
  stubs) memicu persis quirk-nya: ASan `stack-buffer-overflow READ
  size 4` di `SetVec4 EmuLighting.cpp:51` via `emu_glMaterialfv:318`
  ← `emu_glMaterialf:307`, overflow variabel `param`. Jadi suppression
  memang dibutuhkan bila jalur `*f` vektor suatu saat diuji; jangan
  "fix" padding (mengubah nilai garbage asli, batch16 §1b).
- **szKeyword** (HandlingDataMgr.cpp:96): bersih —
  `test_handling_data_mgr` lulus penuh sesudah ODR dimatikan;
  `len ≤ 13 < 20` untuk data well-formed (batch12/16/18).
- **version_name** (InitOverlay.cpp:127): BELUM TERBUKTI di bawah
  sanitizer — `test_init_overlay` termasuk 29 yang gagal link vptr.
  Perlu rerun sesudah `-fno-sanitize=vptr`.
- **spawn->name[31]** (L39AndFileThread.cpp:644): `test_lib_l39_os_android`
  lulus ASan/UBSan; byte tak terinisialisasi adalah kelas MSan,
  bukan ASan/UBSan. Sampel LSan (`detect_leaks=1`) di test ini:
  bocor 56 byte/1 alokasi — alasan default `detect_leaks=0`.
- **L38 modulator**: sudah exact-size sejak batch18, tidak perlu
  suppression; tidak ada temuan terkait di subset.

Suppression file pendamping mencatat semua di atas dalam format yang
bisa dipakai: flag compile + `ASAN_OPTIONS` untuk GCC (terverifikasi),
format clang/LSan untuk entri per-fungsi. Teruji jujur: suppression
runtime UBSan **tidak efektif di libubsan GCC 13** (entri
`null:*ClampLimits*` tidak membungkam `test_ik_chain`), jadi di GCC
pembungkaman lewat flag, bukan file.

## 5. Rekomendasi run penuh 1.313 (usulan integrator)

```
-O1 -g -fsanitize=address,undefined -fno-sanitize=vptr \
  -fno-sanitize-recover=all -fno-omit-frame-pointer
ASAN_OPTIONS=detect_leaks=0:detect_odr_violation=0
UBSAN_OPTIONS=print_stacktrace=1
build dir di ~/tmp-big (bukan /tmp 512 MB)
```

Ekspektasi dari subset (INFERENSI): kelas vptr (13/19 gagal + 29
gagal link) hilang; sisa kegagalan didominasi artefak weak-stub dan
UB formal setia-asli, bukan bug memori. Biaya terukur subset:
lib ±8,5 mnt + link 106 target ±4 mnt; link 1.313 target adalah
biaya dominan run penuh (ekstrapolasi kasar ±45–60 mnt di -j4,
BELUM TERBUKTI) plus disk belasan GB executable ASan — pertimbangkan
link-run-hapus per batch. Alternatif inventaris: mode recover
(`-fsanitize-recover=undefined` + `UBSAN_OPTIONS=halt_on_error=0`)
mengumpulkan semua error per test dalam satu run, dengan risiko test
melanjutkan sesudah UB dan menghasilkan temuan turunan palsu.

Yang tidak dikerjakan antrean ini: mengubah source (termasuk
`memcpy` Script9Free), rerun `test_init_overlay` pasca-vptr-off,
MSan untuk spawn name, run penuh 1.313.
