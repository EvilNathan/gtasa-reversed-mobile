# Batch60 — CORE/MATH (triase batch59 + fix adapter)

- Basis TERAMATI: HEAD `f99ea01`, hasil
  `~/workspace/gtasa-results/2026-12-22-batch59/`
  batch2_coremath 8/9, batch3_coremath 5/8,
  batch4_coremath 2/9. Proposal batch59-next
  cluster A (gpCamColVars) + C (Players[0]) sudah
  menutup crash camera utuh + player pass; sisa
  firstFail baru di bawah.
- Fix batch60 ini adapter murni di
  test_batch{2,3,4,5}_coremath.cpp; tanpa edit
  source Core (tidak ada divergensi source yang
  terbukti dari firstFail batch59 tanpa disasm),
  tanpa commit/perangkat/ledger. Syntax-check host
  `g++ -fsyntax-only -std=c++17` 4 file OK.
  **Tidak ada klaim verified dari batch ini**;
  verified hanya sesudah rerun A/B perangkat.

## Fix batch60 (per firstFail batch59)

1. **batch3 loaders** (8 checks/1 fail, logdiff@86
   GetEntry orig `127` vs rev `-1`, state
   ms_aInfoForModel beda): TERAMATI bug indeks
   semantik `getentry` di batch3/4/5 — spec
   `ppqs` = this,&info,&model,name tetapi sem
   menulis fab ke `*argsX[0]` (gModelInfoAccelerator)
   dan id 400 ke `*argsX[1]` (modelInfo), model tak
   pernah terisi. Fix: fab→argsX[1], id→argsX[2];
   spec `ppqs`→`ppps` (`q` mencetak *model
   pra-panggilan yang tak terinisialisasi di orig).
2. **batch4 camera** (42/33, logdiff@1
   ImproveNearClip CheckPeds vektor sampah
   `(497423f0,b400007e,0)` vs `(…,6d6345c4,e4402941)`):
   TERAMATI spec sink `pVVr` kelebihan satu arg —
   CheckPeds statis 3 arg (source,front,&dist),
   `V` kedua membaca &dist sebagai CVector dan `r`
   membaca register berikutnya. Fix spec `pVr`
   (batch4/5). BELUM TERBUKTI apakah rev
   ImproveNearClip memakai hasil CheckPeds/dist
   sesudah panggilan (rev membuangnya); firstFail
   rerun berikutnya yang menentukan, jangan tebak
   source sekarang.
3. **batch3 firerope** (8/1, orig crash sig11 di
   TryToStartFireAtCoors sesudah FxSystem::Play,
   log 6 vs 17): INFERENSI kuat overflow stack
   semantik — `vertline`/`colmodels`/`spherebox`
   memset `cp` 0x40 padahal CColPoint 0x2C
   (VALIDATE_SIZE ColPrimitives.h), pola persis
   FxPrtMult ctorzero batch59. Fix memset 0x2C
   (batch3/4/5, 2 titik per file). Bila orig tetap
   crash sesudah Play, tail TryTo/StartFire perlu
   disasm, bukan preset baru.
4. **batch4 worldphys** (24/21, logdiff@3 orig
   GetBoundCentre(F1,stack) log 644 vs rev
   ApplyTurnSpeed log 9): exclude sink 591
   GetBoundCentre(CVector&) dari case worldphys
   (71→70 sink), pola batch55 batch3 physical —
   centre preset perekam (1,2,3) membuat scan
   sektor orig jauh beda dari centre asli inline
   rev; badan asli kedua sisi menghitung centre
   sama dari seed model, simbol itu tidak diklaim
   di case ini.
5. **asing tanpa konteks** (batch3 renderer 7/3,
   batch4 loaders 33/30, batch4 render 33/3 —
   firstFail hanya `asing`): runScripts kini
   menyertakan baris log pertama ber-`asing`
   (orig dulu, lalu rev, maks 100 char) di reasons
   batch2/3/4/5. Ini diagnostik, bukan fix;
   identifikasi sink/arg asing menunggu rerun.

## Sisa belum disentuh (urutan rerun berikutnya)

- **batch2 init** crash sig11 utuh tanpa nama
  skrip walau sudah dipecah per klaim + guard luar
  per skrip + checkpoint (batch52/56). INFERENSI
  crash di luar guard (setupCase/registrasi/
  handler rekursi) — perlu bukti perangkat
  (checkpoint mana terakhir) sebelum edit apa pun.
- **batch4 cam** (45/33, logdiff@2 orig
  GetTaskClimb(null,ret=F22) vs rev
  GetCameraTargetPos): rev CCam::Process memanggil
  GetTaskClimb sekali; orig tampaknya sekali lagi
  sebelum itu. Perlu urutan panggilan persis dari
  disasm CCam::Process 0x49EEBC, bukan preset.
  State bCamCollideWithPeds hash beda menyusul
  sesudah log selaras.
- **batch4 camdw** (42/12, logdiff@1 orig
  GetTaskSwim vs rev CVector::Normalise):
  Process_Cam_TwoPlayer rev ringkasan tanpa jalur
  swim/FollowPed orig. Source per disasm
  0x4Axxxx TwoPlayer, sesudah cam.
- **batch4 firerope** (21/3, CRope::Update state
  F22+0x808… beda kecil banyak node): sesudah fix
  loop inklusif batch59 log rand selaras, sisa
  beda float 1-ulp-kelas di aCoors/aSpeeds —
  urutan aritmetika/damp/Length per disasm
  CRope::Update, jangan ubah loop lagi tanpa bukti.
- **batch3 renderer / batch4 loaders+render
  asing**: dari konteks asing rerun batch60,
  preset fab/seed global untuk ptr itu; loaders
  batch4 tetap kandidat baris well-formed per
  loader (proposal batch59-next B) bila asing-nya
  dari konsumsi baris generik.
- Cluster H proposal batch59-next (136 reversed
  di luar rerun) tetap keputusan integrator.

## Rerun yang diminta integrator

`batch2_coremath batch3_coremath batch4_coremath`
(+ batch5_coremath bila grup itu ikut, karena
fix getentry/CheckPeds/cp menyentuh file-nya).
Baca firstFail baru per case; satu cluster per
perubahan berikutnya.
