# Host fix l29 — `findDataString("xneon ", "neon", 6)`

Tanggal: 2026-12-19 ±01:30 WIB. HEAD `7ede7ab`, ADB offline,
tanpa perangkat, tanpa commit/push.
Konteks: `host-suite.md` (1309/1313) — target #1282
`test_lib_l29_nv_libs` abort di `tests/test_lib_l29_nv_libs.cpp:180`,
`assert(findDataString("xneon ", "neon", 6) == nullptr)`.
Reproduksi sebelum fix (TERAMATI): binary lama exit 134, pesan
assert persis sama.

## Kesimpulan

**Test yang salah, source reversed benar.** Ekspektasi lama hanya
memodelkan aturan "prev harus separator", tapi perilaku asli punya
quirk batas `length`: match yang ditolak tetap dikembalikan bila
pencarian tidak boleh dilanjutkan. Source
`source/library/nv_libs/L29NvFileLog.cpp:325-355` sudah memodelkan
quirk itu persis (komentar di baris 326-337) dan tidak diubah.
Yang diubah satu sisi saja: test.

## Bukti perilaku asli (TERAMATI, disasm)

`_Z14findDataStringPKcS0_i` di `0x331cb8`, ukuran 312 byte
(ledger `functions-arm64.csv`), di-disasm dari
`~/workspace/samptest/app/src/main/jniLibs/arm64-v8a/libGTASA.so`
SHA-256 `ab39a4ce…a073355` (file yang sama yang jadi dasar
komentar source + ledger untuk simbol ini; hash terkunci
`12527bfd…` di `docs/TARGET.md`/`AGENTS.md` adalah file berbeda —
perilaku di hash terkunci BELUM TERBUKTI dari run ini).
PLT terverifikasi via relokasi JUMP_SLOT: `bl 0x222d40` =
`strlen@LIBC` (GOT `0x842750`), `bl 0x21d0f0` = `strstr@LIBC`
(GOT `0x83f928`).

Alur asli:

1. `0x331ce8-0x331cfc`: `nlen = strlen(needle)`; `nlen > length`
   → return `nullptr`.
2. `0x331d2c-0x331d38`: loop `m = strstr(search, needle)`;
   `m == nullptr` → return `nullptr` (x0 masih 0).
3. `0x331d3c-0x331d74`: `m == data` atau `m[-1]` salah satu dari
   6 `separators[]` → lompat cek sesudah (`0x331d84`); selain itu
   `x8 = m + nlen`, lompat ke `0x331dc0` (match ditolak).
4. `0x331d84-0x331dbc`: `after = m + nlen`; `*after` separator →
   `b 0x331dd0` return dengan **x0 = m** (diterima).
5. `0x331dc0-0x331dcc` (jalur ditolak, dari prev-nonseparator
   maupun after-nonseparator): `w9 = (after - data) + nlen`;
   `w9 <= length` → loop lagi dengan `search = after`;
   `w9 > length` → jatuh ke epilog `0x331dd0` dan return dengan
   **x0 masih = m** — match yang ditolak tetap dikembalikan.

Kasus test: `data="xneon "`, `needle="neon"`, `length=6`.
`nlen=4 <= 6`; `m = data+1`; `m[-1]='x'` bukan separator →
ditolak; `after = data+5`; `(after-data)+nlen = 5+4 = 9 > 6` →
asli return `data+1` (non-null). Assert lama `== nullptr`
bertentangan dengan asli.

Penguat yang sudah ada di repo (bukan bukti baru run ini):
ledger menandai simbol ini `verified` dengan device A/B pass
2026-12-18 case `lib2/oswrapper_findstring`
(`device-test/native/tests/test_lib2.cpp:6550`), dan
`oswrapper_findstring_bounds` (baris 6553) mengunci aturan batas
yang sama di perangkat. Assert `xneon` masuk di `c6f5959`
(Wave BY, sebelum quirk batas ditemukan di verified wave 9/11)
dan tidak pernah diperbarui; `test_wave137.cpp:73` sudah mencatat
kegagalan baris 180 ini sebagai pra-ada.

## Perbaikan (satu sisi: test saja)

`tests/test_lib_l29_nv_libs.cpp` baris 180-187, mengganti satu
assert lama dengan dua assert yang mengunci kedua sisi aturan:

```cpp
const char* xneon = "xneon ";
assert(findDataString(xneon, "neon", 6) == xneon + 1); // quirk: 9 > 6, match ditolak tetap kembali
assert(findDataString(xneon, "neon", 9) == nullptr);   // 9 <= 9: lanjut, strstr null, prev non-sep ditolak
```

`length=9` adalah batas persisnya: `(after-data)+nlen = 9 <= 9`
sehingga pencarian dilanjutkan dari `after`, `strstr` berikutnya
null, hasil `nullptr` — niat awal assert (prev bukan separator
ditolak) tetap teruji, kini pada length yang benar.
Source `L29NvFileLog.cpp` tidak disentuh
(`git diff --stat`: 1 file, `tests/test_lib_l29_nv_libs.cpp`,
+8/-1).

## Verifikasi (TERAMATI)

```sh
cmake --build build-host -j2 --target test_lib_l29_nv_libs  # exit 0
./build-host/test_lib_l29_nv_libs   # 5x berturut-turut, semua exit 0,
                                    # "L29 nv_libs: semua tes hijau"
ctest --test-dir build-host -R '^test_lib_l29_nv_libs$' --repeat until-fail:3
                                    # 100% tests passed
```

Suite penuh tidak dijalankan ulang di tugas ini; 3 target merah
lain di `host-suite.md` (keluarga `CTaskAllocatorKillThreats*`)
di luar cakupan. Hijau host ini tidak menaikkan verified dan
bukan bukti perangkat.
