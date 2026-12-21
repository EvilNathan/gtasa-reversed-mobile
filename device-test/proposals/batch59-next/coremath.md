# Pemetaan batch59 — CORE/MATH (sesudah batch58)

- Basis TERAMATI: HEAD `6a89b52` verified 15.566/18.265;
  ledger Core/Math 1.364 = 1.093 verified + **271 reversed**.
  Batch58 coremath masih di working tree (proposal
  `device-test/proposals/batch58/coremath-world.md` +
  `Physical.cpp`/`World.cpp`/`test_batch3_coremath.cpp`/
  `test_batch4_coremath.cpp`), **belum rerun perangkat**
  saat pemetaan ini ditulis. Jadi batch59 di bawah
  kondisional: baca firstFail rerun batch58 dulu, jangan
  tumpuk fix di atas firstFail batch57 yang sudah
  disentuh batch58.
- Pemetaan ini tidak mengklaim verified, tidak edit
  source/test/ledger, tidak commit/device.

## Inventaris 271

TERAMATI dari ledger + jsonl batch57
(`~/workspace/gtasa-results/2026-12-21-batch57/`):

- **135 reversed** ada di case coremath yang ikut rerun
  12 grup: batch2 = 7, batch3 = 51, batch4 = 77.
- **136 reversed di luar** case rerun itu (klaim grup
  batch/batch5/wave/world/audioweap lama; lihat cluster H).
- Per class sisa 271: CCam 37, CFileLoader 36, CWorld 30,
  free 23, CCamera 21, CPhysical 18, CRenderer 16,
  CPlayerInfo 7, CEntity 6, CGame 6, CPad 6, sisanya ≤5.

| Case (batch57) | rev | checks/fail | disentuh batch58? |
|---|---:|---:|---|
| batch2 init | 4 | crash sig11 utuh | tidak |
| batch2 physical | 3 | 6/1 | ya: Dettach ApplyTurnForce gerbang `turn` |
| batch3 renderer | 14 | 7/3 | ya: alpha sentinel inline |
| batch3 world | 8 | 7/1 | ya: explosion mass·dot + turnForce |
| batch3 physical | 6 | 6/2 | ya: ProcessShift gate OR |
| batch3 firerope | 7 | 8/2 | ya: nol FireManager + strength 10.5 |
| batch3 loaders | 11 | 8/1 | ya: baris CARCOLS/CARMODS well-formed |
| batch3 playercam | 5 | 6/2 | ya: revName `rev_` + lastPos per komponen |
| batch4 cam | 14 | 45/33 | tidak |
| batch4 camdw | 13 | 42/12 | tidak |
| batch4 camera | 13 | 42/36 | tidak |
| batch4 worldphys | 7 | 24/21 | tidak (sink Multiply3x3 dicabut batch57) |
| batch4 player | 4 | 15/6 | tidak |
| batch4 firerope | 6 | 21/6 | sebagian: spec GangWarGoingOn `""` |
| batch4 loaders | 10 | 33/30 | sebagian: alpha sentinel (commonSeed) |
| batch4 render | 10 | 33/3 | sebagian: alpha sentinel (commonSeed) |

`batch3world` 39/39 + `wave23` 10/10 batch57: regresi
saja, jangan disentuh.

## Cluster + adapter/fix, urutan kerja

### A. batch4 camera — seed `gpCamColVars` (adapter, termurah)

13 rev, 36/42 fail, firstFail crash **kedua sisi** di
`CALL CCamera::CameraColDetAndReact` sebelum sink apa pun.
TERAMATI: `Camera.cpp` CameraColDetAndReact langsung
deref `gpCamColVars->m_f[0]`; tabel global test memuat
`gpCamColVars` (8B) dan `gCamColVars` (672B) tetapi
commonSeed tidak pernah menautkan keduanya → pointer
ter-seed nol kedua sisi. INFERENSI kuat ini akar crash
utama #0 (dan menutupi 12 klaim camera lain).

Fix adapter di `test_batch4_coremath.cpp` commonSeed,
pola batch58: `gptrToGlobal("gpCamColVars",0,"gCamColVars",0)`
+ isi `gCamColVars.m_f[0..5]` nilai masuk akal non-nol
(radius scalar, cap, minDist, near-clip…) per sisi via
`gw<float>`. Varian `gCurCamColVars` <4 / 4–9 / ≥10
(gerbang minDist + bike di source). Cek juga statics
CameraColDetAndReact (`lowestZ`, `lowestZModel`,
`camPosCached`) revName-nya — pola playercam batch58:
tanpa prefix `rev_` seed/snapshot rev tak menyentuh
statics rev. Source hanya diubah bila disasm membuktikan
divergensi sesudah seed benar.

### B. batch4 render + loaders — `asing` (adapter)

Render hanya 3/33 fail, loaders 30/33, firstFail keduanya
`asing` (ptrTag tak dikenal; selalu fail). Batch58 alpha
sentinel di commonSeed mungkin sudah menutup sebagian
render — nilai dari rerun batch58 dulu.

- Render (10 rev): identifikasi sink arg/ret `asing`
  pertama sesudah rerun; pola lama = preset/seed pointer
  ke storage yang bukan fab/global terdaftar. Tambah
  preset fab atau seed global, bukan exclude.
- Loaders (10 rev): TERAMATI commonSeed hanya memberi
  6 baris `g_lines` generik untuk 10 loader berbeda
  (LoadLevel/LoadObjectTypes/LoadScene/Load2dEffect/
  Init2/TempColModels/TimeCycle/Melee/Handling/Weapon).
  Terapkan pelajaran batch58 batch3: baris well-formed
  **per loader** (section ditutup `end`, format asli),
  di-seed di lambda skrip masing-masing, bukan satu
  daftar generik yang konsumsinya bergeser per sisi.

### C. batch4 player — seed `Players[0]` (adapter)

4 rev, 6/15 fail; firstFail orig crash sesudah sink
`CCamera::IsTargetingActive(TheCamera,F15,ret=0)`, rev
jalan. TERAMATI commonSeed: `Players+0 = fab19`
(CPlayerInfo fabrikasi) padahal `Players` array inline
`CPlayerInfo[2]` stride 0x1D8, jadi `Players[0].pPed`
seharusnya ped (fab15) seperti `Players[1].pPed` yang
diperbaiki batch57 di `+0x1D8`. INFERENSI: tipe salah di
`+0` membuat orig membaca field ped dari buffer
playerinfo. Fix: `Players+0=fab15`, field wanted/data
di offset aslinya (cek layout CPlayerInfo, jangan tebak
`+8`), `+0x1D8=fab15` dipertahankan. BELUM TERBUKTI
sampai rerun; bila orig tetap crash sesudah
IsTargetingActive, telusuri deref berikutnya dari disasm
CPlayerInfo::Process 0x4ED8B0, bukan tambah preset buta.

### D. batch4 firerope — sisa sesudah spec GangWar

6 rev, 6/21 fail; firstFail batch57 (GangWarGoingOn
sampah register) sudah difix batch58. Jangan kerjakan
sebelum firstFail baru rerun batch58 terbaca. Kandidat
berikutnya pola lama: spec sink statis lain di
CPad::Update/UpdatePads + CRope::Update, preset
FireManager (pola nol-kan batch58 batch3 bila snapshot
fire sampah muncul).

### E. batch4 cam + camdw — FollowPed_SA disederhanakan (source)

27 rev (14+13), fail 33/45 + 12/42; cluster terbesar di
rerun. TERAMATI firstFail: cam logdiff@6 orig
`GetTaskSwim(null,ret=F22)` vs rev `GetTaskJetPack`;
camdw logdiff@1 orig GetTaskSwim vs rev
`CVector::Normalise`. Source rev
`CCam::Process_FollowPed_SA` (Cam.cpp akhir file)
memanggil Swim+JetPack+Parachute+Duck tanpa syarat
sesudah IsPlayer (fix batch57), sedangkan catatan
batch58: orig Swim XOR JetPack + parachute kondisional
(disasm 0x4A23xx–0x4A24xx), badan orig 7.152B vs rev
±87 baris ringkas. Process_Cam_TwoPlayer rev juga
ringkasan (loop PlayerVehicle lalu CalcSource/TestLOSs)
tanpa jalur FollowPed yang terlihat di log orig.

Urutan: (1) baca urutan panggilan + gerbang persis dari
disasm FollowPed_SA sampai logdiff berikutnya, samakan
kondisi Swim/JetPack/Parachute/Duck di source;
(2) baru adapter preset (mis. GetTaskSwim null vs F22
untuk membuka cabang jetpack) — preset tidak boleh
menutupi divergensi urutan panggilan; (3) camdw
telusuri kenapa orig masuk FollowPed (seed
Players/PlayerVehicle preset fab16) vs rev Normalise.
Statefields bCamCollideWithPeds/Objects hash beda di
kedua case: cek revName/shared global itu sesudah log
selaras, jangan duluan.

### F. batch4 worldphys — VIRT@80 asimetri virtual/inline

7 rev, 21/24 fail; firstFail logdiff@3 orig
`VIRT@80(F1,ret=rect)` log 325 vs rev
`ApplyTurnSpeed` log 10, scanCode state beda.
TERAMATI: slot10 GetBoundRect di orig dispatch virtual
ke virtRectStub preset, di rev `GetBoundRect()` inline/
direct sehingga tak ada log — asimetri pola yang sama
dengan Multiply3x3/CrossProduct yang sink-nya dicabut
batch56–57. Adapter: exclude/normalisasi log VIRT@80 di
case worldphys **hanya bila** rect preset = rect hasil
rev dari seed model (samakan preset vec/f dengan bound
modelSeed fab5), kalau tidak scan sektor kedua sisi
tetap beda (325 vs 10) dan exclude hanya menyembunyikan
gejala. Seed sektor hanya (60,60) sedangkan entity
fab1 di origin: cek apakah rect kedua sisi memang
menjangkau sektor ter-seed; sesuaikan seed sektor/pos
entity agar scan menyentuh node yang sama. Source
ProcessCollision/ProcessShift hanya bila disasm
membuktikan gerbang beda (pola fix ProcessShift batch58).

### G. batch2 init — crash utuh, pecah skrip dulu (adapter)

4 rev (SurfaceInfos_c::Init, CPedStats::Initialise,
CUserDisplay::Process, CHud::Initialise), crash sig11
seluruh case sejak lama, guard batch45–56 tidak
menangkap nama skrip. Jangan tebak source. Adapter:
pecah per klaim seperti split batch56 (satu skrip per
simbol, seed sama) agar crash terlokalisasi ke satu
Initialise; CHud::Initialise koordinasi slice HUD agar
tidak dobel. Sesudah terlokalisasi, pola seed global
inline/sentinel (batch58) adalah kandidat pertama.

### H. 136 di luar rerun — audit pemilik grup (integrator)

TERAMATI: 136 reversed tidak ada di case coremath rerun;
per class didominasi CFileLoader 29, CWorld 21, free 13,
CCam 10, CCamera 6, CGame 6, CEntity 5. Mereka terklaim
di file grup lama (batch/batch5 coremath, wave20/23/51/
52/56/62, world, audioweap) yang tidak ikut 12 grup
rerun, jadi tidak akan pernah naik verified lewat jalur
sekarang — atau ter-veto silang oleh case gagal di grup
lain. Ini keputusan integrator, bukan worker slice:
tambah grup pemilik ke rerun, atau pindah klaim ke case
coremath aktif, per simbol dengan alasan tercatat.
Pengecualian jujur: `IdleThread` 0x4D7B84 4B badan
`b .` tak pernah kembali (header test_batch5_coremath)
— A/B tidak jujur, jangan diklaim; sisa ditolak lama
batch4 (18 simbol + 2 gdtor) tetap ditolak tanpa alasan
baru.

## Urutan batch59 yang disarankan

1. Rerun batch58 dulu (integrator, perangkat):
   `batch2_coremath batch3_coremath batch4_coremath
   batch3world wave23`. Semua cluster di bawah dibaca
   dari firstFail **baru** hasil rerun itu.
2. A camera seed gpCamColVars (adapter murni, membuka
   13 klaim yang tertutup crash).
3. B render/loaders `asing` + baris per loader; C player
   seed Players[0]. Ketiganya adapter, satu file test.
4. D firerope dari firstFail baru; G init split skrip.
5. F worldphys rect/sektor, lalu E cam/camdw source
   FollowPed_SA per disasm (paling besar, terakhir agar
   tidak menutupi firstFail cluster murah).
6. H audit 136 oleh integrator paralel; tanpa itu
   plafon coremath dari rerun sekarang = 135 dari 271.

Aturan tetap: satu cluster per perubahan, exclude sink
hanya untuk asimetri inline/virtual terbukti, spec sink
statis tanpa `p`, seed inline-object pakai gptrToGlobal,
baris loader well-formed. Verified hanya naik sesudah
rerun A/B di perangkat + veto integrator; syntax-check
host bukan bukti.

**Tidak ada klaim verified dari pemetaan ini.**
