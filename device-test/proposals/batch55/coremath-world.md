# Proposal batch55 — COREMATH/WORLD

- HEAD awal: `1c126f6`
- Input batch54 (`~/workspace/gtasa-results/2026-12-21-batch54/`):
  - `batch3world`: 39/39 pass (tuntas, tidak disentuh)
  - `batch2_coremath`: 6/9 pass, 2 fail, 1 crash
  - `batch3_coremath`: 1/8 pass, 7 fail
  - `batch4_coremath`: 1/9 pass, 8 fail
- Slice ini **tidak mengklaim verified**. Verified hanya naik
  sesudah rerun A/B di perangkat + veto integrator.
- Tidak ada commit/push/perangkat/file bersama/samptest/
  lib/aset/TARGET.md. Edit hanya 3 file test slice:
  `test_batch2_coremath.cpp`, `test_batch3_coremath.cpp`,
  `test_batch4_coremath.cpp` + proposal ini. Tanpa fix source.

## Akar terbukti + fix

### 1. `Capture.sret` offset salah (ketiga file) — crash mulmatmat

TERAMATI: trampolin menyimpan `x30` di `[sp,#224]` dan `x8`
(sret) di `[sp,#232]`, tetapi `struct Capture` menaruh
`sret` sesudah `retX@192 + retD[3]@200..216` = offset 224.
Handler `mulmatmat` (`operator*(CMatrix,CMatrix)`) menulis
hasil ke `cap.sret` = alamat kembali (x30, halaman .text)
→ crash sig11 kedua sisi sebelum log operator* keluar.
Itu akar `batch2_coremath_physical` dettach batch54
(crash sesudah `CMatrix::operator=` pertama, want
`Remove`/`VIRT@40` hilang), bukan badan Dettach.
Fix: `padX30` sebelum `sret` (sret kini @232 persis),
plus ekor hasil 0x40..0x50 di-nol-kan
(`m_pRwMat=nullptr, m_owner=0`, seperti operator* asli di
`MatrixFree2.cpp`), bukan sampah stack temp.
Catatan: bug yang sama ada di `test_batch5_coremath.cpp`
(bukan grup batch54, tidak disentuh slice ini).

### 2. `loadline` mengembalikan literal .rodata (ketiga file)

TERAMATI: sem `loadline` mengembalikan pointer literal
`g_lines`; LoadLine asli mengembalikan buffer statis
`ms_line` yang bisa ditulis caller. `CCamera::
LoadPathSplines` memanggil `strtok(line,...)` → menulis
separator ke .rodata → crash sig11 kedua sisi sesudah
`LoadLine(123,ret="0 0 0 1")` (batch54
`batch3_coremath_playercam`, want CalculateGroundHeight/
ProcessVerticalLine hilang). Fix: salin baris ke buffer
writable perekam 1024 byte, ditimpa tiap panggilan
seperti `ms_line`.

### 3. `batch2_coremath_d0` want VIRT@72 mustahil

TERAMATI A/B batch53+54: log+state+ret kedua sisi identik,
satu-satunya failure `want-missing:VIRT@72[sink](F7`.
Want hanya dicek di log orig (`joined=logs[0]`), jadi orig
pun tidak dispatch virtual DeleteRwObject lewat vtable
fabrikasi (m_pRwObject null, devirtualisasi destruktor).
Want dicabut, diganti `CALL CEntity::~CEntity` (klaim
tetap dipanggil literal + dibandingkan log/state/ret).
Diharapkan d0 pass (5 simbol), BELUM TERBUKTI sampai rerun.

### 4. Out-param dibaca sebelum ditulis (spec oracle)

- `CEntity::GetBoundCentre(CVector&)` spec `"pV"` →
  `"pp"` (batch3+4): arg2 out-param, `"pV"` membaca isi
  out tak terinisialisasi (batch54 physical orig vec
  `7eed9d40,0000007f,7ef70000`).
- `AsciiToGxtChar(const char*,uint16*)` spec `"pq"` →
  `"pp"` (batch4): batch54 render logdiff
  `AsciiToGxtChar(stack,-1232775312)` vs
  `(stack,1920298860)`, isi buffer GXT out sampah stack.

### 5. `batch3_coremath_physical`: GetBoundCentre di-exclude

TERAMATI batch54 logdiff@8 orig
`CEntity::GetBoundCentre[sink](F1,...,ret=0)` (centre
preset perekam 1,2,3) vs rev `operator*[sink](mat,...)`
centre asli 0,0,0: orig RemoveAndAdd/GetBoundRect
memanggil overload out lewat PLT, rev meng-inline
GetBoundRect + overload tanpa argumen. Exclude simetris:
badan asli kedua sisi menghitung centre sama lewat
operator* sink di seberangnya. GetBoundCentre tidak
diklaim di case ini.

### 6. `batch4_coremath_cam/camdw`: FindPlayerPed+IsPlayer tak dipatch

Sink 14 `FindPlayerPed` + 589 `CPed::IsPlayer` dicabut
dari sinkIds cam (112→110) dan camdw (75→73), badan asli
kedua sisi. TERAMATI batch54: cam logdiff@3 orig
`FindPlayerPed(-1,ret=F15)` vs rev
`CPedIntelligence::GetTaskClimb(null,ret=F22)` (rev
meng-CSE/inline FindPlayerPed(-1) berulang di
CCam::Process, orig PLT tiap panggilan); camdw
logdiff@1 orig `CPed::IsPlayer(F15,ret=0)` preset vs rev
tanpa log (inline, m_nPedType fab15=0 → true) lalu cabang
+ titik crash beda. Badan asli membaca Players
fab19→pPed fab15 / pedType yang sama kedua sisi.

### 7. `batch4_coremath_loaders`: Load2dEffect arg baris, bukan file

TERAMATI: script memanggil `Load2dEffect("data/test.dat")`
padahal klaim menerima baris 2dfx
(`sscanf "%d %f %f %f %d"` di FileLoader.cpp): id/type
tak terinisialisasi → `ms_modelInfoPtrs[id]` null/asing
→ `CBaseModelInfo::Add2dEffect(null,asing)` crash kedua
sisi, want Init2 dst hilang (batch54 loaders utama).
Fix 3 script: baris type1 particle id 400/401
(modelSeed fab5), mis. `"400 1.0 2.0 3.0 1 particle"`.

## BELUM TERBUKTI / sisa (tanpa fix tebakan)

- `batch2_coremath_init`: crash sig6 utuh tetap; tahap
  abort belum terlokalisasi dari jsonl (checkpoint/
  teardown ter-guard sudah terpasang sejak batch52).
- `batch3_coremath_renderer/entity/loaders`: both crash
  di VIRT@144/VIRT@16/VIRT@56 yang sama kedua sisi,
  want klaim berikutnya hilang; field yang di-deref
  sesudah virt-return belum terbukti per case.
- `batch3_coremath_world` clear area: logdiff@7 orig
  `CPedGroups::GetPedsGroup(F15,ret=null)` vs rev
  `CVehicle::CanBeDeleted(F12,ret=1)`, rev kurang 2 log
  (GetPedsGroup+RemovePed) walau seed segar per klaim
  (split batch54) — beda source/seed belum terbukti.
- `batch3_coremath_firerope`: both crash sesudah
  `FxSystem_c::Play(F14)`; AddParticle vec orig nol vs
  rev jitter rand preset. Akar BELUM TERBUKTI.
- `batch4_coremath_camera/worldphys/player/firerope`:
  both crash / logdiff cabang (CameraColDetAndReact
  crash klaim pertama; worldphys CrossProduct vs
  ApplyTurnSpeed; player WorkOutEnergyFromHunger ekstra
  di rev; firerope FindPlayerVehicle vs FindPlayerPed).
  Belum dibuktikan source vs seed per case.
- Semua fix di atas BELUM TERBUKTI sampai rerun perangkat;
  script gabungan banyak klaim tetap bisa crash di klaim
  berikutnya sesudah titik crash pertama tertutup.

## Syntax-check host (bukan bukti verified)

NDK `27.3.13750724`, `aarch64-linux-android21-clang++
-O2 -std=c++17 -fPIC -fsyntax-only -Idevice-test/native`:

- `test_batch2_coremath.cpp`: OK
- `test_batch3_coremath.cpp`: OK
- `test_batch4_coremath.cpp`: OK
- Jumlah sinkIds batch4 terverifikasi cocok per case
  (cam 110, camdw 73, sisanya tidak berubah).

## Rerun yang disarankan

`batch2_coremath`, `batch3_coremath`, `batch4_coremath`,
`batch3world` (regresi), `wave23` — di perangkat oleh
integrator. Perhatian khusus: d0 tanpa want VIRT@72,
dettach melewati operator*(mat,mat) ke Remove/VIRT@40,
playercam LoadPathSplines melewati strtok ke
CalculateGroundHeight, physical RemoveAndAdd centre
asli, cam/camdw tanpa log FindPlayerPed/IsPlayer,
loaders Load2dEffect baris particle ke Init2,
render AsciiToGxtChar tanpa sampah out-buffer.

**Tidak ada klaim verified dari slice ini.**
