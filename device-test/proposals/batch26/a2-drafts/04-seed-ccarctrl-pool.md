# Draft S7 langkah 3a — seed satu lane CCarCtrl: pool kendaraan/ped + node path

**Status: DRAFT, BELUM DITERAPKAN.** Worker batch26, HEAD `8ca9e6d`.
Tidak ada adapter/source diubah. Sumber: `batch24/remaining-queue.md`
§S7 + `batch21/a2-hud-platform-rw.md` §2.2.2/§4 langkah 3/§5.
Target: 29 CCarCtrl kelas-A `test_wave17.cpp`
(`wave17_platform01_carctrl`) yang ikut run wave17–19 dan belum
ada yang lulus; tidak ada varian baru untuknya sampai draft ini.

## Pemicu aktivasi

1. Run `_w` platform selesai (42 case) sehingga pola seeding
   source-observed terbukti/tidak di perangkat, **dan**
2. CCarCtrl 29 masih never-pass, atau triase menunjukkan
   chooser/sequence crash di pool/node kosong.

Menempel sebelum `_w` run menumpuk fixture di atas fixture yang
belum terbukti (peringatan remaining-queue §S4, berlaku sama).

## Keadaan di HEAD ini (TERAMATI, baca kode)

- Klasifikasi proposal platform/01 (dikutip batch21): CCarCtrl 88
  = 29 kelas-A + 51 parsial + 8 tidak. 29 kelas-A pun butuh pool
  kendaraan/ped + node path ter-load yang koheren; spawning/
  steering-physics/loaded-node search di luar fixture.
- Jangkar seed yang sudah ada dan terbukti polanya di file lain:
  - `seedPathFind(pf, scratch)` di `test_wave15_platform.cpp` dan
    salinannya di `test_wave15_save.cpp`: satu region path nyata
    (region 36, x=4/y=4 untuk coors 10,20) dengan 8 node, layout
    CPathFind/CPathNode dari PathFind.h; di save `_w` dipasang ke
    global `_Z8ThePaths` (0x4CA8, seed 118).
  - Pool fabrikasi save `_v`/`_w`: objek pool di aux+0x8000
    (stride 0x20), flags aux+0x8800 (0x80=free), storage bersama
    aux+0x9000, `m_nSize=2`, slot 0 ped/vehicle/object terisi di
    `_w` (flags=0), entity image di +0x9000 (vtable generik,
    posisi 10/20/30, matrix aux+0xB00, modelIndex 400 di +0x32,
    lane col-model +0x5EF=0xFF, health 100 di +0x6AC, ped type 2
    di +0x720), `ms_modelInfoPtrs` seed 120 (16 slot + slot 400
    → fake model info aux+0x8C00, colModel +0x30).
  - `Players[0]` ped palsu + PlayerInFocus pola wave15.
- Offset di atas dikutip dari adapter HEAD ini; worker ini tidak
  memverifikasi ulang ke DWARF. Model sweep 400/407/416/425 di
  bawah adalah usulan batch21 §5, bukan fakta teramati.

## Draft patch (varian baru di wave17; case kelas-A lama utuh)

```cpp
// DRAFT CCarCtrl (test_wave17.cpp, namespace
// wave17_platform01_carctrl), varian per-entry baru saja:
// seedCarCtrlLane(side, sweepModel):
//   // Node path: seedPathFind yang sudah ada, dipasang ke
//   // ThePaths per sisi (pola save _w), region 36.
//   seedPathFind(thePaths[side], scratch[side]);
//   // Pool kendaraan slot 0..3 terisi, pola pool save _w:
//   // storage per slot (BUKAN storage bersama satu image:
//   // chooser membedakan kendaraan), flags=0 (terisi),
//   // m_nSize=4, m_nFreeIndex=0.
//   for slot in 0..3:
//       veh = vehStorage[side] + slot * kVehStride; // stride
//           // dari DWARF/header saat tempel, jangan tebak
//       vtable generik; posisi di region path 36
//           (sekitar coors 10,20, offset per slot);
//       matrix identitas + posisi (pola aux+0xB00 save);
//       modelIndex = sweepModel[slot]; // 400/407/416/425
//       lane col-model 0x5EF=0xFF; health 100;
//   // Pool ped slot 0..1 terisi pola sama (ped type 2),
//   // Players[0] -> ped slot 0 koheren (player-data lane
//   // pola save _w), PlayerInFocus=0.
//   // ms_modelInfoPtrs: slot model sweep -> fake model info
//   // + colModel (pola seed 120 save), save/restore slot asli.
//   // rand() di-seed identik per sisi (pola wave15).
// Satu dimensi sweep per iterasi (model saja; posisi/kecepatan
// tetap) agar fail menunjuk pemicunya. Iterasi kedua hanya bila
// pertama lulus: sweep posisi menjauhi region 36.
// Snapshot dibandingkan: return, self/arg buffer, pool flags +
// entity head tiap slot, ThePaths head. Pointer lane dinormalisasi
// pola wave15 (buffer+offset), bukan dibandingkan mentah.
```

Batas jujur: seed ini menguji chooser/sequence di pool kecil
koheren, bukan spawning/steering-physics penuh dan bukan node
search di peta ter-load. Simbol yang badannya mencapai jalur itu
diharapkan tetap crash/fail dan tetap `reversed`/parsial —
jangan kreditkan pass pool-kecil sebagai perilaku penuh
(preseden tier B/C batch21 §4 langkah 6).

## Yang sengaja tidak di-draft

- Memuat data path/peta asli dari file (gate file hidup).
- Sweep multi-dimensi sekaligus (fail tidak teratribusi).
- Mengubah 29 case kelas-A yang sudah tercatat run-nya; varian
  baru berdampingan, pola `_v`/`_w`.

## Verifikasi wajib sebelum tempel

1. Stride/ukuran entity kendaraan+ped dan offset lane dari
   DWARF/header reversed; cocokkan offset entity image save `_w`
   yang dikutip di atas.
2. Model index sweep sah untuk kelas kendaraan yang dipilih
   chooser (cek badan reversed Choose* sebelum tempel; model
   tidak sah = jalur tolak, bukan jalur pilih).
3. Save/restore semua global yang disentuh (ThePaths, pool
   pointer, Players, ms_modelInfoPtrs) pola kGlobs save.
4. Host build + ctest hijau; case wave17 lama tidak berubah.
5. Notes ledger bila naik: pool fabrikasi 4 kendaraan/2 ped +
   region path 36, bukan state hidup.

## Risiko

Pool koheren sebagian bisa membuka jalur yang deref global hidup
lain (audio, streaming model belum ter-load) → crash baru yang
sebabnya fixture, bukan source. Karena itu satu lane, satu sweep,
dan hasil crash pertama dibaca sebagai peta lane berikutnya,
bukan vonis simbol.
