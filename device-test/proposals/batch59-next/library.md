# Batch59-next LIBRARY — peta cluster sisa 443 sesudah batch58

HEAD `6a89b52` (batch57), verified 15.566/18.265,
library 1.665/2.108, sisa **443** (semua `reversed`).
Fix batch58 masih uncommitted di tree (zlib fill n=0,
alc tanpa strdup, png filter arg5, jpeg tanda IDCT,
dsp gain 0x128 + diagnostik dsp/mpg; lihat
`proposals/batch58/library.md`). Pemetaan ini read-only:
ledger × klaim `DT_TEST` di `device-test/native/tests/`
× status terakhir per case di `~/workspace/gtasa-results/`.
Tanpa klaim verified baru.

## Fakta kunci (TERAMATI)

- **443/443 sudah terklaim adapter** di 172 case /
  44 grup. Tidak ada pekerjaan adapter-baru untuk
  fungsi tak terklaim; yang ada: case gagal/crash,
  grup basi belum di-rerun, dan veto.
- Status terakhir case pengklaim: 255 fail, 175 crash,
  9 timeout, 4 pass-tapi-veto (pass di satu case,
  fail di case pengklaim lain: `__cxx_global_array_dtor`,
  `alcRenderSamplesSOFT`, `AND_OnSignInChange/Failed`).
- **Kebasian status**: hanya 29/443 yang statusnya dari
  rerun batch57 (frontier batch2/3/4). 358/443 status
  terakhirnya dari 19 Des (`58cd5be` 260 + batch34 98),
  26 dari `a61c600`, 13 batch42, sisanya r19. Artinya
  fix batch54–58 (alc/png/mpg/zlib/jpeg/dsp) **belum
  pernah diuji** terhadap ±414 klaim di luar frontier.
  Rerun grup basi adalah langkah termurah batch59.
- Frontier batch57 (7 case, 29 klaim): dsp 4
  (39c/10f), png 6 (45c/7f), mpg123 7 (66c/3f),
  alc 3 (53c/7f), jpeg 2 (20c/3f), zlib_deflate 5
  (22c/1f), globalctor 2 (34c/4f, slice game).

## Cluster (sisa per direktori source)

| cluster | sisa | case pengklaim terbesar (status terakhir) |
|---|---|---|
| openal (dsp/alc/efx/srcbuf) | 105 | `library/openal_efx_livecontext` 17 crash; `libsrcbuf/openal_source_vec_core` 14 crash; `batch` thread_backend 8 timeout, jni_print 5, release 4, process 4, mixdirect 2 crash; `w29_openal_misc` 8 crash; `libalc/alc1_reverb_mix` 7 fail 809c/1f; `libalc` append lists 5+2+1 fail; `batch5` alc 4 + backend 4 + opensl 3 + echo 1 crash; `batch6_mixer` 5 crash; dsp frontier 4; alc frontier 3 |
| jpeg | 87 | `libjpegd/jpegd_mem_mgr` 16 crash; `batch` decomp_leaf 8 + comp 6 + decomp_main 6 crash, marker 5 fail; `batch5_jpeg` 9 fail 21c/2f (CloseFile); `w27` huff 5 + master 4 + coef 2 fail; `wave15jpg` 6×1 fail maxDiff=20; `w29_jpeg` 4 crash; `wave39` 4×1 fail; `w30` 2+2; `libjpegd` huff_idct 2 + controllers 3 crash + lifecycle/error 1+1; frontier 2 |
| mpg123 | 69 | `library1` readers_stream 10 + readers_feed 10 fail (3f); `library` synth_real 6 + synth_s32 6 + synth_wrap 4 + s16 2 + 8bit 2 + cpu_opt 1 fail (sign/decwin), misc_direct 6 fail decwin, id3 5 fail, ntom 3 fail 1f; `batch_mpg123` 4 crash; frontier 7 |
| nv_libs | 57 | `batch5_osnv` 12 fail 19c/1f; `wave41` 13×1 fail model file hilang; `libnv` event_queue 7 fail 1c/1f, hhdds_flip 3, dxt 1; `wave36_nvutil` 7 crash; `batch_nv` 5 crash; `wave38` zip 5×1; dds wave67/77/78/90; nvlog wave37 2 |
| war_media | 41 | `wave32` 7 case (9+8+6+5+5+4+3=40) **semua fail 1c/1f: "global war_media tidak ter-resolve"** |
| os_android | 34 | `wave35` billing/service/movie 17 crash; `lib2os` war_init_fake_jni 6 crash; `batch7` 3 (crash/timeout); `fclass` 2; `batch5_system` 2 fail 1f |
| global_ctors | 14 | `globalctor` 13×1 fail kecil (jumlah registrasi / urutan eksternal / rev global tak resolve); frontier 2 |
| libpng | 10 | frontier 6; `libpngread` simplified_colormap 3 fail + colormap_entry 1 fail |
| zlib | 10 | frontier deflate 5; `batch5_gz` 2 fail check_header; `lib2` inflate_trees 3 fail 132c/1f |
| game_service+os_base+misc | 16 | save_wave15/platform15 varian gdtor/signin, zip os_base, 2 baris game (Renderer/HUD) |

## Akar bersama lintas case (INFERENSI dari firstFail)

Fix batch54–58 menyentuh akar yang sama dengan case
basi di luar frontier; rerun grup basi menguji ini
tanpa adapter/fix baru:

1. **jpeg IDCT tanda f/j/l (batch58)** → frontier
   raster0 (2), `wave15jpg` 6 (maxDiff=20 seragam =
   pola IDCT), `libjpegd/jpegd_huff_idct` 2,
   `lib/jpeg_huffman_dct_helpers` 2. Crash
   decomp/comp/mem_mgr (36) akar lain, belum tentu.
2. **png filter arg5 (batch58)** → frontier 6,
   `libpngread` colormap 3+1 (semua L18PngRead;
   total png tuntas bila dua case ini lolos).
3. **alc tanpa strdup + nama/list (batch54–58)** →
   frontier 3, `libalc` append lists 8,
   `batch5_alc` 4 crash (BELUM TERBUKTI akar sama).
4. **dsp gain 0x128 + barrier/cos-sin (batch57–58)**
   → frontier dsp 4 (diagnostik dump terpecah yang
   dicari), `libalc/alc1_reverb_mix` 7 (1f saja:
   LateReverb byte tanda orig=6f rev=bf — pola
   sign-flip sama), `wave15al` render 1 (sudah pass
   batch39, veto dari varian lama).
5. **mpg synth sign/bo (diag batch58, belum fix)** →
   frontier 7 + `library` synth_* ±21 + misc_direct
   decwin 6. Satu akar sign membebaskan ±28 klaim;
   readers 20 + id3 5 akar terpisah (state/path).
6. **zlib fill/matches (batch55–58)** → frontier 5
   (1f), `batch5_gz` check_header 2, `lib2` trees 3
   (1f dist tbl; akar inflate terpisah).

## Adapter / fix yang diusulkan (urutan batch59)

1. **Rerun frontier apa adanya** (batch2, batch3,
   batch4) — menguji 5 fix + 2 diagnostik batch58.
   Potensi langsung: zlib 5, alc 3, png 6, jpeg 2;
   dsp/mpg hasil yang dicari = dump/bo, bukan lolos.
2. **Rerun grup basi se-akar, tanpa kode baru**:
   `wave15jpg`, `libpngread`, `libalc`, `lib2`,
   `batch5`, `library`, `library1`, `libjpegd`,
   `lib`, `wave15al`. Semua statusnya pra-batch54;
   ini uji termurah untuk ±90 klaim (jpeg/png/alc/
   dsp/mpg/zlib di luar frontier). Apply veto tetap
   satu invokasi multi-file per grup.
3. **war_media global resolve (adapter, 40 klaim)**:
   satu blocker "global war_media tidak ter-resolve"
   di 7 case wave32, masing-masing 1 check. Leverage
   terbesar per fix di seluruh sisa library; perbaiki
   resolusi global di adapter wave32 (bukan source),
   lalu rerun `wave32`. Isi case di belakangnya belum
   terlihat — jangan janjikan 40 lolos.
4. **Crash-cluster: split diagnostik per simbol
   (adapter)** sebelum fix source: openal
   efx_livecontext 17 + srcbuf_vec 14 + batch
   openal_* 18 + w29 8 (total crash openal ±70);
   jpeg mem_mgr 16 + decomp/comp 20. Pola batch
   hud/vehicle: case raksasa crash tanpa nama →
   pecah per simbol / mode diag, lokalisasi, baru
   fix disasm. Tanpa split, fix source menebak.
5. **nv file-model (adapter)**: wave41 13×1 +
   wave38 zip 5 fail "model hilang/fixture probe" —
   satu model file/AAsset di fixture membebaskan
   ±18; `batch5_osnv` 12 hanya 1f (OS_ApplicationEvent)
   dan `libnv/event_queue` 7 hanya 1c/1f — dua-duanya
   dekat, dahulukan sesudah rerun basi.
6. **mpg readers/id3/ntom (fix source)**: readers
   20 (3f state), id3 5, ntom 3 (1f bitindex) —
   sesudah akar synth sign jelas dari diag batch58,
   supaya tidak dua variabel berubah sekaligus.
7. **os_android/wave35 + lib2os (JNI crash 23)** dan
   **globalctor registrasi (13×1)**: terakhir;
   globalctor fail-nya kecil tapi per-case, os_android
   butuh fake-JNI yang sama dengan slice platform —
   koordinasi lintas slice, bukan library sendiri.

## Batas jujur

- Angka cluster dari ledger HEAD `6a89b52`; batch58
  belum rerun, jadi belum ada klaim yang naik dari
  pemetaan ini.
- Status case basi (19 Des) bisa sudah berubah oleh
  fix slice lain (hud/vehicle/ped/coremath) — rerun
  langkah 2 yang membuktikan, bukan peta ini.
- Duplikat mangled `__cxx_global_array_dtor` membuat
  hitungan klaim per case gdtor berlebih; baris
  ledger-nya tetap dihitung 1 per baris di 443.
