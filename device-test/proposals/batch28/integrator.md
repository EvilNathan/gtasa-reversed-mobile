# Batch28 integrator: 7 artefak harness ASan diperbaiki + suppression quirk

HEAD awal `87966e1`, host saja — ADB SM-A5560 tidak terjangkau
(tunnel 15022 dinyalakan ulang, proxy menutup CONNECT; butuh port
wireless-debug + pairing baru dari Farhan). Verified tetap
**12.636/18.265 (69,18%)**, tidak naik: hijau host bukan verified.

## Isi batch (4 worker paralel + integrator serial)

Ketujuh artefak harness batch27 `asan-rest.md` diperbaiki di
fixture/stub test saja, `source/` tidak disentuh (batch27: 0 bug
reversed terbukti), CHECK bermakna dipertahankan:

| Test | Fix |
|---|---|
| test_rp_uv_anim | AddRef manual-install interp (2 situs) |
| test_lib_l35_openal | blok Release dipindah ke akhir main (teardown) |
| test_lib_l41_os_android | callback baca payload per tipe event |
| test_xbox_tex | buffer pitch `wide[8]` → `wide[16]` |
| test_script10_free | 4 stub global ke ukuran definisi asli |
| test_rq_index_buffer | `cpuData[30]` → `[31]` sesuai curCPUSize |
| test_task_simple_hold_entity | `g_eventCopy[0x40]` → `[0x38]` |

Detail per slice: `asan-fix-uvanim-xbox.md`, `asan-fix-l35-l41.md`,
`asan-fix-script10-rq.md`, `asan-fix-holdentity-suppressions.md`.

Suppression (integrator, sesuai audit slice holdentity §3–§4):
baris grup basi `belum-diaudit` TSV dihapus; 3 quirk asli batch27
(handy, vehicle_recording, text_free) kini baris
`quirk-asli-terbukti` sendiri di `sanitizer-known-issues.tsv` +
pola `fun:` di `sanitizer-ignorelist.txt` (runtime clang pola baru
BELUM TERBUKTI, sama status pola lama). Artefak harness sengaja
tanpa suppression: diperbaiki, bukan dibungkam.

## Verifikasi (TERAMATI)

- Profil A batch25 (ASan+UBSan, lld, snapshot tree kerja di
  `~/tmp-big/gtarev-asan-b28-*`): rp_uv_anim, lib_l35, xbox_tex
  rc 0. script10_free/rq_index_buffer/task_simple_hold_entity
  berhenti di misalignment idiom repo (tier 2, 164 test) sebelum
  situs fix; lib_l41 gagal lookup simbol di link lld
  (`NVThreadGetCurrentJNIEnv` undefined — artefak link sanitizer,
  build normal rc 0).
- Profil B (profil A + `-fno-sanitize=alignment`, link GNU ld):
  lib_l41 rc 0 (over-read v[2] yang hanya terlihat GNU ld kini
  hilang), rq_index_buffer rc 0, task_simple_hold_entity rc 0.
  script10_free: 0 error ASan (global-overflow stub hilang),
  berhenti di UBSan `member call on null CEntity`
  `Script10Free.cpp:603` — situs di luar fix batch28, belum
  diaudit bukti aslinya, TIDAK disuppress; antrean audit berikut.
- Host normal: 7/7 test rc 0; ctest penuh **1313/1313**.
- APK tes dibangun ulang dari tree ini (arm64 gtarev + adapter):
  lihat log build integrator; siap jalan begitu ADB pulih,
  urutan run RUN-PLAN-BATCH B0→B21 tidak berubah.

## Antrean berikut

1. ADB pulih (port/pairing Farhan): run B0 smoke/oracle lalu
   B1–B9c dst sesuai RUN-PLAN-BATCH; verified hanya naik dari
   A/B langsung lulus.
2. Audit UBSan null `Script10Free.cpp:603` SetTargetRef (quirk
   asli vs artefak fixture) sebelum suppression apa pun.
3. Verifikasi pola `fun:` ignorelist baru di build clang pertama.
