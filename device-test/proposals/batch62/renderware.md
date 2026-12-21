# Batch62 RENDERWARE — akar dot terbukti (fnmadd), fix diterapkan

HEAD `67acde9`, bukti batch61 (`~/workspace/gtasa-results/
2026-12-22-batch61/`): `renderware` 6 pass/30 fail/15 crash
(14/126/55 simbol); `rwstuff_vis` 48 pass/11 fail (9 fail =
diag dot 0-klaim, 2 = dot individual + agregat w19_c);
`rqtexdb` 39/39 pass (45 simbol) — fix batch61 (csinc clamp
x2, ES2Shader ctor, merge buffer BuildSource) TERBUKTI di
perangkat, tuntas, jangan disentuh; `rw2` 77/77 bersih.

Edit slice ini HANYA: source
`source/game/Renderer/VisibilityPlugins.cpp` + file ini.
Tidak ada klaim verified dari dokumen ini; verified hanya
dari pass A/B perangkat rerun batch62.

## 1. Dot camera: akar TERAMATI, fix 1 simbol

Diag split batch61 memberi 14 angka persis. Polanya tunggal:
semua fail memuat bit 0x100 (8b3c/ffff/030c/0130, kedua
varian), semua tanpa bit8 lulus (8030/0230/8024), dan
orig = rev + (-2*s4_rev) di tiap fail (v0: -3.25/-1.25,
-3/-1, -4/-2; v1: 8.125/4.125, 6/2, 8/4) — yaitu s4 orig =
-s4_rev persis, bukan skala/syarat-tanda/basis lain.

Sebabnya salah-baca instruksi yang sama kelasnya dengan
csinc batch61: disasm 0x6FA368-0x6FA378 (build ab39a4ce,
rentang byte-identik terkunci per batch61) memuat
`fnmadd s4,s2,s6,s1`. FNMADD = -(Sn*Sm) - Sa, BUKAN
Sa - Sn*Sm. Dengan s1 = vec.x*up.x + vec.y*up.y (fmadd
0x6FA374) dan s2/s6 = vec.z/up.z, s4 bit8 =
-(vec.z*up.z) - (vec.x*up.x + vec.y*up.y) = -(seluruh dot
up). Body rev lama membaca "z dikurang dari dot" — hanya
suku z yang dinegasi.

Fix diterapkan persis bentuk instruksinya (urutan suku
sama, untuk kesetiaan fp):
`s4 = -(vec.z*up.z) - (vec.x*up.x + vec.y*up.y)` bila
bit 0x100; cabang bit9-saja tidak berubah. Simulasi host
atas 42 kombinasi diag b60: formula baru berbeda dari lama
di tepat 8 kombinasi, dan kedelapannya cocok nilai orig
batch61 persis; 34 kombinasi lulus tidak berubah. Itu
memprediksi b60_dot_basis 42/42, 14 split b61 lulus, dan
`plugin_accessors_dot_camera` (95/214 fail, sweep acak)
lulus bila tidak ada divergensi kedua yang tertutup akar
ini — BELUM TERBUKTI sampai rerun, jangan klaim dulu.

Pool: 1 simbol
(`_ZN18CVisibilityPlugins29GetDotProductWithCameraVector
EP11RwMatrixTagS1_j`). Tiga simbol lain w19_c
(SetAtomicRenderCallback, SetAlphaCB,
GetDistanceSquaredFromCamera) sudah pass case
individualnya di batch61, jadi delta plafon slice ini
**+1**, bukan +4.

## 2. Pensiun veto w19_c: tetap wajib, di luar slice

`plugin_accessors_w19_c` (test_wave19.cpp, di luar izin
slice ini) mengklaim 4 simbol yang sama dengan case
individual wave18. Sesudah fix §1 agregat itu diprediksi
pass juga, tapi klaim ganda tetap harus dipensiunkan
integrator sebelum apply (pensiunkan klaim w19_c, simpan
individual) — kalau tidak, risiko veto/dobel-hitung yang
sama seperti batch59-61. Pensiun ini tidak menyembunyikan
fail unik: dot teruji di case individualnya + diag.

## 3. renderware 30 fail/15 crash: tidak berubah, akar di file pemilik

Status per case identik batch60→61 (0 case berubah status;
27/30 firstFail fail identik, 3 sisanya hanya hash log
berbeda: brw3_image, brw_lights_global_local,
brw_texturedb). Komposisi batch61:

| kelas | case | simbol |
|---|---:|---:|
| setup gate (#3/#4/#5/#6) | 14 | 70 |
| fail log beda | 6 | 23 |
| fail model/mutasi | 10 | 33 |
| crash agregat | 15 | 55 |
| **plafon grup** | **45** | **181** |

Setup gate terbesar tetap #4 (6 case/37 simbol:
brw2_plant, brw2_texdb, brw2_misc, brw3_ba, brw3_matfx,
brw4_texdb_world_node) — belum pernah mencapai entry.
Semua case ini dimiliki test_batch*_renderware.cpp /
test_batch9_rasterfast.cpp, di luar izin slice ini; tidak
ada edit fixture/source yang beralasan dari data batch61
untuk grup ini (firstFail tidak memuat divergensi body
baru). Urutan integrator tidak berubah dari batch60 §3:
descriptor setup #4 dulu, lalu split per-entry crash
terbesar (brw3_world 7, brw3_native 6, brw2_sprite 5,
brw_es2shader 5), lalu log/model per case. Plafon 181
adalah pool simbol case, BUKAN janji kenaikan (sebagian
mungkin sudah verified dari grup lain; cek ledger saat
apply).

## 4. Urutan rerun batch62

1. **rwstuff_vis** — menguji fix §1: b60_dot_basis +
   14 split b61 (0-klaim, regresi) + dot individual
   (pool +1) + w19_c (sesudah pensiun klaimnya).
2. rqtexdb/rw2 tidak perlu rerun untuk slice ini
   (39/39 dan 77/77, jangan disentuh).
3. renderware hanya bila integrator mengerjakan
   descriptor/split di file pemiliknya.

Yang tidak boleh: klaim simbol di diag 0-klaim; apply
w19_c + individual sebelum pensiun; ubah cabang bit9/
0x24/0x8000 dot yang sudah lulus diag; mengutip plafon
181 sebagai kenaikan pasti.

## Verifikasi slice ini

Host: `g++ -std=c++17 -fsyntax-only` lolos untuk
`VisibilityPlugins.cpp` (warning offsetof lama saja).
Simulasi 42 kombinasi diag seperti §1 (8 beda, semua
cocok orig). Disasm fnmadd dibaca ulang dari
device-test/build libGTASA.so (ab39a4ce) 0x6FA2A8.
Tanpa perangkat, tanpa commit/push, tanpa edit file
bersama/samptest/TARGET.md.
