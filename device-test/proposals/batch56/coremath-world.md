# Proposal batch56 — COREMATH/WORLD

- HEAD awal: `312c448` (verified 15.498/18.265)
- Input batch55 (`~/workspace/gtasa-results/2026-12-21-batch55/`):
  - `batch2_coremath`: 7/9 pass, 1 fail (physical), 1 crash (init sig6)
  - `batch3_coremath`: 1/8 pass, 7 fail
  - `batch4_coremath`: 1/9 pass, 8 fail
  - `batch3world`: 39/39, `wave23`: 10/10 (tidak disentuh)
- Slice ini **tidak mengklaim verified**. Verified hanya naik
  sesudah rerun A/B di perangkat + veto integrator.
- Tanpa commit/push/perangkat/file bersama/samptest/lib/aset/
  TARGET.md. Edit hanya 3 file test slice + 1 source
  (`source/game/Core/Camera.cpp`) + proposal ini.

## Akar terbukti + fix fixture

### 1. batch2 physical dettach: translasi tmp tak terinisialisasi

TERAMATI batch55 logdiff@5 orig `operator*(mat t=5,5,5,
mat t=(7368736d,6e714578,7f7f7f7f) sampah stack)` vs rev
`t=0,0,0`. `CMatrix tmp` default ctor membiarkan translasi
tak terinisialisasi (quirk ledger Dettach), ResetOrientation/
Rotate mempertahankan sampah itu. Fix: exclude simetris
`_ZmlRK7CMatrixS1_` di case physical; badan asli kedua sisi,
up vector hanya dari kolom rotasi, translasi tmp tak terpakai.

### 2. batch2 init crash sig6 utuh: guard luar + split per klaim

Crash tetap tanpa nama skrip (abort di region unarmed
runScripts). Fix lokalisasi, bukan klaim sembuh: guard luar
per skrip (`g_crashOuter`/`g_crashJmpOuter`, handler menangkap
sinyal saat unarmed) mengubahnya jadi fail bernama skrip,
skrip lain + teardown tetap jalan. Script gabungan dipecah
per klaim: surface/pedstats dan userdisplay/hud masing-masing
2 script seed sama, want hanya CALL klaim itu. Akar abort
BELUM TERBUKTI; rerun menunjukkan skrip + stage terakhir.

### 3. batch3 world clear area: m_nPedType seed

TERAMATI logdiff@7 orig `GetPedsGroup(F15)+RemovePed` vs rev
`CVehicle::CanBeDeleted(F12)`: rev `IsPlayer` inline membaca
`m_nPedType` fab12+0x720 = 0 → player → skip ped; orig sink
IsPlayer preset 0 → lanjut. Fix seed `fab12+0x720 = 4`
(non-player), cabang sama kedua sisi.

### 4. batch3 physical: GetIsTouching inline di rev

TERAMATI logdiff@9 orig sink `GetIsTouching(F2,0,2.0,ret=0)`
vs rev `-` (inline di ProcessEntityCollision). Exclude
simetris `_ZNK7CEntity13GetIsTouchingERK7CVectorf`; badan
asli: centre fab2 (10,0,0) vs titik 0 radius 2+2 → false
kedua sisi.

### 5. batch3 VIRT return 1 di-deref (renderer/entity/loaders)

TERAMATI crash kedua sisi sesudah `VIRT@144(F1,ret=1)`
renderer, `VIRT@16(F5,ret=1)` entity, `VIRT@56(F23,ret=1)`
loaders: allVirt(1) mengembalikan 1 yang di-deref caller.
Fix virtPreset return pointer fabrikasi: renderer slot18→fab4,
entity slot2/3→fab5 (AsAtomic/AsDamage), loaders slot7→fab5.
Script terkait dipecah (renderer render vs visibility, entity
create+attach vs rw+prerender, loaders related/line/instance)
agar crash satu klaim tak menutupi want klaim lain.

### 6. batch3 playercam: cache statics + formula alloc spline

TERAMATI ret CalculateGroundHeight orig `1,3,5` (statics
groundHeight lama, posisi fab0 dalam 20 unit lastPos → cache,
tanpa ProcessVerticalLine) vs rev `0,0,0`. Fix seed mat fab9
tx=1000 (posisi jauh) → cache miss, ProcessVerticalLine sink
kedua sisi. Baris spline diubah 4 float/array + array ketiga
(index2 diuji rerun).

Bug reversed nyata (source): TERAMATI alloc array ke-2
(index1, count1) orig `operator new[](20)` = 4 float+1 vs rev
44 = 10 float+1. `CCamera::LoadPathSplines` formula rev
`(index==0)?count*4:count*10` diperbaiki ke `count*4` semua
array di `source/game/Core/Camera.cpp`. Index>=2 BELUM
TERBUKTI sampai rerun script array ketiga.

### 7. batch3 firerope: split + smoke ptr

Script start+extinguish dipecah per klaim (crash sesudah
`FxSystem_c::Play(F14)` + logdiff AddParticle vec orig nol vs
rev jitter di Extinguish menutupi StartFire). Seed
`g_fx+0x48 = fab14` (smoke system; sebelumnya AddParticle
this=null kedua sisi). Akar jitter vec + crash Play BELUM
TERBUKTI; isolasi per klaim menunjukkan klaim persisnya.

### 8. batch4: semua script mega dipecah per klaim

24 script utama/varian/mutasi (8 case) masing-masing memanggil
semua klaim case; crash/logdiff klaim pertama menutupi sisanya
(want-missing beruntun batch55). Dipecah mekanis jadi 231
script satu klaim (cam 42, camdw 39, camera 39, worldphys 21,
player 12, firerope 18, loaders 30, render 30), seed sama,
want hanya CALL klaim itu, absent sama. Mutasi/reentransi hook
tetap terpasang di seed; want mutasi dicabut (hook belum tentu
terpicu di klaim terisolasi).

### 9. batch4 sink inline-vs-PLT dicabut (badan asli)

- cam/camdw sink 338 `CPad::GetPad`: logdiff orig GetPad vs
  rev GetTaskClimb/`-` (rev inline array Pads). Badan asli
  `&Pads[0]` sama kedua sisi. sinkIds cam 110→109, camdw 73→72.
- worldphys sink 7 `CrossProduct`: logdiff orig CrossProduct
  vs rev ApplyTurnSpeed (rev inline). 73→72.
- firerope sink 14 `FindPlayerPed` + 40 `FindPlayerVehicle`:
  logdiff@23 orig FindPlayerVehicle(F16) vs rev
  FindPlayerPed(F15). Badan asli membaca Players fab19→pPed
  fab15; m_pVehicle fab15 nol → null kedua sisi. 81→79.
  Seed firerope juga menolkan fab22 (vptr/mat commonSeed
  terbaca CFire aktif: statefields F22+0x420/0x978/0xaf8 beda),
  vptr hanya di fab22+0x800 (CRope).

### 10. batch4 loaders: Get2dEffectStore preset

TERAMATI crash kedua sisi `Add2dEffect(F5,asing)`: effect =
`&store.m_items[store.m_count++]` dengan store tak ter-preset.
Fix commonSeed `pFab CModelInfo::Get2dEffectStore → fab22+0x1000`
(area nol, m_count@0=0, m_items@8).

## BELUM TERBUKTI / sisa

- batch2 init akar abort (guard hanya melokalisasi).
- batch3 firerope jitter AddParticle + crash sesudah Play;
  renderer/entity/loaders sesudah virt preset (klaim berikutnya
  bisa crash/logdiff baru).
- batch4 per klaim: camera CameraColDetAndReact crash kedua
  sisi, cam/camdw crash titik beda, player IsTargetingActive vs
  StopPadsShaking + WorkOutEnergy ekstra rev, render asing,
  worldphys crash sesudah CMessages::Process — semua kini
  terisolasi per klaim di rerun, belum dibuktikan source vs seed.
- LoadPathSplines index>=2 formula count*4.
- Semua fix BELUM TERBUKTI sampai rerun perangkat.

## Syntax-check host (bukan bukti verified)

NDK `27.3.13750724`, `aarch64-linux-android21-clang++
-O2 -std=c++17 -fPIC -fsyntax-only -Idevice-test/native`:

- `test_batch2_coremath.cpp`: OK
- `test_batch3_coremath.cpp`: OK
- `test_batch4_coremath.cpp`: OK
- `source/game/Core/Camera.cpp` (`-Isource`): OK (2 warning
  offsetof lama)
- Jumlah sinkIds batch4 terverifikasi cocok per case
  (cam 109, camdw 72, camera 154, worldphys 72, player 87,
  firerope 79, loaders 137, render 162).

## Rerun yang disarankan

`batch2_coremath`, `batch3_coremath`, `batch4_coremath`,
`batch3world` (regresi), `wave23` — di perangkat oleh
integrator. Perhatian khusus: init fail bernama skrip (bukan
crash utuh), dettach tanpa log operator*(mat,mat), clear area
GetPedsGroup+RemovePed kedua sisi, playercam alloc 20B array
ke-2/ke-3 + ProcessVerticalLine, batch4 klaim terisolasi mana
yang crash/logdiff (nama script memuat klaimnya).

**Tidak ada klaim verified dari slice ini.**
