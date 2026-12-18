# Proposal adapter A/B — Platform/Input kelompok 7/10: CGarage, CGangWars, CConversations

Scope: 53 fungsi `subsystem='Platform/Input'`, `status!='verified'` di
`ledger/functions-arm64.csv` untuk kelas `CGarage` (21 dari 35; 14 sudah
verified), `CGangWars` (17 dari 31; 14 verified), `CConversations`
(15 dari 15; 0 verified). Semua 53 berstatus `reversed`.

Draft adapter: `07-garage-gangwars-conv.cpp` di folder yang sama —
10 kasus `DT_TEST(platform7, ...)`, 40 fungsi Langsung. Draft **belum**
terdaftar di build, belum dikompilasi ke APK, belum diuji di perangkat.
Status tetap `reversed`; `verified` hanya sesudah A/B lulus di perangkat.

Analisis dari `source/game/Objects/Garage.{h,cpp}`,
`source/game/Core/GangWars.{h,cpp}`,
`source/game/Control/Conversations.{h,cpp}` + callee kunci, dan pola
adapter terbukti di `device-test/native/tests/test_platform_world.cpp`
(helper `gpair/gseed/gcmp`, `pwSetupPools`, `pwSeedPlayer`,
`pwFakeModelInfos`, kasus garages/gang_wars terverifikasi) serta
FakePool wave8/13/14. Rubrik mengikuti proposal tetangga
`08-pickups-carai-logic.md`.

## Rubrik

- **Langsung (L)** — cabang bermakna (bukan cuma no-op) bisa dijalankan
  dengan pola seeding terbukti: buffer fake vehicle/ped/object,
  FakePool stride asli, fake modelinfo/colmodel/sphere, seed player,
  statics dua sisi via `gpair/gseed/gcmp`, `srand` sinkron, zona/paths
  kosong, vtable recording/generic. Cabang spawn/streaming/render/audio
  di fungsi yang sama dicatat terlarang, bukan penghalang.
- **Parsial (P)** — hanya cabang degenerat/gate aman, atau cabang
  bermakna butuh seeding baru yang feasible (AudioEngine
  mission/frontend, CStats+message/HUD/GXT, radar traces, task
  alloc/event, streaming spawn, membership grup, paths nodes loaded),
  atau efek samping hanya sebagian terbandingkan.
- **Tidak-bisa (T)** — tanpa gate aman; spawn/load/delete entity hidup
  adalah inti fungsi.

Konsistensi dengan 08: audio/stats/message adalah state, bukan crash,
tetapi butuh seeding baru → keluarga yang membutuhkannya P, kecuali
transisi stat bisa dihindari sambil tetap menjalankan aritmetika inti
penuh (kasus influence GangWars → L dengan cabang stat terlarang
dicatat).

## Hitungan

| Kelas | L | P | T | Total |
|---|---|---|---|---|
| CGarage | 18 | 3 | 0 | 21 |
| CGangWars | 9 | 8 | 0 | 17 |
| CConversations | 13 | 2 | 0 | 15 |
| **Total** | **40** | **13** | **0** | **53** |

T=0 karena semua fungsi punya gate/subset bermakna yang aman.

## Temuan kunci (TERAMATI dari source)

### CGarage

- `this` 0xF4 packed, stride `CGarages::aGarages[50]` 0xF4. Kotak baku
  draft: x100..120, y200..215, z10..25; sphere fake centre lokal 0,
  radius 2, bound radius 3.
- Keputusan hapus/store teramati lewat FakePool + vtable recording:
  slot 1 = delete, slot 4 = `CEntity::Remove` hanya mencatat index
  slot pool. `CWorld::Remove` = virtual slot 4 +
  `RemoveFromMovingList` (node null → no-op).
- `SlideDoorOpen/Closed` dengan object pool kosong tidak menyentuh
  door audio (`doorAudio` hanya bila door1 non-null). Type 44/45 rate
  lambat (0.0011/0.0013×timestep), lain 0.011/0.013; clamp Openness
  0/1 + return bool.
- `FindDoorsWithGarage`: garage **harus** anggota `aGarages` kedua sisi
  (index = `this - aGarages`, byte `m_Garage` object +0x1AB).
  Out-pointer dinormalkan ke index slot pool. Quirk: slot door2 kosong
  diisi walau lebih jauh dari best2.
- `StoreAndRemove*`: `CStoredCar::StoreCar` = salin field murni +
  `GetRemapIndex` (remaps null → -1); `CancelPlayerEnteringCars`
  ternyata body kosong; hapus via recording vtable.
- Quirk: slot pool 0 diskip di `TidyUpGarage/TidyUpGarageClose`;
  `RemoveCarsBlockingDoorNotInside` hanya menghapus yang pertama dari
  scan mundur (locked bit3 +0x568 dan `CanBeDeleted` false diskip);
  `ThrowCarsNearDoorOutOfGarage` satu push speed per mobil, arg
  dikecualikan.
- `CenterCarInGarage` menulis matrix tanpa cek null (matrix wajib
  non-null); nudge keluar kotak → posisi lama dipulihkan.
- `Update(int)` 10456 byte: subset aman ada (bDeActivated+State0
  return, bRotatyDoor collision flag, type collect 1/20, slide
  15/19/43, hideout State3 slide/State0 jauh return, gate
  bomb/respray; prolog kamera diskip via `Flags.bLeaveCameraAlone`
  atau Type 13) tetapi cabang penuh respray/bomb/mod/hideout
  store-restore = audio/HUD/streaming/FX/destroy → P.
- `RestoreCarsForThis*`: slot kosong return true + gate `RestoreCar`
  status streaming != 1 → nullptr/`ModelIndex` tetap = subset; inti
  spawn vehicle ctor + streaming + `CWorld::Add` (impounding +
  `PlaceOnRoadProperly`) terlarang → P.

### CGangWars (all-static, 27 statics)

- `ClearTheStreets`: civ `(pedType & ~1) == 4`,
  `FindActiveTaskByType(0x390)` di intel+8 (taskManager,
  `m_tasks[3]`), tulis task+0x18 = 7.
- `ReleasePedsInAttackWave(wander=false)` saja yang L; wander=true =
  task alloc + event grup terlarang. `SetCharCreatedBy(1)` menulis
  CharCreatedBy +0x548 dan intel decision-maker in-group = 3.
  Radar trace `ms_RadarTrace[250]` stride 0x30, PoolIndex +0x04,
  BlipType 2 = flags halfword +0x29 = 0x800; clearing teramati.
- `ReleaseCarsInAttackWave`: bit43 flags +0x568 dibersihkan,
  createdBy 3→1, counter `CCarCtrl` ikut dibandingkan.
- `AttackWaveOvercome`: bit12 +0x58C, pedState +0x54C dead 54/55
  (flag dibersihkan + `SetCharCreatedBy`), return
  `alive < 2 && close == 0` (dekat = <45 dari player).
- `PickZoneToAttack`: `CCarCtrl::InitSequence(total)` konsumsi 2 rand
  (`rand % total`, total harus > 0) → `srand` sinkron sebelum tiap
  sisi. Quirk zone2 tak boleh straddle (2500,-1666); sukses menulis
  pZoneInfo/pZone (normalisasi index), Gang1, PointOfAttack; player
  jauh >60 return true, dekat tetap menulis tapi return false.
- Tiga influence (`MakePlayerGainInfluenceInZone`,
  `MakeEnemyGainInfluenceInZone`, `StrengthenPlayerInfluenceInZone`):
  seed wasControlled (s1=50, s0=s2=10) agar `IncrementStat` 234/235
  tidak terpicu, aritmetika penuh tetap jalan → L. Wrap uint8 dicatat.
  `pZoneInfoToFightOver` per sisi menunjuk `ZoneInfoArray[1]`
  masing-masing (set o/r terpisah, bukan gput sama).
- `EndGangWar`: hindari transisi kehilangan kontrol →
  `IncrementStat` 235. Varian pZoneInfo null dan strengths
  s0=10/s1=0/s2=0 (wasControlled false, s0 += 3×released);
  `FillZonesWithGangColours` atas total info 2 + `gaGangColours*`
  di-`gsync` dari original; `srand` sinkron untuk
  `CalcTimeTillNextAttack`; `ReleasePeds` dua kali (wander=false) +
  `ReleaseCars`.
- P: `StartOffensiveGangWar` (ranking/provocation/ferocity + gate
  aman; sukses = BriefMessage TheText/CMessages + `ClearTheStreets` +
  `TellGangMembersTo(0)` task + `GetStatValue(181)`),
  `TellGangMembersTo` (command selain 0/1 degenerat; 0/1 = new task
  pool+ctor+event grup), `StartDefensiveGangWar` (gate mission/
  PickZone gagal → TimeTillNextAttack rand; sukses HUD+radar
  blip+sprite), `DoStuffWhenPlayerVictorious` + `CheerVictory`
  (membership grup + `CPed::Say`; degenerat leader/member null),
  `Update` (subset cutscene/active-off/provocation decay/defensive
  timer; wave/victory/spawn/message terlarang), `CreateAttackWave` +
  `CreateDefendingGroup` (gate currArea/z>950/nodes/model belum
  loaded→RequestModel/ped belum streamed; inti spawn).

### CConversations (all-static)

- Statics: `m_aNodes[50]` stride 0x18, `m_aTempNodes[12]` stride
  0x2C, `m_aConversations[14]` stride 0x20,
  `m_bSettingUpConversation`, `m_pSettingUpConversationPed`,
  `m_SettingUpConversationNumNodes`, `m_AwkwardSayStatus`.
- Ped arg bersama type 1 → `RegisterReference` early-return
  (type 1 && !(uint16 +0x2A & 0x440) && m_iplIndex == 0), jadi satu
  buffer ped dipakai kedua sisi.
- Quirk yang diuji eksplisit di draft:
  - `Clear` tidak membersihkan m_Status/m_bEnabled/
    m_bSuppressSubtitles, nama node byte[1..7], `m_aTempNodes`,
    `m_pSettingUpConversationPed`, NumNodes.
  - `FindFreeNodeSlot` penuh return 0 (tak terbedakan slot 0) dan
    menandai slot terpakai `"X\0"`.
  - `SetUpConversationNode` strncpy 6 ke char[8]; yes-name non-null
    TIDAK di-uppercase sedangkan no-name iya (null branch cermin);
    tanpa bounds check (jaga count < 12).
  - `DoneSettingUpConversation` deref slot bebas tanpa cek (semua 14
    sibuk = null deref, hindari); zero-node memakai
    `m_aTempNodes[0].m_FinalSlot` basi (boleh di-seed deterministik);
    loop nama tanpa break (match terakhir menang);
    `m_pSettingUpConversationPed` tidak dibersihkan.
  - `IsConversationAtNode` deref conv tanpa cek (ped tak dikenal
    hindari) + nama caller di-uppercase in-place (buffer terpisah per
    sisi).
  - `FindConversationForPed(nullptr)` return slot bebas pertama.
  - `RemoveConversationForPed` membersihkan semua slot ped itu,
    status/enabled/suppress bertahan; ped nullptr =
    `ClearRecursively` di `m_aNodes[-1]` (hindari).
  - `EnableConversation`/`GetConversationStatus` ped tak dikenal
    membaca/menulis slot 13 (quirk folded-deref, uji eksplisit).
  - `IsPlayerInPositionForConversation` ped tanpa conv meneruskan
    null this (hindari). Dist player-ped > 4 false; dot forward
    (matrix +0x10 kedua ped, deref tanpa cek) > 0 false (tegak lurus/
    NaN lolos); speed player xy > 0.01 false; damaged-by-player
    < 6000 ms false; flag → grup member > 0 false (`CPedGroups::
    ms_groups` di-gpair nol 8×0x4A0, group index playerData +0x4C);
    wanted level +0x2C harus 0 untuk flag.
- P: `Update` (AwkwardSayStatus inactive + semua m_pPed null → status
  dipaksa 0; loading/playing butuh seeding AudioEngine script-audio;
  conv aktif = speech/message/pad), `AwkwardSay` (Preload+Attach
  mission audio + status=1; gate pSound non-null butuh layout
  AudioEngine).

## Tabel per fungsi

### CGarage (L18 P3 T0)

| Fungsi | Addr | Kat | Alasan / seeding / cabang |
|---|---|---|---|
| Update(int) | 0x3D4288 | P | 10456 byte; subset aman gate/slide/collect; cabang penuh respray/bomb/mod/hideout = audio/HUD/streaming/FX terlarang |
| TidyUpGarage() | 0x3D6B60 | L | FakePool + recording vtable; slot0 diskip, wrecked/flipped di dalam dihapus |
| TidyUpGarageClose() | 0x3D6CB4 | L | State0 wrecked menyentuh; State1 sphere lokal +5x di luar |
| SlideDoorOpen() | 0x3D6FA8 | L | Object pool kosong (tanpa door audio); type 17/44/45, openness 0..1 |
| FindDoorsWithGarage(CObject**,CObject**) | 0x3D70D4 | L | Garage di aGarages slot2 kedua sisi; out-pointer normalisasi index |
| SlideDoorClosed() | 0x3D7228 | L | Sama seperti SlideDoorOpen |
| IsStaticPlayerCarEntirelyInside() | 0x3D779C | L | Seed player in-vehicle; speed/baseType varian |
| IsPlayerOutsideGarage(float) | 0x3D7A38 | L | Player di dalam/di luar, margin 0/2 |
| ThrowCarsNearDoorOutOfGarage(CVehicle*) | 0x3D7AF0 | L | Sphere +5x pos118, timestep 2.0, arg dikecualikan, speed dibandingkan |
| IsEntityTouching3D(CEntity*) | 0x3D7D90 | L | Posisi dalam/tepi/jauh/z40; sphere count 0 |
| IsAnyCarBlockingDoor() | 0x3D8024 | L | Pool scan; sphere sebagian di luar = blocking; pool kosong |
| RemoveCarsBlockingDoorNotInside() | 0x3D8298 | L | Scan mundur; locked/CanBeDeleted diskip; hanya pertama dihapus |
| StoreAndRemoveCarsForThisHideOut(CStoredCar*,int) | 0x3D83F4 | L | StoreCar salin field; maxCars 4/1; createdBy2 diskip |
| RestoreCarsForThisHideOut(CStoredCar*) | 0x3D8714 | P | Subset slot kosong/gate streaming; inti spawn+streaming terlarang |
| StoreAndRemoveCarsForThisImpoundingGarage(CStoredCar*,int) | 0x3D87FC | L | Sama seperti hideout; maxCars 4/0 |
| RestoreCarsForThisImpoundingGarage(CStoredCar*) | 0x3D8B9C | P | Sama seperti hideout + PlaceOnRoadProperly |
| IsAnyOtherCarTouchingGarage(CVehicle*) | 0x3D8D78 | L | Wrecked diabaikan; arg null; pool kosong |
| IsPlayerEntirelyInsideGarage() | 0x3D8FA4 | L | Player kendaraan/jalan kaki, dalam/luar |
| EntityHasASphereWayOutsideGarage(CEntity*,float) | 0x3D8FF4 | L | Margin 0/1/-1; count sphere <1 false |
| IsAnyOtherPedTouchingGarage(CPed*) | 0x3D9128 | L | Ped pool scan; arg null |
| CenterCarInGarage(CVehicle*) | 0x3DA388 | L | Nudge 0.4 ke centre, snap, nudge keluar dipulihkan; matrix wajib |

### CGangWars (L9 P8 T0)

| Fungsi | Addr | Kat | Alasan / seeding / cabang |
|---|---|---|---|
| StartOffensiveGangWar() | 0x3CFB84 | P | Gate/ranking aman; sukses = BriefMessage + task + stat |
| ClearTheStreets() | 0x3D0294 | L | Civ type4/5 task 0x390 → +0x18=7; gang/player/task lain tidak |
| TellGangMembersTo(int) | 0x3D0348 | P | Command selain 0/1 degenerat; 0/1 = task alloc+event grup |
| StartDefensiveGangWar() | 0x3D056C | P | Gate mission/PickZone gagal aman; sukses HUD+radar blip |
| PickZoneToAttack() | 0x3D0770 | L | 4 zona, srand sinkron, player jauh true/dekat false tetap menulis |
| DoStuffWhenPlayerVictorious() | 0x3D09B4 | P | Membership grup + CPed::Say; degenerat null |
| ReleasePedsInAttackWave(bool,bool) | 0x3D0B20 | L | wander=false saja; flag bit12/13, radar trace clearing, return count |
| ReleaseCarsInAttackWave() | 0x3D0D1C | L | Bit43 dibersihkan, createdBy 3→1, counter CCarCtrl dibandingkan |
| CheerVictory() | 0x3D0DA8 | P | Membership grup + CPed::Say; degenerat null |
| Update() | 0x3D0FA0 | P | Subset cutscene/active-off/decay/timer; wave/spawn/message terlarang |
| EndGangWar(bool) | 0x3D1DBC | L | Tanpa transisi kontrol (tanpa stat 235); FillZones, srand sinkron |
| CreateAttackWave(int,int) | 0x3D212C | P | Gate currArea/z/nodes/model aman; inti spawn |
| AttackWaveOvercome() | 0x3D2E2C | L | Bit12, dead 54/55, alive<2 && close==0 |
| MakePlayerGainInfluenceInZone(float) | 0x3D2F84 | L | WasControlled seed, aritmetika penuh, tanpa stat 234 |
| CreateDefendingGroup(int) | 0x3D3078 | P | Gate serupa CreateAttackWave; inti spawn |
| MakeEnemyGainInfluenceInZone(int,int) | 0x3D386C | L | WasControlled; varian jumlah 0 return dini |
| StrengthenPlayerInfluenceInZone(int) | 0x3D38F8 | L | Cap 55; s1>54 tidak berubah |

### CConversations (L13 P2 T0)

| Fungsi | Addr | Kat | Alasan / seeding / cabang |
|---|---|---|---|
| Clear() | 0x3C55A8 | L | Pattern-seed arrays; status/enabled/temp bertahan (quirk) |
| Update() | 0x3C5668 | P | Subset inactive/null; loading/playing butuh AudioEngine seeding |
| AwkwardSay(int,CPed*) | 0x3C5DD4 | P | Preload+Attach mission audio; gate pSound butuh layout AudioEngine |
| StartSettingUpConversation(CPed*) | 0x3C5ECC | L | Ped bersama type1; statics dibandingkan |
| DoneSettingUpConversation(bool) | 0x3C5F08 | L | Timer di-seed; slot node sebagian terisi; match terakhir menang |
| FindFreeConversationSlot() | 0x3C6230 | L | Bebas di index3; semua sibuk null; normalisasi index |
| FindFreeNodeSlot() | 0x3C634C | L | Kosong di5 menandai "X"; penuh return 0 (quirk) |
| SetUpConversationNode(char*,char*,char*,int,int,int) | 0x3C6384 | L | Nama campuran kapital; yes tak di-uppercase, no iya; potong 6 |
| IsConversationAtNode(char*,CPed*) | 0x3C6480 | L | Buffer nama per sisi; status 2 true, 1/3 false; uppercase in-place |
| FindConversationForPed(CPed*) | 0x3C6614 | L | Dikenal; nullptr = slot bebas pertama (quirk) |
| RemoveConversationForPed(CPed*) | 0x3C6774 | L | Dua slot ped sama + pohon node; status bertahan; nullptr terlarang |
| IsPlayerInPositionForConversation(CPed*,bool) | 0x3C67F8 | L | Berhadapan/jauh/searah/speed/wanted/damaged; ms_groups nol |
| EnableConversation(CPed*,bool) | 0x3C6994 | L | Dikenal + tak dikenal menulis slot13 (quirk) |
| GetConversationStatus(CPed*) | 0x3C6AAC | L | Dikenal + tak dikenal membaca slot13 (quirk) |
| IsConversationGoingOn() | 0x3C6BC0 | L | Tanpa status; satu status 2 |

## Kebutuhan state/file

Selalu dua sisi (bind `rev_` = salinan reversed), via `gpair/gseed/
gcmp` pola `test_platform_world.cpp`:

- Statics CGangWars 27 member; statics CConversations 7 member.
- `CTimer` (`m_snTimeInMilliseconds`, `ms_fTimeStep`,
  `m_FrameCounter`).
- `CWorld::Players` + `PlayerInFocus` (seed player bersama, pola
  `pwSeedPlayer`).
- `CModelInfo::ms_modelInfoPtrs[400]` → fake modelinfo bersama
  (read-only): `m_pColModel` +0x30, `m_remaps[4]` @0x688 null,
  colmodel bound radius +0x24 (draft juga isi +0x0C), coldata sphere
  array stride 0x14. Selalu non-null: beberapa fungsi deref
  `m_pColData` tanpa cek.
- `CPools::ms_pVehiclePool/ms_pPedPool/ms_pObjectPool` diganti
  FakePool stride asli (veh 0xC68, ped 0x9C8, obj 0x220; flag
  negatif/0x80 = free) lalu dipulihkan (RAII guard).
- `CGarages::aGarages` 50×0xF4 (khusus FindDoorsWithGarage).
- `CTheZones::NavigationZoneArray[380]` (CZone 0x20),
  `ZoneInfoArray[380]` (CZoneInfo 0x11, aGangStrengths[10] +0),
  `TotalNumberOfNavigationZones/TotalNumberOfZoneInfos` uint16;
  `gaGangColoursR/G/B[10]` di-`gsync` dari original.
- `CRadar::ms_RadarTrace[250]` stride 0x30 (release peds, EndGangWar).
- Counter `CCarCtrl` (`NumRandomCars`, `NumLawEnforcerCars`,
  `NumMissionCars`, `NumParkedCars`) — seed CreatedBy=1 agar
  `SetVehicleCreatedBy` no-op, atau gpair counter.
- `CPedGroups::ms_groups` 8×0x4A0 nol (flag conversation).
- `CGame::currArea` hanya untuk gate P (CreateAttackWave/
  CreateDefendingGroup), tidak dipakai draft L.

File: **tidak ada** kebutuhan file/cache untuk 40 L — tidak ada
IPL/collision/streaming file. P yang menyentuh streaming/audio/HUD
dicatat sebagai seeding state baru, bukan file fixture.

Pointer per sisi dinormalkan sebelum dibandingkan: index slot pool
(veh apa adanya, ped +0x100000, obj +0x200000, null −1, lain −2),
index aGarages, index zona/info, index conv/node. Buffer bersama
(player, ped arg, modelinfo/col) pointer sama kedua sisi, isinya
dibandingkan. Lane pointer di buffer dibandingkan dengan mask
(m_pMat +0x18; ped juga intel +0x538, pedStats +0x728).

## Rencana case draft (.cpp)

Group `platform7`, ≤6 simbol per case, mengikuti pola `platform8`
proposal 08:

1. `garage_touch` (5): IsEntityTouching3D,
   EntityHasASphereWayOutsideGarage, IsAnyCarBlockingDoor,
   IsAnyOtherCarTouchingGarage, IsAnyOtherPedTouchingGarage
2. `garage_player` (4): IsStaticPlayerCarEntirelyInside,
   IsPlayerOutsideGarage, IsPlayerEntirelyInsideGarage,
   CenterCarInGarage
3. `garage_door` (3): SlideDoorOpen, SlideDoorClosed,
   FindDoorsWithGarage
4. `garage_tidy` (4): TidyUpGarage, TidyUpGarageClose,
   RemoveCarsBlockingDoorNotInside, ThrowCarsNearDoorOutOfGarage
5. `garage_store` (2): StoreAndRemoveCarsForThisHideOut,
   StoreAndRemoveCarsForThisImpoundingGarage
6. `gang_pool` (4): ClearTheStreets, ReleasePedsInAttackWave,
   ReleaseCarsInAttackWave, AttackWaveOvercome
7. `gang_zone` (5): PickZoneToAttack, MakePlayerGainInfluenceInZone,
   MakeEnemyGainInfluenceInZone, StrengthenPlayerInfluenceInZone,
   EndGangWar
8. `conv_slots` (5): Clear, FindFreeConversationSlot,
   FindFreeNodeSlot, FindConversationForPed, IsConversationGoingOn
9. `conv_setup` (4): StartSettingUpConversation,
   SetUpConversationNode, DoneSettingUpConversation,
   RemoveConversationForPed
10. `conv_query` (4): IsConversationAtNode,
    IsPlayerInPositionForConversation, EnableConversation,
    GetConversationStatus

Total 40 simbol L. Semua helper lokal di anonymous namespace draft;
jangan duplikasi simbol global saat integrasi — samakan dengan helper
`test_platform_world.cpp`/wave14 bila sudah ada padanannya.

Verifikasi draft yang sudah dilakukan (host, bukan perangkat):
`g++ -std=c++17 -fsyntax-only -Wall -Wextra` bersih sesudah draft
disalin ke struktur `native/tests/` (include `"../framework.h"` hanya
resolve di sana), dan set string mangled di draft dibandingkan mekanis
dengan ledger = tepat 40 fungsi L, tanpa kurang/lebih/salah ketik.
BELUM TERBUKTI: perilaku runtime di perangkat, termasuk apakah
seeding persis cukup (mis. lane yang belum di-seed di jalur callee
yang tidak terlihat dari source).

## Integrasi (koordinator)

1. Salin draft ke `device-test/native/tests/test_platform7.cpp`,
   samakan helper dengan `test_platform_world.cpp`/wave14.
2. Daftarkan lewat glob `build_apk.sh` + `gen_includes.py` seperti
   file test lain.
3. Build APK, run filter `platform7` di perangkat; triage crash per
   case, split per simbol bila perlu.
4. Naikkan ledger hanya untuk fungsi yang lulus A/B di perangkat.
   Jangan klaim verified dari draft ini.
5. Fungsi P menyusul sesudah seeding baru tersedia (AudioEngine
   script-audio, CStats/message/HUD, task alloc/event, streaming
   spawn, membership grup) atau subset gate-nya diterima sebagai
   cakupan parsial oleh koordinator.
