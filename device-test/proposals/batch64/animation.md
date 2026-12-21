# Batch64 ANIMATION — stream module tak pernah terbuka, sumbu IK, desc clothes

Basis: HEAD `acce3f9`, hasil batch63
`animation_wave15.jsonl`: 639 case, 612 pass / 23 crash /
4 fail. Edit hanya `test_wave15_anim.cpp` dan file ini;
source animation tidak diubah. Tanpa perangkat/commit.
Semua di bawah BELUM TERBUKTI sampai rerun A/B integrator;
syntax-check host `g++ -fsyntax-only` lolos.

Sisa batch63: manager load 9 crash (57 base/_v/_w/_x/_y,
58 x2, 59 x2), cutscene 14 crash (23/31/32/33/34/35/38
x2) + cutscene_36 fail x2, ikchain_23 fail x2.
Batch63 yang sembuh terkonfirmasi: heap WhereShould/
MoveMemory, Finish/Skip, CreateCutsceneObject,
bonenode_11_w, manager_56_v (pensiun base benar).

## Fix yang sudah diterapkan

1. **Akar manager+cutscene load: nama mangled salah
   panjang** — TERAMATI: `seedEngine` membuka stream
   module dengan `"_Z13_rwStreamModuleOpenPvii"`, padahal
   `_rwStreamModuleOpen` 19 karakter (ledger
   `_Z19_rwStreamModuleOpenPvii`; slice rw memakai _Z19_
   dan stream-nya pass). `fnOpt` tak pernah resolve, free
   list stream tak pernah dibuat, semua `RwStreamOpen`
   di slice ini crash/null. Itu menjelaskan manager_57
   crash di SEMUA mode payload batch63 termasuk numAnims
   0 (parser tak pernah tercapai), manager_58/59
   (RwStreamOpen filename), dan cutscene_31..35
   (postload/preload/overlay membuka ANIM\CUTS.IMG).
   Fix satu kata: `_Z13_` → `_Z19_`. Varian diagnostik
   _w/_x/_y dipertahankan sebagai coverage mode payload.
2. **ikchain_23 fail x2** — batch63 speed 30/limit ±90
   masih fail aux @896 (orig=38 rev=26). Move standalone
   (ikchain_10) dan Blend standalone (bonenode_11_w)
   pass, jadi INFERENSI akar numerik di kombinasi:
   sumbu rotasi miring (~(0.89,-0,44,0)) membuat
   `Limit` menjalankan roundtrip QuatToEuler/EulerToQuat
   penuh (asin/atan2 aproksimasi orig vs libm rev)
   sebelum slerp Blend. Khusus Update: target x=0,
   dirTarget di bidang YZ, sumbu rotasi murni +X —
   quat satu sumbu yang sama dengan yang di-blend
   bitwise-clean oleh bonenode_11_w. Jalur
   Update/Move/Limit/Blend sama, geometri
   well-conditioned.
3. **Clothes desc null (Build/LoadCutsceneData)** —
   TERAMATI source: keduanya mulai
   `RebuildPlayerIfNeeded` → deref
   `*(playerData+8)` (m_pClothes) yang di fixture null,
   crash sebelum apa pun. Sekarang desc 0x78 di ekor
   entity (fat/strength +0x70/+0x74); khusus dua entry
   itu fat/strength di-stamp dari `GetStatValue(21/23)`
   sisi sendiri sehingga cek exact-inequality jadi
   no-op kedua sisi. BuildCutscenePlayer masuk
   fileEntry (LoadCdDirectory ReadDirFile
   TEXDB\PLAYER.IMG); sandbox dapat PLAYER.IMG +
   CUTS.IMG berheader ident+count 0 (sebelumnya
   CUTS.IMG kosong, count dari read gagal —
   TERAMATI Directory.cpp). Crash diperkirakan pindah
   lebih dalam (ConstructPedModel/CreateSkinnedClump
   butuh skin clump + geometri clothes nyata); belum
   ada klaim untuk dua simbol ini.
4. **cutscene_36 fail x2** — diff globals @33048 =
   `ms_aInfoForModel[7].m_nextIndex` (peta offset
   globals terverifikasi dari fail @43148 integrator
   batch63), orig=cb (26315 = sentinel requested-end,
   sesuai AddToList head-insertion) rev=e6, akar BELUM
   TERBUKTI. Global yang dibaca jalur ini tapi belum
   terdaftar kini diregistrasi + di-zero identik per
   sisi: `ms_disableStreaming`, `ms_channel[2]`
   (status 0 = STATUS_IDLE), `ms_bLoadingBigModel`,
   `CGame::currArea`, `gGenerateCopsOnBikes`,
   `gTimeBeforeChangeVehicles` (orig .data vs rev BSS
   bisa membelokkan pilihan level StreamCopModels).
   Breadcrumb stderr `loadevery before/after`
   (sr.next, m7.next/prev/status per sisi) untuk
   melokalisasi bila masih fail — integrator wajib
   menangkap stderr kali ini.

## Ekspektasi rerun (BELUM TERBUKTI)

- Case tetap 639 (tanpa case baru/pensiun; veto lama
  manager_56 sudah pensiun batch63, tak ada veto lain
  di slice).
- Target konservatif **626 pass / 11 crash / 2 fail**:
  manager 9 crash → pass (3 simbol), cutscene
  postload+loading 4 crash → pass (FindItem miss di
  dir kosong, stream kini terbuka), ikchain_23 x2 →
  pass. Bonus tak dihitung: preload/overlay bisa ikut
  maju (MakePlayerSafe(true)/DrasticTidyUp masih
  dalam), cutscene_36 bisa sembuh dari seeding global.
- Plafon klaim baru **+6 simbol**: CAnimManager::
  LoadAnimFile(stream), LoadAnimFile(name),
  LoadAnimFiles, CCutsceneMgr::LoadCutsceneData_postload,
  LoadCutsceneData_loading, IKChain_c::Update.
  Bonus: LoadEverythingBecauseCutsceneDeletedAllOfIt
  bila seeding global menyembuhkan diff-nya.

## Sisa frontier (tak disentuh selain poin 3-4)

- **BuildCutscenePlayer + LoadCutsceneData (4 crash)**:
  sesudah desc, ConstructPedModel →
  CreateSkinnedClump butuh atomic skin + hierarki +
  geometri clothes dari CD; fabrikasi bertahap, jangan
  seed membabi buta.
- **Preload + overlay (4 crash)**: MakePlayerSafe(true)
  (fire/explosion/projectile/task), RemoveCurrentZones/
  DrasticTidyUpMemory. Postload di dalam preload bisa
  ikut sembuh, sisanya live-state.
- **RemoveEverything (2 crash)**: world/colstore/radar/
  drastic tidy; lane bEverythingRemoved=true tak bisa
  di-prime dari fixture (TU static).
- **LoadEverything fail (2)**: menunggu breadcrumb
  rerun bila seeding global belum menyembuhkan.

## Catatan integrator

- Rerun `animation_wave15` penuh (639 case); cases.inc
  tidak berubah (tanpa case baru), regen tidak wajib
  kecuali prosedur standar.
- Tangkap stderr: breadcrumb `loadevery before/after`
  + `stream-open modeN`/`stream=<ptr>` manager_57*.
- Risiko regresi terbesar: stream module kini benar-
  benar terbuka di SETIAP runOne — entry yang selama
  ini pass dengan RwStreamOpen gagal bisa mengambil
  jalur lebih dalam (di slice ini pemakai RwStreamOpen
  hanya manager load + cutscene load, semua crash
  sebelumnya; INFERENSI risiko rendah). Free list
  stream dibuat ulang tiap run (pola slice rw).
- Global baru mengubah ukuran snapshot globals semua
  case; desc clothes mengubah snapshot entity semua
  case — awasi regresi diff di case yang sebelumnya
  pass.
