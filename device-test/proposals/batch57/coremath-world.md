# Proposal batch57 — COREMATH/WORLD

- HEAD awal: `6863ee5` (verified 15.546/18.265)
- Input batch56 (`~/workspace/gtasa-results/2026-12-21-batch56/`):
  - `batch2_coremath`: 7/9 pass, 1 fail (physical), 1 crash (init sig11)
  - `batch3_coremath`: 1/8 pass, 7 fail
  - `batch4_coremath`: 1/9 pass, 8 fail
  - `batch3world`: 39/39, `wave23`: 10/10 (tidak disentuh)
- Slice ini **tidak mengklaim verified**. Verified hanya naik
  sesudah rerun A/B di perangkat + veto integrator.
- Tanpa commit/push/perangkat/file bersama/ledger/docs.
  Edit hanya 3 file test slice + 4 source
  (`Camera.cpp`, `World.cpp`, `Fire.cpp`, `Cam.cpp`) +
  proposal ini. (File wave14/hud/MenuManager dll di tree
  adalah worker lain, bukan slice ini.)

## Fix source terbukti disasm

### 1. CCamera::LoadPathSplines formula alloc per index

TERAMATI disasm 0x54DD28-0x54DD3C: `cmp x27,0` (new index),
`ccmp w25,0,ne` (old index), `csel count*4, count*10, eq`.
Eq saat new=0 atau old=0 (new=1): index 0-1 → `count*4`,
index>=2 → `count*10`. Fix batch56 (`count*4` semua) salah
generalisasi dari index1; batch56 index2 orig alloc 44B vs
rev 20B membuktikannya. `Camera.cpp`: `count*(index<2?4:10)`.
Varian baru: baris spline array ke-4 (index3, count1)
menguji alloc 44B kedua sisi.

### 2. CWorld::ClearExcitingStuffFromArea grup per vehicle

TERAMATI disasm 0x510F74-0x510F78: `FindPlayerPed` +
`GetPedsGroup` sekali per vehicle sebelum loop penumpang,
walau 0 penumpang. Rev lama hanya per penumpang
(`IsFollowerOfPlayer`) → batch56 clear area logdiff@7 orig
`GetPedsGroup(F15)` vs rev `CVehicle::CanBeDeleted(F12)`.
`World.cpp`: helper `IsFollowerOfGroup(group,ped)`, grup
diambil di awal iterasi vehicle; loop ped tidak berubah.

### 3. CFire::ProcessFire strength fcsel terbalik

TERAMATI disasm 0x4D3B2C-0x4D3B3C: `fcvtzs` int old/grown,
`cmp`, `fcsel s1,s1(grown),s2(old),eq` — grown ditulis
hanya bila bagian int sama; int berubah → nilai lama.
Rev lama terbalik. Batch56 firerope utama #2 statefields
F22+0x424 orig 0.001 (timestep 0.5*0.002) vs rev 0.
`Fire.cpp`: ternary dibalik.

### 4. CCam::Process_FollowPed_SA cek IsPlayer hilang

TERAMATI disasm 0x4A2308-0x4A230C: sesudah type==3 orig
memanggil `CPed::IsPlayer`, return bila bukan player.
Rev lama langsung GetTaskSwim/JetPack (batch56 cam utama
#0 logdiff@6 orig GetTaskSwim vs rev GetTaskJetPack,
logs 41 vs 20). `Cam.cpp`: tambah cek `CPed_IsPlayer`
sesudah cek type. Sisa badan FollowPed_SA rev masih jauh
lebih sederhana dari orig (0x1AF4 byte) — BELUM TERBUKTI
selaras sesudah titik ini.

## Fix fixture (pola sink/inline/seed batch54-56)

### 5. batch2 physical: operator= exclude simetris

Batch56 dettach logdiff@5 `CMatrix::operator=` arg mat
translasi sampah tmp orig vs 5,5,5 rev — sampah yang sama
dengan operator*(mat,mat) yang di-exclude batch56, kini
terbawa hasil kali asli. Exclude `_ZN7CMatrixaSERKS_`
di case physical; badan asli menyalin 0x50 kedua sisi.
Statefields F1+0x70 (moveSpeed.z tiny orig vs 0 rev)
BELUM TERBUKTI penyebabnya; rerun menunjukkan apakah
masih beda sesudah log operator= hilang.

### 6. batch3 physical: operator*(mat,vec) exclude

Batch56 logdiff@9 orig `operator*(mat,0,ret=0)` vs rev
`-`: GetIsTouching asli (batch56) memanggilnya lewat PLT
di orig, rev inline. Exclude `_ZmlRK7CMatrixRK7CVector`
di case physical. Statefields F2+0x48 (scanCode 7 vs 0)
BELUM TERBUKTI.

### 7. batch3 renderer: alpha list sentinel PreRender

`CRenderer::PreRender` jalan alpha list link=list+0x20,
sentinel=list+0x28; commonSeed hanya layout +0/+8/+0x10
→ link null, crash kedua sisi sesudah VIRT@144
(batch56 renderer render). rendererSeed: `fab18+0x20 =
fab18+0x28`, `fab18+0x28 = fab18+0x28`.

### 8. batch3 entity: CreateRoadsignAtomic preset

Batch56 entity rw+prerender crash kedua sisi sesudah
`CreateRoadsignAtomic(...,ret=null)` di-deref
CreateRwObject. Seed `pFab(...CreateRoadsignAtomic,
{{4,0}})`.

### 9. batch3 loaders: ms_modelInfoPtrs[0] seed

SetModelIndexNoCreate = VIRT sink slot7, tidak menulis
m_nModelIndex entity arena (tetap 0); LoadObjectInstance
membaca `ms_modelInfoPtrs[0]->m_pColModel` → crash kedua
sisi sesudah VIRT@56 (batch56 object instance line).
Seed `ms_modelInfoPtrs[0]=fab5` di loaders seed.

### 10. batch3 firerope: AddParticle spec + strength

- Spec arg2 RwV3d* `V`→`p`: steamPos di stack caller
  orig (sp+0x60) tertimpa capture trampoline → vec
  terbaca 0,0,0 orig vs jitter rev (logdiff@5), pola
  GetBoundCentre batch55. Ptr-tag stack sama kedua sisi.
- Varian seed extinguish: strength 10.0 (bukan 1.0)
  agar damage kecil tak mengubah bagian int → tak ada
  KillFx/CreateFireFx/Play yang crash kedua sisi
  sesudah Play (batch56 sig11 orig / sig6 rev).

### 11. batch4 worldphys: sink 4 Multiply3x3#mv dicabut

Pola CrossProduct batch56: logdiff@3 orig
`Multiply3x3#mv(...)` vs rev ApplyTurnSpeed (inline).
Cabut id 4 dari sinkIds worldphys, count 72→71; badan
asli menghitung yang sama kedua sisi.

### 12. batch4 camdw: Players[1].pPed seed

`Players[1]` stride CPlayerInfo 0x1D8 belum ter-seed;
qword snapshot asing di-deref `PlayerVehicle(1)` rev →
crash Process_Cam_TwoPlayer (batch56 camdw utama #0 rev
crash, orig jalan). commonSeed batch4:
`Players+0x1D8 = fab15`.

## BELUM TERBUKTI / sisa

- batch2 init crash sig11 utuh (guard batch56 tidak
  menangkap; akar di luar script/teardown BELUM
  TERBUKTI) — tidak disentuh batch ini.
- batch3 playercam statefields statics groundHeight
  hash beda (ret sama); mungkin cascade alloc spline,
  rerun membuktikan.
- batch4 camera CameraColDetAndReact crash kedua sisi,
  player orig crash IsTargetingActive, loaders/render
  `asing` (ptrTag tak dikenal di log), cam/camdw sisa
  sesudah fix IsPlayer/Players[1] — belum dibuktikan
  source vs seed.
- Semua fix BELUM TERBUKTI sampai rerun perangkat.

## Syntax-check host (bukan bukti verified)

NDK `27.3.13750724`, `aarch64-linux-android21-clang++
-O2 -std=c++17 -fPIC -fsyntax-only`:

- `test_batch2_coremath.cpp`, `test_batch3_coremath.cpp`,
  `test_batch4_coremath.cpp` (`-Idevice-test/native`): OK
- `Camera.cpp`, `World.cpp`, `Fire.cpp`, `Cam.cpp`
  (`-Isource`): OK (warning offsetof lama saja)

## Rerun yang disarankan

`batch2_coremath`, `batch3_coremath`, `batch4_coremath`,
`batch3world` (regresi), `wave23` — di perangkat oleh
integrator. Perhatian khusus: playercam alloc index2/3
44B, clear area GetPedsGroup per vehicle, firerope
strength ProcessFire + extinguish tanpa Play crash,
renderer render lewat PreRender alpha list, entity
rw+prerender, loaders object instance line, cam utama
#0 sesudah IsPlayer, camdw TwoPlayer tanpa crash rev,
worldphys tanpa log Multiply3x3.

**Tidak ada klaim verified dari slice ini.**
