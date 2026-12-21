# Batch46 WORLD — guard recorder, sentinel streaming, strlen gate, roadsign global, quad[4]

HEAD `1709a74`, verified 14.983/18.265. Host saja, tanpa
commit/push/ADB. Bukti: jsonl batch45
(`~/workspace/gtasa-results/2026-12-21-batch45/`:
batch2world 7/40 pass, batch3world 4/39, batch4world
3/66, batch5world 3/9, wave23 7/10, world_postfx 7/19)
+ audit source/seed. Label TERAMATI / INFERENSI /
BELUM TERBUKTI.

## 1. Recorder re-entrancy (TERAMATI pola, INFERENSI cluster)

`recCore` batch2/3/4/5_world menjalankan handler +
membangun log/snap TANPA `g_inRecorder=true` (hanya
`out()` di akhir yang di-guard; `recVirt` justru benar).
Panggilan libc eksplisit TU test di dalam handler
(memset matIdentity, memcpy matattach/matctor/matcopy/
getipldef, strchr/strlen loadline2) dan snap/hashNorm
re-enter recorder seolah klaim memanggilnya: log ekstra,
count naik, dan untuk handler sin_/cos_/atan2_/log_/
ldexp_ yang memanggil `std::sin(float)` dkk = PLT
sinf/cosf/atan2f yang sedang ter-patch ke recorder itu
sendiri → rekursi tak berujung → stack overflow.
Korelasi batch45: grup dengan sink sinf/cosf crash
massal (batch4 markers PlaceMarker/Set, clouds,
coronas, postfx, mirrors; batch2 marker_render,
postfx_fog, store_rt_shadow).

Fix: guard `g_inRecorder=true` selama handler+log di
recCore (restore sebelum maybeMutate, semantik mutasi
tetap); callback literal handler (clumpcb/geomcb/
forallmatching) menyalakan recorder lagi hanya selama
callback berjalan; handler math memakai versi double
(PLT sin/cos/atan2/log/ldexp, bukan sink sinf dkk;
hasil cast float, kedua sisi handler yang sama).

## 2. Gate IPL strncasecmp found=0,0 (TERAMATI mekanisme)

Daftar luar-klaim recInt batch4/5 tidak memuat
`strcpy_`/`strlen_` (proposal batch45 mengklaim sudah
ditambah, ternyata belum). Sesudah sink `strlen`
ter-patch (urutan sinks2: …strchr, strlen,
strncasecmp, strncmp, strrchr), konstruksi
`std::string(sd.name)` di setup memakai strlen PLT TU
test → recorder luar-klaim return 0 → nama berpanjang
0 → findGotSlots("") kosong dua sisi. Itu akar
`found=0,0`, bukan scan dynsym. Tanpa `strcpy_` nyata,
seed string (fab19, ms_files, SPECIAL/PLAYER) juga
tidak tersalin. Fix: tambah keduanya ke daftar
luar-klaim batch4/5. Estimasi: 5 case IPL batch4 lolos
gate; case streaming batch4/5 yang want/absent-nya
dibangun sesudah patch strlen ikut sembuh lapis ini.

## 3. Sentinel list streaming salah (TERAMATI)

Seed batch4/5 menjadikan model 0/1 sentinel loaded dan
2/3 sentinel requested sambil berbagi node 7: rantai
requested 2→7→1 tidak pernah mencapai end=3, lanjut ke
next=-1 (`info[-1]`) → RemoveModel(-1)/deref sebelum
array. Sentinel asli = 4 entri terakhir array
26312..26315 dari 26316 (seed wave23 yang pass).
Fix batch4/5: loaded 26312→7→26313 (varian 7
requested), requested 26314→2→26315, model 0/1/3/20001
di luar list. Batch3: gdStream tidak punya global
end/requested sama sekali (null/sisa) dan sentinel
info0/info1; ditambah 3 global di indeks 15..17 +
sentinel 26312..26315, model 7 varian di requested,
20001 di luar list. Estimasi INFERENSI: 23 case
streaming batch4 + 4 batch5 + RemoveModel/
RemoveBigBuildings batch3 berhenti crash di list
(badan hilir belum terlihat, bukan jaminan pass).

## 4. Roadsign pLockedCharsetRaster global salah (TERAMATI)

gd batch2 revName menunjuk
`rev__ZN12_GLOBAL__N_120pLockedCharsetRasterE` =
pLocked milik CarPlate (0xCC7EC8), sedangkan roadsign
asm `_ZL20pLockedCharsetRaster` 0xCC7EE8
(`rev__ZL20…`, dua simbol berbeda di libdtrev). Seed
menulis global yang salah → rev membaca null →
RwRasterDestroy, orig RwRasterUnlock (log @2).
Fix 2 kemunculan revName. Estimasi: b2_create_
roadsign_texture + b2_setup_roadsign_atomic lolos
lapis ini.

## 5. ms_imf quad[4..5] (TERAMATI diff)

postfx_imf + w21_postfx_states diff @252 = 0xFC =
quad[4].x: pattern seed utuh di orig, rev loop
Initialize i<6 menolkan quad[4..5]. Orig hanya
quad[0..3]. Fix source/game/Renderer/PostEffects.cpp
loop i<4. Estimasi: 2 case postfx lolos lapis diff
ini (sisa diff states BELUM TERBUKTI).

## 6. wave23 ent vtable + diag render_links

- g_ent[0] null: panggilan virtual entitas
  (CreateRwObject di InstanceLoadedModelsInSectorList,
  area cocok + rw null) deref vtable null → crash
  instance_delete. Fix: vtable palsu 64 slot
  fakeEntVirt return nullptr, di-seed ke semua g_ent.
  Occluder crash mungkin ikut/tidak (BELUM TERBUKTI,
  tahap crash belum terlokalisasi).
- render_links: orig firstFree.m_pNext tetap store0
  sesudah AddEntity, rev store1 (ret 10 vs 11). Akar
  BELUM TERBUKTI (rev cocok disasm menurut batch45);
  diag ret trial add-entity kini terkemas base100:
  r, firstFree.next, first.next, store0.next, m_pStore
  (0 null, 1..16 store, 20..23 sentinel, 99 lain)
  untuk membedakan tidak-unlink vs m_pStore maju.

## Belum difix

- batch3 place group crash (PlaceFurniture/Object/
  OnWall/InCorner, tanpa memset/sinf), kitchen
  signal 6, lounge_tv/furnish_lounge crash,
  setup_shop_peds timeout.
- batch2 sisa crash/fail log-state (shadowcamera_dtor,
  furniture_init, setup_back_buffer, find_closest,
  unfurnish, interior_exit, update_office_peds, glass/
  specialfx hash, draw_border/get_bounding_box/
  generate_panes ptrTag stack vs fab/dso).
- batch4 shadows cast crash, interior Update/SetupPeds
  crash, FurnishShop/Aisles fail.
- world_postfx sprite/font/credits/postfx diff badan
  (@52..108, credits 320 vs 240, postfx 6 vs 4),
  crash sprite_draw_b/postfx_filters/roadsign_plate.

## Verifikasi host

Syntax-check hijau aarch64-linux-android26-clang++
-std=c++17: test_batch2/3/4/5_world.cpp,
test_wave23.cpp (-Idevice-test/native),
source/game/Renderer/PostEffects.cpp (-Isource).
Verified tidak naik dari file ini; kenaikan hanya
rerun A/B perangkat + veto. Estimasi pool INFERENSI:
cluster crash sinf/memset-recorder + streaming
sentinel + gate IPL berubah jadi fail/pass yang bisa
didiagnosis; roadsign 2 + postfx ms_imf 2 case
berpotensi pass penuh.
