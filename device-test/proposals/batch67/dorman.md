# Proposal batch67 — slice DORMAN

Basis: HEAD `a91f7cb`, verified **16.079/18.265** (tidak dinaikkan di sini).
Frontier batch66: wave85 1/8, wave94 0/5, wave95 0/5, wave96 0/5,
wave97 2/6. Semua fix di bawah dari disassembly lib terkunci
(SHA-256 `12527bfd…af11`); label `TERAMATI` = terbaca di disasm,
`BELUM TERBUKTI` = belum rerun perangkat. Koordinator: rerun
`wave85 wave94 wave95 wave96 wave97`. Plafon bila semua pass:
+ (7+5+5+5+4) = **+26 simbol** dari frontier ini; verified hanya
naik dari A/B perangkat yang lulus.

## File diubah

- Test: `device-test/native/tests/test_wave85.cpp`,
  `test_wave94.cpp`, `test_wave95.cpp`, `test_wave96.cpp`,
  `test_wave97.cpp`.
- Source (bug terbukti disasm): `source/game/Events/EventHandler.cpp`
  (rewrite besar Compute*), `EventDamage.cpp`,
  `EventEditableResponse.cpp`,
  `source/game/Audio/AECollisionAudioEntity.cpp`,
  `source/game/Renderer/WaterCannon.cpp`,
  `source/game/Vehicles/WaterCreatureManager.cpp`.
- Syntax-check host lolos (g++ -fsyntax-only, bukan build APK):
  kelima test + keenam source di atas.

## wave85 (1/8 → target 8/8)

- TERAMATI akar slot GOT hilang: typo panjang mangled di test
  (`12IsAudioMetal`, `8CGeneral`, `11ms_pPedPool`,
  `18ms_nGameClockHours`, `19m_pPedDecisionTypes`).
- `WaterCreature_c::Init/Update`, `CBirds::CreateNumberOfBirds`,
  `Unload/LoadDecisionMaker`: direct-bl satu TU di orig/rev →
  entry-hook pola wave55 + perekam; model birds/load-default
  ditulis ulang (singleton `operator new(0xF1C0)`, 5 default +
  slot type0/1, nama persis disasm `0x560780`).
- Source: looping flag set = level/6 (rev lama terbalik; Play
  sqrt cap 0.3, Update tanpa sqrt cap 1.0 — quirk asli) →
  report status2 vol -21 cocok. PushPeds delta `fnmsub`
  `(move-speed*0.1)*0.1`, FxPrtMult args `(1,1,1,0.6,0.75,0,0.5)`.
  WaterCreature dist spawn rand penuh `rand*4.6566129e-10*15+25`.

## wave94 (0/5) — EventHandler rewrite dari disasm

- Task type benar: LeaveCar `0x2C0`, LeaveCarAndFlee `0x2C2`,
  Wander `0x2C3`, Scream `0x2C4`, DestroyCar `0x3EB`.
- CarDriveMission speed selalu konstanta `40.0f` (rodata
  `0x7390B4`), SmartFlee dist global `ms_fSafeDistance`
  (seed 61.5), Stealth NewTask `0x60`.
- Entered `0x456598`: guard byte ped `+0x585`, IsDriver diabaikan,
  tipe15 dari `[vehicle+0x4A8]+0xDE`, delay
  `300+trunc(rand16*2^-16*300)`, dispatch penuh.
- OnFire `0x4588B4`: health `vehicle+0x634`, Die weapon 0,
  LeaveAny inline `0x20`, knockoff sibling untuk tipe9/2.
- VehDamage `0x458C84`: sequence tt `0xF4` idx int8 `intel+0x17C`,
  kill-mission style54/mode3, MobileSettings `+0xB0`, road-rage
  `0x407`, KillCriminal `0x451`.
- ShotFired `0x455AD0`: Duck `0x19F/0x1AB` (3000/65535),
  TurnToFace globals heading, stealth `0x404`, SmartFlee
  tulis `task+0x40=4` di `0x451`.

## wave95 (0/5)

- VehColl `0x451B7C`: clear bit59 `ped+0x588`, forceReaction
  `event+0x10==1` urutan NewTask→EvasiveDir→ctor, speed/impulse
  threshold global, slow WalkRoundCar `0x70`, player
  Look/Annoy/ShakeFist weapon-slot 2/4/1, tail vcall GetTaskType
  + timer intel (akar crash arena vtable nol; test kini menulis
  taskVtable ke arena+sentinel).
- BuildColl `0x453930`: IsHeadOn dulu, FindTask
  `0x3E8/0x38B/0x2CE`, ComputeTaskCategory diabaikan, nibble rand,
  AttemptA/B, Climb mode dari `climbMinStretch`.
- GunAimed `0x456F84`: hanya active task cek flee, override tt
  `0x3E8` bersyarat + tulis `event+0xE`, wanted byte
  `ped+0x591` bit3 (fix WantedByPolice), dispatch penuh.
- PlayerColl `0x4532C0`: GetActiveTask other dua kali, type
  `0x391`, matriks move/otherMove, brush global, Say inline
  `f10=-65508 f14=0` (TERAMATI `mov x9,#-0xffe4; stp x9,xzr`).
- KnockOff `0x4568B4`: EventType berurutan, type8 dmg
  `event+0x2C`, assign operator=, knockType `0x35` InAir/Die,
  tabel anim `{106,25,25,27}`, InterestingAdd vehicle,
  membership `grp+0x10`, group intel `grp+0x60`, dragging
  byte `vehicle+0x800` bit `0x10`.

## wave96 (0/5)

- Personality `0x459C90`: resp tak dibersihkan, Duck
  `2000+rand16*3000`, Dive `0x201`, Say178 di flee/smart,
  `0x39E/0x403` diam, kill-mission `0x2D9`.
- Dragged `0x453E4C`: coach tipe15 SmartFlee, leave task sebelum
  dispatch bila driver/passenger slot cocok, final sequence
  selalu SeqAdd resp termasuk null, steal-back pause/heading
  (headingRate/tol globals), Say120, DestroyCar `0x3EB`.
- PedCollPlayer `0x452ADC`: FindTask `0x4B7/0x395/0x384/0x38B/
  0xF3`, CountMembers gate, active `0x391`, rand penuh
  0.25/0.33/0.66, route mode4, evasive Normalise sink,
  dist-update gang. BELUM TERBUKTI: route/gang branch
  disederhanakan dari decode; kombinasi gang/flag/simplest/
  otherMove di luar cakupan test mungkin masih beda.
- VehPot `0x455220`: corners/planes/moveDir selalu, center
  dari forwardSpeed, player shake mask weapon
  `{0,5,12,13,16,28}`, threat rand penuh + konstanta
  0.1/0.175/0.2/0.05 vs 0.05/0.7/0.02/0.1, horn rand1000
  flee/seq/heading/look.
- Threat `0x45781C`: jump table penuh (sequence, attractor,
  duck5000, leave `0x2C0`, seek `0x3A5`, guncontrol `0x3FC`,
  gangdriveby `0x3FE` gate weapon-info/dist, kill varian
  `0x3FF/0x400/0x405/0x406`, KillCriminal b=1).
- Damage `0x4545F0`: IsAlive dulu, gate personality awal
  (byte `event+0xD==0`), on-bike knockoff, death-anim
  assoc/blood 10×/first-association, CalcFall, stealth flag,
  Die+Interesting28+phys+headshot+RegisterKill; alive
  behit/choking/fall/stealthkill/fall-by-car; gate akhir
  GetSourceEntity virtual `+0x58`.

## wave97 (2/6; setoutcar+gunoccup pass, tak disentuh)

- RespType crash: TERAMATI orig stack MakeDecision
  `[sp]=query` (`0x4423BC str w19,[sp]`); rev mengirim -1.
  Fix source kirim `taskType`; model test query 291/292.
- DeathAnim @15: orig GetSimplestActiveTask lagi sebelum tiap
  cek type 207/205 (`0x445648/58/78`); fix source.
- DmgAnim @196: abort-gagal orig simpan `0xC000000000` di
  `event+0x30` = group0 anim192, rev 12; fix source+model.
- PedCollPed @2: GetLeader `grp+0x10`; sekalian rewrite penuh
  dari disasm `0x452030`: GetSimplest(other) hasil dibuang,
  flag leader `+0x58C|=0x80000000`, IsPlayer say resp null,
  moveOne gate, grup beda rand penuh, same-group
  GetMoveStateFromGoToTask, gang dist-update
  (FindTask 1207/917/900/907), evasive dir `(fwd.x,-fwd.y,0)`
  + Normalise, matriks non-grup move4/other≤1 route,
  move4/other4, 6/7×6/7 fall/hit, ≤1×{4,6,7}, {4,6,7}×≤1,
  brush global, tail timer IsPlayer(other).
  MakeSay semua situs coll = `(-65508,0)`; FollowPointRoute
  NewTask `0x50` mode4 (juga pedcollpl `0x452FD0`).
  Test: sink FindTask/FindActive/GetMoveState/Normalise,
  global brush/gangStop/timer, skenario+model ditulis ulang.

## Risiko rerun (BELUM TERBUKTI semua)

- Slot GOT sink/global baru harus ada di orig+rev (nama mangled
  di test; setup gagal eksplisit bila absen, klaim tak turun).
- Entry-hook wave85: restore byte asli; sibling asli
  (knockoff/personality/RegisterKill direct-bl) jalan di kedua
  sisi dengan sink yang sama.
- Tail vcall (VehColl/PedCollPed timer) butuh vtable arena/
  sentinel — sudah di-seed test95/97.
- Route logic PedCollPlayer disederhanakan (lihat wave96).
- WaterCreature GetNumItems re-call bila pool<num tak dicover.
- Damage simplest type `0xCD` byte `+0x10` kondisi perlu cek
  ulang bila rerun beda di death branch.
