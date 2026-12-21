# Batch47 WORLD — nGlob batch3, arena bersama wave23, seed streaming penuh, pensiun font_print

HEAD `d24b0ec`, verified 15.039/18.265. Host saja, tanpa
commit/push/ADB/build APK. Bukti: jsonl batch46
(`~/workspace/gtasa-results/2026-12-21-batch46/`:
world_postfx 9/19, wave23 7/10, batch2world 7/40,
batch3world 4/39, batch4world 5/66, batch5world 3/9)
+ disasm orig `libGTASA.so` lokal (llvm-objdump NDK).
Label TERAMATI / INFERENSI / BELUM TERBUKTI.

## 1. batch3 stream: nGlob hardcoded 15, gdStream 18 (TERAMATI)

Batch46 menambah gdStream indeks 15..17
(ms_pEndLoadedList/ms_pStartRequestedList/
ms_pEndRequestedList) dan seedStream menulisnya,
tetapi `nGlob = 15` hardcoded tidak diubah: setup
hanya mendaftarkan 15 global, seed menulis
`glob(side,15..17)` yang null/sisa → crash di seed
sebelum klaim. Itu persis 7 case stream batch3 yang
crash batch46 (add_image, init_image, remove_model,
remove_big_buildings, remove_inappropriate_peds,
delete_behind_camera, delete_not_in_frustum).
Fix: semua hitungan nGlob/nCallee/nSink batch3 dari
`sizeof` array (interior/place/group/glass/stream),
tidak ada lagi angka hardcoded yang bisa basi.
Audit batch2: 17 call setup hardcoded cocok semua
dengan ukuran array-nya (script), tidak diubah.

Seed stream batch3 sekalian dilengkapi:
- Seluruh 26316 entri ms_aInfoForModel diinisialisasi
  seperti seed wave23 yang pass (next/prev/
  nextModelOnCd=-1, cdPosn=i*10, cdSize=1, status=0);
  nol sisa seedAll = next=0/nextModelOnCd=0.
- ms_modelInfoPtrs 1000 → 20000 entri.
- Channel: currentLoading -1 semua kecuali slot0=7,
  status/loadTime/loadSize seperti batch4/5 (nol =
  model 0 dimuat di kedua channel).
- Entri pool bangunan stride 0x60 kini punya vtable
  fabrikasi (sebelumnya hanya base fab; DeleteRwObject
  virtual RemoveBigBuildings deref sampah) dan model
  20001 → 7 (20001 di luar seed mi lama → mi null).

## 2. wave23 seedAll: arena bersama ter-seed sisi rev (TERAMATI)

`seedAll` memanggil seedSide(0) lalu seedSide(1),
padahal arena bersama (g_linkStore, g_node) menyimpan
pointer sentinel/head per-sisi. Run orig karena itu
meng-unlink link store0 lewat sentinel firstFree
REV: firstFree orig tidak maju (diag batch46
render_links orig ffNext=store0, rev=store1).
Disasm orig AddEntity 0x398CE4 TERAMATI meng-unlink
`prev->next = next` (ldp x8,x9,[x0,#8]; str x9,
[x8,#0x10]), jadi badan rev benar dan diff-nya murni
fixture. Fix: seedAll hanya men-seed sisi yang akan
jalan (`seedSide(side)`, `seedIpl(side)`); capture
memang hanya membaca sisi itu. INFERENSI: instance_
delete + occluder crash wave23 mungkin ikut berubah
(node sektor prev menunjuk head sisi rev saat orig
jalan); BELUM TERBUKTI tahap crash keduanya.

## 3. Seed streaming batch4/5 dilengkapi (TERAMATI nol)

- Seluruh array info diinisialisasi seperti wave23
  (di atas) sebelum seed khusus menimpa.
- ms_modelInfoPtrs 1000 → 20000 (model 1000 ter-seed
  status loaded dulu menunjuk mi null persis di batas).
- renderQueue: FlushChannels deref `*renderQueue`
  tanpa cek null, globalnya nol. Kini menunjuk fab18
  sebagai queue (byte 0x3E8=1 melewati Process sink,
  ptr 0x400/0x418/0x420 ke fab20 agar cek flush
  false). Grup tanpa renderQueue di gd aman (globIdx
  guard).
- ms_rwObjectInstances: sentinel + store 16 link di
  fab18+0x800 (nol = GetFirstFreeLink membaca next
  null sebagai link; AddEntity/RenderEntity/
  DeleteRwObjects berjalan di list ini).
- ms_vehiclesLoaded 23×-1, ms_pedsLoaded
  {7,123,290,-1...} (nol = model 0 termuat 23×/8×).
- ms_imageOffsets/Sizes, ms_imageSize, ms_files lsn
  semua slot, channel bufferOffset i*2048 (nol semua
  sebelumnya).

Estimasi INFERENSI: cluster crash streaming batch4
(±22 case) + batch5 (3) + batch3 stream (7) berubah
jadi fail/pass yang bisa didiagnosis; bukan jaminan
pass (badan hilir/pool/txd/quadtree belum terlihat).

## 4. Pensiun font_print kosong, klaim pindah ke wa03_font

`world_postfx/font_print` (test_wave18.cpp) badan
kosong TODO checks=0 fail, mengklaim PrintString/
ProcessCurrentString/PrintChar tanpa menjalankan
apa pun. Dipensiun; ketiga simbol kini direplay
nyata di w23_wa03_font (FontSeed yang sama: PrintString
biasa/`*skip`/kosong, ProcessCurrentString display
1/0, PrintChar A/z/spasi, flush).

Registrasi persis untuk integrator (regen cases.inc,
file bersama tidak disentuh slice ini):
- Hapus baris `{"world_postfx", "font_print", kSyms12575, 3},`
- `{"world_postfx", "w23_wa03_font", kSyms12847, 4}` →
  7 simbol: 4 lama + `_ZN5CFont11PrintStringEffPt`,
  `_ZN5CFont20ProcessCurrentStringEhffPt`,
  `_ZN5CFont9PrintCharEfft`.

## Belum difix (akar belum terbukti)

- batch3 place group crash (PlaceFurniture/Object/
  OnWall/InCorner), kitchen signal 6, lounge_tv/
  furnish_lounge crash, setup_shop_peds timeout,
  glass hash diff satu lane (lane tak teridentifikasi
  dari excerpt firstFail terpotong).
- batch2 crash sisa (shadowcamera_dtor, furniture_init,
  find_closest_interior, store_rt_shadow, marker_render,
  unfurnish, interior_exit, update_office_peds) + fail
  log/hash/ptrTag dominan.
- batch4 interior Update/SetupPeds crash, FurnishShop/
  Aisles timeout, shadows cast crash, markers/clouds/
  coronas/postfx/mirrors crash grup5.
- world_postfx crash sprite_draw_b/postfx_filters/
  roadsign_plate; diff sprite/font/credits (320 vs
  240)/postfx (6 vs 4) badan.
- wave23 instance_delete/occluder crash (lihat §2).

## Verifikasi host

Syntax-check hijau aarch64-linux-android26-clang++
-std=c++17 -Idevice-test/native: test_batch3_world,
test_batch4_world, test_batch5_world, test_wave23,
test_wave18. Tidak ada source reversed yang diubah
slice ini (tidak ada bug badan terbukti disasm;
render_links terbukti fixture). Verified tidak naik
dari file ini; kenaikan hanya rerun A/B perangkat +
veto. Grup rerun: batch3world, batch4world,
batch5world, wave23, world_postfx.
