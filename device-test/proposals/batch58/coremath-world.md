# Proposal batch58 — COREMATH/WORLD

- HEAD awal: `6a89b52` (verified 15.566/18.265)
- Input batch57 (`~/workspace/gtasa-results/2026-12-21-batch57/`):
  - `batch2_coremath`: 7/9 pass, 1 fail (physical), 1 crash (init sig11)
  - `batch3_coremath`: 2/8 pass, 6 fail
  - `batch4_coremath`: 1/9 pass, 8 fail
  - `batch3world`: 39/39, `wave23`: 10/10 (tidak disentuh)
- Slice ini **tidak mengklaim verified**. Verified hanya naik
  sesudah rerun A/B di perangkat + veto integrator.
- Tanpa commit/push/perangkat/file bersama/ledger/docs.
  Edit hanya `Physical.cpp`, `World.cpp`,
  `test_batch3_coremath.cpp`, `test_batch4_coremath.cpp`
  + proposal ini. (File hud/vehicle/library di tree adalah
  worker lain, bukan slice ini.)

## Fix source terbukti disasm

### 1. CPhysical::DettachEntityFromEntity ApplyTurnForce

TERAMATI disasm orig 0x4EAFE0: `ApplyTurnForce` hanya
digerbang `turn` (dibersihkan di jalur
infinite-mass-fixed 0x4EAF70), bukan
bInfiniteMass/tipe attach 2-4. Rev lama menaruhnya di
blok moveSpeed. Batch57 dettach attach tipe1: orig log
Multiply3x3 (dari ApplyTurnForce asli) + F1+0x70
moveSpeed.z berubah, rev ~CMatrix + 0. `Physical.cpp`:
panggil sesudah blok moveSpeed, gerbang `turn` saja.

### 2. CPhysical::ProcessShiftSectorList gate eligible

TERAMATI disasm orig 0x4E5060-0x4E5074: lanjut bila
`eligible OR !bHasHitWall` (`orr`+`cmp #1`). Rev lama
XNOR (`eligible ^ !hitWall` skip): hanya lanjut
non-eligible+hitWall. Batch57 physical other tipe2
dilewati rev; orig VIRT@128
SpecialEntityPreCollisionStuff + scanCode F2=7.
`Physical.cpp`: skip hanya `!eligible && bHasHitWall`.

### 3. CWorld::TriggerExplosionSectorList gaya objek

TERAMATI disasm orig 0x50B510-0x50B59C:
- pengurang forceMag `mass*dot`, bukan `dir.z*dot`;
- `turnForce = moveForce * fminnm(turnMass/mass, scale)`
  (slot stack dir ditimpa moveForce), bukan
  `dir*turnRatio`;
- invDist/dir.z/ratio fmaxnm/fminnm, bukan
  std::max/min (NaN).
Batch57 explosion mass=0: orig ApplyTurnForce
(0,0,0), rev NaN. `World.cpp` disesuaikan.

## Fix fixture/adapter

### 4. batch3+batch4 alpha list sentinel inline

m_alphaEntityList/m_alphaUnderwaterEntityList objek
inline 168B, bukan pointer fab18. PreRender jalan
link=list+0x20, sentinel=list+0x28 (disasm
0x4F4E5C); seed fab18 batch57 tak terbaca, batch57
renderer tetap crash kedua sisi sesudah VIRT@144.
Seed `gptrToGlobal(list,0x20,list,0x28)` per sisi
(pola wave18). Batch4 helper gptrToGlobal ditambah
(pola batch3), commonSeed sama.

### 5. batch3 firerope extinguish

- Nol-kan seluruh gFireManager 3368B di seed: sisa 59
  fire snapshot tak ter-seed bisa aktif sampah ->
  crash sesudah Play (batch57 sig11/sig6).
- Strength 10.5, bukan 10.0: damage 0.01 mengubah
  int 10->9.99; 10.5->10.49 int tetap.

### 6. batch3 loaders baris section well-formed

Baris lama col/car/end + link/mods/wheel/end
malformed: LoadVehicleColours state col membaca
"car" sebagai warna lalu scan '#' tak terbatas
(quirk orig 0x557F90), konsumsi bergeser per sisi
(batch57 logdiff@71 GetModelInfo("link") vs
FindFxSystemBP sampah). Ganti format CARCOLS/CARMODS
asli: section ditutup end, warna membawa '#'.

### 7. batch3 playercam statics revName

revName wajib prefix `rev_` (RevSymNamed menolak
selain itu -> shared, seed/snapshot rev tak menyentuh
statics rev; batch57 Top/Base hash beda ret sama).
lastPos rev terpecah tiga float `.0/.1/.2` (nm
libgtarev.a): dipetakan per komponen ke
fLastPosnCalcuation+0/+4/+8. Guard lastPos rev tidak
ada (init trivial), entri guard tetap shared.

### 8. batch4 GangWarGoingOn spec

Fungsi statis tanpa argumen; spec "p" mencatat sampah
register x0 (batch57 firerope F19 vs F22). Spec "".

## BELUM TERBUKTI / sisa

- batch2 init crash sig11 utuh — tidak disentuh.
- batch4 cam/camdw GetTaskSwim vs JetPack/Normalise:
  orig FollowPed_SA Swim XOR JetPack + parachute
  kondisional (disasm 0x4A23xx-0x4A24xx), rev
  disederhanakan; belum dibuktikan adapter vs source.
- batch4 camera CameraColDetAndReact crash kedua sisi,
  player orig crash sesudah IsTargetingActive,
  worldphys VIRT@80 GetBoundRect vs ApplyTurnSpeed
  (log 325 vs 10), loaders/render `asing` sisa —
  belum dibuktikan source vs seed.
- Semua fix BELUM TERBUKTI sampai rerun perangkat.

## Syntax-check host (bukan bukti verified)

NDK `27.3.13750724`, `aarch64-linux-android21-clang++
-O2 -std=c++17 -fPIC -fsyntax-only`:

- `Physical.cpp`, `World.cpp` (`-Isource`): OK
  (warning offsetof lama saja)
- `test_batch3_coremath.cpp`, `test_batch4_coremath.cpp`
  (`-Idevice-test/native`): OK

## Rerun yang disarankan

`batch2_coremath`, `batch3_coremath`, `batch4_coremath`,
`batch3world` (regresi), `wave23` — di perangkat oleh
integrator. Perhatian khusus: dettach ApplyTurnForce
attach tipe1, ProcessShift VIRT@128+scanCode,
explosion ApplyTurnForce nol, renderer PreRender lewat
alpha sentinel, extinguish tanpa KillFx/Play crash,
loaders setupcommon tanpa sampah, playercam statics
Top/Base/lastPos, firerope batch4 GangWarGoingOn
tanpa argumen.

**Tidak ada klaim verified dari slice ini.**
