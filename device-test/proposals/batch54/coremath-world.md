# Proposal batch54 — COREMATH/WORLD

- HEAD awal: `65cd788`
- Verified awal: **15452/18265**
- Input batch53 (`~/workspace/gtasa-results/2026-12-21-batch53/`):
  - `batch2_coremath`: 5/9 pass, 3 fail, 1 crash
  - `batch3_coremath`: 1/8 pass, 7 fail
  - `batch4_coremath`: 1/9 pass, 8 fail
  - `batch3world`: 38/39 pass, 1 fail (`b3_furnish_lounge`)
  - `wave23`: 10/10 pass
- Slice ini **tidak mengklaim verified**. Verified hanya naik sesudah
  rerun A/B di perangkat + veto integrator.
- Tidak ada commit/push/perangkat/file bersama/library test.
  Edit hanya 4 file test yang ditugaskan + source Core terkait
  (`Physical.cpp`, `MainFree.h`) dengan bukti disasm/ELF di bawah.

## Fix source (TERAMATI disasm/ELF)

### `source/game/Core/Physical.cpp`

1. **`RemoveAndAdd` urutan alokasi dibalik.**
   TERAMATI disasm orig `0x4E09F4` alloc `CPtrNodeDoubleLink(0x18)`
   + link ke head, baru `0x4E0A20` alloc `CEntryInfoNode(0x28)`.
   Rev lama EntryInfo dulu (A/B batch53 `batch3_coremath_physical`
   logdiff@5: orig `CPtrNodeDoubleLink::operator new(24)`,
   rev `CEntryInfoNode::operator new(40)`, state sektor/entry
   beda). Sekarang node dialokasi+dilink dulu, entry sesudah;
   urutan init field lain tidak berubah.
2. **`DettachEntityFromEntity` bentuk assign-then-multiply.**
   TERAMATI disasm orig `0x4EAEB0` `mat = attachMat`,
   `0x4EAEC0` `operator*`, `0x4EAECC` `mat = hasil`.
   Rev lama copy-init `CMatrix mat = attachMat * tmp`
   (A/B batch53 logdiff@4: orig `CMatrix::operator=`, rev `-`).
   Sekarang default-construct + dua assign seperti orig.
   Crash kedua sisi di sekitar `operator*` (orig sesudah
   operator= pertama, rev sesudah RotateX) akar BELUM TERBUKTI;
   fix ini menyamakan urutan call, bukan mengklaim crash sembuh.

### `source/game/Core/MainFree.h`

- **`~CRGBA()` terdefinisi inline kosong** (pola `Font.h`).
  TERAMATI ELF `libdtrev.so`: `_ZN5CRGBAD1Ev` hanya simbol
  BSS undefined (nm type `b`), dan rev `DisplayFPS` memanggilnya
  direct-bl ke alamat BSS itu sesudah `SetBackgroundColor`
  (disasm rev `0xDD3B24` sink, `0xDD3B2C` bl BSS) → crash
  sig11 rev (A/B batch53 `batch4_coremath_render`: rev crash
  sesudah `CFont::SetBackgroundColor`, orig lanjut
  `CFont::SetScale(null,1.12f)`). Deklarasi external lama di
  `MainFree.h` adalah akar; dtor user-provided inline kosong
  mempertahankan ABI by-value invisible-reference.

## Fix oracle/fixture

### `device-test/native/tests/test_batch3_world.cpp`

- **`SetCornerTiles`/`AddGotoPt` dicabut dari `kInteriorSinks`**
  (pola batch36/49), ditambah ke `calInterior` sebagai callee
  badan-asli. A/B batch53 satu-satunya fail batch3world
  `b3_furnish_lounge`: log orig `SetCornerTiles(...)` ekstra,
  rev langsung `GetRandomId`; fabdiff tile rev tertulis `02`,
  orig `00`. Rev `FurnishLounge` meng-inline/direct-bl keduanya
  (badan asli menulis tile), orig kena sink stub no-op.
  Sekarang badan asli jalan kedua sisi; efek tile/gotoPts
  dibandingkan lewat dump fab. Diharapkan batch3world 39/39,
  BELUM TERBUKTI sampai rerun.

### `test_batch2_coremath.cpp` + `test_batch3_coremath.cpp` +
### `test_batch4_coremath.cpp` — tag callback `CB:`

- **`ptrTag` mengecek callback sebelum global** (batch2/3
  dibalik urutannya; batch4 belum punya cek callback sama
  sekali, ditambahkan). Callback ScanWorld terdaftar juga
  sebagai global keep (`ScanSectorList_ListModels` ukuran 592,
  `ScanSectorList_RequestModels` 444), jadi alamat callback
  ter-tag `G:_ZN9CRenderer25ScanSectorList_ListModelsEii+0`
  dan want `CB:CRenderer::ScanSectorList_ListModels` mustahil
  terpenuhi (satu-satunya failure `batch2_coremath_renderer`
  batch53, ret/log kedua sisi sama). TERAMATI disasm orig
  `GetObjectsInFrustum` `0x4F7844..0x4F7860`: callback dimuat
  dari GOT `0x84AF18` (reloc GLOB_DAT ke `0x4F7258`
  ListModels) diteruskan ke `CWorldScan::ScanWorld` — pilihan
  callback rev sudah benar, yang salah hanya tag oracle.

### `test_batch2_coremath.cpp` — d0 vptr

- **Skrip ketiga d0: `seedVptr(fab(7))` sebelum `CEntity` D0.**
  D0 `CPlaceable` orig tidak me-reset vptr (badan ter-inline,
  pola dummy-store batch52/53), rev me-reset ke vtable
  CPlaceable rev. `CEntity` D0 orig lalu dispatch virtual
  `DeleteRwObject` (slot 9) lewat vtable fabrikasi
  (`VIRT@72[sink](F7` di log orig), rev devirtualisasi
  sehingga want hilang di rev (satu-satunya failure
  `batch2_coremath_d0` batch53). Seed ulang vptr fabrikasi
  membuat dispatch simetris kedua sisi.

### `test_batch3_coremath.cpp` — world dipisah

- **Skrip `world shutdown+clear area` dipisah** jadi
  `world shutdown` dan `world clear area`, seed segar per
  klaim (saran batch53). A/B batch53 ekor log beda urutan
  (orig `CPedGroups::GetPedsGroup(F15)`, rev
  `CVehicle::CanBeDeleted(F12)`) sesudah ShutDown mengubah
  state yang dibaca ClearExciting; pisah membuktikan
  carryover vs beda source per klaim pada rerun.

## BELUM TERBUKTI / sisa per case (tanpa fix tebakan)

- **`batch2_coremath_init`**: crash sig6 utuh tetap batch53
  walau checkpoint/teardown ter-guard + trap abort terpasang;
  tahap abort belum terlokalisasi dari jsonl. Akar BELUM TERBUKTI.
- **`batch2_coremath_physical` dettach**: kedua sisi crash
  sig11 di sekitar `operator*` matriks; urutan call kini
  disamakan ke orig, akar crash BELUM TERBUKTI.
- **`batch3_coremath_firerope`**: both crash sesudah
  `FxSystem_c::Play(F14)`; `AddParticle` vec orig nol persis
  vs rev jitter `(-1.21,-0.18,0.55)` = preset rand
  34567/45678/45678. Disasm orig Extinguish
  `0x4D5028..0x4D5130` jitter tiga rand ×0.01/0.005 sama
  seperti rev (konstanta .rodata `0x7109B4`=0.01 terverifikasi),
  jadi vec orig nol tidak dijelaskan formula; dugaan urutan
  konsumsi rand/preset atau fire yang terproses beda.
  BELUM TERBUKTI.
- **`batch3_coremath_renderer/entity/loaders/playercam`**:
  both crash di titik sink yang sama kedua sisi
  (VIRT@144/VIRT@16/VIRT@56/LoadLine), want berikutnya
  hilang; akar belum terbukti per case.
- **`batch4_coremath_cam/camdw/camera/worldphys/player/
  loaders`**: both crash, want berikutnya hilang; akar
  belum terbukti per case. `player`: logdiff orig `-` vs
  rev `CALL CPlayerInfo::WorkOutEnergyFromHunger` — beda
  jalur belum dibuktikan source vs seed.
- **`batch4_coremath_firerope`**: logdiff@23 orig
  `FindPlayerVehicle(-1,0,ret=F16)` vs rev
  `FindPlayerPed(-1,ret=F15)`, state F22 beda. Cabang
  ProcessFire orig `0x4D3D78..0x4D3D8C` sama dengan rev
  (`if (!FindPlayerVehicle) FindPlayerPed...`), jadi
  divergensi sebelum titik itu (Update/iterasi fire aktif
  dari seed pola fab22) BELUM TERBUKTI.
- **`batch4_coremath_render`**: crash rev DisplayFPS
  diharapkan tertutup fix `~CRGBA`; sisa klaim skrip
  (DoRWStuff/RenderScene/Idle/AppEventHandler) belum
  terbukti sampai rerun.

## Syntax-check host (bukan bukti verified)

NDK `27.3.13750724`, `aarch64-linux-android21-clang++ -O2
-std=c++17 -fPIC -fsyntax-only`:

- `test_batch2_coremath.cpp` (`-Idevice-test/native`): OK
- `test_batch3_coremath.cpp` (`-Idevice-test/native`): OK
- `test_batch3_world.cpp` (`-Idevice-test/native`): OK
- `test_batch4_coremath.cpp` (`-Idevice-test/native`): OK
- `source/game/Core/Physical.cpp` (`-Isource`): OK
  (1 warning lama `VALIDATE_OFFSET` Placeable.h)
- `source/game/Core/MainFree.cpp` (`-Isource`, pemakai
  `MainFree.h`): OK (warning lama yang sama)

## Rerun yang disarankan

`batch2_coremath`, `batch3_coremath`, `batch4_coremath`,
`batch3world`, `wave23` — di perangkat oleh integrator.
Perhatian khusus: lounge tile/gotoPts badan-asli (target
39/39), d0 `VIRT@72` kedua sisi, renderer want `CB:` kini
terpenuhi, RemoveAndAdd alloc PtrNode dulu, world
shutdown/clear terpisah, render rev melewati
SetBackgroundColor→SetScale.

**Tidak ada klaim verified dari slice ini.**
