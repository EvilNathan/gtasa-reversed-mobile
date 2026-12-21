# Batch60 RENDERWARE — triase crash besar, seed/varian/pensiun

HEAD `f99ea01`, bukti batch59 (`~/workspace/gtasa-results/
2026-12-22-batch59/`): `renderware` 4/51 case pass (9 simbol),
32 fail (131 simbol), 15 crash signal 11 (55 simbol);
`rwstuff_vis` 42/44; `rqtexdb` 27 pass/6 fail/1 crash dari 34
case di jsonl (tugas menyebut 26/34 — selisih 1 mungkin sudah
verified dari grup lain, cek ledger saat apply); `rw2` 77/77
bersih, jangan disentuh isinya.

Edit slice ini HANYA: diag 0-klaim di
`device-test/native/tests/test_rw2.cpp` (BuildSource split) +
`test_wave15_rw.cpp` (dot basis) + file ini. Source fix di
bawah dicatat sebagai proposal untuk integrator (worker tidak
boleh edit source/file bersama). Tidak ada klaim verified dari
dokumen ini; verified hanya dari pass A/B perangkat.

## 1. rqtexdb: 6 fail = 3 akar source, terbukti simulasi eksak

Simulasi host mengulang sweep persis `textureSizesCase`
(test_wave18.cpp) dan mencocokkan **jumlah failures + firstFail
persis** untuk kelima case aritmetika. Ini bukan tebakan pola:
hipotesis yang salah memberi angka lain (sudah dicoba varian
shift-mask/zero/signed-shift, semua meleset).

### 1a. TextureListing: `AdjustedDim` +1 itu salah (3 simbol)

`source/game/Renderer/TextureListing.cpp`: quirk
`raw > 1 ? raw + 1 : 1` (komentar "csinc") terbukti keliru.
Orig = clamp biasa `max(raw, 1)`:

- GetTotalSize: failures 1869/5184, firstFail orig=8 rev=12
  (= f=0x1401, w=0, h=2, mipChain=0: 1x2x4 vs 1x3x4) ✔ eksak
- GetMipCount: 378/5184, firstFail orig=8 rev=9
  (= w=0, h=255, mipChain=1) ✔ eksak
- GetMipSize: 5652/25920, firstFail orig=8 rev=12 ✔ eksak

Fix integrator (satu baris + komentar): `AdjustedDim(raw)`
menjadi `raw > 1 ? raw : 1`. `BlockDim`/cabang PVR tidak
berubah — dengan adjusted=max(raw,1) mereka menyusut jadi
clamp format biasa (DXT min 4, PVR4 min 8, PVR2 min 16x8),
konsisten. Hapus klaim quirk +1 di header komentar file.
Pool: `GetTotalSize`, `GetMipCount`, `GetMipSize` (3 simbol).
`GetRLESegSize`/`GetRQFormat` sudah pass, jangan disentuh.

### 1b. RQTexture mip: clamp bertanda, shift ter-mask (2 simbol)

`source/game/Renderer/RQTexture.cpp` `GetMipDimensions` +
`GetMipSize`: rev `MaxU(width >> mip, 1)` unsigned. Orig =
shift unsigned ter-mask 5 bit (lsr w) lalu clamp **signed**:
`max((int32)(width >> (mip & 31)), 1)`.

- GetMipDimensions: 2688/56448, firstFail h orig=1
  rev=-2147483648 (= fmt=-2, w=0, h=0x80000000, mip=0) ✔ eksak
- GetMipSize: 1658/28224, firstFail orig=4 rev=0
  (= fmt=0, w=0, h=0x80000000, mip=0) ✔ eksak

Fix integrator: di kedua fungsi ganti
`MaxU(width >> mip, 1)` → `(uint32)MaxS(width >> (mip & 31), 1)`
(begitu juga height; `MaxS` sudah ada di TU yang sama).
Mask `& 31` wajib eksplisit: tanpa itu shift >=32 UB di C++
dan hasil rev bergantung compiler, padahal orig ter-mask
(terbukti dari hitungan: varian shift-zero memberi 1344/981,
bukan 2688/1658). `GetMipOffset` pass — jangan disentuh.
Pool: `GetMipDimensions`, `GetMipSize` (2 simbol).

### 1c. ES2Shader ctor: pixelShader = 0, bukan -1 (1 simbol)

`source/game/Renderer/ES2Shader.cpp:172-174`: rev
`pixelShader(0xFFFFFFFFu)`, orig 0 (failures 1/5, satu-satunya
diff; bonesLocation=-1, vertexShader=fullProgram=0 sudah
cocok). Fix: `pixelShader(0)` + perbaiki komentar TERAMATI
yang mengklaim -1. Pool: `_ZN9ES2ShaderC2Ev` (C1 alias weak
yang sama).

### 1d. BuildSource crash signal 6: varian diag terpasang

`shader_source_bindings_build_source` abort di sweep penuh
(caps memset 0/1 x {0, ~0, 32 single-bit, 300 random});
bit/caps penyebab tidak terbaca. Varian 0-klaim baru di
`test_rw2.cpp`, grup `rqtexdb`: `b60_buildsrc_s0` (caps0,
flags0), `s1` (caps0, bit0-15), `s2` (caps0, bit16-31),
`s3` (caps1, bit0-15), `s4` (caps0, combo padat), breadcrumb
stderr `b60crumb ... flags=0x...` ter-flush sebelum tiap
panggilan, caps/bones disimpan-dipulihkan. Jalankan grup
rqtexdb; stage crash + crumb terakhir menamai input abort.
Jangan klaim simbolnya di diag (veto vs case wave18).

## 2. rwstuff_vis: dot fail + pensiun duplikat w19_c

Dua case fail, akar sama: `plugin_accessors_dot_camera`
95/214 (first orig=-70.7254333 rev=-38.6119385) dan agregat
duplikat `plugin_accessors_w19_c` 185/217 firstFail identik.
Tiga simbol lain w19_c (SetAtomicRenderCallback, SetAlphaCB,
GetDistanceSquaredFromCamera) lulus case individualnya —
persis risiko veto yang dipetakan batch59-next.

- **Pensiun (integrator, test_wave19.cpp):** pensiunkan klaim
  `plugin_accessors_w19_c` (4 simbol) — agregat murni
  duplikat case individual wave18, bukan menyembunyikan fail
  unik (dot tetap fail di case individualnya). Jangan apply
  agregat memuat w19_c + individual sebelum pensiun.
- **Varian diag terpasang** di `test_wave15_rw.cpp`, grup
  `rwstuff_vis`, 0-klaim: `b60_dot_basis` — basis sumbu
  eksak (right/up/at integer kecil, 2 varian termasuk
  permutasi/tanda agar lane-swap tidak tersembunyi), 21
  flag-set per cabang body rev (0x0C/0x30/0x24/0x8000/
  0x100/0x200/0x300 + combo sweep lama), label check
  `v/flags/orig/rev` sehingga firstFail menamai cabang yang
  divergen. Dari situ putuskan fix source
  `VisibilityPlugins.cpp:GetDotProductWithCameraVector`
  (kandidat: polaritas 0x24 batch36, skala 0x8000, atau
  syarat tanda s4 0x300) — BELUM TERBUKTI sebelum diag jalan,
  jangan ubah source dari tebakan.
- Pool: 1 simbol dot; pensiun membuka 3 simbol individual
  dari veto.

## 3. renderware 4/51: komposisi triase (195 simbol)

| kelas | case | simbol | catatan |
|---|---:|---:|---|
| pass | 4 | 9 | brw2_im2d, brw2_emushader, brw5_rqtexture_d0, brw5_texturecompare |
| setup gate | 14 | 70 | di bawah |
| fail log/model | 18 | 61 | log beda 13 case, model hilang 2, model absen 2, mutasi 1 |
| crash sig11 | 15 | 55 | di bawah |

Setup gate per stage (batch2-5: #3=PLT real-fn GOT,
#4=glob overlap/revName, #5=glob GOT, #6=sink GOT;
batch1 brw_*: #3=overlap, #4=glob GOT, #5=sink):
#4 batch2/3/4 = 6 case/37 simbol (brw2_plant, brw2_texdb 11,
brw2_misc, brw3_ba, brw3_matfx, brw4_texdb_world_node) —
cluster setup terbesar, satu akar descriptor glob
(overlap atau revName tak resolve) per file; #6 sink GOT
2 case/9 (brw2_es2, brw3_texdb); brw_* overlap+sink
5 case/24; brw4_graphics_thread #3 PLT 2 simbol.
Case-case ini belum pernah mencapai entry — perbaiki
descriptor di file batch masing-masing (di luar izin slice
ini), bukan adapter baru. Prioritas: #4 dulu (37 simbol
terblokir sebelum entry, kemungkinan satu pola descriptor).

Crash 15 case/55 simbol, semua signal 11, terkonsentrasi:
brw3_world 7, brw3_native 6, brw2_sprite 5, brw_es2shader 5,
brw3_emu/buildrq 4+4, brw4_emu_rq 4, brw_misc 4,
brw4_barstate 3, brw_es2texture 3, brw_rq_draw 3,
brw2_node 2, brw4_chase_heap 2, brw_rq_shader_texture 2,
brw4_clump 1. Ini agregat multi-simbol: 1 crash menahan
semua simbol case-nya. Urutan: split per-entry case crash
terbesar dulu (pola varian mode hud/vehicle/ped; di file
batch pemilik case, bukan di slice ini) sebelum triase isi —
tanpa split, tidak terbaca entry mana yang fault, orig atau
rev. Keluarga dominan: world/native stream, sprite/raster
GL, ES2 shader/texture lifecycle, RQ command handler —
state GL/EGL hidup, seed simetris wajib, jangan mask lane.

Fail log/model 18 case: log beda @0 pada 10 case brw_*
(renderstate, baintogl, emu_target, im3d, emushader,
texturedb, lights x2, p2vector, lighting_callbacks) —
diff di baris pertama = seed/globals awal beda, bukan entry
dalam; baca pasangan orig/rev baris @0 per case sebelum
mengubah model. Sisanya terukur per case: brw2_emu log@19
RenderQueueFlush, brw3_image log@3 StreamWriteInt32,
brw4_plant log@0 GetColModel, brw5_buildshader patch
memmove n=1 vs 21, brw2_handles model hilang emu_glDisable,
brw5_checkerror mutasi-reentransi mode=2, model absen
brw2_wrapped/brw2_p2 ("asing" — sink asing terpanggil).

## 4. Urutan nilai batch60

1. **Source fix rqtexdb 1a+1b+1c** (integrator, 3 file
   source): pool 6 simbol, bukti simulasi eksak; rerun
   rqtexdb saja. Risiko rendah, tidak menyentuh case pass.
2. **Pensiun w19_c** + rerun rwstuff_vis (termasuk diag
   b60_dot_basis): pool 3 dari veto + diagnosis 1 dot.
3. **Diag BuildSource** ikut rerun rqtexdb langkah 1:
   lokalisasi abort sebelum fix apa pun.
4. **Setup #4 descriptor** renderware (37 simbol) lalu
   sink/overlap (33): membuka entry untuk pertama kali.
5. **Split per-entry crash** brw3_world/native/sprite/
   es2shader (23 simbol) sebelum triase GL lifecycle.
6. **Log @0 brw_*** (seed/globals) per case.

Yang tidak boleh: adapter baru untuk simbol terklaim;
klaim simbol di diag 0-klaim; apply agregat w19_c+individual;
mengutip pool sebagai kenaikan pasti; ubah GetMipOffset/
GetRLESegSize/GetRQFormat yang sudah pass.

## Verifikasi slice ini

Host: `g++ -std=c++17 -fsyntax-only` lolos untuk
`test_rw2.cpp` dan `test_wave15_rw.cpp` sesudah edit diag.
Simulasi aritmetika rqtexdb dihitung dari sweep test_wave18
persis (angka di §1). Tanpa perangkat, tanpa commit, tanpa
edit file bersama/source/samptest.
