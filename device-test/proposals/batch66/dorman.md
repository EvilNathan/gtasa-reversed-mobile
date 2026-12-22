# Batch66 DORMAN — fix sisa events/wave92/93/111 (6 case fail batch65)

Basis HEAD `cbe3621` (verified 16.029/18.265). Run batch65
(`~/workspace/gtasa-results/2026-12-22-batch65/`): events
80/81, models 24/24, wave92 7/8, wave93 4/7, wave111 1/2.
Enam case fail semuanya di slice ini; akar dibaca dari
firstFail TERAMATI + disasm fungsi orig di lib lokal build
(alamat ledger), bukan tebakan urutan sink. Worker hanya
mengedit: `source/game/Events/EventHandler.cpp`,
`source/game/Task/TaskComplexPlayHandSignalAnim.cpp`, test
`test_wave92.cpp`, `test_wave93.cpp`,
`test_batch61_unclaimed.cpp` (model danger), + proposal ini.
`test_wave111.cpp` tidak diubah (modelnya sudah benar).
Tidak perangkat/build APK/commit/push/file bersama/slice
lain. Label: TERAMATI = firstFail/disasm; BELUM TERBUKTI =
menunggu rerun koordinator. Tidak ada klaim verified dari
slice ini. Koordinator wajib menjalankan grup `events`,
`models`, `wave92`, `wave93`, `wave111`.

## 1. Fix per case

- `events/b65_ev_danger` @5: orig
  `CarDriveMissionCtor(...,40.000000)`, rev 12.5 dari seed
  `vehicle+0xB4`. Disasm 0x459BD8: s0 konstanta rodata
  0x7390B4 = 40.0f. Fix source konstanta 40.0f + model
  test 40.000000; seed 12.5 dipertahankan sebagai
  diskriminator. Helper `MakeDriveMission` (situs lain)
  tidak disentuh — belum ada bukti untuknya.
- `wave92/w92_ev_passive` @6: badan rev lama salah total.
  Disasm 0x455A0C: vehicle/simplest null return;
  bInVehicle return SEBELUM IsGoToTask; moveState event
  ==1 return; GetPedsGroup ada -> moveState 6 (bukan 4);
  IsPedGoingForCarDoor; NewTask 0x70 (bukan 0x48). Guard
  simplest+0x10 lama tidak ada. Source ditulis ulang;
  test: skenario inVehicle + moveState1 menggantikan
  skenario still lama, model NewTask(112)/ctor moveState 6.
- `wave93/w93_ev_revive` @10: seed flag ~0, orig w584
  `0x7fffffefffffffff`, rev `0x7ffeffffffffffff` — orig
  membersihkan bit36 (and #0xffffffefffffffff), rev bit48.
  Fix mask `~(1ULL<<36)` + model test.
- `wave93/w93_ev_collide` (2 script fail): dispatch rev
  lama karangan. Disasm 0x4563DC: IsGoToTask tanpa syarat
  sesudah guard other (simplest null pun dipanggil);
  moveState = goTo ? event+0x28 : 4; tt 0x4B9 shove
  NewTask 0x88, tt 0x395 avoid NewTask 0x70, tt 200 null,
  asing diam (tt lama 0x4B0/0x1F4 bukan cabang). Avoid:
  FindActiveTaskByType 0x4B7 (bukan 0x3E9); cek leader
  hanya moveState>=5 + gang + leader gang+0x20; leader
  player (+0x540) state dari +0x550, selain itu
  GetMoveStateFromGoToTask(intel leader +0x538);
  FindActiveTaskByType 0x38B selalu sesudahnya; clamp
  moveState=4 bila leaderState<=5 + task907 ada +
  dist2(leader,ped) - r^2 < r^2 (r = task907+0x2C);
  sesudah ctor, gang ada -> byte task baru +0x6C |= 4.
  Test ditulis ulang: shove/asing/simplest-null + 8
  skenario avoid (tanpa gang, clamp, leaderState 6,
  leader player jauh, 907 null, leader null, bukan goTo,
  moveState 2) + dump arena0b6c; perekam
  FindActiveTaskByType membedakan 0x4B7->entC / 0x38B->entB
  (preset baru task907).
- `wave93/w93_ev_deadped` @2: akar bukan urutan sink tapi
  PosOf. Posisi CPlaceable di +0x8/+0xC (heading +0x14);
  PosOf lama membaca +0x14 sehingga seed test lama membuat
  jarak orig 0 (lanjut fighting/IsLooking) dan rev >=0.75
  (return). Disasm 0x455064: urutan orig jarak ->
  GetTaskFighting -> IsLooking -> kamera. Fix PosOf ke
  +0x8 (semua pemakai PosOf di EventHandler adalah
  GetPosition), urutan deadped dikembalikan jarak dulu,
  seed test dipindah ke +0x8/+0xC (skenario mat +0x30
  tetap).
- `wave111/w111_task_dtor_handsignal` @26 mut4: perekam
  RemoveRef pertama menyet bit fat; orig membaca ulang
  flag byte +0x20 tiap cek (disasm 0x5D88B0/897C/89A8)
  sehingga RemoveRef kanan ke model3 (397), rev meng-cache
  left/right di awal -> model1 (395). Fix dtor: flag dibaca
  ulang dan model dihitung sesudah tiap panggilan sink,
  termasuk cabang refcount else. Test tidak diubah.

## 2. Case baru / sisa

- Tidak ada simbol events/models belum terklaim: scan
  ledger x DT_TEST (regex gen_includes) events 25
  nonverified + models 35 nonverified, semuanya sudah
  terklaim case dorman. Jadi tidak ada case baru jujur
  batch ini; menambah klaim duplikat akan ditolak
  gen_includes.
- Sisa events sesudah 6 fix ini (bila rerun pass): 19
  simbol di grup dorman belum dijalankan batch65 —
  wave94 (entered/special/onfire/vehdamage/shotfired),
  wave95 (vehcoll/buildcoll/gunaimed/playercoll/knockoff),
  wave96 (dragged/pedcollpl/vehpot/threat/damage), wave97
  (resptype/deathanim/dmganim/pedcollped), wave85
  safe_position. Rekomendasi koordinator: ikutkan
  wave85/94/95/96/97 pada rerun berikutnya untuk data
  firstFail (belum disentuh worker ini, di luar scope
  wave92/93/111).
- Models 35 sisa tetap pola batch65 §5 (wave57/58 static
  orig tanpa GOT, wave59/98/108/126/130-135, batch_small/
  batch2_small dorman) — tidak disentuh.

## 3. Delta & verifikasi lokal

- Plafon verified bila rerun pass: **+7** simbol dari
  slice ini (danger, passive, revive, collide, deadped,
  handsignal D1+D2), syarat grup wave92/wave93/wave111
  ikut dijalankan; dari grup events saja +1 (danger).
  Ekspektasi grup: events 81/81, models 24/24, wave92
  8/8, wave93 7/7, wave111 2/2.
- Syntax-check host `g++ -fsyntax-only -std=c++17 -Wall
  -Wextra` lolos tanpa warning: EventHandler.cpp,
  TaskComplexPlayHandSignalAnim.cpp, test_wave92,
  test_wave93, test_wave111, test_batch61_unclaimed.
  Arm64 `aarch64-linux-android26-clang++ -fsyntax-only`
  lolos untuk kedua file source.
- BELUM TERBUKTI: belum build APK/rerun perangkat,
  cases.inc tidak perlu regen (tidak ada case/klaim baru;
  nama case sama). Risiko: (a) PosOf +0x8 menyentuh semua
  pemakai di EventHandler — secara A/B tidak bisa merusak
  case yang lulus (orig selalu +0x8; seed +0x14 lama hanya
  bisa lulus bila hasilnya tak sensitif), tapi rerun
  events penuh tetap wajib; (b) sink collide baru
  (FindActiveTaskByType 0x4B7/0x38B di kedua DSO) slot GOT
  rev belum terbukti — perekam yang sama sudah terpasang
  untuk nama itu di wave93; (c) MakeDriveMission situs
  lain masih membaca vehicle+0xB4, mungkin konstanta juga
  — menunggu bukti case-nya sendiri.
