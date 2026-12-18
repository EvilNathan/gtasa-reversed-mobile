# Batch25 S3: ASan/UBSan run penuh 1.313 test

HEAD `828ef6c`, host saja, source tidak diubah, tidak commit.
Basis: `proposals/batch24/remaining-queue.md` S3 + konfigurasi
`proposals/batch22/asan-ubsan.md` §5. Label TERAMATI / INFERENSI /
BELUM TERBUKTI. Verified tidak berubah (host bukan bukti perangkat).
File pendamping: `run_asan_full.py` (runner), `asan-triage.tsv`
(267 baris: test, kelas error-pertama, lokasi pertama).

## Ringkasan vonis

TERAMATI: **1.313/1.313 ter-link (0 gagal link), 1.046 lulus,
267 gagal** pada error pertama (`-fno-sanitize-recover=all`, jadi
ini inventaris error-pertama per test, bukan semua error).
Komposisi 267:

| Kelas | n | Vonis ringkas |
|---|---:|---|
| UBSan misalignment (reference/member/store/load) | 164 | Idiom `Field<uint64>` offset 4-mod-8 + fake-object repo; UB formal, jalan di arm64/x86. 122 di antaranya persis pola Script9Free batch22 |
| ASan (overflow/UAF/mismatch/dll) | 39 | Rincian §3; mayoritas artefak shadow/fake-buffer test, segelintir kandidat audit source, **0 bug memori terbukti baru** |
| UBSan lain (bool/enum tak valid 18, null-this/member/reference 13, index OOB 13, shift negatif 3, signed-overflow 2, arg null 2, insufficient-space 1) | 52 | UB formal setia-asli/idiom seeding; index OOB daftar §4 |
| CHECK/assert gagal tanpa baris sanitizer | 11 | Artefak weak-stub link sanitizer (§3c), reproduksi GNU ld |
| SEGV pc=0 | 1 | `test_entity_seek_pos_calculator_xy_offset`: panggilan lewat fake-vtable null, reproduksi GNU ld |

Tiga pertanyaan S3 terjawab TERAMATI: (1) 26 test task-* yang di
batch22 gagal link kini ter-link (0 gagal link total; keluarga
task 334 test: 207 lulus, 127 gagal error-pertama, dominan
misalignment); (2) `test_init_overlay` **lulus** — quirk
`version_name` tidak terpicu ASan/UBSan; (3) `test_birds`
**lulus** — observasi `TempVertexBuffer` batch22 memang
kontaminasi tree bergerak. Bonus: `test_fx_info_heat_haze`
(artefak weak-stub batch22) kini lulus, juga saat relink GNU ld
(INFERENSI: perubahan tree batch23/24, bukan linker).
`test_emu_lighting`, `test_handling_data_mgr`, `test_weapon`
lulus (ODR alias terbungkam `detect_odr_violation=0`);
`test_ik_chain`, `test_script9_free`, `test_lib_l25_mpg123`
gagal persis UB formal yang sudah terdokumentasi batch22.

## 1. Metode (TERAMATI)

Snapshot anti-kontaminasi worker lain: `git archive HEAD` ke
`~/tmp-big/gtarev-asan-b25-src`, build `~/tmp-big/gtarev-asan-b25-build`
(tree kerja memang berubah selama run — worker S9/S6/S5 — snapshot
tidak). Konfigurasi batch22 §5 persis:

```
-O1 -g -fsanitize=address,undefined -fno-sanitize=vptr
  -fno-sanitize-recover=all -fno-omit-frame-pointer
ASAN_OPTIONS=detect_leaks=0:detect_odr_violation=0
UBSAN_OPTIONS=print_stacktrace=1
GCC 13.3.0; libgtarev.a 213 MB, build lib 11m53s (-j4, kontensi worker lain)
```

Dua deviasi efisiensi, keduanya diverifikasi: (a) link memakai
`-fuse-ld=lld`; sampel 13 test (11 CHECK-gagal + SEGV + ASan
terpilih + birds/init_overlay/fx) di-relink GNU ld dan hasilnya
identik kecuali satu: `test_lib_l41_os_android` di lld gagal
`symbol lookup error NVThreadGetCurrentJNIEnv` (rc 127), di GNU ld
ter-link lalu **stack-buffer-overflow** — temuan ASan ke-40 yang
tertutup lld, dicatat §3. Pass di lld yang menyembunyikan temuan
lain sekelas ini BELUM TERBUKTI tidak ada, tapi mekanismenya
(unresolved-symbols + weak stub tak tertarik) sempit. (b) Runner
bypass make: make multi-target CMake menserialkan (teramati
1 cc1plus) dan make per-target membakar CPU memindai Makefile
1.313 target; runner meng-compile TU test langsung dan link
persis `CMakeFiles/<target>.dir/link.txt` (flag per-target utuh),
4 worker, link-run-hapus exe+objek. Run penuh 954 dtk untuk
1.224 test tersisa sesudah 89 dari percobaan make (total wall
run ±20 menit) — jauh di bawah ekstrapolasi batch22 45–60 menit.
Log: `~/tmp-big/asan-logs-b25/` (results.tsv + fail-*.log).

## 2. Kelas dominan: misalignment 164 + UB formal 52

164 misalignment adalah satu idiom: reference `uint64`/`void*`
di offset 4-mod-8 di atas buffer fabrikasi/field 32-bit berpasangan
(pola `Field<uint64>` Script9Free yang di batch22 baru terlihat
1 test, kini 122 test). Ini bukan 164 bug; ini satu keputusan
idiom repo. Perbaikan bersihnya (memcpy per situs, S9) berskala
ratusan situs bila dikejar semua — nilai buktinya nol untuk
verified; rekomendasi: terima sebagai kelas suppression
konfigurasi, jangan kejar per test. Sama untuk 18 load
bool/enum tak valid (byte fabrikasi dibaca sebagai bool/enum),
13 null-this/member/reference (pola IKChain: shadow tak men-deref), dan
shift/signed-overflow formal. Suite sanitizer yang "hijau" tidak
akan tercapai tanpa mengubah idiom test secara massal; yang
bernilai dari run ini adalah tidak adanya kelas memori baru di
luar daftar §3.

## 3. ASan 39 (+1 GNU ld): triase

### 3a. Artefak harness/shadow/fake-buffer (mayoritas)

Pola terbukti dari log (alokasi/shadow di test, bukan source):
alloc-dealloc-mismatch 8 (`operator new` vs `free` di cleanup
test/shadow: anim_assoc_group, audio_engine, break_object_free,
bugstar_interface, main_menu_screen, rq_render_target,
start_game_screen, task_simple_give_cpr), new-delete-type-mismatch
1 (controls_screen), double-free 1 (rw_bin_world, cleanup test),
MoveMemory-shadow memcpy (anim_hierarchy unknown-crash,
anim_sequence), memset/memcpy shadow/fake (collision_event_scanner,
script12_free, rw_bin_tex, tex_create FakeTex, emu_shader
FakeShader, oal_source, opengl_lights Record, script3_free
ReadTextLabel shadow, lib_l04 U64), shadow ukuran salah
(cheat: `g_clockSeconds` test 1 byte vs write 2 byte source),
allocation-size-too-big 3 + out-of-memory 1 (file_loader_free,
serialized_col_triangle[_plane], lib_l20: count/ukuran seed test
melewati batas alokasi ASan), memcpy-param-overlap 2 (libpng
upstream l18/l19), UAF/stack-use-after-return yang dibaca test
sendiri (inform_group_event:350, misc_free7:354 — test memeriksa
pointer sesudah free/return), interior_manager:642 (baca test
di luar region seed). Kelas ini tidak mengatakan apa-apa tentang
source; memperbaikinya adalah pekerjaan harness, bukan reversed.

### 3b. Kandidat audit source (BELUM TERBUKTI bug)

Alokasi dan akses sama-sama di source, atau akses source atas
buffer yang ukurannya ditentukan source — perlu banding perilaku
asli sebelum disebut bug (quirk setia-asli sama mungkinnya):

| Test | Temuan | Situs |
|---|---|---|
| test_anim_manager | heap-buffer-overflow READ 2B, 4B sesudah region 8B hasil `new[]` LoadAnpAnimFile | AnimBlendHierarchy.cpp:36 SeqFlags ← RemoveSequences ← Shutdown |
| test_dxt_texture_swizzler | heap-buffer-overflow WRITE 2B tepat sesudah region 48B malloc CreateUncompressed | DXTTextureSwizzler.cpp:591 AssignBlockToPixels (dimensi bukan kelipatan 4?) |
| test_rp_uv_anim | heap-use-after-free CustomData sesudah FreeListFree | RpUvAnim.cpp:178/209 DestroyAnimation (refcount 0 lalu RtAnimAnimationDestroy membaca customData?) |
| test_lib_l35_openal | heap-use-after-free WRITE atomic di context yang sudah di-free ReleaseALAuxiliaryEffectSlots | L35AlHelpers.cpp:1001 alDeferUpdatesSOFT |
| test_lib_l41_os_android | stack-buffer-overflow (hanya GNU ld; lld menutupinya) | perlu log GNU ld tersendiri |
| test_handy | stack-buffer-overflow WRITE 8B | Handy.cpp:640 RpGeometryReplaceOldMaterialWithNewMaterial atas geometri fabrikasi test |
| test_vehicle_recording | heap-buffer-overflow READ 4B sesudah region 128B malloc test | Record.cpp:384 SaveOrRetrieveDataForThisFrame |
| test_xbox_tex | stack-buffer-overflow READ 4B | XboxTex.cpp:95 DecodeDXTColorBlock atas buffer test |
| test_script10_free | global-buffer-overflow WRITE 8B ctor CPedTaskPair di dalam `ms_groups` | PedGroupIntelligence.h:44 — INFERENSI layout host vs alias global, bukan logika |

Dua terkuat (alokasi+akses murni source): anim_manager dan
dxt_texture_swizzler. Rekomendasi: audit terpisah per kandidat
dengan bukti asli (disassembly/DWARF) — jangan "fix" dari log
sanitizer saja, persis pelajaran quirk EmuLighting.

### 3c. Weak-stub CHECK-gagal 11 + SEGV 1

col_store, task_allocator[_player_command]_retreat,
task_complex_wander_prostitute, task_simple_{car_drive,chat,
detonate,fight,hail_taxi_and_pause,hands_up}: shadow/weak stub
test kalah strong definition karena link sanitizer menarik TU
ekstra (kelas fx_info_heat_haze batch22, kini 11 test lain).
Reproduksi identik di GNU ld (sampel 4/11) → bukan artefak lld.
SEGV pc=0 entity_seek_pos: fake-vtable null, kelas sama.
Artinya 12 test ini tidak memberi bukti sanitizer apa pun
(error-pertama adalah kegagalan harness, jalur source sesudahnya
belum teramati).

## 4. Index OOB 13 (UBSan bounds)

ae_weapon_audio_entity (AEWeaponAudioEntity.cpp:523),
civilian_ped (Ped.h:1071 CWeapon[]), custom_car_env_map_pipeline
(test:265), menu_system (MenuSystem.cpp:127), misc_free5
(MiscFree5.cpp:81 index -1, GetSavedGameDateAndTime),
mobile_menu_impl_free (test:251), osw (test:235), ped_clothes_desc
(PedClothesDesc.cpp:43), pipeline_plugin_free (test:67),
pp_tri_plant_buffer (PPTriPlantBuffer.cpp:75), script6_free
(ScriptFree.cpp:169), task_complex_treat_accident (test:178),
text_free (TextFree.cpp:106). Campuran seed test di luar rentang
dan indeks -1/sentinel setia-asli; tanpa banding asli statusnya
BELUM TERBUKTI, prioritas di bawah §3b.

## 5. Batas jujur + rekomendasi

- Error-pertama saja: test yang gagal misalignment di awal bisa
  menyembunyikan temuan memori sesudahnya. Inventaris lengkap
  butuh mode recover UBSan (`-fsanitize-recover=undefined`) atau
  suppression misalignment — run lanjutan yang masuk akal bila
  koordinator mau, biayanya ±20 menit dengan runner ini.
- 1.046 lulus adalah bukti host bahwa jalur yang dieksekusi test
  bersih ASan/UBSan; bukan bukti verified dan bukan bukti jalur
  tak-tereksekusi (EmuLighting vektor tetap contohnya).
- Jangan ubah source dari daftar §3b/§4 tanpa bukti asli;
  jangan kejar hijau sanitizer massal (164 misalignment = idiom).
- S3 selesai sebagai run penuh; sisa nilai sanitizer tinggal
  audit §3b (2 kandidat kuat) + run recover opsional.
