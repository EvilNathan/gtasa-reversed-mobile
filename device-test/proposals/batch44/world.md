# Batch44 WORLD — artefak pointer quadtree wa01 + diag gate IPL

HEAD `fada80a`, verified 14.679/18.265. Host saja, tanpa
commit/push/ADB. Bukti: rerun batch43 (batch2world 7/19/14,
batch3world 2/11/25, batch4world 2/16/46, batch5world 2/2/5,
world_postfx 7/9/3, wave23 0/7/3) + audit statis ELF
`device-test/build/lib/arm64-v8a/{libGTASA,libdtrev}.so`.
Label: TERAMATI / INFERENSI / BELUM TERBUKTI.

## Fix terbukti: ms_pQuadTree tak dinormalisasi (6 case wave23)

TERAMATI: 6 dari 7 fail wave23 (sector_request,
loaded_vehicles, big_cop, initial, zone_peds,
renderer_target) firstFail identik
`state (first diff @951759: orig=60 rev=a0)`.
Hitung offset capture wa01 dari sumber (arena 11.648 +
66 chunk pg berurutan): @951759 = byte pertama chunk
`_ZN9CIplStore12ms_pQuadTreeE`. Isinya pointer ke
`treeBuf[side]` lokal statik `uint8_t[2][0x40]` di
seedIpl — stride antar sisi persis 0x40 = selisih
0xa0-0x60. Kelas artefak yang sama dengan g_poolHdr
batch35, tapi buffer ini tidak masuk daftar range
normalize() capture.

Fix test_wave23.cpp: treeBuf jadi `g_treeBuf[2][0x40]`
namespace wa01 + range normalize per sisi
`range(g_treeBuf[sd], 0x40, 0xC00000)`.
Estimasi: 6 case lolos lapis state ini; apakah langsung
pass BELUM TERBUKTI (diff berikut di belakang @951759
belum terlihat, failures per case 4-18 semua bisa berasal
dari artefak yang sama karena tiap trial state memuatnya).

Sisa wave23: render_links diff @538827 = chunk
ms_rwObjectInstances+0x40 (m_firstFreeLink.m_pNext),
orig=00 rev=18. Disasm orig AddEntity 0x398CE4 TERAMATI
meng-unlink link bebas pertama persis seperti rev
(str x9,[x8+0x10] dengan x8=m_pPrev=firstFree), jadi
seharusnya dua sisi store[1] ternormalisasi 0x500018.
Akar BELUM TERBUKTI; jangan ubah badan/seed sebelum
diag ret linkIdx per trial terbaca. Crash wa01_ipl /
instance_delete / occluder belum terlokalisasi sisi/tahap.

## Gate IPL strncasecmp: audit host bersih, diag ditambah

TERAMATI rerun batch43: 5 case CIplStore grup2
checks=4 firstFail `strncasecmp` (diagnostik batch43
bekerja). Audit relokasi host: slot JUMP_SLOT
strncasecmp ADA dua sisi (orig GOT 0x843be0, rev
0x3d77d48), rev IplStore.cpp memang memanggilnya
(baris 718/730), jadi found<1 tidak terjelaskan dari
ELF host; sisa kandidat patch-apply gagal / slot orig
null / target — BELUM TERBUKTI mana.

Fix test_batch4_world.cpp: msg gate sink kini
`sink=<nama> found=<o>,<r> patch=<n> null=<n> target=<n>`
untuk sink pertama yang membalik ok (atribusi per-sink,
bukan kumulatif). Rerun berikut menamai sebabnya;
belum ada perubahan perilaku gate.

## Cluster crash terbesar, belum difix (akar belum terbukti)

- b3 Interior furnish/place 23 crash + timeout
  SetupShopPeds; InteriorGroup Exit/SetupHousePeds pass.
  Sink Place*/GetFurniture terbukti GOT dua sisi (audit
  relokasi), self fab1 ter-seed Interior_c (box fab2,
  tiles inline 0x90, list 0x78 kosong, numGotoPts/
  numInteriorInfos 0, m_pInteriorGroup null). Crash di
  badan/callee direct-bl; sisi+tahap tidak ada di jsonl.
- b4 streaming grup1 23 crash, grup5 clouds/coronas/
  mirrors/postfx 16 crash, grup0 FurnishShop/
  Shop_FurnishAisles timeout sesudah gate sink batch43
  terbuka (Update/SetupPeds kini crash badan).
- b2 crash 14, fail log/state 19 (hash state + model
  hilang campuran); postfx ms_imf @89 orig=00 rev=c8
  tetap (2 case), font/credits/postfx diff badan.

Jangan seeding membabi buta: perlu diag sisi crash +
tahap script di jsonl (framework, di luar slice ini)
atau trial pemisah per cluster.

## Verifikasi host

Syntax-check hijau:
`aarch64-linux-android26-clang++ -std=c++17 -fsyntax-only
-Idevice-test/native` test_wave23.cpp +
test_batch4_world.cpp. Verified tidak naik dari file
ini; kenaikan hanya rerun A/B perangkat + veto.
Estimasi pool: +6 case wave23 lolos lapis artefak
(INFERENSI sebagian pass), 5 case IPL menunggu diag.
