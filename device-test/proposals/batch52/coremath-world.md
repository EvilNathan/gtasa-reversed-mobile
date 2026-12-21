# Proposal batch52 — COREMATH/WORLD

- HEAD awal: `ded8bd3`
- Verified awal: **15395/18265**
- Input batch51 (`~/workspace/gtasa-results/2026-12-21-batch51/`):
  - `batch3world`: 24/39 pass, 14 fail, 1 crash
  - `wave23`: 10/10 pass
  - `batch2_coremath`: 3/9 pass, 5 fail, 1 crash
  - `batch3_coremath`: 1/8 pass, 7 fail
  - `batch4_coremath`: 1/9 pass, 8 fail
- Slice ini **tidak mengklaim verified**. Verified hanya naik sesudah
  rerun A/B di perangkat + veto integrator.
- Tidak ada commit/push/perangkat/file bersama/`docs/TARGET.md`.

## Fix source (TERAMATI disasm/A-B)

### `source/game/Core/Physical.cpp` — `CPhysical::ApplySoftCollision`

1. **TERAMATI disasm orig `0x4E76FC`:** bila `bPedPhysics` set,
   orig memanggil `ApplyCollision` di `0x4E7740` lalu **jatuh
   lanjut** ke badan soft di `0x4E7744` (tidak ada return).
   Rev lama `return ApplyCollision(...)`. Diubah jadi call
   tanpa return; hasil akhir ditentukan badan soft.
   Ini menjelaskan log orig lebih panjang (Multiply3x3 ekstra)
   dan `F1+0x68` beda pada `batch2_coremath_physical`.
2. **TERAMATI disasm `0x4E77B0`/`0x4E78BC`:** dua pembacaan
   subtype kendaraan membaca `this+0x738` (`m_vehicleType`),
   bukan `+0x734` (`m_baseVehicleType`, layout
   `source/game/Vehicles/Vehicle.h`). Dua `At<int32>(this,0x734)`
   di fungsi ini diubah ke `0x738`. Pemakaian `0x734` lain di
   file tidak disentuh tanpa bukti per fungsi.

### `source/game/Core/Interior.cpp`

1. **TERAMATI A/B batch51 `b3_place_object`:** orig
   `CObjectNew[sink](x0=504)`, rev `x0=96`. `504=0x1F8` adalah
   ukuran asli `CObject` (`VALIDATE_SIZE` di
   `source/game/Objects/Object.h`); stub lokal di
   `Interior.cpp` tanpa padding hanya `sizeof(CEntity)=96`,
   sehingga `new CObject(...)` di `PlaceObject` meminta
   ukuran salah. Stub diberi padding sampai total `0x1F8`.
   `Objects/Object.h` tidak diedit (di luar scope).
2. **TERAMATI disasm `Kitchen_FurnishEdges` orig `0x532014`,
   loop spot kedua `0x532638..0x532678`:** rand diambil dulu,
   counter tries dicek sesudahnya; jalur jenuh mengonsumsi
   total **30 rand** lalu `second=-1`. Pola rev lama
   (`do{...tries++; if(tries>0x1C)break;}while(used)`,
   `if(tries==0x1E)second=-1`) hanya 29 rand dan tak pernah
   mencapai `tries==0x1E`. Loop ditulis ulang persis disasm:
   rand → `tries>0x1C` ⇒ `second=-1` → `++tries` → keluar
   bila spot tidak used. Memperbaiki tahap reentransi
   `b3_kitchen_edges` + `b3_furnish_kitchen` (rand ekstra orig
   sebelum `GetFurniture(4,8,-1,100)`).

## Fix oracle/fixture

### `device-test/native/tests/test_batch2_coremath.cpp`

1. `batch2_coremath_misc`: spec sink `RwImageFindRasterFormat`
   `piqqqq` → `pipppp`. **TERAMATI disasm
   `CreateCarColourTexture` orig `0x5585FC`:** lokal out-param
   `sp+0x8..0x1c` tak terinisialisasi sebelum call; spec `q`
   mencatat isi lokal sampah itu (orig `49` vs rev `0`).
   Spec `p` mencatat pointer stack sebagai `stack` kedua sisi;
   handler `rasterfmt` tetap menulis preset deterministik.
2. `batch2_coremath_fallen`: hook/want `_Znwm` →
   `_ZN14CEntryInfoNodenwEm` / `CEntryInfoNode::operator new[sink]`
   (+ want `CPtrNodeDoubleLink::operator new[sink]`).
   **TERAMATI disasm `CPhysical::Add` orig `0x4E0608`:** jalur
   sektor mengalokasi via `CEntryInfoNode::operator new(40)` +
   `CPtrNodeDoubleLink::operator new(24)`, bukan global
   `_Znwm`; want lama mustahil terpenuhi.
3. `batch2_coremath_d0`: sesudah deleting destructor
   `CPlaceable` pada fab7, normalisasi `fab7+0x18=nullptr`.
   **TERAMATI disasm:** D2 orig `0x4EBD70` selalu dummy-store
   `m_pMat=&gDummyMatrix`; D0 orig `0x4EBEAC` body ter-inline
   **tanpa** dummy-store (`m_pMat` berakhir null) lalu
   tail-call `_ZdlPv`. Rev D0 memanggil D2 (terbukti compile
   NDK `-O2`) sehingga dummy-store ikut terjadi pada objek
   yang sudah bebas. `Placeable.cpp` tidak diubah: menambah
   `operator delete` pembersih akan merusak derived D0
   (`CEntity` `0x4CA72C`, `CPhysical` `0x4E0568`, `CCamera`
   `0x4B4BDC` memanggil base D2, dummy-store memang terjadi).
4. `batch2_coremath_renderer`: seed `TheCamera+0x930` →
   fab14 dengan `+0x90=0.5f`, `+0x94=0.5f`, `+0xAC=300.0f`.
   `BuildFrustumPoints` membaca RwCamera + view window itu;
   seed lama null ⇒ kedua sisi crash sebelum sink `ScanWorld`.
5. `batch2_coremath_init` (crash sig6 utuh batch51, akar
   **BELUM TERBUKTI**): checkpoint sebelum/sesudah `setupCase`,
   `runScripts` dipisah per skrip dengan checkpoint antar
   skrip, teardown manual ter-guard (`GlobalRestore::restore()`
   + `PatchSet::restore()` eksplisit; destruktor jadi no-op;
   saat crash daftar patch dikosongkan agar destruktor tidak
   mengulang restore yang crash). Tujuan lokalisasi abort
   setup/skrip/teardown, bukan klaim fix perilaku.

### `device-test/native/tests/test_batch3_world.cpp`

1. `fabdiff`/`globdiff` dipindah ke **depan** pesan fail
   (sebelum `orig=`/`rev=`) agar offset kata pertama beda tak
   terpotong loader — dibutuhkan triase glass/shop di bawah.
2. `recVirt` tidak lagi mencatat `x2`/`x3` mentah; `x1` hanya
   untuk slot berargumen bermakna (3 `Add(CRect&)`,
   5 `SetIsStatic`, 6 `SetModelIndex`,
   7 `SetModelIndexNoCreate`), slot lain placeholder `-`.
   Register di luar signature virtual adalah sampah caller
   (tercatat `asing`, menggagalkan `b3_place_furniture`,
   `b3_place_on_wall`, `b3_place_in_corner`,
   `b3_delete_behind_camera`, `b3_remove_big_buildings`
   padahal log kedua sisi sama). Snapshot state tetap
   dibandingkan penuh.
3. `runCase`: guard terpisah untuk setup dan teardown manual
   (`SavedGlobals::restore()` + `Sides::restore()`; buffer
   `sigsetjmp` baru per tahap; saat crash daftar patch
   dikosongkan). Crash utuh `b3_furnish_lounge` batch51
   (sig11, akar **BELUM TERBUKTI**) kini terlokalisasi
   setup/script/teardown.

## BELUM TERBUKTI / sisa per case (tanpa fix tebakan)

- **Glass** (`b3_glass_collision/bullet/explosion/windscreen/
  break`): hash lane `CGlass::aGlassPanes` sudah beda pada
  rand pertama `GeneratePanesForWindow` (orig `0x6D0FB0`);
  urutan tulis matrix/TriangleType rev tampak sama dengan
  disasm, dugaan beda 1 ulp translasi matrix **BELUM
  TERBUKTI**. Rerun dengan `globdiff` di depan untuk offset.
- **`b3_shop_furnish_edges`**: fab hash beda di log indeks 124,
  count rand/GetFurniture/PlaceFurnitureSink sama; offset
  field belum terlihat. Rerun dengan `fabdiff` di depan.
- **`b3_furnish_lounge`**: crash sig11 utuh; guard setup/
  teardown baru untuk lokalisasi rerun.
- **`batch2_coremath_init`**: abort sig6 di luar guard;
  checkpoint/teardown ter-guard baru untuk lokalisasi rerun.
- **`batch3_coremath_renderer`**: both crash sig11 sesudah
  `VIRT@144[sink](F1+0,ret=1)`, want tiga visibility hilang;
  crash sebelum visibility, akar belum terbukti.
- **`batch3_coremath_world`**: tail `ShutDown`+
  `ClearExcitingStuffFromArea` beda urutan/isi (orig
  `CPedGroups::GetPedsGroup(F15)`, rev
  `CVehicle::CanBeDeleted(F12)` di log ~28821/28837);
  urutan call ped-loop disasm `0x510E34` sama dengan rev,
  dugaan state carryover ShutDown **BELUM TERBUKTI**.
  Saran: pisah skrip ShutDown vs ClearExciting (seed segar).
- **`batch3_coremath_entity`**: both crash sig11 sesudah
  `VIRT@16[sink](F5+0,ret=1)`; akar belum terbukti.
- **`batch3_coremath_physical`**: log diff indeks 5, orig
  `CPtrNodeDoubleLink::operator new(24)` vs rev langsung
  `CALL CPhysical::ProcessShiftSectorList`; belum dibuktikan
  source vs fixture sector list.
- **`batch3_coremath_firerope`**: both crash sesudah
  `FxSystem_c::Play(F14)` (orig sig11, rev sig6) + vector
  `AddParticle` beda (orig nol, rev jitter); rev dan disasm
  orig `0x4D4E80` sama-sama jitter tiga rand, akar **BELUM
  TERBUKTI**. Saran: pisah skrip StartFire vec/entity/
  Extinguish.
- **`batch3_coremath_loaders`**: both crash sig11 sesudah
  `VIRT@56[sink](F23+0,ret=1)`, want
  `LoadObjectInstance#instance` hilang.
- **`batch3_coremath_playercam`**: both crash sig11 sesudah
  `CFileLoader::LoadLine`, want `CalculateGroundHeight` +
  `ProcessVerticalLine` hilang.
- **`batch4_coremath_cam/camdw/camera/worldphys/player/
  loaders`**: both crash, want berikutnya hilang; akar belum
  terbukti per case (detail first-fail batch51).
- **`batch4_coremath_firerope`**: log diff indeks 23 orig
  `FindPlayerVehicle(-1,0)` vs rev `FindPlayerPed(-1)`, state
  F22 beda `+0x420/+0x978/+0xaf8`; `CFire::ProcessFire` rev
  dan disasm orig sama-sama memanggil FindPlayerVehicle
  sebelum FindPlayerPed di jalur ignite-player, jadi beda
  jalur/seed belum dibuktikan. Saran: pisah skrip utama per
  klaim (6 skrip) untuk isolasi.
- **`batch4_coremath_render`**: orig selesai, rev crash sig11
  sesudah `CFont::SetBackgroundColor`, orig lanjut
  `CFont::SetScale(null,1.12f)`; `DisplayFPS` rev/disasm
  `0x4D79C4` urutan call sama, sink SetScale terdaftar,
  akar crash rev **BELUM TERBUKTI**. Saran: pisah skrip utama
  per klaim.
- Mega-case batch3/batch4 umumnya: memisah skrip utama per
  klaim adalah opsi triase agar crash satu klaim tak menutupi
  klaim lain; belum dikerjakan slice ini (bukan keputusan).

## Syntax-check host (bukan bukti verified)

NDK `27.3.13750724`, `aarch64-linux-android21-clang++ -O2
-std=c++17 -fPIC -fsyntax-only`:

- `test_batch2_coremath.cpp` (`-Idevice-test/native`): OK
- `test_batch3_world.cpp` (`-Idevice-test/native`): OK
- `source/game/Core/Physical.cpp` (`-Isource`): OK
  (2 warning lama `VALIDATE_OFFSET` Placeable.h)
- `source/game/Core/Interior.cpp` (`-Isource`): OK
  (2 warning lama yang sama)
- Cek ukuran stub: `sizeof(CEntity)==0x60`,
  stub+padding `==0x1F8` (static_assert snippet host): OK

## Rerun yang disarankan

`batch2_coremath`, `batch3_coremath`, `batch4_coremath`,
`batch3world`, `wave23` — di perangkat oleh integrator.
Perhatian khusus: offset `globdiff` glass, offset `fabdiff`
shop, tahap crash lounge/init, dan apakah fix
ApplySoftCollision/Kitchen/CObject menutup fail-nya.

**Tidak ada klaim verified dari slice ini.**
