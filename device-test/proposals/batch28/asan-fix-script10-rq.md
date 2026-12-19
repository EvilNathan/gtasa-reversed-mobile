# Batch28: fix artefak ASan test_script10_free + test_rq_index_buffer

HEAD `87966e1`, host saja, ADB offline, verified TIDAK naik.
Hanya 2 file test diubah, `source/` tidak disentuh (batch27:
0 bug reversed), tidak commit/push. Basis batch27
`asan-rest.md` §7 + §9.

## 1. test_script10_free — ukuran stub_data = definisi asli

TERAMATI (batch27 §7): stub asm-labelled menang link
(`--allow-multiple-definition`) tetapi TU asli `TheScripts.cpp`
tetap tertarik archive, registrasi ASan-nya memakai ukuran
asli; stub yang lebih kecil membuat redzone registrasi
meracuni tetangga (`ms_groups`), static-init asli kena
global-overflow semu di `PedGroupIntelligence.h:44`.

Fix TERAMATI (ukuran dari `TheScripts.h`/`.cpp`, bukan tebakan):

| Stub | Lama | Baru | Definisi asli |
|---|---|---|---|
| `MissionCleanUp` | 64 | 604 | `uint8[604]` |
| `IntroRectangles` | 960 | 7680 | `tScriptRectangle[128]`, elemen 0x3C |
| `UsedObjectArray` | 1792 | 11060 | `tUsedObject[395]`, elemen 28 |
| `StuckCars` | 64 | 576 | `uint8[576]` |

`StuckCars` tidak disebut batch27, ditemukan saat audit irisan
stub vs definisi `TheScripts.cpp`: kelas artefak yang sama
(TU sama, stub lebih kecil), dan memperbesar 3 stub lain
menggeser layout sehingga poison-nya bisa berpindah ke
tetangga lain — jadi disamakan sekalian. `ms_groups[9472]`
sudah benar (8 × `CPedGroup` 0x4A0, `VALIDATE_SIZE` di
`PedGroups.h:46`) dan tidak diubah. Stub yang lebih besar
dari asli (mis. `NumberOfIntroRectanglesThisFrame[960]` vs
uint16, `SuppressedVehicleModels[224]` vs 160) dibiarkan:
redzone registrasi jatuh di dalam alokasi stub sendiri,
tidak meracuni tetangga. Semua CHECK dipertahankan apa adanya.
Komentar penjelasan ditambah di atas blok stub.

## 2. test_rq_index_buffer — buffer seed 31 byte

TERAMATI (batch27 §9): `cpuData[30]` tetapi `curCPUSize=31`;
`SetSafe` (`RQIndexBuffer.cpp:182`) `memcpy` persis
`curCPUSize` byte dari `curCPUBuffer` — kontrak asli memang
caller menyatakan ukuran buffernya, inkonsistensi ada di seed.

Fix: `cpuData[30]` → `cpuData[31]`, loop isi 0..30
(nilai 1..31, byte ke-31 terdefinisi). Angka CHECK TIDAK
berubah: grow 30→`safeCPUSize==40`, reuse pada 31 tetap
alokasi sama + 40, regrow `31*4/3==41`. Satu CHECK diperkuat:
memcmp sesudah regrow 30 → 31 byte (byte terakhir yang
sebelumnya over-read kini ikut terverifikasi tersalin).

## Hasil run TERAMATI

```
cmake --build build-host -j4 --target test_script10_free test_rq_index_buffer  # exit 0
./build-host/test_script10_free    # "all ok", rc=0
./build-host/test_rq_index_buffer  # "all checks passed", rc=0
```

ctest penuh tidak dijalankan (instruksi slice). Build dir
bersama: file worker lain terlihat di `git status`
(test_lib_l35/l41, rp_uv_anim, task_simple_hold_entity,
xbox_tex) — tidak disentuh, build kedua target ini tetap
sukses sekali jalan.

## Sisa risiko

- INFERENSI: overflow ASan hilang karena mekanismenya
  (registrasi > alokasi) dihapus untuk 4 stub itu; run ASan
  ulang tidak dilakukan di slice ini (hanya build-host biasa
  sesuai instruksi) — bukti hijau ASan menunggu run sanitizer
  koordinator.
- BELUM TERBUKTI: stub_data lain di test_script10_free
  (mis. `ms_modelInfoPtrs[8192]`, `AudioEngine[64]`,
  `Players[944]`) tidak diaudit terhadap semua TU yang
  tertarik link; bila TU definisinya ikut tertarik dan
  ukurannya lebih besar, artefak kelas sama bisa muncul di
  layout lain. Di luar temuan batch27, tidak diubah.
