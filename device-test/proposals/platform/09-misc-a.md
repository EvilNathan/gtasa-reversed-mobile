# Proposal adapter A/B — PLATFORM/INPUT kelompok 9/10 (retry)

Kelas: `CStuntJumpManager`, `CPed`, `CEntryExitManager`, `CPedPath`,
`CStreamedScripts`, `CHIDJoystick`, `CConversationForPed`,
`CPedToPlayerConversations`, `CGarages`, `CPickup`.
Sumber daftar: `ledger/functions-arm64.csv`, `subsystem='Platform/Input'`,
`status!='verified'`, class di sepuluh kelas di atas → **41 fungsi**
(CStuntJumpManager 7, CPed 5, CEntryExitManager 5, CPedPath 5,
CStreamedScripts 4, CHIDJoystick 3, CConversationForPed 3,
CPedToPlayerConversations 3, CGarages 3, CPickup 3).

Draft adapter: `09-misc-a.cpp` di folder ini (hanya kategori **langsung**,
31 fungsi). Belum terdaftar, belum di-compile di build APK, belum diuji
perangkat — status semua fungsi tetap `reversed` sampai A/B lulus di device.
Tidak ada file bersama yang disentuh; tidak ada commit/push/perangkat.

## Rubrik klasifikasi

Sama dengan kelompok 8:

- **Langsung (L)** — cabang bermakna (bukan cuma no-op) bisa dijalankan
  dengan pola seeding yang sudah terbukti di `test_platform_world.cpp`
  (buffer fake ped/vehicle, `pwSeedPlayer`, `gpair/gseed/gcmp` statics dua
  sisi, posisi jauh dari kamera) ditambah seeding kecil yang layout-nya
  sudah TERAMATI di source. Cabang spawn/streaming/render/audio di dalam
  fungsi yang sama dicatat sebagai terlarang, bukan penghalang.
- **Parsial (P)** — hanya cabang degenerat/gate yang aman, atau cabang
  bermakna butuh seeding baru yang feasible tapi belum terbukti
  (quadtree berisi item, RwStream asli, AudioEngine terinisialisasi,
  world sector berisi collision), atau efek sampingnya hanya sebagian
  yang bisa dibandingkan bitwise.
- **Tidak-bisa (T)** — tanpa gate aman, atau perilaku original memang
  tidak bisa dibandingkan (trap yang sengaja tidak dipertahankan).

## Hitungan

| Kelas | L | P | T | Total |
|---|---:|---:|---:|---:|
| CStuntJumpManager | 7 | 0 | 0 | 7 |
| CPed | 3 | 2 | 0 | 5 |
| CEntryExitManager | 4 | 1 | 0 | 5 |
| CPedPath | 5 | 0 | 0 | 5 |
| CStreamedScripts | 3 | 1 | 0 | 4 |
| CHIDJoystick | 2 | 0 | 1 | 3 |
| CConversationForPed | 3 | 0 | 0 | 3 |
| CPedToPlayerConversations | 2 | 1 | 0 | 3 |
| CGarages | 2 | 1 | 0 | 3 |
| CPickup | 0 | 3 | 0 | 3 |
| **Total** | **31** | **9** | **1** | **41** |

## Temuan kunci dari source (yang menentukan klasifikasi)

1. **`CalcPedRoute` flag `PPFLG_CANJUMPCARS` (1) murni.** Flag itu
   melewati seluruh scan repeat-sector; sisanya Dijkstra 40×40 di stack
   plus `CWorld::AdvanceCurrentScanCode` (seed `ms_nCurrentScanCode`
   dua sisi, jangan 0xFFFF — itu memicu `ClearScanCodes` menyapu world).
   Flag 0/2 dengan `ms_aRepeatSectors[256]` (stride 0x18) di-nol-kan dua
   sisi juga aman dan menguji jalur scan kosong. Quirk output (index C
   tak pernah naik, `pCoorsList[0]` ditimpa TopLeftPoint tiap langkah,
   x/y terakumulasi) justru teramati penuh dari buffer output yang
   di-seed pola — jangan nol-kan output.
2. **Blockade butuh fake model-info, bukan streaming.** `AddBlockade`
   membaca colmodel lewat `ms_modelInfoPtrs[model]->m_pColModel`
   (+0x30; box min +0x00/max +0x0C, sphere centre +0x18/radius +0x24)
   dan matrix entity (seed, jangan null — `GetMatrix()` mengalokasi).
   Entity type 2 (vehicle) menghindari jalur special colmodel
   (`+0x5EF`); pakai type 4/1. Preseden `pwFakeModelInfos` sudah ada,
   tapi di sini colmodel-nya harus berisi box/sphere nyata, bukan cuma
   flags door.
3. **Input Yes/No percakapan bisa dipalsukan lewat widget 157.**
   `CPad::ConversationYes/NoJustDown` membaca byte `+0xA4/+0xA5` widget
   `m_pWidgets[157]`, sesudah `IsTouched(0x9D)` pada widget yang sama
   (0x9D = 157). Fake widget 0xC0 dengan vtable slot 20 (`IsTouched`)
   menunjuk fungsi adapter yang return false membuat itu aman;
   `ApplyPriority` hanya menulis `m_bEnabled` (+0x59) dan
   `m_nFrameCount` (+0x88). Widget null dua sisi = Yes/No selalu false.
   `DisablePlayerControls` adalah `Pads[0]+0x110` (uint16).
4. **Percakapan sunyi = tanpa audio/message.** `CConversationForPed::Update`
   dengan `m_bSuppressSubtitles=1` dan semua speech id node = 0 tidak
   menyentuh `CMessages`/`CText`/`CPed::Say`/mission-audio sama sekali;
   state machine penuh (gate, waiting, promosi 2→3, ped-speaks,
   jawaban Yes/No) teramati dari `this` 0x20. Speech ≠ 0, subtitle
   menyala, dan speech negatif (mission audio + `m_AwkwardSayStatus`)
   terlarang di L.
5. **Release percakapan aman di-seed.** `ReleasePlayerConversation`
   return dini bila `s_bPlayerConversationHappening=0`; dengan happening=1
   dan `s_pConversationPedSlot1=-1` hanya flag dibersihkan; slot ≥ 0
   meng-`Initialise` slot (stride 0x28) bila `m_InUse` 0/4. Semua
   statics-nya bisa di-gpair. `IkIsLooking` false bila secondary task
   slot 5 di intel ped kosong. `EnablePedSpeech` hanya membersihkan
   byte disabled di speech entity ped (+0x340, byte ±+0x401) bila
   terinisialisasi.
6. **Detonator dan ammo bisa di-seed lewat tabel WeaponInfo.**
   `aWeaponInfo[80]` stride 0x70 (fire type +0x00, modelId +0x0C,
   modelId2 +0x10, slot +0x14, flags +0x18, ammo +0x20) di-seed dua sisi:
   slot detonator 12, modelId/modelId2 = -1 → `GiveWeapon` tidak
   menyentuh model/AddRef; current weapon ≠ slot → tidak ada
   `AddWeaponModel`. Perhatian: `CPickup::ExtractAmmoFromPickup`
   membaca field **+0x14** sebagai gerbang 3..5 (di layout itu slot,
   bukan fire type — ikuti kode reversed apa adanya), dan `GrantAmmo`
   memakai slot yang sama lewat `GetWeaponSlot`.
7. **AudioEngine belum terinisialisasi pernah crash** (preseden
   `test_platform_world.cpp` r5). Semua cabang yang memanggil
   `ReportFrontendAudioEvent` (reward stunt jump, grant ammo pickup,
   collect money) dikeluarkan dari L; itu alasan utama keluarga
   `CPickup` P, bukan L.
8. **`CheckStreamedScriptVersion` selalu true** di build ini, jadi
   `LoadStreamedScript` langsung mengalokasi `SizeInBytes` dan membaca
   `RwStreamRead` — tanpa RwStream asli (memory/file) tidak ada cabang
   bermakna yang aman; `SizeInBytes=0` + stream null belum terbukti
   aman di RW. Sebaliknya `StartNewStreamedScript` feasible:
   `pIdleScripts` di-seed node script fake 0x130 dua sisi,
   `IsMissionSave=0`, dan entri `ms_aInfoForModel[index+0x6676]`
   (stride 0x14, flags +0x06) di-seed `GAME_REQUIRED|MISSION_REQUIRED`
   agar `SetMissionDoesntRequireModel` hanya membersihkan bit mission
   lalu break (model > 19999). Memory ada tapi idle list kosong =
   deref null (quirk) — terlarang.
9. **File-local statics tidak bisa di-reset dari adapter.**
   `gpEntryExitCycle` (GotoNext/Previous), `GarageToBeTidied`
   (CGarages::Update), `RandomPed`/`pLastVehicle`
   (CPedToPlayerConversations::Update), dan dummy entry-exit
   `GotoEntryExit` bertahan antar panggilan orig→rev dalam satu child.
   Desain wajib: pool dengan **satu** kandidat linked untuk
   GotoNext/Previous (kedua sisi mengitari pool dan menemukan kandidat
   yang sama), semua garage Type 0 untuk cabang tidy, pool ped semua
   free untuk pencarian percakapan. Dummy dibandingkan lewat
   `mp_Active` yang dinormalisasi (pointer beda antar library), bukan
   bitwise statics.
10. **D0 `CHIDJoystick` adalah trap `brk #1`** di original dan reversed
    sengaja menghapus normal (quirk dicatat, tidak dipertahankan).
    Memanggilnya meng-crash child original dan perilakunya memang beda
    by design → T. D2 aman: sprite texture null + mappings heap/null,
    bandingkan di luar vtable (+0x00..0x08 beda antar library).

## Tabel per fungsi

### CStuntJumpManager (source/game/Control/StuntJumpManager.cpp)

Statics: `mp_poolStuntJumps`, `mp_Active`, `m_bActive`, `m_bHitReward`,
`m_iTimer`, `m_jumpState`, `m_iNumJumps`, `m_iNumCompleted` — gpair semua.
Pool 0x20 (storage +0x00, flags +0x08, size +0x10, freeIndex +0x14,
owns +0x18), jump stride 0x44 (bbStart +0x00, bbEnd +0x18, camera +0x30,
score +0x3C, passed +0x40, found +0x41).

| Fungsi | Addr | Kat | Alasan / seeding / cabang |
|---|---|---|---|
| Init | 0x430300 | L | Alokasi pool 256: bandingkan m_bActive, size/freeIndex/owns, flags semua 0x80; isi storage tak terinisialisasi jangan dibandingkan, pointer dinormalisasi non-null. Cleanup pakai Shutdown sisi yang sama. Statics lain sengaja tak disentuh (quirk) — seed pola dan buktikan. |
| Shutdown | 0x4303BC | L | Pool null; heap pool+arrays owns=1; size 0 (arrays tak dibebaskan/dinull-kan, tangkap pointer sebelum, free manual); owns=0. Bandingkan mp_poolStuntJumps null. |
| ShutdownForRestart | 0x430438 | L | Pool fake bersama, flags pola → semua 0x80; mp_Active/hit/timer/state/counts reset, m_bActive bertahan. Pool null = crash original, terlarang. |
| Update | 0x4304D0 | L | Subset: pool null; INACTIVE gate (m_bActive, PlayerState, tanpa vehicle, flag ped +0x584 bit8, appearance via pHandling +0x4A8 nibble +0xCF, driver +0x5A0, collision +0xE9, speed +0x68), scan 256 slot tanpa match; JUMPING mp_Active null, landed collision+timer>99, end-box hit, belum landed; LANDED timer<300, ≥300 tanpa reward (hit=0 / passed=1) → timeScale=1, RestoreWithJumpCut (TheCamera nol dua sisi, ped type-1 agar RegisterReference early-return), state inactive. Terlarang: match start-box ditemukan (stats+kamera TakeControl), reward dibayar (stats/score/audio/text/message), timer menyeberang 1000 (passenger Say). Seed CTimer ms_fTimeStep, Players Score +0xF0/PlayerState +0x118. |
| Render | 0x430AE8 | L | Body kosong; panggil dua sisi. |
| AddOne | 0x430AEC | L | Tanpa pool → -1; pool fake bersama: slot bebas pertama, wrap, penuh → -1, generation flag naik; quirk storage null index 0 → -1 sesudah flag terpakai, m_iNumJumps tak naik. Bandingkan jump/flags/pool/counts snapshot-restore. |
| SetActive | 0x430BF8 | L | true/false, bandingkan m_bActive. |

### CPed (source/game/Peds/Ped.cpp) — ped fake 0xA00, intel 0x200

Offset: intel +0x538 (task manager +0x08 di dalamnya: primary slot
+0x08+slot*8, secondary +0x30+slot*8; event group +0xC8, count +0xD8,
events +0xE0), playerData +0x540, CharCreatedBy +0x548, moveState
+0x550, flags +0x584 (bInVehicle byte +0x585 bit0), pedType +0x720,
weapon slots +0x730 stride 0x20, money +0x932, speech entity +0x340.
Fake task: vtable slot 3 GetSubTask → null, slot 5 GetTaskType → type
di task+0x10. Fake event: vtable slot 2 GetEventType → type di +0x10.

| Fungsi | Addr | Kat | Alasan / seeding / cabang |
|---|---|---|---|
| PedIsReadyForConversation | 0x3C5E2C | L | inVehicle → false; fighting task secondary 0 type 0x3F8 → false; checkPlayer + wanted ≠ 0 → false; moveState 4..7 → false; CharCreatedBy 2 → true dini; task 0x4B4 / event 0x13 → false; intel kosong → true. Player di-seed untuk wanted. |
| PedIsInvolvedInConversation | 0x3C7F24 | L | `CPedToPlayerConversations::m_pPed` gpair: sama dengan this / null / ped lain. |
| PedCanPickUpPickUp | 0x3E4A60 | L | Mengabaikan this, membaca Players[0]: intel kosong → true; task 0x2BD → false; task 0x640 → false. |
| CreateDeadPedMoney | 0x3E8A00 | P | Gate: `CLocalisation::nastyGame` gpair 0/1, pedType mask 6/18/19, CharCreatedBy 2 tanpa bHasAlreadyBeenRecorded (flags word+0x04 bit13), inVehicle, money<10. Sukses = CreateSomeMoney: world sector kosong → tak ada ground, tak ada spawn, money=0, konsumsi rand (srand sinkron + bandingkan rand berikut). Preseden CreateSomeMoney sendiri P di kelompok 8; spawn butuh collision ground. |
| CreateDeadPedWeaponPickups | 0x3E8BD8 | P | Gate inVehicle/bDoesntDropWeaponsWhenDead (flags word+0x08 bit9); semua slot unarmed/detonator/ammo-0 non-melee → loop kosong + ClearWeapons (seed WeaponInfo modelId -1, clump/goggles null, current 0). Bermakna: CreatePickupCoorsCloseToCoors world-kosong fallback + rand, merge scan aPickUps[620] stride 0x24 (type 4, model +0x1C, coors terkompresi +0x14), GenerateNewOne jauh kamera, AmmoForWeapon_OnStreet, WeaponInfo model +0x0C. Feasible tapi seeding besar; jangan lebarkan tanpa itu. |

### CEntryExitManager (source/game/Control/EntryExitManager.cpp)

Entry-exit stride 0x40 (title +0x00, rect +0x08, pz +0x18, spawn
+0x20..0x2C, flags +0x30, areacode +0x32, extracol +0x33, pLink +0x38).
Statics: mp_Active, mp_poolEntryExits, ms_entryExitStackPosn,
ms_exitEnterState, ms_bDisabled; CEntryExit::ms_spawnPoint/ms_pDoor/
ms_bWarping; CGame::currArea.

| Fungsi | Addr | Kat | Alasan / seeding / cabang |
|---|---|---|---|
| Update | 0x3CA290 | P | Quadtree kosong feasible: node fake 0x40 depth 0, items null, children null → kedua GetAllMatching mengembalikan list kosong; seed cutsceneProcessing, Pads[0]+0x110, coop (Players[1] null), TheCamera, player ped; ms_exitEnterState 3→4 / lain→0, mp_Active null. Bermakna butuh item quadtree (node list CPtrNodeSingleLink) + marker gate (enabled/area/IsSphereVisible/jam/dist — PlaceMarkerCone terlarang) dan delegasi TransitionStarted/Finished (subset in-vehicle kelompok 8). Seeding baru, belum terbukti → P. |
| GotoEntryExit | 0x3CBD4C | L | mp_Active non-null → return dini. Null → stackPosn=0, warping=1, spawnPoint=arg, pDoor=null, dummy terisi dari FindPlayerCoors(0)/currArea/title 7 char/flags 0x4002\|((flags&8)<<1), pLink dua arah, mp_Active=dummy. Bandingkan dummy lewat mp_Active ternormalisasi (temuan 9). |
| GotoEntryExitVC | 0x3CBE54 | L | Pool fake: reverse scan, skip flag link 0x4, title strncasecmp 8, match pertama dari belakang; tanpa match = no-op. Delegasi GotoEntryExit. |
| GotoNextEntryExit | 0x3CBF44 | L | Satu kandidat occupied+flag 0x4+pLink (temuan 9); wrap ke index 1 tak pernah 0 — kandidat hanya di index 0 = loop selamanya, terlarang. Reset mp_Active antar sisi. |
| GotoPreviousEntryExit | 0x3CBFD8 | L | Sama, arah mundur; kandidat tunggal. |

### CPedPath (source/game/Control/PedPath.cpp)

Node stride 0x18 (BlockedState +0x00, X +0x01, Y +0x02,
DistanceToTarget +0x04, pNext +0x08, pPrevious +0x10), grid 40×40.
Entity fake: matrix +0x18, flags +0x28 (bUsesCollision bit0), model
+0x32, scanCode +0x48, info type +0x5A.

| Fungsi | Addr | Kat | Alasan / seeding / cabang |
|---|---|---|---|
| CalcPedRoute | 0x3E2490 | L | Temuan 1. Kasus: jarak >23.8 per sumbu → 0; sel sama → 0; flag 1 rute lurus/diagonal, requested 0/1/5; flag 0/2 sector kosong; output di-seed pola (quirk akumulasi teramati); *pNumNodesGiven. Hindari rute yang memaksa bucket ≥409 (indeks aDistList[414..] di luar array, BELUM TERBUKTI reachable). |
| AddBlockade | 0x3E2E6C | L | Temuan 2: entity+matrix+modelinfo+colmodel fake; di dalam grid (sel terblokir, sel preset 2 bertahan), bound sphere di luar grid → early-out 4 arah. Bandingkan grid penuh. |
| AddBlockadeSectorList | 0x3E2E04 | L | List fake: sudah ter-scan (scanCode == ms_nCurrentScanCode), tanpa bUsesCollision, valid, duplikat valid (kedua diskip sesudah stamp). Bandingkan grid + scanCode entity. |
| AddBuildingBlockade | 0x3E3160 | L | Type ≠ 1 → no-op; type 1 → sama seperti AddBlockade (tetap menandai BLST_CAR, quirk). |
| AddBuildingBlockadeSectorList | 0x3E3468 | L | Kombinasi dua di atas. |

### CStreamedScripts (source/game/Scripts/StreamedScripts.cpp)

This 0xCD8: slot stride 0x28 (memory +0x00, users +0x08,
indexUsedByScriptFile +0x0A, filename +0x0C[20], size +0x20),
SizeOfLargest +0xCD0, NumberOfStreamedScripts +0xCD4.

| Fungsi | Addr | Kat | Alasan / seeding / cabang |
|---|---|---|---|
| ReadStreamedScriptData | 0x3FF83C | L | Seed ScriptSpace[339000] dua sisi 0x400 byte pertama: tiga hop int32 tak sejajar di +3, largest di base+8, record 28 byte di base+0x10 (nama[20], size +0x18) urutan beda dari registrasi. Nama harus <20 char ber-NUL (salinan stack 20 byte tanpa NUL = strcasecmp membaca lewat). Record tak terdaftar menulis ScriptStructures[-1] — hanya dengan guard prefix di buffer adapter dan probe terpisah, bukan di draft. |
| LoadStreamedScript | 0x3FF998 | P | Temuan 8: butuh RwStream asli (memory stream via RwStreamOpen atau file fixture dari cache yang disalin ke external files dir, jangan ubah cache) agar RwStreamRead mengisi buffer; bandingkan isi buffer + return true. SizeInBytes 0/stream null belum terbukti. |
| StartNewStreamedScript | 0x3FFA10 | L | Temuan 8: memory null + IsMissionSave 0 → null; memory ada + idle script fake + streaming info game-required → script ter-reset (nama "noname", ip/base = memory bersama, bIsThisAStreamedScript +0x117), users naik, pActive/pIdle berpindah. IsMissionSave=1 + memory null = RequestModel/LoadAllRequestedModels streaming, terlarang. |
| RemoveStreamedScriptFromMemory | 0x3FFACC | L | Heap buffer per sisi → dibebaskan, pointer null, NumberOfUsers tak disentuh (quirk); sudah null → no-op. |

### CHIDJoystick (source/game/HUD/HIDJoystick.cpp) — this 0x28

Mappings +0x08 (numEntries/numAlloced/dataPtr), sprite +0x18
(texture +0x18), context byte +0x20.

| Fungsi | Addr | Kat | Alasan / seeding / cabang |
|---|---|---|---|
| InternalGetInputType | 0x347EB0 | L | Konstanta HID_INPUT_TYPE_JOYPAD; bandingkan return dua sisi (jangan hardcode nilai enum). |
| ~CHIDJoystick (D2) | 0x347EB8 | L | Temuan 10: sprite texture null, mappings heap per sisi / null → counts 0, dataPtr null; bandingkan di luar vtable. Texture non-null = RwTextureDestroy, terlarang. |
| ~CHIDJoystick (D0) | 0x347F04 | T | Trap brk #1 original vs delete normal reversed (temuan 10). Jangan panggil; catat sebagai tidak-bisa A/B. |

### CConversationForPed (source/game/Peds/ConversationForPed.cpp)

This 0x20 (firstNode +0x00, currentNode +0x04, pPed +0x08,
lastChange +0x10, lastClose +0x14, status +0x18, enabled +0x1C,
suppress +0x1D). Node stride 0x18 di CConversations::m_aNodes[50]
(name +0x00, nodeYes +0x08, nodeNo +0x0A, speech +0x0C/Y +0x10/N +0x14).

| Fungsi | Addr | Kat | Alasan / seeding / cabang |
|---|---|---|---|
| Clear | 0x3C5564 | L | flag true: field reset, status/enabled/suppress bertahan. flag false: pohon node seed (yes/no/leaf, nama stale byte 1..7 bertahan) ter-ClearRecursively post-order; firstNode -1 membaca m_aNodes[-1] — hanya bila guard, bukan di draft. Siklus node = rekursi tak terbatas, terlarang. |
| Update | 0x3C5770 | L | Temuan 3+4: gate tanpa ped/disabled/di luar posisi → status 0; waiting refresh lastClose; status 2 >4000 ms → 3; status 1 timeout → ped-speaks sunyi → 2; close >10000 → ped-speaks; jawaban Yes (widget +0xA4) / No (+0xA5, No menang seri) maju node → status 1. Player/ped dekat, facing dot ≤ 0, speed 0, ready. Terlarang: speech ≠ 0, subtitle, speech negatif. |
| IsPlayerInPositionForConversation | 0x3C5C50 | L | Jarak >4, facing dot >0, speed player >0.01, damage oleh player <6000 ms (ped +0x940/+0x948, timer seed), flag+grup berisi member (ms_groups stride 0x4A0, membership +0x10, members +0x18), ready player/ped false, sukses flag false/true grup kosong. Matrix kedua ped wajib ada (forward +0x10 dideref tanpa cek). |

### CPedToPlayerConversations (source/game/Peds/PedToPlayerConversations.cpp)

Statics m_State, m_pPed, m_Topic, m_StartTime,
m_TimeOfLastPlayerConversation, m_bPositiveOpening, m_bPositiveReply.

| Fungsi | Addr | Kat | Alasan / seeding / cabang |
|---|---|---|---|
| Clear | 0x3C6C40 | L | Temuan 5: state 0 (tanpa release), state ≠0 + happening 0/1 slot -1/slot valid inUse 4; m_pPed null, lastTime 0, topic/start/flags stale (quirk). Bandingkan statics + speech statics + slot. |
| Update | 0x3C6C88 | P | Subset aman: state 0 cooldown 30000; wanted ≠ 0; ada conversation aktif (m_aConversations[14] stride 0x20 status +0x18); gang wars; pool ped fake semua free (RandomPed lokal, temuan 9) → tanpa kandidat; state 1 tanpa ped / timeout dengan IK kosong + positive 0; state 2 timer/talking; state 3 timer; state >3. Bermakna penuh butuh kandidat ped pool + GetIsOnScreen (kamera) + WillPedChatAboutTopic (speech entity) + stats/clothes + Say/AttackPlayer (task alloc) + StartConversation (Request/IK look-at) — seeding baru besar. In-vehicle: pLastVehicle RegisterReference, pakai vehicle type-1. |
| EndConversation | 0x3C7E78 | L | Temuan 5: state 0, release, EnablePedSpeech m_pPed, IK kosong dua ped; m_pPed null. m_pPed/timer tak dibersihkan (quirk). IK looking = AbortLookAt, di luar L. |

### CGarages (source/game/Objects/Garages.cpp)

aGarages[50] stride 0xF4 (base +0x00, delta +0x0C, ceiling +0x1C,
min/max +0x28, openness +0x38, name +0x48, type +0x50, state +0x51,
flags +0x52), aCarsInSafeHouse[20][4] stride 0x40 (coor +0x00,
flagsLocal +0x0C, bits +0x10, model +0x12, mods +0x14, colours +0x32,
radio +0x36, comp +0x37, bomb +0x39, paint +0x3A, nitro +0x3B,
front +0x3C).

| Fungsi | Addr | Kat | Alasan / seeding / cabang |
|---|---|---|---|
| Update | 0x3D4134 | P | Coop (Players[1] ada) → return; semua Type 0 + frame&0xF ≠ 0xC → bCamShouldBeOutside=0, pOldToGarageWeAreIn/TheCamera +0x7F0/+0x7F8 shuffle; frame == 0xC + semua Type 0 → tidy degenerat (GarageToBeTidied lokal, temuan 9). Garage Type ≠ 0 = CGarage::Update pintu/audio/player dan TidyUpGarage/Close (world sweep) — di luar subset aman. |
| GivePlayerDetonator | 0x3D7D1C | L | Temuan 6: WeaponInfo[40] slot 12 model -1; slot kosong → Initialise; sudah detonator → ammo naik + reload lalu state slot dinolkan (tulis +0x734+slot*32); playerData current slot +0x2C = slot; ped +0x8D0 55 bertahan / lain → 40. Bandingkan ped+playerData snapshot-restore. |
| StoreCarInNearestImpoundingGarage | 0x3DA860 | L | NumGarages seed, type 33/34/35 terdekat (jarak 2D ke base), tanpa kandidat → no-op; baris safehouse type→index 12/13/14, hitung 3 slot pertama, penuh → geser; StoreCar vehicle fake bermatrix (tanpa matrix crash, quirk), modelinfo remap kosong → paint -1. Bandingkan aCarsInSafeHouse. Vehicle: model +0x32, phys flags +0x64, radio +0x246, hFlags +0x4B8, flags +0x568 (stereo byte +0x56E bit4), colours +0x574, comp +0x578, upgrades +0x57A, nitro +0x5EE, bomb byte +0x61A, baseType +0x734. |

### CPickup (source/game/Objects/Pickup.cpp) — slot stride 0x24

CurrentValue +0x00, pObject packed +0x04, MonetaryValue +0x0C,
RegenerationTime +0x10, coors terkompresi +0x14 (×0.125), MI +0x1C,
ReferenceIndex +0x1E, Type +0x20, flags +0x21 (State bit0, bNoAmmo
bit1, help bit2, nearby bit3, textIndex bit4..6). Slot harus di
aPickUps asli bila RemoveSlot jalan (index dari this-aPickUps).

| Fungsi | Addr | Kat | Alasan / seeding / cabang |
|---|---|---|---|
| GiveUsAPickUpObject | 0x3E46D4 | P | Hanya degenerat aman: CutsceneLoadStatus == 2 → *object = null, return. Bermakna = spawn CObject dari pool (MakeSureSlotInObjectPoolIsEmpty/ObjectCreate) + modelinfo vtable slot 5 + RW frame + RegisterReference + PickUpShouldBeInvisible — membandingkan pointer object hasil spawn bukan perilaku. |
| Update | 0x3E4AB4 | P | Subset: State 1 timer belum lewat → false; asset revenue jauh player (akrual + clamp + object amount +0x1A2); mine inactive tanpa vehicle; floating package gravitasi + water level; tail expiry once/money (RemoveSlot: radar blip statics + object vtable slot 1 fake). Collect penuh menyentuh pad/touch/HID, GivePlayerGoodies, GiveDelayedWeapon, audio, Say, help message — seeding baru. pObject null + State 0 = spawn, terlarang. |
| ExtractAmmoFromPickup | 0x3E6F30 | P | pObject fake wajib ada (deref tanpa cek): model → weapon type via MI_* global (baca dari original) / modelinfo vtable slot 5 type 4 + weapon +0x50; Type in-shop → return; field WeaponInfo +0x14 di luar 3..5 → return (temuan 6); MonetaryValue 0 + bNoAmmo → hanya MonetaryValue=0, bNoAmmo=1. Grant bermakna memanggil FrontendAudio(6) — AudioEngine belum terinisialisasi (temuan 7). |

## Kebutuhan state/input/file (ringkas untuk integrator)

- **Selalu dua sisi** (rev_ bind ke salinan reversed, bukan original):
  semua statics kelas di atas; CTimer (m_snTimeInMilliseconds,
  ms_fTimeStep, ms_fTimeScale, m_FrameCounter); CWorld::Players[2]
  stride 0x1D8 + PlayerInFocus; TheCamera 0xDB0; Pads[2] stride 0x158;
  CTouchInterface::m_pWidgets[190]; CConversations::m_aNodes[50] +
  m_aConversations[14] + m_AwkwardSayStatus; speech statics
  CAEPedSpeechAudioEntity (s_PedSpeechSlots[6] stride 0x28,
  s_pConversationPedSlot1, s_pPlayerConversationPed,
  s_bPlayerConversationHappening); CModelInfo::ms_modelInfoPtrs
  (entri yang dipakai saja); aWeaponInfo[80] stride 0x70 (entri yang
  dipakai); CWorld::ms_nCurrentScanCode + ms_aRepeatSectors[256]
  stride 0x18 (CalcPedRoute flag ≠ 1); CTheScripts::ScriptSpace
  (0x400 byte pertama), pIdleScripts/pActiveScripts, IsMissionSave,
  ms_aInfoForModel entri index+0x6676; CLocalisation::nastyGame (P);
  CCutsceneMgr::ms_cutsceneProcessing + ms_cutsceneLoadStatus (P);
  CGangWars::bGangWarsActive + CPools::ms_pPedPool (P);
  CPickups::aPickUps[620] + MI_* dibaca dari original (P).
- **Input**: tidak ada input perangkat nyata. Yes/No percakapan dari
  fake widget 157 (temuan 3); pad lain nol. rand() hanya di cabang P
  (CreateDeadPedMoney/CreateDeadPedWeaponPickups) — srand sinkron
  sebelum tiap sisi.
- **File**: hanya `CStreamedScripts::LoadStreamedScript` (P) — RwStream
  memory/file fixture. Tidak ada kebutuhan cache IPL/collision di
  kategori L; cabang P yang butuh ground/world dicatat apa adanya.
  Cache game read-only: salin subset ke external files dir app dulu.
- **Pointer yang dinormalisasi, bukan dibandingkan bitwise**: pool
  hasil Init, dummy entry-exit + mp_Active Goto*, pTargetEntity kamera,
  script hasil StartNewStreamedScript, vtable D2, pLink entry-exit.
- **Urutan dalam child**: fork per case; di dalam case, snapshot-restore
  buffer bersama antar sisi orig/rev wajib karena banyak statics/buffer
  dipakai bersama (pool fake, ped player, nodes, aGarages). File-local
  statics temuan 9 tidak bisa di-reset — desain kasusnya yang menjaga.

## Rencana case draft (31 L)

Draft `.cpp` mengelompokkan per fixture, ≤5 simbol/case seperti pola lama:

1. `platform9_stunt_pool` — Init, Shutdown, ShutdownForRestart, AddOne,
   SetActive (5)
2. `platform9_stunt_update` — Update, Render (2)
3. `platform9_ped_conv` — PedIsReadyForConversation,
   PedIsInvolvedInConversation, PedCanPickUpPickUp (3)
4. `platform9_entryexit_goto` — GotoEntryExit, GotoEntryExitVC,
   GotoNextEntryExit, GotoPreviousEntryExit (4)
5. `platform9_pedpath_route` — CalcPedRoute (1)
6. `platform9_pedpath_blockade` — AddBlockade, AddBuildingBlockade,
   AddBlockadeSectorList, AddBuildingBlockadeSectorList (4)
7. `platform9_streamed` — ReadStreamedScriptData,
   StartNewStreamedScript, RemoveStreamedScriptFromMemory (3)
8. `platform9_hidjoy` — InternalGetInputType, ~CHIDJoystick D2 (2)
9. `platform9_convforped` — Clear, Update,
   IsPlayerInPositionForConversation (3)
10. `platform9_pedtoplayer` — Clear, EndConversation (2)
11. `platform9_garages` — GivePlayerDetonator,
    StoreCarInNearestImpoundingGarage (2)

Integrasi (koordinator, bukan worker ini): salin draft ke
`device-test/native/tests/test_platform9.cpp`, sesuaikan helper dengan
yang sudah ada di test_platform_world.cpp (jangan duplikasi simbol
global; helper draft berprefix p9 dan lokal), jalankan
`tools/gen_includes.py` lewat build_apk.sh (glob `native/tests/*.cpp`
otomatis), build + run filter `platform9`, triage crash per case
(split per simbol bila perlu), baru naikkan ledger yang lulus.
Jangan klaim verified dari draft ini.
