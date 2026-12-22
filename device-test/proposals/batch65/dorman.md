# Batch65 DORMAN — wave92/93/111 source-order fix + split fclass

Basis HEAD `5343bed` (verified 15.979/18.265). Batch64 grup run
events 77/77 + models 23/23 tuntas; grup dorman events/models/
tasks lain masih crash/fail dari run historis
`~/workspace/gtasa-results/2026-12-19-58cd5be/` (wave92 fail 5,
wave93 fail 4, wave111 fail 2, fclass crash 3 + fail 1 di slice
ini). Worker ini hanya mengedit: `source/game/Events/
EventHandler.cpp`, `source/game/Task/
TaskComplexProstituteSolicit.cpp`, test
`test_batch61_unclaimed.cpp` (+seksi b65), `test_wave25.cpp`
(pensiun 4 case fclass), `test_wave92.cpp`/`test_wave93.cpp`
(model), `test_wave111.cpp` (seed), + proposal ini. Tidak
perangkat/build/commit/file bersama/samptest/lib/aset.
`cases.inc` regen integrator. Label: TERAMATI = hasil run
historis/baca langsung; INFERENSI = akar dari firstFail;
BELUM TERBUKTI = menunggu rerun koordinator. Tidak ada klaim
verified dari slice ini. Koordinator wajib menjalankan grup
`events`, `models`, **`wave92`, `wave93`, `wave111`** (tiga
terakhir di luar 31 grup batch64) agar fix ini terangkat.

## 1. Wave92 fail 5 — akar source (TERAMATI firstFail 19 Des)

- `w92_ev_attractor` @4: orig `EventType(event)->27` pada
  skenario entity-ada, rev diam (short-circuit `!entity &&
  EventType`). Fix: `EventType(*event)==27 && !entity` —
  GetEventType tanpa syarat.
- `w92_ev_passive` @5: orig `GetPedsGroup(ped)->null` pada
  simplest moveState 0 + flag inVehicle mati, rev return di
  guard still sebelum GetPedsGroup. Fix: hitung moveState +
  GetPedsGroup sebelum guard still/inVehicle. Urutan
  IsPedGoingForCarDoor sesudah guard BELUM TERBUKTI (firstFail
  hanya membuktikan GetPedsGroup).
- `w92_ev_lowanger`/`highanger` @4: orig `NewTask(80)` sebelum
  `FindPlayerPed(-1)`, rev `MakeKillPedOnFoot(FindPlayerPed)`
  membalik urutan sink. Fix: alokasi dulu lalu ctor dengan
  `FindPlayerPed(-1)` untuk cabang kill (0x3E8) dan flee
  (0x38F); HighAnger rev memanggil LowAnger internal.
- `w92_ev_water`: log orig=rev, model test salah hitung clamp
  (0.2/0.68 pendekatan). Model diperbaiki ke nilai float
  persis `vel=(0.191156,-0.058817)`; source tidak diubah.

## 2. Wave93 fail 4 — akar source (TERAMATI firstFail)

- `w93_ev_whizz` @8: orig memanggil `GetTaskDuck` ketiga kali
  pada jalur duck valid (cek ada, cek field +0x16, argumen
  RestartTask); rev hanya dua. Fix pola tiga panggilan.
- `w93_ev_revive` @9: say id orig `179`, rev `-65357`
  (0xFFFF00B3). Fix source `MakeSay(0xB3,-1)` + model test
  `id=179`. Situs MakeSay lain (0xFFFF001C) tidak disentuh —
  belum ada bukti A/B untuknya.
- `w93_ev_collide` @1: orig `IsGoToTask(simplest)` pada
  taskType 200, rev dispatch dulu. Fix: `goTo=IsGoTo(simplest)`
  sesudah guard other-null, sebelum dispatch; dipakai ulang di
  cabang avoid.
- `w93_ev_deadped` @1 skrip player: orig `GetTaskFighting`
  sebelum guard jarak >=0.75, rev jarak dulu. Fix: fighting
  check dipindah sebelum hitung jarak. Urutan IsLooking/camera
  terhadap jarak BELUM TERBUKTI.

## 3. Wave111 tasks dtor fail 2

- `w111_task_dtor_prostitute` @3: player null, flags16 orig
  `ffff` rev `feff` — rev membersihkan m_bSexCamModeEnabled
  di luar blok player. Fix source: pembersihan di dalam blok
  `if (player)`.
- `w111_task_dtor_handsignal` @2: animId orig != rev karena
  dumpHand membaca int32 di self+0x18 yang di-seed pointer
  punter (low32 alamat fixture beda per sisi) — bug test,
  bukan source. Fix: `setHand` men-seed animId=321.

## 4. Split fclass dorman ke grup run (+5 case, 6 simbol)

Case lama `fclass/events_object_collision|events_danger|
events_ped_friend` crash signal 11 (driver pool/ctor asli,
pola yang sama dengan events batch62) dan
`fclass/models_common_texd` fail `FindTextureCB/
gDefaultFindCB` (static lokal orig tak terjangkau nama).
Keempatnya dihapus teksnya dari `test_wave25.cpp` (pensiun,
anti-veto pola batch64) dan diganti GOT-recorder di
`test_batch61_unclaimed.cpp` grup run:

- `events/b65_ev_object_collision` (ComputeObjectCollision-
  Response): IsGoTo 0/1, moveState 1, object null, headOn 1.
- `events/b65_ev_object_collision_passive`: object null,
  inVehicle, moveState 1, IsGoTo 0, jalur ctor.
- `events/b65_ev_danger`: danger null, kendaraan bukan/sudah
  driver (CarDriveMission + vtable FleeScene), 0x2D6 tanpa
  kendaraan, flee 0x38F (SmartFlee global fabrikasi), asing.
- `events/b65_ev_ped_friend`: 200, attractor 0x102/0x105/
  0x106 (vtable Run/Sprint + field 6/7), asing, solicit
  FindTaskByType ada/byte inVehicle/jalur ctor.
- `models/b65_models_common_texd` (Use+Stop): urutan
  Use->Stop->Stop membuktikan gDefaultFindCB lokal kedua DSO
  tanpa mengakses static-nya (Stop pertama memasang sentinel
  hasil Get saat Use, Stop kedua null); Set(FindTextureCB)
  ditag dari alamat pair per sisi.

Sink/global wajib slot GOT kedua DSO, setup gagal berlabel
bila hilang. Model hadir+absen per skrip.

## 5. Yang tidak dikerjakan / sisa dorman slice ini

- Models wave57/58 (DisableEnvMap/SetEnvMapCoeff/env-atomic/
  coeff-atomic/set-editable/shutdown/coeff-cb): fail slot GOT
  data static orig `_ZL19pMatFxIdentityFrame`/
  `_ZL16gStoredMaterials` (akses adrp langsung, tanpa GOT) +
  rev slot `RpMatFXMaterialSetEnvMapCoefficient` hilang.
  Akar teridentifikasi, fix jujur butuh seed static orig via
  offset dikenal (0xB8EB68/0xB8DB50) + keputusan sink internal
  rev — tidak dipaksakan batch ini. 7+ simbol Models tetap
  reversed di grup dorman itu; wave59/108/126/130-135 crash/
  fail lain juga belum disentuh.
- Tasks tasks_wave10 (11 simbol ProcessPed/SetUpIK/dll) +
  tasks_wave11 (15 simbol): semua case pengklaim crash
  signal 11 historis, tanpa firstFail; butuh split recorder
  per fungsi seperti fclass, belum batch ini.
- Events sisa reversed sesudah slice ini bila rerun pass:
  33 - 9 (wave92/93) - 4 (b65) = 20 badan besar
  Compute*/damage-anim; Models 37 - 2 = 35; Tasks 32 - 4
  (wave111 dtor) = 28.

## 6. Delta & verifikasi lokal

- Plafon verified bila rerun pass: **+19** dari slice ini
  (wave92 5 + wave93 4 + wave111 4 + b65 6), syarat grup
  wave92/wave93/wave111 ikut dijalankan; dari 31 grup batch64
  saja hanya +6 (b65 events/models).
- Syntax-check host `g++ -fsyntax-only -std=c++17 -Wall
  -Wextra` lolos: test_batch61_unclaimed, test_wave25 (2
  warning cast lama seksi lib01), test_wave92, test_wave93,
  test_wave111, EventHandler.cpp,
  TaskComplexProstituteSolicit.cpp.
- Scan regex DT_TEST read-only: tidak ada nama case duplikat;
  5 case b65 terdaftar dengan klaim reversed persis di atas;
  fclass sisa 6 case osw/war (slice lain). Angka total scan
  tidak dilaporkan sebagai final karena worker paralel
  mengedit file lain bersamaan.
- BELUM TERBUKTI: belum build APK/rerun perangkat, cases.inc
  belum diregen. Risiko: (a) urutan sink sesudah firstFail
  (passive goingForDoor, deadped IsLooking/camera) bisa
  membuka diff berikutnya — akan muncul sebagai log beda
  berlabel, bukan crash; (b) sink b65 (WalkRoundObject/
  CarDriveMission/ProstituteSolicit/attractor ctor,
  RwTextureGet/SetFindCallBack) slot GOT rev belum terbukti
  ada; (c) fix urutan sink EventHandler menyentuh fungsi yang
  case lain juga klaim sebagian (MakeSmartFlee/MakeKill jalur
  lain tidak diubah).
