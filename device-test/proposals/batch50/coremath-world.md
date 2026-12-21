# Batch50 COREMATH/WORLD — proposal rerun

HEAD awal `1e15657`, verified awal **15271/18265**.
Input: `~/workspace/gtasa-results/2026-12-21-batch49/{batch2_coremath,batch3_coremath,batch4_coremath,batch3world,wave23}.jsonl`.
Tidak ada commit/push/run perangkat/file bersama dari slice ini.
Verified hanya naik sesudah rerun A/B perangkat + veto integrator.

## Cluster batch49 (TERAMATI)

- `batch2_coremath`: 1/9 pass, 7 fail, 1 crash (init sig6 utuh).
- `batch3_coremath`: 1/8 pass, 7 fail (both-side crash + want-missing dominan).
- `batch4_coremath`: 1/9 pass, 8 fail (both-side crash + want-missing dominan).
- `batch3world`: 16/39 pass, 22 fail, 1 crash (Interior office/shop/kitchen,
  glass CrossProduct args, streaming want-missing, ptrTag asing).
- `wave23`: 8/10 pass; `w23_wa01_instance_delete` orig crash fault=0x40,
  `w23_wa01_occluder` remove-refs orig crash fault=0.

## Fix source (TERAMATI disasm/A/B, belum verified)

1. `source/game/Core/Interior.cpp`
   - `Office_PlaceDesk` 0x5356C4: koordinat chair dir0 `(x,y+1)`,
     dir1 `(x,y)` (rev lama tertukar dengan mark). Akar 5 case office
     `PlaceFurnitureSink` x2 rev=orig+1.
   - `Shop_PlaceEdgeUnits` 0x53688C: rand selalu sesudah
     `GetNumEmptyTiles>=2` termasuk empty==3; formula length
     empty==3→3, selisih<0→empty, selisih==1→roll, selain itu roll+3.
   - `Shop_FurnishEdges` 0x535E2C: `Shop_GetRandomUnitType` tanpa syarat
     sebelum cek width/depth (3 dinding); loop shelf tidak `return`
     sesudah SetTilesStatus; tail depth>=7 loop dua sisi +
     selalu `SetTilesStatus(3,3,width-6,1,3,0)`.
   - `InteriorGroup_c::ArePathsLoaded` 0x5313DC: tabel corner Gray code —
     x max bit1, z max bit2, y max `bit0 XOR bit1`. Akar SetupPaths
     MatrixMulVector y orig 23.0 vs rev 17.0.
2. `source/game/Renderer/Glass.cpp`: CrossProduct menerima referensi
   kolom matriks langsung (`m.xx`/`m.xz`, `mat.xx`/`mat.xz`), bukan
   temporer stack. Akar 5 case glass/windscreen/break.
3. `source/game/Core/Streaming.cpp`: sector-list impl 0x398E78 —
   `FindPlayerPed(-1)` sekali, deref +0x6F8 tanpa cek null (quirk orig).
4. `source/game/Core/World.cpp`
   - `CallOffChaseForAreaSectorListPeds` 0x511AC8: dua panggilan
     FindPlayerPed terpisah; FindPlayerVehicle tidak dipanggil bila
     sudah chasing ped.
   - `RemoveFallenCars` 0x50CB64: teleport bila byte610==2 dan flag
     0x20 **clear** (rev lama terbalik).
5. `source/game/Core/Renderer.cpp`: camera shift `pos - shift*at`
   (orig fmsub; rev lama `shift*at - pos`, z +0.2 vs orig -0.2).

## Fix oracle/fixture test

- `test_batch3_world.cpp`
  - ptrTag: int32 negatif zero-extended (`0xFFFFFFFC`=-4) ditag integer,
    bukan `asingfffffffc` (shop_counter, furnish_bedroom).
  - Handler MatrixMulMatrix: tulis sret hanya bila x8 di jendela frame
    pemanggil; log `sret=sret` (x8 artefak capture: orig NULL vs rev
    stack). Akar crash rev place-furniture/object/on-wall/in-corner.
  - `seedAll` di dalam crash guard (furnish_lounge crash utuh jadi
    fail bernama; akar crash lounge sendiri BELUM TERBUKTI).
  - `memset` dicabut dari kInteriorSinks: orig Kitchen_FurnishEdges
    memset@plt 128 (0x5323A8), rev zero-store inline; artefak libc,
    isi array dibandingkan via state.
  - Fixture RemoveBigBuildings: pool entry model 7→20001 (rentang TXD)
    agar want RemoveTxd terjangkau.
  - Fixture DeleteBehindCamera: seedInfo model 7 nextIndex valid agar
    want FindPlayerPed terjangkau.
- `test_batch2_coremath.cpp`
  - `gDummyMatrix` 0xBC3808/0x50 didaftarkan ke tabel global agar
    m_pMat sesudah ~CPlaceable ter-tag sama kedua sisi.
  - Want RwRenderStateSet diperbaiki ke format log nyata `(30,`/`(20,`
    (want lama `(int30` tidak akan pernah match — dipensiunkan).
  - Want/absent `GenerateLightsForObject`→`GenerateLightsAffectingObject`
    (label sink nyata; want lama mustahil — dipensiunkan) + seed
    bLightObject byte+0x2B bit4 (disasm 0x4F59F4) agar jalur CObject
    benar-benar terlatih.
  - ReloadPaths: pad tiap seksi ped/car/boat tepat 12 node.
    TERAMATI disasm 0x556344 pathNode hanya reset sesudah 12 node;
    fixture lama membuat header terparse sebagai node dan
    StoreNodeInfoCar tidak pernah terpanggil. Source tidak diubah
    (quirk orig dipertahankan).
  - `abort` ditambah ke exit trap (init sig6 utuh jadi trap bernama).
    Pola sama di `test_batch3/4/5_coremath.cpp`.
- `test_wave23.cpp`
  - RemoveRefsCB: seed CTxdStore ms_pTxdPool valid + m_txdIndex=0.
    TERAMATI disasm RemoveRef 0x6F91C4 deref pool tanpa cek null;
    fixture lama txdIndex=-1 + pool null = orig fault=0.
  - seedArena reseat vtable palsu entitas/modelinfo tiap seed.
    INFERENSI: instance-loaded orig fault=0x40 = slot CreateRwObject
    dari vtable null; slot hanya diisi Fix ctor sehingga case
    sebelumnya dalam proses sama dapat menimpanya; rev lolos karena
    devirtualisasi. Belum terbukti sampai rerun.

## Case baru / dipensiunkan

- Case DT_TEST baru: **tidak ada**. Varian/fixture baru di atas
  melatih simbol yang sama pada case lama.
- Want dipensiunkan (mustahil match, bukan verified): RwRenderStateSet
  `(int30`/`(int20`, GenerateLightsForObject want+absent, memset sink
  interior, sret ptrTag.
- Veto: tidak ada daftar veto di test slice ini (INFERENSI veto
  integrator-side). Case yang kini diharapkan pass bersih A/B siap
  dipensiunkan vetonya oleh integrator sesudah rerun: office/shop/
  kitchen/glass/streaming batch3world, misc/fileloader/renderer
  batch2_coremath, instance_delete/occluder wave23.

## BELUM TERBUKTI / sisa

- batch3_coremath: entity/loaders/playercam both-crash + want sesudah
  titik crash; world shutdown logdiff akhir (GetPedsGroup vs
  CanBeDeleted); physical ProcessShiftSectorList operator new;
  firerope AddParticle vector + crash sesudah FxSystem Play;
  renderer crash sesudah VIRT@144 (shift sign sudah difix).
- batch4_coremath: cam/camdw/camera/worldphys/player/firerope/
  loaders/render both-crash/logdiff awal; belum diedit selain abort
  trap. Perlu split script per simbol/varian fixture valid, bukan
  fix source spekulatif.
- batch2 init sig6: abort trap membuat tahap bernama; akar abort
  sendiri BELUM TERBUKTI.
- batch2 physical ApplySoftCollision: Multiply3x3 ekstra orig +
  moveSpeed beda; akar BELUM TERBUKTI.
- batch3world furnish_lounge crash: guard kini menamai tahap; akar
  BELUM TERBUKTI.
- wave23 instance_delete reseat vtable: INFERENSI, tunggu rerun.

## Syntax-check host (TERAMATI)

NDK 27.3.13750724 `aarch64-linux-android21-clang++ -O2 -std=c++17
-fPIC -fsyntax-only`:

- test_batch2/3/4/5_coremath, test_batch3_world, test_wave23: exit 0
  (`-Idevice-test/native`).
- Interior/Glass/Streaming/World/Renderer.cpp: exit 0, 0 error
  (`-Isource`; warning offsetof lama saja).

## Rerun disarankan

`batch2_coremath`, `batch3_coremath`, `batch4_coremath`,
`batch3world`, `wave23`.
