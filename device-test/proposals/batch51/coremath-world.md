# Batch51 COREMATH/WORLD — proposal rerun

HEAD awal `004e8bc`, verified awal **15345/18265**.
Input batch50: batch3world 21/39, wave23 9/10,
batch2_coremath 2/9, batch3_coremath 1/8, batch4_coremath 1/9.
Tanpa commit/push/perangkat/file bersama dari slice ini.
Verified hanya naik sesudah rerun A/B + veto integrator.

## Fix source (TERAMATI disasm/A/B, belum verified)

1. `Interior.cpp::Shop_PlaceEdgeUnits` 0x536938: csinc
   `w24,w9,w8,ne` = diff!=1 ? w9(=roll+2) : w8+1.
   Batch50 salah baca csinc (+1 kedua cabang). Kini
   diff==1→roll+1, lain→roll+2. Akar shop_edge_units
   (orig ret3 vs rev 4 placement) + shop_furnish_edges.
2. `Interior.cpp::Kitchen_FurnishEdges` 0x532554: rand
   tanpa syarat sebelum cek leftCorner (cbz sesudah
   rand). Akar kitchen_edges/furnish_kitchen rand ekstra
   orig saat corner null (varian).
3. `Interior.cpp::PlaceFurniture/PlaceObject`: finalMat
   default+assign, bukan copy-init. A/B orig
   CMatrixAssign sesudah MatrixMulMatrix, rev langsung
   CMatrixDtor/ListRemoveHead. Akar place_furniture/
   place_object/place_on_wall/place_in_corner.
4. `Glass.cpp::CarWindscreenShatters`: vertex disalin ke
   lokal sebelum `mat * v`. A/B orig MatrixMulVector
   arg stack, rev referensi verts (F12).
5. `Streaming.cpp::CStreamingInfo::RemoveFromList`
   0x391184: aritmetika array langsung tanpa cek -1
   (prev=-1 menulis base-0x14, quirk orig). Rev lama
   GetPrev() null-deref crash delete_behind_camera.

## Fix oracle/fixture test

- `test_wave23.cpp`: `Cfg::List.ents[6]`→`[7]`. Daftar
  6 entitas menulis terminator ke ents[6], menimpa kind
  list berikut; seedLists membaca kind/idx sebagai
  entitas (`g_ent[204]`) → orig fault=0x40
  instance_delete. TERAMATI dari layout struct+loop.
- `test_batch3_world.cpp`
  - Handler onwall tulis out selalu: FurnishBedroom orig
    membaca dir/along stack tak terinit sesudah
    PlaceOnWall null (disasm 0x52ED74; A/B varian
    wall=124/asing). UB fixture.
  - Preset AddNodeToNewInterior 0x20003→0x2003 agar ret
    node tak ditag `asing` (setup_paths absent violated,
    log kedua sisi sama).
  - kRemoveBig: seed modelInfoPtrs[20001]=fab13
    (seedStream hanya 0..19999; null → crash kedua sisi
    sesudah Virt9 remove_big_buildings).
  - globdiff: lane global beda + offset kata pertama di
    pesan log-beda (triage hash aGlassPanes glass yang
    fabdiff tak namai).
- `test_batch2_coremath.cpp`
  - Direct CallOffChaseSectorListPeds: list=fab13→node12
    →ped2. Lama list=fab12 (node) membuat entitas=VT
    (GetPedsGroup VT+0 orig, rev skip scanCode VT).
  - Want misc scorched: `WorldReplaceScorched`→
    `WorldReplaceNormalLightsWithScorched` (nama sink
    nyata; want lama tak pernah match).
  - Seed fallen cars: bit 0x20 +0x67 CLEAR (batch50
    disasm teleport bila clear; seed lama set bit →
    VIRT@120 tak terpanggil).

## Case baru / dipensiunkan

- Case DT_TEST baru: tidak ada.
- Want dipensiunkan: `WorldReplaceScorched` (mustahil
  match). Bukan verified.

## BELUM TERBUKTI / sisa

- batch3world: glass collision/bullet/explosion/break
  hash aGlassPanes beda sebelum rand pertama
  GeneratePanes (globdiff baru untuk triage rerun);
  furnish_lounge crash utuh sig11.
- batch2_coremath: d0 state F7+0x18, init sig6,
  renderer both-crash GetObjectsInFrustum, physical
  soft Multiply3x3/moveSpeed.
- batch3_coremath: renderer/entity/loaders/playercam
  both-crash + want sesudah crash; world shutdown
  GetPedsGroup vs CanBeDeleted di akhir log raksasa;
  physical operator new; firerope AddParticle vector +
  crash sesudah FxSystem Play.
- batch4_coremath: cam/camdw/camera/worldphys/player/
  loaders/render both-crash/logdiff awal; firerope
  FindPlayerVehicle vs FindPlayerPed. Belum diedit:
  perlu split per simbol/fixture valid, bukan fix
  spekulatif.

## Syntax-check host (TERAMATI)

NDK 27.3.13750724 `aarch64-linux-android21-clang++ -O2
-std=c++17 -fPIC -fsyntax-only`: test_batch2_coremath,
test_batch3_world, test_wave23 (`-Idevice-test/native`)
exit 0; Interior/Glass/Streaming.cpp (`-Isource`)
exit 0 (warning offsetof lama saja).

## Rerun disarankan

`batch2_coremath`, `batch3_coremath`, `batch4_coremath`,
`batch3world`, `wave23`.
