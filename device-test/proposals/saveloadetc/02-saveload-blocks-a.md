# SAVELOAD-BLOCKS-A — draft adapter A/B (worker 2/10)

Scope persis dari `ledger/functions-arm64.csv`:
`subsystem=SaveLoad`, `status != verified`, class ∈ {C3dMarkers,
CAERadioTrackManager, CAudioEngine, CAutomobile, CDecisionMakerTypes,
CEntryExitManager, CGameLogic, CGangWars, CGangs, CGarages, CIplStore,
CObject, COnscreenTimer, CPathFind, CPed, CPedGroups, CPedIntelligence,
CPedScriptedTaskRecord, CPedType, CPickups, CPlayerInfo, CPlayerPed}
= **44 fungsi = 22 pasangan Save/Load**, semua `reversed`.
Draft kode pendamping: `02-saveload-blocks-a.cpp` (belum diintegrasikan,
belum dijalankan di perangkat; hanya cek sintaks host).

## Ringkasan klasifikasi

| Kelas | Jumlah | Arti |
|---|---:|---|
| bisa-A/B | **36** | Adapter langsung orig vs rev, state di-seed identik, byte buffer / state akhir dibandingkan eksak. |
| parsial | **8** | Jalur kosong/`-1`/non-mission bisa A/B penuh; satu cabang butuh state game hidup (pool ped/task nyata, file decision-maker, streaming IPL, hideout garage, task Serialize nyata) sehingga tidak teruji isolated. |
| tidak-bisa | **0** | Tidak ada yang mustahil total: semua lewat work buffer yang bisa diinjeksi dan state yang bisa di-seed. Cabang yang tidak bisa di dalam fungsi parsial dirinci per baris. |

Parsial (8): `CPedIntelligence::Load`, `CPedGroups::Load`,
`CDecisionMakerTypes::Load`, `CIplStore::Load`,
`CPedScriptedTaskRecord::Save`, `CPedScriptedTaskRecord::Load`,
`CGarages::Save`, `CGarages::Load`.

## Temuan arsitektur yang menentukan desain adapter

1. **Satu work buffer bersama.** Semua 44 fungsi menulis/membaca lewat
   `CGenericGameStorage::_SaveDataToWorkBuffer` /
   `_LoadDataFromWorkBuffer` (`_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi`
   / `...23_LoadDataFromWorkBufferEPvi`). Di source reversed panggilan itu
   selalu berupa simbol *undefined* (placeholder class / `ext_*` asm-label),
   jadi di `libdtrev.so` ia mengikat ke **original** (build hanya me-rename
   simbol *defined* jadi `rev_`). Konsekuensi: orig dan rev menulis ke
   buffer original yang sama, **sekuensial** — adapter reset
   `ms_WorkBufferPos=0` sebelum tiap sisi, snapshot byte sesudah orig,
   reset lagi, jalankan rev, bandingkan. Tidak perlu dua buffer.
2. **State terbagi tiga jenis**, dan ini harus dibedakan saat seeding:
   - *Salinan terpisah* orig vs `rev_`: static yang didefinisikan di source
     reversed (mis. `CGangs::Gang`, `CPickups::aPickUps`,
     `CEntryExitManager::mp_poolEntryExits`, `CAERadioTrackManager::m_n*History`).
     Seed kedua salinan dengan pola identik lewat `pairData`
     (pola `test_hud_core2.cpp`).
   - *Bersama (shared original)*: global `ext_*`/asm-label yang tidak
     didefinisikan reversed — `AudioEngine` (CAudioEngine Save/Load membaca
     `&AudioEngine+0x3A8`, mengabaikan `this`), `UseDataFence`,
     `DataFence`, `currentSaveFenceCount`, `TotalLoadSize`, `loadingPed`,
     `missionScript`, `IsMissionSave`. Seed sekali, snapshot/restore
     sesudah case; untuk Load bandingkan dengan pola seed-ulang antar sisi.
   - *`this` palsu*: CObject, CPed, CPlayerPed, CAutomobile,
     CPedIntelligence, COnscreenTimer (TimerEntry+0x00/CounterEntry+0x40),
     CPathFind (NumNodeSwitches+0x458C, NodeSwitches+0x4590),
     CPlayerInfo. Dua buffer objek identik, pointer internal menunjuk
     buffer palsu masing-masing (atau alamat palsu yang sama bila hanya
     dibaca sebagai nilai).
3. **Work buffer harus diinjeksi, bukan dipakai apa adanya.** Di proses
   segar `_ms_WorkBuffer` bisa null dan `ms_WorkBufferSize` belum tentu
   65000. Adapter: alokasi sendiri (mis. 128 KiB), set
   `_ms_WorkBuffer`, `ms_WorkBufferPos=0`, `ms_WorkBufferSize=65000`,
   `ms_bFailed=0`, restore semua sesudah case. Batas keras: total byte
   satu Save harus < 65000, kalau tidak `_SaveDataToWorkBuffer` flush ke
   file (`SaveWorkBuffer`) dan `_LoadDataFromWorkBuffer` membaca file
   (`LoadWorkBuffer`) — IO yang tidak boleh terjadi. Terbesar di slice ini
   `CDecisionMakerTypes::Save` = 61.968 byte fence-off (masih aman,
   margin ~3 KB; jangan seed `m_pPedDecisionTypes` lebih besar).
4. **Fence dua mode.** Primer `UseDataFence=0` (byte murni). Sekunder
   `UseDataFence=1` dengan `currentSaveFenceCount` di-reset ke nilai sama
   sebelum tiap sisi dan delta count dibandingkan: ini menguji helper
   fence eksplisit di rev (CPedGroups, CPedScriptedTaskRecord, CAudioEngine,
   CPedIntelligence lewat saveInt32) melawan inlined original, di atas
   `AddDataFence`/`ReadDataFence` bersama di dalam `_Save/_LoadData`.
   `DataFence` jangan diubah (konstanta original).
5. **Bandingkan eksak, bukan toleransi float.** Byte save harus bitwise;
   `expectMem` framework menoleransi float ~1 ULP dan bisa menutupi beda
   integer dalam satu lane — pakai `expectExact` ala `test_hud_core2.cpp`.
   Pengecualian hanya padding tak-terinisialisasi yang memang quirk
   original, di-mask eksplisit: PlayerInfoSave (+0x07, +0x11..0x13, +0x25),
   GangWarsSaveBlock (+0x01..0x03, +0x4D..0x4F, +0x5A..0x5B),
   SaveGarageRecord (+0x03, +0x4D..0x4F).
6. **Round-trip silang adalah bukti terkuat, tapi tidak selalu sah.**
   Ideal: orig Save → rev Load → rev Save == byte awal, dan sebaliknya.
   Sah hanya untuk pasangan lossless. Yang sengaja lossy (jangan jadikan
   kegagalan): CPedGroups Load membuang lastPedRespondedTo/followLeader;
   CPickups Load men-null-kan pObject; CGarages Load men-null-kan
   pCarToCollect; CObject Extract memaksa ObjectCreatedBy=2; CPed
   Extract melewati weapon unarmed. Kriteria `verified` tetap A/B
   searah (Save vs Save, Load vs Load); round-trip hanya cek tambahan
   di pasangan lossless (Gangs, GameLogic, PathFind, OnscreenTimer,
   Radio, 3dMarkers, PedType, PlayerInfo, GangWars, EntryExit,
   DecisionMaker-Save→Load-nonmission, AudioEngine).
7. **Callee bersama ≠ parsial.** CObject/CPed/CPlayerPed Save/Load adalah
   wrapper tipis di atas `C*SaveStructure::Construct/Extract` yang di rev
   berupa `ext_*` → kedua sisi memanggil Construct/Extract **original**.
   Itu tetap A/B penuh untuk fungsi wrapper-nya (prefix ukuran, urutan
   blok, field tambahan PlayerPed); Construct/Extract sendiri slice lain
   dan tidak ikut terverifikasi oleh case ini — jangan daftarkan mangled
   mereka di `DT_TEST` case ini.
8. **Prediksi kegagalan nyata: CAutomobile.** `CAutomobile::Save/Load`
   memanggil `CVehicle::Save/Load` yang di rev masih opaque
   (`VehicleSaveData` 0x130, hanya modelIndex+createdBy, komentar source:
   "size/fields BELUM TERBUKTI"). Adapter bisa-A/B dan justru alat
   ukurnya: expect beda ukuran/isi blok vehicle; blok Damage (0x18 di
   +0x758) hanya bisa dibandingkan pada offset sesudah blok vehicle bila
   ukurannya sama. Jangan naikkan CAutomobile ke verified sebelum
   CVehicle Save/Load beres (slice lain).

## Kebutuhan state global / pool per kelompok

- **Work buffer (semua)**: `_ZN19CGenericGameStorage14_ms_WorkBufferE`,
  `...16ms_WorkBufferPosE`, `...17ms_WorkBufferSizeE`,
  `...10ms_bFailedE` (orig saja; salinan `rev_` tidak dipakai jalur ini),
  plus shared `UseDataFence`, `currentSaveFenceCount`, `TotalLoadSize`.
  Snapshot/restore wajib — case lain dalam proses yang sama (fork per
  case memang mengisolasi, tapi restore tetap murah dan aman).
- **Pool palsu yang harus dibangun adapter** (pointer static orig+rev
  diarahkan ke pool masing-masing, restore sesudahnya):
  - CEntryExitManager: `mp_poolEntryExits` → pool {m_pObjects 455×0x40,
    m_aFlags 455, m_nSize=455}; `ms_entryExitStack[4]` menunjuk slot pool
    sendiri (Save menghitung `(uint32)ptr-(uint32)base >> 6`, jadi indeks
    eksak walau base beda); `ms_entryExitStackPosn` 0..4.
  - CIplStore: `ms_pPool` → pool {m_pObjects 256×0x34, m_byteMap 256,
    m_nSize}; slot bebas = byteMap<0. Save hanya membaca loaded+ignore.
  - CPedType: `ms_apPedTypes` → array 32×0x14 sendiri per sisi
    (CAcquaintance di +0x00, Get/SetAcquaintances rev vs orig).
  - CDecisionMakerTypes: `m_pPedDecisionTypes` → buffer 0xF1C0 per sisi.
  - CGangWars: `CTheZones::ZoneInfoArray`/`NavigationZoneArray` +
    `TotalNumberOfZoneInfos`/`TotalNumberOfNavigationZones` per sisi;
    `pZoneInfoToFightOver`/`pZoneToFightOver` menunjuk elemen array
    sendiri (atau null → indeks -1); bandingkan hasil Load sebagai indeks.
- **Pool original yang disentuh lewat callee bersama** (tidak di-seed,
  hanya dihindari/dibatasi): ped pool (`CPools::GetPedRef/GetPed` —
  pointer palsu memberi ref deterministik yang sama untuk kedua sisi
  karena aritmetika pointer yang sama; ref `-1` menghindari resolusi),
  entry-exit pool original di CPedSaveStructure (hindari dengan
  `m_pLastEntryExit=nullptr` / indeks -1), streaming (hindari weapon
  non-unarmed di CPed Load, byte IPL=1, mission decision-maker).
- **Objek palsu**: CObject/CPed butuh `m_pMat` menunjuk matriks palsu
  (Construct CObject deref tanpa null-check; CPed boleh null → jalur
  transform). CPlayerPed butuh `m_pPlayerData` → data palsu dengan
  `m_Wanted`/`m_pClothes` menunjuk buffer palsu. CPedIntelligence Save:
  slot task +0x08..+0x28 dan event +0xE0..+0xF8, vtable palsu
  (taskType slot 0x28/8, task Save slot 0x40/8, event type slot 0x10/8)
  yang menulis marker lewat `_SaveDataToWorkBuffer` original.
  CPedGroups Save: `m_pDefaultTaskAllocator` vtable palsu (GetType
  slot 1), leader/member pointer palsu.

## Tabel 44 fungsi

Byte = ukuran buffer fence-off dari source reversed. "State" = yang
di-seed. Kelas: B=bisa-A/B, P=parsial.

| # | Alamat | Fungsi | Kelas | Byte | State / alasan |
|---:|---|---|---|---:|---|
| 1 | 0x5771E4 | CObject::Save | B | 4+0x34 | this palsu + m_pMat palsu; Construct bersama (temuan 7) |
| 2 | 0x577274 | CObject::Load | B | 4+0x34 | idem; ukuran tersimpan diabaikan, uji nilai sampah |
| 3 | 0x5772C0 | CPed::Save | B | 4+0x1A4 | this palsu, m_pMat null & non-null, m_pLastEntryExit null |
| 4 | 0x577344 | CPed::Load | B | 4+0x1A4 | weapon semua unarmed + indeks entry-exit -1 (hindari streaming/pool); IsMissionSave 0 dan 1 |
| 5 | 0x577390 | CPlayerPed::Save | B | 564 | m_pPlayerData/m_Wanted/m_pClothes palsu; dua blok (ped 0x1A4, player 0x88) |
| 6 | 0x5774B8 | CPlayerPed::Load | B | 564 | idem; bandingkan wanted/clothes/chosenWeapon sesudah |
| 7 | 0x577574 | CPedIntelligence::Save | B | 88+payload task | vtable palsu task/event; count quirk: slot0 null ⇒ count+2, count tak pernah 0 |
| 8 | 0x5778B0 | CPedIntelligence::Load | P | 88 jalur -1 | jalur semua -1 penuh; task nyata = CTask::CreateTask original membaca buffer + SetTask ke task-manager + GivePedScriptedTask(missionScript) — butuh pool/task hidup |
| 9 | 0x5793EC | CAutomobile::Save | B | 4+0x130+0x18* | this palsu; *ukuran rev, prediksi beda dari orig (temuan 8) |
| 10 | 0x579440 | CAutomobile::Load | B | idem | idem; Damage di +0x758 |
| 11 | 0x57B104 | CPedGroups::Save | B | 16+45/grup aktif | ms_activeGroups/ScriptReferenceIndex/ms_groups per sisi; allocator vtable palsu; ped palsu → ref deterministik |
| 12 | 0x57C0F0 | CPedGroups::Load | P | idem | ref semua -1 + allocator type 0..5/luar-range penuh; ped nyata = GetPed pool + BeInGroup/EventGroupAdd/GroupProcess pada ped hidup |
| 13 | 0x57B45C | CDecisionMakerTypes::Save | B | 61.968 | m_bIsActive/ScriptReferenceIndex/m_types + m_pPedDecisionTypes 0xF1C0 per sisi; dekat batas flush 65.000 |
| 14 | 0x57C3AC | CDecisionMakerTypes::Load | P | 61.968 | m_bIsActive[15..19]=0 penuh; aktif ⇒ LoadDecisionMaker baca file + MissionCleanup (IO/state misi) |
| 15 | 0x57B4FC | COnscreenTimer::Save | B | 0x150 | this palsu (TimerEntry 0x40 + CounterEntry 0x110) |
| 16 | 0x57C4B8 | COnscreenTimer::Load | B | 0x150 | idem |
| 17 | 0x57B57C | CPedScriptedTaskRecord::Save | P | 512 kosong | vacant + occupied tanpa event + event type≠32 penuh; type 32 = CTask::Serialize nyata atas task hidup |
| 18 | 0x57C4E4 | CPedScriptedTaskRecord::Load | P | idem | -1 / pedRef -1 / event≠32 penuh (Flush atas record null); type 32 = CreateTask original mengonsumsi payload tak dikenal |
| 19 | 0x57B868 | CAudioEngine::Save | B | 4×0x30 | state shared AudioEngine+0x3A8 (seed+restore); this diabaikan; fence eksplisit per slot |
| 20 | 0x57C634 | CAudioEngine::Load | B | 4×0x30 | idem, seed-ulang antar sisi |
| 21 | 0x57CE3C | CGarages::Save | P | 5.159+0x50×NumGarages | NumGarages 0..50, aGarages/aCarsInSafeHouse per sisi, mask padding record; cabang hideout CloseHideOutGaragesBeforeSave (StoreAndRemoveCars) butuh vehicle pool — dihindari via Type/State |
| 22 | 0x57D1E8 | CGarages::Load | P | idem | idem; Name strcpy — seed nama NUL-terminated ≤7 char |
| 23 | 0x57EFFC | CGameLogic::Save | B | 11+16×N | static per sisi; N=NumAfterDeathStartPoints 0..16 |
| 24 | 0x57F130 | CGameLogic::Load | B | idem | N dari buffer, batasi ≤16 |
| 25 | 0x57F1F8 | CPathFind::Save | B | 4+0x1C×N | this palsu 0x4CA8; N=NumNodeSwitches 0..64 |
| 26 | 0x57F2A0 | CPathFind::Load | B | idem | N dari buffer ≤64 |
| 27 | 0x57F314 | CPickups::Save | B | 19.923 | aPickUps[620] per sisi pola identik (termasuk nilai pObject yang sama); CollectedPickUpIndex/DisplayHelpMessage/aPickUpsCollected |
| 28 | 0x57F408 | CPickups::Load | B | 19.923 | quirk geser memmove + pObject di-null-kan bila Type≠0; NumMessages=0 |
| 29 | 0x5802DC | CGangs::Save | B | 10×0x10 | Gang[10] per sisi |
| 30 | 0x580468 | CGangs::Load | B | 160 | idem |
| 31 | 0x580504 | CPlayerInfo::Save | B | 4+0x28 | this palsu 0x1D8 pola; mask padding save-struct |
| 32 | 0x580650 | CPlayerInfo::Load | B | 44 | bandingkan field, bukan seluruh objek (field tak tersimpan tetap pola) |
| 33 | 0x5809E0 | CPedType::Save | B | 32×5×4=640 | ms_apPedTypes → array palsu per sisi |
| 34 | 0x580B20 | CPedType::Load | B | 640 | idem |
| 35 | 0x580CEC | CIplStore::Save | B | 4+255 | pool palsu per sisi; byte = loaded&&ignore |
| 36 | 0x580D98 | CIplStore::Load | P | 259 | slot bebas / byte 0 tanpa loaded+ignore penuh; byte 1 atau remove ⇒ CStreaming::Request/RemoveModel state streaming bersama |
| 37 | 0x580FB4 | CGangWars::Save | B | 4+0x60 | static per sisi + array zona palsu; mask padding; indeks zona/-1 |
| 38 | 0x581298 | CGangWars::Load | B | 100 | bandingkan pointer zona sebagai indeks |
| 39 | 0x5815E0 | CEntryExitManager::Save | B | 4+2×stack+6×occupied+2 | pool palsu 455 per sisi; stack menunjuk pool sendiri; link valid/invalid/bebas |
| 40 | 0x5817A4 | CEntryExitManager::Load | B | idem | terminator 0xFFFF; linkIndex -1; bandingkan flags + pLink sebagai indeks |
| 41 | 0x581904 | CAERadioTrackManager::Save | B | 3.834 | history[14] + 26 stat byte, static per sisi |
| 42 | 0x581DB4 | CAERadioTrackManager::Load | B | 3.834 | idem |
| 43 | 0x582270 | C3dMarkers::SaveUser3dMarkers | B | 5×0x1C=140 | ms_user3dMarkers[5] per sisi |
| 44 | 0x582210 | C3dMarkers::LoadUser3dMarkers | B | 140 | idem |

## Urutan integrasi yang disarankan

1. Harness work-buffer + case static murni dulu (Gangs, 3dMarkers, Radio,
   GameLogic, OnscreenTimer, PlayerInfo, PathFind, AudioEngine,
   Pickups, PedType, GangWars, EntryExit, IplStore-Save,
   DecisionMaker-Save) — 24 fungsi, risiko terendah, membuktikan harness.
2. Wrapper objek palsu (CObject, CPed, CPlayerPed) — 6 fungsi.
3. Vtable palsu (CPedIntelligence::Save, CPedGroups::Save) + jalur parsial
   Load-nya — daftarkan fungsi parsial di DT_TEST hanya bila koordinator
   menerima bukti jalur-terbatas sebagai verified; kalau tidak, biarkan
   `reversed` dengan alasan cabang yang belum teruji (sesuai README
   device-test: untested tetap reversed, alasan dicatat).
4. CGarages (parsial, mask padding), CPedScriptedTaskRecord (parsial),
   terakhir CAutomobile — hasilnya hampir pasti temuan bug CVehicle,
   bukan verified.

Catatan: draft .cpp mengimplementasikan harness + kelompok 1 secara
konkret dan memberi kerangka berkomentar untuk kelompok 2–4; nama
mangled data-symbol mengikuti pola Itanium dari header/ledger dan wajib
diverifikasi integrator terhadap `defined.txt`/ledger saat build
(case struktural akan gagal keras bila salah).
