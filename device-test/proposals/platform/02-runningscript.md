# Proposal A/B — PLATFORM/INPUT kelompok 2/10: CRunningScript + CMissionCleanup

Status: DRAFT proposal (belum diintegrasikan, belum dijalankan di
perangkat). Sumber: `ledger/functions-arm64.csv` filter
`subsystem='Platform/Input'`, `status!='verified'`,
`class in (CRunningScript, CMissionCleanup)`;
`source/game/Scripts/RunningScript.{h,cpp}`,
`source/game/Control/MissionCleanup.{h,cpp}`,
`source/game/Core/Script{0,2,3,4,6,7,8,9,10,11,12,13}Free.cpp`
(27 handler opcode); pola adapter
`device-test/native/tests/test_scripting.cpp` (20 fungsi
CRunningScript helper sudah `verified` dari sana: Init, list,
parameter helpers, UpdateCompareFlag/PC, IsPedDead, dll),
`test_platform_world.cpp` (seed statics dua sisi, gpair/gsync),
dan fake pool stride asli wave8/wave14 di `test_wave*.cpp`.

## Hitungan

57 baris ledger = **56 fungsi unik** (`CMissionCleanup` C1/C2 alias
satu alamat `0x3EF7AC`, dihitung 2 baris). Semua status `reversed`.

| Klasifikasi | CRunningScript (48) | CMissionCleanup (9 baris) | Total |
|---|---|---|---|
| bisa-A/B-langsung | 14 | 5 | **19** |
| parsial | 33 | 3 | **36** |
| tidak-bisa | 1 | 1 | **2** |

Definisi (sama dengan proposal 04):
- **langsung**: adapter cukup dengan pola yang sudah terbukti —
  buffer script `0x130` layout tangan, operand bytecode sintetis
  (type 1=int32, type 6=float) dibaca `CollectParameters`,
  `ScriptParams` shared di-reseed + snapshot, fake pool stride
  asli per sisi, tabel/global per-side di-seed identik lalu
  dibandingkan, pointer dinormalisasi ke offset. Jalur utama
  fungsi terlatih; yang dikecualikan hanya cabang render/debug.
  Tanpa file game, misi, pool hidup, atau eksekusi `.scm`.
- **parsial**: hanya sebagian jalur yang aman diisolasi
  (early-return / gate waktu / opcode no-op+default / subset
  opcode murni / jalur tanpa alokasi task nyata), atau jalur
  utama butuh fake state tambahan yang belum ada polanya di
  test_scripting. Mengklaim `verified` dari jalur parsial saja
  akan melebih-lebihkan bukti — integrator/Farhan memutuskan
  per fungsi.
- **tidak-bisa**: jalur utama mutlak butuh state game/render/
  file yang tidak bisa direproduksi terisolasi, dan tidak ada
  jalur no-call yang bermakna.

## Fakta kunci untuk adapter (TERAMATI dari source)

- `CRunningScript` `0x130`: next/prev `+0x00/+0x08`, name `+0x10`
  (8 byte, `strcmp` — byte sesudahnya harus deterministik),
  Base `+0x18`, PC `+0x20`, PCStack `+0x28`, StackDepth `+0x68`,
  Locals[42] `+0x6C` (timer di [40]/[41]), bActive `+0x114`,
  CmpFlag `+0x115`, mission/streamed/minigame `+0x116..0x118`,
  ScriptBrainType `+0x119`, ActivateTime `+0x11C`, AndOrState
  `+0x120`, NotForLatestExpression `+0x122`, deatharrest
  `+0x123/+0x124`, EndOfScriptedCutscenePC `+0x128`,
  ThisMustBeTheOnlyMissionRunning `+0x12C` (memilih
  `LocalVariablesForCurrentMission` per-side menggantikan Locals).
- `CMissionCleanup` `0x25C`: 75 entri stride 8 (Type `+0x00`,
  Id `+0x04`; padding `+0x01..0x03` tak pernah ditulis), Count
  `+0x258` (uint8, wrap; tak pernah dibaca metode mana pun).
  Tipe: 1 vehicle, 2 ped, 3 object, 4 fx, 5 ped group,
  7 scripted 2d effect, 8 task sequence, 9 decision maker,
  11 searchlight, 12 checkpoint, 13 sprites/txd; 0 bebas,
  6/10/>13 tanpa aksi di Process selain dihapus.
- Per-side (terdefinisi di reversed, seed dua sisi):
  `CTheScripts::ScriptSpace[339000]`,
  `LocalVariablesForCurrentMission`, `StreamedScripts`,
  `DbgFlag`, `OnAMissionFlag`, `CommandsExecuted`,
  `FailCurrentMission`, `bScriptHasFadedOut`, tabel switch
  statement, `CWorld::Players[2]` (stride `0x1D8`, pPed `+0x00`,
  PlayerState `+0x118`), `PlayerInFocus`, `CTimer::*`,
  `Pads[2]` (plain global di Pad.cpp → `rev_Pads`),
  `gaShotInfo[100]` (plain, stride `0x30`, type `+0x00`,
  pos `+0x04`, active `+0x2C`; flamethrower = type 37),
  `CTaskSequences::ms_taskSequence[64]` (stride `0x70`) +
  `ms_iActiveSequence`, `CAnimManager::ms_numAnimBlocks`.
- Shared (plain, tak terdefinisi di libdtrev → mengikat salinan
  original; reseed sebelum tiap sisi + snapshot di antara sisi):
  `ScriptParams[]`, `AllowMissionReplay`, `missionReplaySetting`.
- Pool: `CPools::ms_pPedPool/ms_pVehiclePool/ms_pObjectPool`
  diganti fake pool per sisi (storage `+0x00`, flags `+0x08`,
  size `+0x10`, freeIndex `+0x14`; stride ped `0x9C8`, vehicle
  `0xC68`, object `0x220`; handle = index<<8 | generation byte;
  handle negatif / generation tak cocok → nullptr, tanpa bounds
  check — jangan uji index besar). Pulihkan pointer pool asli
  sesudah kasus.
- Entity dummy keluarga Locate: pos inline `+0x08` (matrix
  `+0x18` null) atau matrix+`0x30`; ped in-vehicle byte `+0x585`
  bit0 + vehicle `+0x708`; ped type `+0x720` (0/1 = player);
  `IsPedStopped` membaca `+0x550`, qword `+0x584`, `+0x634/+0x638`
  (dan clump anim bila player — hindari ped player);
  vehicle speed `+0x120` vs `min(ms_fTimeStep,ms_fOldTimeStep)*0.01`.
- Quirk yang wajib ditandai: `Process` selalu return 0;
  opcode >2699 jatuh ke handler 2600–2699; WAIT 1234 = no-op;
  nama script `"desert5"` + kotak 36³ di LocateChar memicu
  `AudioEngine.ReportFrontendAudioEvent` (draft memakai nama
  `"test"`); `AddEntityToList` menerima duplikat dan Type 0
  (slot tetap tampak bebas, Count naik), penuh = no-op diam;
  `RemoveEntityFromList` menghapus **semua** entri cocok;
  `GetPadState` pad≠0/button>19 → 0; `InBox` memakai negasi
  (`!(v<lo) && !(v>hi)`) sehingga NaN berperilaku tak biasa —
  draft tak memakai NaN, integrator boleh menambahkannya.

## bisa-A/B-langsung (19) — draft di 02-runningscript.cpp

6 kasus draft; sintaks tercek host (`g++ -fsyntax-only`), belum
dijalankan di perangkat.

### CMissionCleanup (5 baris)
| Fungsi | Alasan / kebutuhan state |
|---|---|
| C1, C2, Init | Menulis Count + Type/Id 75 entri deterministik. Satu kasus mengklaim 3 baris; padding ikut terverifikasi tak tersentuh. |
| FindFree | Daftar murni; return dinormalisasi ke offset/-1. Kasus bebas di 0/tengah/74, penuh. |
| AddEntityToList | Daftar murni (FindFree internal). Kasus urutan, duplikat, Type 0, penuh 75, Count wrap 255→0. |

### CRunningScript (14)
| Fungsi | Alasan / kebutuhan state |
|---|---|
| GetPadState | pad≠0/button>19 → 0; pad 0 membaca `int16[button]` dari `Pads` per-side ter-seed. Input asli (HID/touch) tak terlibat — yang diuji hanya pemetaan button→NewState. |
| ProcessOneCommand | Badan fungsi = dispatch murni: baca opcode int16, bit NOT `0x8000`, `CommandsExecuted++`, routing 27 rentang + quirk >2699. Draft memakai satu opcode no-op/default tanpa operand per rentang (tabel di bawah) sehingga **seluruh routing** terlatih; badan handler tidak ikut terklaim. |
| LocateCharCommand | CollectParameters (verified) + fake ped pool + UpdateCompareFlag (verified). draw=0, DbgFlag=0, nama ≠ desert5. Varian 2D/3D, radius 0/negatif/besar, in-vehicle, stopped/tidak (IsPedStopped field-only untuk ped non-player). |
| LocateCharCharCommand | Sama, other = ped1. |
| LocateCharCarCommand | Sama, other = vehicle pool. |
| LocateCharObjectCommand | Sama, other = object pool. |
| LocateCarCommand | Sama + VehicleTooFast (CTimer per-side ter-seed, speed vehicle divariasi). |
| LocateObjectCommand | Sama, object. |
| CharInAreaCheckCommand | Kotak sudut-ke-sudut incl. sudut terbalik; opcode 163/164 + 417–426. |
| CarInAreaCheckCommand | Sama + forceFail kecepatan 427/428. |
| ObjectInAreaCheckCommand | Sama, 1257/1258. |
| CharInAngledAreaCheckCommand | Geometri angled murni (`GetRadianAngleBetweenPoints` per-side); depth 0/negatif/besar, segmen diagonal. |
| ObjectInAngledAreaCheckCommand | Sama, 2275/2276. |
| FlameInAngledAreaCheckCommand | Loop 100 `gaShotInfo` per-side ter-seed: tak ada api / flamethrower aktif di dalam / di luar / tipe salah. 1837/1838. |

Catatan atribusi: keluarga Locate memanggil
`CollectParameters`/`UpdateCompareFlag` (sudah verified) tetapi
juga `CTheScripts::IsPedStopped` (belum verified, parsial di
proposal 04) untuk sebagian commandId dan
`CGeneral::GetRadianAngleBetweenPoints` (angled). Kegagalan
kasus Locate bisa berasal dari callee itu — triase per commandId
sebelum menyalahkan fungsi Locate-nya.

## parsial (36)

### Non-handler (9)
| Fungsi | Jalur aman | Penghalang jalur utama |
|---|---|---|
| CMissionCleanup::RemoveEntityFromList | Tipe ∉1..3, handle negatif/generation tak cocok (fake pool), entri ganda, Count wrap; entity ter-resolve dgn bit18=0, atau bit18=1+bIsStatic (bit2) sehingga tanpa `AddToMovingList` | Bit18=1 & tak static → `CPhysical::AddToMovingList` atas moving list per-side tak terinisialisasi. |
| CMissionCleanup::CheckIfCollisionHasLoadedForMissionObjects | Daftar kosong/tipe 0/tak ter-resolve/bit18=0 = loop no-op teramati | Jalur utama: `CColStore::HasCollisionLoaded` + `CIplStore::HaveIplsLoaded` atas store collision/IPL per-side kosong (hasil BELUM TERBUKTI aman), lalu PlaceOnRoadProperly automobile/bike. |
| CMissionCleanup::DoFadeScrewUpCheck | `bScriptHasFadedOut` per-side 0 = return; 1 + PlayerState 1/2 = flag dibersihkan lalu return (Players per-side ter-seed) | PlayerState lain → `TheCamera.Fade(0.5,1)` + `CPad::GetPad(0)->DisablePlayerControls` — state kamera per-side harus di-seed/dibandingkan, belum ada polanya di test_scripting. |
| CRunningScript::ShutdownThisScript | bActive=0; brain di luar 0..5; handle Locals[0] negatif/tak ter-resolve; brain ped (0/2/3) membersihkan bit23 di ped+`0x58C`; brain object (1/4) flag `+0x1A4`; streamed: `GetStreamedScriptWithThisStartAddress` atas tabel StreamedScripts per-side ter-seed (stride 40, usage byte +8; tak ketemu → index 82, decrement entri 82 — seed tabel cukup besar) | Brain 5 mengalokasi `CTaskSimpleFinishBrain` dari task pool + `CScriptedBrainTaskStore::SetTask`. |
| CRunningScript::Process | Gate waktu: ActivateTime > CTimer per-side → loop opcode dilewati; EndOfScriptedCutscenePC=0, IsThisAMissionScript=0, FailCurrentMission per-side 0/1+StackDepth; `ReinitialiseSwitchStatementData` (5 field per-side); return 0. Tambahan: satu WAIT (opcode 1, operand ≠1234) melatih dispatch+ActivateTime | Loop opcode penuh = 27 handler + cutscene skip (CHud::m_BigMessage, CCutsceneMgr) + deatharrest. Bukti gate saja tak cukup untuk klaim penuh. |
| CRunningScript::GivePedScriptedTask | pedHandle=-1 → `CTaskComplexSequence::AddTask` atas ms_taskSequence per-side (slot kosong/tanpa; penuh = delete task, butuh fake vtable dtor); brain-ped mismatch + bit scripted → task di-delete (fake vtable penghitung) | Jalur grup (`CPedGroups::GetPedsGroup`, SetScriptCommandTask) dan event (`CEventScriptCommand` + event group ped+`0x538`, record scripted-task) butuh state ped intelligence/record per-side. Ped tak ter-resolve = deref null (jangan uji). |
| CRunningScript::DoDeatharrestCheck | Disabled; OnAMissionFlag per-side 0; global ScriptSpace[flag]≠1; PlayerState per-side ∉{1,2}; AllowMissionReplay shared ∉{0,7} | Jalur utama: PCStack pop + `CMessages::ClearSmallMessagesOnly` (state pesan per-side) + global=0. Mungkin naik kelas bila ClearSmallMessagesOnly terbukti aman atas tabel pesan nol — BELUM TERBUKTI. |
| CRunningScript::ScriptTaskPickUpObject | Operand lengkap (7 param + 2 label + 1 param); label "NULL" menghindari lookup anim; object tak ter-resolve (nullptr, InitHold melewati RegisterReference) atau dummy+RefGuard; pedHandle=-1 & command≠0x70A = task bocor (quirk) tapi ctor terlatih; command 0x70A = wrap + AddTask sequence. Task pool fake per-side, bandingkan slot task (vtable dinormalisasi) + flags/freeIndex pool | Label anim nyata → GetAnimationBlock/GetAnimation/AddAnimBlockRef; ped nyata → SetTaskSecondary + record scripted-task. |
| CRunningScript::PlayAnimScriptCommand | pedHandle=-1 (→ sequence AddTask); nama anim tak dikenal dgn `ms_numAnimBlocks` per-side = 0 → block nullptr, hierarchy nullptr; varian commandId 0x812/0x605/0xA1A/0x88A mengubah CollectParameters + flags (ScriptParams basi harus di-seed shared); wrap 0xA1A | Anim terdaftar nyata butuh tabel anim block/hierarchy; ped nyata → GivePedScriptedTask jalur grup/event. m_animID sengaja tak terinisialisasi (quirk) — byte itu tak boleh dibandingkan mentah. |

### 27 handler ProcessCommands<rentang> (parsial semua)

Setiap handler adalah switch 100 opcode (total ±168 KB kode
asli): sebagian opcode murni VM (aritmetika var, banding,
lompat, wait, set/baca global), sisanya memanggil subsistem
game (spawn ped/vehicle/object, streaming, radar/HUD/menu,
audio, file, HID/touch, dll). Tak ada handler yang seluruh
opcodenya bisa diisolasi, jadi semuanya parsial. Yang aman
dilakukan per handler, berurutan:
1. **Opcode no-op/default** (kolom "aman" di bawah, TERAMATI
   dari komentar jump-table di Script*Free.cpp): tak membaca
   operand, return 0/-1, state tak berubah. Ini bukti routing,
   bukan bukti badan handler.
2. **Subset opcode murni** (kolom "kandidat murni"): hasil scan
   heuristik case yang hanya memakai
   Collect/StoreParameters, GetPointerToScriptVariable,
   UpdateCompareFlag, dan field lokal/global ter-seed.
   **BELUM TERBUKTI per case** — integrator wajib membaca badan
   case-nya (termasuk fallthrough bersama dan global yang
   disentuh) sebelum memasukkannya; operand harus lengkap dan
   ScriptSpace/Locals/mission-locals per-side di-seed, hasil
   dibandingkan (script buffer + ScriptParams + ScriptSpace
   jendela terkait).
3. Opcode yang menyentuh pool dummy field-only (set flag ped/
   vehicle/object) bisa menyusul dengan fake pool draft ini,
   per opcode, bukan per handler.

| Handler | Aman (no-op/default) | Kandidat murni (heuristik) | Penghalang utama (contoh domain) |
|---|---|---|---|
| 0To99 | 0 | 1(wait),4–7,8/10,12/14,16/18,20/22,24/25,27,31,39,41,43,47,55,57,60,70,77,81,82,94,98 | CWorld, CStreaming, player ped, kamera |
| 100To199 | 195,196 | 102,110,114,118,139,146,149,191 | CCarCtrl, CMessages, CClock, CTimer |
| 200To299 | 268 | 214,226,259,262,265–267,273,274,279 | Spawn ped/vehicle (CWorld::Add, pool), CPad |
| 300To399 | 354,358,385,393 | 397,398 | CRadar/blip, CUserDisplay, CRestart, car generators |
| 400To499 | 402 (default -1) | 426,428,432,445,448 (Locate/Area) | CWeather, CMessages, cutscene |
| 500To599 | 540,561,592 | 519,565,566 | CStreaming, CPickups, CDarkel, garages |
| 600To699 | 676,677 | 659 | Garages, CRadar, streaming (hanya 659–697 terimplementasi) |
| 700To799 | 741,742,755,793 | 748 | CStats, cutscene, CTimer |
| 800To899 | 800 (default -1) | 821,899 | CWorld, CPickups, explosion, ped groups |
| 900To999 | 937,980,986,991,993 | 918,936,938,943,951,957,985,999 | CTxdStore, vehicle state, CMessages |
| 1000To1099 | 1001 (default -1) | 1008,1069,1078,1084,1088,1093 | CFileMgr (file!), localisation, CPad |
| 1100To1199 | 1101,1104,1105,1117,1129,1153,1154,1171,1180,1182,1183,1185 | 1108,1116,1142,1157,1160,1162,1188,1199 | CPickups, CHID, CRemote, ped groups |
| 1200To1299 | 1212,1214,1215,1223,1269,1287,1291,1299 | 1299 | CStreaming, CRadar, task, anim, roadblocks |
| 1300To1399 | 1301,1313–1317,1344,1349,1352,1355,1357,1361,1362,1366,1367,1371,1385 | 1385 | CRadar, CPickups, CPopulation, motion blur |
| 1400To1499 | 1400–1402 (default -1) | 1406,1409,1430,1434,1438,1440,1460,1462,1466–1470,1477,1494,1496 | CStats, task, point lights |
| 1500To1599 | 1503 (no-case 0) | 1513,1537,1541,1590 | Vehicle recording, decision maker file loader |
| 1600To1699 | 1600 (no-case 0) | 1686 | Damage manager, task record |
| 1700To1799 | 1700 (no-case 0) | — (1748 = default -1 eksplisit) | CTrain, vehicle recording, streaming |
| 1800To1899 | 1809 (no-case 0) | 1842,1897 | Conversations, shopping, zones, anim |
| 1900To1999 | 1902 (no-case 0); 1977 = -1 | — | Shopping, IPL store, CTrain, task |
| 2000To2099 | 2001 (no-case 0) | 2095 | Model info, CWorld, ped type |
| 2100To2199 | 2104 (no-case 0); 2132/2149 = -1 | — | CRadar, zones, car AI/recording |
| 2200To2299 | 2201,2202,2205,2209,2218,2222,2224,2252–2255,2261 | 2200,2211,2220,2233,2236,2239,2242,2245,2257,2259,2269,2270,2273,2274,2276,2279,2282,2296 | Menu system, conversations, entry-exit |
| 2300To2399 | 2300 (no-case 0) | 2322,2330,2356,2365,2366,2373 | CStats, post effects, gang wars, water level |
| 2400To2499 | 2402,2403,2425,2430,2431,2447,2448,2451,2457,2469,2481; 2441 = -1 | 2435,2461,2462,2464,2467,2470,2476,2477,2489,2490,2493–2495,2497 | Game logic, entry-exit, shopping, stats |
| 2500To2599 | 2502 (no-case 0) | 2510,2514,2520,2527,2529,2532,2540,2542–2544,2555,2586,2590,2596 | CFont/menu, stats, CPad, task |
| 2600To2699 | 2612,2616,2626 (no-case 0); >2704 = -1 | 2604,2605,2607,2615,2617,2623,2628,2632,2640,2664,2702 | **CTouchInterface/CHID (input!)**, CFont, CMessages, menu |

## tidak-bisa (2)

| Fungsi | Alasan |
|---|---|
| CMissionCleanup::Process | Selalu: ±40 panggilan subsistem (train/plane/gangwars/garages/wanted/pickups/roadblocks/streaming/pathfind/camera/audio/weather/fire/HUD/ped-group/player/pad/stats/ped-type acquaintances) + deref `FindPlayerWanted(-1)` dan `Players[0].pPed` tanpa cek null. Tak ada jalur no-call; fake state yang dibutuhkan praktis seluruh game. |
| CRunningScript::SetCharCoordinates | Setiap jalur memanggil `CTheScripts::ClearSpaceForMissionEntity` (tidak-bisa di proposal 04: collision dunia + penghapusan entity nyata), ditambah vtable SetPosn `+0x78`, `FindGroundZForCoord` bila z≤-100, `GetDistanceFromCentreOfMassToBaseOfModel` (model info), teleport grup. Tak ada jalur aman. |

## Kebutuhan OS/input/file/state/script VM (ringkas untuk integrator)

- **OS/file**: tidak ada untuk 19 langsung + jalur parsial di
  atas. Jangan salin `mainV1.scm`/aset game ke APK tes; bytecode
  operand sintetis dibuat adapter di buffer sendiri, PC tak
  pernah menunjuk file. Pengecualian yang tetap di luar:
  opcode 1000–1099 menyentuh CFileMgr, 1500-an decision-maker
  file loader — jangan uji opcode itu.
- **Input**: hanya `GetPadState` membaca `Pads` per-side
  ter-seed (tak ada HID/touch/gamepad nyata). Handler
  2600–2699 adalah wilayah CTouchInterface/CHID — opcode
  input-nya tidak-bisa diisolasi; `DoFadeScrewUpCheck` jalur
  utama menulis DisablePlayerControls di pad yang sama.
- **Script VM state**: operand type 1/6 (juga 2=global, 3=local,
  4=i8, 5=i16, 7/8=array bila subset murni diperluas — pola
  test_scripting case 2); `ScriptParams` shared reseed+snapshot;
  ScriptSpace + mission locals per-side di-seed untuk opcode
  var/global; AndOrState/NotFor/CmpFlag; ActivateTime vs
  CTimer per-side; PCStack/StackDepth untuk deatharrest/fail;
  CommandsExecuted per-side (wrap uint16); tabel switch
  statement per-side untuk Process; StreamedScripts per-side
  (stride 40) untuk Shutdown; Locals[0] = handle brain.
- **State per-side lain**: DbgFlag=0 (semua Locate/Area),
  ms_fTimeStep/ms_fOldTimeStep, gaShotInfo, Players/
  PlayerInFocus, bScriptHasFadedOut, OnAMissionFlag,
  FailCurrentMission, ms_taskSequence/ms_iActiveSequence,
  ms_numAnimBlocks=0, Pads.
- **State shared**: ScriptParams, AllowMissionReplay
  (reseed/snapshot). `rand()` tak dipakai fungsi kelompok ini
  di jalur yang diusulkan.
- **Dummy/fake**: fake pool ped/vehicle/object stride asli
  (draft), entity pos inline, ped non-player; untuk parsial
  task: fake task pool + vtable dtor penghitung + RefGuard
  `CReferences::pEmptyList` (pola test_events) bila object
  dummy nyata dipakai di ScriptTaskPickUpObject.
- **Urutan integrasi usulan**: (1) 19 langsung dari draft .cpp
  (6 kasus); (2) parsial berjalur-utama-nyaris-penuh:
  RemoveEntityFromList, ShutdownThisScript (tanpa brain 5),
  DoDeatharrestCheck (early), Process (gate+WAIT),
  ScriptTaskPickUpObject/PlayAnimScriptCommand (sequence) —
  keputusan klaim `verified` ada di integrator/Farhan;
  (3) subset opcode murni per handler sesudah verifikasi badan
  case, mulai 0To99 (VM inti) lalu 2200/2400/2500-an yang
  kandidat murninya terbanyak; (4) sisanya tetap `reversed`
  dengan alasan di tabel ini.
