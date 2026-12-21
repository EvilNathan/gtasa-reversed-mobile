# Batch43 WORLD-TRIAGE — gate/setup world (host)

HEAD `78365c3`, verified 14.496/18.265. Host saja, tanpa
commit/push/ADB. Bukti: arsip `gtasa-results` (termasuk rerun
koordinator `2026-12-21-batch43`: batch4world 2/66 pass,
world_postfx 5/19, batch3world 2/39, batch2world 6/40) +
audit statis ELF `device-test/build/lib/arm64-v8a/libGTASA.so`
+ `libdtrev.so` (dynsym + relokasi GOT JUMP_SLOT/GLOB_DAT)
atas semua tabel GDesc/sink `test_batch*_world.cpp`.
Label: TERAMATI / INFERENSI / BELUM TERBUKTI.

## Gate yang terbukti dan sudah difix di tree (BELUM rerun)

1. **b4 grup0 sink gate (4 case, checks=4)** — TERAMATI rerun
   batch43: Update/SetupPeds/FurnishShop/Shop_FurnishAisles
   gagal `b4 setup ...` tahap sink. Akar: sinks0 memuat 5
   sink Interior tile (GetNumEmptyTiles/GetRandomTile/
   GetTileCentre/GetTileStatus/SetTilesStatus) yang di rev
   direct-bl/inline satu TU `Interior.cpp` — tidak ada slot
   GOT `rev_<nama>` maupun nama plain di libdtrev (audit
   relokasi), jadi `found[1]<1` selalu. Fix pola batch37
   CrossProduct: kelima sink keluar recorder (callee jalan
   asli dua sisi, oracle state), want/mut FurnishShop pindah
   SetTilesStatus -> GetFurniture (FurnitureManager TU lain,
   GOT dua sisi; jangkauan want di closure BELUM TERBUKTI).
   Sink Interior lain di sinks0 (AddGotoPt dll) terbukti
   PLT di rev (disassembly Shop_FurnishAisles rev:
   `bl rev__ZN10Interior_c9AddGotoPtEiiff@plt`), tetap sink.
2. **postfx/wave23 sprite gate (5 case, checks=1)** —
   TERAMATI: `sprite_buffered` + 4 case `w23_wa03_sprite_*`
   gagal `_ZL18nSpriteBufferIndex`. Akar: statik TU orig
   tidak ter-ekspor libGTASA.so (`nm -D` absen; `rev__ZL...`
   ada di libdtrev), jadi `gpair` sisi orig selalu null.
   Fix: `gpairAt` orig by-address via anchor TheCamera
   0xBBA8D0 (pola addAt wa01) untuk `_ZL18nSpriteBufferIndex`
   0xD20710 dan `_ZL5verts` 0xD20714 (alamat dari komentar
   `source/game/Renderer/Sprite.cpp:88-89`), di
   test_wave18.cpp + test_wave23.cpp (namespace wa03).
3. **b2_render_mirror_buffer setup gate (checks=2)** —
   TERAMATI rerun batch43 + audit: entri `_ZL12MirrorVertex`
   size 144 overlap `TempVertexBuffer@0xCFE6F8`
   (0xCFE688+144 > 0xCFE6F8) dan melebihi simbol rev 0x70.
   MirrorVertex = 4x RwIm2DVertex 0x1C = 112. Fix size 112.
4. **snapSize > size meracuni hash state b4/b5** — TERAMATI
   audit: 22 entri gd b4/b5 snapSize melebihi size simbol
   dua sisi (mis. m_CurrentColours 0xdc snap 0x100,
   m_TranslationArray 0x18c snap 0x400, Players 0x3b0 snap
   0x400, HudColour 0x40 snap 0x100, ms_imf 0x160 snap
   0x200). `snap()` meng-hash global tetangga yang layout-nya
   beda orig/rev dan tidak di-seed -> log beda semu di state
   hash. Fix: clamp snap ke size di `snap()` b4+b5.
5. **desc size > ukuran simbol rev (memset/snap overrun
   tetangga rev)** — TERAMATI audit dynsym: 53 entri gd0-gd5
   b4 + 14 entri gd1 b5 (bool/int semantik ber-padding slot
   orig: ms_bEnableRequestListPurge 2->1, NumCoronas 8->4,
   MirrorIndex 0x18->0xc, HudColour 0x47->0x40,
   ScriptsForBrains 0x57c->0x578, ms_linkedUpgrades
   0x80->0x7c, dll). Fix: size+snap = ukuran simbol rev,
   prinsip yang sudah dinyatakan komentar gd0 batch34.
   Sesudah fix audit ulang: 0 problem GDesc (addr/overlap/
   GOT/resolve) di batch/batch2/batch3/batch4/batch5 world;
   sisa 6 SinkDesc Interior tanpa GOT rev tidak ada di
   sink-list mana pun (hanya handler/preset), tidak memgate.

## Gate lama yang sudah terbuka di rerun batch43 (TERAMATI)

- b4 ms_imageSizes (27 case) / entityAreaCode (5) /
  ms_colourTop (16) gate batch34: hilang. Grup1 streaming
  23 case kini crash badan, grup5 clouds/coronas/mirrors/
  postfx 16 crash, grup3/4 shadows/markers fail log badan,
  2 pass. Jadi fix batch35-37 bekerja; lapis berikut crash/
  log, bukan gate global.
- b5 setup gate lama (GetDiscInDrive dll checks=2) belum
  rerun di batch43; audit statis gd1/sinksStream5 bersih
  (resolve/overlap/GOT), INFERENSI gate sudah terbuka.

## Belum terbukti / lapis berikut

- **b4 IPL 5 case setup checks=4** (LoadIpl/SetupRelatedIpls/
  LoadIpls/EnsureIplsAreInMemory/LoadAllRemainingIpls):
  audit statis sinks2 bersih (GOT dua sisi + target orig
  cocok), akar belum terbukti. Ditambah diagnostik
  `sink=<nama>` di firstFail setup b4 agar rerun berikut
  menamai sink yang gagal (found/target/patch).
- **Crash badan massal**: b4 streaming 23 + grup5 16,
  b3 Interior furnish/place 23 + timeout SetupShopPeds,
  b2 crash 14. Bukan gate setup (checks setup lolos);
  lokalisasi sisi crash (orig/rev) + tahap script belum ada
  di jsonl (detail crash kosong). Jangan seeding membabi
  buta sebelum diag itu.
- **postfx body diff**: ms_imf @89 orig=00 rev=c8 (2 case),
  font @52 orig=81 rev=00, credits 320 vs 240, postfx 6 vs
  4, w21_postfx_filters pointer beda 32 byte. Badan jalan;
  belum terbukti bug rev vs seed, triase dari rerun sesudah
  gate sprite terbuka.
- wave23 wa01 state diff @951727 batch34 = lane pointer
  ms_pBuildingPool artefak 0x20 yang sudah difix normalize
  batch35; wave23 belum rerun di batch43 saat tulisan ini.

## Verifikasi host

Compile-check TU diubah hijau:
`aarch64-linux-android26-clang++ -std=c++17 -fsyntax-only`
test_batch2_world, test_batch4_world, test_batch5_world,
test_wave18, test_wave23. Verified tidak naik dari file
ini; kenaikan hanya dari rerun A/B perangkat + veto.
Estimasi pool gate yang dibuka fix di atas: 4+5+1 case
langsung, plus hash-state b4/b5 yang tidak lagi semu di
semua case grup gd1/gd4/gd5 — INFERENSI +10-30 sesudah
rerun, crash badan tetap penahan terbesar.
